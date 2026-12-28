"""Essai du générateur des Halles (moderne.py), sans Blender ni Unreal : python -I -B Tools/ville_neuve/test_moderne.py"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import moderne as M  # noqa: E402


def anneau_carre(cote=90.0, prof=14.0, rng=None):
    """Un îlot carré comme batiments.anneau : [a, b, bi, ai] par parcelle, rue a -> b."""
    s = [(0, 0), (cote, 0), (cote, cote), (0, cote)]
    d = [(prof, prof), (cote - prof, prof), (cote - prof, cote - prof), (prof, cote - prof)]
    sortie = []
    for i in range(4):
        a, b, ai, bi = s[i], s[(i + 1) % 4], d[i], d[(i + 1) % 4]
        ts = M.decoupe(math.dist(a, b), rng)
        for t0, t1 in zip(ts, ts[1:]):
            sortie.append([M._lerp(a, b, t0), M._lerp(a, b, t1), M._lerp(ai, bi, t1), M._lerp(ai, bi, t0)])
    return sortie


def main():
    echecs = 0

    def verifie(cond, texte):
        nonlocal echecs
        if not cond:
            echecs += 1
            print("ROUGE :", texte)

    total, tours, angles = 0, 0, 0
    for graine in range(40):
        rng = random.Random(graine)
        pieces_ilot = anneau_carre(rng=rng)
        immeubles = M.ilot(pieces_ilot, rng)
        verifie(sum(p["angle"] for p, _ in immeubles) == 4, f"graine {graine} : un immeuble d'angle à chaque coin")
        verifie(sum(v["tour"] for _, v in immeubles) <= 1, f"graine {graine} : une tour au plus")
        for (_, a), (_, b) in zip(immeubles, immeubles[1:]):
            verifie(a["style"] != b["style"], f"graine {graine} : deux voisins du même style")
            verifie(a["niveaux"] != b["niveaux"] or a["tour"] or b["tour"], f"graine {graine} : deux voisins de même hauteur")
        for p, v in immeubles:
            total += 1
            tours += v["tour"]
            angles += p["angle"]
            verifie(2 <= v["niveaux"] <= 14, f"graine {graine} : {v['niveaux']} niveaux")
            inst, vitres = M.pieces(v, 0.0, rng)
            verifie(bool(vitres), f"graine {graine} : aucune vitrine")
            xs = [i[1][0] / 100 for i in inst]
            ys = [i[1][1] / 100 for i in inst]
            verifie(min(xs) > -1.5 and max(xs) < 91.5 and min(ys) > -1.5 and max(ys) < 91.5,
                    f"graine {graine} : une pièce sort de l'îlot")
            # les vitrines regardent hors de l'immeuble
            for x, y, _, nx, ny, *_r in vitres:
                poly = v["etages"][0][0]
                cx = sum(q[0] for q in poly) / len(poly)
                cy = sum(q[1] for q in poly) / len(poly)
                if not p["angle"]:
                    verifie((x - cx) * nx + (y - cy) * ny > 0, f"graine {graine} : vitrine tournée vers l'intérieur")
    # la pièce posée suit sa face : X local le long du mur, Y local vers la rue
    carre = [(0, 0), (10, 0), (10, 10), (0, 10)]
    for i in range(4):
        depart, ex, L, lacet, n = M._face(carre, i)
        y_local = (-math.sin(math.radians(lacet)), math.cos(math.radians(lacet)))
        verifie(math.dist(y_local, n) < 1e-6, f"face {i} : la rue n'est pas du bon côté")
        fin = (depart[0] + ex[0] * L, depart[1] + ex[1] * L)
        verifie(min(math.dist(fin, carre[i]), math.dist(fin, carre[(i + 1) % 4])) < 1e-6, f"face {i} : mauvais départ")
    print(f"{total} immeubles, {tours} tours, {angles} immeubles d'angle ; {'VERT' if not echecs else f'{echecs} échecs'}")
    return 1 if echecs else 0


if __name__ == "__main__":
    sys.exit(main())
