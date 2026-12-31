"""Bâtiments des packs du créateur posés sur les lieux de la carte (12/11 au soir et 13/11 ; SOUS-SESSIONS-ASSETS-1111.md §10 et §13 ;
fiche TM3, « Assets du 12/11 au soir »). Python pur : lu par la maquette (lots réservés) et par construire.py (acteurs dans Unreal).

Un « kit » = une liste d'éléments (chemin de l'asset, genre SM ou BP, position x y z en cm, lacet, tangage, roulis en degrés,
échelle x y z) dans le repère du LIEU : origine au centre du lot, au sol ; +x vers la rue (la façade regarde la route, comme le
lacet des lieux) ; +y le long de la rue. Dans Unreal : position = centre du lieu + rotation(lacet du lieu) · position du kit ;
rotation = (roulis, tangage, lacet du lieu + lacet du kit) (une rotation autour de la verticale s'ajoute au lacet).

  MAISON, VILLA   la maison du pack HQ_ResidentialHouse : coque, sols, escalier, fenêtres, portes extérieures, lanternes,
                  climatiseur, compteur, terrasse ; relevée dans son niveau de démonstration (Data/VilleNeuve/Kits.csv) ;
                  l'intérieur meublé est à la session lieux (S13)
  BANQUE          la coque de la banque du pack ModularBank (13/11) : murs extérieurs et colonnade, fenêtres, toit et verrières,
                  fronton, porte d'entrée, dalles des étages ; relevée dans son niveau BankBuild (Data/VilleNeuve/Kits.csv),
                  rez-de-chaussée au niveau de la rue (son escalier d'entrée n'est pas repris) ; l'intérieur : S13 ;
                  13/11 (demande de S13) : porte de service = un pan du mur du fond retiré de Kits.csv (SM_Ext_Wall2 en
                  x -18,66 m, y 11,6 à 14,6 m : ouverture de 3 x 4 m), pour la fuite des braqueurs
  ARMURERIE       le bâtiment complet du pack Gun_Shop (Blueprint BP_Building : murs, vitrines, enseigne, auvent, portes) ;
                  armes et mobilier : S13 et S8
  ENTREPOT        un hangar assemblé avec les modules du pack HM_Warehouse : murs de 6 x 6 m, rangée haute de 3 m, fenêtres,
                  porte de façade et porte de derrière (on ressort par l'arrière), toit en panneaux de 6 x 6 m ; intérieur : S13
"""
import csv
import math
import os

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
TABLE = os.path.join(RACINE, "Data", "VilleNeuve", "Kits.csv")
KITS_DE_LIEU = {"MAISON": "MAISON", "VILLA": "MAISON", "ARMURERIE": "ARMURERIE", "ENTREPOT": "ENTREPOT", "BANQUE": "BANQUE"}
ARMURERIE_BP = "/Game/Gun_Shop/Blueprints/BP_Building"
ARMURERIE_COQUE_S19 = True          # 13/11 soir (S13, verdict du créateur) : coque de S19 posée par facades_kit, plus de Blueprint
ENTREPOT_COQUE_DA6 = True           # 31/12 (DA6) : le hangar du pack est remplacé par poser_entrepot.py ; ici, le grillage seul
BANQUE_COQUE_S19 = True             # 13/11, 20 h (banque presque noire sur la photo du chef) : coque de banque de S19 au lieu de
                                    # ModularBank ; accord de S13 (20 h 05 : son intérieur s'y recale, sol à 0,16 m)
ARMURERIE_DECALAGE_CM = -45.0       # le bâtiment va de -1 150 à +1 240 cm sur son x (auvent compris) : centré sur le lot
H = "/Game/HM_Warehouse/Art/ENV/WorldBuilding/Architecture"
MUR, MUR_HAUT, FENETRE, PORTE, TOIT = (f"{H}/SM_Wall_Hangar_600_B", f"{H}/SM_Wall_Hangar_600_300_A", f"{H}/SM_Wall_Hangar_Window_600_A",
                                       f"{H}/SM_Wall_Hangar_Door_600_D", f"{H}/SM_Ceiling_Hangar_600_B")
# 13/11 : les fenêtres de la banque (SM_Window1/2) sont des pièces d'intérieur : leur papier peint vert se voyait depuis la rue.
# Remplacé, sur nos instances seulement (l'asset du pack n'est pas touché), par l'enduit extérieur du même pack.
MATIERES_REMPLACEES = {"/Game/ModularBank/Materials/MI_Wallpaper": "/Game/ModularBank/Materials/MI_ExteriorWall"}
MODULE_CM = 600.0
HAUT_MUR_CM, HAUT_RANG_CM = 600.0, 300.0
UN = (1.0, 1.0, 1.0)


