"""TG1 : la rue modèle dans la carte (acteur VN_RueModele) : sol pavé (Tools/facades/rue_modele.py), lierre sur les murs aveugles, arbres
dans les renfoncements, pots et bacs au pied des murs. Éditeur ouvert (MCP). Relançable : l'acteur est refait à chaque fois.
Lit Saved/Claude/TG1/sol.json, murs.json (modele_releve.py, modele_murs.py) et sol_bilan.json."""
import json
import math
import os
import random
import sys

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
if os.path.join(RACINE, "Tools", "ville_neuve") not in sys.path:
    sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
sys.modules.pop("instances", None)
import instances  # noqa: E402

D = os.path.join(RACINE, "Saved", "Claude", "TG1")
P = "/Game/VilleNeuve/Facades/Pieces/SM_FAC_"
lire = lambda n: json.load(open(os.path.join(D, n + ".json")))  # noqa: E731
SOL, MURS, O = lire("sol"), lire("murs"), lire("sol_bilan")["origine_m"]
L, NOMS = SOL["lignes"], MURS["noms"]
rng = random.Random(25)
MUR = {(m[0], m[1], m[2]): (m[3], m[4], m[5], NOMS[m[6]]) for m in MURS["murs"]}
AVEUGLES = ("SM_VN_Batiments_10", "SM_FAC_Mur_Uni", "SM_FAC_RDC_Plein")
BLEUS = [(0.05, 0.11, 0.33), (0.07, 0.16, 0.37), (0.035, 0.09, 0.26)]


def ligne(s):
    return L[min(len(L) - 1, int(round(s / SOL["pas_s"])))]


def ici(s, d):
    l = ligne(s)
    x, y = l["x"] - l["u"][1] * d, l["y"] + l["u"][0] * d
    j = int(round((d + SOL["demi"]) / SOL["pas_d"]))
    h = l["h"][j] if 0 <= j < len(l["h"]) else None
    z = h[0] if h and NOMS_SOL[h[1]].startswith("SM_VN_Sol") else l["z"] + 0.12
    return x, y, z


NOMS_SOL = SOL["noms"]


def donnees(accent=(0.05, 0.11, 0.33)):
    return [1.0, 1.0, 1.0] + list(accent) + [0.1, round(rng.random(), 3)]


def pose(x, y, z, lacet, e=1.0, ez=None, accent=(0.05, 0.11, 0.33)):
    return [x * 100, y * 100, z * 100, lacet, e, e, ez or e] + donnees(accent)


