"""Le plan de la ville neuve (fiche TASKS/TM3-ville-neuve.md : TM3a, puis TM3c « la carte parfaite ») : lecture des tableaux,
rues tracées, contrôle, dessin.

  python -I Tools/ville_neuve/plan.py            contrôle le plan, écrit Saved/Claude/TM3/plan.svg et plan.txt
  python -I Tools/ville_neuve/plan.py --lieux    recalcule aussi Data/VilleNeuve/Lieux_VilleNeuve.csv (depuis LieuxPlan.csv) et
                                                 Data/VilleNeuve/Graphe_VilleNeuve.json (le plan des routes pour le jeu)

Python pur (ni numpy ni PIL sur ce PC) : le même module est lu par le constructeur dans Unreal (morceau 2).

Repère : celui d'Unreal, en mètres, origine au centre de la carte ; x vers le nord (haut de l'image), y vers l'est (droite), z vers le
haut ; angles en degrés depuis l'est, dans le sens inverse des aiguilles d'une montre (90 = nord). La zone de jeu est le polygone
CONTOUR de Relief.csv (murs invisibles ; 1,35 à 1,65 km², GAME_DESIGN §2) ; le sol est le rectangle X_MIN..X_MAX, Y_MIN..Y_MAX qui
l'englobe avec une bande nue de MARGE_SOL_M (bords non jouables) ; le décor (montagnes, mer) est au-delà (étape 1, 12/11).

Tableaux de Data/VilleNeuve/ :
  TypesRoutes.csv  une ligne par type de route (voies, largeurs, vitesse visée, rayon de virage et pente maximum)
  Routes.csv       une ligne par tronçon : forme LIGNE (points « x:y|x:y », coins arrondis au rayon coin_m), COURBE (courbe douce
                   attirée par les points), BOUCLE (ligne
                   fermée, tous les coins arrondis), ELLIPSE ou ARC (centre, demi-axes nord-sud et est-ouest, angles), FLEUVE
                   (suit le fleuve à decalage_m, + à gauche du courant, l'île écarte d'autant) ou ILE (dans l'île, à
                   decalage_m de son bord, + à gauche du courant) ; niveau SOL (suit le relief), PONT (comme SOL, mais seul à
                   pouvoir passer sur l'eau), TUNNEL, VIADUC, QUAI ou RAMPE (profil z_debut_m -> z_m -> z_fin_m, rampes de
                   rampe_m) ; sortie = 1 est refusé (TM3c : aucune impasse, aucune route ne s'arrête au bord)
  Fleuve.csv       la ligne du fleuve (du lac à la mer), la largeur de l'eau et des quais bas, l'île
  Relief.csv       COLLINE (centre, rayon, hauteur), TALUS (montagnes du bord du sol : côtés N, S, E, O dans `cotes`), LAC (ellipse,
                   z_eau_m), MER (polygone, z_eau_m ; ses sommets hors de la côte sont sur le bord du sol), CONTOUR (polygone : la
                   zone de jeu, intérieur des murs invisibles)
  Quartiers.csv    polygones des quartiers (style et hauteurs des bâtiments), type_rues (facultatif : type imposé à toutes ses rues)
                   et motif de leurs rues (rues.py : GRILLE, ANCIEN,
                   BOUCLES, COURBES, AUCUN, ou NATUREL : rues courbes de RuesTracees.csv, faites par rues_naturelles.py ; pas_m, angle_deg, ecart_deg, centre) ; leurs rues deviennent des tronçons
                   {QUARTIER}_{k:03d}, arrivés sur les routes qui bordent le quartier
  LieuxPlan.csv    les lieux, posés au bord de la route permise la plus proche d'un point visé (cible x:y), du côté de ce point,
                   à recul_m du bord de la route -> Lieux_VilleNeuve.csv (format T06a ; lacet_deg = lacet d'Unreal, le lieu
                   regarde sa route)
"""
import csv
import json
import math
import os
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # python -I et Unreal n'ajoutent pas ce dossier
import rues as R  # noqa: E402

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA = os.path.join(RACINE, "Data", "VilleNeuve")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3")
CARTE = "L_VilleNeuve"
PAS_M = 5.0                 # pas d'échantillonnage des routes
ECART_NIVEAU_M = 2.0        # deux routes qui se croisent à moins de 2 m de hauteur d'écart forment un carrefour
FUSION_CARREFOUR_M = 25.0   # deux croisements plus proches que ça font un seul carrefour
ZONE_CARREFOUR_M = 45.0     # rayon et pente ne sont pas contrôlés si près d'un carrefour (les virages s'y prennent lentement)
BORD_CARTE_M = 20.0         # entre le bord d'une route (trottoir compris) et le mur de la zone de jeu, au moins
MARGE_SOL_M = 60.0          # le sol dépasse la zone de jeu de cette bande nue (bords non jouables), puis le décor
AIRE_JEU_KM2 = (1.35, 1.65)  # GAME_DESIGN §2 : 1,5 km², tolérance de 0,15 (créateur, 13/11 : ville des 8 images, « on reconstruit tout »)
LIEUX_A_BRAQUER = {"SUPERETTE", "MAISON", "ARMURERIE", "BIJOUTERIE", "ENTREPOT", "BANQUE", "BANQUE_INTERNATIONALE"}
SANS_RUE = {"AUTOROUTE"}            # aucune rue tracée n'arrive sur la voie rapide
SANS_LIEU = {"AUTOROUTE"}           # aucun lieu posé au bord de ces routes
# 25/12 (rues naturelles) : ces lieux donnent sur une vraie rue (vitrine, fuite en voiture, entrée du parking), jamais sur une ruelle
SANS_RUELLE = {"BANQUE", "BANQUE_INTERNATIONALE", "BIJOUTERIE", "PHARMACIE", "PARKING", "BAR", "BOULANGERIE", "COMMISSARIAT", "MUSEE"}
RECULS_M = (0.0, 0.5, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0)     # rue courbe : le lieu recule jusqu'à ne plus mordre sur son trottoir
LIEU_LOIN_M = 60.0                  # un lieu posé à plus de 60 m de son point visé est une erreur
CASSURE_MAX_DEG = 3.0               # deux tronçons qui se suivent (sans carrefour) le font sans cassure
ARRIVEE_MIN_DEG = 35.0              # au-delà de seuil / tan(35°) d'un carrefour commun, deux routes ne se longent plus
PONTS_ATTENDUS = 8                  # étape 1 (12/11) : embouchure, 3 × 2 ponts de l'île, pointe nord (le grand pont de la voie rapide et le barrage sont hors de la carte)
CASE_M = 60.0                       # cases des contrôles rapides


# ---------------------------------------------------------------- lecture

def lire_csv(nom, dossier=DATA):
    with open(os.path.join(dossier, nom), newline="", encoding="utf-8") as f:
        return [{k.strip(): (v or "").strip() for k, v in ligne.items()} for ligne in csv.DictReader(f)]


def nombre(ligne, cle, defaut=0.0):
    v = ligne.get(cle, "")
    return float(v) if v != "" else defaut


def lire_points(texte):
    return [tuple(float(c) for c in p.split(":")) for p in texte.split("|") if p.strip()]


def lire_contour(dossier=DATA):
    """Le polygone CONTOUR de Relief.csv (la zone de jeu), ou None s'il n'y en a pas (petits plans d'essai)."""
    for l in lire_csv("Relief.csv", dossier):
        if l.get("type") == "CONTOUR":
            return lire_points(l["polygone"])
    return None


CONTOUR = lire_contour()
if CONTOUR is None:
    raise RuntimeError("Data/VilleNeuve/Relief.csv : il manque la ligne CONTOUR (la zone de jeu, murs invisibles)")
