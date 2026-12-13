"""La rue témoin dans la VRAIE carte (consigne §22) : les maisons de pierre posées sur les lots de S9 qui bordent une rue en
pente (VIEILLE_VILLE_004). Python pur ; lit seulement `Data/VilleNeuve` (fichiers de S9, jamais modifiés).

  python -I -B Tools/facades/rue_carte.py          bilan, et Saved/Claude/TF1/rue_carte.json

Pour S9 (même sortie que son `facades_kit.pieces_monde`, à appeler pour les lots de la rue témoin) :

  import rue_carte as RC
  axe = RC.troncon("VIEILLE_VILLE_004")
  if RC.borde(r, axe):
      pieces = RC.pieces_monde(r, t0, t1, axe)     # [(pièce, (x, y, z) cm, lacet, (ex, ey, ez), mur, accent, salissure)]

Ce que fait `pieces_monde` : la façade du lot est coupée en maisons de 9 à 15 m ; chacune est réglée sur le trottoir en pente
(pierre.sur_pente : sol, soubassement, marches, jardinières) ; la façade est RECULÉE pour laisser 1,05 m entre le trottoir et le
mur (la place des marches et des jardinières, comme sur l'image) : le plan de la façade est à `demi_rue + 1,05` m de l'axe
(la largeur de la rue est lue dans le graphe : 10 m le 13/11, 6,9 m le 14/11 quand S9 a resserré les ruelles ; rien à changer ici).
Les maisons sont des volumes fermés (quatre murs, toit) : la boîte du lot n'est plus à dessiner (elle dépasserait devant).

Repères (ceux de facades_kit.py) : lot = centre (x_m, y_m), n = (cos lacet, sin lacet) vers la rue, u = n tourné de +90° ; le
kit a son origine au bout t1 de la façade, son axe X vers -u, la rue vers -Y.
"""
import csv
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pierre as PI  # noqa: E402

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DONNEES = os.path.join(RACINE, "Data", "VilleNeuve")
RUE = "VIEILLE_VILLE_004"
BANDE_M = 1.05                 # entre le trottoir et la façade : marches et jardinières
BORDURE_M = 0.12               # le trottoir au-dessus de la chaussée (S9 : sol.H_TROTTOIR, type RUELLE de TypesRoutes.csv)
ENSEIGNES = ("Enseigne_Boulangerie", "Enseigne_Cafe", "Enseigne_Fleurs", "Enseigne_Fromagerie")     # une maison sur quatre


def troncon(nom=RUE, dossier=DONNEES):
    """dict(points=[(x, y, z)], largeur, chaussee) d'un tronçon du graphe de la carte."""
    with open(os.path.join(dossier, "Graphe_VilleNeuve.json"), encoding="utf-8") as f:
        g = json.load(f)
    t = next(t for t in g["troncons"] if t["nom"] == nom)
    a = next(a for a in g["aretes"] if a["troncon"] == nom)
    return dict(nom=nom, points=[tuple(p) for p in t["points"]], largeur=float(a["largeur"]), chaussee=float(a["chaussee"]))


def projeter(axe, x, y):
    """Le point de l'axe le plus proche de (x, y) : (hauteur du sol, distance à l'axe)."""
    mieux = (1e18, 0.0)
    for (ax, ay, az), (bx, by, bz) in zip(axe["points"], axe["points"][1:]):
        d2 = (bx - ax) ** 2 + (by - ay) ** 2
        t = 0.0 if d2 == 0 else max(0.0, min(1.0, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / d2))
        d = math.hypot(x - ax - t * (bx - ax), y - ay - t * (by - ay))
        if d < mieux[0]:
            mieux = (d, az + t * (bz - az))
    return mieux[1], mieux[0]


def _lot(r):
    l = math.radians(float(r["lacet_deg"]))
    return float(r["x_m"]), float(r["y_m"]), math.cos(l), math.sin(l), float(r["profondeur_m"]) / 2, float(r["longueur_m"]) / 2


