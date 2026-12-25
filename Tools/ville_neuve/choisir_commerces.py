"""TM3h : choisit les points visés des commerces de la ville neuve (fiche TASKS/TM3-ville-neuve.md, « TM3h, méthode de placement
des commerces », 07/11). Python pur :

  python -I -B Tools/ville_neuve/choisir_commerces.py            écrit Saved/Claude/TM3/commerces_proposes.csv (rien d'autre)
  python -I -B Tools/ville_neuve/choisir_commerces.py --ecrire   ajoute aussi les lignes à Data/VilleNeuve/LieuxPlan.csv

Méthode : des emprises candidates le long des rues du quartier voulu (au bord de la chaussée, à 1 m de recul, comme les pose
plan.py), gardées si l'emprise entière est dans un îlot bâtissable de la dernière maquette (Saved/Claude/TM3/blender/ilots.json),
si plan.py n'y voit aucun problème (autre route, fleuve, eau), loin des autres lieux et des repères, hors des perspectives gardées ;
puis, demande par demande, celle qui est la plus loin des commerces du même type (les bars-tabacs et cafés du centre : la plus
près d'une terrasse). Les points choisis sont les centres des emprises : plan.py --lieux les reposera au même endroit.
"""
import csv
import json
import math
import os
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import plan as P  # noqa: E402

RACINE = os.path.dirname(os.path.dirname(ICI))
ILOTS = os.path.join(RACINE, "Saved", "Claude", "TM3", "blender", "ilots.json")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3", "commerces_proposes.csv")

# (type, quartier, nombre, longueur_m, largeur_m, écart au même type m, condition) ; tailles : intérieurs de TM3i plus les murs
DEMANDES = [
    ("TABAC", "CENTRE", 1, 12, 9, 250, "terrasse"), ("TABAC", "CITE", 1, 12, 9, 250, ""), ("TABAC", "PORT", 1, 12, 9, 250, ""),
    ("TABAC", "VILLAGE", 1, 12, 9, 250, ""),
    ("BAR", "CENTRE", 1, 12, 9, 250, "corniche"), ("BAR", "CITE", 1, 12, 9, 250, ""), ("BAR", "PORT", 1, 12, 9, 250, ""),
    ("PHARMACIE", "CENTRE", 1, 13, 10, 250, ""), ("PHARMACIE", "CITE", 1, 13, 10, 250, ""),
    ("PHARMACIE", "RESIDENTIEL", 1, 13, 10, 250, ""),
    ("BOULANGERIE", "CENTRE", 2, 10, 9, 150, ""), ("BOULANGERIE", "RESIDENTIEL", 2, 10, 9, 150, ""),
    ("BOULANGERIE", "CITE", 1, 10, 9, 150, ""), ("BOULANGERIE", "VILLAGE", 1, 10, 9, 150, ""),
    ("BOULANGERIE", "VILLAS", 1, 10, 9, 150, ""), ("BOULANGERIE", "PORT", 1, 10, 9, 150, ""),
    ("SNACK", "CITE", 1, 10, 9, 250, ""), ("SNACK", "CENTRE", 1, 10, 9, 250, ""), ("SNACK", "PLAGE", 1, 10, 9, 250, "plage"),
    ("HYPERMARCHE", "COMMERCES", 3, 64, 44, 250, ""),
    # 07/11 : bâtiments utiles (fiche TM3, « bâtiments utiles ») : tours de bureaux vitrées où l'on entre, parkings à étages
    # 4 tours (TM3i S14, D17) : 1 au centre, 1 dans la zone commerciale, 2 dans le quartier d'affaires
    ("TOUR_BUREAUX", "CENTRE", 1, 30, 24, 300, ""), ("TOUR_BUREAUX", "COMMERCES", 1, 30, 24, 300, ""),
    ("TOUR_BUREAUX", "AFFAIRES", 2, 30, 24, 150, ""),
    ("PARKING", "CENTRE", 1, 40, 30, 400, ""), ("PARKING", "COMMERCES", 1, 40, 30, 400, ""),
]
TYPES_RUES = {"RUE", "PETITE_RUE", "AVENUE", "BOULEVARD", "QUAI_HAUT", "RUELLE"}
TYPES_RUES_CAMPAGNE = {"ROUTE"}                     # villas et village : des routes de colline
RECUL_M = 1.0
ECART_LIEU_M = 45.0                                 # d'un centre de lieu à l'autre (petits lieux)
ECART_REPERE_M = 35.0
PAS_M = 0.0                                         # tous les points pairs du tracé (ceux que plan.py essaie)
# perspectives gardées libres : la même liste que blender/batiments.py (PERSPECTIVES)
PERSPECTIVES = [((-454.0, -559.2), (-384.6, -657.1), 520.0, 32.0)]


