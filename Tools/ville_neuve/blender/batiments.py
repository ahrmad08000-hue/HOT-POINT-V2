"""Les bâtiments de la ville neuve, générés par style de quartier (fiche TASKS/TM3-ville-neuve.md, TM3d tâche 3).

Les îlots (contours du sol, sol.ilots) reçoivent des lots le long de leurs bords (formes.lots, une règle par quartier) ; chaque lot
devient un bâtiment au style du quartier : immeubles à commerces et toits de zinc (centre), immeubles à balcons (résidentiel),
barres beiges à balcons (Cité Nord), tours de verre (île), villas à toits de tuiles (collines), maisons du village, grandes
surfaces (zone commerciale), entrepôts (activités, port), conteneurs et grues (port). Les lieux du jeu (Lieux_VilleNeuve.csv)
ont leur propre bâtiment, à leur place exacte ; aucun lot ne les chevauche.

Façades : textures peintes par facades.py (une travée sur un étage), répétées par les coordonnées ; la couleur de chaque
bâtiment est celle de ses sommets.
"""
import csv
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commun as C  # noqa: E402
import facades as FA  # noqa: E402
import numpy as np  # noqa: E402

import formes as F  # noqa: E402
import kits as K  # noqa: E402
import moderne as M  # noqa: E402
import plan as P  # noqa: E402
import sol as S  # noqa: E402

TEXTURES = os.path.join(C.SORTIE, "textures")

# règle des lots par quartier (clés de formes.STYLES) ; hauteurs : celles de Quartiers.csv
REGLES = {
    "CENTRE": dict(facade=(14, 26), profondeur=14, ecart=0.0, recul=0),
    "RESIDENTIEL": dict(facade=(20, 32), profondeur=13, ecart=9, recul=5),
    "CITE": dict(facade=(40, 75), profondeur=12, ecart=14, recul=6),        # barres plus serrées au bord des rues (juges du 06/11)
    "AFFAIRES": dict(facade=(24, 34), profondeur=None, ecart=22, recul=7),
    "COMMERCES": dict(facade=(50, 85), profondeur=45, ecart=30, recul=28),
    "ACTIVITES": dict(facade=(30, 50), profondeur=24, ecart=10, recul=8),
    "PORT": dict(facade=(40, 60), profondeur=28, ecart=12, recul=10),
    "VILLAS": dict(facade=(13, 18), profondeur=11, ecart=14, recul=8),
    "VILLAGE": dict(facade=(8, 12), profondeur=9, ecart=0.0, recul=0),
}

TEINTES = {
    "CENTRE": ["#D9C2A0", "#CFB48E", "#E0CBA8", "#D4B896", "#C9AE8C", "#DCC0A6"],       # pierre miel (comparaison du 05/11)
    "RESIDENTIEL": ["#F2EEE6", "#E9E2D3", "#EAD9C2", "#DCE3E6", "#F0E3D0"],
    "CITE": ["#E8D2B4", "#EDE3D1", "#E6CDBE", "#EFE8DA", "#DCC4A3", "#E9D9C3", "#E2CFC6",   # crème, rosé, blanc cassé
             "#E3B49B", "#DDBB86"],   # tour 21 : saumon et ocre (juges du tour 16)
    "AFFAIRES": ["#FFFFFF", "#E4EEF4", "#F2E6D6", "#E2F0EA"],
    "COMMERCES": ["#F0F0EE", "#DADDE0", "#E9E4DA", "#D9CDB8", "#B7BBC0", "#5A5F66", "#E6E2DA"],
    "ACTIVITES": ["#A7A39A", "#8FA3B8", "#A9B79A", "#C9B49A", "#B98A6A", "#7F9AAF"],      # sans blanc (hangar blanc au bout de la corniche)
    "PORT": ["#B9BEC4", "#8FA3B8", "#D9D6CF", "#B98A6A", "#7F9AAF"],
    "VILLAS": ["#FFFFFF", "#F6EBD9", "#F3D9C4", "#F7E9B8", "#EDE4D8"],
    "VILLAGE": ["#F4E8D4", "#EEDCC0", "#E8D6BC", "#F2E4C9"],
}
CONTENEURS = ["#B23A2E", "#2E5E9E", "#3F7F4A", "#D9822B", "#8A8F95", "#E3C14A", "#6B4A8E"]

PROFILS = {
    # rdc, étage : hauteurs (m) ; tex : texture des étages ; rdc_tex : texture du rez-de-chaussée (liste : au hasard) ;
    # toit : plat, mansarde, croupe, pignon ; balcons : (travées par balcon, pas en travées, profondeur m) ou None
    "CENTRE": dict(rdc=4.5, etage=3.1, tex="T_Centre_Etage", rdc_tex=["T_Centre_RDC_1", "T_Centre_RDC_2", "T_Centre_RDC_3",
                   "T_Centre_RDC_4", "T_Resid_RDC"], toit="mansarde", balcons=None, pignons=True),
    "RESIDENTIEL": dict(rdc=3.2, etage=2.9, tex="T_Resid_Etage", rdc_tex=["T_Resid_RDC"], toit="plat", balcons=(1, 1, 1.0),
                        pignons=False),
    "CITE": dict(rdc=3.0, etage=2.8, tex="T_Cite_Etage", rdc_tex=["T_Cite_RDC"], toit="plat", balcons=(2, 3, 1.3), pignons=False),
    "AFFAIRES": dict(rdc=6.0, etage=3.8, tex="T_Tour", rdc_tex=["T_Tour"], toit="tour", balcons=None, pignons=False),
    "COMMERCES": dict(rdc=6.0, etage=4.0, tex="T_Bardage", rdc_tex=["T_Magasin_RDC"], toit="plat", balcons=None, pignons=False),
    "ACTIVITES": dict(rdc=5.0, etage=4.0, tex="T_Bardage", rdc_tex=["T_Bardage_RDC"], toit="pignon_bas", balcons=None,
                      pignons=False),
    "PORT": dict(rdc=5.0, etage=4.0, tex="T_Bardage", rdc_tex=["T_Bardage_RDC"], toit="pignon_bas", balcons=None, pignons=False),
    "VILLAS": dict(rdc=3.0, etage=3.0, tex="T_Villa", rdc_tex=["T_Villa"], toit="croupe", balcons=None, pignons=False),
    "VILLAGE": dict(rdc=2.8, etage=2.8, tex="T_Village", rdc_tex=["T_Village"], toit="pignon", balcons=None, pignons=True),
}
# 25/12 (TASKS/ENTREES-magasins.md) : ces lieux ont un vrai bâtiment où l'on entre (devantures.py, mêmes types que son tableau TYPES)
MAGASINS_DU_KIT = {"SUPERETTE", "TABAC", "BAR", "PHARMACIE", "BOULANGERIE", "BIJOUTERIE", "SNACK", "PLANQUE"}
# lieux du jeu : (profil, hauteur, texture du rez-de-chaussée ou None, teinte)
LIEUX = {
    "COMMISSARIAT": ("COMMISSARIAT", 13.0, None, "#FFFFFF"),
    "BANQUE": ("BANQUE", 24.0, None, "#FFFFFF"),        # 07/11 : la banque entière du pack (44,3 x 40,6 x 24 m, QB9 « Entière »)
    "BANQUE_INTERNATIONALE": ("BANQUE", 25.2, None, "#EFE3C8"),
    "SUPERETTE": (None, 4.6, "T_Centre_RDC_3", "#FFFFFF"),
    "ARMURERIE": (None, 4.6, "T_Centre_RDC_4", "#FFFFFF"),
    "BIJOUTERIE": (None, 4.6, "T_Centre_RDC_2", "#FFFFFF"),
    "BOUTIQUE": (None, 4.6, "T_Centre_RDC_1", "#FFFFFF"),
    "MAISON": ("VILLAS", 6.0, None, None),
    "ENTREPOT": ("PORT", 11.0, None, None),
    "PLANQUE": ("PLANQUE", 3.6, None, "#B9BEC4"),
    # TM3h (07/11) : commerces de la session commerces (T06c, réponse 8.6 A) et pharmacies (GD §4) : petit commerce de plain-pied
    # (rez-de-chaussée vitré et un étage) ; grandes surfaces braquables : profil des grandes surfaces et entrée de magasin
    "TABAC": (None, 4.6, "T_Centre_RDC_2", "#FFFFFF"),
    "BAR": (None, 4.6, "T_Centre_RDC_1", "#FFFFFF"),
    "PHARMACIE": (None, 4.6, "T_Centre_RDC_3", "#FFFFFF"),
    "BOULANGERIE": (None, 4.6, "T_Centre_RDC_4", "#FFFFFF"),
    "SNACK": (None, 4.6, "T_Centre_RDC_1", "#FFFFFF"),
    "HYPERMARCHE": ("COMMERCES", 10.0, None, None),
    # 07/11 : bâtiments utiles : tours de bureaux vitrées où l'on entre (hall, plateaux, escalier, toit), parkings à étages
    "TOUR_BUREAUX": ("AFFAIRES", 44.0, None, "#DCE5EA"),
    # 13/11 soir (S13, ville des 8 images) : le marché couvert et la gare deviennent des lieux ; volumes simples en attendant les
    # pièces de S19 (halle de fer vert, verrière) ; la banque internationale devient la banque centrale basse de l'avenue (pierre)
    "MARCHE": ("COMMERCES", 12.0, None, "#7FB89A"),
    "GARE": ("BANQUE", 16.8, None, "#EDE3CF"),
    "PARKING": ("PARKING", 9.6, None, None),
}
PARKING_NIVEAU_M = 3.2                                       # rez-de-chaussée et 3 niveaux (le dernier : le toit)
PARKING_NIVEAUX = 3
# usage de chaque bâtiment (fiche TM3, « bâtiments utiles ») : style -> (usage, ce qu'il y a au niveau d'entrée)
USAGES = {"CENTRE": ("LOGEMENT", "BOUTIQUE"), "CENTRE_ILOT_FERME": ("LOGEMENT", "BOUTIQUE"), "RESIDENTIEL": ("LOGEMENT", "HALL"),
          "CITE": ("LOGEMENT", "HALL"), "AFFAIRES": ("BUREAU", "HALL"), "COMMERCES": ("BOUTIQUE", "BOUTIQUE"),
          "ACTIVITES": ("ENTREPOT", "ENTREPOT"), "PORT": ("ENTREPOT", "ENTREPOT"), "VILLAS": ("LOGEMENT", "MAISON"),
          "VILLAGE": ("LOGEMENT", "MAISON")}
USAGES_LIEUX = {"TOUR_BUREAUX": ("BUREAU", "HALL"), "PARKING": ("PARKING", "PARKING"), "MAISON": ("LOGEMENT", "MAISON"),
                "VILLA": ("LOGEMENT", "MAISON"),
                "BANQUE_INTERNATIONALE": ("BUREAU", "LIEU"), "MARCHE": ("MARCHE", "LIEU"), "GARE": ("GARE", "LIEU")}
# TM3h : l'enseigne de chaque type de lieu (numéro de facades.ENSEIGNES, à partir de 1)
ENSEIGNE_LIEU = {"TABAC": 9, "BAR": 10, "PHARMACIE": 11, "BOULANGERIE": 12, "SNACK": 13, "BANQUE": 14, "PARKING": 16}
ENSEIGNE_HYPERMARCHE = 15
PROFILS["COMMISSARIAT"] = dict(rdc=3.3, etage=3.3, tex="T_Commissariat", rdc_tex=["T_Commissariat"], toit="plat", balcons=None,
                               pignons=False)
PROFILS["BANQUE"] = dict(rdc=4.2, etage=4.2, tex="T_Banque", rdc_tex=["T_Banque"], toit="plat", balcons=None, pignons=False)
PROFILS["PLANQUE"] = dict(rdc=3.6, etage=3.6, tex="T_Bardage", rdc_tex=["T_Bardage_RDC"], toit="plat", balcons=None, pignons=False)
# 13/11 soir (créateur, après son essai de 19 h : « les tours sont trop hautes… on vise quelque chose de léger, comme sur les
# photos » ; GAME_DESIGN §2, STYLE §1) : aucune tour, immeubles de 3 à 6 niveaux. Le plafond s'applique partout où l'on bâtit
# (lots, îlots fermés, lieux, tours de bureaux) ; le parking à étages a ses propres niveaux.
PLAFOND_NIVEAUX = 6


def plafond(profil, hauteur):
    """La hauteur ramenée à PLAFOND_NIVEAUX niveaux au plus (rez-de-chaussée compris) pour ce profil."""
    pr = PROFILS.get(profil)
    if pr is None or profil == "PARKING":
        return hauteur
    return min(hauteur, pr["rdc"] + (PLAFOND_NIVEAUX - 1) * pr["etage"])


MARGE_LIEU_M = 2.0
H_ACROTERE = 0.8
ENFONCE_M = 0.4


def _lin(h):
    return tuple(C.lineaire(h))


def _mat(tex):
    return "VN_" + tex


# 07/11 (vitres cassables, session casse TM3e) : les vitres peintes des façades, une ligne chacune de Data/VilleNeuve/Vitres.csv ;
# les tours vitrées (tous les étages) et les grandes entrées vitrées d'office ; les rez-de-chaussée quand le mur est le bandeau
# du rez-de-chaussée (paramètre vitres de Batisseur.mur : VITRINE pour les boutiques, RDC ailleurs)
VITRES_AUTO = {"T_Tour": "VITRE_TOUR", "T_Magasin_Entree": "VITRE_VITRINE"}


def poser_vitres(A, B, z0, z1, l, h, nb, v0, etirer, rects, genre, centre):
    if DERNIER.get("_lieu") and genre != "VITRE_TOUR":
        return                                              # les rez-de-chaussée des lieux ont de vrais intérieurs (TM3i)
    L = P.dist(A, B)
    ux, uy = (B[0] - A[0]) / L, (B[1] - A[1]) / L
    nx, ny = -uy, ux
    mx, my = (A[0] + B[0]) / 2, (A[1] + B[1]) / 2
    if nx * (mx - centre[0]) + ny * (my - centre[1]) < 0:
        nx, ny = -nx, -ny                                   # vers dehors
    pas = L / nb
    hz = (z1 - z0) if etirer else h                         # hauteur d'une répétition de la texture sur le mur
    f0 = v0 - math.floor(v0)
    n_v = 1 if etirer else int(math.ceil((z1 - z0) / h + f0)) + 1
    for k in range(n_v):
        for x0, y0, x1, y1 in rects:
            za = z0 + (k - f0 + y0 / h) * hz
            zb = z0 + (k - f0 + y1 / h) * hz
            if za < z0 - 0.01 or zb > z1 + 0.01 or zb - za < 0.2:
                continue
            for i in range(nb):
                sa, sb = (i + x0 / l) * pas, (i + x1 / l) * pas
                if sb - sa < 0.2:
                    continue
                sc = (sa + sb) / 2
                DERNIER["vitres"].append((A[0] + ux * sc + nx * 0.02, A[1] + uy * sc + ny * 0.02, (za + zb) / 2, nx, ny,
                                          sb - sa, zb - za, genre))


def ecrire_vitres(chemin):
    """Data/VilleNeuve/Vitres.csv (session casse) : une ligne par vitre : centre (cm), normale vers dehors, largeur et hauteur
    (cm), type TOUR, VITRINE ou RDC."""
    import csv
    with open(chemin, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator=chr(10))
        w.writerow(["Name", "type", "x_cm", "y_cm", "z_cm", "nx", "ny", "largeur_cm", "hauteur_cm"])
        for k, (x, y, z, nx, ny, la, ha, genre) in enumerate(DERNIER.get("vitres", [])):
            w.writerow([f"VITRE_{k + 1:06d}", genre, f"{x * 100:.0f}", f"{y * 100:.0f}", f"{z * 100:.0f}", f"{nx:.4f}", f"{ny:.4f}",
                        f"{la * 100:.0f}", f"{ha * 100:.0f}"])
    return len(DERNIER.get("vitres", []))


