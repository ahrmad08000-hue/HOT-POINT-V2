"""Assemblage d'un immeuble avec le kit de façades stylisées (fiche TASKS/TF1-facades-stylisees.md). Python pur : lu par Blender
(kit.py, rendu), par Unreal (importer.py, instances) et par les essais (test_facades.py).

Une emprise (longueur le long de la rue, profondeur, nombre d'étages), une palette et une graine -> la liste des pièces à poser.
Méthode : celle de City Sample (Epic) : socle (rez-de-chaussée), étages courants, couronnement, angles ; la couleur vient de
l'instance. Règle du créateur (13/11) : aucun balcon, pas de décor pour le décor ; l'effort va à ce qui sert au jeu : portes par où
l'on entre (vantaux en pièces séparées), vitrines, rebord au-dessus du rez-de-chaussée, toit accessible (échelle, édicule,
acrotère où se cacher).

Repère de l'immeuble (mètres) : origine au coin avant gauche, au sol ; X le long de la façade sur rue ; Y vers le fond du
bâtiment (la rue est du côté des Y négatifs) ; Z vers le haut. Chaque pièce a son pivot en bas à gauche sur le plan du mur, son X
le long du mur, ses saillies vers -Y ; `lacet` (degrés, sens direct vu de dessus) la tourne autour de son pivot.
"""
import json
import math
import random

TRAVEE = 3.0        # largeur d'une travée (m) : celle des textures des immeubles du centre (facades.centre_etage)
ETAGE = 3.1         # hauteur d'un étage (batiments.PROFILS["CENTRE"])
RDC = 4.5           # hauteur du rez-de-chaussée commerçant
H_COURONNEMENT = 1.30  # corniche + acrotère au-dessus du dernier étage (kit.py, couronnement)
H_TOIT = 0.42          # la dalle du toit, au-dessus du dernier étage : l'acrotère la dépasse de 0,88 m (on s'y cache accroupi)
PROF_BOUTIQUE = 5.0    # profondeur de la coque d'intérieur provisoire derrière la porte du commerce
PORTE_X0, PORTE_X1 = 0.85, 2.15   # la baie des portes dans leur travée (kit.py)
# vitres des devantures (x0, z0, x1, z1 dans la travée) : transparentes, on voit la boutique ; ce sont des pièces à part (« Vitre »,
# un mètre carré étiré), parce que Nanite ne dessine pas le verre transparent et que la session casse les remplacera par ses
# vitres cassables
Y_VITRE = 0.156
VITRES_RDC = {"RDC_Vitrine": [(0.274, 0.604, 2.726, 3.046)],
              "RDC_Porte_Commerce": [(0.274, 0.604, 0.796, 3.046), (2.204, 0.604, 2.726, 3.046), (0.904, 2.554, 2.096, 3.046)],
              "Mod_RDC_Vitrine": [(0.048, 0.198, 2.952, 3.692)],
              "Mod_RDC_Porte": [(0.048, 0.198, 0.802, 3.692), (2.198, 0.198, 2.952, 3.692), (0.898, 2.548, 2.102, 3.692)]}

# palettes : (mur, accent des volets, des stores et des devantures) ; ni bleu vif ni orange vif (couleurs des camps, STYLE.md §4)
# Palette A « couleurs vives », choisie par le créateur le 13/11 : 8 accords qui vont ensemble (enduits du Midi : saumon, ocre,
# menthe, crème, rose, terre cuite, sable, azur pâle ; accents froids sur murs chauds et chauds sur murs froids). Premier jet du
# 13/11 retouché après le rendu de la rue : le violet et le pistache tiraient vers la confiserie (risque « enfantin ») : accents
# bordeaux, olive et crème à la place.
PALETTES = {
    "SAUMON": ("#E8A48C", "#1F8F86"),
    "SOLEIL": ("#F2C866", "#3F8A54"),
    "MENTHE": ("#A9D9C0", "#C8473A"),
    "CREME": ("#F3E6CC", "#8C3B3B"),
    "ROSE": ("#EBB3B8", "#2F6F7A"),
    "TERRE": ("#CF7358", "#F4EAD5"),
    "SABLE": ("#E9CFA6", "#5E7F3B"),
    "AZUR": ("#D3E0E6", "#9A4A3C"),
    # variante B, plus réaliste (13/11) : gardée en réserve, non utilisée (choix du créateur : A)
    "PIERRE": ("#D9C4A2", "#4E6657"),
    "CHAUX": ("#E6DCC8", "#6B4F3C"),
}
ACCORDS_A = ("SAUMON", "SOLEIL", "MENTHE", "CREME", "ROSE", "TERRE", "SABLE", "AZUR")