def lire(chemin=TABLE):
    """{kit: [(chemin, genre, x, y, z, lacet, tangage, roulis, (ex, ey, ez))]} depuis Kits.csv (repère du lieu, cm)."""
    sortie = {}
    if not os.path.exists(chemin):
        return sortie
    with open(chemin, newline="", encoding="utf-8") as f:
        for l in csv.DictReader(f):
            sortie.setdefault(l["kit"], []).append(
                (l["chemin"], l["genre"], float(l["x_cm"]), float(l["y_cm"]), float(l["z_cm"]), float(l["lacet_deg"]),
                 float(l.get("tangage_deg") or 0.0), float(l.get("roulis_deg") or 0.0),
                 (float(l["ech_x"]), float(l["ech_y"]), float(l["ech_z"]))))
    return sortie


def entrepot(longueur_m, largeur_m):
    """Le hangar : façade (+x) de longueur_m le long de la rue, profondeur largeur_m ; arrondis au module de 6 m."""
    nl = max(2, int(round(longueur_m * 100 / MODULE_CM)))          # modules le long de la rue
    np_ = max(2, int(round(largeur_m * 100 / MODULE_CM)))          # modules en profondeur
    L, D = nl * MODULE_CM, np_ * MODULE_CM
    coins = [(-D / 2, -L / 2), (D / 2, -L / 2), (D / 2, L / 2), (-D / 2, L / 2)]   # sens direct : la droite du parcours est dehors
    sortie = []
    for c, (a, b) in enumerate(zip(coins, coins[1:] + coins[:1])):
        n = np_ if c % 2 == 0 else nl
        ux, uy = (b[0] - a[0]) / (n * MODULE_CM), (b[1] - a[1]) / (n * MODULE_CM)
        lacet = math.degrees(math.atan2(uy, ux)) - 90.0          # le +y du module suit le côté, son +x regarde dehors
        for k in range(n):
            x, y = a[0] + ux * MODULE_CM * k, a[1] + uy * MODULE_CM * k
            if c == 1:                                           # façade : porte au milieu, fenêtres de part et d'autre
                bas = PORTE if k == n // 2 else (FENETRE if abs(k - n // 2) == 1 else MUR)
            elif c == 3:                                         # derrière : une porte (on ressort par l'arrière)
                bas = PORTE if k == n // 2 else MUR
            else:
                bas = FENETRE if k == n // 2 else MUR
            sortie.append((bas, "SM", x, y, 0.0, lacet, 0.0, 0.0, UN))
            sortie.append((MUR_HAUT, "SM", x, y, HAUT_MUR_CM, lacet, 0.0, 0.0, UN))
    for i in range(np_):                                         # toit : panneaux de 6 x 6 m (x de -600 à 0, y de 0 à 600)
        for j in range(nl):
            sortie.append((TOIT, "SM", -D / 2 + MODULE_CM * (i + 1), -L / 2 + MODULE_CM * j, HAUT_MUR_CM + HAUT_RANG_CM, 0.0, 0.0, 0.0,
                           UN))
    return sortie


def armurerie():
    return [(ARMURERIE_BP, "BP", ARMURERIE_DECALAGE_CM, 0.0, 0.0, 0.0, 0.0, 0.0, UN)]


# 13/11 (ajout du créateur et du chef : « grillage ») : clôtures des packs autour des lots. Un module = un maillage du pack avec sa
# boîte (cm, relevée par inspecter_rue_temoin_1311.py) : axe long (« x » ou « y » du maillage), étendue sur cet axe et en travers.
# Les modules sont étirés sur leur axe long pour que chaque côté soit couvert sans trou ni chevauchement (écart d'échelle < 25 %).
CS = "/Game/CityStreets/Meshes"
MODULES_CLOTURE = {
    # clôture en bois de 4 m x 2,25 m (palissade de jardin), longue sur son y
    "bois": dict(chemin=f"{CS}/WoodenFence/SM_WoodenFence", axe="y", mn=0.0, mx=400.0, cmn=-12.0, cmx=6.0),
    # grillage de 4 m x 3 m (port, entrepôt), long sur son x
    "grillage": dict(chemin=f"{CS}/ChainlinkFence/SM_ChainlinkFence", axe="x", mn=0.0, mx=400.0, cmn=-3.0, cmx=4.0),
}
CLOTURES = {"MAISON": ("bois", 3.0, 0.15, ("avant", "droite", "arriere", "gauche")),     # portail de 3 m devant la porte
            "VILLA": ("bois", 3.0, 0.15, ("avant", "droite", "arriere", "gauche")),
            "ENTREPOT": ("grillage", 0.0, -3.0, ("droite", "arriere", "gauche"))}       # cour de 3 m autour, côté rue ouvert


