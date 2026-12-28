"""Immeubles du kit de façades stylisées de S19 (fiche TASKS/TF1-facades-stylisees.md ; version A « couleurs vives » choisie par
le créateur le 13/11) sur une RUE TÉMOIN de la carte : la rue du départ du joueur (chef, 13/11 : « seulement si c'est sans
risque »). Python pur : lu par construire.py (étape « facades ») et par les essais. Le kit est assemblé par l'outil de S19
(Tools/facades/immeuble.py, utilisé tel quel).

Pose sans risque, réversible en une reconstruction partielle (TM3_ETAPES=facades, TM3_KIT=aucun) :
  - nos immeubles sont fusionnés par tuiles (SM_VN_Batiments_*) : on ne peut pas retirer le mur d'un seul immeuble ; les pièces du
    kit contiennent leur mur, avec des tableaux de 30 cm en retrait : le kit est posé DECALAGE_M devant notre façade (et derrière
    notre mur du fond), notre mur peint reste caché derrière ; les côtés restent sur nos murs mitoyens (pas de chevauchement de deux
    façades voisines) ;
  - immeubles du centre seulement (profil du kit : rez-de-chaussée 4,5 m, étages 3,1 m), jamais un lieu de jeu (ses entrées sont
    celles des sessions des lieux) ;
  - la boutique d'essai du kit (coque d'intérieur, vantaux vitrés ouverts) n'est pas posée : on n'entre pas dans ces immeubles,
    une porte ouverte mentirait au joueur (le créateur : ce qui sert au jeu d'abord, lisibilité des entrées) ;
  - deux voisins dont les emprises se chevauchent le long de la rue (îlots fermés) : le plus bas garde toute sa façade, le plus
    haut est raccourci (comme le mur réellement bâti, vu sur la photo des corniches du 13/11).
"""
import csv
import json
import math
import os
import random
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
sys.path.insert(0, os.path.join(RACINE, "Tools", "facades"))
import immeuble as IM  # noqa: E402
import rue_carte as RC  # noqa: E402   (S19, consigne §22 : maisons de pierre de la rue témoin en pente)

TABLE = os.path.join(RACINE, "Data", "VilleNeuve", "Batiments_VilleNeuve.csv")
PIECES = "/Game/VilleNeuve/Facades/Pieces/SM_FAC_"
# 13/11, 14 h 15 (photo de la rue du départ) : nos balcons filants sortent de 0,85 m et passaient devant le kit posé à 0,31 m :
# 0,9 m ; leur dalle reste cachée derrière le mur plein du kit (les fenêtres du kit commencent plus haut), leurs garde-corps et nos
# anciens stores sont rendus invisibles par construire.INVISIBLES, et les objets accrochés devant (climatiseurs, terrasses) sont ôtés
DECALAGE_M = 0.9
STYLES = ("CENTRE_ILOT_FERME", "CENTRE")
PALETTES_A = ("SAUMON", "SOLEIL", "MENTHE", "CREME", "ROSE", "TERRE")      # version A (couleurs vives), choix du créateur
# pas de boutique d'essai (coque, comptoir, rayonnages : derrière la vitrine transparente, c'est notre ancien mur peint, 31 cm plus
# loin, qui sert de fond) ni d'enseigne au hasard
SANS = ("RDC_Coque", "Comptoir", "Rayonnage", "Porte_Vitree", "Enseigne_A", "Enseigne_B")
SANS_COLLISION = ("Store", "Enseigne_A", "Enseigne_B", "Porte_Vitree", "Porte_Bois")
SANS_COLLISION = tuple(dict.fromkeys(SANS_COLLISION + RC.SANS_COLLISION))          # + les pièces de pierre de S19 (rue témoin)
OMBRE = ("Couronnement", "Couronnement_Angle", "Bandeau", "Bandeau_Angle", "Store")   # S15 : ombre seulement pour ce qui saille
OMBRE = tuple(dict.fromkeys(OMBRE + RC.OMBRE))          # + les pièces de pierre de S19 (rue témoin)
FIN_150M = ("Echelle", "Store", "Porte_Bois", "Toit_Clim", "Toit_Souche")
LONGUEUR_MIN_M = 6.0
# 28/12 (DA2 secteur 1) : les immeubles modernes des Halles (moderne.py, pièces Tools/facades/kit_moderne.py), écrits par la
# fabrique Blender ; TM3_KIT=aucun les retire aussi
MODERNE = os.path.join(RACINE, "Saved", "Claude", "TM3", "blender", "moderne.json")
OMBRE = OMBRE + ("M_Verre", "M_Beton", "M_Metal", "M_Acrotere", "M_Corniche", "M_Angle", "M_Auvent", "M_Edicule",
                 "M_Reservoir", "M_Antenne")
