"""DA5 : les cotes de la grande boutique témoin, « Le Fournil des Halles » (fiche TASKS/DA5-grandes-boutiques-qualite.md).

Immeuble d'angle 40, face au marché. Repère de la boutique : x le long de la façade de la petite rue, depuis le pan coupé
vers le passage ; d la profondeur, vers l'intérieur. monde(x, d) rend la place dans le plan de la ville (m).
Lu par boutiques_plan.py, blender/fournil_blocs.py, blender/marche.py, boutiques_donnees.py et poser_fournil.py."""
import math

# le coin de la façade (le pan coupé y finit), le sens de la façade et le sens vers l'intérieur
COIN = (-155.86, 18.77)
U = (-0.9760, 0.2188)
D = (-0.2188, -0.9760)

NOM = "HALLES_B042"                     # le lieu qui devient la grande boutique
ABSORBEES = ("HALLES_B039", "HALLES_B040")
AFFICHE = "Le Fournil des Halles"

Z = 0.14                                # le sol des boutiques
H = 4.0                                 # le plafond (rez-de-chaussée de 4,5 m)

X_DROITE = (9.57, 10.6)                 # le mur de droite (et le passage) : en façade, puis au fond côté cour
PASSAGE = ((9.57, 12.76), (10.6, 13.77))  # sa largeur en façade (d = 0), puis côté cour (d = FOND)
D_SALLE = 10.5                          # le mur entre la salle et l'arrière-boutique
FOND = 13.0                             # le mur de la cour
EP = 0.20

PORTE_COUR = (5.2, 6.6)                 # arrière-boutique -> cour
H_PORTE = 2.5

# le pan coupé puis la façade de gauche, de la rue vers le fond (x, d)
PAN = (-5.69, 3.62)
GAUCHE = (-10.89, 14.71)

# ---- la salle (31/12, image A) ------------------------------------------------------------------------------------
# On entre par la porte du pan coupé : le four est au fond à gauche, le comptoir courbe à droite. La salle a son repère,
# tourné sur cette porte : g vers la gauche, s vers le fond (mêmes sens que x et d). Derrière le mur de gauche : l'atelier
# (porte de la petite rue) ; derrière le mur du fond : la réserve (cour, porte de gauche).
_PAN_M = math.hypot(*PAN)
VERS_GAUCHE = (-PAN[0] / _PAN_M, -PAN[1] / _PAN_M)      # (x, d)
VERS_FOND = (PAN[1] / _PAN_M, -PAN[0] / _PAN_M)
PORTE_SALLE = (0.25 * PAN[0], 0.25 * PAN[1])            # le milieu de la porte, sur la façade
ANGLE_SALLE = math.degrees(math.atan2(VERS_GAUCHE[1], VERS_GAUCHE[0]))     # à ajouter au lacet d'un objet aligné sur x


def salle(g, s):
    """(x, d) d'un point de la salle."""
    return (PORTE_SALLE[0] + VERS_GAUCHE[0] * g + VERS_FOND[0] * s,
            PORTE_SALLE[1] + VERS_GAUCHE[1] * g + VERS_FOND[1] * s)


def en_salle(x, d):
    """(g, s) d'un point de la boutique."""
    a, b = x - PORTE_SALLE[0], d - PORTE_SALLE[1]
    return (a * VERS_GAUCHE[0] + b * VERS_GAUCHE[1], a * VERS_FOND[0] + b * VERS_FOND[1])


def direction(g, s):
    """Un sens de la salle, dit en (x, d)."""
    return (VERS_GAUCHE[0] * g + VERS_FOND[0] * s, VERS_GAUCHE[1] * g + VERS_FOND[1] * s)


SALLE_G = 3.0                           # le mur de gauche (g)
SALLE_S = 9.5                           # le mur du fond (s)
DROIT_FOND = -3.8                       # le mur de droite va du coin du pan coupé à ce g, au fond
RETOUR_X = 3.19                         # en façade le mur de gauche part droit entre deux vitrines, puis biaise
FACADE_D = 0.14                         # la face intérieure de la façade de la petite rue


def mur_droit(s):
    """g du mur de droite à la profondeur s."""
    g0 = en_salle(*PAN)[0]
    return g0 + (DROIT_FOND - g0) * s / SALLE_S


