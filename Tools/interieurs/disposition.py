"""Plans des intérieurs (fiche TASKS/TM3i-interieurs.md) : pur Python, sans Blender ni bibliothèque.

Lu par le programme Blender (`blender/interieur.py`), par le vérificateur (`verifier.py`) et par l'écriture des fichiers
d'échange (`ecrire_donnees.py`) : une seule source pour la coque, les meubles, les ouvertures et les repères.

Repère commun (fiche §3, accord avec les sessions fouille et commissariat) : origine au centre du lieu (position de
`Lieux_VilleNeuve.csv`), x vers la façade avant (le lieu « regarde » sa route), y vers la droite en regardant la rue depuis
l'intérieur, z vers le haut, en mètres (repère d'Unreal : X devant, Y à droite, Z en haut).

Pour écrire un plan lisiblement, on le dessine comme le croquis vu de dessus (`Tools/interieurs/croquis/croquis_interieurs.html`) :
X le long de la façade, depuis le côté de la ruelle (0) ; Y en profondeur, depuis le mur du fond (0) jusqu'à la façade (D).
`Plan.pc` passe de ce dessin au repère commun.
"""
import csv
import fnmatch
import math
import os
import zlib
from collections import namedtuple

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
DATA = os.path.join(RACINE, "Data", "Interieurs")

# rôles des boîtes : MUR, SOL, PLAFOND (coque) ; MEUBLE (bloque le passage) ; COUVERTURE (meuble qui arrête les balles, S13) ;
# DECOR (au mur ou en hauteur : ne bloque pas le passage) ; LAMPE (émissive, en hauteur)
Boite = namedtuple("Boite", "nom x0 y0 z0 x1 y1 z1 matiere role")
Ouverture = namedtuple("Ouverture", "nom genre face centre largeur hauteur allege verre")
Repere = namedtuple("Repere", "nom x y z lacet notes")
Battant = namedtuple("Battant", "nom x y z largeur hauteur epaisseur lacet lacet_ouvert matiere")
# charnière en (x, y, z) ; lacet : direction du battant fermé, depuis la charnière ; lacet_ouvert : direction du battant ouvert
Lumiere = namedtuple("Lumiere", "nom x y z largeur longueur rayon")
# un objet d'un pack du créateur posé à la place d'une ou de plusieurs boîtes du plan (fiche §2 bis, 07/11) : (x, y, z) = milieu
# du bas de la place, repère commun ; lacet = direction de la face avant de l'objet ; dx, dy, dz = taille de la place (axes du
# lieu) ; matiere = matière du style A qui remplace celle du pack ("" : celle du pack est gardée)
Mobilier = namedtuple("Mobilier", "nom maillage x y z lacet dx dy dz matiere notes")

BLOQUANTS = ("MUR", "MEUBLE", "COUVERTURE")
MUR = 0.2                    # épaisseur des murs intérieurs (Lumen : 10 cm au moins ; 20 cm retenus, étude §5)
HAUTEUR_YEUX = 1.65          # Data/Joueur.csv hauteur_yeux_cm
RAYON_AGENT = 0.34           # Data/Joueur.csv rayon_capsule_cm (C15)


def gabarits():
    """Interieurs.csv : une ligne par type."""
    with open(os.path.join(DATA, "Interieurs.csv"), newline="", encoding="utf-8") as f:
        return {l["type"]: l for l in csv.DictReader(f)}


