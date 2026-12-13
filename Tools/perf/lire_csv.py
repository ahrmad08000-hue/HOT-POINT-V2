"""Lit un ou deux fichiers du profileur d'Unreal (CsvProfile) et compare colonne par colonne (S15 performances, fiche TP2).

  python -I Tools/perf/lire_csv.py <profil.csv>                 # moyennes des colonnes clés
  python -I Tools/perf/lire_csv.py <avant.csv> <apres.csv>      # les plus grands écarts (ms et compteurs)
  python -I Tools/perf/lire_csv.py <profil.csv> --motif RenderThread   # toutes les colonnes qui contiennent le motif
  python -I Tools/perf/lire_csv.py <profil.csv> --saccades             # ce qui grossit dans les 1 % d'images les plus lentes

Les 100 premières images (démarrage) sont ôtées. Le pire 1 % est le 99e centile du temps d'image.
"""
import csv
import sys

MISE_EN_ROUTE = 100
CLES = ["FrameTime", "GameThreadTime", "RenderThreadTime", "RenderThreadTime_CriticalPath", "RHIThreadTime", "GPUTime",
        "RHI/DrawCalls", "RHI/PrimitivesDrawn", "DrawCall/ShadowDepths", "DrawCall/Basepass", "DrawCall/Prepass",
        "LightCount/All", "LightCount/UpdatedShadowMaps", "GPUSceneInstanceCount", "Ticks/Total", "ActorCount/TotalActorCount",
        "Ticks/SkeletalMeshComponent", "ActorCount/HotPointCivil", "ActorCount/HotPointCivilIA", "ActorCount/HotPointVoiture",
        "ActorCount/HotPointVoitureCirculation", "CPUUsage_Process"]


def lire(chemin, ote=MISE_EN_ROUTE):
    """(moyennes par colonne, temps d'image triés, réglages) ; `ote` premières images ôtées."""
    with open(chemin, newline="", encoding="utf-8", errors="replace") as f:
        rangs = list(csv.reader(f))
    entete = [r for r in rangs if r and r[0] == "EVENTS"][-1]
    donnees = [r for r in rangs[1:] if r and r[0] != "EVENTS" and not r[0].startswith("[")][ote:]
    reglages = {}
    fin = rangs[-1] if rangs and rangs[-1] and rangs[-1][0].startswith("[") else []
    for i in range(0, len(fin) - 1, 2):
        reglages[fin[i].strip("[]")] = fin[i + 1]
    moy = {}
    for k, nom in enumerate(entete):
        if nom == "EVENTS":
            continue
        vals = []
        for r in donnees:
            if len(r) > k and r[k]:
                try:
                    vals.append(float(r[k]))
                except ValueError:
                    pass
        if vals:
            moy[nom] = sum(vals) / len(vals)
    temps = []
    if "FrameTime" in entete:
        k = entete.index("FrameTime")
        temps = sorted(float(r[k]) for r in donnees if len(r) > k and r[k])
    return moy, temps, reglages


def resume(chemin):
    moy, temps, reg = lire(chemin)
    pire = temps[int(0.99 * (len(temps) - 1))] if temps else 0
    print(f"{chemin}\n  {reg.get('cpu', '?')} | {reg.get('gpu', '?')} | {reg.get('systemresolution.resx', '?')}x"
          f"{reg.get('systemresolution.resy', '?')} | {reg.get('deviceprofile', '?')} | {len(temps)} images")
    if temps:
        print(f"  {1000 / (sum(temps) / len(temps)):.1f} images/s en moyenne, {1000 / pire:.1f} au pire 1 % ({pire:.1f} ms)")
    return moy


def saccades(chemin, ote=10):
    """Compare le 1 % des images les plus lentes à l'image médiane, colonne par colonne (temps exclusifs, fils, compteurs)."""
    with open(chemin, newline="", encoding="utf-8", errors="replace") as f:
        rangs = list(csv.reader(f))
    entete = [r for r in rangs if r and r[0] == "EVENTS"][-1]
    donnees = [r for r in rangs[1:] if r and r[0] != "EVENTS" and not r[0].startswith("[")][ote:]
    k = entete.index("FrameTime")
    donnees = [r for r in donnees if len(r) > k and r[k]]
    donnees.sort(key=lambda r: float(r[k]))
    n = max(1, len(donnees) // 100)
    lents, milieu = donnees[-n:], donnees[len(donnees) // 2 - n:len(donnees) // 2 + n]

    def moy(rs, j):
        v = [float(r[j]) for r in rs if len(r) > j and r[j] not in ("", None)]
        return sum(v) / len(v) if v else 0.0
    ecarts = []
    for j, nom in enumerate(entete):
        if nom == "EVENTS":
            continue
        a, b = moy(milieu, j), moy(lents, j)
        if b - a > 0.3 and (nom.startswith("Exclusive/") or nom.endswith("Time") or "/" not in nom):
            ecarts.append((b - a, nom, a, b))
    ecarts.sort(reverse=True)
    print(f"{chemin} : {n} images les plus lentes ({float(lents[0][k]):.1f}-{float(lents[-1][k]):.1f} ms) contre la médiane "
          f"({float(donnees[len(donnees) // 2][k]):.1f} ms)")
    for d, nom, a, b in ecarts[:25]:
        print(f"  {nom:60s} {a:8.2f} -> {b:8.2f}  ({d:+.2f})")
    evts = entete.index("EVENTS") if "EVENTS" in entete else 0
    for r in lents:
        if r[evts]:
            print("  évènement :", r[evts][:200])


def main():
    if "--saccades" in sys.argv:
        for c in [a for a in sys.argv[1:] if not a.startswith("--")]:
            saccades(c)
        return
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    motif = sys.argv[sys.argv.index("--motif") + 1] if "--motif" in sys.argv else None
    if motif:
        args = [a for a in args if a != motif]
    if len(args) == 1:
        moy = resume(args[0])
        noms = [n for n in moy if motif.lower() in n.lower()] if motif else CLES
        for n in noms:
            if n in moy:
                print(f"  {n:60s} {moy[n]:10.2f}")
        if not motif:
            excl = sorted(((v, n) for n, v in moy.items() if n.startswith("Exclusive/")), reverse=True)[:30]
            print("  -- 30 plus gros temps exclusifs (ms) --")
            for v, n in excl:
                print(f"  {n:60s} {v:8.2f}")
        return
    a, b = resume(args[0]), resume(args[1])
    print(f"  {'colonne':60s} {'avant':>10s} {'après':>10s} {'écart':>10s}")
    for n in CLES:
        if n in a or n in b:
            print(f"  {n:60s} {a.get(n, 0):10.2f} {b.get(n, 0):10.2f} {b.get(n, 0) - a.get(n, 0):+10.2f}")
    ecarts = sorted(((b.get(n, 0) - a.get(n, 0), n) for n in set(a) | set(b) if n.startswith("Exclusive/")
                     and (not motif or motif.lower() in n.lower())), reverse=True)
    print("  -- temps exclusifs qui ont le plus grossi (ms) --")
    for d, n in ecarts[:30]:
        print(f"  {n:60s} {a.get(n, 0):10.2f} {b.get(n, 0):10.2f} {d:+10.2f}")


if __name__ == "__main__":
    main()
