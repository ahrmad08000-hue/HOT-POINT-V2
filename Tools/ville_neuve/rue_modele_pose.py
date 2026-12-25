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


def lineaire(h):
    return [(int(h[i:i + 2], 16) / 255.0) ** 2.2 for i in (1, 3, 5)]


PIERRES = ["#EAD7B0", "#E4D0A6", "#F0E0C2", "#E8D4AE"]
EPAIS = 0.31                       # la façade de pierre devant le mur nu : la profondeur d'une fenêtre du kit


def facades(g):
    """Les pans de mur nus des coins d'îlots (pans.json) reçoivent une vraie façade de pierre : soubassement, fenêtres, corniche."""
    morceaux = []                                         # deux murs alignés mais séparés : deux façades
    for q in lire("pans"):
        run = []
        bas = min(v[0] for v in q["tranches"].values())          # une tranche qui ne descend pas au sol : une devanture est devant, on n'y touche pas
        for u in sorted(float(u) for u, v in q["tranches"].items() if v[0] < bas + 2.5) + [1e9]:
            if run and u - run[-1] > 0.6:
                if run[-1] - run[0] >= 6.0:
                    morceaux.append(dict(q, tranches={str(v): q["tranches"][str(v)] for v in run}))
                run = []
            run.append(u)
    for k, q in enumerate(morceaux):
        us = sorted(float(u) for u in q["tranches"])
        (ox, oy, z0), (nx, ny) = q["o"], q["n"]
        tx, ty = -ny, nx                                  # u croît vers t ; l'axe X des pièces va vers -t
        lacet = math.degrees(math.atan2(ny, nx)) - 90.0
        haut_de = lambda a, b: min(q["tranches"][str(u)][1] for u in us if a <= u <= b)  # noqa: E731
        base = min(v[0] for v in q["tranches"].values()) - 0.5
        a, b = us[0] - 0.25, us[-1] + 0.25
        n = max(1, round((b - a) / 3.0))
        ex = (b - a) / (3.0 * n)
        plein = sorted(v[1] for v in q["tranches"].values())[len(us) // 2] + 0.4
        niveaux = max(2, round((plein - base - 0.24) / 3.1))
        ez = (plein - base - 0.24) / (3.1 * niveaux)
        mur, accent = lineaire(PIERRES[k % 4]), BLEUS[k % 3]

        def poser(genre, u, z, e=(1.0, 1.0, 1.0), av=EPAIS, tour=0.0):
            g[genre].append([(ox + tx * u + nx * av) * 100, (oy + ty * u + ny * av) * 100, z * 100, lacet + tour, *e] + mur + list(accent)
                            + [0.30, round(rng.random(), 3)])
        for i in range(n):
            u = b - i * 3.0 * ex
            sommet = haut_de(u - 3.0 * ex + 0.3, u - 0.3) + 0.4
            nb = min(niveaux, int((sommet - base - 0.24) / (3.1 * ez) + 0.12))
            poser("socle", u, base - 1.8, (ex, 1.0, 1.0))
            for j in range(nb):
                genre = "plein" if j == 0 or (i + j + k) % 3 == 2 else "volets" if (i + k) % 2 == 0 else "fenetre"
                poser(genre, u, base + j * 3.1 * ez, (ex, 1.0, ez))
                if genre != "plein" and (i * 5 + j * 3 + k) % 4 == 0:
                    poser("bac_fenetre", u - 1.5 * ex, base + (j * 3.1 + 0.85) * ez, av=EPAIS + 0.16)
            poser("corniche", u, base + nb * 3.1 * ez, (ex, 1.0, 1.0))
        h = niveaux * 3.1 * ez
        # les deux tranches : le mur uni ferme les 31 cm entre la façade et l'ancien mur
        poser("cote", b, base, (EPAIS, 1.0, h), av=0.0, tour=90.0)
        poser("cote", a, base, (EPAIS, 1.0, h), av=EPAIS, tour=-90.0)


def muret(g):
    """cible_3, à droite : mur de soutènement et grille de fer le long du jardin (la palissade est 6 m derrière ; passage libre avant 113 m)."""
    s = 113.5
    while s < 136.0:
        l = ligne(s + 1.5)
        nx, ny = l["u"][1], -l["u"][0]                     # vers la rue
        x, y = l["x"] - nx * 3.55, l["y"] - ny * 3.55
        z = min(ici(v, 3.4)[2] for v in (s, s + 1.5, s + 3.0)) - 0.12
        lacet = math.degrees(math.atan2(ny, nx)) - 90.0
        ux, uy = math.cos(math.radians(lacet)), math.sin(math.radians(lacet))
        p = lambda dz: [(x - ux * 1.5) * 100, (y - uy * 1.5) * 100, (z + dz) * 100, lacet, 1.0, 1.0, 1.0] + lineaire("#E4D0A6") + list(BLEUS[0]) + [0.3, 0.5]  # noqa: E731
        g["mur"].append(p(0.0))
        g["grille"].append(p(1.5))
        if int(s * 2) % 2 == 1 or rng.random() < 0.5:
            g["lierre"].append(pose(x + ux * rng.uniform(-1.4, 0.2) + nx * 0.02, y + uy * -0.6 + ny * 0.02, z + 0.55, lacet, 0.95, ez=0.75))
        for _ in range(2):
            a, b, _z = ici(s + rng.uniform(0, 3), rng.uniform(5.2, 6.8))
            g["arbuste"].append([a * 100, b * 100, _z * 100 - 5, rng.uniform(0, 360), 1.15, 1.15, 1.25])
        s += 3.0


def main():
    g = {"plein": [], "volets": [], "fenetre": [], "socle": [], "corniche": [], "cote": [], "bac_fenetre": [], "mur": [], "grille": [], "arbuste": [], "scooter": [], "sol": [pose(*O, 0.0)], "vif": [pose(*O, 0.0)], "lierre": [], "pot": [], "bac": [], "arbre": []}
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
            if m[3].startswith("SM_VN_Bat") and i % 4 == 0:
                continue                                  # la nouvelle façade de pierre reste visible entre les plantes
            etages = 1 if not haut or haut[3] not in AVEUGLES else 3
            for k in range(etages):
                if k and rng.random() < 0.13 * k:
                    break
                dec = -0.8 * e + rng.uniform(-0.25, 0.25)
                av = EPAIS + 0.03 if m[3].startswith("SM_VN_Bat") else 0.0
                g["lierre"].append(pose(x + ux * dec + m[1] * av, y + uy * dec + m[2] * av, l["z"] + 0.05 + k * 2.15 * e, lacet, e))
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
    facades(g)
    muret(g)
    for s, d, tour in ((105.0, -3.75, 8.0), (49.3, 3.3, 172.0)):
        x, y, z = ici(s, d)
        l = ligne(s)
        g["scooter"].append([x * 100, y * 100, z * 100 + 1.2, math.degrees(math.atan2(l["u"][1], l["u"][0])) + tour, 1.0, 1.0, 1.0])
    scooters = sorted(a.get_actor_label() for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
                      if "scooter" in a.get_actor_label().lower())
    unreal.log_warning(f"TG1 scooters de la carte : {scooters[:5]}")
    solide = lambda n: dict(maillage=P + n, ombre=True, collision=True)  # noqa: E731
    genres = {"plein": solide("Pierre_Plein"), "volets": solide("Pierre_Fenetre_Volets"), "fenetre": solide("Pierre_Fenetre"), "socle": solide("Pierre_Socle"),
              "corniche": solide("Pierre_Corniche"), "cote": solide("Mur_Uni"), "mur": solide("Mur_Soutenement"), "grille": solide("Grille_Fer"),
              "bac_fenetre": dict(maillage=P + "Bac_Fenetre", ombre=True), "arbuste": dict(modele="VN_Arbre_Arbuste", ombre=True), "scooter": dict(modele=scooters[0], ombre=True, collision=True), "sol": dict(maillage=P + "RM_Sol"), "vif": dict(maillage=P + "RM_Vivant"), "lierre": dict(maillage=P + "Lierre", ombre=True),
              "pot": dict(maillage=P + "Pot_Fleurs", ombre=True, collision=True), "bac": dict(maillage=P + "Bac_Plantes", ombre=True, collision=True),
              "arbre": dict(modele="VN_Arbre_Platane_pack_v3", ombre=True)}
    r = instances.appliquer(unreal, "VN_RueModele", {k: dict(genres[k], poses=v) for k, v in g.items()})
    unreal.log_warning(f"TG1 pose : { {k: len(v) for k, v in g.items()} } {str(r)[:300]}")


main()