class Plan:
    """Un intérieur dessiné comme le croquis : X le long de la façade (0 côté ruelle), Y en profondeur (0 au fond)."""

    def __init__(self, type_lieu, longueur, profondeur, plafond):
        self.type = type_lieu
        self.W = float(longueur)      # le long de la façade (axe y du repère commun)
        self.D = float(profondeur)    # en profondeur (axe x du repère commun)
        self.H = float(plafond)
        self.boites = []
        self.ouvertures = []
        self.reperes = []
        self.battants = []
        self.lumieres = []
        self.zone_personnel = []      # rectangles (X0, Y0, X1, Y1) du dessin : derrière le comptoir (fuite du gérant, S13)

    # ---------------------------------------------------------------- passage du dessin au repère commun
    def pc(self, X, Y):
        return (Y - self.D / 2.0, self.W / 2.0 - X)

    def cap(self, dX, dY):
        """Lacet (degrés, repère commun) d'une direction du dessin."""
        return round(math.degrees(math.atan2(-dX, dY)), 1)

    def boite(self, nom, X0, Y0, X1, Y1, z0, z1, matiere, role="MEUBLE"):
        xa, ya = self.pc(X0, Y0)
        xb, yb = self.pc(X1, Y1)
        b = Boite(nom, round(min(xa, xb), 4), round(min(ya, yb), 4), z0, round(max(xa, xb), 4), round(max(ya, yb), 4), z1,
                  matiere, role)
        self.boites.append(b)
        return b

    def repere(self, nom, X, Y, z, dX=0.0, dY=1.0, notes=""):
        x, y = self.pc(X, Y)
        self.reperes.append(Repere(nom, round(x, 3), round(y, 3), round(z, 3), self.cap(dX, dY), notes))

    def ouverture(self, nom, genre, face, debut, fin, hauteur, allege=0.0, verre=0):
        """face : AVANT (Y = D), ARRIERE (Y = 0), DROITE (X = 0, côté ruelle), GAUCHE (X = W) ; debut, fin : le long de la
        face dans le dessin (X pour AVANT et ARRIERE, Y pour DROITE et GAUCHE)."""
        if face in ("AVANT", "ARRIERE"):
            centre = self.W / 2.0 - (debut + fin) / 2.0            # y du repère commun
        else:
            centre = (debut + fin) / 2.0 - self.D / 2.0            # x du repère commun
        self.ouvertures.append(Ouverture(nom, genre, face, round(centre, 3), round(fin - debut, 3), hauteur, allege, verre))
        return (face, debut, fin, hauteur, allege)

    # ---------------------------------------------------------------- la coque
    def coque(self, mat_sol, mat_mur, mat_plafond, trous):
        """Sol, plafond et quatre murs de MUR d'épaisseur, à l'intérieur de l'emprise, percés aux ouvertures `trous`
        (sortie de `ouverture`)."""
        W, D, H, e = self.W, self.D, self.H, MUR
        self.boite("SOL", 0, 0, W, D, -0.1, 0.0, mat_sol, "SOL")
        self.boite("PLAFOND", 0, 0, W, D, H, H + 0.1, mat_plafond, "PLAFOND")
        cotes = {"AVANT": (0.0, W, lambda a, b: (a, D - e, b, D)), "ARRIERE": (0.0, W, lambda a, b: (a, 0.0, b, e)),
                 "DROITE": (0.0, D, lambda a, b: (0.0, a, e, b)), "GAUCHE": (0.0, D, lambda a, b: (W - e, a, W, b))}
        for face, (debut, fin, rect) in cotes.items():
            ici = sorted((t for t in trous if t[0] == face), key=lambda t: t[1])
            pos = debut
            k = 0
            for (_, a, b, h, allege) in ici:
                if a > pos:
                    self.boite(f"MUR_{face}_{k}", *rect(pos, a), 0.0, H, mat_mur, "MUR")
                    k += 1
                if allege > 0:
                    self.boite(f"MUR_{face}_{k}", *rect(a, b), 0.0, allege, mat_mur, "MUR")
                    k += 1
                if h + allege < H:
                    self.boite(f"MUR_{face}_{k}", *rect(a, b), allege + h, H, mat_mur, "MUR")
                    k += 1
                pos = b
            if pos < fin:
                self.boite(f"MUR_{face}_{k}", *rect(pos, fin), 0.0, H, mat_mur, "MUR")

    def interieur(self):
        """Les limites intérieures (repère commun) : x0, y0, x1, y1."""
        return (-self.D / 2.0 + MUR, -self.W / 2.0 + MUR, self.D / 2.0 - MUR, self.W / 2.0 - MUR)


def ecart_angle(depuis, vers):
    """Écart signé le plus court entre deux lacets (degrés, de -180 à 180) : sens d'ouverture d'un battant."""
    return (vers - depuis + 180.0) % 360.0 - 180.0