SANS_COLLISION = SANS_COLLISION + ("M_Auvent",)


def modernes(chemin=MODERNE):
    """[(pièce, position cm, lacet, échelle, mur, accent, salissure)] des immeubles modernes (vide si le fichier manque)."""
    if not os.path.exists(chemin):
        return []
    with open(chemin, encoding="utf-8") as f:
        return json.load(f)
# 13/11, 16 h 30 (chef) : l'immeuble beige à balcons juste à gauche du départ du joueur (le premier qu'il voit) est habillé avec la
# famille « cité » de S19 (rez-de-chaussée 3,0 m, étages 2,8 m : la plus proche de notre résidentiel 3,2 / 2,9) ; ses balcons sortent
# de 1,0 m : le kit est posé 1,4 m devant ; il est seul (pas de voisin collé) : ses côtés sont posés 0,35 m dehors (sinon nos murs
# et ceux du kit se mêlent) ; assez d'étages pour couvrir notre toit
# 13/11 soir (ville des 8 images) : les numéros des immeubles changent ; l'immeuble beige du départ (ancien BAT_0382, quartier
# résidentiel) est maintenant dans la vieille ville, habillée par le kit du centre : plus de cas particulier
SPECIAUX = {}
# zone : la rue du départ du joueur (12 h 25 : « -115.6,-496.9,100 ») puis tout le centre (chef, 14 h : « centre ») ;
# TM3_KIT="x,y,r" pour une zone, « aucun » pour retirer le kit
_ENV = os.environ.get("TM3_KIT", "centre")
ZONE = (0.0, 0.0, 1.0e6) if _ENV == "centre" else (tuple(float(v) for v in _ENV.split(",")) if _ENV.count(",") == 2 else None)


def lineaire(h):
    """Comme Tools/facades/importer.lineaire : couleur sRGB -> linéaire (données de l'instance)."""
    h = h.lstrip("#")
    return [(int(h[i:i + 2], 16) / 255.0) ** 2.2 for i in (0, 2, 4)]