X_MIN = math.floor((min(p[0] for p in CONTOUR) - MARGE_SOL_M) / 10.0) * 10.0     # le sol : sud
X_MAX = math.ceil((max(p[0] for p in CONTOUR) + MARGE_SOL_M) / 10.0) * 10.0      # nord
Y_MIN = math.floor((min(p[1] for p in CONTOUR) - MARGE_SOL_M) / 10.0) * 10.0     # ouest
Y_MAX = math.ceil((max(p[1] for p in CONTOUR) + MARGE_SOL_M) / 10.0) * 10.0      # est
CX, CY = (X_MIN + X_MAX) / 2, (Y_MIN + Y_MAX) / 2
DEMI_X, DEMI_Y = (X_MAX - X_MIN) / 2, (Y_MAX - Y_MIN) / 2
RECTANGLE = [(X_MIN, Y_MIN), (X_MAX, Y_MIN), (X_MAX, Y_MAX), (X_MIN, Y_MAX)]
TUILE_SOL_M = 550.0                                                     # tuiles du sol (une pièce par tuile et par couche)
TUILES_SOL = (max(1, int((X_MAX - X_MIN) // TUILE_SOL_M)), max(1, int((Y_MAX - Y_MIN) // TUILE_SOL_M)))


def bord_sol(x, y):
    """Distance au bord du sol (rectangle), > 0 dedans."""
    return min(x - X_MIN, X_MAX - x, y - Y_MIN, Y_MAX - y)


def sur_bord_sol(a, b, marge=0.5):
    """Vrai si le segment ab est posé sur un côté du rectangle du sol."""
    return any((abs(a[i] - v) < marge and abs(b[i] - v) < marge) for i, v in ((0, X_MIN), (0, X_MAX), (1, Y_MIN), (1, Y_MAX)))


class TypeRoute:
    def __init__(self, l):
        self.nom = l["Name"]
        self.voies = int(nombre(l, "voies_par_sens"))
        self.largeur_voie = nombre(l, "largeur_voie_m")
        self.terre_plein = nombre(l, "terre_plein_m")
        self.bande = nombre(l, "bande_arret_m")
        self.bord = nombre(l, "bord_m")
        self.bordure = nombre(l, "bordure_m")
        self.vitesse = nombre(l, "vitesse_visee_kmh")
        self.rayon_min = nombre(l, "rayon_min_m")
        self.pente_max = nombre(l, "pente_max_pct")
        self.rayon_long_min = nombre(l, "rayon_long_min_m")    # rayon des raccords de pente (bosses et creux)
        self.degagement = nombre(l, "degagement_m")             # aucun objet solide plus près de la chaussée
        self.sens_unique = l.get("sens_unique") == "1"
        self.revetement = l.get("revetement", "asphalte")

    @property
    def chaussee(self):
        sens = 1 if self.sens_unique else 2
        return sens * self.voies * self.largeur_voie + self.terre_plein + 2 * self.bande

    @property
    def largeur(self):
        return self.chaussee + 2 * self.bord


# ---------------------------------------------------------------- géométrie

def dist(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


def densifier(points, pas=PAS_M):
    sortie = [points[0]]
    for a, b in zip(points, points[1:]):
        n = max(1, int(math.ceil(dist(a, b) / pas)))
        for k in range(1, n + 1):
            sortie.append((a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n))
    return sortie


def arrondir_coins(points, rayon):
    """Remplace chaque coin d'une ligne brisée par un arc de cercle de rayon `rayon` (réduit si les côtés sont trop courts)."""
    if len(points) < 3 or rayon <= 0:
        return list(points)
    sortie = [points[0]]
    depart = points[0]
    for i in range(1, len(points) - 1):
        b, c = points[i], points[i + 1]
        a = depart
        u1 = ((a[0] - b[0]) / dist(a, b), (a[1] - b[1]) / dist(a, b))
        u2 = ((c[0] - b[0]) / dist(b, c), (c[1] - b[1]) / dist(b, c))
        cos_t = max(-1.0, min(1.0, u1[0] * u2[0] + u1[1] * u2[1]))
        theta = math.acos(cos_t)            # angle intérieur du coin
        phi = math.pi - theta               # angle dont la route tourne
        if phi < math.radians(1):
            sortie.append(b)
            depart = b
            continue
        r = rayon
        d = r * math.tan(phi / 2)
        dmax = 0.5 * min(dist(a, b), dist(b, c))
        if d > dmax:
            d = dmax
            r = d / math.tan(phi / 2)
        t1 = (b[0] + u1[0] * d, b[1] + u1[1] * d)
        t2 = (b[0] + u2[0] * d, b[1] + u2[1] * d)
        bis = (u1[0] + u2[0], u1[1] + u2[1])
        nb = math.hypot(*bis)
        bis = (bis[0] / nb, bis[1] / nb)
        h = r / math.sin(theta / 2)
        centre = (b[0] + bis[0] * h, b[1] + bis[1] * h)
        a1 = math.atan2(t1[1] - centre[1], t1[0] - centre[0])
        a2 = math.atan2(t2[1] - centre[1], t2[0] - centre[0])
        da = (a2 - a1 + math.pi) % (2 * math.pi) - math.pi
        n = max(2, int(abs(da) * r / PAS_M) + 1)
        sortie.append(t1)
        for k in range(1, n):
            a_k = a1 + da * k / n
            sortie.append((centre[0] + r * math.cos(a_k), centre[1] + r * math.sin(a_k)))
        sortie.append(t2)
        depart = t2
    sortie.append(points[-1])
    return sortie


def courbe(points):
    """Une courbe douce attirée par les points (B-spline cubique, forme COURBE, TM6) : elle part du premier vers le deuxième,
    finit au dernier en venant de l'avant-dernier, et arrondit les autres (rayons larges, aucun coude)."""
    if len(points) < 3:
        return list(points)

    def miroir(a, b):
        return (2 * a[0] - b[0], 2 * a[1] - b[1])

    p = [miroir(points[0], points[1])] + list(points) + [miroir(points[-1], points[-2])]
    sortie = []
    for i in range(len(p) - 3):
        m = max(2, int(math.ceil(dist(p[i + 1], p[i + 2]) / PAS_M)))
        for k in range(m + (i == len(p) - 4)):
            t = k / m
            poids = ((1 - t) ** 3 / 6, (3 * t ** 3 - 6 * t * t + 4) / 6, (-3 * t ** 3 + 3 * t * t + 3 * t + 1) / 6, t ** 3 / 6)
            sortie.append(tuple(sum(w * p[i + n][j] for n, w in enumerate(poids)) for j in (0, 1)))
    return sortie


def point_ellipse(centre, demi_ns, demi_eo, angle_deg):
    a = math.radians(angle_deg)
    return (centre[0] + demi_ns * math.sin(a), centre[1] + demi_eo * math.cos(a))


def points_ellipse(centre, demi_ns, demi_eo, de_deg, a_deg):
    longueur_approx = abs(math.radians(a_deg - de_deg)) * 0.5 * (demi_ns + demi_eo)
    n = max(8, int(longueur_approx / PAS_M))
    return [point_ellipse(centre, demi_ns, demi_eo, de_deg + (a_deg - de_deg) * k / n) for k in range(n + 1)]


def decaler(points, decalage):
    """Ligne parallèle à `points`, à `decalage` m sur la gauche du sens de parcours (négatif : à droite)."""
    sortie = []
    for i, p in enumerate(points):
        a = points[max(0, i - 1)]
        b = points[min(len(points) - 1, i + 1)]
        dx, dy = b[0] - a[0], b[1] - a[1]
        n = math.hypot(dx, dy) or 1.0
        # gauche du sens de parcours (x nord, y est) : on tourne la direction de +90° dans le plan (y, x)
        gx, gy = dy / n, -dx / n
        sortie.append((p[0] + gx * decalage, p[1] + gy * decalage))
    return sortie


def longueurs(points):
    s = [0.0]
    for a, b in zip(points, points[1:]):
        s.append(s[-1] + dist(a, b))
    return s


def couper(points, de_m, a_m):
    """Morceau de la ligne entre les distances de_m et a_m depuis son début."""
    s = longueurs(points)
    total = s[-1]
    a_m = total if a_m <= 0 or a_m > total else a_m
    sortie = []
    for i, p in enumerate(points):
        if de_m <= s[i] <= a_m:
            sortie.append(p)
    return sortie if len(sortie) >= 2 else points


def rayon_trois_points(a, b, c):
    ab, bc, ca = dist(a, b), dist(b, c), dist(c, a)
    aire2 = abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]))
    if aire2 < 1e-9:
        return float("inf")
    return ab * bc * ca / (2 * aire2)


def distance_segment(p, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    l2 = dx * dx + dy * dy
    t = 0.0 if l2 == 0 else max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2))
    q = (a[0] + dx * t, a[1] + dy * t)
    return dist(p, q), q, t


def croisement(a, b, c, d):
    """Point où le segment ab croise le segment cd, et la part de ab parcourue, ou None."""
    r = (b[0] - a[0], b[1] - a[1])
    s = (d[0] - c[0], d[1] - c[1])
    den = r[0] * s[1] - r[1] * s[0]
    if abs(den) < 1e-12:
        return None
    t = ((c[0] - a[0]) * s[1] - (c[1] - a[1]) * s[0]) / den
    u = ((c[0] - a[0]) * r[1] - (c[1] - a[1]) * r[0]) / den
    if 0 <= t <= 1 and 0 <= u <= 1:
        return (a[0] + r[0] * t, a[1] + r[1] * t), t, u
    return None


def aire_polygone(pts):
    return 0.5 * abs(sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(pts, pts[1:] + pts[:1])))


def dans_polygone(p, pts):
    dedans = False
    for a, b in zip(pts, pts[1:] + pts[:1]):
        if (a[1] > p[1]) != (b[1] > p[1]):
            x = a[0] + (p[1] - a[1]) * (b[0] - a[0]) / (b[1] - a[1])
            if p[0] < x:
                dedans = not dedans
    return dedans


def distance_polygone(p, pts):
    """Distance au bord du polygone (0 dedans)."""
    if dans_polygone(p, pts):
        return 0.0
    return min(distance_segment(p, a, b)[0] for a, b in zip(pts, pts[1:] + pts[:1]))


def fermer_arrondi(points, rayon):
    """Ligne fermée aux coins tous arrondis : commence et finit au milieu de son plus long côté (premier point = dernier)."""
    pts = list(points)
    if len(pts) > 2 and dist(pts[0], pts[-1]) < 1e-6:
        pts = pts[:-1]
    n = len(pts)
    i = max(range(n), key=lambda k: dist(pts[k], pts[(k + 1) % n]))
    a, b = pts[i], pts[(i + 1) % n]
    milieu = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
    tour = [milieu] + [pts[(i + 1 + k) % n] for k in range(n)] + [milieu]
    return arrondir_coins(tour, rayon)


class Cases:
    """Des objets rangés par cases de CASE_M mètres, pour ne chercher qu'autour d'un point."""

    def __init__(self, taille=CASE_M):
        self.taille = taille
        self.cases = defaultdict(list)

    def cle(self, p):
        return (int(math.floor(p[0] / self.taille)), int(math.floor(p[1] / self.taille)))

    def ajouter_segment(self, a, b, objet):
        i0, j0 = self.cle((min(a[0], b[0]), min(a[1], b[1])))
        i1, j1 = self.cle((max(a[0], b[0]), max(a[1], b[1])))
        for i in range(i0, i1 + 1):
            for j in range(j0, j1 + 1):
                self.cases[(i, j)].append(objet)

    def ajouter(self, p, objet):
        self.cases[self.cle(p)].append(objet)

    def autour(self, p, rayon=0.0):
        """Les objets des cases à moins de `rayon` (au moins les 3 × 3 cases autour du point), sans doublon."""
        k = max(1, int(math.ceil(rayon / self.taille)))
        i0, j0 = self.cle(p)
        vus = set()
        for i in range(i0 - k, i0 + k + 1):
            for j in range(j0 - k, j0 + k + 1):
                for o in self.cases.get((i, j), ()):
                    cle = id(o) if not isinstance(o, tuple) else (id(o[0]), o[1])
                    if cle not in vus:
                        vus.add(cle)
                        yield o