def borde(r, axe, marge=3.0):
    """Vrai si la façade sur rue du lot donne sur cette rue : le milieu de la façade est à moins de demi-rue + `marge` de
    l'axe, et la façade regarde l'axe (sa normale pointe vers le point de l'axe le plus proche, à 45° près). Durci le 14/11
    (demande de S9, qui retire les boîtes des mêmes lots avec cette fonction) ; avant : moins de 9 m de l'axe."""
    cx, cy, nx, ny, hp, hl = _lot(r)
    fx, fy = cx + nx * hp, cy + ny * hp
    mieux = None
    for (ax, ay, *_), (bx, by, *_) in zip(axe["points"], axe["points"][1:]):      # 10/12 : points à 2 ou 3 valeurs (Graphe refait le 15/11)
        d2 = (bx - ax) ** 2 + (by - ay) ** 2
        t = 0.0 if d2 == 0 else max(0.0, min(1.0, ((fx - ax) * (bx - ax) + (fy - ay) * (by - ay)) / d2))
        px, py = ax + t * (bx - ax), ay + t * (by - ay)
        d = math.hypot(fx - px, fy - py)
        if mieux is None or d < mieux[0]:
            mieux = (d, px, py)
    d, px, py = mieux
    if d > axe["largeur"] / 2 + marge:
        return False
    return d < 0.05 or ((px - fx) * nx + (py - fy) * ny) / d > 0.70


def decouper(longueur):
    """Largeurs des maisons d'une façade : de 9 à 15 m, les plus égales possible."""
    k = max(1, int(round(longueur / 11.0)))
    while longueur / k > 15.0:
        k += 1
    return [longueur / k] * k


