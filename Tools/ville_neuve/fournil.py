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

PORTE_ARRIERE = (7.9, 9.3)              # salle -> arrière-boutique (derrière le comptoir)
PORTE_COUR = (5.2, 6.6)                 # arrière-boutique -> cour
H_PORTE = 2.5

# le pan coupé puis la façade de gauche, de la rue vers le fond (x, d)
PAN = (-5.69, 3.62)
GAUCHE = (-10.89, 14.71)

COMPTOIR_X = 7.85                       # son milieu ; le vendeur est entre lui et le mur de droite
COMPTOIR_D = (2.8, 8.0)
SUSPENSIONS = ((1.4, 5.2), (-2.0, 3.2), (-2.6, 7.2), (7.3, 3.9), (7.3, 6.9))     # les lampes pendues (x, d)

# les pièces de façade retirées (monde, m) : la vitrine du passage, et côté cour le panneau de la porte et celui du passage
RETIRER = (("M_RDC_Vitrine", (12.75, 0.0)), ("Vitre", (12.60, 0.08)), ("M_Metal", (4.27, FOND)), ("M_Metal", (10.60, FOND)))
VITRE_RETIREE = (11.15, 0.0)            # sa ligne de Data/VilleNeuve/Vitres.csv (le milieu de la travée)


def monde(x, d):
    return (COIN[0] + U[0] * x + D[0] * d, COIN[1] + U[1] * x + D[1] * d)


def local(px, py):
    a, b = px - COIN[0], py - COIN[1]
    return (a * U[0] + b * U[1], a * D[0] + b * D[1])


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
