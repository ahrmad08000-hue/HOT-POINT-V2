"""08.2 (07/12, session Developpement) : ecrit Data/VilleNeuve/PointsApparition.csv d'apres le plan des routes.

  python -I -B Tools/ville_neuve/points_apparition.py

Voleurs (VOLEUR_REAPPARITION) : sur le trottoir des rues au sol (cote de la chaussee + 1,5 m), un candidat tous les 30 m,
route_x/y : le point de la chaussee a cote (le serveur compare les deux sols : la ville a du relief) ; garde s'il est a 60 m au moins du bord de la ville et a 40 m au moins des points deja gardes ; le quartier est lu dans
Quartiers.csv. Les points de depart (VOLEUR_DEPART) : 16 d'entre eux, choisis les plus eloignes les uns des autres.
Police (POLICE_COMMISSARIAT) : 8 points dans la salle du commissariat creux (fiche 08 (u), 10/12), avec les etapes de ses
3 sorties (CHEMIN_COMMISSARIAT) et les yeux du trottoir (VUE_COMMISSARIAT) que controle HotPoint.Monde.Commissariat. Le serveur pose les points au depart et cherche le sol (HotPointPointsApparition).
"""
import csv
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commissariat_pose as CP  # noqa: E402

sys.stdout.reconfigure(encoding="utf-8")
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VN = os.path.join(RACINE, "Data", "VilleNeuve")
PAS_M, ECART_M, BORD_M = 30.0, 40.0, 60.0
Z_SALLE = 0.14  # sol de la salle du commissariat (m), lu dans l'editeur (commissariat_unreal.releve)
# (x, y, dedans) ; fiche 08 (t) : accueil x -149,4 ... -142 (porte de l'accueil y 333 ... 335, comptoir x -145,4 ... -144,6 et
# y 340 ... 352) ; couloir de service x -133 ... -129,4 (passage y 345 ... 347)
CHEMINS_COMMISSARIAT = {
    "AVANT": [(-141.0, 334.0, True), (-143.0, 334.0, True), (-147.5, 338.0, True), (-147.5, 346.0, True), (-151.5, 346.0, False)],
    "COUR": [(-141.0, 334.0, True), (-143.0, 334.0, True), (-143.5, 355.0, True), (-144.4, 359.0, True), (-144.4, 363.0, False)],
    "SERVICE": [(-134.0, 346.0, True), (-132.0, 346.0, True), (-131.2, 338.0, True), (-127.5, 338.0, False)],
}
VUES_COMMISSARIAT = [(-152.0, 346.0), (-152.0, 342.0), (-152.0, 350.0), (-126.5, 338.0), (-126.5, 334.0), (-126.5, 342.0),
                     (-144.4, 364.0), (-141.0, 364.0), (-148.0, 364.0)]


def dans(poly, x, y):
    r = False
    j = len(poly) - 1
    for i in range(len(poly)):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi + 1e-12) + xi:
            r = not r
        j = i
    return r