def maisons(r, t0, t1, axe, bordure=BORDURE_M):
    """Les maisons de pierre d'un lot : liste de dict(nom, origine (x, y) m du coin du kit, n, ex, longueur, profondeur, niveaux,
    reglage, pieces). t0, t1 : le morceau de façade gardé (m le long de u depuis le milieu), comme facades_kit.choisir."""
    cx, cy, nx, ny, hp, hl = _lot(r)
    ux, uy = -ny, nx
    # la façade recule derrière le trottoir et la bande ; un lot n'est pas toujours parallèle à la rue : on mesure au point
    # de la façade le plus près de l'axe
    d_face = min(projeter(axe, cx + nx * hp + ux * t, cy + ny * hp + uy * t)[1]
                 for t in (t0, (3 * t0 + t1) / 4, (t0 + t1) / 2, (t0 + 3 * t1) / 4, t1))
    recul = max(0.0, axe["largeur"] / 2 + BANDE_M - d_face)
    avance = hp - recul                                              # du centre du lot au plan de la façade
    profondeur = max(6.0, hp + avance)                               # jusqu'au fond du lot
    ex = (-ux, -uy)
    numero0 = int("".join(c for c in r["Name"] if c.isdigit()) or 1)
    sortie, a = [], 0.0
    for k, L in enumerate(decouper(t1 - t0)):
        ox, oy = cx + nx * avance + ux * (t1 - a), cy + ny * avance + uy * (t1 - a)
        z_debut = projeter(axe, ox, oy)[0] + bordure
        z_fin = projeter(axe, ox + ex[0] * L, oy + ex[1] * L)[0] + bordure
        numero = numero0 * 3 + k
        reglage = PI.sur_pente(L, z_debut, z_fin)
        niveaux = 2 + numero % 2                                      # 3 ou 4 niveaux avec le comble
        commerce = ENSEIGNES[(numero // 4) % len(ENSEIGNES)] if numero % 4 == 2 else None
        pieces = PI.assembler(L, profondeur, niveaux, numero=numero, commerce=commerce, mitoyens=("droite", "gauche"), **reglage)
        sortie.append(dict(nom=f"{r['Name']}_{k}", origine=(ox, oy), n=(nx, ny), ex=ex, longueur=round(L, 3),
                           profondeur=round(profondeur, 3), niveaux=niveaux, numero=numero, commerce=commerce, reglage=reglage,
                           recul=round(recul, 3), toit=round(reglage["sol"] + PI.hauteur(niveaux), 3), pieces=pieces))
        a += L
    return sortie


def pieces_monde(r, t0, t1, axe, bordure=BORDURE_M):
    """Les pièces des maisons d'un lot dans le repère d'Unreal, comme facades_kit.pieces_monde :
    [(pièce, (x, y, z) cm, lacet, (ex, ey, ez), mur, accent, salissure)]. Les z sont déjà ceux de la carte."""
    sortie = []
    for m in maisons(r, t0, t1, axe, bordure):
        (ox, oy), (nx, ny), ex = m["origine"], m["n"], m["ex"]
        lacet0 = math.degrees(math.atan2(ex[1], ex[0]))
        for p in m["pieces"]:
            x = (ox + ex[0] * p["x"] - nx * p["y"]) * 100.0
            y = (oy + ex[1] * p["x"] - ny * p["y"]) * 100.0
            sortie.append((p["piece"], (x, y, p["z"] * 100.0), lacet0 - p["lacet"], (p["ex"], p["ey"], p["ez"]), p["mur"],
                           p["accent"], p["salissure"]))
    return sortie


def lampes(r, t0, t1, axe, bordure=BORDURE_M):
    """(x, y, z) cm d'une lampe par lanterne de porte (sans ombre, portée courte), pour la carte."""
    sortie = []
    for m in maisons(r, t0, t1, axe, bordure):
        (ox, oy), (nx, ny), ex = m["origine"], m["n"], m["ex"]
        for lx, ly, lz in PI.lanternes(m["longueur"], m["niveaux"], m["reglage"]["porte"], m["reglage"]["sol"]):
            sortie.append(((ox + ex[0] * lx - nx * ly) * 100.0, (oy + ex[1] * lx - ny * ly) * 100.0, lz * 100.0))
    return sortie


# pièces sans collision et pièces qui portent ombre (les listes de facades_kit.py ne connaissent pas les pièces de pierre)
SANS_COLLISION = ("Store", "Porte_Vitree", "Porte_Bois", "Lanterne_Mur", "Massif_Hortensias", "Bac_Fenetre", "Lierre",
                  "Enseigne_Boulangerie", "Enseigne_Fromagerie", "Enseigne_Fleurs", "Enseigne_Cafe")
OMBRE = ("Mansart", "Mansart_Lucarne", "Pierre_Corniche", "Perron", "Jardiniere", "Store", "Toit_Souche", "Mur_Uni",
         "Pierre_Socle", "Mur_Soutenement")


def bilan(dossier=DONNEES, nom=RUE):
    axe = troncon(nom, dossier)
    with open(os.path.join(dossier, "Batiments_VilleNeuve.csv"), newline="", encoding="utf-8") as f:
        table = list(csv.DictReader(f))
    lots, total = [], 0
    for r in table:
        if not borde(r, axe):
            continue
        hl = float(r["longueur_m"]) / 2
        ms = maisons(r, -hl, hl, axe)
        total += sum(len(m["pieces"]) for m in ms)
        lots.append(dict(lot=r["Name"], style=r["style"], lieu=r.get("lieu", ""), longueur=float(r["longueur_m"]),
                         z_lot=float(r["z_m"]), haut_lot=float(r["z_m"]) + float(r["hauteur_m"]),
                         maisons=[dict(nom=m["nom"], longueur=m["longueur"], niveaux=m["niveaux"] + 1, commerce=m["commerce"],
                                       recul=m["recul"], sol=m["reglage"]["sol"], socle=m["reglage"]["socle"],
                                       marches=m["reglage"]["perron"], toit=m["toit"], pieces=len(m["pieces"])) for m in ms]))
    return dict(rue=nom, largeur=axe["largeur"], chaussee=axe["chaussee"], lots=lots, pieces=total)


if __name__ == "__main__":
    b = bilan()
    sortie = os.path.join(RACINE, "Saved", "Claude", "TF1")
    os.makedirs(sortie, exist_ok=True)
    with open(os.path.join(sortie, "rue_carte.json"), "w", encoding="utf-8") as f:
        json.dump(b, f, ensure_ascii=False, indent=1)
    print(f"{b['rue']} : {len(b['lots'])} lots, {sum(len(l['maisons']) for l in b['lots'])} maisons, {b['pieces']} pieces")
    for l in b["lots"]:
        print(f"  {l['lot']} ({l['style']}{', ' + l['lieu'] if l['lieu'] else ''}, {l['longueur']} m, haut du lot {l['haut_lot']:.1f})")
        for m in l["maisons"]:
            print(f"     {m['nom']} : {m['longueur']} m, {m['niveaux']} niveaux, recul {m['recul']} m, sol {m['sol']}, "
                  f"socle {m['socle']}, marches {m['marches']}, toit {m['toit']}, {m['commerce'] or '-'}")