def main():
    g = {"scooter": [], "sol": [pose(*O, 0.0)], "vif": [pose(*O, 0.0)], "lierre": [], "pot": [], "bac": [], "arbre": []}
    # lierre : chaque mètre de mur aveugle à moins de 7 m de l'axe, sur deux ou trois hauteurs
    for cote in (1, -1):
        dernier = None
        for i in range(len(L)):
            s = i * SOL["pas_s"]
            m, haut = MUR.get((s, cote, 0.9)), MUR.get((s, cote, 4.5))
            if not m or m[3] not in AVEUGLES or m[0] > 7.0 or not ((47 if cote > 0 else 74) <= s <= 152):
                continue
            l = ligne(s)
            nx, ny = -l["u"][1] * cote, l["u"][0] * cote
            x, y = l["x"] + nx * m[0], l["y"] + ny * m[0]
            if dernier and math.dist(dernier, (x, y)) < 0.95:
                continue
            dernier = (x, y)
            lacet = math.degrees(math.atan2(m[2], m[1])) - 90.0
            e = rng.uniform(0.95, 1.25)
            ux, uy = math.cos(math.radians(lacet)), math.sin(math.radians(lacet))
            etages = 1 if not haut or haut[3] not in AVEUGLES else 5 if haut[3].startswith("SM_VN_Bat") else 3
            for k in range(etages):
                if k and rng.random() < 0.13 * k:
                    break
                dec = -0.8 * e + rng.uniform(-0.25, 0.25)
                g["lierre"].append(pose(x + ux * dec, y + uy * dec, l["z"] + 0.05 + k * 2.15 * e, lacet, e))
    # la palissade du jardin (107 à 137 m, à 10 m de l'axe) : couverte de lierre
    for i in range(107 * 2, 137 * 2, 3):
        m = MUR.get((i / 2, 1, 0.9))
        if m and m[3] == "SM_WoodenFence":
            l = ligne(i / 2)
            x, y = l["x"] - l["u"][1] * m[0], l["y"] + l["u"][0] * m[0]
            lacet = math.degrees(math.atan2(m[2], m[1])) - 90.0
            g["lierre"].append(pose(x, y, ici(i / 2, 6.9)[2], lacet, rng.uniform(1.0, 1.2), ez=rng.uniform(0.62, 0.80)))
    # arbres dans les renfoncements : ils débordent sur la rue (cible_3)
    for s, d, e in ((47.6, 3.35, 0.62), (74.7, -3.3, 0.70), (105.6, 3.4, 0.72), (146.5, -4.3, 0.66),
                    (86.6, -4.05, 0.60), (57.6, 4.0, 0.58), (110.2, -4.05, 0.62), (123.2, -4.1, 0.55)):      # ceux-ci sortent des jardinières
        x, y, z = ici(s, d)
        g["arbre"].append([x * 100, y * 100, z * 100 - 5, rng.uniform(0, 360), e, e, e])
    # pots et bacs : contre le mur, là où il n'y a ni marche ni jardinière
    for k, (s, cote) in enumerate(((79.5, -1), (81.0, -1), (88.8, -1), (90.2, -1), (97.2, -1), (98.4, -1), (115.5, -1), (117.0, -1),
                                   (123.5, -1), (127.5, -1), (129.0, -1), (134.5, -1), (138.5, -1), (50.5, 1), (79.6, 1), (92.4, 1), (103.5, 1))):
        m = MUR.get((round(s * 2) / 2, cote, 0.9))
        if not m or "Pierre" not in m[3] and "RDC" not in m[3]:
            unreal.log_warning(f"TG1 pot sauté : {s} {cote} {m}")
            continue
        x, y, z = ici(s, cote * (m[0] - 0.42))
        lacet = math.degrees(math.atan2(m[2], m[1])) - 90.0
        g["bac" if k % 3 == 1 else "pot"].append(pose(x, y, z + 0.012, lacet, rng.uniform(0.85, 1.1), accent=rng.choice(BLEUS)))
    for s, d, tour in ((105.0, -3.75, 8.0), (49.3, 3.3, 172.0)):
        x, y, z = ici(s, d)
        l = ligne(s)
        g["scooter"].append([x * 100, y * 100, z * 100 + 1.2, math.degrees(math.atan2(l["u"][1], l["u"][0])) + tour, 1.0, 1.0, 1.0])
    scooters = sorted(a.get_actor_label() for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
                      if "scooter" in a.get_actor_label().lower())
    unreal.log_warning(f"TG1 scooters de la carte : {scooters[:5]}")
    genres = {"scooter": dict(modele=scooters[0], ombre=True, collision=True), "sol": dict(maillage=P + "RM_Sol"), "vif": dict(maillage=P + "RM_Vivant"), "lierre": dict(maillage=P + "Lierre", ombre=True),
              "pot": dict(maillage=P + "Pot_Fleurs", ombre=True, collision=True), "bac": dict(maillage=P + "Bac_Plantes", ombre=True, collision=True),
              "arbre": dict(modele="VN_Arbre_Platane_pack_v3", ombre=True)}
    r = instances.appliquer(unreal, "VN_RueModele", {k: dict(genres[k], poses=v) for k, v in g.items()})
    unreal.log_warning(f"TG1 pose : { {k: len(v) for k, v in g.items()} } {str(r)[:300]}")


main()