# ---------------------------------------------------------------- le plan

class Fleuve:
    """Le fleuve : un lit (eau et quais bas) entre deux murs de quai, et une île qui l'élargit (deux bras de largeur_eau_m / 2)."""
    ENTREE_ILE_M = 250.0    # l'île s'élargit et se resserre sur cette longueur, à chaque bout

    def __init__(self, l):
        brut = lire_points(l["points"])
        self.ligne = densifier(arrondir_coins(brut, nombre(l, "coin_m", 300)))
        self.s = longueurs(self.ligne)
        self.eau = nombre(l, "largeur_eau_m")
        self.quai = nombre(l, "quai_bas_m")
        self.z_eau = nombre(l, "z_eau_m")
        self.z_quai = nombre(l, "z_quai_m")
        self.ile_de = nombre(l, "ile_de_m")
        self.ile_a = nombre(l, "ile_a_m")
        self.ile_largeur = nombre(l, "ile_largeur_m")
        self.entree_ile = nombre(l, "ile_entree_m", self.ENTREE_ILE_M)

    def ile(self, s):
        """Largeur de l'île à l'abscisse s du fleuve (0 hors de l'île)."""
        if self.ile_largeur <= 0 or not (self.ile_de < s < self.ile_a):
            return 0.0
        bord = min(s - self.ile_de, self.ile_a - s)
        t = min(1.0, bord / self.entree_ile)
        return self.ile_largeur * (3 * t * t - 2 * t * t * t)

    def demi_lit(self, s=None):
        """Du milieu du fleuve au mur du quai haut."""
        return self.eau / 2 + self.quai + (self.ile(s) / 2 if s is not None else 0.0)

    def proche(self, p):
        """Distance au milieu du fleuve et abscisse du point le plus proche."""
        meilleur = (float("inf"), 0.0)
        for i, (a, b) in enumerate(zip(self.ligne, self.ligne[1:])):
            d, _, t = distance_segment(p, a, b)
            if d < meilleur[0]:
                meilleur = (d, self.s[i] + t * (self.s[i + 1] - self.s[i]))
        return meilleur

    def distance(self, p):
        return self.proche(p)[0]

    def sur_lit(self, p):
        """Vrai au-dessus de l'eau ou d'un quai bas (pas sur l'île)."""
        d, s = self.proche(p)
        ile = self.ile(s)
        return d < self.demi_lit(s) and (ile <= 0 or d > ile / 2)

    def dans_eau(self, p):
        d, s = self.proche(p)
        return self.ile(s) / 2 < d < self.ile(s) / 2 + self.eau / 2

    def sur_ile(self, p):
        d, s = self.proche(p)
        return d < self.ile(s) / 2

    def degagement(self, p):
        """Distance du point au lit (mur du quai haut côté rive, bord de l'île côté île) ; négative au-dessus du lit."""
        d, s = self.proche(p)
        ile = self.ile(s)
        return max(d - self.demi_lit(s), ile / 2 - d if ile > 0 else -float("inf"))

    def berge(self, cote, ecart=0.0):
        """Le mur du quai haut (cote +1 au nord, -1 au sud), décalé de `ecart` vers l'extérieur."""
        return [decaler(self.ligne[max(0, i - 1):i + 2], cote * (self.demi_lit(self.s[i]) + ecart))[min(i, 1)]
                for i in range(len(self.ligne))]


class Relief:
    """COLLINE : bosse en cosinus ; TALUS : montagnes qui montent vers les côtés de la carte nommés dans `cotes` (N, S, E, O ;
    tous si vide) ; LAC : ellipse d'eau (demi_ns_m, demi_eo_m, ou rayon_m) au niveau z_eau_m ; MER : polygone d'eau."""

    def __init__(self, lignes):
        self.formes = lignes
        self.mers = [(lire_points(f["polygone"]), nombre(f, "z_eau_m")) for f in lignes if f["type"] == "MER"]

    def hauteur(self, p):
        z = 0.0
        for f in self.formes:
            t = f["type"]
            if t == "COLLINE":
                r = dist(p, lire_points(f["centre"])[0])
                rayon = nombre(f, "rayon_m")
                if r < rayon:
                    z += nombre(f, "hauteur_m") * 0.5 * (1 + math.cos(math.pi * r / rayon))
            elif t == "TALUS":
                cotes = [c for c in (f.get("cotes") or "N|S|E|O").split("|") if c]
                bords = {"N": X_MAX - p[0], "S": p[0] - X_MIN, "E": Y_MAX - p[1], "O": p[1] - Y_MIN}
                bord = min(bords[c] for c in cotes)
                largeur = nombre(f, "rayon_m")
                if bord < largeur:
                    z += nombre(f, "hauteur_m") * (1 - bord / largeur) ** 2 * self.loin_de_la_mer(p)
        return z

    TALUS_MER_M = (40.0, 200.0)     # TM3g : le talus du bord s'efface près de la mer (sinon une falaise au bout du port)

    def loin_de_la_mer(self, p):
        """0 à moins de 40 m de la mer (ou dedans), 1 à plus de 240 m, en S entre les deux."""
        if not self.mers:
            return 1.0
        d = min(distance_polygone(p, m) for m, _ in self.mers)
        t = min(1.0, max(0.0, (d - self.TALUS_MER_M[0]) / self.TALUS_MER_M[1]))
        return t * t * (3 - 2 * t)

    def lacs(self):
        """[(centre, demi_ns, demi_eo, z_eau)]"""
        sortie = []
        for f in self.formes:
            if f["type"] == "LAC":
                r = nombre(f, "rayon_m")
                sortie.append((lire_points(f["centre"])[0], nombre(f, "demi_ns_m", r), nombre(f, "demi_eo_m", r),
                               nombre(f, "z_eau_m")))
        return sortie

    def dans_lac(self, p, marge=0.0):
        for c, ns, eo, _ in self.lacs():
            if ((p[0] - c[0]) / (ns + marge)) ** 2 + ((p[1] - c[1]) / (eo + marge)) ** 2 < 1:
                return True
        return False

    def dans_mer(self, p, marge=0.0):
        return any(distance_polygone(p, m) < marge or dans_polygone(p, m) for m, _ in self.mers)


class Troncon:
    def __init__(self, l, types, fleuve):
        self.nom = l["Name"]
        self.route = l.get("route") or self.nom
        self.type = types[l["type"]]
        self.forme = l["forme"]
        self.niveau = l.get("niveau") or "SOL"
        self.sortie = l.get("sortie") == "1"
        self.z_debut = nombre(l, "z_debut_m")
        self.z_plateau = nombre(l, "z_m")
        self.z_fin = nombre(l, "z_fin_m")
        self.z_bouts_au_sol = (l.get("z_debut_m", "") == "", l.get("z_fin_m", "") == "")   # bouts posés sur le relief
        self.rampe = nombre(l, "rampe_m")
        self.tracee = self.forme == "TRACEE"      # rue tracée par rues.py
        ferme = False
        if self.forme == "COURBE":
            self.points = densifier(courbe(lire_points(l["points"])))
        elif self.forme == "NATURELLE":
            self.points = densifier(l["_points"])      # déjà courbe (rues_naturelles.py)
            self.tracee = True
        elif self.forme in ("LIGNE", "BOUCLE", "TRACEE"):
            brut = l["_points"] if self.tracee else lire_points(l["points"])
            ferme = l["_boucle"] if self.tracee else self.forme == "BOUCLE"
            coin = nombre(l, "coin_m", self.type.rayon_min)
            self.points = densifier(fermer_arrondi(brut, coin) if ferme else arrondir_coins(brut, coin))
        elif self.forme in ("ELLIPSE", "ARC"):
            centre = lire_points(l["centre"])[0]
            de, a = (0.0, 360.0) if self.forme == "ELLIPSE" else (nombre(l, "angle_de"), nombre(l, "angle_a"))
            self.points = points_ellipse(centre, nombre(l, "demi_ns_m"), nombre(l, "demi_eo_m"), de, a)
        elif self.forme == "FLEUVE":
            # le morceau du fleuve entre de_m et a_m, décalé de decalage_m au début et de decalage_fin_m à la fin
            # l'île écarte d'autant les routes qui suivent le fleuve
            de_m = nombre(l, "de_m")
            morceau = couper(fleuve.ligne, de_m, nombre(l, "a_m"))
            d0 = nombre(l, "decalage_m")
            d1 = nombre(l, "decalage_fin_m", d0)
            s_m = longueurs(morceau)
            pts = []
            for i, p in enumerate(morceau):
                d = d0 + (d1 - d0) * s_m[i] / s_m[-1]
                d += math.copysign(fleuve.ile(de_m + s_m[i]) / 2, d)
                pts.append(decaler(morceau[max(0, i - 1):i + 2], d)[min(i, 1)])
            self.points = densifier(pts)
        elif self.forme == "ILE":
            # dans l'île, à decalage_m de son bord (le signe dit le côté : + à gauche du courant)
            de_m = nombre(l, "de_m")
            morceau = couper(fleuve.ligne, de_m, nombre(l, "a_m"))
            d0 = nombre(l, "decalage_m")
            s_m = longueurs(morceau)
            pts = []
            for i, p in enumerate(morceau):
                d = math.copysign(max(0.0, fleuve.ile(de_m + s_m[i]) / 2 - abs(d0)), d0)
                pts.append(decaler(morceau[max(0, i - 1):i + 2], d)[min(i, 1)])
            self.points = densifier(pts)
        else:
            raise ValueError(f"{self.nom} : forme inconnue {self.forme}")
        self.boucle = self.forme == "ELLIPSE" or ferme
        self.s = longueurs(self.points)

    @property
    def longueur(self):
        return self.s[-1]

    def z_profil(self, i):
        """Hauteur imposée par le profil (niveaux autres que SOL) : rampes en S, à plat aux deux bouts (aucune cassure de pente).
        Pente la plus forte : 1,5 x dénivelé / rampe ; rayon du raccord : rampe² / (6 x dénivelé)."""
        s, total = self.s[i], self.longueur

        def en_s(t):
            t = max(0.0, min(1.0, t))
            return 3 * t * t - 2 * t * t * t

        if self.rampe <= 0:
            return self.z_debut + (self.z_fin - self.z_debut) * en_s(s / total if total else 0)
        if s < self.rampe:
            return self.z_debut + (self.z_plateau - self.z_debut) * en_s(s / self.rampe)
        if s > total - self.rampe:
            return self.z_fin + (self.z_plateau - self.z_fin) * en_s((total - s) / self.rampe)
        return self.z_plateau

    RACCORD_DEVERS_M = 40.0     # bouts d'un tunnel posés sur le relief : la chaussée y prend le dévers du sol, puis devient plate

    def z_au_point(self, p, relief):
        """Hauteur de la chaussée au point p (sur la chaussée de ce tronçon) : le relief pour SOL et PONT ; sinon le profil de
        l'axe, raccordé au dévers du relief sur RACCORD_DEVERS_M à chaque bout posé sur le relief (aucune marche avec la route
        au sol qui le prolonge : relevé du 05/11)."""
        if self.niveau in ("SOL", "PONT"):
            return relief.hauteur(p)
        meilleur = (float("inf"), 0, 0.0, None)
        for i in range(len(self.points) - 1):
            d, q, u = distance_segment(p, self.points[i], self.points[i + 1])
            if d < meilleur[0]:
                meilleur = (d, i, u, q)
        _, i, u, q = meilleur
        s = self.s[i] + u * (self.s[i + 1] - self.s[i])
        z = self.z[i] + u * (self.z[i + 1] - self.z[i])
        poids = 0.0
        for bout, reste in ((self.z_bouts_au_sol[0], s), (self.z_bouts_au_sol[1], self.longueur - s)):
            if bout and reste < self.RACCORD_DEVERS_M:
                t = 1 - reste / self.RACCORD_DEVERS_M
                poids = max(poids, t * t * (3 - 2 * t))
        if poids:
            z += poids * (relief.hauteur(p) - relief.hauteur(q))
        return z

    def calculer_z(self, relief):
        if self.niveau in ("SOL", "PONT"):
            self.z = [relief.hauteur(p) for p in self.points]
        else:
            if self.z_bouts_au_sol[0]:
                self.z_debut = relief.hauteur(self.points[0])
            if self.z_bouts_au_sol[1]:
                self.z_fin = relief.hauteur(self.points[-1])
            self.z = [self.z_profil(i) for i in range(len(self.points))]