def dans(p, poly):
    x, y = p
    c = False
    for i in range(len(poly)):
        (x1, y1), (x2, y2) = poly[i], poly[(i + 1) % len(poly)]
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1 + 1e-12) + x1:
            c = not c
    return c


def coins(p, regard, longueur, largeur):
    fx, fy = regard
    ax, ay = -fy, fx
    lo, pr = longueur / 2, largeur / 2
    return [(p[0] + ax * u + fx * v, p[1] + ay * u + fy * v) for u, v in ((-lo, -pr), (lo, -pr), (lo, pr), (-lo, pr))]


def bords(cs, n=8):
    return [(cs[i][0] + (cs[(i + 1) % 4][0] - cs[i][0]) * k / n, cs[i][1] + (cs[(i + 1) % 4][1] - cs[i][1]) * k / n)
            for i in range(4) for k in range(n)]


def dans_une_perspective(pts):
    for (x0, y0), (x1, y1), longueur, demi in PERSPECTIVES:
        d = math.hypot(x1 - x0, y1 - y0)
        ux, uy = (x1 - x0) / d, (y1 - y0) / d
        for (x, y) in pts:
            t = (x - x0) * ux + (y - y0) * uy
            if 120.0 < t < longueur and abs(-(x - x0) * uy + (y - y0) * ux) < demi + t * 0.06:
                return True
    return False