def miroir(plan):
    """La variante en miroir (gauche-droite) d'un plan : y -> -y ; DROITE <-> GAUCHE ; lacets opposés (S11, C7)."""
    m = Plan(plan.type, plan.W, plan.D, plan.H)
    m.boites = [b._replace(y0=-b.y1, y1=-b.y0) for b in plan.boites]
    face = {"DROITE": "GAUCHE", "GAUCHE": "DROITE"}
    m.ouvertures = [o._replace(face=face.get(o.face, o.face), centre=-o.centre if o.face in ("AVANT", "ARRIERE") else o.centre)
                    for o in plan.ouvertures]
    m.reperes = [r._replace(y=-r.y, lacet=round(-r.lacet, 1)) for r in plan.reperes]
    m.battants = [b._replace(y=-b.y, lacet=round(-b.lacet, 1), lacet_ouvert=round(-b.lacet_ouvert, 1)) for b in plan.battants]
    m.lumieres = [l._replace(y=-l.y) for l in plan.lumieres]
    m.zone_personnel = list(plan.zone_personnel)
    m.miroir = True
    return m


def miroir_du_lieu(nom_lieu):
    """Tirage fixe par lieu (S11) : le même lieu a toujours la même variante, sur toutes les machines."""
    return zlib.crc32(nom_lieu.encode("utf-8")) % 2 == 1


# ---------------------------------------------------------------- L3 : le bar-tabac (intérieur témoin, style A)