class Plan:
    def __init__(self, dossier=DATA):
        self.dossier = dossier
        self.types = {l["Name"]: TypeRoute(l) for l in lire_csv("TypesRoutes.csv", dossier)}
        self.fleuve = Fleuve(lire_csv("Fleuve.csv", dossier)[0])
        self.relief = Relief(lire_csv("Relief.csv", dossier))
        self.contour = lire_contour(dossier)        # None dans les petits plans d'essai sans ligne CONTOUR
        self.lignes_routes = lire_csv("Routes.csv", dossier)
        self.troncons = [Troncon(l, self.types, self.fleuve) for l in self.lignes_routes]
        self.quartiers = [dict(l, poly=lire_points(l["polygone"])) for l in lire_csv("Quartiers.csv", dossier)]
        self.tracer_rues()
        for t in self.troncons:
            t.calculer_z(self.relief)
        self.lieux_plan = lire_csv("LieuxPlan.csv", dossier)
        self.par_nom = {t.nom: t for t in self.troncons}

    def tracer_rues(self):
        """Les rues de chaque quartier (rues.py), arrivées sur les routes au sol qui ne sont pas la voie rapide."""
        cibles = [(t.points, t.type.largeur) for t in self.troncons
                  if t.niveau == "SOL" and t.type.nom not in SANS_RUE]
        obstacles = [(t.points, t.type.largeur) for t in self.troncons
                     if t.niveau in ("SOL", "PONT", "VIADUC") and (t.niveau != "SOL" or t.type.nom in SANS_RUE)]
        self.rues_par_quartier = {}
        for q in self.quartiers:
            motif = (q.get("motif") or "AUCUN").upper()
            if motif == "AUCUN":
                continue
            if motif == "NATUREL":
                # TM6 (24/12) : rues courbes écrites une fois pour toutes par rues_naturelles.py (retouchables à la main)
                chemin = os.path.join(self.dossier, "RuesTracees.csv")
                rues_q = [r for r in lire_csv("RuesTracees.csv", self.dossier) if r["quartier"] == q["Name"]] \
                    if os.path.exists(chemin) else []
                self.rues_par_quartier[q["Name"]] = len(rues_q)
                for r in rues_q:
                    self.troncons.append(Troncon({"Name": r["Name"], "type": r["type"], "forme": "NATURELLE", "niveau": "SOL",
                                                  "_points": lire_points(r["points"])}, self.types, self.fleuve))
                continue
            centre = lire_points(q["centre"])[0] if q.get("centre") else None
            tracees = R.rues({"poly": q["poly"], "motif": motif, "pas_m": nombre(q, "pas_m", 100),
                              "angle_deg": nombre(q, "angle_deg"), "ecart_deg": nombre(q, "ecart_deg"), "centre": centre,
                              "ruelles": [int(v) for v in (q.get("ruelles") or "").split("|") if v.strip()]},
                             cibles, graine=int(nombre(q, "graine")), obstacles=obstacles)
            self.rues_par_quartier[q["Name"]] = len(tracees)
            for k, r in enumerate(tracees):
                nom = f"{q['Name']}_{k:03d}"
                # 13/11 soir (chef, consigne §22 ; images du créateur) : un quartier peut imposer le type de toutes ses rues
                # (colonne type_rues de Quartiers.csv : la vieille ville n'a que des ruelles pavées)
                type_rue = (q.get("type_rues") or "").strip() or r["type"]
                self.troncons.append(Troncon({"Name": nom, "type": type_rue, "forme": "TRACEE", "niveau": "SOL",
                                              "_points": r["points"], "_boucle": r["boucle"]}, self.types, self.fleuve))

    # -- carrefours, liaisons, ponts

    def analyser(self):
        self.carrefours = []        # (point, {noms des tronçons})
        self.passages = []          # croisements à deux hauteurs : (point, dessus, dessous)
        self.cases = Cases()
        for t in self.troncons:
            for i in range(len(t.points) - 1):
                self.cases.ajouter_segment(t.points[i], t.points[i + 1], (t, i))
        cases = self.cases.cases
        vus = set()
        bruts = []
        for liste in cases.values():
            for k1 in range(len(liste)):
                t1, i1 = liste[k1]
                for k2 in range(k1 + 1, len(liste)):
                    t2, i2 = liste[k2]
                    if t1 is t2:
                        continue
                    cle = (id(t1), i1, id(t2), i2) if id(t1) < id(t2) else (id(t2), i2, id(t1), i1)
                    if cle in vus:
                        continue
                    vus.add(cle)
                    x = croisement(t1.points[i1], t1.points[i1 + 1], t2.points[i2], t2.points[i2 + 1])
                    if not x:
                        continue
                    p, u, v = x
                    # deux tronçons qui se touchent bout contre bout : c'est une liaison (vue plus bas), pas un croisement
                    if min(dist(p, t1.points[0]), dist(p, t1.points[-1])) < 0.5 and                             min(dist(p, t2.points[0]), dist(p, t2.points[-1])) < 0.5:
                        continue
                    z1 = t1.z[i1] + (t1.z[i1 + 1] - t1.z[i1]) * u
                    z2 = t2.z[i2] + (t2.z[i2 + 1] - t2.z[i2]) * v
                    if abs(z1 - z2) < ECART_NIVEAU_M:
                        bruts.append((p, {t1.nom, t2.nom}, set(), max(t1.type.largeur, t2.type.largeur)))
                    else:
                        haut, bas = (t1, t2) if z1 > z2 else (t2, t1)
                        self.passages.append((p, haut.nom, bas.nom))
        # bouts de tronçon : suite d'un autre tronçon (liaison), ou arrivée en T sur le tronçon le plus proche
        self.liaisons = []          # (point, nom, indice du bout, autre nom, indice de son bout), chaque paire une fois
        self.impasses = []
        vues = set()
        for t in self.troncons:
            if t.boucle:
                continue
            for i in (0, len(t.points) - 1):
                p, z = t.points[i], t.z[i]
                proches = [(o, j) for o, j in self.cases.autour(p) if o is not t]
                lie = False
                for o, j in proches:
                    bouts = ([0] if j == 0 else []) + ([len(o.points) - 1] if j == len(o.points) - 2 else [])
                    for k in bouts:
                        if not o.boucle and dist(p, o.points[k]) < 2.0 and abs(z - o.z[k]) < ECART_NIVEAU_M:
                            cle = frozenset({(t.nom, i), (o.nom, k)})
                            if cle not in vues:
                                vues.add(cle)
                                self.liaisons.append((p, t.nom, i, o.nom, k))
                            lie = True
                            break
                    if lie:
                        break
                if lie:
                    # TM6 : deux rues bout contre bout, posées sur l'axe d'une troisième qui passe tout droit : un vrai croisement
                    for o, j in proches:
                        if not o.boucle and min(dist(p, o.points[0]), dist(p, o.points[-1])) < 2.0:
                            continue
                        d, q, u = distance_segment(p, o.points[j], o.points[j + 1])
                        if d < 0.5 and abs(z - o.z[j] - (o.z[j + 1] - o.z[j]) * u) < ECART_NIVEAU_M:
                            bruts.append((q, {t.nom, o.nom}, {(t.nom, i)}, o.type.largeur))
                            break
                if not lie:
                    meilleur = None
                    for o, j in proches:
                        d, q, u = distance_segment(p, o.points[j], o.points[j + 1])
                        zo = o.z[j] + (o.z[j + 1] - o.z[j]) * u
                        if d < o.type.largeur / 2 + 2.0 and abs(z - zo) < ECART_NIVEAU_M and (meilleur is None or d < meilleur[0]):
                            meilleur = (d, q, o)
                    if meilleur:
                        bruts.append((meilleur[1], {t.nom, meilleur[2].nom}, {(t.nom, i)}, meilleur[2].type.largeur))
                        lie = True
                if not lie:
                    self.impasses.append((p, t.nom))
        fusion = Cases(FUSION_CARREFOUR_M)
        # point gardé d'une fusion : celui posé sur l'axe de la route la plus large (fiche TC1, 07/12 : au noeud 6, la rue
        # CENTRE_009 qui finit sur CENTRE_004 l'emportait sur le bout de CENTRE_004 posé sur la CORNICHE ; le carrefour était à
        # 12 m de l'axe de la corniche et ses voies, prolongées vers lui, faisaient un coude)
        largeur_axe = {}
        for p, noms, bouts, largeur in bruts:
            for c in fusion.autour(p):
                if dist(p, c[0]) < FUSION_CARREFOUR_M:
                    c[1].update(noms)
                    c[2].update(bouts)
                    if largeur > largeur_axe[id(c)]:
                        c[0] = p
                        largeur_axe[id(c)] = largeur
                    break
            else:
                c = [p, set(noms), set(bouts)]
                largeur_axe[id(c)] = largeur
                self.carrefours.append(c)
                fusion.ajouter(p, c)
        # les bouts qui se suivent, regroupés par point : 2 bouts = une route qui continue ; 3 ou plus = un carrefour
        self.joints = []            # [point, [(nom, indice)]]
        rangement = Cases(2.0)
        for p, a, ia, b, ib in self.liaisons:
            for j in rangement.autour(p):
                if dist(p, j[0]) < 2.0:
                    for bout in ((a, ia), (b, ib)):
                        if bout not in j[1]:
                            j[1].append(bout)
                    break
            else:
                j = [p, [(a, ia), (b, ib)]]
                self.joints.append(j)
                rangement.ajouter(p, j)
        # ponts : une route au-dessus du lit du fleuve
        self.ponts = []
        for t in self.troncons:
            if t.niveau not in ("SOL", "PONT", "VIADUC"):
                continue
            dedans = None
            for i, p in enumerate(t.points):
                sur_lit = self.fleuve.sur_lit(p)
                if sur_lit and dedans is None:
                    dedans = i
                elif not sur_lit and dedans is not None:
                    self.ponts.append((t.nom, t.points[dedans], t.points[i - 1], t.s[i - 1] - t.s[dedans]))
                    dedans = None

    # -- contrôle

    def controler(self):
        erreurs, remarques = [], []
        self.analyser()
        # tout est relié
        parent = {t.nom: t.nom for t in self.troncons}

        def chef(n):
            while parent[n] != n:
                parent[n] = parent[parent[n]]
                n = parent[n]
            return n

        def unir(a, b):
            parent[chef(a)] = chef(b)

        for _, noms, _ in self.carrefours:
            noms = list(noms)
            for n in noms[1:]:
                unir(noms[0], n)
        for _, a, _, b, _ in self.liaisons:
            unir(a, b)
        groupes = defaultdict(list)
        for t in self.troncons:
            groupes[chef(t.nom)].append(t.nom)
        if len(groupes) > 1:
            plus_grand = max(groupes.values(), key=len)
            for g in groupes.values():
                if g is not plus_grand:
                    erreurs.append(f"routes isolées du reste : {', '.join(sorted(g))}")
        for t in self.troncons:
            if t.sortie:
                erreurs.append(f"{t.nom} : « sortie » n'est plus permis (aucune impasse, aucune route ne s'arrête au bord)")
        for p, nom in self.impasses:
            erreurs.append(f"{nom} : impasse en ({p[0]:.0f}, {p[1]:.0f}) (ni carrefour, ni suite)")
        zones = Cases(ZONE_CARREFOUR_M)
        for z in [c[0] for c in self.carrefours] + [j[0] for j in self.joints if len(j[1]) >= 3]:
            zones.ajouter(z, z)
        # deux tronçons qui se suivent : ni cassure, ni bosse au raccord
        for p, bouts in self.joints:
            if len(bouts) != 2 or any(dist(p, c[0]) < FUSION_CARREFOUR_M for c in self.carrefours
                                      if bouts[0][0] in c[1] or bouts[1][0] in c[1]):
                continue
            (na, ia), (nb, ib) = bouts
            ta, tb = self.par_nom[na], self.par_nom[nb]
            k = max(1, int(20 / PAS_M))
            # sens de parcours : on sort de A par son bout, on entre dans B par le sien
            sa = ta.points[ia] if ia == 0 else ta.points[-1]
            da = (ta.points[0][0] - ta.points[1][0], ta.points[0][1] - ta.points[1][1]) if ia == 0 else \
                 (ta.points[-1][0] - ta.points[-2][0], ta.points[-1][1] - ta.points[-2][1])
            db = (tb.points[1][0] - tb.points[0][0], tb.points[1][1] - tb.points[0][1]) if ib == 0 else \
                 (tb.points[-2][0] - tb.points[-1][0], tb.points[-2][1] - tb.points[-1][1])
            cos_c = (da[0] * db[0] + da[1] * db[1]) / ((math.hypot(*da) * math.hypot(*db)) or 1.0)
            cassure = math.degrees(math.acos(max(-1.0, min(1.0, cos_c))))
            if cassure > CASSURE_MAX_DEG:
                erreurs.append(f"{na} -> {nb} : cassure de {cassure:.0f}° en ({sa[0]:.0f}, {sa[1]:.0f}) (raccord sans carrefour)")
                continue

            def pente_sortie(tr, i):
                if i == 0:
                    return (tr.z[0] - tr.z[k]) / ((tr.s[k] - tr.s[0]) or 1.0)
                return (tr.z[-1] - tr.z[-1 - k]) / ((tr.s[-1] - tr.s[-1 - k]) or 1.0)

            pa = pente_sortie(ta, ia)
            pb = -pente_sortie(tb, ib)
            ecart = abs(pb - pa)
            vise = max(ta.type.rayon_long_min, tb.type.rayon_long_min)
            if ecart > 1e-6 and 20.0 / ecart < 0.9 * vise:
                erreurs.append(f"{na} -> {nb} : bosse au raccord en ({sa[0]:.0f}, {sa[1]:.0f}) (pentes {100 * pa:.1f} % puis "
                               f"{100 * pb:.1f} %, raccord de {20.0 / ecart:.0f} m pour {vise:.0f} m au moins)")

        def pres_carrefour(p, rayon=ZONE_CARREFOUR_M):
            return any(dist(p, z) < rayon for z in zones.autour(p, rayon))

        for t in self.troncons:
            # dans la zone de jeu, à BORD_CARTE_M au moins du mur (bord de la route compris)
            if self.contour:
                for p in t.points[::2] + t.points[-1:]:
                    mur = min(distance_segment(p, a, b)[0] for a, b in zip(self.contour, self.contour[1:] + self.contour[:1]))
                    if not dans_polygone(p, self.contour) or mur < t.type.largeur / 2 + BORD_CARTE_M:
                        erreurs.append(f"{t.nom} : à moins de {BORD_CARTE_M:.0f} m du mur de la zone de jeu en ({p[0]:.0f}, {p[1]:.0f})")
                        break
            # rayon des virages, pente et raccords de pente, hors des carrefours
            pas = max(1, int(10 / PAS_M))
            rayon_min, ou = float("inf"), None
            pente_max, ou_pente = 0.0, None
            long_min, ou_long = float("inf"), None
            k = max(1, int(20 / PAS_M))
            for i in range(pas, len(t.points) - pas):
                p = t.points[i]
                if pres_carrefour(p):
                    continue
                r = rayon_trois_points(t.points[i - pas], p, t.points[i + pas])
                if r < rayon_min:
                    rayon_min, ou = r, p
                ds = t.s[i + 1] - t.s[i]
                if ds > 0:
                    pente = 100 * abs(t.z[i + 1] - t.z[i]) / ds
                    if pente > pente_max:
                        pente_max, ou_pente = pente, p
                if k <= i < len(t.points) - k:
                    d1, d2 = t.s[i] - t.s[i - k], t.s[i + k] - t.s[i]
                    if d1 > 0 and d2 > 0:
                        courbure = abs((t.z[i + k] - t.z[i]) / d2 - (t.z[i] - t.z[i - k]) / d1) / (0.5 * (d1 + d2))
                        if courbure > 1e-9 and 1 / courbure < long_min:
                            long_min, ou_long = 1 / courbure, p
            t.rayon_min_mesure, t.pente_max_mesuree, t.rayon_long_mesure = rayon_min, pente_max, long_min
            if long_min < 0.9 * t.type.rayon_long_min:
                erreurs.append(f"{t.nom} ({t.type.nom}) : raccord de pente de {long_min:.0f} m en ({ou_long[0]:.0f}, "
                               f"{ou_long[1]:.0f}), {t.type.rayon_long_min:.0f} m au moins (la voiture décollerait)")
            if rayon_min < 0.9 * t.type.rayon_min:
                erreurs.append(f"{t.nom} ({t.type.nom}) : virage de {rayon_min:.0f} m en ({ou[0]:.0f}, {ou[1]:.0f}), "
                               f"{t.type.rayon_min:.0f} m au moins pour {t.type.vitesse:.0f} km/h")
            if pente_max > t.type.pente_max + 0.5:
                erreurs.append(f"{t.nom} ({t.type.nom}) : pente de {pente_max:.1f} % en ({ou_pente[0]:.0f}, {ou_pente[1]:.0f}), "
                               f"{t.type.pente_max:.0f} % au plus")
            # pas sur l'eau : un pont ne passe que le fleuve ; ni la mer ni le lac pour personne (sauf sous terre)
            if t.niveau != "TUNNEL":
                demi = t.type.largeur / 2
                for p in t.points[::2]:
                    if t.niveau not in ("PONT", "QUAI", "RAMPE") and self.fleuve.degagement(p) < demi - 1.0:
                        erreurs.append(f"{t.nom} : sur le fleuve sans pont en ({p[0]:.0f}, {p[1]:.0f})")
                        break
                    if self.relief.dans_lac(p, demi):
                        erreurs.append(f"{t.nom} : dans le lac en ({p[0]:.0f}, {p[1]:.0f})")
                        break
                    if self.relief.dans_mer(p, demi):
                        erreurs.append(f"{t.nom} : dans la mer en ({p[0]:.0f}, {p[1]:.0f})")
                        break
            if t.niveau in ("QUAI", "RAMPE"):
                mouille = next((p for p in t.points[::2] if self.fleuve.dans_eau(p)), None)
                if mouille:
                    erreurs.append(f"{t.nom} : dans l'eau en ({mouille[0]:.0f}, {mouille[1]:.0f})")
        # deux routes parallèles qui se chevauchent sans se croiser (seulement les paires qui partagent des cases)
        paires = set()
        for liste in self.cases.cases.values():
            noms = {o.nom for o, _ in liste}
            if len(noms) > 1:
                for a in noms:
                    for b in noms:
                        if a < b:
                            paires.add((a, b))
        communs = defaultdict(list)
        for p, noms, _ in self.carrefours:
            for a in noms:
                for b in noms:
                    if a < b:
                        communs[(a, b)].append(p)
        for p, bouts in self.joints:
            for a, _ in bouts:
                for b, _ in bouts:
                    if a < b:
                        communs[(a, b)].append(p)
        for a, b in sorted(paires):
            t1, t2 = self.par_nom[a], self.par_nom[b]
            if t1.route == t2.route:
                continue
            seuil = (t1.type.largeur + t2.type.largeur) / 2 + 2
            exempte = seuil / math.tan(math.radians(ARRIVEE_MIN_DEG)) + 5
            trop_pres = 0
            for i in range(0, len(t1.points), 4):
                p = t1.points[i]
                if any(dist(p, c) < exempte for c in communs[(a, b)]):
                    continue
                for o, j in self.cases.autour(p, seuil):
                    if o is not t2:
                        continue
                    d, _, u = distance_segment(p, o.points[j], o.points[j + 1])
                    if d < seuil and abs(t1.z[i] - (o.z[j] + (o.z[j + 1] - o.z[j]) * u)) < ECART_NIVEAU_M:
                        trop_pres += 1
                        break
            if trop_pres * 4 * PAS_M > 60:
                erreurs.append(f"{t1.nom} et {t2.nom} se chevauchent sur environ {trop_pres * 4 * PAS_M:.0f} m")
        # aucune rue tracée n'arrive sur la voie rapide
        for p, noms, _ in self.carrefours:
            if any(self.par_nom[n].tracee for n in noms) and any(self.par_nom[n].type.nom in SANS_RUE for n in noms):
                erreurs.append(f"une rue tracée arrive sur la voie rapide en ({p[0]:.0f}, {p[1]:.0f}) : {', '.join(sorted(noms))}")
        # le plan des routes du jeu : aucun noeud de degré 1, un seul morceau
        g = self.graphe()
        degre = defaultdict(int)
        for e in g["aretes"]:
            degre[e["de"]] += 1
            degre[e["a"]] += 1
        for n in g["noeuds"]:
            if degre[n["id"]] == 1:
                erreurs.append(f"plan des routes : cul-de-sac au noeud {n['id']} ({n['x']:.0f}, {n['y']:.0f})")
        chefs = {n["id"]: n["id"] for n in g["noeuds"]}

        def chef_n(n):
            while chefs[n] != n:
                chefs[n] = chefs[chefs[n]]
                n = chefs[n]
            return n

        for e in g["aretes"]:
            chefs[chef_n(e["de"])] = chef_n(e["a"])
        morceaux = {chef_n(n["id"]) for n in g["noeuds"]}
        if len(morceaux) > 1:
            erreurs.append(f"plan des routes : {len(morceaux)} morceaux séparés au lieu d'un seul")
        # la zone de jeu (GAME_DESIGN §2 : de 1,35 à 1,65 km², d'un seul tenant)
        if self.contour:
            aire = aire_polygone(self.contour) / 1e6
            if not AIRE_JEU_KM2[0] <= aire <= AIRE_JEU_KM2[1]:
                erreurs.append(f"zone de jeu : {aire:.2f} km² (il faut de {AIRE_JEU_KM2[0]} à {AIRE_JEU_KM2[1]} km²)")
        # les lieux
        self.lieux = self.poser_lieux(erreurs)
        if self.contour:
            for l in self.lieux:
                if not dans_polygone((l["x"], l["y"]), self.contour):
                    erreurs.append(f"lieu {l['Name']} hors de la zone de jeu en ({l['x']:.0f}, {l['y']:.0f})")
        # étape 1 (12/11) : nombres recalculés pour 2 km² par S13 (TBE0, TASKS/ASSETS-A-FOURNIR.md) ; GAME_DESIGN §4
        attendus = {"SUPERETTE": 4, "MAISON": 3, "ARMURERIE": 2, "BIJOUTERIE": 1, "ENTREPOT": 1, "BANQUE": 1,
                    "BANQUE_INTERNATIONALE": 1, "MUSEE": 1, "VILLA": 1, "COMMISSARIAT": 1, "BOUTIQUE": 1, "PLANQUE": 2, "EXTRACTION": 3,
                    "PHARMACIE": 2, "TABAC": 2, "BAR": 2, "BOULANGERIE": 3, "SNACK": 1, "MARCHE": 1, "GARE": 1}   # 13/11 soir (S13) : hypermarchés retirés
        compte = defaultdict(int)
        for l in self.lieux:
            compte[l["type"]] += 1
        for t, n in attendus.items():
            if compte[t] != n:
                erreurs.append(f"lieux : {compte[t]} {t} au lieu de {n} (GAME_DESIGN.md §4, fiche TM3)")
        nb_ponts = sum(1 for nom, _, _, _ in self.ponts
                       if self.par_nom[nom].niveau in ("PONT", "VIADUC") and "BARRAGE" not in nom.upper())
        if nb_ponts < PONTS_ATTENDUS:
            erreurs.append(f"seulement {nb_ponts} ponts sur le fleuve ({PONTS_ATTENDUS} sur le croquis, barrage à part)")
        return erreurs, remarques

    def graphe(self):
        """Le plan des routes pour le jeu (circulation TM2, pilote d'essai, mini-carte) : noeuds (carrefours, raccords, bouts) et
        arêtes (morceaux de tronçon entre deux noeuds), avec largeur, voies, sens, vitesse et niveau."""
        noeuds = []
        rangement = Cases(FUSION_CARREFOUR_M)

        def nouveau(p, z):
            n = {"id": len(noeuds), "x": round(p[0], 1), "y": round(p[1], 1), "z": round(z, 2)}
            noeuds.append(n)
            rangement.ajouter(p, n)
            return n["id"]

        def noeud(p, z):
            for n in rangement.autour(p):
                if dist(p, (n["x"], n["y"])) < FUSION_CARREFOUR_M and abs(z - n["z"]) < ECART_NIVEAU_M:
                    return n["id"]
            return nouveau(p, z)

        def abscisse(t, p):
            return min(range(len(t.points)), key=lambda k: dist(p, t.points[k]))

        sur = defaultdict(list)          # tronçon -> [(indice du point, noeud)]
        for p, noms, bouts in self.carrefours:
            premier = self.par_nom[sorted(noms)[0]]
            nid = nouveau(p, premier.z[abscisse(premier, p)])
            for nom in noms:
                t = self.par_nom[nom]
                arrivees = [i for n, i in bouts if n == nom]
                sur[nom].append((arrivees[0] if arrivees else abscisse(t, p), nid))
        for p, bouts in self.joints:
            a, ia = bouts[0]
            nid = noeud(p, self.par_nom[a].z[ia])
            for nom, i in bouts:
                sur[nom].append((i, nid))
        aretes = []
        troncons = []
        for t in self.troncons:
            liste = sur[t.nom]
            if not t.boucle:
                for i in (0, len(t.points) - 1):
                    if not any(abs(i - j) <= 2 for j, _ in liste):
                        liste.append((i, noeud(t.points[i], t.z[i])))
            liste = sorted(set(liste))
            paires = list(zip(liste, liste[1:]))
            if t.boucle and liste:
                paires.append((liste[-1], (liste[0][0] + len(t.points) - 1, liste[0][1])))
            for (i0, n0), (i1, n1) in paires:
                if n0 == n1 and not (t.boucle and len(liste) == 1):
                    continue
                s0 = t.s[i0]
                s1 = t.s[i1] if i1 < len(t.s) else t.longueur + t.s[i1 - len(t.points) + 1]
                aretes.append({"de": n0, "a": n1, "troncon": t.nom, "type": t.type.nom, "niveau": t.niveau,
                               "s_de": round(s0, 1), "s_a": round(s1, 1), "longueur": round(s1 - s0, 1),
                               "largeur": t.type.largeur, "chaussee": t.type.chaussee, "voies_par_sens": t.type.voies,
                               "sens_unique": t.type.sens_unique, "vitesse_kmh": t.type.vitesse})
            pas = max(1, int(10 / PAS_M))
            troncons.append({"nom": t.nom, "type": t.type.nom, "niveau": t.niveau, "boucle": t.boucle,
                             "points": [[round(p[0], 1), round(p[1], 1), round(t.z[i], 2)]
                                        for i, p in enumerate(t.points) if i % pas == 0 or i == len(t.points) - 1]})
        return {"carte": CARTE, "repere": "x nord, y est, z haut, en mètres (unités d'Unreal / 100)",
                "noeuds": noeuds, "aretes": aretes, "troncons": troncons}

    def poser_lieux(self, erreurs):
        """Chaque lieu au bord de la route permise la plus proche de son point visé (cible), du côté de ce point, tourné vers
        la route ; glissé le long de la route (pas de 10 m, 80 m au plus) s'il mordait sur une autre route ou sur l'eau."""
        permises = [t for t in self.troncons if t.niveau == "SOL" and t.type.nom not in SANS_LIEU]
        lieux = []
        for l in self.lieux_plan:
            if l.get("cible"):
                cible = lire_points(l["cible"])[0]
                t, i = min(((t, i) for t in permises if not (t.type.nom == "RUELLE" and l["type"] in SANS_RUELLE)
                            for i in range(0, len(t.points), 2)),
                           key=lambda ti: dist(cible, ti[0].points[ti[1]]))
                cote = None
            else:
                t = self.par_nom.get(l.get("route", ""))
                if not t:
                    erreurs.append(f"lieu {l['Name']} : ni cible, ni route connue")
                    continue
                s_vise = nombre(l, "s_m")
                i = min(range(len(t.points)), key=lambda k: abs(t.s[k] - s_vise))
                cible, cote = None, 1 if l.get("cote") == "G" else -1
            recul = nombre(l, "recul_m")
            longueur, largeur = nombre(l, "longueur_m"), nombre(l, "largeur_m")
            essais = [i] + [i + s * k for k in range(2, 17, 2) for s in (1, -1)]
            pose, problemes = None, []
            for j in essais:
                if not 0 <= j < len(t.points):
                    continue
                a, b = t.points[max(0, j - 1)], t.points[min(len(t.points) - 1, j + 1)]
                dx, dy = b[0] - a[0], b[1] - a[1]
                n = math.hypot(dx, dy) or 1.0
                gauche = (dy / n, -dx / n)
                c = cote
                if c is None:
                    v = (cible[0] - t.points[j][0], cible[1] - t.points[j][1])
                    c = 1 if v[0] * gauche[0] + v[1] * gauche[1] >= 0 else -1
                z = t.z[j]
                for plus in RECULS_M:
                    d = t.type.largeur / 2 + recul + plus + largeur / 2
                    p = (t.points[j][0] + gauche[0] * d * c, t.points[j][1] + gauche[1] * d * c)
                    problemes = self.mord_sur_une_rue(p, z, gauche, longueur, largeur) or self.probleme_lieu(p, z, longueur, largeur, t)
                    if not problemes:
                        break
                if not problemes:
                    regard = (-gauche[0] * c, -gauche[1] * c)
                    pose = (p, z, math.degrees(math.atan2(regard[1], regard[0])))
                    break
            if pose is None:
                erreurs.append(f"lieu {l['Name']} : aucune place libre au bord de {t.nom} ({', '.join(problemes)})")
                continue
            p, z, lacet = pose
            if cible is not None and dist(cible, p) > LIEU_LOIN_M:
                erreurs.append(f"lieu {l['Name']} : posé à {dist(cible, p):.0f} m de son point visé ({LIEU_LOIN_M:.0f} m au plus)")
            quartier = next((q["Name"] for q in self.quartiers if dans_polygone(p, q["poly"])), "")
            if l.get("quartier") and quartier != l["quartier"]:
                erreurs.append(f"lieu {l['Name']} : dans le quartier « {quartier or 'aucun'} », pas « {l['quartier']} »")
            lieux.append(dict(l, x=p[0], y=p[1], z=z, lacet=lacet, quartier_trouve=quartier, route_trouvee=t.nom))
        return lieux

    def mord_sur_une_rue(self, p, z, normale, longueur, largeur):
        """[] si le contour du lieu (longueur le long de la rue, largeur en profondeur) laisse libre toute l'emprise des rues, la
        sienne comprise, même quand elle tourne (coins compris : probleme_lieu ne regarde qu'un cercle)."""
        ux, uy = -normale[1], normale[0]
        contour = [(p[0] + ux * a * longueur + normale[0] * b * largeur, p[1] + uy * a * longueur + normale[1] * b * largeur)
                   for a in [k / 16 - 0.5 for k in range(17)] for b in (-0.5, -0.25, 0.0, 0.25, 0.5)]
        for o, j in self.cases.autour(p, math.hypot(longueur, largeur) / 2 + 40):
            if abs(o.z[j] - z) < 3 and any(distance_segment(q, o.points[j], o.points[j + 1])[0] < o.type.largeur / 2 - 0.05 for q in contour):
                return [f"mord sur {o.nom}"]
        return []

    def probleme_lieu(self, p, z, longueur, largeur, t):
        """Ce qui empêche de poser un lieu ici : [] si la place est libre."""
        problemes = []
        rayon = max(longueur, largeur) / 2 - 1
        for o, j in self.cases.autour(p, rayon + 40):
            if o is t:
                continue
            d, _, u = distance_segment(p, o.points[j], o.points[j + 1])
            zo = o.z[j] + (o.z[j + 1] - o.z[j]) * u
            if d < o.type.largeur / 2 + rayon and abs(zo - z) < 3:
                problemes.append(f"sur la route {o.nom}")
                break
        if self.fleuve.degagement(p) < rayon:
            problemes.append("dans le fleuve")
        if self.relief.dans_lac(p, rayon) or self.relief.dans_mer(p, rayon):
            problemes.append("dans l'eau")
        return problemes

    # -- sorties

    def ecrire_lieux(self):
        colonnes = ["Name", "type", "carte", "x_m", "y_m", "z_m", "lacet_deg", "longueur_m", "largeur_m", "points_fouille",
                    "fouille_rapide_s", "fouille_discrete_s", "restock_s", "nom_affiche"]     # nom_affiche : TM3h, 07/11
        with open(os.path.join(self.dossier, "Lieux_VilleNeuve.csv"), "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerow(colonnes)
            for l in self.lieux:
                w.writerow([l["Name"], l["type"], CARTE, f"{l['x']:.1f}", f"{l['y']:.1f}", f"{l['z']:.1f}", f"{l['lacet']:.0f}",
                            l["longueur_m"], l["largeur_m"], l.get("points_fouille", ""), l.get("fouille_rapide_s", ""),
                            l.get("fouille_discrete_s", ""), l.get("restock_s", ""), l.get("nom_affiche", "")])

    def bilan(self):
        lignes = []
        par_type = defaultdict(float)
        for t in self.troncons:
            par_type[t.type.nom] += t.longueur
        if self.contour:
            lignes.append(f"Zone de jeu (murs invisibles) : {aire_polygone(self.contour) / 1e6:.2f} km² ; sol : "
                          f"{X_MAX - X_MIN:.0f} x {Y_MAX - Y_MIN:.0f} m ({(X_MAX - X_MIN) * (Y_MAX - Y_MIN) / 1e6:.2f} km²)")
        lignes.append(f"Routes : {sum(par_type.values()) / 1000:.1f} km en {len(self.troncons)} tronçons")
        for nom in self.types:
            if par_type[nom]:
                lignes.append(f"  {nom:<10} {par_type[nom] / 1000:6.2f} km  (largeur {self.types[nom].largeur:.0f} m)")
        lignes.append(f"Carrefours : {len(self.carrefours)} ; passages à deux hauteurs : {len(self.passages)} ; "
                      f"ponts sur le fleuve : {len(self.ponts)}")
        for nom, a, b, longueur in self.ponts:
            lignes.append(f"  pont de {nom} ({a[0]:.0f}, {a[1]:.0f}) : {longueur:.0f} m")
        voie_rapide = sum(t.longueur for t in self.troncons if t.type.nom == "AUTOROUTE")
        if voie_rapide:
            lignes.append(f"Voie rapide : {voie_rapide / 1000:.2f} km, {voie_rapide / (300 / 3.6):.0f} s à 300 km/h")
        tracees = [t for t in self.troncons if t.tracee]
        lignes.append(f"Rues tracées : {len(tracees)} ({sum(t.longueur for t in tracees) / 1000:.1f} km) ; par quartier : "
                      + ", ".join(f"{n} {k}" for n, k in self.rues_par_quartier.items()))
        lignes.append(f"Impasses : {len(self.impasses)}")
        droites = []
        for t in self.troncons:
            debut, longueur = None, 0.0
            for i in range(1, len(t.points) - 1):
                r = rayon_trois_points(t.points[i - 1], t.points[i], t.points[i + 1])
                if r > 3000:
                    debut = i if debut is None else debut
                else:
                    if debut is not None:
                        droites.append((t.s[i] - t.s[debut], t.nom))
                    debut = None
            if debut is not None:
                droites.append((t.s[-1] - t.s[debut], t.nom))
        droites.sort(reverse=True)
        lignes.append("Plus longues lignes droites : " + ", ".join(f"{n} {l:.0f} m" for l, n in droites[:5]))
        for q in self.quartiers:
            lignes.append(f"Quartier {q['Name']:<14} {aire_polygone(q['poly']) / 1e6:.2f} km²")
        for t in self.troncons:
            if hasattr(t, "rayon_min_mesure") and not t.tracee:
                lignes.append(f"  {t.nom:<16} {t.type.nom:<9} {t.longueur:6.0f} m, virage le plus serré "
                              f"{min(t.rayon_min_mesure, 99999):6.0f} m, pente max {t.pente_max_mesuree:4.1f} %")
        return lignes

    def dessiner(self, chemin):
        echelle = 0.5                       # pixels par mètre
        marge = 30
        largeur_px = int((Y_MAX - Y_MIN) * echelle) + 2 * marge
        cote = int((X_MAX - X_MIN) * echelle) + 2 * marge

        def e(p):
            return ((p[1] - Y_MIN) * echelle + marge, (X_MAX - p[0]) * echelle + marge)

        def chemin_svg(points, ferme=False):
            d = " ".join(("M" if k == 0 else "L") + f"{e(p)[0]:.1f} {e(p)[1]:.1f}" for k, p in enumerate(points))
            return d + (" Z" if ferme else "")

        couleurs = {"CENTRE": "#E6CFAE", "RESIDENTIEL": "#E2C3A6", "ACTIVITES": "#CFC8BC", "COMMERCES": "#F0D9A6",
                    "PORT": "#C7C2B9", "CITE": "#D8B6A3", "VILLAS": "#EBE0C8", "VILLAGE": "#EBE0C8", "AFFAIRES": "#A9BCD0",
                    "CHAMPS": "#DDD49A", "FORET": "#93B97C", "PLAGE": "#F0DDA0", "PARC": "#B5D39C", "COLLINE": "#E3C9A0",
                    "SUD": "#EAD9C0", "PAVILLONS": "#E9E0C8", "CHANTIER": "#D8CDB8", "BOIS": "#A9C98A"}
        sans_nom = {"CHAMPS", "FORET", "PLAGE", "PARC"}
        s = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{max(largeur_px, 760)}" height="{cote + 60}" '
             f'viewBox="0 0 {max(largeur_px, 760)} {cote + 60}" font-family="sans-serif">',
             f'<rect width="{max(largeur_px, 760)}" height="{cote + 60}" fill="#F4F1EA"/>',
             f'<rect x="{marge}" y="{marge}" width="{largeur_px - 2 * marge}" height="{cote - 2 * marge}" fill="#E9E3D0" stroke="#999"/>']
        # montagnes des bords : bandes de plus en plus foncées vers le bord
        for f in self.relief.formes:
            if f["type"] != "TALUS":
                continue
            largeur = nombre(f, "rayon_m")
            for c in [c for c in (f.get("cotes") or "N|S|E|O").split("|") if c]:
                for k in range(4):
                    l = largeur * (1 - k / 4)
                    coin = {"N": (X_MAX, Y_MIN), "S": (X_MIN + l, Y_MIN), "E": (X_MAX, Y_MAX - l), "O": (X_MAX, Y_MIN)}[c]
                    w, h = {"N": (Y_MAX - Y_MIN, l), "S": (Y_MAX - Y_MIN, l), "E": (l, X_MAX - X_MIN), "O": (l, X_MAX - X_MIN)}[c]
                    u, v = e(coin)
                    s.append(f'<rect x="{u:.1f}" y="{v:.1f}" width="{w * echelle:.1f}" height="{h * echelle:.1f}" '
                             f'fill="#6E8F55" opacity="0.18"/>')
        for q in self.quartiers:
            s.append(f'<path d="{chemin_svg(q["poly"], True)}" fill="{couleurs.get(q["type"], "#DDD")}" '
                     f'stroke="{"none" if q["type"] in sans_nom else "#B9AE98"}" stroke-width="1"/>')
        for f in self.relief.formes:
            if f["type"] == "COLLINE":
                c, r = lire_points(f["centre"])[0], nombre(f, "rayon_m")
                for k in (1.0, 0.66, 0.33):
                    u, v = e(c)
                    s.append(f'<circle cx="{u:.1f}" cy="{v:.1f}" r="{r * k * echelle:.1f}" fill="none" stroke="#A8865A" '
                             f'stroke-dasharray="5 4"/>')
        for c, ns, eo, _ in self.relief.lacs():
            u, v = e(c)
            s.append(f'<ellipse cx="{u:.1f}" cy="{v:.1f}" rx="{eo * echelle:.1f}" ry="{ns * echelle:.1f}" fill="#7FB3E0"/>')
        for m, _ in self.relief.mers:
            s.append(f'<path d="{chemin_svg(m, True)}" fill="#7FB3E0"/>')
        fl = self.fleuve
        lit = fl.berge(1) + list(reversed(fl.berge(-1)))
        s.append(f'<path d="{chemin_svg(lit, True)}" fill="#B9CDE0"/>')
        eau = fl.berge(1, -fl.quai) + list(reversed(fl.berge(-1, -fl.quai)))
        s.append(f'<path d="{chemin_svg(eau, True)}" fill="#6FA3D6"/>')
        ile = [i for i in range(len(fl.ligne)) if fl.ile(fl.s[i]) > 0.5]
        if ile:
            bord_n = [decaler(fl.ligne[max(0, i - 1):i + 2], fl.ile(fl.s[i]) / 2)[min(i, 1)] for i in ile]
            bord_s = [decaler(fl.ligne[max(0, i - 1):i + 2], -fl.ile(fl.s[i]) / 2)[min(i, 1)] for i in ile]
            s.append(f'<path d="{chemin_svg(bord_n + list(reversed(bord_s)), True)}" fill="#A9BCD0" stroke="#7D8A99"/>')
        ordre = {"TUNNEL": 0, "QUAI": 1, "RAMPE": 2, "SOL": 3, "PONT": 4, "VIADUC": 5}
        for t in sorted(self.troncons, key=lambda t: (ordre.get(t.niveau, 3), t.type.nom == "AUTOROUTE", t.type.largeur)):
            largeur = max(1.5, t.type.largeur * echelle)
            d = chemin_svg(t.points, t.boucle)
            if t.niveau == "TUNNEL":
                s.append(f'<path d="{d}" fill="none" stroke="#55555F" stroke-width="{largeur:.1f}" stroke-dasharray="12 8" '
                         f'opacity="0.7"/>')
                continue
            if t.type.nom == "PISTE":
                s.append(f'<path d="{d}" fill="none" stroke="#7D6444" stroke-width="{largeur:.1f}" stroke-dasharray="9 6"/>')
                continue
            bord = "#3F3F48" if t.niveau in ("PONT", "VIADUC") else ("#9A5B12" if t.type.nom == "AUTOROUTE" else "#8F8F98")
            dessus = "#F0A030" if t.type.nom == "AUTOROUTE" else "#FFFFFF"
            epaisseur = largeur + (3 if t.niveau == "PONT" else 1.6)
            s.append(f'<path d="{d}" fill="none" stroke="{bord}" stroke-width="{epaisseur:.1f}" stroke-linejoin="round"/>')
            s.append(f'<path d="{d}" fill="none" stroke="{dessus}" stroke-width="{largeur:.1f}" stroke-linejoin="round"/>')
        if self.contour:
            s.append(f'<path d="{chemin_svg(self.contour, True)}" fill="none" stroke="#C0392B" stroke-width="2.5" '
                     f'stroke-dasharray="10 6"/>')
        couleurs_lieux = {"COMMISSARIAT": "#1F4FB8", "PLANQUE": "#3F6E2B", "EXTRACTION": "#7B6FB0", "BOUTIQUE": "#C0398B"}
        for l in getattr(self, "lieux", []):
            u, v = e((l["x"], l["y"]))
            c = couleurs_lieux.get(l["type"], "#F26A1B")
            r = 8 if l["type"] == "COMMISSARIAT" else 6
            s.append(f'<circle cx="{u:.1f}" cy="{v:.1f}" r="{r}" fill="{c}" stroke="white" stroke-width="1.5"/>')
        for q in self.quartiers:
            if q["type"] in sans_nom:
                continue
            u, v = e(R._centre(q["poly"]))
            s.append(f'<text x="{u:.1f}" y="{v:.1f}" font-size="17" font-weight="bold" fill="#22252B" text-anchor="middle" '
                     f'stroke="#FBF9F4" stroke-width="4" paint-order="stroke" opacity="0.9">{q.get("titre") or q["Name"]}</text>')
        y0 = cote + 25
        s.append(f'<line x1="{marge}" y1="{y0}" x2="{marge + 500 * echelle}" y2="{y0}" stroke="#333" stroke-width="3"/>')
        s.append(f'<text x="{marge}" y="{y0 + 18}" font-size="13" fill="#333">500 m</text>')
        s.append(f'<text x="{marge + 280}" y="{y0 - 4}" font-size="13" fill="#333">Routes à l’échelle (largeur réelle). '
                 f'Bord foncé : pont ; tirets rouges : murs de la zone de jeu.</text>')
        s.append(f'<text x="{marge + 280}" y="{y0 + 14}" font-size="13" fill="#333">Pastilles orange : lieux à braquer ; bleu : '
                 f'commissariat ; vert : planques ; violet : sorties ; rose : boutique.</text>')
        s.append("</svg>")
        with open(chemin, "w", encoding="utf-8") as f:
            f.write("\n".join(s))


def main():
    plan = Plan()
    erreurs, remarques = plan.controler()
    os.makedirs(SORTIE, exist_ok=True)
    plan.dessiner(os.path.join(SORTIE, "plan.svg"))
    if "--lieux" in sys.argv:
        plan.ecrire_lieux()
        with open(os.path.join(DATA, "Graphe_VilleNeuve.json"), "w", encoding="utf-8") as f:
            json.dump(plan.graphe(), f, ensure_ascii=False, separators=(",", ":"))
    lignes = plan.bilan()
    lignes += [""] + [f"ERREUR : {e}" for e in erreurs] + [f"Remarque : {r}" for r in remarques]
    lignes.append(f"{len(erreurs)} erreur(s), {len(remarques)} remarque(s)")
    texte = "\n".join(lignes)
    with open(os.path.join(SORTIE, "plan.txt"), "w", encoding="utf-8") as f:
        f.write(texte + "\n")
    print(texte)
    return 1 if erreurs else 0


if __name__ == "__main__":
    sys.exit(main())