def s_retour():
    """s où le mur de gauche rejoint le retour de façade (x = RETOUR_X)."""
    return (RETOUR_X - PORTE_SALLE[0] - VERS_GAUCHE[0] * SALLE_G) / VERS_FOND[0]


def s_separation():
    """s où le mur de gauche prolongé rejoint le mur d = D_SALLE (atelier / réserve)."""
    return (D_SALLE - PORTE_SALLE[1] - VERS_GAUCHE[1] * SALLE_G) / VERS_FOND[1]


PORTE_ATELIER = (0.9, 2.2)              # dans le retour de façade (d)
PORTE_RESERVE = (-2.5, -1.15)           # dans le mur du fond (g)
PORTE_ATELIER_RESERVE = (10.4, 11.8)    # dans le mur de gauche prolongé (s)

# le comptoir : son axe (g, s), de l'avant droit vers le fond ; le vendeur est entre lui et le mur de droite
COMPTOIR = ((-2.55, 2.1), (-2.2, 4.6), (-1.3, 6.6), (-0.2, 8.0))
# les places du jeu (g, s)
VENDEUR = (-3.0, 5.2)
CLIENTS = ((-1.05, 5.2), (-1.3, 4.2))
FUITE = (-1.8, 9.25)


def comptoir_g(s):
    """g de l'axe du comptoir à la profondeur s."""
    for (g0, s0), (g1, s1) in zip(COMPTOIR, COMPTOIR[1:]):
        if s <= s1 or (g1, s1) == COMPTOIR[-1]:
            return g0 + (g1 - g0) * (s - s0) / (s1 - s0)


def comptoir_cap(s):
    """Le lacet (degrés, repère de la salle : 0 = vers g) de l'axe à la profondeur s."""
    for (g0, s0), (g1, s1) in zip(COMPTOIR, COMPTOIR[1:]):
        if s <= s1 or (g1, s1) == COMPTOIR[-1]:
            return math.degrees(math.atan2(s1 - s0, g1 - g0))


def comptoir_decale(ecart, s0=None, s1=None):
    """L'axe (ou son morceau de s0 à s1), écarté de `ecart` m vers la salle : points (g, s), raccords d'onglet."""
    pts = list(COMPTOIR)
    if s0 is not None:
        pts = [(comptoir_g(s0), s0)] + [p for p in COMPTOIR if s0 < p[1] < s1] + [(comptoir_g(s1), s1)]
    normales = []
    for (g0, a), (g1, b) in zip(pts, pts[1:]):
        L = math.hypot(g1 - g0, b - a)
        normales.append(((b - a) / L, -(g1 - g0) / L))
    out = []
    for i, (g, s) in enumerate(pts):
        n1, n2 = normales[max(i - 1, 0)], normales[min(i, len(normales) - 1)]
        k = ecart / (1.0 + n1[0] * n2[0] + n1[1] * n2[1])
        out.append((g + (n1[0] + n2[0]) * k, s + (n1[1] + n2[1]) * k))
    return out


FOUR = salle(1.75, 8.25)                # le milieu du dôme ; sa bouche regarde la porte
FOUR_ECHELLE = 0.82                     # en plan (l'image A : un four d'environ 2 m)
# les lampes pendues (x, d) : la salle, l'avant du comptoir, l'atelier
SUSPENSIONS = (salle(0.1, 5.4), salle(-2.4, 2.8), (6.2, 3.5))

# les pièces de façade retirées (monde, m) : la vitrine du passage, et côté cour le panneau de la porte et celui du passage
RETIRER = (("M_RDC_Vitrine", (12.75, 0.0)), ("Vitre", (12.60, 0.08)), ("M_Metal", (4.27, FOND)), ("M_Metal", (10.60, FOND)))
VITRE_RETIREE = (11.15, 0.0)            # sa ligne de Data/VilleNeuve/Vitres.csv (le milieu de la travée)


def monde(x, d):
    return (COIN[0] + U[0] * x + D[0] * d, COIN[1] + U[1] * x + D[1] * d)


def local(px, py):
    a, b = px - COIN[0], py - COIN[1]
    return (a * U[0] + b * U[1], a * D[0] + b * D[1])