class Batisseur:
    def __init__(self, m):
        self.m = m
        self.faces = 0

    def face(self, pts, mat, uv, couleur, vers):
        a, b, c = pts[0], pts[1], pts[2]
        u = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
        v = (c[0] - a[0], c[1] - a[1], c[2] - a[2])
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        mx = sum(p[0] for p in pts) / len(pts)
        my = sum(p[1] for p in pts) / len(pts)
        mz = sum(p[2] for p in pts) / len(pts)
        if n[0] * (vers[0] - mx) + n[1] * (vers[1] - my) + n[2] * (vers[2] - mz) < 0:
            pts, uv = pts[::-1], uv[::-1]
        self.m.face(pts, mat, uv=uv, couleur=couleur)
        self.faces += 1

    def mur(self, A, B, z0, z1, tex, couleur, centre, v0=None, travees=None, etirer=False, vitres=None):
        """Mur de A à B, de z0 à z1, regardant à l'opposé de `centre` ; la texture répète ses travées (un nombre entier) ;
        etirer : la texture tient une seule fois sur toute la hauteur (enseignes : sinon le texte se répète ou se coupe)."""
        _, l, h = TEX[tex]
        L = P.dist(A, B)
        if L < 0.05 or z1 - z0 < 0.02:
            return
        nb = travees if travees is not None else max(1, round(L / l))
        v0 = 0.0 if v0 is None else v0
        # décalage entier tiré du mur lui-même : la texture se répète, rien ne bouge à l'œil, mais floor(UV) change (fenêtres
        # allumées la nuit, M_VN_Vitres)
        cle = int(abs(A[0] * 7.31 + A[1] * 3.17 + B[0] * 1.93 + B[1] * 5.71) * 10)
        du, dv = cle % 13, (cle // 13) % 7
        v0 += dv
        v1 = v0 + (1.0 if etirer else (z1 - z0) / h)
        mx, my = (A[0] + B[0]) / 2, (A[1] + B[1]) / 2
        vers = (mx + (mx - centre[0]) * 10, my + (my - centre[1]) * 10, (z0 + z1) / 2)
        self.face([(A[0], A[1], z0), (B[0], B[1], z0), (B[0], B[1], z1), (A[0], A[1], z1)], _mat(tex),
                  [(du, v0), (du + nb, v0), (du + nb, v1), (du, v1)], couleur, vers)
        genre = vitres or VITRES_AUTO.get(tex)
        if genre and FA.VITRES.get(tex):
            poser_vitres(A, B, z0, z1, l, h, nb, v0, etirer, FA.VITRES[tex], genre, centre)

    def plan_horizontal(self, pts2, z, tex, couleur, haut=True, echelle=None):
        _, l, h = TEX[tex]
        e = echelle or l
        pts = [(p[0], p[1], z) for p in pts2]
        mx = sum(p[0] for p in pts2) / len(pts2)
        my = sum(p[1] for p in pts2) / len(pts2)
        self.face(pts, _mat(tex), [(p[0] / e, p[1] / e) for p in pts2], couleur, (mx, my, z + (100 if haut else -100)))

    def pan(self, pts, tex, couleur, eave_a, eave_b, centre_haut):
        """Pan de toit (points 3D) : u le long de l'égout (de eave_a vers eave_b), v vers le faîte."""
        _, l, h = TEX[tex]
        ux, uy = eave_b[0] - eave_a[0], eave_b[1] - eave_a[1]
        n = math.hypot(ux, uy) or 1.0
        ux, uy = ux / n, uy / n
        uv = []
        for p in pts:
            du = (p[0] - eave_a[0]) * ux + (p[1] - eave_a[1]) * uy
            dv = math.hypot((p[0] - eave_a[0]) - du * ux, (p[1] - eave_a[1]) - du * uy)
            dz = p[2] - eave_a[2]
            uv.append((du / l, math.hypot(dv, dz) / h))
        self.face(pts, _mat(tex), uv, couleur, centre_haut)


TEX = {}


class _Image:
    """Une image déjà sur le disque (photo téléchargée) : la même chose que l'image de Blender pour TEX (filepath_raw)."""

    def __init__(self, chemin):
        self.filepath_raw = chemin


def _textures():
    global TEX
    if TEX:
        return TEX
    TEX = FA.peindre_tout(TEXTURES)
    # TM3g : ardoise et tuiles photographiées (CC0) à la place des toits peints, à leur taille réelle ; leurs normales passent
    # par M_VN_Vitres (masque noir : aucune vitre)
    import textures as T
    for nom, (ident, taille, cible, gris) in T.TOITS.items():
        cartes = T.photo(ident)
        if cartes and nom in TEX:
            noir = os.path.join(TEXTURES, "T_Noir_m.png")
            if not os.path.exists(noir):
                t = FA.Toile(1.0, 1.0, fond="#000000", grain=0)
                t.vitre = None
                t._image(noir, t.c)
            couleur = T.photo_recoloree(ident, cible, gris, nom)          # ardoise bleu-gris (pas une simple multiplication)
            FA.MASQUES[couleur] = (noir, cartes["normale_dx"])
            TEX[nom] = (_Image(couleur), taille, taille)
    for nom, (img, l, h) in TEX.items():
        rug, met = 0.85, 0.0
        if nom == "T_Tour":
            rug, met = 0.2, 0.3
        elif nom in T.TOITS and isinstance(img, _Image):
            rug, met = 0.75, 0.0                         # ardoise ou tuile photographiée : ni métal ni brillant
        elif nom.startswith("T_Bardage") or nom == "T_Zinc":
            rug, met = 0.5, 0.5
        C.matiere_texturee(_mat(nom), img.filepath_raw, rug, met)
    return TEX


# ---------------------------------------------------------------- un bâtiment

def _hauteur_sol(plan, pts):
    zs = [plan.relief.hauteur(p) + S.H_TROTTOIR for p in pts]
    return min(zs), max(zs)


def batiment(bat, plan, boite, profil, rng, teinte, hauteur, rdc_tex=None, toit=None, ouvertures=None):
    """Un bâtiment sur la boîte (formes.Boite) : face avant = côté rue (coins 0 -> 1). `ouvertures` (08.2, 10/12) : liste de
    (face, centre, largeur, hauteur) percées dans le mur du rez-de-chaussée (voir OUVERTURES_COMMISSARIAT) ; les étages restent pleins."""
    pr = PROFILS[profil]
    hauteur = plafond(profil, hauteur)
    coins = F._coins(boite)
    z_min, z_max = _hauteur_sol(plan, coins)
    z_bas = z_min - ENFONCE_M
    z_sol = z_max + 0.02
    rdc = pr["rdc"]
    n = max(0, int(round((hauteur - rdc) / pr["etage"])))
    z_haut = z_sol + rdc + n * pr["etage"]
    centre = (boite.x, boite.y)
    couleur = _lin(teinte)
    blanc = (1.0, 1.0, 1.0)
    rdc_tex = rdc_tex or rng.choice(pr["rdc_tex"])
    toit = toit or pr["toit"]
    for i in range(4):
        A, B = coins[i], coins[(i + 1) % 4]
        cote = i in (1, 3)
        bat.mur(A, B, z_bas, z_sol, "T_Pignon", _lin("#B8AE9C"), centre)                     # soubassement
        if pr["pignons"] and cote:
            bat.mur(A, B, z_sol, z_haut, "T_Pignon", couleur, centre)
        else:
            couleur_rdc = blanc if rdc_tex.startswith("T_Centre_RDC") or rdc_tex == "T_Magasin_RDC" else couleur
            tex_rdc = rdc_tex if (i == 0 or not rdc_tex.startswith("T_Centre_RDC")) else "T_Resid_RDC"
            if rdc_tex == "T_Magasin_RDC" and i != 0:
                tex_rdc = pr["tex"]
            genre_vitres = ("VITRE_TOUR" if (tex_rdc == "T_Tour" and profil == "AFFAIRES") else
                            "VITRE_VITRINE" if tex_rdc.startswith("T_Centre_RDC") or tex_rdc in ("T_Magasin_RDC", "T_Tour") else "VITRE_RDC")
            percees = [o for o in (ouvertures or []) if o[0] == i]
            if not percees:
                bat.mur(A, B, z_sol, z_sol + rdc, tex_rdc, couleur_rdc, centre, v0=0.0, vitres=genre_vitres)
            else:                                           # 08.2 : mur du rez-de-chaussée en morceaux autour des portes
                L_ = P.dist(A, B)
                ux_, uy_ = (B[0] - A[0]) / L_, (B[1] - A[1]) / L_
                pt_ = lambda k: (A[0] + ux_ * k, A[1] + uy_ * k)                       # noqa: E731
                k0 = 0.0
                for _, c_, w_, h_ in sorted(percees, key=lambda o: o[1]):
                    a_, b_ = L_ / 2 + c_ - w_ / 2, L_ / 2 + c_ + w_ / 2
                    bat.mur(pt_(k0), pt_(a_), z_sol, z_sol + rdc, tex_rdc, couleur_rdc, centre, v0=0.0, vitres=genre_vitres)
                    bat.mur(pt_(a_), pt_(b_), z_sol + h_, z_sol + rdc, "T_Pignon", couleur, centre)        # linteau
                    k0 = b_
                bat.mur(pt_(k0), B, z_sol, z_sol + rdc, tex_rdc, couleur_rdc, centre, v0=0.0, vitres=genre_vitres)
            if n:
                bat.mur(A, B, z_sol + rdc, z_haut, pr["tex"], couleur, centre)
    if pr["balcons"] and n:
        for i in (0, 2):
            balcons(bat, coins[i], coins[(i + 1) % 4], centre, z_sol, rdc, pr, n, couleur)
    if profil == "CITE" and n:
        vie_de_cite(bat, coins, centre, z_sol, rdc, pr["etage"], n, rng)
    toiture(bat, coins, centre, z_haut, toit, couleur, rng, boite,
            tex_toit="T_Toit_Membrane" if profil == "COMMERCES" else "T_Toit_Plat")
    return z_haut


# ---------------------------------------------------------------- 08.2 (10/12) : le commissariat creux (décision A du chef)
# Fiche TASKS/PRODUCTION-AAA/08_monde-vehicules-reseau.md (u). Repère de la boîte : u le long de la façade (longueur), v de la rue
# vers le fond (profondeur) ; face 0 = avant (v = -profondeur/2, rue), 1 = côté du drapeau (u = +longueur/2), 2 = arrière
# (v = +profondeur/2, rue de service), 3 = côté de la cour (u = -longueur/2). Ouverture : (face, centre en m depuis le milieu de la
# face vers son 2e coin, largeur, hauteur). COMMISSARIAT_1 (30 x 20 m, rue à x -149,4) : avant au milieu ; service au fond, y 338 ;
# cour à x -144,4 (la cour couvre x -149,4 ... -137,4 : la porte de (t) à x -137 tombait derrière son mur).
OUVERTURES_COMMISSARIAT = [(0, 0.0, 2.0, 2.4), (2, -8.0, 2.0, 2.4), (3, 5.0, 2.0, 2.4)]
EPAIS_MUR_M = 0.3
H_PLAFOND_M = 3.0
C.MATIERES.update({"VN_Interieur_Beton": ("#CFCBC2", 0.9, 0.0), "VN_Interieur_Sol": ("#8C887F", 0.8, 0.0),
                   "VN_Interieur_Plafond": ("#E6E6E2", 0.9, 0.0), "VN_Comptoir_Police": ("#2B4B80", 0.6, 0.0)})
_FACES = [((0, -1), (1, 0), (0, 1)), ((1, 0), (0, 1), (-1, 0)), ((0, 1), (-1, 0), (0, -1)), ((-1, 0), (0, -1), (1, 0))]


def _local(b):
    """Fonction (u, v) -> point du monde, pour la boîte b (comme formes._coins)."""
    c, s = math.cos(math.radians(b.lacet)), math.sin(math.radians(b.lacet))
    return lambda u, v: (b.x + c * u - s * v, b.y + s * u + c * v)


def dedans_commissariat(bat, plan, b, ouvertures=OUVERTURES_COMMISSARIAT):
    """Le dedans du rez-de-chaussée, faces tournées vers l'intérieur : plancher, plafond à 3 m, doublage des 4 murs (0,3 m) percé
    aux mêmes ouvertures, ébrasements et dessous des linteaux ; cloison de l'accueil (v = -2,6 depuis le centre, porte décalée :
    chicane), cloison du couloir de service (v = +6,4, passage au milieu), comptoir de l'accueil. Rend le nombre de faces posées."""
    avant = bat.faces
    lu, lv, e = b.longueur / 2, b.profondeur / 2, EPAIS_MUR_M
    W = _local(b)
    z0 = _hauteur_sol(plan, F._coins(b))[1] + 0.02
    z1 = z0 + H_PLAFOND_M
    mil = (b.x, b.y, z0 + H_PLAFOND_M / 2)
    def q(pts_uvz, mat, vers):                               # noqa: E306
        _quad(bat, [(*W(u, v), z) for u, v, z in pts_uvz], mat, vers)
    # plancher et plafond (dedans du doublage)
    sol_ = [(-lu + e, -lv + e), (lu - e, -lv + e), (lu - e, lv - e), (-lu + e, lv - e)]
    q([(u, v, z0) for u, v in sol_], "VN_Interieur_Sol", (b.x, b.y, z0 + 10))
    q([(u, v, z1) for u, v in sol_], "VN_Interieur_Plafond", (b.x, b.y, z0))
    for i, ((mu, mv), (au, av), (nu, nv)) in enumerate(_FACES):
        demi = lv if i in (0, 2) else lu       # 10/12 : distance du centre a la face (avant : inverse, murs dans la rue)
        long_ = lu if i in (0, 2) else lv      # demi-longueur de la face
        pt = lambda s, d: (mu * demi + au * s + nu * d, mv * demi + av * s + nv * d)          # noqa: E731
        percees = sorted([o for o in ouvertures if o[0] == i], key=lambda o: o[1])
        k0 = -(long_ - e)
        for _, c_, w_, h_ in percees:
            a_, b_ = c_ - w_ / 2, c_ + w_ / 2
            (ua, va), (ub, vb) = pt(k0, e), pt(a_, e)
            q([(ua, va, z0), (ub, vb, z0), (ub, vb, z1), (ua, va, z1)], "VN_Interieur_Beton", mil)
            (ua, va), (ub, vb) = pt(a_, e), pt(b_, e)
            q([(ua, va, z0 + h_), (ub, vb, z0 + h_), (ub, vb, z1), (ua, va, z1)], "VN_Interieur_Beton", mil)
            for s_, vers_s in ((a_, b_), (b_, a_)):                                 # ébrasements, tournés vers la porte
                (uo, vo), (ui, vi) = pt(s_, 0.0), pt(s_, e)
                cu, cv = pt(vers_s, e / 2)
                q([(uo, vo, z0), (ui, vi, z0), (ui, vi, z0 + h_), (uo, vo, z0 + h_)], "VN_Interieur_Beton", (*W(cu, cv), z0 + 1))
            (u1, v1), (u2, v2), (u3, v3), (u4, v4) = pt(a_, 0.0), pt(b_, 0.0), pt(b_, e), pt(a_, e)
            cu, cv = pt(c_, e / 2)
            q([(u1, v1, z0 + h_), (u2, v2, z0 + h_), (u3, v3, z0 + h_), (u4, v4, z0 + h_)], "VN_Interieur_Beton", (*W(cu, cv), z0))
            (u1, v1), (u4, v4) = pt(a_, 0.0), pt(b_, 0.0)                         # seuil (le sol dans l'épaisseur du mur)
            q([(u1, v1, z0), (u4, v4, z0), (u3, v3, z0), (*pt(a_, e), z0)], "VN_Interieur_Sol", (*W(cu, cv), z0 + 1))
            k0 = b_
        (ua, va), (ub, vb) = pt(k0, e), pt(long_ - e, e)
        q([(ua, va, z0), (ub, vb, z0), (ub, vb, z1), (ua, va, z1)], "VN_Interieur_Beton", mil)
    def cloison(v, coupes, ep=0.2, h=H_PLAFOND_M, mat="VN_Interieur_Beton", u0=-lu + e, u1_=lu - e):   # noqa: E306
        bords = [u0] + [x for a_, b_ in coupes for x in (a_, b_)] + [u1_]
        for k in range(0, len(bords), 2):
            if bords[k + 1] - bords[k] > 0.05:
                _boite(bat, [W(bords[k], v - ep / 2), W(bords[k + 1], v - ep / 2), W(bords[k + 1], v + ep / 2),
                             W(bords[k], v + ep / 2)], z0, z0 + h, mat)
        for a_, b_ in coupes:                                 # au-dessus du passage : jusqu'au plafond, à 2,4 m
            _boite(bat, [W(a_, v - ep / 2), W(b_, v - ep / 2), W(b_, v + ep / 2), W(a_, v + ep / 2)], z0 + 2.4, z0 + h, mat)
    cloison(-2.6, [(11.0, 13.0)])                             # accueil | salle : porte à y 333 ... 335 (chicane)
    cloison(6.4, [(-1.0, 1.0)])                               # salle | couloir de service : passage au milieu
    _boite(bat, [W(-6.0, -6.0), W(6.0, -6.0), W(6.0, -5.2), W(-6.0, -5.2)], z0, z0 + 1.1, "VN_Comptoir_Police")
    return bat.faces - avant


def murets_de_cite(bat, plan, rng):
    """Le long des rues de la cité, au fond du trottoir : murets de béton de 1,1 m couverts de tags par tronçons de 12 à 30 m, avec
    des blocs de béton entre eux (image d'ambiance 2). Côté bâti seulement, jamais devant un carrefour."""
    cite = [q for q in plan.quartiers if q["type"] == "CITE"]
    zones = F.zones_carrefours(plan, 0.0, 20.0)
    nb = 0
    for t in plan.troncons:
        if t.type.nom not in ("RUE", "AVENUE") or t.niveau != "SOL":
            continue
        for cote in (1, -1):
            d = cote * (t.type.chaussee / 2 + t.type.bord - 0.4)
            ligne = P.decaler(t.points, d)
            s = P.longueurs(ligne)
            k = rng.uniform(5, 20)
            while k < s[-1] - 15:
                long_ = rng.uniform(12, 30)
                a, b = F._point_a(ligne, s, k), F._point_a(ligne, s, min(s[-1], k + long_))
                m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
                k += long_ + rng.uniform(8, 25)
                if not any(P.dans_polygone(m, q["poly"]) for q in cite):
                    continue
                if any(P.dist(a, c) < r or P.dist(b, c) < r for c, r in zones):
                    continue
                if any(_pres_des_routes(plan, [[a, b]])):
                    continue
                z = min(plan.relief.hauteur(a), plan.relief.hauteur(b)) + S.H_TROTTOIR
                axe = (t.points[0][0], t.points[0][1])
                vers = (m[0] + (m[0] - axe[0]) * 0.0, m[1])
                L = P.dist(a, b)
                ux, uy = (b[0] - a[0]) / L, (b[1] - a[1]) / L
                o = (-uy * 0.12, ux * 0.12)
                a1, b1 = (a[0] + o[0], a[1] + o[1]), (b[0] + o[0], b[1] + o[1])
                a2, b2 = (a[0] - o[0], a[1] - o[1]), (b[0] - o[0], b[1] - o[1])
                # un morceau de 6 m à la fois, chacun son mur : une grande pièce sur trois, sinon des signatures seules (tour 14 :
                # le même « NOVA » répété tous les 6 m)
                nb_m = max(1, round(L / 6))
                for j in range(nb_m):
                    t0, t1 = j / nb_m, (j + 1) / nb_m
                    for (p0, p1), sens in (((a1, b1), -1), ((b2, a2), 1)):
                        tag = f"T_Graffiti_{rng.randrange(4) + 1}" if rng.random() < 0.33 else "T_Graffiti_5"
                        q0 = (p0[0] + (p1[0] - p0[0]) * t0, p0[1] + (p1[1] - p0[1]) * t0)
                        q1 = (p0[0] + (p1[0] - p0[0]) * t1, p0[1] + (p1[1] - p0[1]) * t1)
                        bat.mur(q0, q1, z - 0.2, z + 1.1, tag, (1.0, 1.0, 1.0),
                                (m[0] + sens * o[0] * 50, m[1] + sens * o[1] * 50), v0=0.0, travees=1)
                _boite(bat, [a1, b1, b2, a2], z + 1.1, z + 1.18, "VN_Beton")
                nb += 1
    return nb


C.MATIERES.update({"VN_Climatiseur": ("#D9D9D4", 0.6, 0.1), "VN_Linge_1": ("#F2F0EA", 0.9, 0.0),
                   "VN_Linge_2": ("#3B6FB0", 0.9, 0.0), "VN_Linge_3": ("#D2453A", 0.9, 0.0), "VN_Linge_4": ("#E8C54A", 0.9, 0.0),
                   "VN_Linge_5": ("#7FB27A", 0.9, 0.0), "VN_Linge_6": ("#E58FB0", 0.9, 0.0)})
LINGE = [f"VN_Linge_{k}" for k in range(1, 7)]


def CLIMATISEUR_3D():
    """Vrai si Objets3D.csv a le climatiseur BlendSwap (rôle « mobilier ») : il remplace les boîtes des façades de la cité."""
    import objets3d as O3
    return "CLIMATISEUR" in O3.noms("mobilier")


def noter_batiment(plan, coins, hauteur, profil, style, usage=None, rdc=None, lieu="", niveaux=None):
    """07/11 (fiche TM3, « bâtiments utiles ») : un bâtiment posé, pour Batiments_VilleNeuve.csv : son usage, son niveau
    d'entrée, son emprise (coins : la façade avant, côté rue, est coins[0] -> coins[1]) et sa porte (milieu de cette façade)."""
    a, b = coins[0], coins[1]
    cx, cy = sum(p[0] for p in coins) / len(coins), sum(p[1] for p in coins) / len(coins)
    L = P.dist(a, b) or 1.0
    u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
    n = (-u[1], u[0])
    m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
    if n[0] * (cx - m[0]) + n[1] * (cy - m[1]) > 0:
        n = (-n[0], -n[1])                                  # vers la rue
    prof = max(abs((q[0] - m[0]) * n[0] + (q[1] - m[1]) * n[1]) for q in coins)
    pr = PROFILS.get(profil, PROFILS["CENTRE"])
    if niveaux is None:
        hauteur = plafond(profil, hauteur)
    niveaux = niveaux or 1 + max(0, int(round((hauteur - pr["rdc"]) / pr["etage"]))) if profil != "PARKING" else PARKING_NIVEAUX + 1
    us, rd = USAGES.get(style, ("LOGEMENT", "HALL"))
    z = _hauteur_sol(plan, coins)[1] + 0.02
    DERNIER["batiments"].append(dict(
        quartier=F.quartier_de(plan, (cx, cy)), style=style, usage=usage or us, rdc=rdc or rd, x=cx, y=cy, z=z,
        lacet=math.degrees(math.atan2(n[1], n[0])), longueur=L, profondeur=prof, hauteur=hauteur, niveaux=niveaux,
        porte=(m[0] + n[0] * 0.05, m[1] + n[1] * 0.05), lieu=lieu))


def ecrire_batiments(chemin):
    """Data/VilleNeuve/Batiments_VilleNeuve.csv : tous les bâtiments, avec leur usage et leur porte (session intérieurs)."""
    import csv
    with open(chemin, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "quartier", "style", "usage", "rdc", "x_m", "y_m", "z_m", "lacet_deg", "longueur_m", "profondeur_m",
                    "hauteur_m", "niveaux", "porte_x_m", "porte_y_m", "porte_lacet_deg", "lieu"])
        for k, b in enumerate(DERNIER.get("batiments", [])):
            w.writerow([f"BAT_{k + 1:04d}", b["quartier"], b["style"], b["usage"], b["rdc"], f"{b['x']:.2f}", f"{b['y']:.2f}",
                        f"{b['z']:.2f}", f"{b['lacet']:.1f}", f"{b['longueur']:.1f}", f"{b['profondeur']:.1f}", f"{b['hauteur']:.1f}",
                        b["niveaux"], f"{b['porte'][0]:.2f}", f"{b['porte'][1]:.2f}", f"{b['lacet']:.1f}", b["lieu"]])
    return len(DERNIER.get("batiments", []))


def ecrire_facades(chemin):
    """Objets accrochés aux façades (climatiseurs), en instances : facades.csv (type, x, y, z, lacet), lu par exporter.py et
    construire.py avec le préfixe VN_Mob_ (pas dans Mobilier_VilleNeuve.csv : ils ne cassent pas)."""
    with open(chemin, "w", newline="", encoding="utf-8") as f:
        f.write("type,x_m,y_m,z_m,lacet_deg,echelle\n")
        for x, y, z, l in DERNIER.get("climatiseurs", []):
            f.write(f"CLIMATISEUR,{round(x, 3)},{round(y, 3)},{round(z, 3)},{round(l, 1)},1.0\n")
    return len(DERNIER.get("climatiseurs", []))


def vie_de_cite(bat, coins, centre, z_sol, rdc, etage, n, rng):
    """Barres de la cité (juges du 06/11) : paraboles accrochées aux façades, auvent sombre au-dessus de chaque hall d'entrée."""
    for i in (0, 2):
        A, B = coins[i], coins[(i + 1) % 4]
        L = P.dist(A, B)
        if L < 8:
            continue
        u = ((B[0] - A[0]) / L, (B[1] - A[1]) / L)
        o = (-u[1], u[0])
        m = ((A[0] + B[0]) / 2, (A[1] + B[1]) / 2)
        if o[0] * (centre[0] - m[0]) + o[1] * (centre[1] - m[1]) > 0:
            o = (-o[0], -o[1])                               # o : vers dehors
        for _ in range(int(L / 6) + 2):
            t_ = rng.uniform(0.05, 0.95)
            k = rng.randrange(n)
            p = (A[0] + u[0] * L * t_ + o[0] * 0.35, A[1] + u[1] * L * t_ + o[1] * 0.35)
            z = z_sol + rdc + k * etage + 1.4
            r_ = 0.36
            disque = [(p[0] + u[0] * r_ * math.cos(2 * math.pi * j / 8), p[1] + u[1] * r_ * math.cos(2 * math.pi * j / 8),
                       z + r_ * math.sin(2 * math.pi * j / 8)) for j in range(8)]
            bat.face(disque, "VN_Parabole", [(0.5, 0.5)] * 8, (1.0, 1.0, 1.0), (p[0] + o[0] * 10, p[1] + o[1] * 10, z + 2))
            bat.face(list(reversed(disque)), "VN_Parabole", [(0.5, 0.5)] * 8, (1.0, 1.0, 1.0),
                     (p[0] - o[0] * 10, p[1] - o[1] * 10, z - 2))
        # climatiseurs sous des fenêtres, linge qui sèche devant des balcons (juges du 06/11)
        for _ in range(int(L / 5)):
            t_ = rng.uniform(0.04, 0.96)
            k = rng.randrange(n)
            p = (A[0] + u[0] * L * t_, A[1] + u[1] * L * t_)
            z = z_sol + rdc + k * etage + 0.35
            if CLIMATISEUR_3D():                             # 06/11 : modèle BlendSwap (Objets3D.csv), posé en instance
                # (facades.csv) : le dos contre le mur, la grille (+X du modèle) vers dehors
                DERNIER.setdefault("climatiseurs", []).append(
                    (p[0] + o[0] * 0.215, p[1] + o[1] * 0.215, z, math.degrees(math.atan2(o[1], o[0]))))
                continue
            base = [(p[0] - u[0] * 0.42, p[1] - u[1] * 0.42), (p[0] + u[0] * 0.42, p[1] + u[1] * 0.42),
                    (p[0] + u[0] * 0.42 + o[0] * 0.32, p[1] + u[1] * 0.42 + o[1] * 0.32),
                    (p[0] - u[0] * 0.42 + o[0] * 0.32, p[1] - u[1] * 0.42 + o[1] * 0.32)]
            _boite(bat, base, z, z + 0.58, "VN_Climatiseur")
        for _ in range(int(L / 9)):
            t_ = rng.uniform(0.06, 0.94)
            k = rng.randrange(n)
            p = (A[0] + u[0] * L * t_ + o[0] * 1.45, A[1] + u[1] * L * t_ + o[1] * 1.45)
            z = z_sol + rdc + k * etage + 1.05
            x_ = -1.1
            while x_ < 1.0:
                w = rng.uniform(0.35, 0.7)
                h = rng.uniform(0.4, 0.9)
                a_ = (p[0] + u[0] * x_, p[1] + u[1] * x_)
                b_ = (p[0] + u[0] * (x_ + w), p[1] + u[1] * (x_ + w))
                _deux_faces(bat, [(a_[0], a_[1], z - h), (b_[0], b_[1], z - h), (b_[0], b_[1], z), (a_[0], a_[1], z)],
                            rng.choice(LINGE), (1.0, 1.0, 1.0))
                x_ += w + rng.uniform(0.05, 0.25)
        # auvents des halls : un tous les ~25 m le long de la façade
        for t_ in [(k + 0.5) / max(1, round(L / 25)) for k in range(max(1, round(L / 25)))]:
            c = (A[0] + u[0] * L * t_, A[1] + u[1] * L * t_)
            base = [(c[0] - u[0] * 2.2, c[1] - u[1] * 2.2), (c[0] + u[0] * 2.2, c[1] + u[1] * 2.2),
                    (c[0] + u[0] * 2.2 + o[0] * 1.6, c[1] + u[1] * 2.2 + o[1] * 1.6),
                    (c[0] - u[0] * 2.2 + o[0] * 1.6, c[1] - u[1] * 2.2 + o[1] * 1.6)]
            _boite(bat, base, z_sol + 2.7, z_sol + 2.95, "VN_Marquise")


