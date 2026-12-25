"""Les 8 emplacements des médecins clandestins (GAME_DESIGN.md section 9 bis, créateur 10/12 ; demande du chef, 10/12).

  python -I -B Tools/ville_neuve/medecins.py

Écrit Data/VilleNeuve/Medecins_VilleNeuve.csv : 8 portes d'arrière-boutique ou de garage, choisies dans Batiments_VilleNeuve.csv.
Règles (décidées le 10/12, repères : les planques et contacts de GTA Online, les « safehouses » de Payday 2, au bout d'une rue
où l'on se gare) :
  - un bâtiment ordinaire (rez-de-chaussée BOUTIQUE : l'arrière-boutique ; ENTREPOT : le garage), jamais un lieu du jeu ;
  - sa porte à moins de 6 m du bord d'une voie au sol où passe une voiture (rue, avenue, boulevard, route, ruelle d'au moins
    3,5 m de chaussée ; trottoir compris) : on y arrive en voiture et on repart ; un garage (entrepôt du port) a sa cour
    devant, jusqu'à 15 m ;
  - à 250 m au moins du commissariat (≈ 20 s de voiture : la police qui réapparaît n'y campe pas ; 400 m vidait tout le
    nord de la ville, qui n'aurait eu aucun médecin), à 60 m au moins de tout lieu à braquer (pas
    collé à un braquage en cours ; 120 m n'en laissait que 45 sur 846), à 40 m au moins du bord de la ville ;
  - répartis : un par quartier au plus, puis chacun le plus loin possible des autres (tirage du plus éloigné) : où qu'il
    tombe, un voleur a un médecin pas trop loin, et les 3 tirés par partie ne sont pas collés.
Colonnes : celles de Data/Partie/MedecinsEmplacements.csv (Équilibrage 2) + route_x_m, route_y_m (où la voiture s'arrête),
batiment et secteur (NORD : y > 150 ; OUEST : x < -250 ; EST). Tirer les 3 médecins d'une partie un par secteur : le pire
trajet d'une rue au médecin le plus proche tombe de 1478 m (3 au hasard parmi 8) à 1180 m ; médiane 781 m (mesure du 10/12).
"""
import csv
import json
import math
import os
import sys

sys.stdout.reconfigure(encoding="utf-8")
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VN = os.path.join(RACINE, "Data", "VilleNeuve")
with open(os.path.join(VN, "Lieux_VilleNeuve.csv"), encoding="utf-8-sig") as _f:
    COMMISSARIAT = next((float(l["x_m"]), float(l["y_m"])) for l in csv.DictReader(_f) if l["type"] == "COMMISSARIAT")
D_COMMISSARIAT, D_LIEU, D_BORD, D_RUE, D_COUR = 250.0, 60.0, 40.0, 6.0, 15.0
NOMBRE = 8
TYPES = ("RUE", "PETITE_RUE", "AVENUE", "BOULEVARD", "ROUTE", "RUELLE")  # ruelle : l'arrière-boutique typique, si une voiture y passe


def dans(poly, x, y):
    r, j = False, len(poly) - 1
    for i in range(len(poly)):
        (xi, yi), (xj, yj) = poly[i], poly[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi + 1e-12) + xi:
            r = not r
        j = i
    return r


def proche_segment(p, a, b):
    ax, ay, bx, by = a[0], a[1], b[0], b[1]
    dx, dy = bx - ax, by - ay
    t = max(0.0, min(1.0, ((p[0] - ax) * dx + (p[1] - ay) * dy) / (dx * dx + dy * dy + 1e-12)))
    q = (ax + t * dx, ay + t * dy)
    return math.hypot(p[0] - q[0], p[1] - q[1]), q