def main():
    g = json.load(open(os.path.join(VN, "Graphe_VilleNeuve.json"), encoding="utf-8"))
    largeurs = {}
    for a in g["aretes"]:
        largeurs[a["troncon"]] = max(largeurs.get(a["troncon"], 0.0), a["largeur"])
    quartiers = []
    with open(os.path.join(VN, "Quartiers.csv"), encoding="utf-8") as f:
        for l in csv.DictReader(f):
            quartiers.append((l["Name"], [tuple(float(v) for v in p.split(":")) for p in l["polygone"].split("|")]))
    tous = [p for t in g["troncons"] for p in t["points"]]
    xmin, xmax = min(p[0] for p in tous), max(p[0] for p in tous)
    ymin, ymax = min(p[1] for p in tous), max(p[1] for p in tous)
    # le commissariat et sa cour : aucun point voleur a moins de 150 m (regle de la reapparition)
    commissariat = CP.pose()
    tour = commissariat[2]
    candidats = []
    for t in g["troncons"]:
        if t["niveau"] != "SOL" or t["nom"] not in largeurs:
            continue
        demi = largeurs[t["nom"]] * 0.5 - 1.5
        pts = t["points"]
        s = 0.0
        prochain = PAS_M * 0.5
        for (x0, y0, z0), (x1, y1, z1) in zip(pts, pts[1:]):
            d = math.hypot(x1 - x0, y1 - y0)
            while d > 0 and prochain <= s + d:
                u = (prochain - s) / d
                x, y, z = x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, z0 + (z1 - z0) * u
                nx, ny = -(y1 - y0) / d, (x1 - x0) / d
                cote = 1 if len(candidats) % 2 == 0 else -1
                lacet = math.degrees(math.atan2(y1 - y0, x1 - x0))
                candidats.append((x + nx * demi * cote, y + ny * demi * cote, z, lacet, x, y))
                prochain += PAS_M
            s += d
    gardes = []
    for x, y, z, lacet, rx, ry in candidats:
        if min(x - xmin, xmax - x, y - ymin, ymax - y) < BORD_M:
            continue
        if math.hypot(x - commissariat[0], y - commissariat[1]) < 150.0:
            continue
        if any(math.hypot(x - a[0], y - a[1]) < ECART_M for a in gardes):
            continue
        q = next((n for n, p in quartiers if dans(p, x, y)), "")
        if not q:
            continue   # hors des quartiers : corniche, abords, hors de la ville
        gardes.append((x, y, z, lacet, q, rx, ry))
    # departs : les 24 les plus eloignes les uns des autres (le premier : le plus au nord)
    departs = [max(range(len(gardes)), key=lambda i: gardes[i][0])]
    while len(departs) < 24 and len(departs) < len(gardes):
        departs.append(max((i for i in range(len(gardes)) if i not in departs),
                           key=lambda i: min(math.hypot(gardes[i][0] - gardes[j][0], gardes[i][1] - gardes[j][1]) for j in departs)))
    lignes = []
    for n, i in enumerate(departs):
        x, y, z, lacet, q, rx, ry = gardes[i]
        lignes.append(("VOL_DEPART_%02d" % (n + 1), "VOLEUR_DEPART", x, y, z, lacet, q, rx, ry))
    for n, (x, y, z, lacet, q, rx, ry) in enumerate(gardes):
        lignes.append(("VOL_REAP_%03d" % (n + 1), "VOLEUR_REAPPARITION", x, y, z, lacet, q, rx, ry))
    # police : cour du commissariat (COMMISSARIAT_1_COUR, -143,4 ; 376,0 ; 30 x 12 m, x vers le nord), 7 points le long du mur
    # deux rangs de 4 (essai du 07/12 : x -137 occupe par un objet, x -130,6 sur le talus) ; 7 places de policiers, 1 de reserve
    # 08.2 (10/12, fiche 08 (u)) : la salle du commissariat creux (x -142 ... -133, y 331 ... 361). Deux rangs de 4 dans sa moitie
    # sud (y 339 ... 342,5) : la vue de la porte de service passe par le passage du couloir (y 345 ... 347) et ne voit que y > 345 ;
    # celle des portes avant et de la cour passe par la porte de l'accueil (y 333 ... 335) et ne voit que y < 335. Tournes vers le
    # passage du couloir de service. z : sol de la salle (lu dans l'editeur, releve du 10/12) ; le serveur cherche le sol depuis 2 m
    # au-dessus (quartier en _SALLE), sous le plafond.
    for n in range(8):
        lignes.append(("POL_COMM_%d" % (n + 1), "POLICE_COMMISSARIAT", *CP.monde(-140.5 + (n % 4) * 2.0, 339.0 + (n // 4) * 3.5), Z_SALLE, tour,
                       "COMMISSARIAT_SALLE", None, None))
    # etapes de chaque sortie (CHEMIN_<SORTIE>_<n>) : chemin a angles doux, au large du comptoir et des cloisons ; la derniere dehors
    for nom, etapes in CHEMINS_COMMISSARIAT.items():
        for n, (x, y, dedans) in enumerate(etapes):
            lignes.append(("CHEMIN_%s_%d" % (nom, n + 1), "CHEMIN_COMMISSARIAT", *CP.monde(x, y), Z_SALLE, tour,
                           "COMMISSARIAT_SALLE" if dedans else "COMMISSARIAT_DEHORS", None, None))
    # yeux d'un voleur sur le trottoir ou dans la cour, face a chaque porte et de biais (3 par porte)
    for n, (x, y) in enumerate(VUES_COMMISSARIAT):
        lignes.append(("VUE_COMM_%d" % (n + 1), "VUE_COMMISSARIAT", *CP.monde(x, y), Z_SALLE, tour, "COMMISSARIAT_DEHORS", None, None))
    with open(os.path.join(VN, "PointsApparition.csv"), "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "type", "x_m", "y_m", "z_m", "lacet_deg", "quartier", "route_x_m", "route_y_m"])
        for l in lignes:
            w.writerow([l[0], l[1], "%.1f" % l[2], "%.1f" % l[3], "%.2f" % l[4], "%.0f" % l[5], l[6]] + (["%.1f" % l[7], "%.1f" % l[8]] if l[7] is not None else ["", ""]))
    par_q = {}
    for x, y, z, lacet, q, rx, ry in gardes:
        par_q[q] = par_q.get(q, 0) + 1
    print("voleurs : %d points (%d departs) ; police : 8 (salle) ; bords x %.0f..%.0f y %.0f..%.0f ; par quartier %s" % (
        len(gardes), len(departs), xmin, xmax, ymin, ymax, par_q))


if __name__ == "__main__":
    main()