# Les autres familles (13/11) : (mur ou allège, accent). Moderne : corps blanc, allèges vives ; cité : bétons clairs, allèges
# vives ; entrepôt : bardages gris colorés, portes vives.
ACCORDS_FAMILLE = {
    "MODERNE": (("#2FA7A0", "#F2C230"), ("#E06C5A", "#2F6F7A"), ("#F2C230", "#2F6F7A"), ("#7FB069", "#C8473A")),
    "CITE": (("#E8D2B4", "#C8473A"), ("#EDE3D1", "#1F8F86"), ("#E6CDBE", "#3F8A54"), ("#EFE8DA", "#E3A72F")),
    "ENTREPOT": (("#8FA3B8", "#F2C230"), ("#A9B79A", "#C8473A"), ("#C9B49A", "#2F6F7A"), ("#B9BEC4", "#D93A2B")),
}
# hauteurs du rez-de-chaussée et d'un étage par famille (m) ; COMMERCE_BAS : le rez-de-chaussée du centre, sans étage
FAMILLES = {"CENTRE": (RDC, ETAGE), "COMMERCE_BAS": (RDC, ETAGE), "MODERNE": (RDC, ETAGE), "CITE": (3.0, 2.8),
            "ENTREPOT": (6.0, 0.0)}


def palette_de(numero, famille="CENTRE"):
    """L'accord de couleurs de l'immeuble n° `numero` (son rang le long de la rue, ou le numéro de BAT_xxxx) : deux numéros qui se
    suivent n'ont jamais le même accord (pas de 3 dans une liste de 8), et la ville est la même sur tous les ordinateurs. Pour une
    autre famille que le centre : le couple (mur, accent) lui-même."""
    if famille in ACCORDS_FAMILLE:
        liste = ACCORDS_FAMILLE[famille]
        return liste[int(numero) % len(liste)]
    return ACCORDS_A[(int(numero) * 3) % len(ACCORDS_A)]


# escalier extérieur en acier (accès au toit) : deux volées par niveau dans une cage de 4,44 m x 1,70 m, à 45 cm du mur
ESC_LONGUEUR = 4.44
ESC_X = (0.0, 0.9, 3.54, 4.44)         # palier du niveau, volées, palier de mi-étage
ESC_Y1, ESC_Y2 = -0.875, -1.725         # axes des deux volées (la première longe le mur)
SALISSURE = 0.35          # force de la salissure peinte (coulures, grain) : 0 propre, 1 marquée ; une valeur par immeuble


def travees(longueur):
    """(nombre de travées, étirement) pour un mur de `longueur` m."""
    n = max(1, int(round(longueur / TRAVEE)))
    return n, longueur / (n * TRAVEE)


def _cotes(longueur, profondeur):
    """Les quatre murs : (origine x, y, lacet en degrés, longueur, nom) ; le premier est la façade sur rue."""
    return [(0.0, 0.0, 0.0, longueur, "rue"), (longueur, 0.0, 90.0, profondeur, "droite"),
            (longueur, profondeur, 180.0, longueur, "fond"), (0.0, profondeur, 270.0, profondeur, "gauche")]


def _point(ox, oy, lacet, s, dedans=0.0):
    """Le point à `s` m le long du mur et à `dedans` m vers l'intérieur du bâtiment."""
    a = math.radians(lacet)
    return ox + math.cos(a) * s - math.sin(a) * dedans, oy + math.sin(a) * s + math.cos(a) * dedans


def place_escalier(longueur, profondeur, acces):
    """(origine x, y, lacet du mur, abscisse du début de la cage) de l'escalier extérieur, ou None s'il n'y en a pas."""
    for ox, oy, lacet, L, nom in _cotes(longueur, profondeur):
        if nom == acces and L >= ESC_LONGUEUR + 0.8:
            return ox, oy, lacet, L - 0.4 - ESC_LONGUEUR
    return None