def lire(nom):
    with open(os.path.join(P.DATA if hasattr(P, "DATA") else os.path.join(RACINE, "Data", "VilleNeuve"), nom),
              encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def candidats(pl, ilots, quartier, longueur, largeur, condition):
    q = next(q_ for q_ in pl.quartiers if q_["Name"] == quartier)
    types = TYPES_RUES | (TYPES_RUES_CAMPAGNE if q["type"] in ("VILLAS", "VILLAGE") else set())
    polys = [[tuple(p) for p in i_["points"]] for i_ in ilots]
    sortie = []
    for t in pl.troncons:
        if t.type.nom not in types or t.niveau != "SOL" or t.type.nom in P.SANS_LIEU:
            continue
        if condition == "corniche" and t.route != "CORNICHE" and not t.nom.startswith("CORNICHE"):
            continue
        dernier = -1e9
        for j in range(2, len(t.points) - 1, 2):           # un point sur deux, comme plan.poser_lieux
            if t.s[j] - dernier < PAS_M:
                continue
            dernier = t.s[j]
            a, b = t.points[j - 1], t.points[j + 1]
            dx, dy = b[0] - a[0], b[1] - a[1]
            n = math.hypot(dx, dy) or 1.0
            gauche = (dy / n, -dx / n)
            for c in (1, -1):
                d = t.type.largeur / 2 + RECUL_M + largeur / 2
                p = (t.points[j][0] + gauche[0] * d * c, t.points[j][1] + gauche[1] * d * c)
                if not P.dans_polygone(p, q["poly"]):
                    continue
                regard = (-gauche[0] * c, -gauche[1] * c)
                cs = coins(p, regard, longueur, largeur)
                tour = bords(cs)
                # la plage n'a pas d'îlot : le snack de plage (GD §2) est une baraque sur le sable, au bord de la route
                if condition != "plage" and not any(all(dans(pt, poly) for pt in tour) for poly in polys if dans(p, poly)):
                    continue
                if dans_une_perspective(tour + [p]):
                    continue
                if pl.probleme_lieu(p, t.z[j], longueur, largeur, t):
                    continue
                sortie.append(dict(p=p, regard=regard, route=t.nom, z=t.z[j], coins=cs))
    return sortie


def separes(cs1, cs2, marge):
    """Deux rectangles séparés d'au moins marge (axe séparateur sur les côtés des deux)."""
    for cs in (cs1, cs2):
        for i in range(2):
            ex, ey = cs[i + 1][0] - cs[i][0], cs[i + 1][1] - cs[i][1]
            n = math.hypot(ex, ey)
            ux, uy = ex / n, ey / n
            a = [x * ux + y * uy for x, y in cs1]
            b = [x * ux + y * uy for x, y in cs2]
            if max(a) + marge <= min(b) or max(b) + marge <= min(a):
                return True
    return False


def main():
    ecrire = "--ecrire" in sys.argv
    types = next((a.split("=", 1)[1].split(",") for a in sys.argv if a.startswith("--types=")), None)   # seulement ces types
    quartiers = next((a.split("=", 1)[1].split(",") for a in sys.argv if a.startswith("--quartiers=")), None)
    pl = P.Plan()
    pl.analyser()                               # l'index des routes (cases) dont se sert probleme_lieu
    with open(ILOTS, encoding="utf-8") as f:
        ilots = json.load(f)
    lieux = lire("Lieux_VilleNeuve.csv")
    reperes = lire("Reperes_VilleNeuve.csv")
    mobilier = lire("Mobilier_VilleNeuve.csv")
    terrasses = [(float(m["x_m"]), float(m["y_m"])) for m in mobilier if m["type"] == "TERRASSE"]
    pris = []                                   # (type, p, coins) : lieux existants et choisis
    for l in lieux:
        lac = math.radians(float(l["lacet_deg"]))
        p = (float(l["x_m"]), float(l["y_m"]))
        pris.append((l["type"], p, coins(p, (math.cos(lac), math.sin(lac)), float(l["longueur_m"]), float(l["largeur_m"]))))
    points_reperes = [(float(r["x_m"]), float(r["y_m"])) for r in reperes]
    choisis, compte = [], {}
    for l in lieux:                             # la numérotation continue après les lieux qui existent déjà
        compte[l["type"]] = max(compte.get(l["type"], 0), int(l["Name"].rsplit("_", 1)[1]) if l["Name"].rsplit("_", 1)[1].isdigit() else 0)
    for typ, quartier, nombre, longueur, largeur, ecart, condition in DEMANDES:
        if (types and typ not in types) or (quartiers and quartier not in quartiers):
            continue
        cands = candidats(pl, ilots, quartier, longueur, largeur, condition)
        for _ in range(nombre):
            meilleur, note_m = None, None
            for c in cands:
                p = c["p"]
                if any(math.dist(p, r) < ECART_REPERE_M + max(longueur, largeur) / 2 for r in points_reperes):
                    continue
                if any(not separes(c["coins"], cs, 6.0) or math.dist(p, q) < ECART_LIEU_M for _, q, cs in pris):
                    continue
                meme = [math.dist(p, q) for t_, q, _ in pris if t_ == typ]
                if meme and min(meme) < ecart:
                    continue
                if condition == "terrasse" and terrasses:
                    note = -min(math.dist(p, t_) for t_ in terrasses)
                else:
                    note = min(meme + [math.dist(p, q) for _, q, _ in pris] + [2000.0]) if meme else \
                        min([math.dist(p, q) for _, q, _ in pris] + [2000.0])
                    note = min(note, 600.0)
                if note_m is None or note > note_m:
                    meilleur, note_m = c, note
            if meilleur is None:
                print(f"AUCUNE PLACE : {typ} en {quartier}")
                continue
            compte[typ] = compte.get(typ, 0) + 1
            nom = f"{typ}_{compte[typ]}"
            pris.append((typ, meilleur["p"], meilleur["coins"]))
            choisis.append(dict(Name=nom, type=typ, cible=f"{meilleur['p'][0]:.1f}:{meilleur['p'][1]:.1f}", recul_m="1",
                                longueur_m=str(longueur), largeur_m=str(largeur), quartier=quartier, route=meilleur["route"]))
            print(f"{nom:14s} {quartier:11s} ({meilleur['p'][0]:7.1f}, {meilleur['p'][1]:7.1f}) {meilleur['route']}")
    os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
    with open(SORTIE, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(choisis[0].keys()), lineterminator="\n")
        w.writeheader()
        w.writerows(choisis)
    print(f"{len(choisis)} commerces proposés -> {SORTIE}")
    if ecrire:
        chemin = os.path.join(RACINE, "Data", "VilleNeuve", "LieuxPlan.csv")
        with open(chemin, encoding="utf-8", newline="") as f:
            lignes = list(csv.DictReader(f))
            colonnes = list(lignes[0].keys())
        noms = {l["Name"] for l in lignes}
        for c in choisis:
            if c["Name"] in noms:
                continue
            lignes.append({k: c.get(k, "") for k in colonnes})
        with open(chemin, "w", encoding="utf-8", newline="") as f:
            w = csv.DictWriter(f, fieldnames=colonnes, lineterminator="\n")
            w.writeheader()
            w.writerows(lignes)
        print(f"LieuxPlan.csv : {len(lignes)} lignes")


if __name__ == "__main__":
    main()