def main():
    g = json.load(open(os.path.join(VN, "Graphe_VilleNeuve.json"), encoding="utf-8"))
    largeur = {}
    for a in g["aretes"]:
        if a["niveau"] == "SOL" and a["type"] in TYPES and a["chaussee"] >= 3.5:
            largeur[a["troncon"]] = max(largeur.get(a["troncon"], 0.0), a["largeur"])
    rues = [(t["points"], largeur[t["nom"]]) for t in g["troncons"] if t["nom"] in largeur]
    tous = [p for t in g["troncons"] for p in t["points"]]
    xmin, xmax = min(p[0] for p in tous), max(p[0] for p in tous)
    ymin, ymax = min(p[1] for p in tous), max(p[1] for p in tous)
    quartiers = []
    with open(os.path.join(VN, "Quartiers.csv"), encoding="utf-8") as f:
        for l in csv.DictReader(f):
            quartiers.append((l["Name"], [tuple(float(v) for v in p.split(":")) for p in l["polygone"].split("|")]))
    with open(os.path.join(VN, "Lieux_VilleNeuve.csv"), encoding="utf-8") as f:
        lieux = [(float(l["x_m"]), float(l["y_m"])) for l in csv.DictReader(f)]
    candidats = []
    with open(os.path.join(VN, "Batiments_VilleNeuve.csv"), encoding="utf-8") as f:
        for b in csv.DictReader(f):
            if b["rdc"] not in ("BOUTIQUE", "ENTREPOT") or b["lieu"] or b["usage"] in ("LIEU",):
                continue
            p = (float(b["porte_x_m"]), float(b["porte_y_m"]))
            if math.dist(p, COMMISSARIAT) < D_COMMISSARIAT or any(math.dist(p, l) < D_LIEU for l in lieux):
                continue
            if min(p[0] - xmin, xmax - p[0], p[1] - ymin, ymax - p[1]) < D_BORD:
                continue
            meilleur = None
            for pts, larg in rues:
                for a, c in zip(pts, pts[1:]):
                    d, q = proche_segment(p, a, c)
                    bord = d - larg / 2
                    if meilleur is None or bord < meilleur[0]:
                        meilleur = (bord, q, d, larg)
            if meilleur is None or meilleur[0] > (D_COUR if b["rdc"] == "ENTREPOT" else D_RUE):
                continue
            bord, q, d, larg = meilleur
            # la voiture s'arrête sur la chaussée, à 2 m de son bord, en face de la porte
            k = (d - (larg / 2 - 2.0)) / max(d, 1e-6)
            arret = (p[0] + (q[0] - p[0]) * k, p[1] + (q[1] - p[1]) * k)
            quartier = next((n for n, poly in quartiers if dans(poly, *p)), "?")
            candidats.append(dict(b=b["Name"], quartier=quartier, x=p[0], y=p[1], z=float(b["z_m"]),
                                  lacet=float(b["porte_lacet_deg"]), rdc=b["rdc"], arret=arret))
    # tirage du plus éloigné, un par quartier au plus ; départ : le plus loin du commissariat
    choisis = [max(candidats, key=lambda c: math.dist((c["x"], c["y"]), COMMISSARIAT))]
    while len(choisis) < NOMBRE:
        pris = {c["quartier"] for c in choisis}
        reste = [c for c in candidats if c["quartier"] not in pris] or [c for c in candidats if c not in choisis]
        choisis.append(max(reste, key=lambda c: min(math.dist((c["x"], c["y"]), (o["x"], o["y"])) for o in choisis)))
    with open(os.path.join(VN, "Medecins_VilleNeuve.csv"), "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "quartier", "x_m", "y_m", "z_m", "lacet_deg", "description", "route_x_m", "route_y_m", "batiment", "secteur"])
        for n, c in enumerate(choisis):
            genre = "garage" if c["rdc"] == "ENTREPOT" else "arrière-boutique"
            w.writerow(["MEDECIN_%02d" % (n + 1), c["quartier"], "%.1f" % c["x"], "%.1f" % c["y"], "%.2f" % c["z"],
                        "%.0f" % c["lacet"], "%s (porte de %s, voiture en %.0f ; %.0f)" % (genre.capitalize(), c["b"], *c["arret"]),
                        "%.1f" % c["arret"][0], "%.1f" % c["arret"][1], c["b"],
                        "NORD" if c["y"] > 150 else ("OUEST" if c["x"] < -250 else "EST")])
    ecart = min(math.dist((a["x"], a["y"]), (b["x"], b["y"])) for a in choisis for b in choisis if a is not b)
    print("candidats %d ; choisis %d ; quartiers %s ; écart mini %.0f m ; commissariat mini %.0f m" % (
        len(candidats), len(choisis), sorted({c["quartier"] for c in choisis}), ecart,
        min(math.dist((c["x"], c["y"]), COMMISSARIAT) for c in choisis)))


if __name__ == "__main__":
    main()