def niveaux_escalier(haut):
    """L'escalier d'un mur de `haut` m : (nombre de niveaux de 3,1 m après celui de 4,5 m, étirement vertical). Les marches font
    19 à 21 cm ; on prend le nombre de niveaux qui étire le moins : l'étirement reste entre 0,77 et 1,30 (marches de 15 à 27 cm,
    le jeu en franchit 45). Le pire cas est un mur de 5,85 m."""
    k0 = max(0, int((haut - RDC) // ETAGE))
    k = min((k0, k0 + 1), key=lambda n: abs(math.log(haut / (RDC + n * ETAGE))))
    return k, haut / (RDC + k * ETAGE)


def chemin_du_toit(longueur, profondeur, etages, acces="fond", haut=None):
    """Les points de passage (x, y, z dans le repère de l'immeuble) du trottoir jusqu'au toit par l'escalier extérieur : pour
    l'essai en jeu (un joueur les suit à pied) et, plus tard, pour les policiers IA. haut : hauteur du mur (autres familles)."""
    place = place_escalier(longueur, profondeur, acces)
    if not place:
        return []
    ox, oy, lacet, s0 = place
    haut = RDC + etages * ETAGE if haut is None else haut
    k, ez = niveaux_escalier(haut)

    def pt(x, y, z):
        return _point(ox, oy, lacet, s0 + x, y) + (z,)
    pts, z = [pt(-1.2, ESC_Y1, 0.0)], 0.0
    for h in [RDC * ez] + [ETAGE * ez] * k:
        pts += [pt(ESC_X[1], ESC_Y1, z), pt(ESC_X[2], ESC_Y1, z + h / 2), pt(4.0, ESC_Y1, z + h / 2), pt(4.0, ESC_Y2, z + h / 2),
                pt(ESC_X[2], ESC_Y2, z + h / 2), pt(ESC_X[1], ESC_Y2, z + h), pt(0.45, ESC_Y2, z + h), pt(0.45, ESC_Y1, z + h)]
        z += h
    pts += [pt(ESC_X[1], ESC_Y1, haut), pt(3.0, ESC_Y1, haut + H_COURONNEMENT), pt(3.7, ESC_Y1, haut + H_COURONNEMENT),
            pt(3.7, 0.15, haut + H_COURONNEMENT), pt(3.7, 0.52, haut + 1.0), pt(3.7, 0.82, haut + 0.71), pt(3.7, 2.2, haut + H_TOIT)]
    return pts


_DEFAUT = object()


def assembler(longueur, profondeur, etages, palette="SAUMON", graine=1, commerce=True, enseigne=None, mitoyens=(),
              acces=_DEFAUT, salissure=SALISSURE, echelle=_DEFAUT, interieur=True):
    """La liste des pièces d'un immeuble : dictionnaires {piece, x, y, z, lacet, ex, ey, ez, mur, accent}.

    mitoyens : noms des murs collés à un voisin (« droite », « gauche », « fond ») : mur plein, sans relief.
    acces : le mur qui porte l'escalier extérieur du toit (None : aucun) ; il faut 5,3 m de mur ; pas sur un mur mitoyen.
    echelle : ancien nom d'`acces` (appels écrits avant l'escalier, comme celui de la carte) : s'il est donné, il vaut `acces`.
    interieur : pose la boutique provisoire (coque, comptoir, rayonnages) ; False quand le lieu a son propre intérieur."""
    if acces is _DEFAUT:
        acces = "fond" if echelle is _DEFAUT else echelle
    rng = random.Random(graine)
    mur, accent = PALETTES[palette] if isinstance(palette, str) else palette
    pieces = []

    def poser(piece, x, y, z, lacet=0.0, ex=1.0, ey=1.0, ez=1.0):
        pieces.append(dict(piece=piece, x=round(x, 4), y=round(y, 4), z=round(z, 4), lacet=round(lacet % 360.0, 3),
                           ex=round(ex, 4), ey=round(ey, 4), ez=round(ez, 4), mur=mur, accent=accent, salissure=salissure))

    haut = RDC + etages * ETAGE
    for ox, oy, lacet, L, nom in _cotes(longueur, profondeur):
        n, ex = travees(L)
        pas = TRAVEE * ex
        aveugle = nom in mitoyens
        rue = nom == "rue"
        # --- rez-de-chaussée (façade sur rue : commerce où l'on entre et porte de l'immeuble)
        porte = n - 1 if (rue and n >= 3) else None          # porte de l'immeuble : dernière travée
        nb_com = (n - 1 if porte is not None else n) if (rue and commerce) else 0
        entree = (nb_com - 1) // 2                          # porte du commerce : au milieu de la devanture
        for i in range(n):
            x, y = _point(ox, oy, lacet, i * pas)
            if i < nb_com:
                piece = "RDC_Porte_Commerce" if i == entree else "RDC_Vitrine"
                poser("Store", x, y, 3.08, lacet, ex)
            elif i == porte or (rue and not commerce and porte is None and i == n // 2):
                piece = "RDC_Porte"
            else:
                piece = "RDC_Plein"
            poser(piece, x, y, 0.0, lacet, ex)
            for x0, z0, x1, z1 in VITRES_RDC.get(piece, ()):
                poser("Vitre", *_point(ox, oy, lacet, i * pas + x0 * ex, Y_VITRE), z0, lacet, (x1 - x0) * ex, 1.0, z1 - z0)
            if 0 < i <= nb_com:
                poser("RDC_Pilastre", x, y, 0.0, lacet)
            if piece == "RDC_Porte_Commerce":                # deux vantaux vitrés, ouverts vers l'intérieur
                poser("Porte_Vitree", *_point(ox, oy, lacet, i * pas + PORTE_X0 * ex, 0.16), 0.0, lacet + 78.0, ex)
                poser("Porte_Vitree", *_point(ox, oy, lacet, i * pas + PORTE_X1 * ex, 0.16), 0.0, lacet + 180.0 - 78.0, ex)
            if piece == "RDC_Porte":                         # deux vantaux de bois, fermés
                poser("Porte_Bois", *_point(ox, oy, lacet, i * pas + PORTE_X0 * ex, 0.20), 0.0, lacet, ex)
                poser("Porte_Bois", *_point(ox, oy, lacet, i * pas + PORTE_X1 * ex, 0.20), 0.0, lacet + 180.0, ex)
        if nb_com and interieur:
            # coque d'intérieur provisoire (sol, murs, plafond) : on voit une boutique par la porte ouverte ; le vrai intérieur
            # viendra de la session des commerces
            poser("RDC_Coque", *_point(ox, oy, lacet, 0.25, 0.27), 0.0, lacet, nb_com * pas - 0.5, PROF_BOUTIQUE, 3.08)
            # mobilier provisoire : le comptoir et sa caisse (ce qu'on braque), des rayonnages au fond
            poser("Comptoir", *_point(ox, oy, lacet, 0.7, 2.3), 0.0, lacet)
            for k in range(int((nb_com * pas - 0.9) // 3.0)):
                poser("Rayonnage", *_point(ox, oy, lacet, 0.55 + k * 3.0, 0.27 + PROF_BOUTIQUE - 0.50), 0.0, lacet)
        if nb_com and enseigne:
            poser(enseigne, *_point(ox, oy, lacet, nb_com * pas / 2.0, -0.16), 3.33, lacet)
        # --- rebord entre le rez-de-chaussée et les étages, couronnement
        for i in range(n):
            x, y = _point(ox, oy, lacet, i * pas)
            if not aveugle and etages:
                poser("Bandeau", x, y, RDC, lacet, ex)
            poser("Couronnement", x, y, haut, lacet, ex)
        # --- étages
        for e in range(etages):
            z = RDC + e * ETAGE
            for i in range(n):
                x, y = _point(ox, oy, lacet, i * pas)
                if aveugle:
                    piece = "Etage_Plein"
                elif rue:
                    # rythme A-B-A : volets de couleur sur les travées paires, fenêtre simple sur les impaires
                    piece = "Etage_Fenetre_Volets" if (i % 2 == 0 or n < 3) else "Etage_Fenetre"
                else:
                    piece = "Etage_Fenetre" if (i + (0 if n % 2 else e)) % 2 == 0 else "Etage_Plein"
                poser(piece, x, y, z, lacet, ex)
        # --- escalier extérieur du toit : on y monte à pied (le jeu grimpe 2,5 m au plus : une échelle ne servirait à rien)
        if nom == acces and not aveugle and place_escalier(longueur, profondeur, acces):
            sx, sy = _point(ox, oy, lacet, place_escalier(longueur, profondeur, acces)[3])
            poser("Escalier_RDC", sx, sy, 0.0, lacet)
            for e in range(etages):
                poser("Escalier_Etage", sx, sy, RDC + e * ETAGE, lacet)
            poser("Escalier_Toit", sx, sy, haut, lacet)
    # --- angles : un par coin (le coin k est l'origine du mur k), sauf entre deux murs mitoyens
    noms = [c[4] for c in _cotes(longueur, profondeur)]
    for k, (ox, oy, lacet, L, nom) in enumerate(_cotes(longueur, profondeur)):
        if nom in mitoyens and noms[k - 1] in mitoyens:
            continue
        poser("Angle_RDC", ox, oy, 0.0, lacet)
        if etages:
            poser("Bandeau_Angle", ox, oy, RDC, lacet)
        for e in range(etages):
            poser("Angle_Etage", ox, oy, RDC + e * ETAGE, lacet)
        poser("Couronnement_Angle", ox, oy, haut, lacet)
    # --- toit accessible : dalle, édicule (porte de l'escalier), climatiseurs et souches (abris)
    zt = haut + H_TOIT
    poser("Toit_Dalle", 0.0, 0.0, zt, 0.0, longueur, profondeur)
    poser("Toit_Edicule", longueur * 0.5 + rng.uniform(-1.5, 1.5), profondeur * 0.6, zt, 0.0)
    for k in range(max(1, int(longueur // 7))):
        poser("Toit_Clim", 1.8 + k * 1.6, profondeur * 0.22 + rng.uniform(-0.3, 0.3), zt, rng.choice((0.0, 90.0)))
    for k in range(max(1, int(longueur // 8))):
        poser("Toit_Souche", longueur - 2.0 - k * 4.2, profondeur * 0.3 + rng.uniform(-0.4, 0.4), zt, 0.0)
    return pieces


def _toit(poser, rng, longueur, profondeur, z, edicule=True):
    poser("Toit_Dalle", 0.0, 0.0, z, 0.0, longueur, profondeur)
    if edicule:
        poser("Toit_Edicule", longueur * 0.5 + rng.uniform(-1.5, 1.5), profondeur * 0.6, z, 0.0)
    for k in range(max(1, int(longueur // 7))):
        poser("Toit_Clim", 1.8 + k * 1.6, profondeur * 0.22 + rng.uniform(-0.3, 0.3), z, rng.choice((0.0, 90.0)))


def _escalier(poser, longueur, profondeur, acces, mitoyens, haut):
    """L'escalier extérieur d'un mur de `haut` m (niveaux étirés pour tomber juste), s'il y a la place."""
    place = place_escalier(longueur, profondeur, acces)
    if not place or acces in mitoyens:
        return
    ox, oy, lacet, s0 = place
    sx, sy = _point(ox, oy, lacet, s0)
    k, ez = niveaux_escalier(haut)
    poser("Escalier_RDC", sx, sy, 0.0, lacet, 1.0, 1.0, ez)
    for e in range(k):
        poser("Escalier_Etage", sx, sy, (RDC + e * ETAGE) * ez, lacet, 1.0, 1.0, ez)
    poser("Escalier_Toit", sx, sy, haut, lacet)


def assembler_famille(famille, longueur, profondeur, etages=0, numero=0, graine=1, mitoyens=(), acces=None, enseigne=None,
                      salissure=SALISSURE, hauteur=7.0):
    """Un immeuble d'une famille : CENTRE (immeuble du Midi à volets), COMMERCE_BAS (un commerce de plain-pied), MODERNE (grandes
    baies, lames de bois, allèges vives), CITE (barre de béton à allèges vives), ENTREPOT (bardage, portes de quai ; `hauteur` m).
    numero : le rang de l'immeuble (il choisit l'accord de couleurs). Toujours sans balcons."""
    if famille in ("CENTRE", "COMMERCE_BAS"):
        return assembler(longueur, profondeur, etages if famille == "CENTRE" else 0, palette_de(numero), graine=graine,
                         enseigne=enseigne, mitoyens=mitoyens, acces=acces, salissure=salissure)
    rng = random.Random(graine)
    mur, accent = palette_de(numero, famille)
    h_rdc, h_etage = FAMILLES[famille]
    pieces = []

    def poser(piece, x, y, z, lacet=0.0, ex=1.0, ey=1.0, ez=1.0):
        pieces.append(dict(piece=piece, x=round(x, 4), y=round(y, 4), z=round(z, 4), lacet=round(lacet % 360.0, 3),
                           ex=round(ex, 4), ey=round(ey, 4), ez=round(ez, 4), mur=mur, accent=accent, salissure=salissure))

    def vantaux(piece, ox, oy, lacet, s, ex, dedans, ouverts, ez=1.0):
        a, b = (78.0, 180.0 - 78.0) if ouverts else (0.0, 180.0)
        poser(piece, *_point(ox, oy, lacet, s + PORTE_X0 * ex, dedans), 0.0, lacet + a, ex, 1.0, ez)
        poser(piece, *_point(ox, oy, lacet, s + PORTE_X1 * ex, dedans), 0.0, lacet + b, ex, 1.0, ez)

    if famille == "ENTREPOT":
        etages, ez = 0, hauteur / h_rdc
        haut = hauteur
    else:
        ez = 1.0
        haut = h_rdc + etages * h_etage
    for ox, oy, lacet, L, nom in _cotes(longueur, profondeur):
        n, ex = travees(L)
        pas = TRAVEE * ex
        aveugle, rue = nom in mitoyens, nom == "rue"
        for i in range(n):
            x, y = _point(ox, oy, lacet, i * pas)
            if famille == "MODERNE":
                if rue:
                    piece = "Mod_RDC_Porte" if i == n // 2 else "Mod_RDC_Vitrine"
                    for x0, z0, x1, z1 in VITRES_RDC[piece]:
                        poser("Vitre", *_point(ox, oy, lacet, i * pas + x0 * ex, Y_VITRE), z0, lacet, (x1 - x0) * ex, 1.0, z1 - z0)
                    if piece == "Mod_RDC_Porte":
                        vantaux("Porte_Vitree", ox, oy, lacet, i * pas, ex, 0.16, True)
                else:
                    piece = "Mod_RDC_Plein"
                poser(piece, x, y, 0.0, lacet, ex)
                for e in range(etages):
                    z = h_rdc + e * h_etage
                    if aveugle:
                        haut_piece = "Mod_Etage_Plein"
                    elif rue:
                        haut_piece = "Mod_Etage_Lames" if (i == 0 and n >= 3) else "Mod_Etage_Baie"
                    else:
                        haut_piece = "Mod_Etage_Baie" if (i + e) % 2 == 0 else "Mod_Etage_Plein"
                    poser(haut_piece, x, y, z, lacet, ex)
                    if rue:
                        poser("Mod_Bandeau", x, y, z, lacet, ex)
                poser("Mod_Couronnement", x, y, haut, lacet, ex)
            elif famille == "CITE":
                hall = rue and i % 5 == 2
                piece = "Cite_Etage_Plein" if aveugle else "Cite_Hall" if hall else "Cite_RDC"
                poser(piece, x, y, 0.0, lacet, ex, 1.0, h_rdc / h_etage if aveugle else 1.0)
                if hall:
                    vantaux("Porte_Vitree", ox, oy, lacet, i * pas, ex, 0.20, False, 2.20 / 2.50)
                for e in range(etages):
                    pignon = nom in ("droite", "gauche") and not (i == n // 2)
                    poser("Cite_Etage_Plein" if (aveugle or pignon) else "Cite_Etage", x, y, h_rdc + e * h_etage, lacet, ex)
                poser("Cite_Couronnement", x, y, haut, lacet, ex)
            else:                                            # ENTREPOT
                if rue and i == 0:
                    piece = "Ent_Porte_Service"
                    poser("Porte_Acier", *_point(ox, oy, lacet, 1.0 * ex, 0.12), 0.0, lacet, ex, 1.0, ez)
                elif rue and i % 3 == 1:
                    piece = "Ent_Porte_Camion"
                else:
                    piece = "Ent_Mur_Fenetres" if (i % 2 == 0 and not aveugle) else "Ent_Mur"
                poser(piece, x, y, 0.0, lacet, ex, 1.0, ez)
        if famille == "MODERNE" and rue:                      # hall provisoire derrière les vitres
            poser("RDC_Coque", *_point(ox, oy, lacet, 0.05, 0.27), 0.0, lacet, n * pas - 0.1, PROF_BOUTIQUE, 3.72)
            poser("Comptoir", *_point(ox, oy, lacet, 0.7, 2.6), 0.0, lacet)
            if enseigne:
                poser(enseigne, *_point(ox, oy, lacet, n * pas / 2.0, -0.03), 4.10, lacet)
    if famille in ("MODERNE", "CITE"):
        angle = "Mod_Couronnement_Angle" if famille == "MODERNE" else "Cite_Couronnement_Angle"
        for ox, oy, lacet, L, nom in _cotes(longueur, profondeur):
            poser(angle, ox, oy, haut, lacet)
        _toit(poser, rng, longueur, profondeur, haut + H_TOIT)
        _escalier(poser, longueur, profondeur, acces, mitoyens, haut)
    else:
        _toit(poser, rng, longueur, profondeur, haut - 0.06, edicule=False)
    return pieces


def familles_temoins():
    """La rangée des familles du 13/11 (un témoin par famille, de gauche à droite) : moderne, barre de cité, petit commerce bas,
    entrepôt ; 6 m entre deux."""
    liste, x = [], 0.0
    for nom, famille, L, P, etages, plus in (
            ("MODERNE", "MODERNE", 18.0, 14.0, 6, dict(enseigne="Enseigne_B", acces="fond")),
            ("CITE", "CITE", 30.0, 11.0, 7, dict(numero=0, acces="fond")),
            ("COMMERCE_BAS", "COMMERCE_BAS", 12.0, 10.0, 0, dict(numero=1, enseigne="Enseigne_A", acces="fond")),
            ("ENTREPOT", "ENTREPOT", 24.0, 18.0, 0, dict(numero=0, hauteur=7.0))):
        liste.append(dict(nom=nom, famille=famille, x=x, y=0.0, lacet=0.0, longueur=L, profondeur=P, etages=etages,
                          pieces=assembler_famille(famille, L, P, etages, graine=len(liste) + 11, **plus)))
        x += L + 6.0
    return liste


def bilan(pieces):
    """Nombre d'instances par pièce (pour le coût : un appel de dessin par pièce)."""
    n = {}
    for p in pieces:
        n[p["piece"]] = n.get(p["piece"], 0) + 1
    return dict(sorted(n.items()))


def vers_unreal(p):
    """Une pièce dans le repère d'Unreal (cm, main gauche) : (x, y, z), lacet, échelle. Blender (x, y, z) m -> Unreal
    (100 x, -100 y, 100 z) ; un lacet direct devient indirect."""
    return (p["x"] * 100.0, -p["y"] * 100.0, p["z"] * 100.0), -p["lacet"], (p["ex"], p["ey"], p["ez"])


def ecrire(chemin, immeubles):
    """immeubles : liste de dictionnaires {nom, x, y, lacet, longueur, profondeur, etages, pieces}."""
    with open(chemin, "w", encoding="utf-8") as f:
        json.dump(dict(travee=TRAVEE, etage=ETAGE, rdc=RDC, immeubles=immeubles), f, ensure_ascii=False)


def temoins(variante="A"):
    """La scène du 13/11 : l'immeuble témoin (5 étages, commerce au rez-de-chaussée, 15 m de façade) et un voisin plus petit,
    d'une autre couleur, fait avec les mêmes pièces (preuve que le kit se réutilise). Variante « A » : couleurs franches ;
    « B » : plus réaliste (pierre et chaux, accents sourds, salissure marquée), mêmes pièces, même matière."""
    p1, p2, sal = ("SAUMON", "SOLEIL", SALISSURE) if variante == "A" else ("PIERRE", "CHAUX", 1.0)
    a = dict(nom="TEMOIN", x=0.0, y=0.0, lacet=0.0, longueur=15.0, profondeur=12.0, etages=5,
             pieces=assembler(15.0, 12.0, 5, p1, graine=7, enseigne="Enseigne_A", mitoyens=("droite",), salissure=sal))
    b = dict(nom="VOISIN", x=15.0, y=0.0, lacet=0.0, longueur=9.0, profondeur=12.0, etages=3,
             pieces=assembler(9.0, 12.0, 3, p2, graine=3, enseigne="Enseigne_B", mitoyens=("gauche",), acces=None,
                              salissure=sal))
    return [a, b]


if __name__ == "__main__":
    for im in temoins():
        print(im["nom"], len(im["pieces"]), "pieces :", bilan(im["pieces"]))