# ---- le dehors (31/12, image A) : étals, porte, angles arrondis ------------------------------------------------------
_MARCHE = math.hypot(GAUCHE[0] - PAN[0], GAUCHE[1] - PAN[1])
# les trois façades : (départ, sens le long, normale vers la rue), en (x, d)
FACADES = {"rue": ((0.0, 0.0), (1.0, 0.0), (0.0, -1.0)),
           "pan": ((0.0, 0.0), (PAN[0] / _PAN_M, PAN[1] / _PAN_M), (-PAN[1] / _PAN_M, PAN[0] / _PAN_M)),
           "marche": (PAN, ((GAUCHE[0] - PAN[0]) / _MARCHE, (GAUCHE[1] - PAN[1]) / _MARCHE),
                      (-(GAUCHE[1] - PAN[1]) / _MARCHE, (GAUCHE[0] - PAN[0]) / _MARCHE))}


def facade(nom, t, o):
    """Le point à t m le long de la façade (depuis son départ), o m vers la rue."""
    (x, d), (ux, ud), (nx, nd) = FACADES[nom]
    return (x + ux * t + nx * o, d + ud * t + nd * o)


# la porte du pan coupé : t depuis le coin ; panneau fixe à gauche, passage, vantail fermé à droite
PORTE_AVANT = (0.25, 0.75, 2.25, 3.12)

# les cagettes : (x, d, sens de la largeur en degrés, dessous au-dessus du trottoir, contenu)
LARGE_CAGETTE, PROF_CAGETTE, HAUT_CAGETTE = 0.62, 0.40, 0.28


def _cagettes():
    out = []
    for nom, ts in (("rue", (0.75, 1.45, 2.15)), ("pan", (3.95, 4.65, 5.35))):
        cap = math.degrees(math.atan2(FACADES[nom][1][1], FACADES[nom][1][0]))
        for i, t in enumerate(ts):
            for o, z0, quoi in ((0.66, 0.0, ""), (0.66, HAUT_CAGETTE, "Baguette" if i != 2 else "Batard"),
                                (1.09, 0.0, ("Miche", "Batard", "Miche")[i])):
                out.append((*facade(nom, t, o), cap, z0, quoi))
    return tuple(out)


CAGETTES = _cagettes()

# les présentoirs en escalier derrière les vitrines : (façade, de t0 à t1) ; marches (dessus, de o0 à o1), o < 0 = dedans
PRESENTOIRS = (("rue", 0.40, 2.80), ("pan", 3.75, 6.35))
MARCHES = ((0.82, -0.50, -0.26), (1.06, -0.70, -0.50), (1.30, -0.90, -0.70))


def gauche(d):
    """x de la façade de gauche à la profondeur d."""
    if d <= PAN[1]:
        return PAN[0] * d / PAN[1]
    return PAN[0] + (GAUCHE[0] - PAN[0]) * (d - PAN[1]) / (GAUCHE[1] - PAN[1])


def droite(d):
    """x du mur de droite à la profondeur d (il suit le passage, un peu de biais)."""
    return X_DROITE[0] + (X_DROITE[1] - X_DROITE[0]) * d / FOND


def retiree(piece):
    """Vrai pour une pièce de moderne.json que le Fournil remplace (nom, (x, y, z) cm, …)."""
    x, y = piece[1][0] / 100, piece[1][1] / 100
    if piece[1][2] / 100 > 1.0:          # le rez-de-chaussée seulement
        return False
    return any(piece[0] == nom and math.dist((x, y), monde(*xd)) < 0.12 for nom, xd in RETIRER)


# le lieu du jeu : +x (le lacet) va du mur de droite vers la salle ; la caisse est ainsi le long du mur de droite
LACET = math.degrees(math.atan2(-U[1], -U[0]))
CENTRE_X, CENTRE_D = 2.0, 5.4
PROFONDEUR = 2 * (9.5 - CENTRE_X)        # largeur_m du lieu : fx = -1 tombe sur le mur de droite
LARGEUR = D_SALLE                        # longueur_m du lieu


def lieu(x, d):
    """(x, y) dans le repère du lieu (m) d'un point de la boutique."""
    return (round(CENTRE_X - x, 3), round(CENTRE_D - d, 3))
