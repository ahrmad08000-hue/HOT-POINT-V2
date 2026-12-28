"""DA2 secteur 1 (28/12) : met à jour les données de la ville pour les Halles SEULEMENT (le reste de la ville, retouché à la main
depuis sa construction, n'est pas reconstruit). Python pur, après maquette.py :

  python -I -B -X utf8 Tools/ville_neuve/halles_donnees.py <dossier des CSV écrits par maquette.py>

Batiments_VilleNeuve.csv et Vitres.csv : les lignes des anciens immeubles des Halles sont remplacées par celles des modernes.
Écrit Saved/Claude/DA2/halles.json (anciennes emprises et nouveaux contours), lu par poser_halles.py. Puis remettre les autres CSV
écrits par maquette.py comme ils étaient."""
import csv
import io
import json
import math
import os
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(os.path.dirname(ICI))
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import moderne as M  # noqa: E402
import plan as P  # noqa: E402

DONNEES = os.path.join(R, "Data", "VilleNeuve")
BILAN = os.path.join(R, "Saved", "Claude", "DA2", "halles.json")
CONTOURS = os.path.join(R, "Saved", "Claude", "TM3", "blender", "moderne_emprises.json")
FACADE_M = 1.6           # les façades du kit sont posées 0,9 m devant les murs ; les étals et stores débordent un peu plus


def lire(chemin):
    with open(chemin, "rb") as f:
        brut = f.read()
    bom, nl = brut.startswith(b"\xef\xbb\xbf"), "\r\n" if b"\r\n" in brut else "\n"
    rangs = list(csv.reader(io.StringIO(brut.decode("utf-8-sig"), newline="")))
    return rangs[0], [r for r in rangs[1:] if r], bom, nl


def ecrire(chemin, tete, lignes, bom, nl):
    b = io.StringIO()
    w = csv.writer(b, lineterminator=nl)
    w.writerow(tete)
    w.writerows(lignes)
    with open(chemin, "wb") as f:
        f.write((b"\xef\xbb\xbf" if bom else b"") + b.getvalue().encode("utf-8"))


def emprise(r):
    """(x, y, cos, sin, demi-profondeur, demi-longueur) d'une ligne de Batiments_VilleNeuve.csv (dictionnaire)."""
    a = math.radians(float(r["lacet_deg"]))
    return (float(r["x_m"]), float(r["y_m"]), math.cos(a), math.sin(a), float(r["profondeur_m"]) / 2, float(r["longueur_m"]) / 2)


def dans(e, x, y, marge):
    ex, ey, c, s, dp, dl = e
    return abs((x - ex) * c + (y - ey) * s) <= dp + marge and abs(-(x - ex) * s + (y - ey) * c) <= dl + marge


def main():
    neuf = sys.argv[1]
    plan = P.Plan()
    zones = [q["poly"] for q in plan.quartiers if q["Name"] in M.QUARTIERS]
    tete, lignes, bom, nl = lire(os.path.join(DONNEES, "Batiments_VilleNeuve.csv"))
    d = [dict(zip(tete, l)) for l in lignes]
    anciens = [r for r in d if r["style"] == "CENTRE_ILOT_FERME"
               and any(P.dans_polygone((float(r["x_m"]), float(r["y_m"])), z) for z in zones)]
    if not anciens:
        raise SystemExit("aucun ancien immeuble dans les Halles : les données sont déjà à jour")
    t2, l2, _, _ = lire(os.path.join(neuf, "Batiments_VilleNeuve.csv"))
    assert t2 == tete, (tete, t2)
    modernes = [dict(zip(t2, l)) for l in l2 if l[t2.index("style")] == "MODERNE"]
    assert modernes, "aucun immeuble moderne dans les CSV neufs"
    for k, r in enumerate(modernes):
        r["Name"] = f"BAT_{2001 + k:04d}"
    garde = [r for r in d if r not in anciens]
    assert not {r["Name"] for r in garde} & {r["Name"] for r in modernes}
    ecrire(os.path.join(DONNEES, "Batiments_VilleNeuve.csv"), tete, [[r[c] for c in tete] for r in garde + modernes], bom, nl)

    vieilles = [emprise(r) for r in anciens]
    neuves = [emprise(r) for r in modernes]
    tv, lv, bom, nl = lire(os.path.join(DONNEES, "Vitres.csv"))
    ix, iy, it = tv.index("x_cm"), tv.index("y_cm"), tv.index("type")
    xy = lambda l: (float(l[ix]) / 100, float(l[iy]) / 100)
    gardees = [l for l in lv if not any(dans(e, *xy(l), FACADE_M) for e in vieilles)]
    t3, l3, _, _ = lire(os.path.join(neuf, "Vitres.csv"))
    assert t3 == tv, (tv, t3)
    ajoutees = [l for l in l3 if l[it] == "VITRE_VITRINE" and any(dans(e, *xy(l), FACADE_M) for e in neuves)]
    nom = tv.index("Name")
    dernier = max(int(l[nom].rsplit("_", 1)[1]) for l in lv)
    for k, l in enumerate(ajoutees):                          # les vitres gardées gardent leur nom
        l[nom] = f"VITRE_{dernier + k + 1:06d}"
    toutes = gardees + ajoutees
    ecrire(os.path.join(DONNEES, "Vitres.csv"), tv, toutes, bom, nl)

    with open(CONTOURS, encoding="utf-8") as f:
        contours = json.load(f)
    os.makedirs(os.path.dirname(BILAN), exist_ok=True)
    with open(BILAN, "w", encoding="utf-8") as f:
        json.dump({"anciens": vieilles, "contours": contours, "facade_m": FACADE_M}, f)
    print(f"immeubles : {len(anciens)} anciens -> {len(modernes)} modernes ; vitres : {len(lv) - len(gardees)} ôtées, "
          f"{len(ajoutees)} ajoutées, {len(toutes)} en tout")


if __name__ == "__main__":
    main()