def balcons(bat, A, B, centre, z_sol, rdc, pr, n, couleur):
    span, pas, prof = pr["balcons"]
    _, l, _ = TEX[pr["tex"]]
    L = P.dist(A, B)
    nb = max(1, round(L / l))
    bw = L / nb
    ux, uy = (B[0] - A[0]) / L, (B[1] - A[1]) / L
    ox, oy = -uy, ux
    if ox * (centre[0] - A[0]) + oy * (centre[1] - A[1]) > 0:
        ox, oy = -ox, -oy
    j = (nb - (nb // pas) * pas) // 2
    while j + span <= nb:
        x0, x1 = (j + 0.1) * bw, (j + span - 0.1) * bw
        for k in range(n):
            z = z_sol + rdc + k * pr["etage"]
            p0 = (A[0] + ux * x0, A[1] + uy * x0)
            p1 = (A[0] + ux * x1, A[1] + uy * x1)
            p2 = (p1[0] + ox * prof, p1[1] + oy * prof)
            p3 = (p0[0] + ox * prof, p0[1] + oy * prof)
            mid = ((p0[0] + p2[0]) / 2, (p0[1] + p2[1]) / 2)
            bat.plan_horizontal([p0, p1, p2, p3], z, "T_Pignon", couleur, haut=True)
            bat.plan_horizontal([p0, p1, p2, p3], z - 0.2, "T_Pignon", couleur, haut=False)
            for a, b in ((p3, p2), (p0, p3), (p1, p2)):
                largeur = P.dist(a, b)
                bat.mur(a, b, z - 0.2, z + 1.05, "T_Balcon", couleur, mid, v0=0.0,
                        travees=max(1, round(largeur / 2.8)) if largeur > 2 else 0.5)
        j += pas


def toiture(bat, coins, centre, z, genre, couleur, rng, boite, tex_toit="T_Toit_Plat"):
    gris = _lin("#A9A7A2") if tex_toit == "T_Toit_Plat" else (1.0, 1.0, 1.0)
    if genre in ("plat", "tour"):
        for i in range(4):
            A, B = coins[i], coins[(i + 1) % 4]
            bat.mur(A, B, z, z + H_ACROTERE, "T_Pignon", couleur, centre)
        dedans = _retrait(coins, 0.3)
        for i in range(4):
            A, B = dedans[i], dedans[(i + 1) % 4]
            # mur intérieur de l'acrotère : il regarde vers le centre
            bat.mur(B, A, z, z + H_ACROTERE, "T_Pignon", couleur, _loin_de(centre, A, B))
            bat.plan_horizontal([coins[i], coins[(i + 1) % 4], dedans[(i + 1) % 4], dedans[i]], z + H_ACROTERE, "T_Pignon",
                                couleur)
        bat.plan_horizontal(dedans, z, tex_toit, gris)
        # toit équipé (juges du 06/11) : quelques climatiseurs et un édicule, à l'écart des bords
        cx, cy = sum(p[0] for p in dedans) / 4, sum(p[1] for p in dedans) / 4
        # pas d'équipement sur un petit toit (moins de 9 m de côté) : l'édicule de 4,4 m déborderait (clocher : relecture du 06/11)
        petit = min(P.dist(dedans[i], dedans[(i + 1) % 4]) for i in range(4)) < 9.0
        nb = 0 if petit else 2 + rng.randrange(4)
        for k in range(nb):
            t_ = rng.uniform(0.2, 0.8)
            v_ = rng.uniform(0.2, 0.8)
            p = (dedans[0][0] + (dedans[1][0] - dedans[0][0]) * t_ + (dedans[3][0] - dedans[0][0]) * v_,
                 dedans[0][1] + (dedans[1][1] - dedans[0][1]) * t_ + (dedans[3][1] - dedans[0][1]) * v_)
            s_ = 1.0 if k else 2.2
            h_ = 1.1 if k else 2.6
            _boite(bat, [(p[0] - s_, p[1] - s_), (p[0] + s_, p[1] - s_), (p[0] + s_, p[1] + s_), (p[0] - s_, p[1] + s_)],
                   z, z + h_, "VN_Equipement_Toit")
        if genre == "tour":
            local = _retrait(coins, min(boite.longueur, boite.profondeur) * 0.3)
            for i in range(4):
                bat.mur(local[i], local[(i + 1) % 4], z, z + 5.0, "T_Pignon", _lin("#C8CBCD"), centre)
            bat.plan_horizontal(local, z + 5.0, "T_Toit_Plat", gris)
    elif genre == "mansarde":
        haut = _retrait(coins, 1.4)
        zh = z + 3.2
        bleu = (1.0, 1.0, 1.0)
        for i in range(4):
            a, b = coins[i], coins[(i + 1) % 4]
            pts = [(a[0], a[1], z), (b[0], b[1], z), (haut[(i + 1) % 4][0], haut[(i + 1) % 4][1], zh),
                   (haut[i][0], haut[i][1], zh)]
            mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
            bat.pan(pts, "T_Zinc", bleu, (a[0], a[1], z), (b[0], b[1], z), (mx + (mx - centre[0]) * 3, my + (my - centre[1]) * 3,
                                                                              zh + 5))
        bat.plan_horizontal(haut, zh, "T_Zinc", bleu)
    elif genre in ("croupe", "pignon", "pignon_bas"):
        pente = {"croupe": 30.0, "pignon": 36.0, "pignon_bas": 7.0}[genre]
        ardoise = genre != "pignon_bas" and rng.random() < 0.28          # un toit sur 4 en ardoise (photo 05 : villas pareilles)
        tex = "T_Zinc" if genre == "pignon_bas" or ardoise else "T_Tuiles"
        # tuiles : neuves, vieillies, brunes, grisées (les villas avaient toutes le même toit orange)
        tc = _lin("#B9BEC4") if genre == "pignon_bas" else (0.85, 0.88, 0.95) if ardoise else rng.choice(
            [(1.0, 1.0, 1.0), (0.82, 0.7, 0.62), (0.95, 0.85, 0.78), (0.68, 0.6, 0.56), (1.0, 0.9, 0.8), (0.75, 0.62, 0.52)])
        deb = 0.0 if genre == "pignon_bas" else 0.4
        c = _retrait(coins, -deb)
        # côtés : 0-1 avant (long), 1-2 côté
        long_avant = P.dist(c[0], c[1]) >= P.dist(c[1], c[2])
        if not long_avant:
            c = c[1:] + c[:1]
        L, D = P.dist(c[0], c[1]), P.dist(c[1], c[2])
        hr = D / 2 * math.tan(math.radians(pente))
        m01 = ((c[0][0] + c[3][0]) / 2, (c[0][1] + c[3][1]) / 2)
        m12 = ((c[1][0] + c[2][0]) / 2, (c[1][1] + c[2][1]) / 2)
        if genre == "croupe":
            t = min(0.5, (D / 2) / max(L, 0.1))
            r0 = (m01[0] + (m12[0] - m01[0]) * t, m01[1] + (m12[1] - m01[1]) * t)
            r1 = (m12[0] + (m01[0] - m12[0]) * t, m12[1] + (m01[1] - m12[1]) * t)
        else:
            r0, r1 = m01, m12
        zr = z + hr
        R0, R1 = (r0[0], r0[1], zr), (r1[0], r1[1], zr)
        E = [(p[0], p[1], z) for p in c]
        haut = (centre[0], centre[1], zr + 50)
        bat.pan([E[0], E[1], R1, R0], tex, tc, E[0], E[1], _dehors(centre, c[0], c[1], zr + 20))
        bat.pan([E[2], E[3], R0, R1], tex, tc, E[2], E[3], _dehors(centre, c[2], c[3], zr + 20))
        if genre == "croupe":
            bat.pan([E[1], E[2], R1], tex, tc, E[1], E[2], _dehors(centre, c[1], c[2], zr + 20))
            bat.pan([E[3], E[0], R0], tex, tc, E[3], E[0], _dehors(centre, c[3], c[0], zr + 20))
        else:
            # pignons : triangles de mur (sans débord)
            cc = _retrait(c, deb) if deb else c
            for a, b, r in ((cc[1], cc[2], R1), (cc[3], cc[0], R0)):
                mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
                vers = (mx + (mx - centre[0]) * 10, my + (my - centre[1]) * 10, z)
                bat.face([(a[0], a[1], z), (b[0], b[1], z), (r[0], r[1], r[2])], _mat("T_Pignon"),
                         [(0, 0), (P.dist(a, b) / 4, 0), (P.dist(a, b) / 8, hr / 4)], couleur, vers)
        del haut


def _retrait(coins, d):
    cx = sum(p[0] for p in coins) / 4
    cy = sum(p[1] for p in coins) / 4
    sortie = []
    for i, p in enumerate(coins):
        a, b = coins[i - 1], coins[(i + 1) % 4]
        # avance le coin vers le centre le long des deux côtés
        u1 = (a[0] - p[0], a[1] - p[1])
        u2 = (b[0] - p[0], b[1] - p[1])
        n1, n2 = math.hypot(*u1) or 1, math.hypot(*u2) or 1
        sortie.append((p[0] + (u1[0] / n1 + u2[0] / n2) * d, p[1] + (u1[1] / n1 + u2[1] / n2) * d))
    del cx, cy
    return sortie


def _loin_de(centre, a, b):
    """Un point du côté du centre, au-delà de l'arête (pour qu'un mur regarde vers l'intérieur)."""
    mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
    return (mx - (centre[0] - mx) * 0.5, my - (centre[1] - my) * 0.5)


def _dehors(centre, a, b, z):
    mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
    return (mx + (mx - centre[0]) * 3, my + (my - centre[1]) * 3, z)


# ---------------------------------------------------------------- les îlots fermés du centre (TM3g)

PROF_ILOT_M = 14.0          # profondeur des immeubles autour de la cour
STORES = ["#9E2B25", "#2F5D3A", "#1F3550", "#7A2335", "#C9A227", "#3B3B3B"]
for _k, _h in enumerate(STORES):
    C.MATIERES[f"VN_Store_{_k + 1}"] = (_h, 0.9, 0.0)


def _aire(pts):
    return 0.5 * sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(pts, pts[1:] + pts[:1]))


def _gauche(a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    n = math.hypot(dx, dy) or 1.0
    return (-dy / n, dx / n)


def _vers(a, b, d):
    """Le point à d mètres de a, vers b."""
    n = P.dist(a, b) or 1.0
    return (a[0] + (b[0] - a[0]) * d / n, a[1] + (b[1] - a[1]) * d / n)


def _lerp(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)


def simplifier(poly, tol=0.6, cote_min=2.5):
    """Le tour d'un îlot sans ses points alignés (Douglas-Peucker sur la boucle), sans côté de moins de cote_min."""
    pts = list(poly)
    if len(pts) < 4:
        return pts
    loin = max(range(len(pts)), key=lambda i: P.dist(pts[0], pts[i]))

    def dp(seq):
        if len(seq) < 3:
            return list(seq)
        a, b = seq[0], seq[-1]
        dmax, k = max((P.distance_segment(q, a, b)[0], i) for i, q in enumerate(seq[1:-1], 1))
        if dmax > tol:
            return dp(seq[:k + 1])[:-1] + dp(seq[k:])
        return [a, b]

    sortie = dp(pts[:loin + 1])[:-1] + dp(pts[loin:] + [pts[0]])[:-1]
    change = True
    while change and len(sortie) > 3:
        change = False
        for i in range(len(sortie)):
            if P.dist(sortie[i], sortie[(i + 1) % len(sortie)]) < cote_min:
                del sortie[(i + 1) % len(sortie)]
                change = True
                break
    return sortie


def _droites(s_, prof):
    """Chaque côté décalé de prof vers l'intérieur : (point, direction unitaire)."""
    n = len(s_)
    sortie = []
    for i in range(n):
        p0, p1 = s_[i], s_[(i + 1) % n]
        g = _gauche(p0, p1)
        d = P.dist(p0, p1) or 1.0
        sortie.append(((p0[0] + g[0] * prof, p0[1] + g[1] * prof), ((p1[0] - p0[0]) / d, (p1[1] - p0[1]) / d)))
    return sortie


def _rencontre(l1, l2, secours):
    (p, u), (q, v) = l1, l2
    den = u[0] * v[1] - u[1] * v[0]
    if abs(den) < 0.05:                                     # presque alignés : le milieu des deux bouts
        return secours
    t = ((q[0] - p[0]) * v[1] - (q[1] - p[1]) * v[0]) / den
    return (p[0] + u[0] * t, p[1] + u[1] * t)


def _interieur(s_, prof):
    """Le tour de la cour : les côtés décalés, recoupés ; un côté court dont le décalage se retourne (pan coupé d'un coin) est
    retiré, ses deux bouts se retrouvent au même point de la cour (la pièce devient un triangle). Rend la liste des points de la
    cour, un par sommet du tour, ou None."""
    n = len(s_)
    lignes = _droites(s_, prof)
    garde = [True] * n
    for _ in range(n):
        gardes = [i for i in range(n) if garde[i]]
        if len(gardes) < 3:
            return None
        pt = {}
        for k, i in enumerate(gardes):
            j = gardes[k - 1]                               # côté gardé précédent
            sommet = s_[i]
            g = _gauche(s_[i - 1], s_[i])
            secours = (sommet[0] + g[0] * prof, sommet[1] + g[1] * prof)
            pt[i] = _rencontre(lignes[j], lignes[i], secours)
        pire, valeur = None, 0.0
        for k, i in enumerate(gardes):
            suivant = gardes[(k + 1) % len(gardes)]
            u = lignes[i][1]
            v = (pt[suivant][0] - pt[i][0], pt[suivant][1] - pt[i][1])
            produit = u[0] * v[0] + u[1] * v[1]
            if produit < valeur:
                pire, valeur = i, produit
        if pire is None:
            break
        garde[pire] = False
    else:
        return None
    gardes = [i for i in range(n) if garde[i]]
    dedans = []
    for i in range(n):
        # le sommet i est entre le côté i-1 et le côté i : il va au point de la cour du premier côté gardé à partir de i
        k = i
        while not garde[k % n]:
            k += 1
        dedans.append(pt[k % n])
    for i in range(n):
        if P.dist(s_[i], dedans[i]) > 3.2 * prof:
            return None                                     # coin très aigu : l'onglet part trop loin
    return dedans


def anneau(poly, facade, rng, hauteurs, prof=PROF_ILOT_M, decoupe=None):
    """Îlot fermé : une rangée continue d'immeubles le long du tour, cour au milieu. Rend [(coins, hauteur)] (coins : rue a -> b,
    cour b' -> a' ; a' = b' pour un pan coupé), ou None si l'îlot est trop petit ou trop tordu (on garde alors formes.lots).
    Les petits îlots ont des immeubles moins profonds (9 m), la cour reste."""
    s_ = simplifier(poly)
    if _aire(s_) < 0:
        s_.reverse()
    n = len(s_)
    if n < 3:
        return None
    for profondeur in (prof, 9.0):
        if _aire(s_) < (2 * profondeur + 6) ** 2:
            continue
        dedans = _interieur(s_, profondeur)
        if dedans is None:
            continue
        uniques = [q for i, q in enumerate(dedans) if P.dist(q, dedans[i - 1]) > 0.01]
        if len(uniques) < 3 or _aire(uniques) < 30:
            continue
        m = len(uniques)
        croise = any(P.croisement(uniques[i], uniques[(i + 1) % m], uniques[j], uniques[(j + 1) % m])
                     for i in range(m) for j in range(i + 2, m) if not (i == 0 and j == m - 1))
        if croise or not all(P.dans_polygone(q, list(poly)) for q in uniques):
            continue
        pieces = []
        for i in range(n):
            a, b = s_[i], s_[(i + 1) % n]
            ai, bi = dedans[i], dedans[(i + 1) % n]
            if decoupe:                                     # DA2 : parcelles de largeurs différentes (moderne.decoupe)
                ts = decoupe(P.dist(a, b), rng)
            else:
                k = max(1, round(P.dist(a, b) / rng.uniform(*facade)))
                ts = [j / k for j in range(k + 1)]
            for t0, t1 in zip(ts, ts[1:]):
                pieces.append(([_lerp(a, b, t0), _lerp(a, b, t1), _lerp(ai, bi, t1), _lerp(ai, bi, t0)],
                               round(rng.uniform(*hauteurs) * 2) / 2))
        return pieces
    return None


def boite_de(coins, hauteur):
    """La boîte (formes.Boite) qui couvre à peu près une pièce d'îlot : pour les arbres, le mobilier et les lieux."""
    a, b, bi, ai = coins
    cx, cy = sum(p[0] for p in coins) / 4, sum(p[1] for p in coins) / 4
    lacet = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
    return F.Boite(cx, cy, lacet, max(P.dist(a, b), P.dist(ai, bi)) + 1.0, PROF_ILOT_M, hauteur)


def _deux_faces(bat, pts, mat, couleur):
    mx = sum(p[0] for p in pts) / len(pts)
    my = sum(p[1] for p in pts) / len(pts)
    mz = sum(p[2] for p in pts) / len(pts)
    uv = [(0, 0), (1, 0), (1, 1), (0, 1)][:len(pts)]
    bat.face(pts, mat, uv, couleur, (mx, my, mz + 100))
    bat.face(pts, mat, uv, couleur, (mx, my, mz - 100))


ENDUITS = ["#E8C58F", "#E7B79A", "#EFD9A0", "#E9C3B8", "#F1E7D6", "#DDB08A", "#E3CFA6"]   # ocre, saumon, jaune, rose, blanc


def batiment_anneau(bat, plan, coins, rng, teinte, hauteur):
    """Un immeuble d'îlot fermé (pierre, boutique en bas, balcons filants au 2e et au dernier étage, comble mansardé à lucarnes,
    cheminée sur le mur mitoyen) : coins = rue a -> b, cour b' -> a'."""
    pr = PROFILS["CENTRE"]
    hauteur = plafond("CENTRE", hauteur)
    a, b, bi, ai = coins
    z_min, z_max = _hauteur_sol(plan, coins)
    z_bas, z_sol = z_min - ENFONCE_M, z_max + 0.02
    rdc, et = pr["rdc"], pr["etage"]
    n = max(1, int(round((hauteur - rdc) / et)))
    z_haut = z_sol + rdc + n * et
    centre = (sum(p[0] for p in coins) / 4, sum(p[1] for p in coins) / 4)
    # 40 % d'enduit méditerranéen (volets de couleur ou balconnets) avec une teinte d'enduit ; le reste en pierre (juges du tour 10)
    etage_tex = pr["tex"]
    if rng.random() < 0.6:                                  # tour 19 : 60 % (juges du tour 16 : « moins Paris »)
        etage_tex = rng.choice(["T_Centre_Etage_Volets_Vert", "T_Centre_Etage_Volets_Bleu", "T_Centre_Etage_Volets_Gris",
                                "T_Centre_Etage_Balconnets"])
        teinte = rng.choice(ENDUITS)
    couleur = _lin(teinte)
    rdc_tex = rng.choice(pr["rdc_tex"])
    boutique = rdc_tex.startswith("T_Centre_RDC")
    bat.mur(a, b, z_bas, z_sol, "T_Pignon", _lin("#B8AE9C"), centre)
    bat.mur(a, b, z_sol, z_sol + rdc, rdc_tex, (1.0, 1.0, 1.0) if boutique else couleur, centre, v0=0.0,
            vitres="VITRE_VITRINE" if boutique else "VITRE_RDC")
    bat.mur(a, b, z_sol + rdc, z_haut, etage_tex, couleur, centre)
    bat.mur(bi, ai, z_bas, z_haut, "T_Resid_Etage", couleur, centre)
    for A, B in ((b, bi), (ai, a)):
        bat.mur(A, B, z_bas, z_haut, "T_Pignon", couleur, centre)
    dehors = _gauche(b, a)                                  # vers la rue
    L = P.dist(a, b)
    if L > 3.0:
        for z in sorted({z_sol + rdc + et, z_haut - et} if n >= 3 else {z_sol + rdc + et}):
            balcon_filant(bat, a, b, z, dehors, couleur, centre)
        if boutique and rng.random() < 0.75:
            store(bat, a, b, z_sol, dehors, rng)
    corniche(bat, a, b, z_haut, dehors, couleur, centre)
    toit_anneau(bat, coins, z_haut, couleur, rng, centre)
    return z_haut


def corniche(bat, a, b, z, dehors, couleur, centre):
    """Corniche de pierre en haut de la façade côté rue : 0,45 m de saillie, 0,45 m de haut (comparaison du 05/11)."""
    o = 0.45
    a2 = (a[0] + dehors[0] * o, a[1] + dehors[1] * o)
    b2 = (b[0] + dehors[0] * o, b[1] + dehors[1] * o)
    clair = tuple(min(1.0, c * 1.08) for c in couleur)
    bat.plan_horizontal([a, b, b2, a2], z, "T_Pignon", clair, haut=True)
    bat.plan_horizontal([a, b, b2, a2], z - 0.45, "T_Pignon", couleur, haut=False)
    bat.mur(a2, b2, z - 0.45, z, "T_Pignon", clair, centre)


def balcon_filant(bat, a, b, z, dehors, couleur, centre):
    o = 0.85
    a2 = (a[0] + dehors[0] * o, a[1] + dehors[1] * o)
    b2 = (b[0] + dehors[0] * o, b[1] + dehors[1] * o)
    bat.plan_horizontal([a, b, b2, a2], z, "T_Pignon", couleur, haut=True)
    bat.plan_horizontal([a, b, b2, a2], z - 0.18, "T_Pignon", couleur, haut=False)
    bat.mur(a2, b2, z - 0.18, z, "T_Pignon", couleur, centre)
    bat.mur(a2, b2, z, z + 1.0, "T_Ferronnerie", (1.0, 1.0, 1.0), centre, v0=0.0,
            travees=max(1, round(P.dist(a2, b2) / 1.5)))


def store(bat, a, b, z_sol, dehors, rng):
    """Store de boutique : toile inclinée au-dessus de la vitrine, avec son lambrequin."""
    L = P.dist(a, b)
    if L < 4.0:
        return
    a1, b1 = _vers(a, b, 0.5), _vers(b, a, 0.5)
    mat = f"VN_Store_{rng.randrange(len(STORES)) + 1}"
    haut, bas, avance = z_sol + 3.15, z_sol + 2.6, 1.5
    fa = (a1[0] + dehors[0] * avance, a1[1] + dehors[1] * avance)
    fb = (b1[0] + dehors[0] * avance, b1[1] + dehors[1] * avance)
    _deux_faces(bat, [(a1[0], a1[1], haut), (b1[0], b1[1], haut), (fb[0], fb[1], bas), (fa[0], fa[1], bas)], mat, (1, 1, 1))
    _deux_faces(bat, [(fa[0], fa[1], bas), (fb[0], fb[1], bas), (fb[0], fb[1], bas - 0.28), (fa[0], fa[1], bas - 0.28)], mat,
                (1, 1, 1))


def toit_anneau(bat, coins, z, couleur, rng, centre):
    """Comble mansardé continu le long de la rue : pans côté rue et côté cour, dessus plat, murs mitoyens en pignon ; lucarnes
    sur le pan côté rue, une cheminée sur le mur mitoyen (a, a')."""
    a, b, bi, ai = coins
    zinc = (1.0, 1.0, 1.0)                                  # l'ardoise porte sa couleur (TM3g)
    zh = z + 3.4
    r = 1.7
    a1, b1, ai1, bi1 = _vers(a, ai, r), _vers(b, bi, r), _vers(ai, a, r), _vers(bi, b, r)
    rue = _gauche(b, a)
    m_rue = ((a[0] + b[0]) / 2 + rue[0] * 20, (a[1] + b[1]) / 2 + rue[1] * 20, zh + 20)
    m_cour = ((ai[0] + bi[0]) / 2 - rue[0] * 20, (ai[1] + bi[1]) / 2 - rue[1] * 20, zh + 20)
    bat.pan([(a[0], a[1], z), (b[0], b[1], z), (b1[0], b1[1], zh), (a1[0], a1[1], zh)], "T_Zinc", zinc, (a[0], a[1], z),
            (b[0], b[1], z), m_rue)
    bat.pan([(bi[0], bi[1], z), (ai[0], ai[1], z), (ai1[0], ai1[1], zh), (bi1[0], bi1[1], zh)], "T_Zinc", zinc,
            (bi[0], bi[1], z), (ai[0], ai[1], z), m_cour)
    bat.plan_horizontal([a1, b1, bi1, ai1], zh, "T_Zinc", zinc)
    for A, B, B1, A1 in ((b, bi, bi1, b1), (ai, a, a1, ai1)):
        mx, my = (A[0] + B[0]) / 2, (A[1] + B[1]) / 2
        vers = (mx + (mx - centre[0]) * 10, my + (my - centre[1]) * 10, z + 1)
        bat.face([(A[0], A[1], z), (B[0], B[1], z), (B1[0], B1[1], zh), (A1[0], A1[1], zh)], _mat("T_Pignon"),
                 [(0, 0), (P.dist(A, B) / 4, 0), (P.dist(A, B) / 4, 0.85), (0, 0.85)], couleur, vers)
    # lucarnes : une par travée de 3 m sur le pan côté rue
    L = P.dist(a, b)
    nb = int((L - 1.0) // 3.0)
    for k in range(nb):
        t = (1.0 + 1.5 + 3.0 * k) / L
        p = _lerp(a, b, t)
        u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
        pied = (p[0] - rue[0] * r * 0.4, p[1] - rue[1] * r * 0.4)          # sur le pan, au tiers
        zp = z + (zh - z) * 0.4
        g = (pied[0] - u[0] * 0.55, pied[1] - u[1] * 0.55)
        d = (pied[0] + u[0] * 0.55, pied[1] + u[1] * 0.55)
        gd, dd = (g[0] - rue[0] * 1.8, g[1] - rue[1] * 1.8), (d[0] - rue[0] * 1.8, d[1] - rue[1] * 1.8)
        zt = zp + 1.55
        avant = (pied[0] + rue[0] * 10, pied[1] + rue[1] * 10, zp + 0.7)
        bat.face([(g[0], g[1], zp), (d[0], d[1], zp), (d[0], d[1], zt), (g[0], g[1], zt)], _mat("T_Centre_Etage"),
                 [(0.18, 0.25), (0.82, 0.25), (0.82, 0.95), (0.18, 0.95)], couleur, avant)
        for A, B in ((g, gd), (d, dd)):
            mx, my = (A[0] + B[0]) / 2, (A[1] + B[1]) / 2
            cote = (mx + (A[0] - pied[0]) * 10, my + (A[1] - pied[1]) * 10, zp + 0.7)
            bat.face([(A[0], A[1], zp), (B[0], B[1], zp), (B[0], B[1], zt), (A[0], A[1], zt)], _mat("T_Zinc"),
                     [(0, 0), (0.9, 0), (0.9, 0.8), (0, 0.8)], zinc, cote)
        bat.face([(g[0], g[1], zt), (d[0], d[1], zt), (dd[0], dd[1], zt + 0.25), (gd[0], gd[1], zt + 0.25)], _mat("T_Zinc"),
                 [(0, 0), (0.6, 0), (0.6, 0.9), (0, 0.9)], zinc, (pied[0], pied[1], zt + 50))
    # cheminée sur le mur mitoyen (a, a') : un souche de briques enduites, posée sur le dessus du comble
    c0, c1 = _vers(a1, ai1, 0.6), _vers(a1, ai1, 3.0)
    u = (c1[0] - c0[0], c1[1] - c0[1])
    nu = math.hypot(*u) or 1.0
    v = (-u[1] / nu * 0.35, u[0] / nu * 0.35)
    bas = [(c0[0] + v[0], c0[1] + v[1]), (c1[0] + v[0], c1[1] + v[1]), (c1[0] - v[0], c1[1] - v[1]),
           (c0[0] - v[0], c0[1] - v[1])]
    ch = zh + 1.7
    cc = (sum(q[0] for q in bas) / 4, sum(q[1] for q in bas) / 4)
    for i in range(4):
        bat.mur(bas[i], bas[(i + 1) % 4], zh - 0.3, ch, "T_Pignon", couleur, cc)
    bat.plan_horizontal(bas, ch, "T_Toit_Plat", _lin("#6E5A4E"))


# ---------------------------------------------------------------- grandes surfaces et city-stade (TM3g, images 2 et 3)

ACCENTS = ["#C8262B", "#1F4FA0", "#2E8B57", "#E07B24"]
for _k, _h in enumerate(ACCENTS):
    C.MATIERES[f"VN_Accent_{_k + 1}"] = (_h, 0.5, 0.0)
C.MATIERES.update({"VN_Marquise": ("#3A3D42", 0.6, 0.2), "VN_Gazon_Synthetique": ("#3E8E4A", 0.8, 0.0),
                   "VN_Equipement_Toit": ("#BFC2C4", 0.5, 0.4), "VN_Parabole": ("#E9E9E6", 0.4, 0.2),
                   "VN_Grillage": ("#2F4A38", 0.6, 0.4)})


def _quad(bat, pts, mat, vers):
    bat.face(pts, mat, [(0, 0), (1, 0), (1, 1), (0, 1)][:len(pts)], (1.0, 1.0, 1.0), vers)


def _boite(bat, base, z0, z1, mat, centre_bas=None):
    """Boîte sur un quadrilatère `base` (4 points du plan), de z0 à z1, couleur unie `mat` (faces tournées vers dehors)."""
    cx, cy = sum(p[0] for p in base) / 4, sum(p[1] for p in base) / 4
    for i in range(4):
        a, b = base[i], base[(i + 1) % 4]
        mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
        _quad(bat, [(a[0], a[1], z0), (b[0], b[1], z0), (b[0], b[1], z1), (a[0], a[1], z1)], mat,
              (mx + (mx - cx) * 10, my + (my - cy) * 10, (z0 + z1) / 2))
    _quad(bat, [(p[0], p[1], z1) for p in base], mat, (cx, cy, z1 + 100))
    _quad(bat, [(p[0], p[1], z0) for p in base], mat, (cx, cy, z0 - 100))


C.MATIERES.update({"VN_Drapeau_Bleu": ("#1F3C8C", 0.8, 0.0), "VN_Drapeau_Blanc": ("#F1F1EC", 0.8, 0.0),
                   "VN_Drapeau_Rouge": ("#CF2A30", 0.8, 0.0), "VN_Pylone_Rouge": ("#C23B2E", 0.6, 0.3),
                   "VN_Pylone_Blanc": ("#E9E9E4", 0.6, 0.3), "VN_Mat": ("#3A3D40", 0.5, 0.6),
                   "VN_Ardoise": ("#4A5058", 0.6, 0.1)})


def _prisme(bat, c, r0, r1, z0, z1, mat, n=10):
    """Tronc de cône (n pans) d'axe vertical en c, rayon r0 en bas, r1 en haut, couvert en haut et en bas."""
    bas = [(c[0] + r0 * math.cos(2 * math.pi * k / n), c[1] + r0 * math.sin(2 * math.pi * k / n), z0) for k in range(n)]
    haut = [(c[0] + r1 * math.cos(2 * math.pi * k / n), c[1] + r1 * math.sin(2 * math.pi * k / n), z1) for k in range(n)]
    for k in range(n):
        a, b = k, (k + 1) % n
        mx, my = (bas[a][0] + bas[b][0]) / 2, (bas[a][1] + bas[b][1]) / 2
        _quad(bat, [bas[a], bas[b], haut[b], haut[a]], mat, (mx + (mx - c[0]) * 10, my + (my - c[1]) * 10, (z0 + z1) / 2))
    for k in range(n):
        _quad(bat, [(c[0], c[1], z1), haut[k], haut[(k + 1) % n]], mat, (c[0], c[1], z1 + 100))
        _quad(bat, [(c[0], c[1], z0), bas[k], bas[(k + 1) % n]], mat, (c[0], c[1], z0 - 100))


def drapeau(bat, plan, p, vers):
    """Mât de 9 m et drapeau tricolore de 1,8 x 1,2 m (bleu, blanc, rouge depuis le mât), flottant dans la direction `vers`."""
    z = plan.relief.hauteur(p) + S.H_TROTTOIR
    _prisme(bat, p, 0.07, 0.04, z, z + 9.0, "VN_Mat", n=6)
    n = math.hypot(*vers) or 1.0
    u = (vers[0] / n, vers[1] / n)
    for k, mat in enumerate(("VN_Drapeau_Bleu", "VN_Drapeau_Blanc", "VN_Drapeau_Rouge")):
        a = (p[0] + u[0] * (0.08 + 0.6 * k), p[1] + u[1] * (0.08 + 0.6 * k))
        b = (p[0] + u[0] * (0.08 + 0.6 * (k + 1)), p[1] + u[1] * (0.08 + 0.6 * (k + 1)))
        _deux_faces(bat, [(a[0], a[1], z + 7.6), (b[0], b[1], z + 7.6 - 0.05 * k), (b[0], b[1], z + 8.8 - 0.05 * k),
                          (a[0], a[1], z + 8.8)], mat, (1.0, 1.0, 1.0))


# La cour du commissariat (T08c E8 ; choix A du créateur du 06/11 au soir : 10 voitures de police garées dans une cour ouverte
# sur la rue, sans portail ; TM3i D4). Les voitures de police sont posées par le code du commissariat, pas ici.
COUR_LONG_M, COUR_PROF_M, COUR_ACCES_M = 30.0, 12.0, 8.0
COUR_PLACES, COUR_PLACE_L, COUR_PLACE_P = 10, 2.6, 5.2        # 10 x 2,6 m = 26 m ; place 5,2 m + allée 6,5 m = 11,7 m
COUR_MUR_H, COUR_MUR_EP = 1.2, 0.3
BATEAU_M = 0.9                                                # bordure abaissée : 12 cm sur 0,9 m de chaussée
C.MATIERES.update({"VN_Enduit_Commissariat": ("#E6D8BF", 0.85, 0.0), "VN_Bande_Police": ("#22386E", 0.7, 0.0)})


def cour_commissariat(l, b):
    """Boîtes (cour, accès) du commissariat `l` de boîte `b` : la cour fait 30 m le long de la rue sur 12 m de profondeur, contre
    le mur latéral du bâtiment, du côté opposé au drapeau, sa façade alignée sur celle du bâtiment ; l'accès est la bande de 8 m
    entre la cour et la chaussée (le bord de l'îlot et le trottoir), où ne se pose ni arbre, ni mobilier, ni voiture garée."""
    lac = math.radians(float(l["lacet_deg"]))
    fx, fy = math.cos(lac), math.sin(lac)                   # vers la rue
    sx, sy = fy, -fx                                        # côté opposé au drapeau (le drapeau est du côté (-fy, fx))
    d_cote = b.longueur / 2 + COUR_LONG_M / 2
    d_av = b.profondeur / 2 - COUR_PROF_M / 2
    cour = F.Boite(b.x + sx * d_cote + fx * d_av, b.y + sy * d_cote + fy * d_av, b.lacet, COUR_LONG_M, COUR_PROF_M, 0)
    d_acc = COUR_PROF_M / 2 + COUR_ACCES_M / 2
    acces = F.Boite(cour.x + fx * d_acc, cour.y + fy * d_acc, b.lacet, COUR_LONG_M, COUR_ACCES_M, 0)
    return cour, acces


def construire_cour(bat, plan, l, b):
    """Murs bas de la cour (1,2 m d'enduit beige du commissariat, bande bleue, chaperon de béton) au fond et au bout opposé au
    bâtiment ; bateau (bordure abaissée) devant l'ouverture ; les 10 places (DERNIER["cour_places"], peintes par voitures.py) et
    les repères de jeu (Reperes_VilleNeuve.csv). Rend un petit bilan."""
    cour, acces = cour_commissariat(l, b)
    lac = math.radians(float(l["lacet_deg"]))
    fx, fy = math.cos(lac), math.sin(lac)                   # vers la rue
    sx, sy = fy, -fx                                        # du mur du bâtiment vers le bout de la cour
    x0 = cour.x - sx * COUR_LONG_M / 2 + fx * COUR_PROF_M / 2
    y0 = cour.y - sy * COUR_LONG_M / 2 + fy * COUR_PROF_M / 2

    def pt(t, n):
        """t : le long de la rue depuis le mur du bâtiment ; n : depuis l'ouverture vers le fond (négatif : vers la chaussée)."""
        return (x0 + sx * t - fx * n, y0 + sy * t - fy * n)

    zs = [plan.relief.hauteur(pt(t, n)) for t in (0.0, COUR_LONG_M) for n in (0.0, COUR_PROF_M)]
    z_sol = min(zs) + S.H_TROTTOIR
    z_haut = max(zs) + S.H_TROTTOIR + COUR_MUR_H
    L, Pr, e = COUR_LONG_M, COUR_PROF_M, COUR_MUR_EP
    murs = [(0.0, L + e, Pr, Pr + e),                       # fond, jusqu'au mur du bâtiment (t0, t1, n0, n1)
            (L, L + e, 0.0, Pr)]                            # bout opposé au bâtiment
    for t0, t1, n0, n1 in murs:
        base = [pt(t0, n0), pt(t1, n0), pt(t1, n1), pt(t0, n1)]
        _boite(bat, base, z_sol - 0.2, z_haut - 0.25, "VN_Enduit_Commissariat")
        _boite(bat, base, z_haut - 0.25, z_haut - 0.08, "VN_Bande_Police")
        d = 0.04                                            # chaperon débordant de 4 cm (sauf contre le bâtiment)
        _boite(bat, [pt(max(0.0, t0 - d), n0 - d), pt(t1 + d, n0 - d), pt(t1 + d, n1 + d), pt(max(0.0, t0 - d), n1 + d)],
               z_haut - 0.08, z_haut, "VN_Beton")
    # bateau : là où la chaussée commence devant l'ouverture, un plan incliné de 12 cm sur 0,9 m (les voitures de police sortent
    # sans heurter la bordure) ; posé par morceaux de 4 m qui suivent le relief
    pres = [t for t in plan.troncons if t.niveau == "SOL" and
            any(P.dist(p, (cour.x, cour.y)) < 120.0 for p in t.points)]

    def sur_chaussee(q):
        return any(P.distance_segment(q, a, c)[0] < t.type.chaussee / 2 for t in pres for a, c in zip(t.points, t.points[1:]))

    morceaux = 0
    for k in range(0):          # 26/12 : le trottoir s'abaisse lui-même (sol.bateaux) ; les plaques inclinées sont ôtées
        t0, t1 = 1.0 + 4.0 * k, min(L - 1.0, 5.0 + 4.0 * k)
        tm = (t0 + t1) / 2
        n_bord = None
        n = 0.0
        while n < COUR_ACCES_M + 4.0:
            if sur_chaussee(pt(tm, -n)):
                n_bord = n
                break
            n += 0.1
        if n_bord is None:
            continue
        a_h, b_h = pt(t0, -n_bord), pt(t1, -n_bord)
        a_b, b_b = pt(t0, -n_bord - BATEAU_M), pt(t1, -n_bord - BATEAU_M)
        za_h, zb_h = plan.relief.hauteur(a_h) + S.H_TROTTOIR + 0.005, plan.relief.hauteur(b_h) + S.H_TROTTOIR + 0.005
        za_b, zb_b = plan.relief.hauteur(a_b) + 0.005, plan.relief.hauteur(b_b) + 0.005
        haut = (a_h[0] + fx * 0.5, a_h[1] + fy * 0.5, za_h + 100)
        _quad(bat, [(a_b[0], a_b[1], za_b), (b_b[0], b_b[1], zb_b), (b_h[0], b_h[1], zb_h), (a_h[0], a_h[1], za_h)], "VN_Bordure", haut)
        for (q_h, q_b, z_h, z_b, s_) in ((a_h, a_b, za_h, za_b, -1), (b_h, b_b, zb_h, zb_b, 1)):    # joues triangulaires
            bat.face([(q_b[0], q_b[1], z_b), (q_h[0], q_h[1], z_h), (q_h[0], q_h[1], z_h - S.H_TROTTOIR)], "VN_Bordure",
                     [(0, 0), (1, 1), (1, 0)], (1.0, 1.0, 1.0), (q_h[0] + sx * s_ * 10, q_h[1] + sy * s_ * 10, z_h))
        morceaux += 1
    # les 10 places, numérotées depuis le mur du bâtiment (la porte du vestiaire) ; l'avant de la voiture vers la rue
    lacet_rue = math.degrees(math.atan2(fy, fx))
    marge_t = (L - COUR_PLACES * COUR_PLACE_L) / 2
    n_place = Pr - 0.15 - COUR_PLACE_P / 2
    DERNIER.setdefault("cour_places", [])
    nom = l["Name"]
    def z_ici(q):
        return plan.relief.hauteur(q) + S.H_TROTTOIR

    DERNIER["reperes"].append((f"{nom}_COUR", "COUR_COMMISSARIAT", cour.x, cour.y, z_ici((cour.x, cour.y)), lacet_rue,
                               "cour de 30 x 12 m ouverte sur la rue sans portail (T08c E8 ; TM3i D4) ; z : sol à cet endroit ; "
                               "lacet : vers la rue"))
    e_ = pt(L / 2, 0.0)
    DERNIER["reperes"].append((f"{nom}_COUR_ENTREE", "COUR_COMMISSARIAT", e_[0], e_[1], z_ici(e_), lacet_rue,
                               "milieu de l'ouverture sur la rue (30 m ; bateau devant)"))
    m_ = pt(0.0, Pr / 2)
    DERNIER["reperes"].append((f"{nom}_COUR_MUR_BATIMENT", "COUR_COMMISSARIAT", m_[0], m_[1], z_ici(m_),
                               math.degrees(math.atan2(sy, sx)),
                               "milieu du mur latéral du commissariat dans la cour (porte du vestiaire, TM3i) ; lacet : vers la cour"))
    for k in range(COUR_PLACES):
        p = pt(marge_t + COUR_PLACE_L * (k + 0.5), n_place)
        DERNIER["cour_places"].append((p, lacet_rue, (sx, sy), k == COUR_PLACES - 1))
        DERNIER["reperes"].append((f"{nom}_PLACE_{k + 1}", "PLACE_VOITURE_POLICE", p[0], p[1],
                                   z_ici(p), lacet_rue,
                                   "place de 2.6 x 5.2 m de la cour ; voiture de police posée par T08c ; l'avant vers la rue"))
    return {"murs": len(murs), "bateau_morceaux": morceaux, "places": COUR_PLACES}


def pylone(bat, plan, p, hauteur=46.0):
    """Pylône de télécommunications en treillis, bandes rouges et blanches de 6 m, antenne au sommet (image d'ambiance 2)."""
    z = plan.relief.hauteur(p)
    etages = 8
    for e in range(etages):
        z0, z1 = z + hauteur * 0.85 * e / etages, z + hauteur * 0.85 * (e + 1) / etages
        d0, d1 = 3.0 - 2.3 * e / etages, 3.0 - 2.3 * (e + 1) / etages
        mat = "VN_Pylone_Rouge" if e % 2 == 0 else "VN_Pylone_Blanc"
        for sx in (-1, 1):
            for sy in (-1, 1):
                q0 = (p[0] + sx * d0, p[1] + sy * d0)
                q1 = (p[0] + sx * d1, p[1] + sy * d1)
                c_ = ((q0[0] + q1[0]) / 2, (q0[1] + q1[1]) / 2)
                _prisme(bat, c_, 0.14, 0.12, z0, z1, mat, n=4)
        for k in range(4):                                  # ceinture horizontale en haut de l'étage
            a = [(-1, -1), (1, -1), (1, 1), (-1, 1)][k]
            b = [(-1, -1), (1, -1), (1, 1), (-1, 1)][(k + 1) % 4]
            qa = (p[0] + a[0] * d1, p[1] + a[1] * d1)
            qb = (p[0] + b[0] * d1, p[1] + b[1] * d1)
            ux, uy = qb[0] - qa[0], qb[1] - qa[1]
            L = math.hypot(ux, uy) or 1.0
            nx, ny = -uy / L * 0.08, ux / L * 0.08
            _boite(bat, [(qa[0] - nx, qa[1] - ny), (qb[0] - nx, qb[1] - ny), (qb[0] + nx, qb[1] + ny), (qa[0] + nx, qa[1] + ny)],
                   z1 - 0.25, z1, mat)
    _prisme(bat, p, 0.25, 0.1, z + hauteur * 0.85, z + hauteur, "VN_Pylone_Rouge", n=6)
    for h in (0.6, 0.75):                                   # paraboles et panneaux d'antennes
        _prisme(bat, (p[0] + 0.9, p[1]), 0.5, 0.5, z + hauteur * h, z + hauteur * h + 1.6, "VN_Pylone_Blanc", n=6)


def chateau_d_eau(bat, plan, p):
    """Château d'eau en béton : fût de 24 m, cuve évasée de 9 m de rayon."""
    z = plan.relief.hauteur(p)
    _prisme(bat, p, 2.6, 2.2, z - 0.5, z + 24.0, "VN_Beton", n=14)
    _prisme(bat, p, 2.2, 9.0, z + 24.0, z + 29.0, "VN_Beton", n=18)
    _prisme(bat, p, 9.0, 9.0, z + 29.0, z + 33.0, "VN_Beton", n=18)
    _prisme(bat, p, 9.0, 1.0, z + 33.0, z + 34.2, "VN_Equipement_Toit", n=18)


def place_eglise(plan, boites_lieux, rng):
    """La place de l'église (28 x 13 m) dans le quartier du village, dans l'axe de ses rues, hors des routes et des lieux ; ou None."""
    q = next((q for q in plan.quartiers if q["type"] == "VILLAGE"), None)
    if q is None:
        return None
    angle = P.nombre(q, "angle_deg") or 0.0
    return place_libre(plan, [tuple(p) for p in q["poly"]], [b for _, b in boites_lieux], angle, 28.0, 13.0, rng, marge=3.0)


def eglise(bat, plan, bx, rng):
    """L'église du village (image d'ambiance 1 : un clocher au milieu du vieux village) sur sa place bx : nef de 20 x 11 m à toit à
    deux pans, clocher carré de 6 m au bout, flèche d'ardoise de 10 m."""
    lacet = bx.lacet
    if True:
        u = (math.cos(math.radians(lacet)), math.sin(math.radians(lacet)))
        nef = F.Boite(bx.x - u[0] * 3.5, bx.y - u[1] * 3.5, lacet, 20.0, 11.0, 10.0)
        batiment(bat, plan, nef, "VILLAGE", rng, "#EDE3CF", 10.0, toit="pignon")
        tc = (bx.x + u[0] * 10.5, bx.y + u[1] * 10.5)
        tour = F.Boite(tc[0], tc[1], lacet, 6.0, 6.0, 24.0)
        batiment(bat, plan, tour, "VILLAGE", rng, "#E4D8C0", 24.0, toit="plat")
        pr = PROFILS["VILLAGE"]
        z_sol = _hauteur_sol(plan, F._coins(tour))[1] + 0.02
        z_haut = z_sol + pr["rdc"] + max(1, int(round((24.0 - pr["rdc"]) / pr["etage"]))) * pr["etage"] + H_ACROTERE
        coins = F._coins(tour)
        for i in range(4):
            q0, q1 = coins[i], coins[(i + 1) % 4]
            mx, my = (q0[0] + q1[0]) / 2, (q0[1] + q1[1]) / 2
            _quad(bat, [(q0[0], q0[1], z_haut), (q1[0], q1[1], z_haut), (tc[0], tc[1], z_haut + 10.0)], "VN_Ardoise",
                  (mx + (mx - tc[0]) * 3, my + (my - tc[1]) * 3, z_haut + 6.0))
        return 1


C.MATIERES.update({"VN_Pierre_Monument": ("#EDE4D3", 0.8, 0.0), "VN_Toit_Monument": ("#56606E", 0.6, 0.1),
                   "VN_Or_Monument": ("#C9A24A", 0.45, 0.6)})
BASILIQUE = (175.0, -575.0)          # sommet de COLLINE_BASILIQUE (Relief.csv) : hors des murs, vue de partout
ARC = (-310.0, 700.0)                # centre de PLACE_ARC (Routes.csv)


def _rect_axe(c, u, long_, larg):
    """Rectangle de centre c, de longueur long_ le long de u (unitaire) et de largeur larg en travers."""
    v = (-u[1], u[0])
    return [(c[0] + u[0] * a * long_ / 2 + v[0] * b * larg / 2, c[1] + u[1] * a * long_ / 2 + v[1] * b * larg / 2)
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]


def monuments(bat, plan):
    """13/11 soir (créateur : « Plan de nouvelle ville oui on reconstruit tout ») : volumes simples des repères vus de partout, en
    attendant les pièces de S19 (s9-carte-pour-s19-monuments-1311.md) : la basilique au sommet de la colline (nef, deux tours de
    façade tournées vers la ville, dôme doré) et l'Arc au milieu de la place de l'Arc (deux piles, une arche, l'avenue passe
    autour). Les grues du port existent déjà (grues).
    26/12 (TG1F) : plus de volume sur la colline : la cathédrale (Tools/cathedrale) y est posée ; il n'en reste ici que le repère."""
    # basilique : la façade regarde le centre de la ville
    c = BASILIQUE
    d = (-300.0 - c[0], 200.0 - c[1])
    n_ = math.hypot(*d)
    u = (d[0] / n_, d[1] / n_)
    DERNIER.setdefault("reperes", []).append(("BASILIQUE", "MONUMENT", c[0], c[1], plan.relief.hauteur(c), math.degrees(math.atan2(u[1], u[0])),
                                              "cathédrale de la colline (CATHEDRALE_1 : grand coup, TG1F)"))
    # Arc : l'avenue de l'Arc va vers l'est (+y) ; l'arche s'ouvre dans l'axe de l'avenue
    c = ARC
    u = (0.0, 1.0)
    z = plan.relief.hauteur(c) + S.H_TROTTOIR
    for s in (-1, 1):
        pile = (c[0] + s * 7.5, c[1])
        _boite(bat, _rect_axe(pile, u, 12.0, 7.0), z, z + 18.0, "VN_Pierre_Monument")
    _boite(bat, _rect_axe(c, u, 12.0, 22.0), z + 18.0, z + 25.0, "VN_Pierre_Monument")
    _boite(bat, _rect_axe(c, u, 13.0, 23.0), z + 25.0, z + 26.0, "VN_Toit_Monument")
    DERNIER.setdefault("reperes", []).append(("ARC", "MONUMENT", c[0], c[1], z, 90.0, "l'Arc de la place de l'Arc (décor)"))
    return 1


RUE_TEMOIN = "VIEILLE_VILLE_004"     # consigne §22 : les maisons de pierre de S19 (Tools/facades/rue_carte.py) y remplacent nos boîtes
PORTEE_TEMOIN_M = 9.0                # comme rue_carte.PORTEE_M : un lot borde la rue si le milieu de sa façade est à moins de 9 m


def borde_temoin(plan, coins):
    """Vrai si le lot (façade avant coins[0] -> coins[1]) borde la rue témoin : ses maisons sont posées par l'étape « facades ».
    14/11 : même règle que la pose de S19 (Tools/facades/rue_carte.borde), sur la ligne que noter_batiment écrira pour ce lot."""
    t = plan.par_nom.get(RUE_TEMOIN)
    if t is None:
        return False
    try:
        import rue_carte as RC
    except ImportError:
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "facades"))
        import rue_carte as RC
    a, b = coins[0], coins[1]
    cx, cy = sum(p[0] for p in coins) / len(coins), sum(p[1] for p in coins) / len(coins)
    L = P.dist(a, b) or 1.0
    u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
    n = (-u[1], u[0])
    m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
    if n[0] * (cx - m[0]) + n[1] * (cy - m[1]) > 0:
        n = (-n[0], -n[1])
    prof = max(abs((q[0] - m[0]) * n[0] + (q[1] - m[1]) * n[1]) for q in coins)
    r = {"x_m": str(cx), "y_m": str(cy), "lacet_deg": str(math.degrees(math.atan2(n[1], n[0]))), "longueur_m": str(L),
         "profondeur_m": str(prof)}
    axe = dict(nom=RUE_TEMOIN, points=[tuple(p) for p in t.points], largeur=t.type.largeur, chaussee=t.type.chaussee)
    return bool(RC.borde(r, axe))


def reperes_colline(bat, plan, boites):
    """Au sommet de la plus haute colline habitée (COLLINE_VILLAS) : le pylône et le château d'eau, chacun là où ni route ni maison
    ne gêne (essais en spirale autour du sommet)."""
    centre = (60.0, -450.0)                                 # 13/11 soir : colline de la basilique, dans la carte (COLLINE_VILLAS en sort)
    poses = []
    for objet, rayon in (("pylone", 5.0), ("chateau", 10.0)):
        for k in range(60):
            a = k * 2.4
            d = 8.0 + 3.0 * k
            q = (centre[0] + d * math.cos(a), centre[1] + d * math.sin(a))
            carre = [(q[0] - rayon, q[1] - rayon), (q[0] + rayon, q[1] - rayon), (q[0] + rayon, q[1] + rayon),
                     (q[0] - rayon, q[1] + rayon)]
            if any(_pres_des_routes(plan, [carre])):
                continue
            bx = F.Boite(q[0], q[1], 0.0, 2 * rayon, 2 * rayon, 6.0)
            if any(F.se_chevauchent(bx, o, 3.0) for o in boites):
                continue
            if any(P.dist(q, o) < 30.0 for o in poses):
                continue
            (pylone if objet == "pylone" else chateau_d_eau)(bat, plan, q)
            DERNIER.setdefault("reperes", []).append(("PYLONE_RADIO" if objet == "pylone" else "CHATEAU_D_EAU",
                                                      "RELAIS_RADIO" if objet == "pylone" else "POSTE_DE_GUET", q[0], q[1],
                                                      plan.relief.hauteur(q), 0.0,
                                                      "saboter le relais de la police (V1)" if objet == "pylone" else "point de vue"))
            boites.append(bx)
            poses.append(q)
            break
    return len(poses)


def entree_magasin(bat, coins, z_sol, z_haut, centre, rng, enseigne=None):
    """Avant-corps de couleur au milieu de la façade côté rue (25 à 35 m, 2 m devant, 3 m plus haut), entrée vitrée de 6 m de haut,
    marquise sombre de 4 m au-dessus de l'entrée. `enseigne` : numéro de T_Enseigne_ imposé (TM3h : les grandes surfaces
    braquables portent « HYPERMARCHÉ ») ; sinon tirée au hasard."""
    a, b = coins[0], coins[1]
    L = P.dist(a, b)
    if L < 20:
        return
    u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
    n = (-u[1], u[0])
    m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
    if n[0] * (centre[0] - m[0]) + n[1] * (centre[1] - m[1]) > 0:
        n = (-n[0], -n[1])                                  # n : vers la rue
    w = min(34.0, max(18.0, 0.4 * L)) / 2
    mat = f"VN_Accent_{rng.randrange(len(ACCENTS)) + 1}"
    p0 = (m[0] - u[0] * w, m[1] - u[1] * w)
    p1 = (m[0] + u[0] * w, m[1] + u[1] * w)
    q0 = (p0[0] + n[0] * 2.0, p0[1] + n[1] * 2.0)
    q1 = (p1[0] + n[0] * 2.0, p1[1] + n[1] * 2.0)
    zt = z_haut + 3.0
    _boite(bat, [p0, p1, q1, q0], z_sol, zt, mat)
    # bardage de couleur : un bandeau de 2,5 m tout le long du haut de la façade avant (juges : « hypermarché à bardage rouge »)
    a2 = (a[0] + n[0] * 0.25, a[1] + n[1] * 0.25)
    b2 = (b[0] + n[0] * 0.25, b[1] + n[1] * 0.25)
    _boite(bat, [a, b, b2, a2], z_haut - 2.5, z_haut, mat)
    # entrée vitrée (texture) sur la face avant, de 0 à 6 m, au milieu de l'avant-corps (14 m)
    e0 = (q0[0] + u[0] * (w - 7.0) + n[0] * 0.03, q0[1] + u[1] * (w - 7.0) + n[1] * 0.03)
    e1 = (q0[0] + u[0] * (w + 7.0) + n[0] * 0.03, q0[1] + u[1] * (w + 7.0) + n[1] * 0.03)
    bat.mur(e0, e1, z_sol, z_sol + 6.0, "T_Magasin_Entree", (1.0, 1.0, 1.0), centre, v0=0.0)
    # marquise : dalle de 0,4 m à 4,5 m, 4 m devant l'avant-corps
    r0 = (q0[0] + u[0] * (w - 9.0), q0[1] + u[1] * (w - 9.0))
    r1 = (q0[0] + u[0] * (w + 9.0), q0[1] + u[1] * (w + 9.0))
    s0 = (r0[0] + n[0] * 4.0, r0[1] + n[1] * 4.0)
    s1 = (r1[0] + n[0] * 4.0, r1[1] + n[1] * 4.0)
    _boite(bat, [r0, r1, s1, s0], z_sol + 4.5, z_sol + 4.9, "VN_Marquise")
    # enseigne inventée sur l'avant-corps, au-dessus de la marquise ; tour 18 (juges du tour 16 : « grande enseigne rouge
    # SUPERMARCHÉ » comme l'image du menu) : SUPERMARCHÉ une fois sur deux, 1,5 fois plus haute, sur un caisson sombre
    # qui dépasse de 1,2 m le haut de l'avant-corps
    k = 0 if rng.random() < 0.5 else 1 + rng.randrange(3)   # les 4 premières : grandes surfaces
    if enseigne is not None:
        k = enseigne - 1
    _, le, he = TEX[f"T_Enseigne_{k + 1}"]
    h_ens = 3.6 if k in (0, ENSEIGNE_HYPERMARCHE - 1) else 2.4
    le = min(le * h_ens / he, 2 * w - 1.6)
    c1 = (q0[0] + u[0] * (w - le / 2) + n[0] * 0.12, q0[1] + u[1] * (w - le / 2) + n[1] * 0.12)    # (à l'endroit : juges)
    c0 = (q0[0] + u[0] * (w + le / 2) + n[0] * 0.12, q0[1] + u[1] * (w + le / 2) + n[1] * 0.12)
    zs = zt + 1.2 - h_ens if k in (0, ENSEIGNE_HYPERMARCHE - 1) else min(zt - 1.0, z_sol + 7.5)
    k0 = (q0[0] + u[0] * (w - le / 2 - 0.25), q0[1] + u[1] * (w - le / 2 - 0.25))
    k1 = (q0[0] + u[0] * (w + le / 2 + 0.25), q0[1] + u[1] * (w + le / 2 + 0.25))
    _boite(bat, [k0, k1, (k1[0] + n[0] * 0.1, k1[1] + n[1] * 0.1), (k0[0] + n[0] * 0.1, k0[1] + n[1] * 0.1)],
           zs - 0.2, zs + h_ens + 0.2, "VN_Caisson_Enseigne")
    bat.mur(c0, c1, zs, zs + h_ens, f"T_Enseigne_{k + 1}", (1.0, 1.0, 1.0), centre, v0=0.0, travees=1, etirer=True)


C.MATIERES.setdefault("VN_Caisson_Enseigne", ("#22262B", 0.5, 0.3))   # aussi derrière les enseignes des grandes surfaces
C.MATIERES.setdefault("VN_Croix_Verte", ("#1BA442", 0.4, 0.0))           # croix de pharmacie générique (aucune marque)


def _front(b):
    """La normale de la façade avant d'une boîte de lieu (vers sa route) : boite_lieu donne lacet = atan2(fx, -fy)."""
    l_ = math.radians(b.lacet)
    return (math.sin(l_), -math.cos(l_))


def enseigne_commerce(bat, plan, b, numero, zs=None, h_ens=0.8, saillie=0.14, cadre=0.12):
    """TM3h : l'enseigne d'un lieu (TABAC, CAFÉ, PHARMACIE…) en bandeau au-dessus de la vitrine, sur un caisson sombre, au milieu
    de la façade avant ; mêmes sens de lecture que l'enseigne POLICE (vérifiée)."""
    f = _front(b)
    a = (-f[1], f[0])
    if zs is None:
        zs = _hauteur_sol(plan, F._coins(b))[1] + 0.02 + PROFILS["CENTRE"]["rdc"] - 1.05
    _, le, he = TEX[f"T_Enseigne_{numero}"]
    le = min(le * h_ens / he, b.longueur - 2.0)
    c = (b.x + f[0] * (b.profondeur / 2 + saillie), b.y + f[1] * (b.profondeur / 2 + saillie))
    p0 = (c[0] + a[0] * (le / 2 + 0.15) - f[0] * 0.02, c[1] + a[1] * (le / 2 + 0.15) - f[1] * 0.02)
    p1 = (c[0] - a[0] * (le / 2 + 0.15) - f[0] * 0.02, c[1] - a[1] * (le / 2 + 0.15) - f[1] * 0.02)
    _boite(bat, [p0, p1, (p1[0] - f[0] * 0.12, p1[1] - f[1] * 0.12), (p0[0] - f[0] * 0.12, p0[1] - f[1] * 0.12)], zs - cadre,
           zs + h_ens + cadre, "VN_Caisson_Enseigne")
    debut = (c[0] + a[0] * le / 2, c[1] + a[1] * le / 2)
    fin = (c[0] - a[0] * le / 2, c[1] - a[1] * le / 2)
    bat.mur(debut, fin, zs, zs + h_ens, f"T_Enseigne_{numero}", (1.0, 1.0, 1.0), (c[0] - f[0] * 5.0, c[1] - f[1] * 5.0), v0=0.0,
            travees=1, etirer=True)


def croix_pharmacie(bat, plan, b):
    """TM3h : la croix verte générique de la pharmacie, en drapeau sur une potence, au bout de la façade avant, au premier étage."""
    f = _front(b)
    a = (-f[1], f[0])
    z = _hauteur_sol(plan, F._coins(b))[1] + 0.02 + PROFILS["CENTRE"]["rdc"] + 0.7
    base = (b.x + f[0] * b.profondeur / 2 + a[0] * (b.longueur / 2 - 0.8), b.y + f[1] * b.profondeur / 2 + a[1] * (b.longueur / 2 - 0.8))

    def rect(d0, d1, e):                                   # de d0 à d1 m devant la façade, e m d'épaisseur (le long de la façade)
        return [(base[0] + f[0] * d0 - a[0] * e, base[1] + f[1] * d0 - a[1] * e),
                (base[0] + f[0] * d1 - a[0] * e, base[1] + f[1] * d1 - a[1] * e),
                (base[0] + f[0] * d1 + a[0] * e, base[1] + f[1] * d1 + a[1] * e),
                (base[0] + f[0] * d0 + a[0] * e, base[1] + f[1] * d0 + a[1] * e)]
    _boite(bat, rect(0.0, 0.5, 0.03), z + 0.42, z + 0.48, "VN_Mat")             # potence
    _boite(bat, rect(0.75, 1.05, 0.07), z - 0.45, z + 0.45, "VN_Croix_Verte")    # branche debout
    _boite(bat, rect(0.45, 1.35, 0.07), z - 0.15, z + 0.15, "VN_Croix_Verte")    # branche couchée


def _rampe(bat, p0, p1, largeur, z0, z1, f_large, mat, ep=0.25):
    """Une rampe droite de p0 (à z0) à p1 (à z1), de `largeur` m (dans la direction f_large), épaisse de `ep` m : dessus, dessous,
    deux flancs, et deux murets de 0,9 m le long des bords (on n'en tombe pas)."""
    d = (f_large[0] * largeur / 2, f_large[1] * largeur / 2)
    a0, b0 = (p0[0] - d[0], p0[1] - d[1]), (p0[0] + d[0], p0[1] + d[1])
    a1, b1 = (p1[0] - d[0], p1[1] - d[1]), (p1[0] + d[0], p1[1] + d[1])
    cx, cy, cz = (p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (z0 + z1) / 2
    _quad(bat, [(a0[0], a0[1], z0), (b0[0], b0[1], z0), (b1[0], b1[1], z1), (a1[0], a1[1], z1)], mat, (cx, cy, cz + 100))
    _quad(bat, [(a0[0], a0[1], z0 - ep), (b0[0], b0[1], z0 - ep), (b1[0], b1[1], z1 - ep), (a1[0], a1[1], z1 - ep)], mat,
          (cx, cy, cz - 100))
    for (q0, q1), s in (((a0, a1), -1), ((b0, b1), 1)):
        ext = (cx + f_large[0] * s * 50, cy + f_large[1] * s * 50, cz)
        _quad(bat, [(q0[0], q0[1], z0 - ep), (q1[0], q1[1], z1 - ep), (q1[0], q1[1], z1 + 0.9), (q0[0], q0[1], z0 + 0.9)], mat, ext)
        e = (f_large[0] * 0.15 * -s, f_large[1] * 0.15 * -s)                  # le muret a 0,15 m d'épaisseur, vers dedans
        r0, r1 = (q0[0] + e[0], q0[1] + e[1]), (q1[0] + e[0], q1[1] + e[1])
        _quad(bat, [(r0[0], r0[1], z0), (r1[0], r1[1], z1), (r1[0], r1[1], z1 + 0.9), (r0[0], r0[1], z0 + 0.9)], mat,
              (cx - f_large[0] * s * 50, cy - f_large[1] * s * 50, cz))
        _quad(bat, [(q0[0], q0[1], z0 + 0.9), (q1[0], q1[1], z1 + 0.9), (r1[0], r1[1], z1 + 0.9), (r0[0], r0[1], z0 + 0.9)], mat,
              (cx, cy, cz + 100))


def parking_etages(bat, plan, b, rng):
    """07/11 (fiche TM3, « bâtiments utiles ») : parking à étages ouvert, où l'on monte en voiture : rez-de-chaussée et
    PARKING_NIVEAUX niveaux (le dernier sur le toit), planchers sur poteaux, garde-corps de 1 m, rampes de 28 m (11 %) alternées
    sur deux couloirs du fond, trémies au-dessus des rampes. Rend le sol du rez-de-chaussée."""
    f = _front(b)
    a = (-f[1], f[0])
    L, W = b.longueur, b.profondeur
    z0 = max(plan.relief.hauteur(q) for q in F._coins(b)) + S.H_TROTTOIR
    devant = (b.x + f[0] * W / 2, b.y + f[1] * W / 2)

    def pt(u, w):                                          # u le long de la façade, w de la façade vers le fond
        return (devant[0] + a[0] * u - f[0] * w, devant[1] + a[1] * u - f[1] * w)

    def rect(u0, u1, w0, w1):
        return [pt(u0, w0), pt(u1, w0), pt(u1, w1), pt(u0, w1)]
    couloirs = {0: (W - 5.0, W - 0.5), 1: (W - 10.0, W - 5.5)}       # A au fond, B devant lui
    ur = 14.0                                              # la rampe va de -ur à +ur (ou l'inverse)
    beton = "VN_Beton"
    for k in range(1, PARKING_NIVEAUX + 1):
        z = z0 + k * PARKING_NIVEAU_M
        w0, w1 = couloirs[(k - 1) % 2]                      # la trémie : au-dessus de la rampe qui arrive à ce niveau
        for morceau in (rect(-L / 2, L / 2, 0.0, w0), rect(-L / 2, L / 2, w1, W), rect(-L / 2, -ur, w0, w1),
                        rect(ur, L / 2, w0, w1)):
            _boite(bat, morceau, z - 0.3, z, beton)
        for u0, u1, w0_, w1_ in ((-L / 2, L / 2, 0.0, 0.2), (-L / 2, L / 2, W - 0.2, W), (-L / 2, -L / 2 + 0.2, 0.0, W),
                                 (L / 2 - 0.2, L / 2, 0.0, W)):
            _boite(bat, rect(u0, u1, w0_, w1_), z, z + (1.1 if k == PARKING_NIVEAUX else 1.0), beton)   # garde-corps
    for k in range(PARKING_NIVEAUX):                        # rampes : niveau k -> k + 1, sens alterné
        w0, w1 = couloirs[k % 2]
        s = 1 if k % 2 == 0 else -1
        p0, p1 = pt(-s * ur, (w0 + w1) / 2), pt(s * ur, (w0 + w1) / 2)
        _rampe(bat, p0, p1, w1 - w0, z0 + k * PARKING_NIVEAU_M, z0 + (k + 1) * PARKING_NIVEAU_M, (-f[0], -f[1]), beton)
    zt = z0 + PARKING_NIVEAUX * PARKING_NIVEAU_M - 0.3
    for u in (-L / 2 + 0.3, -L / 4, 0.0, L / 4, L / 2 - 0.3):
        for w in (0.3, (W - 10.0) / 2, W - 10.3):
            _boite(bat, rect(u - 0.25, u + 0.25, w - 0.25, w + 0.25), z0, zt, beton)                # poteaux
    DERNIER["reperes"].append((f"{DERNIER.get('_nom_lieu', 'PARKING')}_ENTREE", "PARKING", devant[0], devant[1], z0,
                               math.degrees(math.atan2(f[1], f[0])), "entrée du parking à étages (on y entre en voiture)"))
    return z0


def edicule_toit(bat, plan, b, hauteur, nom):
    """07/11 : le toit accessible d'une tour de bureaux : l'édicule de l'escalier (5 x 4 x 3,2 m) dans un angle du fond et sa
    porte, tournée vers le milieu du toit (repère {nom}_TOIT)."""
    f = _front(b)
    a = (-f[1], f[0])
    pr = PROFILS["AFFAIRES"]
    hauteur = plafond("AFFAIRES", hauteur)
    z_sol = _hauteur_sol(plan, F._coins(b))[1] + 0.02
    zt = z_sol + pr["rdc"] + max(0, int(round((hauteur - pr["rdc"]) / pr["etage"]))) * pr["etage"]
    c = (b.x - f[0] * (b.profondeur / 2 - 3.0) + a[0] * (b.longueur / 2 - 3.5),
         b.y - f[1] * (b.profondeur / 2 - 3.0) + a[1] * (b.longueur / 2 - 3.5))
    coins = [(c[0] + a[0] * du + f[0] * dv, c[1] + a[1] * du + f[1] * dv) for du, dv in ((-2.5, -2.0), (2.5, -2.0), (2.5, 2.0), (-2.5, 2.0))]
    _boite(bat, coins, zt, zt + 3.2, "VN_Beton")
    porte = (c[0] + f[0] * 2.05, c[1] + f[1] * 2.05)
    DERNIER["reperes"].append((f"{nom}_TOIT", "TOIT_ACCESSIBLE", porte[0], porte[1], zt, math.degrees(math.atan2(f[1], f[0])),
                               "porte de l'escalier sur le toit de la tour de bureaux"))
    return zt


def baraque_plage(bat, plan, b, rng):
    """TM3h : le snack de la plage (GD §2) : baraque de plain-pied sur le sable, baies vitrées, bandeau de couleur, auvent."""
    coins = F._coins(b)
    z = max(plan.relief.hauteur(q) for q in coins) + 0.05
    centre = (b.x, b.y)
    for i in range(4):
        bat.mur(coins[i], coins[(i + 1) % 4], z, z + 3.2, "T_Magasin_Entree", (1.0, 1.0, 1.0), centre, v0=0.0)
    _boite(bat, coins, z + 3.2, z + 3.8, f"VN_Accent_{rng.randrange(len(ACCENTS)) + 1}")
    bat.plan_horizontal(coins, z + 3.8, "T_Toit_Membrane", (1.0, 1.0, 1.0))
    f = _front(b)
    a0, a1 = coins[0], coins[1]                            # la façade avant (voir boite_lieu)
    _boite(bat, [a0, a1, (a1[0] + f[0] * 2.5, a1[1] + f[1] * 2.5), (a0[0] + f[0] * 2.5, a0[1] + f[1] * 2.5)], z + 2.8, z + 3.0,
           "VN_Marquise")
    return z


def enseigne_police(bat, plan, b, f):
    """Enseigne « POLICE » (bleu nuit, lettres blanches) debout sur l'acrotère de la façade avant du commissariat, sur un caisson
    sombre ; sens de lecture comme les enseignes de la station (vérifiées) : de R90(f) vers -R90(f), f vers la rue."""
    pr = PROFILS["COMMISSARIAT"]
    z_sol = _hauteur_sol(plan, F._coins(b))[1] + 0.02
    z_haut = z_sol + pr["rdc"] + max(1, int(round((b.hauteur - pr["rdc"]) / pr["etage"]))) * pr["etage"] + H_ACROTERE
    a = (-f[1], f[0])
    _, le, he = TEX["T_Enseigne_8"]
    le, he = min(le * 1.3, b.longueur - 2.0), he * 1.3
    c = (b.x + f[0] * (b.profondeur / 2 + 0.08), b.y + f[1] * (b.profondeur / 2 + 0.08))
    debut = (c[0] + a[0] * le / 2, c[1] + a[1] * le / 2)
    fin = (c[0] - a[0] * le / 2, c[1] - a[1] * le / 2)
    zs = z_haut + 0.15
    p0 = (c[0] + a[0] * (le / 2 + 0.1) - f[0] * 0.03, c[1] + a[1] * (le / 2 + 0.1) - f[1] * 0.03)
    p1 = (c[0] - a[0] * (le / 2 + 0.1) - f[0] * 0.03, c[1] - a[1] * (le / 2 + 0.1) - f[1] * 0.03)
    _boite(bat, [p0, p1, (p1[0] - f[0] * 0.3, p1[1] - f[1] * 0.3), (p0[0] - f[0] * 0.3, p0[1] - f[1] * 0.3)], z_haut - 0.2,
           zs + he + 0.1, "VN_Caisson_Enseigne")
    bat.mur(debut, fin, zs, zs + he, "T_Enseigne_8", (1.0, 1.0, 1.0), (c[0] - f[0] * 5.0, c[1] - f[1] * 5.0), v0=0.0, travees=1, etirer=True)


def _acces(plan, boite, boites):
    """L'accès goudronné le plus court, de 9 m de large, du centre de `boite` à une rue carrossable (ruelles exceptées), qui ne touche
    aucun immeuble : une formes.Boite, ou None."""
    essais = []
    for t in plan.troncons:
        if t.niveau != "SOL" or t.type.nom == "RUELLE":
            continue
        for p, q in zip(t.points, t.points[1:]):
            d, l = P.dist(p, (boite.x, boite.y)), P.dist(p, q) or 1.0
            if d < 90.0:
                biais = abs((q[0] - p[0]) * (p[0] - boite.x) + (q[1] - p[1]) * (p[1] - boite.y)) / (l * (d or 1.0))
                if biais < 0.35:                            # d'équerre sur la rue : un accès de biais mordrait sur la chaussée
                    essais.append((d - t.type.chaussee / 2 - 4.5 * biais - 0.15, d, p))
    for d, axe, p in sorted(essais):
        ux, uy = (p[0] - boite.x) / axe, (p[1] - boite.y) / axe
        a = F.Boite(boite.x + ux * d / 2, boite.y + uy * d / 2, math.degrees(math.atan2(uy, ux)), d, 9.0, 0.1)
        if not any(F.se_chevauchent(a, o, 0.5) for o in boites if o != boite):
            return a
    return None


def sur_acces(x, y, marge=1.2):
    """Vrai si le point est sur l'accès ou l'esplanade d'une station, d'un restaurant ou d'une concession (rien n'y est planté ni posé)."""
    for b in DERNIER.get("acces", []):
        c, s = math.cos(math.radians(b.lacet)), math.sin(math.radians(b.lacet))
        if abs((x - b.x) * c + (y - b.y) * s) < b.longueur / 2 + marge and abs(-(x - b.x) * s + (y - b.y) * c) < b.profondeur / 2 + marge:
            return True
    return False


def esplanade(bat, plan, boite, acces):
    """25/12 : le sol goudronné d'une station, d'un restaurant ou d'une concession, et son accès jusqu'à la rue : dans un quartier de
    pelouses, ils étaient posés sur l'herbe."""
    z = max(plan.relief.hauteur(q) for q in F._coins(boite)) + S.H_TROTTOIR
    _boite(bat, F._coins(boite, 3.0), z - 0.4, z + 0.02, "VN_Asphalte")
    _boite(bat, F._coins(acces), z - 0.4, z + 0.015, "VN_Asphalte")
    DERNIER.setdefault("acces", []).extend([boite._replace(longueur=boite.longueur + 6.0, profondeur=boite.profondeur + 6.0), acces])


def place_libre(plan, poly, boites, lacet, longueur, largeur, rng, marge=4.0, pres_rue=False):
    """Une boîte libre (formes.Boite) de longueur x largeur dans l'îlot, loin des bâtiments et des routes, ou None."""
    pts = [tuple(p) for p in poly]
    xs, ys = [p[0] for p in pts], [p[1] for p in pts]
    essais = [(min(xs) + (max(xs) - min(xs)) * (i + 0.5) / 14, min(ys) + (max(ys) - min(ys)) * (j + 0.5) / 14)
              for i in range(14) for j in range(14)]
    rng.shuffle(essais)
    bonnes = []
    for c in essais:
        boite = F.Boite(c[0], c[1], lacet, longueur, largeur, 6.0)
        if not all(P.dans_polygone(q, pts) for q in F._coins(boite, 3.0)):
            continue
        if any(F.se_chevauchent(boite, o, marge) for o in boites):
            continue
        if any(_pres_des_routes(plan, [F._coins(boite, 2.0)])):
            continue
        if not pres_rue:
            return boite
        a = _acces(plan, boite, boites)
        if a is not None:
            bonnes.append((a.longueur, len(bonnes), boite))
    return min(bonnes)[2] if bonnes else None


def station_service(bat, plan, boite, rng):
    """Auvent de 26 x 14 m sur 4 poteaux à 5,2 m, deux îlots de pompes, petite boutique, totem de prix."""
    cl, sl = math.cos(math.radians(boite.lacet)), math.sin(math.radians(boite.lacet))

    def mp(dx, dy):
        return (boite.x + cl * dx - sl * dy, boite.y + sl * dx + cl * dy)

    z = max(plan.relief.hauteur(q) for q in F._coins(boite)) + S.H_TROTTOIR
    mat = f"VN_Accent_{rng.randrange(len(ACCENTS)) + 1}"
    _boite(bat, [mp(-13, -7), mp(13, -7), mp(13, 7), mp(-13, 7)], z + 5.2, z + 6.2, "VN_Equipement_Toit")
    _boite(bat, [mp(-13, -7), mp(13, -7), mp(13, -6.6), mp(-13, -6.6)], z + 5.2, z + 6.2, mat)
    _boite(bat, [mp(-13, 6.6), mp(13, 6.6), mp(13, 7), mp(-13, 7)], z + 5.2, z + 6.2, mat)
    for dx in (-8, 8):
        for dy in (-3, 3):
            q = mp(dx, dy)
            _boite(bat, [(q[0] - 0.25, q[1] - 0.25), (q[0] + 0.25, q[1] - 0.25), (q[0] + 0.25, q[1] + 0.25),
                         (q[0] - 0.25, q[1] + 0.25)], z, z + 5.2, "VN_Equipement_Toit")
        for dy in (-3, 3):
            _boite(bat, [mp(dx - 2.5, dy - 0.6), mp(dx + 2.5, dy - 0.6), mp(dx + 2.5, dy + 0.6), mp(dx - 2.5, dy + 0.6)],
                   z, z + 0.25, "VN_Beton")
            for px in (-1.2, 1.2):
                _boite(bat, [mp(dx + px - 0.35, dy - 0.3), mp(dx + px + 0.35, dy - 0.3), mp(dx + px + 0.35, dy + 0.3),
                             mp(dx + px - 0.35, dy + 0.3)], z + 0.25, z + 2.0, mat)
    # boutique et enseigne
    _boite(bat, [mp(15, -6), mp(27, -6), mp(27, 6), mp(15, 6)], z, z + 4.2, "VN_Equipement_Toit")
    bat.mur(mp(15, 6.02), mp(15, -6.02), z, z + 3.0, "T_Magasin_Entree", (1.0, 1.0, 1.0), mp(30, 0), v0=0.0, travees=2)
    bat.mur(mp(-13.05, -4.0), mp(-13.05, 4.0), z + 5.25, z + 6.15, "T_Enseigne_5", (1.0, 1.0, 1.0), mp(10, 0), v0=0.0, travees=1, etirer=True)
    # totem
    q = mp(-17, 9)
    _boite(bat, [(q[0] - 0.8, q[1] - 0.3), (q[0] + 0.8, q[1] - 0.3), (q[0] + 0.8, q[1] + 0.3), (q[0] - 0.8, q[1] + 0.3)],
           z, z + 7.0, mat)


def restaurant_rapide(bat, plan, boite, rng):
    """Restaurant rapide 20 x 13 m : bas, grandes baies, bandeau de couleur, enseigne, auvent du service au volant."""
    cl, sl = math.cos(math.radians(boite.lacet)), math.sin(math.radians(boite.lacet))

    def mp(dx, dy):
        return (boite.x + cl * dx - sl * dy, boite.y + sl * dx + cl * dy)

    z = max(plan.relief.hauteur(q) for q in F._coins(boite)) + S.H_TROTTOIR
    mat = f"VN_Accent_{rng.randrange(len(ACCENTS)) + 1}"
    coins = [mp(-10, -6.5), mp(10, -6.5), mp(10, 6.5), mp(-10, 6.5)]
    centre = (boite.x, boite.y)
    for i in range(4):
        bat.mur(coins[i], coins[(i + 1) % 4], z, z + 3.6, "T_Magasin_Entree", (1.0, 1.0, 1.0), centre, v0=0.0)
    _boite(bat, coins, z + 3.6, z + 5.2, mat)
    bat.plan_horizontal(coins, z + 5.2, "T_Toit_Membrane", (1.0, 1.0, 1.0))
    bat.mur(mp(6, -6.6), mp(-6, -6.6), z + 3.75, z + 5.05, "T_Enseigne_6", (1.0, 1.0, 1.0), centre, v0=0.0, travees=1, etirer=True)
    _boite(bat, [mp(10, -3), mp(15, -3), mp(15, 3), mp(10, 3)], z + 3.0, z + 3.3, "VN_Marquise")


def concession(bat, plan, boite, rng):
    """Concession automobile 34 x 18 m : grand volume vitré, bandeau de couleur, enseigne, mâts à drapeaux devant."""
    cl, sl = math.cos(math.radians(boite.lacet)), math.sin(math.radians(boite.lacet))

    def mp(dx, dy):
        return (boite.x + cl * dx - sl * dy, boite.y + sl * dx + cl * dy)

    z = max(plan.relief.hauteur(q) for q in F._coins(boite)) + S.H_TROTTOIR
    mat = f"VN_Accent_{rng.randrange(len(ACCENTS)) + 1}"
    coins = [mp(-17, -9), mp(17, -9), mp(17, 9), mp(-17, 9)]
    centre = (boite.x, boite.y)
    for i in range(4):
        bat.mur(coins[i], coins[(i + 1) % 4], z, z + 7.6, "T_Tour", (1.0, 1.0, 1.0), centre)
    _boite(bat, coins, z + 7.6, z + 9.0, mat)
    bat.plan_horizontal(coins, z + 9.0, "T_Toit_Membrane", (1.0, 1.0, 1.0))
    bat.mur(mp(9, -9.1), mp(-9, -9.1), z + 7.7, z + 8.9, "T_Enseigne_7", (1.0, 1.0, 1.0), centre, v0=0.0, travees=1, etirer=True)
    for k in range(6):
        q = mp(-15 + k * 6, -14)
        _boite(bat, [(q[0] - 0.08, q[1] - 0.08), (q[0] + 0.08, q[1] - 0.08), (q[0] + 0.08, q[1] + 0.08),
                     (q[0] - 0.08, q[1] + 0.08)], z, z + 8.0, "VN_Peinture")
        d0 = mp(-15 + k * 6 + 0.1, -14)
        d1 = mp(-15 + k * 6 + 0.1, -12.6)
        _deux_faces(bat, [(d0[0], d0[1], z + 5.0), (d1[0], d1[1], z + 5.0), (d1[0], d1[1], z + 7.9), (d0[0], d0[1], z + 7.9)],
                    f"VN_Accent_{(k % len(ACCENTS)) + 1}", (1.0, 1.0, 1.0))


def city_stade(bat, plan, poly, boites, rng):
    """Terrain de sport grillagé de 36 x 20 m dans un îlot de la cité, loin des immeubles : gazon synthétique et lignes, buts,
    poteaux et lisses du grillage, mur de béton à graffitis sur un long côté. Rend sa boîte (pour les arbres), ou None."""
    pts = [tuple(p) for p in poly]
    a, b = max(zip(pts, pts[1:] + pts[:1]), key=lambda s: P.dist(s[0], s[1]))
    lacet = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
    xs, ys = [p[0] for p in pts], [p[1] for p in pts]
    essais = []
    for i in range(14):
        for j in range(14):
            essais.append((min(xs) + (max(xs) - min(xs)) * (i + 0.5) / 14, min(ys) + (max(ys) - min(ys)) * (j + 0.5) / 14))
    rng.shuffle(essais)
    for c in essais:
        boite = F.Boite(c[0], c[1], lacet, 36.0, 20.0, 4.0)
        if not all(P.dans_polygone(q, pts) and P.distance_polygone(q, pts) == 0 for q in F._coins(boite, 3.0)):
            continue
        if any(F.se_chevauchent(boite, o, 4.0) for o in boites):
            continue
        if any(_pres_des_routes(plan, [F._coins(boite, 2.0)])):
            continue
        coins = F._coins(boite)
        z = max(plan.relief.hauteur(q) for q in coins) + S.H_TROTTOIR + 0.03
        _quad(bat, [(q[0], q[1], z) for q in coins], "VN_Gazon_Synthetique", (c[0], c[1], z + 100))
        cl, sl = math.cos(math.radians(lacet)), math.sin(math.radians(lacet))

        def mp(dx, dy):
            return (c[0] + cl * dx - sl * dy, c[1] + sl * dx + cl * dy)

        for x0, y0, x1, y1 in ((-17, -9, 17, -8.9), (-17, 8.9, 17, 9), (-17, -9, -16.9, 9), (16.9, -9, 17, 9), (-0.05, -9, 0.05, 9)):
            _quad(bat, [(*mp(x0, y0), z + 0.01), (*mp(x1, y0), z + 0.01), (*mp(x1, y1), z + 0.01), (*mp(x0, y1), z + 0.01)],
                  "VN_Peinture", (c[0], c[1], z + 100))
        for sx in (-17.5, 17.5):                            # buts : deux poteaux et la barre
            for sy in (-1.5, 1.5):
                q = mp(sx, sy)
                _boite(bat, [(q[0] - 0.06, q[1] - 0.06), (q[0] + 0.06, q[1] - 0.06), (q[0] + 0.06, q[1] + 0.06),
                             (q[0] - 0.06, q[1] + 0.06)], z, z + 2.0, "VN_Peinture")
            g, d = mp(sx, -1.5), mp(sx, 1.5)
            _boite(bat, [(g[0] - 0.06, g[1] - 0.06), (d[0] + 0.06, d[1] - 0.06), (d[0] + 0.06, d[1] + 0.06),
                         (g[0] - 0.06, g[1] + 0.06)], z + 1.94, z + 2.06, "VN_Peinture")
        tour = [(-18, -10), (18, -10), (18, 10), (-18, 10)]
        for i in range(4):
            (x0, y0), (x1, y1) = tour[i], tour[(i + 1) % 4]
            L = math.hypot(x1 - x0, y1 - y0)
            n = max(1, int(L // 3))
            for k in range(n + 1):
                q = mp(x0 + (x1 - x0) * k / n, y0 + (y1 - y0) * k / n)
                _boite(bat, [(q[0] - 0.05, q[1] - 0.05), (q[0] + 0.05, q[1] - 0.05), (q[0] + 0.05, q[1] + 0.05),
                             (q[0] - 0.05, q[1] + 0.05)], z, z + 4.0, "VN_Grillage")
            for zz in (z + 0.15, z + 2.0, z + 3.95):
                p0, p1 = mp(x0, y0), mp(x1, y1)
                ux, uy = (p1[0] - p0[0]) / L, (p1[1] - p0[1]) / L
                _boite(bat, [(p0[0] - uy * 0.03, p0[1] + ux * 0.03), (p1[0] - uy * 0.03, p1[1] + ux * 0.03),
                             (p1[0] + uy * 0.03, p1[1] - ux * 0.03), (p0[0] + uy * 0.03, p0[1] - ux * 0.03)], zz - 0.03, zz + 0.03,
                       "VN_Grillage")
        # mur à graffitis le long d'un grand côté, à 1,5 m du grillage
        g0, g1 = mp(-18, -11.5), mp(18, -11.5)
        k = rng.randrange(4)
        bat.mur(g0, g1, z - 0.1, z + 2.0, f"T_Graffiti_{k + 1}", (1.0, 1.0, 1.0), mp(0, 10), v0=0.0)
        bat.mur(g1, g0, z - 0.1, z + 2.0, f"T_Graffiti_{(k + 1) % 4 + 1}", (1.0, 1.0, 1.0), mp(0, -30), v0=0.0)
        return boite
    return None


# ---------------------------------------------------------------- le port

_AXES = {}


def _grands_axes(plan):
    """Segments des boulevards et avenues, avec la distance en deçà de laquelle on ne pose pas de conteneurs (demi-chaussée + 25 m)."""
    if id(plan) not in _AXES:
        _AXES[id(plan)] = [(a, b, t.type.chaussee / 2 + 25.0) for t in plan.troncons if t.type.nom in ("BOULEVARD", "AVENUE")
                           for a, b in zip(t.points, t.points[1:])]
    return _AXES[id(plan)]


def _pack_fab(nom):
    """S9 : vrai si Packs.csv donne un FBX fourni présent sur ce PC pour `nom` (ex. VN_Pack_Conteneur_1)."""
    import packs as PK
    v = PK.lire().get(nom)
    return bool(v) and all(PK.fourni(x["fab_fbx"]) for x in v if x["fab_fbx"])


def conteneurs(bat, plan, poly, boites, rng):
    # S9 decor-ville (11/11) : le conteneur 20 pieds fourni (Fab) à la place des boîtes : deux 20 pieds par emplacement de 12,2 m,
    # posés en instances solides par Unreal (packs.csv -> VN_Pack_Conteneur_<couleur>) ; même tirage que les boîtes (rien ne bouge)
    fab = _pack_fab("VN_Pack_Conteneur_1")
    xs, ys = [p[0] for p in poly], [p[1] for p in poly]
    nb = 0
    lacet = math.radians(boites[0].lacet) if boites else 0.0
    ux, uy = math.cos(lacet), math.sin(lacet)
    vx, vy = -uy, ux
    cx, cy = sum(xs) / len(xs), sum(ys) / len(ys)
    us = [(p[0] - cx) * ux + (p[1] - cy) * uy for p in poly]
    vs = [(p[0] - cx) * vx + (p[1] - cy) * vy for p in poly]
    for a in range(int(min(us) // 13.5), int(max(us) // 13.5) + 1):
        for b in range(int(min(vs) // 3.2) - 3, int(max(vs) // 3.2) + 1):
            x = cx + ux * a * 13.5 + vx * b * 3.2 + (vx * 8 if (b // 5) % 2 else 0)
            y = cy + uy * a * 13.5 + vy * b * 3.2 + (vy * 8 if (b // 5) % 2 else 0)
            if (b % 5) == 4:
                continue                                    # allées entre les rangées
            boite = F.Boite(x, y, math.degrees(lacet), 12.2, 2.44, 2.6)
            coins = F._coins(boite, 3.0)
            if not all(min(xs) < c[0] < max(xs) and min(ys) < c[1] < max(ys) for c in coins):
                continue
            if not all(P.dans_polygone(c, poly) for c in coins):
                continue
            if any(F.se_chevauchent(boite, o, 6.0) for o in boites):
                continue
            if any(P.distance_segment((x, y), sa, sb)[0] < d_ for sa, sb, d_ in _grands_axes(plan)):
                continue                                    # cours fermées, en retrait des grands axes (juges : photo 19)
            if rng.random() < 0.25:
                continue
            etages = rng.choice((1, 1, 2, 2, 3))
            z0 = plan.relief.hauteur((x, y)) + S.H_TROTTOIR
            for k in range(etages):
                if fab:
                    i = rng.randrange(len(CONTENEURS))          # un seul tirage par étage, comme rng.choice(CONTENEURS)
                    for s_, j in ((-1, i), (1, (i + 3 + a + b + k) % len(CONTENEURS))):
                        DERNIER.setdefault("packs", []).append((f"CONTENEUR_{j + 1}", x + ux * s_ * 3.05, y + uy * s_ * 3.05,
                                                                z0 + k * 2.6, math.degrees(lacet), 1.0))
                    continue
                c = _lin(rng.choice(CONTENEURS))
                cs = F._coins(boite)
                for i in range(4):
                    bat.mur(cs[i], cs[(i + 1) % 4], z0 + k * 2.6, z0 + (k + 1) * 2.6, "T_Bardage", c, (x, y))
                bat.plan_horizontal(cs, z0 + (k + 1) * 2.6, "T_Bardage", c)
            nb += 1
    return nb


def grue(bat, plan, p, vers_mer):
    """Une grue de quai (portique) : 4 pieds, poutres, flèche au-dessus de l'eau."""
    ux, uy = vers_mer
    vx, vy = -uy, ux
    z0 = plan.relief.hauteur(p) + S.H_TROTTOIR
    bleu, blanc = _lin("#B8402A"), _lin("#C9542E")            # portiques rouge-orangé (image d'ambiance 1)

    def poutre(a, b, za, zb, ep, coul):
        # une poutre carrée de a (za) à b (zb)
        dx, dy, dz = b[0] - a[0], b[1] - a[1], zb - za
        n = math.sqrt(dx * dx + dy * dy + dz * dz) or 1
        if abs(dz) / n > 0.9:            # verticale
            boite = F.Boite(a[0], a[1], 0.0, ep, ep, 0)
            cs = F._coins(boite)
            for i in range(4):
                bat.mur(cs[i], cs[(i + 1) % 4], za, zb, "T_Pignon", coul, a)
            bat.plan_horizontal(cs, zb, "T_Pignon", coul)
        else:
            m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
            boite = F.Boite(m[0], m[1], math.degrees(math.atan2(dy, dx)), math.hypot(dx, dy), ep, 0)
            cs = F._coins(boite)
            for i in range(4):
                bat.mur(cs[i], cs[(i + 1) % 4], za - ep / 2, za + ep / 2, "T_Pignon", coul, m)
            bat.plan_horizontal(cs, za + ep / 2, "T_Pignon", coul)
            bat.plan_horizontal(cs, za - ep / 2, "T_Pignon", coul, haut=False)

    pieds = []
    for a in (-8, 8):
        for b in (-9, 9):
            pieds.append((p[0] + ux * a + vx * b, p[1] + uy * a + vy * b))
    for q in pieds:
        poutre(q, q, z0, z0 + 42, 1.6, bleu)
    for b in (-9, 9):
        a1 = (p[0] - ux * 30 + vx * b, p[1] - uy * 30 + vy * b)
        a2 = (p[0] + ux * 55 + vx * b, p[1] + uy * 55 + vy * b)
        poutre(a1, a2, z0 + 43, z0 + 43, 2.0, blanc)
    for a in (-8, 8):
        poutre((p[0] + ux * a - vx * 9, p[1] + uy * a - vy * 9), (p[0] + ux * a + vx * 9, p[1] + uy * a + vy * 9), z0 + 41, z0 + 41,
               1.4, bleu)
    cab = F.Boite(p[0] - ux * 22, p[1] - uy * 22, math.degrees(math.atan2(uy, ux)), 12, 16, 0)
    cs = F._coins(cab)
    for i in range(4):
        bat.mur(cs[i], cs[(i + 1) % 4], z0 + 44, z0 + 50, "T_Bardage", blanc, (cab.x, cab.y))
    bat.plan_horizontal(cs, z0 + 50, "T_Bardage", blanc)


# ---------------------------------------------------------------- tout

def lire_lieux():
    with open(os.path.join(P.DATA, "Lieux_VilleNeuve.csv"), newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def boite_lieu(l):
    lacet = math.radians(float(l["lacet_deg"]))
    fx, fy = math.cos(lacet), math.sin(lacet)               # le lieu regarde sa route
    facade = math.degrees(math.atan2(fx, -fy))
    return F.Boite(float(l["x_m"]), float(l["y_m"]), facade, float(l["longueur_m"]), float(l["largeur_m"]), 0)


# perspectives gardées libres (aucun bâtiment) : (départ, point visé, longueur m, demi-largeur m). Le boulevard du bord de mer
# finissait sur un hangar blanc de la zone d'activités (juges du tour 13 : « ouvrir le fond de rue ») : on voit les collines.
PERSPECTIVES = [((-454.0, -559.2), (-384.6, -657.1), 520.0, 32.0)]


def dans_une_perspective(b):
    for (x0, y0), (x1, y1), longueur, demi in PERSPECTIVES:
        d = math.hypot(x1 - x0, y1 - y0)
        ux, uy = (x1 - x0) / d, (y1 - y0) / d
        for (x, y) in F._coins(b) + [(b.x, b.y)]:
            t = (x - x0) * ux + (y - y0) * uy
            if 120.0 < t < longueur and abs(-(x - x0) * uy + (y - y0) * ux) < demi + t * 0.06:
                return True
    return False


def hors_chaussee(b, loc, marge=0.4):
    """L'immeuble, réduit autour de son centre jusqu'à ne plus toucher la chaussée (ses angles dépassent de `marge` m) ; None s'il
    faudrait lui ôter plus d'un tiers."""
    for k in (1.0, 0.92, 0.84, 0.76, 0.68):
        c = F._coins(b._replace(longueur=b.longueur * k + 2 * marge, profondeur=b.profondeur * k + 2 * marge))
        bord = [(p[0] + (q[0] - p[0]) * i / 24, p[1] + (q[1] - p[1]) * i / 24) for p, q in zip(c, c[1:] + c[:1]) for i in range(24)]
        if not any(loc.sur_chaussee(p) for p in bord):
            return b._replace(longueur=b.longueur * k, profondeur=b.profondeur * k)
    return None


def coins_hors_chaussee(coins, loc):
    """Pareil pour un immeuble d'îlot fermé (quatre coins libres) : le kit de façades le rend par le rectangle de noter_batiment()."""
    gx, gy = sum(p[0] for p in coins) / len(coins), sum(p[1] for p in coins) / len(coins)
    for k in (1.0, 0.94, 0.88, 0.82, 0.76, 0.7):
        c = [(gx + (p[0] - gx) * k, gy + (p[1] - gy) * k) for p in coins]
        a, b = c[0], c[1]
        L = P.dist(a, b) or 1.0
        u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
        m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        prof = max(abs(-(q[0] - m[0]) * u[1] + (q[1] - m[1]) * u[0]) for q in c)
        rect = F.Boite(gx, gy, math.degrees(math.atan2(u[1], u[0])), L, prof, 6.0)
        if hors_chaussee(rect, loc, 0.35) == rect:
            return c
    return None


# ---------------------------------------------------------------- DA2 secteur 1 : les immeubles modernes des Halles (28/12)
def secteur_moderne(bat, plan, gardes, rng):
    """Les immeubles d'un îlot des Halles (gardes : les parcelles d'îlot retenues). Ici : le soubassement, le noyau plein, les
    toits, les vitrines cassables et la ligne du CSV ; les façades sont des pièces du kit (moderne.pieces -> moderne.json)."""
    blanc = (1.0, 1.0, 1.0)

    def mur_droit(poly, i, z0, z1, couleur):
        A, B = poly[i], poly[(i + 1) % len(poly)]
        nx, ny = M.normale(poly, i)
        L = P.dist(A, B)
        if L < 0.05 or z1 - z0 < 0.02:
            return
        vers = ((A[0] + B[0]) / 2 + nx * 10, (A[1] + B[1]) / 2 + ny * 10, (z0 + z1) / 2)
        uv = [(0.0, z0 / 4), (L / 4, z0 / 4), (L / 4, z1 / 4), (0.0, z1 / 4)]
        bat.face([(A[0], A[1], z0), (B[0], B[1], z0), (B[0], B[1], z1), (A[0], A[1], z1)], _mat("T_Pignon"), uv, couleur, vers)

    def dalle(poly, z, tex, couleur, haut=True):
        sens = M.aire_signee(list(poly))
        n = len(poly)
        for k in range(n):                                  # commencer par un coin saillant (polygones en L)
            a, b, c = poly[k], poly[(k + 1) % n], poly[(k + 2) % n]
            if ((b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0])) * sens > 0:
                pts = list(poly[k:]) + list(poly[:k])
                bat.plan_horizontal(pts, z, tex, couleur, haut=haut)
                return

    liste = M.ilot(gardes, rng)
    for parcelle, v in liste:
        emprise = parcelle["poly"]
        DERNIER["moderne_emprises"].append([[round(x, 2), round(y, 2)] for x, y in emprise])
        z_min, z_max = _hauteur_sol(plan, emprise)
        z_sol = z_max + 0.02
        base = v["etages"][0][0]
        for i in range(len(base)):
            mur_droit(base, i, z_min - ENFONCE_M, z_sol + 0.02, _lin("#8D867D"))
        for poly, _, e0, e1 in v["etages"]:
            z0 = z_sol + M.RDC + e0 * M.ETAGE
            z1 = z_sol + M.RDC + e1 * M.ETAGE
            noyau = M.retrait(poly, [M.NOYAU_M] * len(poly)) or list(poly)
            for i in range(len(noyau)):
                mur_droit(noyau, i, z0 - 0.05, z1, _lin("#3A3C40"))
            if e0 == 0:
                dalle(noyau, z_sol + M.RDC - 0.05, "T_Pignon", _lin("#3A3C40"), haut=False)
            dalle(poly, z1, "T_Toit_Membrane", blanc)
        inst, vitres = M.pieces(v, z_sol, rng, [q["poly"] for q, _ in liste if q is not parcelle])
        DERNIER["moderne"] += inst
        for x, y, z, nx, ny, la, ha in vitres:
            DERNIER["vitres"].append((x, y, z, nx, ny, la, ha, "VITRE_VITRINE"))
        noter_batiment(plan, emprise, M.hauteur(v), "CENTRE", "MODERNE", usage="LOGEMENT", rdc="BOUTIQUE",
                       niveaux=v["niveaux"] + 1)


def ecrire_moderne(chemin):
    import json
    with open(chemin, "w", encoding="utf-8") as f:
        json.dump(DERNIER.get("moderne", []), f, ensure_ascii=False)
    with open(chemin.replace(".json", "_emprises.json"), "w", encoding="utf-8") as f:
        json.dump(DERNIER.get("moderne_emprises", []), f)
    return len(DERNIER.get("moderne", []))


def construire(plan, ilots, r):
    _textures()
    sol_vu = S.Localisateur(r)
    DERNIER["climatiseurs"] = []
    DERNIER["batiments"] = []                               # Batiments_VilleNeuve.csv (07/11)
    DERNIER["vitres"] = []                                  # Vitres.csv (07/11, casse)
    DERNIER["moderne"] = []                                 # moderne.json (DA2 : pièces des immeubles modernes)
    DERNIER["moderne_emprises"] = []                        # moderne_emprises.json (leurs contours)
    DERNIER["_lieu"] = False
    DERNIER["reperes"] = []                                 # (Name, type, x, y, z, lacet, notes) : Reperes_VilleNeuve.csv
    DERNIER["acces"] = []                                   # 25/12 : sur_acces()
    DERNIER["packs"] = []                                   # S9 : conteneurs et bittes fournis (Fab) : packs.csv, instances Unreal
    m = S.Morceau()
    bat = Batisseur(m)
    mh = S.Morceau()                                         # DA2 : les Halles à part (remplaçables seules dans Unreal)
    bat_halles = Batisseur(mh)
    quartiers = {q["Name"]: q for q in plan.quartiers}
    lieux = lire_lieux()
    boites_lieux = [(l, boite_lieu(l)) for l in lieux]
    DERNIER["cour_places"], DERNIER["acces_cour"] = [], []
    for l, b in list(boites_lieux):                         # T08c E8 : la cour du commissariat et son accès, réservés comme un lieu
        if l["type"] == "COMMISSARIAT":
            cour, acces = cour_commissariat(l, b)
            boites_lieux.append(({"type": "COUR_COMMISSARIAT", "Name": l["Name"] + "_COUR", "lacet_deg": l["lacet_deg"]}, cour))
            boites_lieux.append(({"type": "ACCES_COUR", "Name": l["Name"] + "_ACCES", "lacet_deg": l["lacet_deg"]}, acces))
            DERNIER["acces_cour"].append(acces)
    place = place_eglise(plan, boites_lieux, random.Random(1789))
    if place is not None:                                   # réservée comme un lieu : les maisons qui la chevauchent sont retirées
        boites_lieux.append(({"type": "EGLISE", "Name": "EGLISE", "lacet_deg": 0.0}, place))
        # TM3h (07/11) : la place du village, repère du distributeur sur pied de la place (T06d D2)
        DERNIER["reperes"].append(("PLACE_EGLISE", "PLACE", place.x, place.y, plan.relief.hauteur((place.x, place.y)), place.lacet,
                                   "place de l'église du village (distributeur sur pied, T06d)"))
    bilan = {"lots": 0, "retires_pour_un_lieu": 0, "lieux": 0, "conteneurs": 0, "grues": 0, "par_style": {}}
    toutes = []
    coins_toutes = []           # les vrais coins de chaque bâtiment (pièces d'îlot fermé : quadrilatères) : contrôle des routes
    mer = [m2 for m2, _ in plan.relief.mers]
    for k, il in enumerate(ilots):
        if il["aire"] < 150:
            continue
        style = il["type"]
        import giratoires as Gi
        cx_ = sum(p[0] for p in il["points"]) / len(il["points"])
        cy_ = sum(p[1] for p in il["points"]) / len(il["points"])
        if Gi.au_centre(plan, (cx_, cy_)):
            continue                                         # île centrale d'un rond-point (giratoires.py la garnit)
        regle = REGLES.get(style)
        if regle is None:
            continue
        q = quartiers[il["quartier"]]
        hmin, hmax = P.nombre(q, "hauteur_min_m"), P.nombre(q, "hauteur_max_m")
        regle = dict(regle, hauteurs=(hmin, hmax))
        rng = random.Random(1000 + k)
        if style == "CENTRE":
            moderne = il["quartier"] in M.QUARTIERS          # DA2 : secteur 1
            gardes = []
            pieces = anneau([tuple(p) for p in il["points"]], regle["facade"], rng, (hmin, hmax),
                            decoupe=M.decoupe if moderne else None)
            if pieces:
                trop = _pres_des_routes(plan, [c for c, _ in pieces])
                for (coins, h), mauvais in zip(pieces, trop):
                    bx = boite_de(coins, h)
                    coins = coins_hors_chaussee(coins, sol_vu)
                    if coins is None:
                        bilan["otes_sur_la_rue"] = bilan.get("otes_sur_la_rue", 0) + 1
                        continue
                    bx = boite_de(coins, h)
                    if mauvais:
                        bilan["retires_trop_pres"] = bilan.get("retires_trop_pres", 0) + 1
                        continue
                    if any(F.se_chevauchent(bx, bl, MARGE_LIEU_M + (8 if l["type"] == "EXTRACTION" else 0))
                           for l, bl in boites_lieux):
                        bilan["retires_pour_un_lieu"] += 1
                        continue
                    if moderne:
                        gardes.append([tuple(c) for c in coins])
                        toutes.append(bx)
                        coins_toutes.append(coins)
                        bilan["par_style"]["MODERNE"] = bilan["par_style"].get("MODERNE", 0) + 1
                        continue
                    temoin = borde_temoin(plan, coins)        # dessiné à part et jeté : mêmes tirages, aucune boîte sur la rue témoin
                    batiment_anneau(Batisseur(S.Morceau()) if temoin else bat, plan, coins, rng, rng.choice(TEINTES[style]), h)
                    bilan["lots_rue_temoin"] = bilan.get("lots_rue_temoin", 0) + (1 if temoin else 0)
                    noter_batiment(plan, coins, h, "CENTRE", "CENTRE_ILOT_FERME")
                    toutes.append(bx)
                    coins_toutes.append(coins)
                    bilan["par_style"]["CENTRE_ILOT_FERME"] = bilan["par_style"].get("CENTRE_ILOT_FERME", 0) + 1
                if gardes:
                    secteur_moderne(bat_halles, plan, gardes, rng)
                bilan["ilots_fermes"] = bilan.get("ilots_fermes", 0) + 1
                continue
        boites = F.lots([tuple(p) for p in il["points"]], style, 1000 + k, (hmin, hmax), regle=regle)
        gardees = []
        mauvaises = fautifs(plan, boites)
        bilan["retires_trop_pres"] = bilan.get("retires_trop_pres", 0) + sum(mauvaises)
        boites = [b for b, m in zip(boites, mauvaises) if not m]
        for b in boites:
            if any(F.se_chevauchent(b, bl, MARGE_LIEU_M + (8 if l["type"] == "EXTRACTION" else 0)) for l, bl in boites_lieux):
                bilan["retires_pour_un_lieu"] += 1
                continue
            if dans_une_perspective(b):
                bilan["retires_perspective"] = bilan.get("retires_perspective", 0) + 1
                continue
            b = hors_chaussee(b, sol_vu)                        # 25/12 : coin arrondi d'un carrefour, rue courbe
            if b is None:
                bilan["otes_sur_la_rue"] = bilan.get("otes_sur_la_rue", 0) + 1
                continue
            gardees.append(b)
        if style == "AFFAIRES" and not gardees:
            # tour 19 (juges du tour 16 : « remplir les dalles vides de l'île ») : un îlot d'affaires trop petit pour une tour
            # restait une dalle nue ; on y pose un immeuble de bureaux moyen (28 à 52 m), le plus grand qui tienne
            pts_ = [tuple(p) for p in il["points"]]
            a_, b_ = max(zip(pts_, pts_[1:] + pts_[:1]), key=lambda s_: P.dist(s_[0], s_[1]))
            lacet_ = math.degrees(math.atan2(b_[1] - a_[1], b_[0] - a_[0]))
            autres = toutes + [bl for _, bl in boites_lieux]
            for lg_, la_ in ((30.0, 22.0), (24.0, 18.0), (18.0, 15.0)):
                bx_ = place_libre(plan, pts_, autres, lacet_, lg_, la_, rng, marge=6.0)
                if bx_ is not None and not fautifs(plan, [bx_])[0] and not dans_une_perspective(bx_):
                    gardees.append(bx_._replace(hauteur=rng.uniform(28.0, 52.0)))
                    bilan["bureaux_moyens_ile"] = bilan.get("bureaux_moyens_ile", 0) + 1
                    break
        for b in gardees:
            teinte = rng.choice(TEINTES[style])
            profil = style
            toit = None
            rdc_tex = None
            if style == "CENTRE" and rng.random() < 0.35:
                toit = "plat"
            if style == "COMMERCES" and rng.random() < 0.3:
                rdc_tex, teinte = "T_Tour", "#FFFFFF"            # concession : vitrine sur toute la façade
            hauteur = plafond(profil, b.hauteur)              # 13/11 soir : 6 niveaux au plus
            if style == "VILLAS":
                hauteur = 6.0                                    # villas : rez-de-chaussée et un étage
            elif style == "VILLAGE":
                hauteur = rng.choice((5.6, 5.6, 8.4))
            if style == "AFFAIRES" and hauteur > 45 and rng.random() < 0.55:
                # tour à retrait (juges : « tours de formes différentes ») : un socle large, la tour plus fine et plus haute
                batiment(bat, plan, b, profil, rng, teinte, round(hauteur * 0.42), rdc_tex=rdc_tex, toit="plat")
                batiment(bat, plan, b._replace(longueur=b.longueur * 0.68, profondeur=b.profondeur * 0.68), profil, rng,
                         rng.choice(TEINTES["AFFAIRES"]), hauteur * 1.12, rdc_tex=rdc_tex, toit=toit)
            else:
                temoin = style == "CENTRE" and borde_temoin(plan, F._coins(b))
                batiment(Batisseur(S.Morceau()) if temoin else bat, plan, b, profil, rng, teinte, hauteur, rdc_tex=rdc_tex, toit=toit)
                bilan["lots_rue_temoin"] = bilan.get("lots_rue_temoin", 0) + (1 if temoin else 0)
            noter_batiment(plan, F._coins(b), hauteur * (1.12 if style == "AFFAIRES" and hauteur > 45 else 1.0), profil, style)
            if style == "COMMERCES" and rdc_tex != "T_Tour":
                entree_magasin(bat, F._coins(b), _hauteur_sol(plan, F._coins(b))[1] + 0.02,
                               _hauteur_sol(plan, F._coins(b))[1] + 0.02 + PROFILS["COMMERCES"]["rdc"]
                               + max(0, int(round((hauteur - PROFILS["COMMERCES"]["rdc"]) / PROFILS["COMMERCES"]["etage"])))
                               * PROFILS["COMMERCES"]["etage"], (b.x, b.y), rng)
            toutes.append(b)
            coins_toutes.append(F._coins(b))
            bilan["par_style"][style] = bilan["par_style"].get(style, 0) + 1
        bilan["lots"] += len(gardees)
        if style == "PORT":
            bilan["conteneurs"] += conteneurs(bat, plan, [tuple(p) for p in il["points"]], gardees + [bl for _, bl in boites_lieux], rng)
        if style == "CITE" and il["aire"] > 6000:
            stade = city_stade(bat, plan, [tuple(p) for p in il["points"]], gardees + [bl for _, bl in boites_lieux], rng)
            if stade is not None:
                DERNIER["reperes"].append((f"CITY_STADE_{len([r for r in DERNIER['reperes'] if r[1] == 'CITY_STADE']) + 1}",
                                           "CITY_STADE", stade.x, stade.y, plan.relief.hauteur((stade.x, stade.y)), stade.lacet,
                                           "rendez-vous, passage à pied"))
                toutes.append(stade)
                coins_toutes.append(F._coins(stade))
                bilan["city_stades"] = bilan.get("city_stades", 0) + 1
    bilan["murets_de_cite"] = murets_de_cite(bat, plan, random.Random(808))
    # zone commerciale variée (juges du 06/11) : une station-service, un restaurant rapide, une concession, dans des îlots libres
    rng_c = random.Random(909)
    a_poser = [("station", 46.0, 24.0, station_service), ("restaurant", 32.0, 20.0, restaurant_rapide),
               ("concession", 40.0, 34.0, concession)]
    candidats = sorted([i for i in ilots if i["type"] == "COMMERCES"], key=lambda i: -i["aire"]) + \
        sorted([i for i in ilots if i["type"] == "ACTIVITES"], key=lambda i: -i["aire"]) + \
        sorted([i for i in ilots if i["type"] == "RESIDENTIEL"], key=lambda i: -i["aire"]) + \
        sorted([i for i in ilots if i["type"] == "PORT"], key=lambda i: -i["aire"])   # 13/11 soir : faubourg du port, puis le port
    # TM3h (07/11) : l'oubli noté au tour 29 est corrigé : ces commerces évitent aussi les lieux du jeu (avant : seulement les
    # bâtiments déjà posés, et les lieux sont bâtis après)
    occupe = lambda: toutes + [bl for _, bl in boites_lieux]                                           # noqa: E731
    for il in candidats:
        if not a_poser:
            break
        pts = [tuple(p) for p in il["points"]]
        a, b = max(zip(pts, pts[1:] + pts[:1]), key=lambda s: P.dist(s[0], s[1]))
        lacet = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
        nom_, lg, la, fonction = a_poser[0]
        bx = place_libre(plan, pts, occupe(), lacet, lg, la, rng_c, pres_rue=True)
        if bx is None:                                       # tour 18 : l'îlot dans l'autre sens
            bx = place_libre(plan, pts, occupe(), lacet + 90.0, lg, la, rng_c, pres_rue=True)
        if bx is None:
            continue
        esplanade(bat, plan, bx, _acces(plan, bx, occupe()))
        fonction(bat, plan, bx, rng_c)
        noter_batiment(plan, F._coins(bx), 6.0, "COMMERCES", "COMMERCES", usage={"station": "STATION_SERVICE", "restaurant":
                       "RESTAURANT_RAPIDE", "concession": "CONCESSION"}[nom_], rdc="BOUTIQUE", lieu=nom_.upper())
        DERNIER["reperes"].append((nom_.upper(), {"station": "STATION_SERVICE", "restaurant": "RESTAURANT_RAPIDE",
                                                   "concession": "CONCESSION"}[nom_], bx.x, bx.y,
                                   plan.relief.hauteur((bx.x, bx.y)), bx.lacet, "commerce à braquer (V1)"))
        if nom_ == "station":
            DERNIER["station_1"] = (bx.x, bx.y)
        toutes.append(bx)
        coins_toutes.append(F._coins(bx))
        bilan.setdefault("commerces_varies", []).append(nom_)
        a_poser.pop(0)
    # TM3h (07/11, T06c L7 et réponse 8.6 A) : une 2e station-service « sur une grande route », loin de la 1re (600 m au moins) :
    # le plus grand îlot qui touche une avenue ou un boulevard
    s1 = DERNIER.get("station_1")
    grandes = [t for t in plan.troncons if t.type.nom in ("AVENUE", "BOULEVARD") and t.niveau == "SOL"]

    def touche_grande(pts):
        return any(P.distance_segment(q, t.points[j], t.points[j + 1])[0] < t.type.largeur / 2 + 12.0
                   for q in pts[::2] for t in grandes for j in range(0, len(t.points) - 1, 3))
    if s1 is not None:
        for il in sorted([i for i in ilots if i["type"] in ("RESIDENTIEL", "ACTIVITES", "CITE", "COMMERCES") and i["aire"] > 2500],
                         key=lambda i: -i["aire"]) + \
                sorted([i for i in ilots if i["type"] == "CENTRE" and i["aire"] > 2500], key=lambda i: -i["aire"]):   # 13/11 soir
            pts = [tuple(p) for p in il["points"]]
            cx_, cy_ = sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)
            if P.dist((cx_, cy_), s1) < 600.0 or not touche_grande(pts):
                continue
            a, b = max(zip(pts, pts[1:] + pts[:1]), key=lambda s: P.dist(s[0], s[1]))
            lacet = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
            bx = place_libre(plan, pts, occupe(), lacet, 46.0, 24.0, rng_c, pres_rue=True) or \
                place_libre(plan, pts, occupe(), lacet + 90.0, 46.0, 24.0, rng_c, pres_rue=True)
            if bx is None:
                continue
            esplanade(bat, plan, bx, _acces(plan, bx, occupe()))
            station_service(bat, plan, bx, rng_c)
            noter_batiment(plan, F._coins(bx), 6.0, "COMMERCES", "COMMERCES", usage="STATION_SERVICE", rdc="BOUTIQUE",
                           lieu="STATION_2")
            DERNIER["reperes"].append(("STATION_2", "STATION_SERVICE", bx.x, bx.y, plan.relief.hauteur((bx.x, bx.y)), bx.lacet,
                                       "commerce à braquer (V1), 2e station sur une grande route"))
            toutes.append(bx)
            coins_toutes.append(F._coins(bx))
            bilan.setdefault("commerces_varies", []).append("station_2")
            break
    # les lieux du jeu (07/11 : leurs vitres de rez-de-chaussée ne vont pas dans Vitres.csv : vrais intérieurs, TM3i)
    DERNIER["_lieu"] = True
    for l, b in boites_lieux:
        if l["type"] == "EGLISE":
            bilan["eglise"] = eglise(bat, plan, b, random.Random(1789))
            noter_batiment(plan, F._coins(b), 10.0, "VILLAGE", "VILLAGE", usage="EGLISE", rdc="HALL", lieu="EGLISE")
            toutes.append(b)
            coins_toutes.append(F._coins(b))
            continue
        if l["type"] in K.KITS_DE_LIEU:                     # 12/11 au soir : bâtiment d'un pack du créateur (kits.py, construire)
            z0 = _hauteur_sol(plan, F._coins(b))[0]
            DERNIER.setdefault("kits", []).append((l["Name"], l["type"], float(l["x_m"]), float(l["y_m"]), z0, float(l["lacet_deg"]),
                                                   float(l["longueur_m"]), float(l["largeur_m"])))
            profil_, h_ = {"MAISON": ("VILLAS", 10.3), "VILLA": ("VILLAS", 10.3), "ARMURERIE": ("CENTRE", 4.7),
                           "ENTREPOT": ("PORT", 9.8), "BANQUE": ("BANQUE", 15.5)}[l["type"]]
            us_, rd_ = USAGES_LIEUX.get(l["type"], (l["type"], "LIEU"))
            noter_batiment(plan, F._coins(b), h_, profil_, l["type"], usage=us_, rdc=rd_, lieu=l["Name"])
            bilan["kits"] = bilan.get("kits", 0) + 1
            toutes.append(b)
            coins_toutes.append(F._coins(b))
            bilan["lieux"] += 1
            continue
        genre = LIEUX.get(l["type"])
        if genre is None:
            continue
        profil, h, rdc_tex, teinte = genre
        rng = random.Random(sum(ord(ch) * (k + 1) for k, ch in enumerate(l["Name"])))
        h = plafond(profil, h) if profil else h        # 13/11 soir : tours de bureaux et banque internationale à 6 niveaux
        b = b._replace(hauteur=h)
        z_enseigne = None
        if l["type"] in MAGASINS_DU_KIT:                    # 25/12 : bâtiment ouvert posé par devantures.py ; ici l'enseigne seule
            if l["type"] == "SNACK" and F.quartier_de(plan, (b.x, b.y)) == "PLAGE":
                z_enseigne = max(plan.relief.hauteur(q) for q in F._coins(b)) + 0.05 + 3.22
        elif l["type"] == "SNACK" and F.quartier_de(plan, (b.x, b.y)) == "PLAGE":
            z_enseigne = baraque_plage(bat, plan, b, rng) + 3.22                 # TM3h : le snack de la plage, sur le sable
            bilan["baraques_plage"] = bilan.get("baraques_plage", 0) + 1
        elif l["type"] == "PARKING":                        # 07/11 : parking à étages, ouvert, où l'on monte en voiture
            DERNIER["_nom_lieu"] = l["Name"]
            z_enseigne = parking_etages(bat, plan, b, rng) + PARKING_NIVEAU_M + 0.15
            bilan["parkings"] = bilan.get("parkings", 0) + 1
        elif profil is None:                                # petit commerce : rez-de-chaussée + 1 étage
            batiment(bat, plan, b._replace(), "CENTRE", rng, rng.choice(TEINTES["CENTRE"]), 4.5 + 3.1, rdc_tex=rdc_tex,
                     toit="plat")
        else:
            batiment(bat, plan, b, profil, rng, teinte or rng.choice(TEINTES.get(profil, ["#FFFFFF"])), h,
                     ouvertures=OUVERTURES_COMMISSARIAT if l["type"] == "COMMISSARIAT" else None)
            if l["type"] == "COMMISSARIAT":                   # 08.2 (10/12) : le rez-de-chaussée creux
                bilan["faces_dedans_commissariat"] = dedans_commissariat(bat, plan, b)
        if l["type"] == "TOUR_BUREAUX":                     # 07/11 : tour vitrée où l'on entre, toit accessible
            edicule_toit(bat, plan, b, h, l["Name"])
            bilan["tours_bureaux"] = bilan.get("tours_bureaux", 0) + 1
        us_, rd_ = USAGES_LIEUX.get(l["type"], (l["type"], "LIEU"))
        noter_batiment(plan, F._coins(b), 7.6 if profil is None else h, profil or "CENTRE", l["type"], usage=us_, rdc=rd_,
                       lieu=l["Name"])
        if l["type"] == "HYPERMARCHE":                      # TM3h : grande surface braquable, entrée et enseigne HYPERMARCHÉ
            pr = PROFILS["COMMERCES"]
            z0_ = _hauteur_sol(plan, F._coins(b))[1] + 0.02
            entree_magasin(bat, F._coins(b), z0_, z0_ + pr["rdc"] + max(0, int(round((h - pr["rdc"]) / pr["etage"]))) * pr["etage"],
                           (b.x, b.y), rng, enseigne=ENSEIGNE_HYPERMARCHE)
        if l["type"] in ENSEIGNE_LIEU:                      # TM3h : TABAC, CAFÉ, PHARMACIE, BOULANGERIE, SNACK, BANK
            if l["type"] == "BANQUE":
                z_enseigne = _hauteur_sol(plan, F._coins(b))[1] + 0.02 + PROFILS["BANQUE"]["rdc"] + 0.4
                enseigne_commerce(bat, plan, b, ENSEIGNE_LIEU["BANQUE"], zs=z_enseigne, h_ens=1.6)
            elif l["type"] == "PARKING":
                enseigne_commerce(bat, plan, b, ENSEIGNE_LIEU["PARKING"], zs=z_enseigne, h_ens=0.7)
            else:
                if l["type"] in MAGASINS_DU_KIT:            # sur le bandeau blanc de la devanture (devantures.raser : mêmes cotes)
                    enseigne_commerce(bat, plan, b, ENSEIGNE_LIEU[l["type"]], zs=_hauteur_sol(plan, F._coins(b))[1] + 0.02 + 3.315,
                                      h_ens=0.43, saillie=0.195, cadre=0.065)
                else:
                    enseigne_commerce(bat, plan, b, ENSEIGNE_LIEU[l["type"]], zs=z_enseigne, h_ens=0.55 if z_enseigne else 0.8)
            bilan["enseignes_lieux"] = bilan.get("enseignes_lieux", 0) + 1
        if l["type"] == "PHARMACIE":
            croix_pharmacie(bat, plan, b)
        if l["type"] == "COMMISSARIAT":                       # mât et drapeau devant l'entrée (image : commissariat)
            lac = math.radians(float(l["lacet_deg"]))
            fx, fy = math.cos(lac), math.sin(lac)
            ax, ay = -fy, fx
            p_ = (b.x + fx * (b.profondeur / 2 + 3.0) + ax * (b.longueur / 2 - 3.0),
                  b.y + fy * (b.profondeur / 2 + 3.0) + ay * (b.longueur / 2 - 3.0))
            drapeau(bat, plan, p_, (ax, ay))
            bilan["drapeaux"] = bilan.get("drapeaux", 0) + 1
            enseigne_police(bat, plan, b, (fx, fy))
            DERNIER.setdefault("commissariats", []).append((b, (fx, fy)))       # barrières Vauban (mobilier.py)
            bilan["enseignes_police"] = bilan.get("enseignes_police", 0) + 1
            bilan["cour_commissariat"] = construire_cour(bat, plan, l, b)
        toutes.append(b)
        coins_toutes.append(F._coins(b))
        bilan["lieux"] += 1
    DERNIER["_lieu"] = False
    bilan["reperes_colline"] = reperes_colline(bat, plan, toutes)
    bilan["monuments"] = monuments(bat, plan)
    # grues sur le quai du port, face à la mer
    bilan["grues"] = grues(bat, plan, ilots, mer)
    bilan["faces"] = bat.faces
    bilan["trop_pres_d_une_route"] = trop_pres(plan, coins_toutes)
    bilan["trop_pres_ou"] = DERNIER.get("trop_pres", [])[:10]
    DERNIER["boites"] = toutes
    DERNIER["lieux"] = [b for _, b in boites_lieux]
    return {"VN_Batiments": m, "VN_Halles": mh}, bilan


DERNIER = {"boites": [], "lieux": []}


def grues(bat, plan, ilots, mers):
    """Les grues du port : sur la côte qui borde les quartiers du port, à 75 m l'une de l'autre, jamais sur une route."""
    if not mers:
        return 0
    cote = []
    for poly in mers:
        for a, b in zip(poly, poly[1:] + poly[:1]):
            if not P.sur_bord_sol(a, b):
                cote.append((a, b))
    ports = [q["poly"] for q in plan.quartiers if q["type"] == "PORT"]
    axes = [(a, b, t.type.largeur / 2) for t in plan.troncons if t.niveau in ("SOL", "PONT") for a, b in zip(t.points, t.points[1:])]
    poses = []
    for a, b in cote:
        n = max(1, int(P.dist(a, b) // 10))
        for k in range(n + 1):
            p = (a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n)
            if not any(P.dans_polygone(p, q) or P.distance_polygone(p, q) < 70 for q in ports):   # le quai est à ~55 m du quartier
                continue
            ux, uy = b[0] - a[0], b[1] - a[1]
            nu = math.hypot(ux, uy) or 1
            vers_mer = (uy / nu, -ux / nu)
            centre = (p[0] - vers_mer[0] * 10, p[1] - vers_mer[1] * 10)
            if plan.relief.dans_mer(centre):
                vers_mer = (-vers_mer[0], -vers_mer[1])
                centre = (p[0] - vers_mer[0] * 10, p[1] - vers_mer[1] * 10)
            if any(P.distance_segment(centre, aa, bb)[0] < demi + 14 for aa, bb, demi in axes):
                continue
            if all(P.dist(centre, q) > 75 for q, _ in poses) and len(poses) < 6:
                poses.append((centre, vers_mer))
    # S9 : bittes d'amarrage (Fab) au bord des quais du port, tous les 20 m, à 1,5 m du bord, loin des routes et des grues
    if _pack_fab("VN_Pack_Bitte"):
        for a, b in cote:
            L = P.dist(a, b)
            ux, uy = (b[0] - a[0]) / (L or 1), (b[1] - a[1]) / (L or 1)
            k = 6.0
            while k < L - 6.0:
                p = (a[0] + ux * k, a[1] + uy * k)
                k += 20.0
                if not any(P.dans_polygone(p, q) or P.distance_polygone(p, q) < 70 for q in ports):
                    continue
                terre = (-uy, ux) if plan.relief.dans_mer((p[0] + uy * 3, p[1] - ux * 3)) else (uy, -ux)
                pb = (p[0] + terre[0] * 1.5, p[1] + terre[1] * 1.5)
                if plan.relief.dans_mer(pb) or any(P.distance_segment(pb, aa, bb)[0] < demi + 3 for aa, bb, demi in axes):
                    continue
                if any(P.dist(pb, c) < 9 for c, _ in poses):
                    continue
                DERNIER.setdefault("packs", []).append(("BITTE", pb[0], pb[1], plan.relief.hauteur(pb) + S.H_TROTTOIR,
                                                        math.degrees(math.atan2(-terre[1], -terre[0])), 1.0))
    for k_, (centre, vers_mer) in enumerate(poses):
        DERNIER.setdefault("reperes", []).append((f"GRUE_PORT_{k_ + 1}", "GRUE", centre[0], centre[1], 0.0,
                                                  math.degrees(math.atan2(vers_mer[1], vers_mer[0])), "poste de guet (V1)"))
        grue(bat, plan, centre, vers_mer)
    return len(poses)


_SEGMENTS = {}


def _pres_des_routes(plan, liste_coins):
    """Pour chaque liste de coins : vrai si l'un d'eux est à moins du dégagement d'une chaussée (au sol ou sur un pont)."""
    if id(plan) not in _SEGMENTS:
        segs, demi = [], []
        for t in plan.troncons:
            if t.niveau not in ("SOL", "PONT"):
                continue
            for a_, b_ in zip(t.points, t.points[1:]):
                segs.append((a_, b_))
                demi.append(t.type.chaussee / 2 + t.type.degagement)
        _SEGMENTS[id(plan)] = (np.array(segs, dtype=np.float64), np.array(demi))
    segs, demi = _SEGMENTS[id(plan)]
    if not liste_coins:
        return []
    tailles = [len(c) for c in liste_coins]
    coins = np.array([q for c in liste_coins for q in c], dtype=np.float64)
    a_, bb = segs[:, 0], segs[:, 1]
    ab = bb - a_
    l2 = (ab ** 2).sum(1) + 1e-12
    mauvais = np.zeros(len(coins), dtype=bool)
    for k in range(0, len(coins), 2000):
        p_ = coins[k:k + 2000][:, None, :]
        t = np.clip(((p_ - a_) * ab).sum(2) / l2, 0, 1)
        q = a_ + t[..., None] * ab
        d = np.sqrt(((p_ - q) ** 2).sum(2))
        mauvais[k:k + 2000] = (d < demi[None, :] - 0.05).any(1)
    sortie, i = [], 0
    for n in tailles:
        sortie.append(bool(mauvais[i:i + n].any()))
        i += n
    return sortie


def fautifs(plan, boites):
    """Pour chaque boîte : vrai si un de ses coins est à moins du dégagement d'une chaussée."""
    return _pres_des_routes(plan, [F._coins(b) for b in boites])


def trop_pres(plan, liste_coins):
    """Combien de bâtiments ont un coin dans l'emprise d'une route (ou à moins de son dégagement) : doit valoir 0."""
    mauvais = _pres_des_routes(plan, liste_coins)
    DERNIER["trop_pres"] = [tuple(round(v) for v in liste_coins[k][0]) for k in range(len(liste_coins)) if mauvais[k]]
    return int(sum(mauvais))