def tabac(g=None):
    """Le bar-tabac du croquis, aux cotes de la fiche (C1 à C13) et avec les repères des sessions commerces, fouille et
    S13. Dessin : 12 m le long de la façade, 9 m de profondeur, murs compris : l'emprise des bars-tabacs et des cafés posée par
    carte-tm3 (08/11). Ouvertures sur la façade avant et l'arrière seulement (les côtés peuvent être mitoyens) ; les 1,25 m de
    chaque bout de façade restent pleins (distributeurs muraux de carte-tm3 à 5,35 m du milieu)."""
    g = g or gabarits()["TABAC"]
    p = Plan("TABAC", g["longueur_m"], g["largeur_m"], g["hauteur_sous_plafond_m"])
    W, D, H, e = p.W, p.D, p.H, MUR
    # ouvertures (C2, C13) : entrée vitrée de 1,40 m, vitrine à 0,30 m du sol, porte de service de 1,10 m à l'arrière
    trous = [p.ouverture("PORTE_ENTREE", "PORTE_AVANT", "AVANT", 8.9, 10.3, 2.3, 0.0, 1),
             p.ouverture("VITRINE_AVANT", "VITRINE", "AVANT", 1.5, 8.6, 2.6, 0.3, 1),
             p.ouverture("PORTE_SERVICE", "PORTE_SERVICE", "ARRIERE", 1.0, 2.1, 2.2, 0.0, 0)]
    p.ouverture("RIDEAU", "RIDEAU", "AVANT", 1.5, 10.3, 2.6, 0.0, 0)       # rideau de fer : vitrine et porte (commerces)
    p.coque("TM3i_Tomettes", "TM3i_Enduit", "TM3i_Plafond", trous)
    # soubassement en lambris (style A) contre les murs pleins du fond (coupé à la porte de service) et du côté droit
    p.boite("LAMBRIS_FOND", 2.1, 0.2, W - 0.2, 0.22, 0.0, 1.1, "TM3i_Lambris", "DECOR")
    p.boite("LAMBRIS_FOND_2", 0.2, 0.2, 1.0, 0.22, 0.0, 1.1, "TM3i_Lambris", "DECOR")
    p.boite("LAMBRIS_RUELLE", 0.2, 0.22, 0.22, D - 0.2, 0.0, 1.1, "TM3i_Lambris", "DECOR")
    # derrière le comptoir : meuble bas, présentoir de cartouches (le seul tabac visible), étagères de tasses et de sirops
    p.boite("MEUBLE_ARRIERE", 2.4, 0.2, 8.2, 0.75, 0.0, 0.9, "TM3i_Bois", "MEUBLE")
    p.boite("PLAN_ARRIERE", 2.4, 0.2, 8.2, 0.77, 0.9, 0.94, "TM3i_Zinc", "MEUBLE")
    p.boite("PRESENTOIR_TABAC", 2.45, 0.2, 5.25, 0.52, 1.05, 2.5, "TM3i_Presentoir", "DECOR")
    for k in range(3):
        p.boite(f"ETAGERE_{k}", 5.5, 0.2, 8.1, 0.46, 1.25 + 0.45 * k, 1.29 + 0.45 * k, "TM3i_Etagere", "DECOR")
    p.boite("PERCOLATEUR", 7.45, 0.3, 7.92, 0.61, 0.94, 1.51, "TM3i_Metal", "DECOR")   # taille de SM_CoffeeMachine (07/11)
    # le comptoir (C4 : sous les yeux du joueur), face à la vitrine ; plus de 2,0 m de passage au bout, côté droit (C3)
    p.boite("COMPTOIR", 3.3, 2.9, 8.4, 3.6, 0.0, 1.05, "TM3i_Bois", "COUVERTURE")
    p.boite("DESSUS_COMPTOIR", 3.25, 2.85, 8.45, 3.65, 1.05, 1.11, "TM3i_Zinc", "COUVERTURE")
    p.boite("CAISSE", 3.585, 2.975, 4.065, 3.53, 1.11, 1.72, "TM3i_Caisse", "DECOR")   # SM_CashRegister, écran compris (07/11)
    p.boite("PRESENTOIR_JEUX", 7.6, 3.0, 8.15, 3.35, 1.11, 1.53, "TM3i_Grattage", "DECOR")
    # le bureau (pièce privée, une seule porte, C6) dans le coin du fond, côté gauche ; cloisons pleines
    p.boite("CLOISON_BUREAU_1", 8.4, 0.2, 8.52, 1.3, 0.0, H, "TM3i_Enduit", "MUR")
    p.boite("CLOISON_BUREAU_2", 8.4, 2.4, 8.52, 2.6, 0.0, H, "TM3i_Enduit", "MUR")
    p.boite("CLOISON_BUREAU_3", 8.4, 2.6, W - e, 2.72, 0.0, H, "TM3i_Enduit", "MUR")
    p.boite("LINTEAU_BUREAU", 8.4, 1.3, 8.52, 2.4, 2.2, H, "TM3i_Enduit", "MUR")
    p.boite("COFFRE", 11.1, 0.25, 11.7, 0.8, 0.0, 0.9, "TM3i_Coffre", "MEUBLE")
    p.boite("BUREAU_TABLE", 10.1, 1.85, 11.15, 2.5, 0.0, 0.76, "TM3i_Bois", "MEUBLE")     # hors du débattement de la porte
    # tabourets devant le comptoir ; tables rondes (carrées dans le plan) contre la vitrine, chaises de chaque côté
    for k, X in enumerate((6.4, 7.3, 8.1)):
        p.boite(f"TABOURET_{k}", X - 0.19, 3.76, X + 0.19, 4.14, 0.0, 0.78, "TM3i_Assise", "MEUBLE")
    for k, X in enumerate((2.6, 4.9, 7.2)):
        p.boite(f"TABLE_{k}", X - 0.36, 7.74, X + 0.36, 8.46, 0.0, 0.76, "TM3i_Marbre", "MEUBLE")
        p.boite(f"CHAISE_{k}A", X - 0.82, 7.9, X - 0.42, 8.3, 0.0, 0.9, "TM3i_Assise", "MEUBLE")
        p.boite(f"CHAISE_{k}B", X + 0.42, 7.9, X + 0.82, 8.3, 0.0, 0.9, "TM3i_Assise", "MEUBLE")
    # présentoir bas des journaux : couverture du joueur face au comptoir (S13, au moins 1,05 m)
    p.boite("PRESENTOIR_JOURNAUX", 9.0, 4.6, 10.6, 5.1, 0.0, 1.1, "TM3i_Bois", "COUVERTURE")
    # menu au mur droit, suspensions (lampes) au-dessus du comptoir et des tables
    p.boite("MENU", 0.2, 4.4, 0.24, 5.8, 1.6, 2.5, "TM3i_Ardoise", "DECOR")
    for k, (X, Y) in enumerate(((4.4, 3.25), (6.9, 3.25), (3.75, 8.1), (6.05, 8.1))):
        p.boite(f"SUSPENSION_{k}", X - 0.2, Y - 0.2, X + 0.2, Y + 0.2, 2.45, 2.6, "TM3i_Laiton", "LAMPE")
        p.boite(f"AMPOULE_{k}", X - 0.12, Y - 0.12, X + 0.12, Y + 0.12, 2.4, 2.45, "TM3i_Lumiere", "LAMPE")
        p.boite(f"FIL_{k}", X - 0.01, Y - 0.01, X + 0.01, Y + 0.01, 2.6, H, "TM3i_Metal", "LAMPE")
        x, y = p.pc(X, Y)
        p.lumieres.append(Lumiere(f"LUMIERE_{k + 1}", round(x, 3), round(y, 3), 2.4, 0.6, 0.6, 6.0))
    p.boite("CAMERA", 0.35, 2.65, 0.7, 3.0, H - 0.29, H, "TM3i_Metal", "LAMPE")   # SM_CCTV_Camera tournée de 45° (07/11)
    # zone du personnel (derrière le comptoir) : la fuite du gérant y reste (S13)
    p.zone_personnel.append((e, e, 8.4, 2.85))
    # battants (charnière, largeur, hauteur, direction fermée, direction ouverte) : tous s'ouvrent vers l'intérieur de la
    # pièce qu'ils ferment ; l'entrée vitrée a deux vantaux de 0,70 m (C2)
    for nom, X, Y, larg, haut, ferme, ouvert in (("BATTANT_ENTREE_G", 8.9, D - e, 0.7, 2.3, (1, 0), (0, -1)),
                                                 ("BATTANT_ENTREE_D", 10.3, D - e, 0.7, 2.3, (-1, 0), (0, -1)),
                                                 ("BATTANT_SERVICE", 1.0, e, 1.1, 2.2, (1, 0), (0, 1)),
                                                 ("BATTANT_BUREAU", 8.46, 1.3, 1.1, 2.2, (0, 1), (1, 0))):
        x, y = p.pc(X, Y)
        mat = "TM3i_Porte_Vitree" if "ENTREE" in nom else "TM3i_Porte"
        p.battants.append(Battant(nom, round(x, 3), round(y, 3), 0.0, larg, haut, 0.05, p.cap(*ferme), p.cap(*ouvert), mat))
    # repères (session commerces, D6 ; fouille ; S13), dans le repère commun
    r = p.repere
    r("COMPTOIR", 5.0, 2.0, 0.0, 0, 1, "place du gérant, face à l'entrée, à moins de 8 m de l'entrée (menacer l'employé)")
    r("CAISSE", 3.82, 3.25, 1.11, 0, 1, "objectif de la fouille ; on la force côté salle")
    r("BOUTON_ALARME", 4.7, 2.95, 0.8, 0, -1, "sous le comptoir, côté gérant")
    r("ARME_GERANT", 5.37, 0.6, 0.95, 0, 1, "étui posé derrière le comptoir, visible depuis l'entrée : plein ou vide, il montre "
      "si le gérant est armé (session commerces, T06c O11 ; S13)")
    for k, X in enumerate((4.4, 4.8, 5.2, 5.6)):
        r(f"PRESENTOIR_{k + 1}", X, 3.5, 1.11, 0, 1, ("café", "canette", "barre", "sandwich")[k] + " : à portée de main du client")
    r("CLIENT_1", 3.85, 4.05, 0.0, 0, -1, "au comptoir, devant la caisse")
    r("CLIENT_2", 5.0, 4.05, 0.0, 0, -1, "au comptoir")
    r("FILE_1", 3.85, 5.6, 0.0, 0, -1, "attente")
    r("PORTE_ENTREE", 9.6, D - e / 2, 0.0, 0, 1, "porte vitrée de 1,40 m (C2)")
    r("PORTE_SERVICE", 1.55, e / 2, 0.0, 0, -1, "à l'arrière, 1,10 m (C2) ; fuite du gérant")
    r("PORTE", 1.55, e / 2, 0.0, 0, -1, "objectif de la fouille : porte crochetée quand c'est fermé (la porte de service)")
    r("BUREAU", 9.6, 1.3, 0.0, 0, 1, "arrière-boutique, pièce privée")
    r("COFFRE_BUREAU", 11.05, 0.62, 0.0, -1, 0, "objectif de la fouille : la recette quand c'est fermé (devant du coffre)")
    r("STOCK", 3.85, 0.77, 1.6, 0, 1, "objectif de la fouille : cartouches sans marque (présentoir au-dessus du meuble arrière)")
    r("RIDEAU", 5.9, D, 0.0, 0, 1, "rideau de fer de la vitrine et de la porte (dehors) ; ne baisse que vide (S2)")
    r("PANNEAU", 9.25, D, 1.5, 0, 1, "horaires, sur la porte (dehors)")
    r("CAMERA", 0.52, 2.82, H - 0.25, 1, 1, "au plafond, vers le comptoir et l'entrée")
    r("CAMERA_ENTREE", 9.6, D - e - 0.15, 3.05, 0, 1, "au-dessus de l'entrée, tournée vers la rue (cône d'environ 30 m : session commerces)")
    r("ENREGISTREUR", 10.65, 2.15, 0.76, -1, 0, "enregistreur des caméras, sur le bureau (session commerces, T06c O12)")
    r("TERRASSE_SORTIE", 9.6, D + 0.6, 0.0, 0, 1, "passage du serveur vers la terrasse (dehors)")
    r("COUVERTURE_1", 5.8, 2.4, 0.0, 0, 1, "le comptoir, pour le gérant (S13)")
    r("COUVERTURE_2", 9.8, 5.45, 0.0, -1, -1, "présentoir des journaux, pour le joueur face au comptoir (S13)")
    for l in p.lumieres:
        p.reperes.append(Repere(l.nom, l.x, l.y, l.z, 0.0, f"lumière rectangulaire {l.largeur} x {l.longueur} m, sans ombre, vers le bas, rayon {l.rayon} m (C11)"))
    p.miroir = False
    return p


