# T79 : les 24 lieux de rendez-vous du fourgon (Data/Partie/AiresRDV.csv) et les 3 routes de fuite (SortiesVille.csv), calcules depuis
# le plan des rues. A relancer quand le TRACE des rues change (pas l'habillage) :  python -I -B Tools/sortie/aires.py [--controle]
# Regles : rue calme (ruelle, petite rue, rue), loin d'un carrefour, au sol, bien repartis (chaque lieu est le plus loin des deja choisis).
import csv, json, math, sys
from pathlib import Path

RACINE = Path(__file__).resolve().parents[2]
VILLE, SORTIE = RACINE / "Data/VilleNeuve", RACINE / "Data/Partie"
NB, CALMES, LOIN_CARREFOUR, PAS = 24, ("RUELLE", "PETITE_RUE", "RUE"), 22.0, 6.0


def points(aretes, noeuds, troncons):
    """Un point tous les PAS metres sur les rues calmes, avec son type ; loin des deux bouts de chaque arete"""
    for a in aretes:
        if a["niveau"] != "SOL" or a["type"] not in CALMES or a["longueur"] < 2 * LOIN_CARREFOUR:
            continue
        pts = troncons[a["troncon"]]["points"]
        s, cible = 0.0, a["s_de"] + LOIN_CARREFOUR
        fin = min(a["s_a"], a["s_de"] + a["longueur"]) - LOIN_CARREFOUR
        for p, q in zip(pts, pts[1:]):
            d = math.dist(p[:2], q[:2])
            while d > 0 and s <= cible < s + d and cible <= fin:
                t = (cible - s) / d
                yield tuple(p[k] + (q[k] - p[k]) * t for k in range(3)) + (a["type"],)
                cible += PAS
            s += d


def quartiers():
    lus = []
    with open(VILLE / "Quartiers.csv", encoding="utf-8-sig", newline="") as f:
        for l in csv.DictReader(f):
            if l["polygone"] and l["type"] != "PARC":
                lus.append((l["Name"], l["titre"], [tuple(map(float, p.split(":")[:2])) for p in l["polygone"].split("|")]))
    return lus


def dedans(x, y, poly):
    ici = False
    for (x1, y1), (x2, y2) in zip(poly, poly[1:] + poly[:1]):
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1) + x1:
            ici = not ici
    return ici


def main():
    g = json.loads((VILLE / "Graphe_VilleNeuve.json").read_text(encoding="utf-8"))
    noeuds = {n["id"]: n for n in g["noeuds"]}
    tous = sorted(points(g["aretes"], noeuds, {t["nom"]: t for t in g["troncons"]}))
    if len(tous) < NB:
        sys.exit("pas assez de rues calmes")
    # le premier : le plus pres du milieu de la ville ; puis toujours le plus loin des deja choisis
    mx, my = (sum(p[k] for p in tous) / len(tous) for k in (0, 1))
    choisis = [min(tous, key=lambda p: math.dist(p[:2], (mx, my)))]
    while len(choisis) < NB:
        choisis.append(max(tous, key=lambda p: min(math.dist(p[:2], c[:2]) for c in choisis)))
    qs = quartiers()
    lignes = []
    for i, (x, y, z, genre) in enumerate(sorted(choisis, key=lambda p: (p[1], p[0]))):
        titre = next((t for _, t, poly in qs if dedans(x, y, poly)), "")
        lignes.append([f"AIRE_{i + 1:02d}", round(x, 1), round(y, 1), round(z, 1), genre, titre])
    # les routes de fuite : les noeuds de grande route les plus loin les uns des autres, au bord du plan
    larges = {k for a in g["aretes"] if a["niveau"] == "SOL" and a["type"] in ("ROUTE", "LACET", "BOULEVARD", "AVENUE", "QUAI_HAUT") for k in (a["de"], a["a"])}
    bords = [(noeuds[k]["x"], noeuds[k]["y"], noeuds[k]["z"]) for k in sorted(larges)]
    fuites = [max(bords, key=lambda p: math.dist(p[:2], (mx, my)))]
    while len(fuites) < 3:
        fuites.append(max(bords, key=lambda p: min(math.dist(p[:2], c[:2]) for c in fuites)))
    sorties = [[f"FUITE_{i + 1}", *(round(v, 1) for v in p)] for i, p in enumerate(fuites)]
    ecart = min(math.dist(a[1:3], b[1:3]) for i, a in enumerate(lignes) for b in lignes[:i])
    print(f"{len(tous)} places possibles ; {len(lignes)} lieux, le plus petit ecart {ecart:.0f} m ; fuites {sorties}")
    for nom, tete, contenu in (("AiresRDV.csv", ["Name", "x_m", "y_m", "z_m", "rue", "quartier"], lignes), ("SortiesVille.csv", ["Name", "x_m", "y_m", "z_m"], sorties)):
        texte = "\n".join(",".join(map(str, l)) for l in [tete] + contenu) + "\n"
        chemin = SORTIE / nom
        if "--controle" in sys.argv:
            if not chemin.exists() or chemin.read_text(encoding="utf-8") != texte:
                sys.exit(f"{nom} ne correspond plus au plan des rues : relancer sans --controle")
        else:
            chemin.write_text(texte, encoding="utf-8", newline="\n")
    print("OK")


main()
