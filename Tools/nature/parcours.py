"""TG2 (26/12) : le tour de la ville à pied, en photos : chaque rue du plan, depuis un trottoir puis depuis l'autre (sens contraire).
  python -I -B Tools/nature/parcours.py <dossier de sortie> [pas en m] [heure]
Photos 1280 x 720 dans Saved/Claude/TG2/<dossier>, nommées <rue>_<n° le long>_<D ou G>.png ; planche.ps1 les assemble."""
import math
import os
import subprocess
import sys
import tempfile

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
sys.dont_write_bytecode = True
import photos_jeu as J  # noqa: E402
import plan as P  # noqa: E402
import vues_rues as VR  # noqa: E402

SORTIE = os.path.join(RACINE, "Saved", "Claude", "TG2", sys.argv[1])
PAS, HEURE = float(sys.argv[2]) if len(sys.argv) > 2 else 110.0, float(sys.argv[3]) if len(sys.argv) > 3 else 15.0


def vues(plan):
    sortie = []
    for t in plan.troncons:
        if t.longueur < 25:
            continue
        n = max(1, round(t.longueur / PAS))
        for k in range(n):
            for cote, sens in (("D", 1), ("G", -1)):
                part = (k + (0.30 if sens > 0 else 0.70)) / n
                p, q = VR._au(t, part), VR._au(t, min(0.995, max(0.005, part + sens * 28.0 / t.longueur)))
                d = math.dist(p, q) or 1.0
                c = t.type.chaussee / 2 + max(0.8, (t.type.largeur - t.type.chaussee) / 4)      # au milieu du trottoir de droite
                if t.type.nom == "RUELLE":                                                     # les boutiques vont jusqu'aux pavés : on marche dans la rue
                    c = 0.6
                ux, uy = (q[0] - p[0]) / d, (q[1] - p[1]) / d
                a = (p[0] - uy * c, p[1] + ux * c)
                b = (q[0] - uy * c * 0.35, q[1] + ux * c * 0.35)                                 # le regard revient un peu vers la rue
                h = lambda m, dz: (m[0], m[1], (t.z_au_point(m, plan.relief) if t.niveau else plan.relief.hauteur(m)) + dz)  # noqa: E731
                sortie.append((f"{t.nom}_{k}_{cote}",) + J.vise(h(a, 1.75), h(b, 1.6)))
    return sortie


def main():
    plan = P.Plan()
    plan.analyser()
    liste = [(n, p[0], p[1], p[2], t, l, []) for n, p, t, l in vues(plan)]
    choix = [c for c in os.environ.get("RUES", "").split(",") if c]       # RUES=PLACE_ARC_0_G,BLVD_NORD_4_D : seulement ces vues
    liste = [v for v in liste if not choix or v[0] in choix]
    os.makedirs(SORTIE, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="tg2_tour_")
    script = os.path.join(temp, "tour.py")
    s = J.SCRIPT % {"vues": liste, "dossier": SORTIE.replace("\\", "/"), "heure": HEURE, "meteo": "SOLEIL"}
    s = s.replace("3.5 if meme else 7.0", "1.1").replace('"poser", 3.0\n    ', '"poser", 0.5\n    ').replace("HighResShot 1920x1080", "HighResShot 1280x720")
    i = s.rindex('etat["pas"], etat["attente"] = "poser", 3.0')
    s = s[:i] + 'etat["pas"], etat["attente"] = "poser", 0.5' + s[i + len('etat["pas"], etat["attente"] = "poser", 3.0'):]
    open(script, "w", encoding="utf-8").write(s)
    journal = os.path.join(temp, "jeu.log")
    jeu = subprocess.Popen([os.path.join(J.lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(RACINE, "HotPoint.uproject"),
                            "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed", "-RenderOffScreen", "-ResX=1280", "-ResY=720", "-nosplash",
                            "-NoSound", "-asyncstaticmeshcompilation=0", "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0",
                            f"-ExecCmds=HotPoint.Personnage.Ecran 0, py {script}", f"-abslog={journal}"])
    try:
        jeu.wait(timeout=150 + 4 * len(liste))
    except subprocess.TimeoutExpired:
        jeu.kill()
        print("délai dépassé")
    print(len(liste), "vues,", len(os.listdir(SORTIE)), "photos ; journal", journal)


if __name__ == "__main__":
    main()