PLANS = {"TABAC": tabac}

# ---------------------------------------------------------------- mobilier des packs du créateur (07/11, fiche §2 bis)
# Les boîtes du plan restent la référence des tailles (vérificateur, navigation, rendu Blender) ; au tour d'Unreal, l'objet du
# pack est posé au milieu du bas de sa place, et le script de l'éditeur compare sa taille réelle à la place (10 cm de jeu au plus,
# sinon on corrige le plan, jamais l'objet). Une entrée : boîtes remplacées (motifs ; « {k} » = le même numéro dans chaque
# motif), ou un repère ; maillage ; face avant dans le dessin (dX, dY), None pour un repère ; matière ; notes (autre choix).
PACKS = {
    "TABAC": [
        # relevé des tailles du 07/11 (Data/Interieurs/Tailles_Objets.csv, Saved/Claude/TM3i/unreal/tailles_places.txt) : les tables
        # (SM_Table1 : 95 x 160 cm), chaises (SM_Chair1 : 64 x 59 cm), bureau (SM_OfficeTable : 153 x 91 cm) et suspensions
        # (SM_PendantLamp : 2,18 m de haut, pendrait à 1,22 m du sol) des packs ne tiennent pas dans leur place ni dans le style du
        # bistrot : les nôtres restent (C19 : on ne déforme pas un objet)
        dict(boites=["TABOURET_*"], maillage="/Game/Vendors_And_Customers/Props/Furniture/StaticMesh_BarStool", avant=(0, -1),
             matiere="TM3i_Assise", notes="tabouret de bar, 38 x 39 x 81 cm"),
        dict(boites=["PERCOLATEUR"], maillage="/Game/StorePropsCollection/StaticMeshes/OfficeMediumProps/SM_CoffeeMachine",
             avant=(0, 1), matiere="", notes="percolateur, 31 x 47 x 57 cm ; aucune marque (photo du 07/11)"),
        dict(boites=["CAISSE"], maillage="/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_CashRegister",
             avant=(0, -1), matiere="", notes="caisse enregistreuse, écran vers le gérant, 55 x 48 x 61 cm ; aucune marque (photo du 07/11)"),
        dict(boites=["CAMERA"], maillage="/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_CCTV_Camera", avant=(1, 1),
             matiere="", notes="caméra au plafond, vers le comptoir et l'entrée"),
        dict(repere="ARME_GERANT", maillage="/Game/InfimaGames/ModernGunsBundle/ModernPistol/Meshes/SM_Pistol_GunCase",
             avant=None, matiere="", notes="étui du pistolet ouvert (60 x 79 x 17 cm) : plein ou vide, il se voit depuis l'entrée "
                                           "(session commerces, T06c O11) ; aucune marque (photo du 07/11)"),
    ],
}


