"""TG7 (27/12) : les platanes d'alignement des avenues et boulevards (référence : boulevard Victor-Hugo, Nice). Python pur, sans Unreal.

Des deux côtés, à 1,15 m de la bordure, tous les 10,5 m : jamais dans un carrefour, devant une porte, sous un lampadaire, contre un feu ou un
abribus, ni sur un lieu de rendez-vous. Le tronc est une « casse » du jeu (Cassables.csv) : une voiture le heurte, un piéton de la police le
contourne sans que les chemins changent. Lit l'inventaire de la ville (Saved/Claude/TV5/apres.json, relever_quartiers.py) et écrit
Saved/Claude/TG7/alignements.json : [modèle, x, y, z, lacet, échelle]. Le lacet tourne la voûte (+X du modèle) vers la rue.
"""
import csv
import json
import math
import os
import random
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(os.path.dirname(ICI))
sys.path.insert(0, os.path.join(R, "Tools", "ville_neuve"))
sys.dont_write_bytecode = True
import plan as P  # noqa: E402

PAS, BORD = 10.5, 1.15
TYPES = {"AVENUE": 1.0, "BOULEVARD": 1.0, "QUAI_HAUT": 1.0}
v = P.Plan()
rng = random.Random(2712)
G = {}


def ranger(genre, x, y, r):
    G.setdefault((int(x // 15), int(y // 15)), []).append((genre, x, y, r))


def pres(x, y, d_max=15):
    cx, cy = int(x // 15), int(y // 15)
    for a in (cx - 1, cx, cx + 1):
        for b in (cy - 1, cy, cy + 1):
            yield from G.get((a, b), ())


# ce qui est déjà en ville, et la distance à garder avec un tronc
GARDE = (("SM_NAT_Buisson", 1.0), ("SM_NAT_", 7.5), ("SM_OBJ_Lampadaire", 3.4), ("SM_OBJ_Abribus", 4.5), ("SM_OBJ_Banc", 1.4), ("SM_OBJ_Kiosque", 5.0),
         ("SM_OBJ_Colonne", 3.0), ("SM_OBJ_Terrasse", 1.8), ("SM_OBJ_Range", 1.6), ("SM_OBJ_Fosse", 0.0), ("SM_OBJ_Potelet", 0.7), ("SM_OBJ_", 1.2),
         ("SM_VN_Mob_Feu", 5.0), ("SM_VN_Mob_Pann", 2.2), ("SM_VN_Mob", 1.4), ("SM_VN_Arbre", 7.5), ("SM_", 1.2))
for g in json.load(open(os.path.join(R, "Saved/Claude/TV5/apres.json"), encoding="utf-8")):
    if not g["visible"]:
        continue
    d = next((k for n, k in GARDE if g["sm"].startswith(n)), 0)
    if "feu" in g["sm"].lower() or "TrafficLight" in g["sm"] or "StreetSign" in g["sm"]:
        d = max(d, 4.5)
    if d:
        for p in g["pos"]:
            ranger(g["sm"], p[0], p[1], d)
for f, r in (("Partie/AiresRDV.csv", 8.0), ("Partie/SortiesVille.csv", 8.0), ("VilleNeuve/PointsApparition.csv", 3.0), ("VilleNeuve/Lieux_VilleNeuve.csv", 6.0),
             ("VilleNeuve/Distributeurs_VilleNeuve.csv", 3.0), ("VilleNeuve/VoituresGarees_VilleNeuve.csv", 0.0)):
    for l in csv.DictReader(open(os.path.join(R, "Data", f), encoding="utf-8-sig")):
        if l.get("x_m") and r:
            ranger(f, float(l["x_m"]), float(l["y_m"]), r)
AUTRES = [(a, b, t.type.largeur / 2, t.nom) for t in v.troncons for a, b in zip(t.points, t.points[1:])]
GR = {}
for s in AUTRES:
    for cx in range(int(min(s[0][0], s[1][0]) - 25) // 25, int(max(s[0][0], s[1][0]) + 25) // 25 + 1):
        for cy in range(int(min(s[0][1], s[1][1]) - 25) // 25, int(max(s[0][1], s[1][1]) + 25) // 25 + 1):
            GR.setdefault((cx, cy), []).append(s)


def d_seg(p, a, b):
    l2 = (b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2 or 1e-9
    k = max(0, min(1, ((p[0] - a[0]) * (b[0] - a[0]) + (p[1] - a[1]) * (b[1] - a[1])) / l2))
    return math.dist(p[:2], (a[0] + k * (b[0] - a[0]), a[1] + k * (b[1] - a[1])))


sortie, refus = [], {}
for t in v.troncons:
    ty = t.type
    if ty.nom not in TYPES or t.niveau != "SOL":
        continue
    chaussee = ty.terre_plein / 2 + ty.voies * ty.largeur_voie
    if ty.nom == "QUAI_HAUT":
        chaussee = ty.voies * ty.largeur_voie
    s = P.longueurs(t.points)
    for cote in (1, -1):
        k = 6.0
        while k < s[-1] - 6.0:
            j = max(i for i in range(len(s)) if s[i] <= k)
            j = min(j, len(s) - 2)
            a, b = t.points[j], t.points[j + 1]
            u = (k - s[j]) / ((s[j + 1] - s[j]) or 1.0)
            n = math.dist(a, b) or 1.0
            dx, dy = (b[0] - a[0]) / n, (b[1] - a[1]) / n
            x = a[0] + (b[0] - a[0]) * u - dy * cote * (chaussee + BORD)
            y = a[1] + (b[1] - a[1]) * u + dx * cote * (chaussee + BORD)
            motif = None
            for a2, b2, demi, nom in GR.get((int(x // 25), int(y // 25)), ()):
                if nom != t.nom and d_seg((x, y), a2, b2) < demi + 5.0:
                    motif = "carrefour"
                    break
            if not motif:
                for genre, gx, gy, r in pres(x, y):
                    if math.hypot(x - gx, y - gy) < r:
                        motif = "deja " + genre.split("_")[1] if genre.startswith("SM_") else genre
                        break
            if motif:
                refus[motif] = refus.get(motif, 0) + 1
                k += 1.5                                          # on glisse un peu plus loin plutôt que de laisser un trou
                continue
            lacet = math.degrees(math.atan2(-dx * cote, dy * cote))   # +X du modèle vers l'axe de la rue
            m = "Platane_D" if rng.random() < 0.55 else "Platane_E"
            sortie.append([m, round(x, 3), round(y, 3), round(v.relief.hauteur((x, y)), 3), round(lacet + rng.uniform(-28, 28), 1), round(rng.uniform(0.86, 1.04), 3), t.nom])
            ranger("SM_neuf", x, y, 8.0)
            k += PAS
par = {}
for e in sortie:
    par[e[6]] = par.get(e[6], 0) + 1
os.makedirs(os.path.join(R, "Saved/Claude/TG7"), exist_ok=True)
json.dump(sortie, open(os.path.join(R, "Saved/Claude/TG7/alignements.json"), "w"))
print(len(sortie), "platanes ;", par)
print("refus", sorted(refus.items(), key=lambda e: -e[1])[:12])