def lire(chemin=TABLE):
    with open(chemin, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def _rect(r):
    l = math.radians(float(r["lacet_deg"]))
    return (float(r["x_m"]), float(r["y_m"]), math.cos(l), math.sin(l), float(r["profondeur_m"]) / 2, float(r["longueur_m"]) / 2)


def _dedans(p, rect, marge=-0.05):
    cx, cy, nx, ny, hp, hl = rect
    dx, dy = p[0] - cx, p[1] - cy
    return abs(dx * nx + dy * ny) < hp + marge and abs(-dx * ny + dy * nx) < hl + marge


def choisir(table=None, zone="defaut"):
    """Les immeubles du kit : [(ligne, t0, t1)] : morceau [t0, t1] (m, le long de u depuis le milieu de la façade) gardé."""
    zone = ZONE if zone == "defaut" else zone
    if zone is None:
        return []
    table = table if table is not None else lire()
    cand = [r for r in table if (r["style"] in STYLES or r["Name"] in SPECIAUX) and not r.get("lieu")
            and ((float(r["x_m"]) - zone[0]) ** 2 + (float(r["y_m"]) - zone[1]) ** 2 <= zone[2] ** 2 or r["Name"] in SPECIAUX)]
    cand.sort(key=lambda r: (int(r["niveaux"]), r["Name"]))               # les plus bas d'abord
    gardes, sortie = [], []
    for r in cand:
        cx, cy, nx, ny, hp, hl = _rect(r)
        ux, uy = -ny, nx
        mx, my = cx + nx * hp, cy + ny * hp
        k = max(2, int(2 * hl / 0.5) + 1)
        libres = []
        for i in range(k):
            t = -hl + 2 * hl * i / (k - 1)
            p = (mx + ux * t - nx * 0.3, my + uy * t - ny * 0.3)
            libres.append((t, not any(_dedans(p, g) for g in gardes)))
        meilleur, debut = None, None
        for t, libre in libres + [(hl + 1.0, False)]:
            if libre and debut is None:
                debut = t
            elif not libre and debut is not None:
                fin = min(t, hl)
                if meilleur is None or fin - debut > meilleur[1] - meilleur[0]:
                    meilleur = (debut, fin)
                debut = None
        if meilleur and meilleur[1] - meilleur[0] >= LONGUEUR_MIN_M:
            sortie.append((r, meilleur[0], meilleur[1]))
            gardes.append(_rect(r))
    return sortie


def pieces_monde(r, t0, t1, decalage=DECALAGE_M):
    """Les pièces d'un immeuble dans le repère d'Unreal : [(pièce, (x, y, z) cm, lacet, (ex, ey, ez), mur, accent, salissure)]."""
    cx, cy, nx, ny, hp, hl = _rect(r)
    ux, uy = -ny, nx
    graine = int("".join(c for c in r["Name"] if c.isdigit()) or 1)
    sp = SPECIAUX.get(r["Name"])
    dec, cote = (sp["decalage"], sp["cote"]) if sp else (decalage, 0.0)
    t0, t1 = t0 - cote, t1 + cote
    L = t1 - t0
    prof = 2 * hp + 2 * dec
    if sp:
        haut = sp["rdc"] + (int(r["niveaux"]) - 1) * sp["etage"]
        h_rdc, h_etage = IM.FAMILLES[sp["famille"]]
        etages = max(1, int(math.ceil((haut - h_rdc) / h_etage - 1e-6)))       # le kit couvre notre toit
        elems = IM.assembler_famille(sp["famille"], L, prof, etages, numero=graine, graine=graine, mitoyens=())
    else:
        # S19 (12 h 30) : accords de la palette A, deux numéros voisins jamais pareils ; sinon (ancien kit) tiré par la graine
        palette = IM.palette_de(graine) if hasattr(IM, "palette_de") else random.Random(graine).choice(PALETTES_A)
        elems = IM.assembler(L, prof, int(r["niveaux"]) - 1, palette, graine=graine, commerce=True, mitoyens=("droite", "gauche"),
                             echelle=None)
        # 13/11, 16 h 30 : les volets des travées des deux bouts dépassaient sur la façade du voisin (deux volets l'un sur l'autre) :
        # fenêtre sans volets aux deux bouts de la façade sur rue
        for p in elems:
            if p["piece"] == "Etage_Fenetre_Volets" and abs(p["y"]) < 0.01 and abs(p["lacet"]) < 0.01:
                pas = IM.TRAVEE * p["ex"]
                if p["x"] < 0.5 * pas or p["x"] > L - 1.5 * pas:
                    p["piece"] = "Etage_Fenetre"
    # repère du kit (essai.Scene) : origine au coin avant gauche vu de la rue, X du kit vers -u, la rue vers -Y du kit
    ex = (-ux, -uy)
    ox = cx + nx * (hp + dec) + ux * t1
    oy = cy + ny * (hp + dec) + uy * t1
    lacet0 = math.degrees(math.atan2(ex[1], ex[0]))
    z0 = float(r["z_m"])
    sortie = []
    for p in elems:
        if p["piece"] in SANS and not (sp and p["piece"] == "Porte_Vitree"):    # les portes vitrées du hall de cité sont fermées
            continue
        x = (ox + ex[0] * p["x"] - nx * p["y"]) * 100.0
        y = (oy + ex[1] * p["x"] - ny * p["y"]) * 100.0
        sortie.append((p["piece"], (x, y, (z0 + p["z"]) * 100.0), lacet0 - p["lacet"], (p["ex"], p["ey"], p["ez"]), p["mur"],
                       p["accent"], p["salissure"]))
    return sortie


# 13/11 soir (S13 -> S9, après le verdict du créateur sur l'armurerie du pack : sol qui scintille, lenteur) : la coque
# d'armurerie de S19 (Tools/facades/lieux.py, témoin 4 : 9,8 x 20,25 m, porte de devant à y = -4,0 m et porte de service au fond
# à y = 3,8 m du lot, cotes de S13) remplace le Blueprint du pack Gun_Shop (kits.ARMURERIE_COQUE_S19) ; centrée sur le lot, façade
# côté rue ; un seul sol : celui de la coque (Int_Sol, 2 cm au-dessus du pied de la coque), aucune dalle du lot dessous ; le
# vantail vitré n'est pas posé (porte ouverte : l'intérieur léger de S13 se pose dedans, centré sur le lot).
import kits as _K  # noqa: E402
COQUES_LIEUX = ("ARMURERIE",) + (("BANQUE",) if _K.BANQUE_COQUE_S19 else ())
SANS_COQUE = ("Porte_Vitree", "Comptoir", "Rayonnage")


def _temoin(nom):
    import lieux as LX                                     # Tools/facades (S19), utilisé tel quel
    for im in LX.temoins():
        if im["nom"] == nom:
            return im
    return None


def coques_monde(table=None):
    """Pièces des coques de lieux de S19 (armureries) dans le repère d'Unreal, au format de pieces_monde ; et les noms des lots."""
    t = table if table is not None else lire()
    sortie, noms = [], []
    for r in t:
        if r.get("usage") not in COQUES_LIEUX or not r.get("lieu"):
            continue
        im = _temoin(r["usage"])
        if im is None:
            continue
        cx, cy, nx, ny, hp, hl = _rect(r)
        ux, uy = -ny, nx
        L, P = im["longueur"], im["profondeur"]
        ex = (-ux, -uy)                                     # même repère que pieces_monde : X du kit vers -u, le fond vers -n
        ox = cx + nx * P / 2.0 + ux * L / 2.0
        oy = cy + ny * P / 2.0 + uy * L / 2.0
        lacet0 = math.degrees(math.atan2(ex[1], ex[0]))
        z0 = float(r["z_m"])
        noms.append(r["Name"])
        for p in im["pieces"]:
            if p["piece"] in SANS_COQUE:
                continue
            x = (ox + ex[0] * p["x"] - nx * p["y"]) * 100.0
            y = (oy + ex[1] * p["x"] - ny * p["y"]) * 100.0
            sortie.append((p["piece"], (x, y, (z0 + p["z"]) * 100.0), lacet0 - p["lacet"], (p["ex"], p["ey"], p["ez"]), p["mur"],
                           p["accent"], p["salissure"]))
    return sortie, noms


def mobilier_temoin(axe, bordure=0.12):
    """14/11 (S19, image 3) : bornes noires à boule tous les 6 m au bord des deux trottoirs et lampadaires à lanterne tous les 50 m
    (en quinconce), pièces du kit de S19 (pivot au pied), le long de la rue témoin : [(pièce, (x, y, z) cm, lacet, échelle, mur,
    accent, salissure)]."""
    pts = axe["points"]
    s = [0.0]
    for a, b in zip(pts, pts[1:]):
        s.append(s[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    demi = axe["chaussee"] / 2

    def point(k):
        for i in range(len(pts) - 1):
            if s[i + 1] >= k:
                u = (k - s[i]) / ((s[i + 1] - s[i]) or 1e-9)
                a, b = pts[i], pts[i + 1]
                L = math.hypot(b[0] - a[0], b[1] - a[1]) or 1.0
                return (a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, a[2] + (b[2] - a[2]) * u),                     ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
        return tuple(pts[-1]), (1.0, 0.0)
    sortie = []
    for piece, ecart, pas, depart in (("Borne", 0.3, 6.0, (3.0, 6.0)), ("Lampadaire", 0.6, 50.0, (12.0, 37.0))):
        for cote, d0 in zip((1, -1), depart):
            k = d0
            while k < s[-1] - 2.0:
                (x, y, z), (ux, uy) = point(k)
                gx, gy = -uy * cote, ux * cote                          # vers le trottoir de ce côté
                px, py = x + gx * (demi + ecart), y + gy * (demi + ecart)
                lacet = math.degrees(math.atan2(-gy, -gx))              # tourné vers la chaussée
                sortie.append((piece, (px * 100.0, py * 100.0, (z + bordure) * 100.0), lacet, (1.0, 1.0, 1.0),
                               "#1E1F22", "#1E1F22", 0.15))
                k += pas
    return sortie


def poses(table=None, zone="defaut", implantations=None):
    """{pièce: [(position cm, lacet, échelle, données de l'instance (8 nombres))]} et la liste des immeubles du kit (coques de
    lieux comprises)."""
    par_piece, noms = {}, []
    coques, noms_coques = coques_monde(table)
    # 13/11 soir (consigne §22) : les lots qui bordent la rue témoin VIEILLE_VILLE_004 reçoivent les maisons de pierre de S19
    # (Tools/facades/rue_carte.py : façades d'après l'image 3, posées sur la pente) ; les autres, le kit A
    axe = RC.troncon(RC.RUE)
    groupes = [(r["Name"], RC.pieces_monde(r, t0, t1, axe) if axe and RC.borde(r, axe) else pieces_monde(r, *(implantations or {}).get(r["Name"], (t0, t1))))
               for r, t0, t1 in choisir(table, zone)] + [("coques", coques)]
    if axe:
        groupes.append(("coques", mobilier_temoin(axe, RC.BORDURE_M)))   # pas un immeuble : rien dans noms
    noms += noms_coques
    if (ZONE if zone == "defaut" else zone) is not None:
        groupes.append(("coques", modernes()))
    for nom, pieces in groupes:
        if nom != "coques":
            noms.append(nom)
        for piece, pos, lacet, ech, mur, accent, salissure in pieces:
            hasard = math.modf(abs(math.sin(pos[0] * 0.0127 + pos[1] * 0.0311 + pos[2] * 0.0473) * 43758.5453))[0]
            par_piece.setdefault(piece, []).append((pos, lacet, ech, lineaire(mur) + lineaire(accent) + [salissure, hasard]))
    return par_piece, noms


def bandes(table=None, zone="defaut"):
    """Les bandes devant les façades du kit, où un objet de notre carte (climatiseur, terrasse, corbeille…) traverserait le kit :
    [(cx, cy, nx, ny, demi-profondeur, t0, t1)] (m)."""
    sortie = []
    for r, t0, t1 in choisir(table, zone):
        cx, cy, nx, ny, hp, hl = _rect(r)
        sp = SPECIAUX.get(r["Name"])
        sortie.append((cx, cy, nx, ny, hp, t0, t1, sp["decalage"] if sp else DECALAGE_M))
    return sortie


def dans_bande(x, y, liste, marge_m=0.25, arriere_m=0.3):
    """Vrai si (x, y) tombe dans l'épaisseur du kit (de 0,3 m derrière notre mur à 0,25 m devant le kit) : l'objet le traverserait."""
    for cx, cy, nx, ny, hp, t0, t1, dec in liste:
        dx, dy = x - cx, y - cy
        d = dx * nx + dy * ny - hp
        if -arriere_m <= d <= dec + marge_m:
            t = -dx * ny + dy * nx
            if t0 - 0.5 <= t <= t1 + 0.5:
                return True
    return False