def _cap_lieu(p, dX, dY):
    c = p.cap(dX, dY)
    return round(-c, 1) if getattr(p, "miroir", False) else c


def mobilier(p):
    """Les objets des packs posés dans un plan (miroir appliqué : positions et lacets ; l'objet lui-même n'est jamais
    retourné, sinon ses étiquettes se liraient à l'envers)."""
    out = []
    boites = {b.nom: b for b in p.boites}
    reperes = {r.nom: r for r in p.reperes}
    for e in PACKS.get(p.type, []):
        if "repere" in e:
            r = reperes[e["repere"]]
            out.append(Mobilier(r.nom, e["maillage"], r.x, r.y, r.z, r.lacet, 0.0, 0.0, 0.0, e["matiere"], e["notes"]))
            continue
        motifs = e["boites"]
        if "{k}" in motifs[0]:
            avant_k, apres_k = motifs[0].split("{k}")
            numeros = sorted(n[len(avant_k):len(n) - len(apres_k)] for n in boites
                             if n.startswith(avant_k) and n.endswith(apres_k) and len(n) > len(avant_k) + len(apres_k))
            groupes = [[boites[m.format(k=k)] for m in motifs if m.format(k=k) in boites] for k in numeros]
        else:
            noms = sorted(n for n in boites if any(fnmatch.fnmatchcase(n, m) for m in motifs))
            groupes = [[boites[n]] for n in noms] if len(motifs) == 1 else [[boites[n] for n in noms]]
        for g in groupes:
            x0, y0, z0 = min(b.x0 for b in g), min(b.y0 for b in g), min(b.z0 for b in g)
            x1, y1, z1 = max(b.x1 for b in g), max(b.y1 for b in g), max(b.z1 for b in g)
            out.append(Mobilier(g[0].nom, e["maillage"], round((x0 + x1) / 2, 3), round((y0 + y1) / 2, 3), round(z0, 3),
                                _cap_lieu(p, *e["avant"]), round(x1 - x0, 3), round(y1 - y0, 3), round(z1 - z0, 3),
                                e["matiere"], e["notes"]))
    return out


def boites_remplacees(p):
    """Noms des boîtes du plan dont un objet de pack prend la place : le programme Blender ne les exporte pas dans la coque."""
    noms = set()
    tous = [b.nom for b in p.boites]
    for e in PACKS.get(p.type, []):
        for m in e.get("boites", []):
            if "{k}" in m:
                avant_k, apres_k = m.split("{k}")
                noms |= {n for n in tous if n.startswith(avant_k) and n.endswith(apres_k)}
            else:
                noms |= {n for n in tous if fnmatch.fnmatchcase(n, m)}
    return noms


def chemin_uasset(maillage):
    """/Game/X/Y -> Content/X/Y.uasset"""
    return os.path.join(RACINE, "Content", *maillage[len("/Game/"):].split("/")) + ".uasset"


def plan_du_lieu(type_lieu, nom_lieu):
    """Le plan d'un lieu : celui de son type, en miroir selon le tirage du lieu."""
    p = PLANS[type_lieu]()
    return miroir(p) if miroir_du_lieu(nom_lieu) else p
