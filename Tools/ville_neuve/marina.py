"""24/12 : le milieu vide de la grande pelouse du bord de mer (acteur VN_Marina).

Deux motifs en quinconce, au plus près tous les 30 m : le bosquet (4 grands arbres, 4 arbustes) et le rond de repos (un arbre, 4
massifs fleuris, 4 bancs tournés vers lui, passages entre eux). Troncs, bancs et massifs sont solides : on s'y abrite pendant une
poursuite. Entre deux motifs, au moins 14 m d'herbe libre : une voiture passe.

  python -I -B Tools/ville_neuve/marina.py   puis, dans l'éditeur ouvert : import marina ; marina.appliquer()
"""
import collections
import json
import math
import os
import random
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import rives  # noqa: E402

ACTEUR, PAS_CM = "VN_Marina", 3000.0
ZONE = (-81000, -69500, -30000, 72000)          # x bas, x haut, y bas, y haut (cm) : la pelouse entre la corniche et la mer
ARBRES = ("arbre", "arbre", "arbre_pin")


def calculer(obj, sections, berges, graine=2412):
    sol, rng = rives.Sol(sections), random.Random(graine)
    pris = [tuple(p[:2]) for n, g in obj.items() if n.startswith(("VN_Arbre_", "VN_Mob_")) and "Herbe_rue" not in n for q in g for p in q[4]]
    pris += [tuple(p[:2]) for l in berges.values() for p in l]
    pris = [p for p in pris if ZONE[0] - 3000 < p[0] < ZONE[1] + 3000 and ZONE[2] - 3000 < p[1] < ZONE[3] + 3000]

    def herbe(x, y, r):
        z = [sol.en(x + r * math.cos(k * math.pi / 4), y + r * math.sin(k * math.pi / 4)) for k in range(8)] + [sol.en(x, y)]
        return z[-1][1] if all(q and q[0] == "MI_VN_Herbe" for q in z) else None

    poses, centres = collections.defaultdict(list), []

    def pose(genre, x, y, lacet, ech, r=80):
        z = herbe(x, y, r)
        if z is None or any(math.dist((x, y), p) < 250 for p in pris):
            return
        poses[genre].append([round(v, 1) for v in (x, y, z, lacet)] + [round(ech, 2)] * 3)

    essais = [(rng.uniform(*ZONE[:2]), rng.uniform(*ZONE[2:])) for _ in range(6000)]
    for x, y in essais:
        if any(math.dist((x, y), c) < PAS_CM for c in centres) or herbe(x, y, 900) is None or any(math.dist((x, y), p) < 750 for p in pris):
            continue
        centres.append((x, y))
        a0 = rng.uniform(0, 360)
        if len(centres) % 3 == 0:                          # rond de repos
            pose("arbre", x, y, a0, rng.uniform(1.1, 1.3))
            for k in range(4):
                a = math.radians(a0 + 90 * k)
                pose("banc", x + 420 * math.cos(a), y + 420 * math.sin(a), math.degrees(a), 1.0)       # avant du banc = -x : vers l'arbre
                a += math.radians(45)
                # le massif part de son bout gauche (2 m le long de x) : centré, tangent au cercle
                t = (-math.sin(a), math.cos(a))
                pose("massif", x + 560 * math.cos(a) - 110 * t[0], y + 560 * math.sin(a) - 110 * t[1], math.degrees(a) + 90, 1.1)
        else:                                              # bosquet
            for k in range(4):
                a, d = math.radians(a0 + 90 * k + rng.uniform(-20, 20)), rng.uniform(350, 650)
                pose(rng.choice(ARBRES), x + d * math.cos(a), y + d * math.sin(a), rng.uniform(0, 360), rng.uniform(0.85, 1.25))
                a, d = a + math.radians(45), rng.uniform(150, 600)
                pose(rng.choice(("arbuste", "arbuste_v2")), x + d * math.cos(a), y + d * math.sin(a), rng.uniform(0, 360), rng.uniform(0.9, 1.3))
    boites = [[x, y, z + 150, l, 0.35, 0.35, 3.0] for g in ("arbre", "arbre_pin") for x, y, z, l, *_ in poses[g]]
    boites += [[x, y, z + 40, l, 0.7, 1.75, 0.8] for x, y, z, l, *_ in poses["banc"]]
    for x, y, z, l, e, *_ in poses["massif"]:
        u = (math.cos(math.radians(l)), math.sin(math.radians(l)))
        boites.append([round(x + u[0] * 100 * e, 1), round(y + u[1] * 100 * e, 1), z + 45, l, 2.0 * e, 0.8, 0.9])
    for i, p in enumerate(poses["massif"]):
        p += [0.78, 0.64, 0.39, 0.04, 0.14, 0.26, 0.0, round(i * 0.37 % 1.0, 3)]
    poses["obstacle"] = boites
    return poses, centres


def appliquer():
    import unreal as u
    import instances
    with open(os.path.join(rives.DOSSIER, "marina.json")) as f:
        poses = json.load(f)
    genres = {"arbre": dict(modele="VN_Arbre_Platane_pack_v3", ombre=True), "arbre_pin": dict(modele="VN_Arbre_Pin", ombre=True),
              "arbuste": dict(modele="VN_Arbre_Arbuste", fin=12000), "arbuste_v2": dict(modele="VN_Arbre_Arbuste_v2", fin=12000),
              "banc": dict(modele="VN_Mob_Banc", fin=12000, ombre=True), "massif": dict(maillage=rives.MAILLAGES["massif"], fin=12000),
              "obstacle": dict(maillage=rives.MAILLAGES["obstacle"], collision=True, cache=True)}
    return instances.appliquer(u, ACTEUR, {k: dict(genres[k], poses=v) for k, v in poses.items()})


if __name__ == "__main__":
    lire = lambda n: json.load(open(os.path.join(rives.DOSSIER, n + ".json")))      # noqa: E731
    obj = lire("obj")
    poses, centres = calculer(obj, lire("sol"), lire("rives"))
    with open(os.path.join(rives.DOSSIER, "marina.json"), "w") as f:
        json.dump(poses, f)
    print(sorted(n for n in obj if n.startswith("VN_Arbre_") and not n.endswith("_loin")))
    print(len(centres), "motifs", {k: len(v) for k, v in poses.items()})
    print("ronds :", [[round(v / 100) for v in c] for c in centres[2::3]])
