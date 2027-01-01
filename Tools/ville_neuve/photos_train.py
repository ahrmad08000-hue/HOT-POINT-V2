"""DA8 (31/12) : les vues du train en jeu (gares, pont, rue sous le viaduc, tunnel). Mêmes réglages que photos_jeu.py.

Chaque vue fige l'heure des trains (HotPoint.Train.Heure) sur une heure où une rame est à quai, lue dans le journal de l'essai
HotPoint.DA8.Horaire (lignes « QUAI <rame> <gare> heure <s> ») : lancer l'essai avant, avec -Dossier Saved\\Claude\\DA8\\tests.

  TM3_VITE=1 python -I -B -X utf8 Tools/ville_neuve/photos_train.py [T0,T1,...T8]      images : Saved/Claude/TM3/photos_jeu/"""
import csv
import math
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import photos_jeu as P  # noqa: E402
import voie_train as V  # noqa: E402

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def lire(nom):
    with open(os.path.join(RACINE, "Data", "VilleNeuve", nom), encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


VOIES = {}
for r in lire("Train_Voie.csv"):
    VOIES.setdefault(r["ligne"], []).append(((float(r["x_m"]), float(r["y_m"]), float(r["z_m"])), r["genre"]))
GARES = {r["Name"]: (r["ligne"], float(r["s_m"])) for r in lire("Train_Gares.csv")}


def heures():
    """{gare : une heure où une rame y est à quai}, d'après le journal de l'essai."""
    journal = os.path.join(RACINE, "Saved", "Claude", "DA8", "tests", "tests.log")
    with open(journal, encoding="utf-8", errors="replace") as f:
        trouves = re.findall(r"QUAI (\S+) (\S+) heure ([0-9.]+)", f.read())
    assert trouves, "pas de ligne QUAI dans le journal : lancer HotPoint.DA8.Horaire d'abord"
    sortie = {}
    for _, gare, t in trouves:
        sortie.setdefault(gare, float(t))
    return sortie


def place(ligne, s):
    """(point, direction en plan) à la distance s de la ligne."""
    pts = [p for p, _ in VOIES[ligne]]
    if ligne == "BOUCLE":
        pts = pts + [pts[0]]
        s %= sum(math.dist(a, b) for a, b in zip(pts, pts[1:]))
    for a, b in zip(pts, pts[1:]):
        d = math.dist(a, b)
        if s <= d or b == pts[-1]:
            t = max(0.0, min(1.0, s / (d or 1.0)))
            n = math.hypot(b[0] - a[0], b[1] - a[1]) or 1.0
            return tuple(a[i] + (b[i] - a[i]) * t for i in range(3)), ((b[0] - a[0]) / n, (b[1] - a[1]) / n)
        s -= d


def decale(point, direction, long, cote, haut):
    """long : le long de la voie ; cote : à sa droite ; haut : au-dessus du rail."""
    return (point[0] + direction[0] * long - direction[1] * cote, point[1] + direction[1] * long + direction[0] * cote, point[2] + haut)


def dehors(point, direction, long, cote, haut):
    """La même, du côté qui n'est pas dans un immeuble."""
    p = decale(point, direction, long, cote, haut)
    return p if not V.batiments_pres(p[:2], 1.5) else decale(point, direction, long, -cote, haut)


def scenes():
    h = heures()
    sortie, cmds = [], {}

    def vue(code, nom, de, vers, heure):
        sortie.append((f"{code}_{nom}",) + P.vise(de, vers))
        cmds[code] = [f"HotPoint.Train.Heure {heure:.1f}"]

    ligne, s = GARES["GARE_CENTRALE"]
    gare, sens = place(ligne, s)
    autre, _ = place(*GARES["GARE_CENTRALE_PONT"])
    quai = tuple((gare[i] + autre[i]) / 2 for i in range(3))         # le quai en île est entre les deux voies
    vue("T0", "gare_dehors", dehors(gare, sens, -55.0, 42.0, 17.0), (gare[0], gare[1], gare[2] + 2.0), h["GARE_CENTRALE"])
    vue("T1", "gare_quai", decale((quai[0], quai[1], gare[2]), sens, -30.0, 0.0, 2.75), decale((quai[0], quai[1], gare[2]), sens, 15.0, 0.0, 1.9),
        h["GARE_CENTRALE"])
    vue("T2", "gare_toit", decale(gare, sens, -20.0, 75.0, 85.0), gare, h["GARE_CENTRALE"])

    p, d = place("PONT", 585.0)
    vue("T3", "pont_arche", dehors(p, d, -20.0, 75.0, -2.0), (p[0], p[1], p[2] + 1.0), h["GARE_CENTRALE_PONT"])

    # sous le viaduc en ville : le point de la boucle le plus près de (-600, -480)
    pts = VOIES["BOUCLE"]
    i = min(range(len(pts)), key=lambda k: math.dist(pts[k][0][:2], (-600.0, -480.0)))
    s_rue = sum(math.dist(pts[k][0], pts[k + 1][0]) for k in range(i))
    p, d = place("BOUCLE", s_rue)
    sol = (p[0], p[1], V.RELIEF.hauteur((p[0], p[1])))
    vue("T4", "viaduc_rue", dehors(sol, d, -28.0, 13.0, 1.8), (p[0], p[1], p[2] - 2.0), h["GARE_CENTRALE"])

    p, d = place(*GARES["HALTE_OUEST"])
    vue("T5", "halte_ouest", dehors(p, d, -38.0, 26.0, 9.0), (p[0], p[1], p[2] + 0.5), h["HALTE_OUEST"])
    p, d = place(*GARES["HALTE_PORT"])
    vue("T6", "halte_port", dehors(p, d, -34.0, 20.0, 8.0), (p[0], p[1], p[2] + 1.0), h["HALTE_PORT"])

    k = next(k for k in range(1, len(pts)) if pts[k][1] == "TUNNEL" and pts[k - 1][1] != "TUNNEL")
    p, d = place("BOUCLE", sum(math.dist(pts[j][0], pts[j + 1][0]) for j in range(k)))
    vue("T7", "tunnel", dehors(p, d, -55.0, 12.0, 7.0), (p[0], p[1], p[2] + 2.0), h["HALTE_PORT"])

    # la bouche ouest, train entrant ou sortant : la colline monte dans la galerie, le noir doit la cacher
    k = next(k for k in range(1, len(pts)) if pts[k][1] != "TUNNEL" and pts[k - 1][1] == "TUNNEL")
    p, d = place("BOUCLE", sum(math.dist(pts[j][0], pts[j + 1][0]) for j in range(k)))
    vue("T8", "tunnel_ouest", dehors(p, d, 45.0, 9.0, 4.0), (p[0], p[1], p[2] + 1.5), h["HALTE_OUEST"] - 10.0)
    return sortie, cmds


SCENES, CMDS = scenes()
_VUES_VILLE = P.vues
P.vues = lambda plan: _VUES_VILLE(plan) + SCENES
ANCRE = 'nom, x, y, z, tangage, lacet, cmds = VUES[etat["i"]]'
assert P.SCRIPT.count(ANCRE) == 1
P.SCRIPT = P.SCRIPT.replace(ANCRE, ANCRE + f"\n    cmds = list(cmds) + {CMDS!r}.get(nom[:2], [])")
if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.argv.append(",".join(CMDS))
    sys.exit(P.main())