def cloture(longueur_m, largeur_m, module, ouverture_m=3.0, marge_m=0.15, cotes=("avant", "droite", "arriere", "gauche")):
    """Clôture le long du bord du lot (repère du lieu : +x vers la rue) ; `marge_m` > 0 : en dedans du bord, < 0 : au dehors ;
    une ouverture de `ouverture_m` au milieu du côté avant (portail). Rend des éléments de kit."""
    m = MODULES_CLOTURE.get(module)
    if not m:
        return []
    hx, hy = largeur_m * 50.0 - marge_m * 100.0, longueur_m * 50.0 - marge_m * 100.0
    o = ouverture_m * 50.0
    # côté rue ouvert : les côtés partent de l'alignement de la façade (pas 3 m devant, sur le trottoir : photo du 13/11)
    xa = hx if "avant" in cotes else min(hx, largeur_m * 50.0)
    segments = {"avant": [((hx, -hy), (hx, -o)), ((hx, o), (hx, hy))] if o > 0 else [((hx, -hy), (hx, hy))],
                "droite": [((xa, hy), (-hx, hy))], "arriere": [((-hx, hy), (-hx, -hy))], "gauche": [((-hx, -hy), (xa, -hy))]}
    long_cm = m["mx"] - m["mn"]
    sortie = []
    for cote in cotes:
        for (ax, ay), (bx, by) in segments[cote]:
            L = math.hypot(bx - ax, by - ay)
            if L < 0.4 * long_cm:
                continue
            n = max(1, int(round(L / long_cm)))
            s = L / (n * long_cm)
            ux, uy = (bx - ax) / L, (by - ay) / L
            lacet = math.degrees(math.atan2(uy, ux)) - (90.0 if m["axe"] == "y" else 0.0)
            # en travers : le module est centré sur la ligne ; axe long x : son y local va à gauche du côté (-uy, ux) ;
            # axe long y (lacet - 90°) : son x local va à droite (uy, -ux)
            px, py = (-uy, ux) if m["axe"] == "x" else (uy, -ux)
            c = -(m["cmn"] + m["cmx"]) / 2.0
            for k in range(n):
                d = k * long_cm * s - m["mn"] * s
                ech = (s, 1.0, 1.0) if m["axe"] == "x" else (1.0, s, 1.0)
                sortie.append((m["chemin"], "SM", ax + ux * d + px * c, ay + uy * d + py * c, 0.0, lacet, 0.0, 0.0, ech))
    return sortie


def elements(type_lieu, longueur_m, largeur_m, table=None):
    kit = KITS_DE_LIEU.get(type_lieu)
    if kit == "ENTREPOT":
        sortie = [] if ENTREPOT_COQUE_DA6 else entrepot(longueur_m, largeur_m)
    elif kit == "ARMURERIE":
        if ARMURERIE_COQUE_S19:
            return []                                       # la coque de S19 (facades_kit.coques_monde, étape « facades »)
        sortie = armurerie()
    elif kit == "BANQUE" and BANQUE_COQUE_S19:
        return []                                           # la coque de S19 (facades_kit.coques_monde)
    elif kit in ("MAISON", "BANQUE"):
        sortie = list((table if table is not None else lire()).get(kit, []))
    else:
        return []
    if type_lieu in CLOTURES:                               # 13/11 : clôtures des packs (grillage, bois)
        module, ouverture, marge, cotes = CLOTURES[type_lieu]
        sortie += cloture(longueur_m, largeur_m, module, ouverture, marge, cotes)
    return sortie


def placer(elems, x_m, y_m, z_m, lacet_deg):
    """Éléments du kit dans le repère de la carte : [(chemin, genre, x cm, y cm, z cm, lacet, tangage, roulis, (ex, ey, ez))]."""
    c, s = math.cos(math.radians(lacet_deg)), math.sin(math.radians(lacet_deg))
    sortie = []
    for chemin, genre, x, y, z, l, t, r, e in elems:
        sortie.append((chemin, genre, x_m * 100 + c * x - s * y, y_m * 100 + s * x + c * y, z_m * 100 + z, lacet_deg + l, t, r, e))
    return sortie
