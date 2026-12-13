"""Les lieux de jeu au style du kit de façades (fiche TASKS/TF1-facades-stylisees.md ; consigne §16 du 13/11 : toute structure
hors style est remplacée). Python pur, comme immeuble.py dont il reprend le repère : origine au coin avant gauche vu de la rue,
X le long de la façade, Y vers le fond, Z vers le haut.

`coque(style, longueur, profondeur, ...)` assemble un bâtiment dont les **portes sont placées au mètre près** (cotes des lieux :
`Batiments_VilleNeuve.csv` de S9, notes de S13) : chaque mur est découpé en modules de porte (étroits : 1,6 m) et en travées qui
remplissent le reste. Ordre des familles : celui de S9 (commerce bas, banque, maison et villa, armurerie, entrepôt, tour moderne,
commissariat, habitation basse). Toujours sans balcons ; enseignes inventées ou mots communs (« BANQUE », « ARMURERIE », « POLICE »).
"""
import random

import immeuble as IM

T = IM.TRAVEE

# style -> hauteurs (m) du rez-de-chaussée et d'un étage, hauteurs de référence des pièces, noms des pièces
STYLES = {
    "COMMERCE": dict(h_rdc=4.5, h_etage=3.1, ref_rdc=4.5, travee=("RDC_Vitrine",), plein="RDC_Plein",
                     etage=("Etage_Fenetre_Volets", "Etage_Fenetre"), etage_plein="Etage_Plein", bandeau="Bandeau",
                     bandeau_angle="Bandeau_Angle", angle_rdc=("Angle_RDC", 4.5), angle="Angle_Etage", cour="Couronnement",
                     cour_angle="Couronnement_Angle", pilastre="RDC_Pilastre", store="Store"),
    "BANQUE": dict(h_rdc=6.0, h_etage=3.6, ref_rdc=4.5, travee=("Banque_Fenetre",), plein="RDC_Plein",
                   etage=("Etage_Fenetre", "Etage_Fenetre"), etage_plein="Etage_Plein", bandeau="Bandeau",
                   bandeau_angle="Bandeau_Angle", angle_rdc=("Angle_RDC", 4.5), angle="Angle_Etage", cour="Couronnement",
                   cour_angle="Couronnement_Angle", pilastre="RDC_Pilastre", store=None),
    "COMMISSARIAT": dict(h_rdc=4.5, h_etage=3.1, ref_rdc=4.5, travee=("Banque_Fenetre",), plein="RDC_Plein",
                         etage=("Etage_Fenetre", "Etage_Fenetre"), etage_plein="Etage_Plein", bandeau="Bandeau",
                         bandeau_angle="Bandeau_Angle", angle_rdc=("Angle_RDC", 4.5), angle="Angle_Etage", cour="Couronnement",
                         cour_angle="Couronnement_Angle", pilastre=None, store=None),
    "MAISON": dict(h_rdc=3.0, h_etage=3.0, ref_rdc=3.1, travee=("Etage_Fenetre_Volets",), plein="Etage_Plein",
                   etage=("Etage_Fenetre_Volets", "Etage_Fenetre_Volets"), etage_plein="Etage_Plein", bandeau=None,
                   bandeau_angle=None, angle_rdc=("Angle_Etage", 3.1), angle="Angle_Etage", cour=None, cour_angle=None,
                   pilastre=None, store=None, toit="tuiles"),
    "RESIDENTIEL": dict(h_rdc=3.2, h_etage=2.9, ref_rdc=3.1, travee=("Etage_Fenetre_Volets", "Etage_Fenetre"), plein="Etage_Plein",
                        etage=("Etage_Fenetre_Volets", "Etage_Fenetre"), etage_plein="Etage_Plein", bandeau="Bandeau",
                        bandeau_angle="Bandeau_Angle", angle_rdc=("Angle_Etage", 3.1), angle="Angle_Etage", cour="Couronnement",
                        cour_angle="Couronnement_Angle", pilastre=None, store=None),
    "MODERNE": dict(h_rdc=4.5, h_etage=3.1, ref_rdc=4.5, travee=("Mod_RDC_Vitrine",), plein="Mod_RDC_Plein",
                    etage=("Mod_Etage_Baie", "Mod_Etage_Baie"), etage_plein="Mod_Etage_Plein", lames="Mod_Etage_Lames",
                    bandeau=None, nez="Mod_Bandeau", bandeau_angle=None, angle_rdc=None, angle=None, cour="Mod_Couronnement",
                    cour_angle="Mod_Couronnement_Angle", pilastre=None, store=None),
    "CITE": dict(h_rdc=3.0, h_etage=2.8, ref_rdc=3.0, ref_etage=2.8, travee=("Cite_RDC",), plein="Cite_RDC",
                 etage=("Cite_Etage", "Cite_Etage"), etage_plein="Cite_Etage_Plein", bandeau=None, bandeau_angle=None,
                 angle_rdc=None, angle=None, cour="Cite_Couronnement", cour_angle="Cite_Couronnement_Angle", pilastre=None,
                 store=None),
    # entrepôt : travées de 6,0 m ; « étages » = bandes hautes de bardage de 3,0 m (un entrepôt de 9 m : etages=1)
    "ENTREPOT": dict(h_rdc=6.0, h_etage=3.0, ref_rdc=6.0, ref_etage=3.0, travee=("Ent_Mur_Fenetres", "Ent_Mur"), plein="Ent_Mur",
                     etage=("Ent_Haut", "Ent_Haut"), etage_plein="Ent_Haut", bandeau=None, bandeau_angle=None, angle_rdc=None,
                     angle=None, cour=None, cour_angle=None, pilastre=None, store=None),
}
# type de porte -> (pièce, largeur du module, hauteur de référence, baie libre (x0, x1) dans le module ou None, vantail, retrait)
PORTES = {
    "commerce": ("RDC_Porte_Etroite", 1.6, 4.5, (0.15, 1.45), "Porte_Vitree", 0.16),
    "service": ("RDC_Service_Etroite", 1.6, 4.5, (0.15, 1.45), "Porte_Acier", 0.12),
    "grande": ("RDC_Porte_Large", 3.0, 4.5, (0.30, 2.70), None, 0.0),
    "service_large": ("RDC_Service_Large", 3.6, 4.5, (0.30, 3.30), None, 0.0),
    "immeuble": ("RDC_Porte", 3.0, 4.5, (0.85, 2.15), "Porte_Bois", 0.20),
    "maison": ("Hab_Porte", 3.0, 3.1, (0.85, 2.15), "Porte_Bois", 0.20),
    "garage": ("Garage_Porte", 3.0, 3.1, None, None, 0.0),
    "camion": ("Ent_Porte_Camion", 3.0, 6.0, None, None, 0.0),
    "entrepot": ("Ent_Porte_Service", 3.0, 6.0, (0.85, 2.15), "Porte_Acier", 0.12),
    "hall": ("Mod_RDC_Porte", 3.0, 4.5, (0.85, 2.15), "Porte_Vitree", 0.16),
    "cite": ("Cite_Hall", 3.0, 3.0, (0.85, 2.15), "Porte_Vitree", 0.20),
    "vitrine_moderne": ("Mod_RDC_Vitrine", 3.0, 4.5, None, None, 0.0),      # façade vitrée d'un hypermarché, autour du hall
}
# hauteur de la baie libre de chaque porte, à la hauteur de référence de sa pièce (m)
HAUTEUR_BAIE = {"commerce": 2.50, "service": 2.30, "grande": 3.00, "service_large": 3.00, "immeuble": 2.75, "maison": 2.25,
                "entrepot": 2.15, "hall": 2.50, "cite": 2.25}
VITRES = dict(IM.VITRES_RDC)
VITRES["RDC_Porte_Etroite"] = [(0.204, 2.554, 1.396, 3.046)]           # imposte de la porte étroite
PALETTES_LIEU = {"BANQUE": ("#EFE3C8", "#1E5B4F"), "COMMISSARIAT": ("#F3E6CC", "#1F4FB8"), "ARMURERIE": ("#D9C4A2", "#7A2E2A")}


def composer(L, modules):
    """Découpe un mur de L m. modules : [(centre le long du mur, largeur, objet)] ; rend [(début, largeur, objet ou None)], dans
    l'ordre, qui couvre exactement [0, L] : chaque module est gardé dans le mur (poussé s'il dépasse), le reste est libre."""
    segs, cur = [], 0.0
    for s, l, quoi in sorted(modules, key=lambda m: m[0]):
        a = max(cur, min(s - l / 2.0, L - l))
        if a + l > L + 1e-6:
            raise ValueError(f"module de {l} m à {s} m : plus de place dans un mur de {L} m")
        if a > cur + 1e-6:
            segs.append((cur, a - cur, None))
        segs.append((a, l, quoi))
        cur = a + l
    if cur < L - 1e-6:
        segs.append((cur, L - cur, None))
    return segs


def abscisse(mur, longueur, profondeur, x_lot=0.0, y_lot=0.0):
    """La place d'une porte le long de son mur, d'après les cotes d'un lot (repère de S9 et S13 : origine au centre du lot, +x
    vers la rue, +y le long de la rue) : distance au début du mur (« rue », « fond », « droite », « gauche »)."""
    return {"rue": longueur / 2.0 - y_lot, "fond": longueur / 2.0 + y_lot, "droite": profondeur / 2.0 - x_lot,
            "gauche": profondeur / 2.0 + x_lot}[mur]


def coque(style, longueur, profondeur, etages=0, portes=(), palette=None, numero=0, graine=1, mitoyens=(), acces=None,
          enseigne=None, interieur="coque", vantaux=True, h_rdc=None, h_etage=None, salissure=IM.SALISSURE, grilles=False):
    """Les pièces d'un lieu. portes : [dict(mur=..., s=centre le long du mur en m, type=clé de PORTES)].
    palette : nom d'un accord, couple (mur, accent), ou None (accord du numéro) ; enseigne : (pièce, mur, s, z) ou None ;
    interieur : « coque » (sol, murs, plafond : l'intérieur de S13 s'y pose), « boutique » (avec comptoir et rayonnages
    provisoires) ou None ; vantaux : pose les vantaux des portes (False quand le jeu a ses propres portes)."""
    S = STYLES[style]
    rng = random.Random(graine)
    if palette is None:
        palette = PALETTES_LIEU.get(style) or IM.palette_de(numero, style if style in IM.ACCORDS_FAMILLE else "CENTRE")
    mur, accent = IM.PALETTES[palette] if isinstance(palette, str) else palette
    h_rdc = h_rdc or S["h_rdc"]
    h_etage = h_etage or S["h_etage"]
    ez_rdc = h_rdc / S["ref_rdc"]
    ez_et = h_etage / S.get("ref_etage", IM.ETAGE) if h_etage else 1.0
    haut = h_rdc + etages * h_etage
    pieces = []

    def poser(piece, x, y, z, lacet=0.0, ex=1.0, ey=1.0, ez=1.0):
        pieces.append(dict(piece=piece, x=round(x, 4), y=round(y, 4), z=round(z, 4), lacet=round(lacet % 360.0, 3),
                           ex=round(ex, 4), ey=round(ey, 4), ez=round(ez, 4), mur=mur, accent=accent, salissure=salissure))

    def vitres(piece, ox, oy, lacet, s0, ex, ez):
        for x0, z0, x1, z1 in VITRES.get(piece, ()):
            poser("Vitre", *IM._point(ox, oy, lacet, s0 + x0 * ex, IM.Y_VITRE), z0 * ez, lacet, (x1 - x0) * ex, 1.0, (z1 - z0) * ez)

    for ox, oy, lacet, L, nom in IM._cotes(longueur, profondeur):
        aveugle, rue = nom in mitoyens, nom == "rue"
        n, ex = IM.travees(L)
        pas = T * ex
        modules = [(p["s"], PORTES[p["type"]][1], p) for p in portes if p["mur"] == nom]
        k = 0
        for s0, l, porte in composer(L, modules):
            if porte:
                piece, largeur, ref, baie, vantail, retrait = PORTES[porte["type"]]
                ez = h_rdc / ref
                poser(piece, *IM._point(ox, oy, lacet, s0), 0.0, lacet, l / largeur, 1.0, ez)
                vitres(piece, ox, oy, lacet, s0, l / largeur, ez)
                if vantail and vantaux and baie:
                    ouvert = porte.get("ouverte", porte["type"] in ("commerce", "hall"))
                    a, b = (78.0, 180.0 - 78.0) if ouvert else (0.0, 180.0)
                    exv = (baie[1] - baie[0]) / 1.30
                    # hauteur du vantail : celle de sa baie (2,50 m pour le verre, 2,16 m pour le bois et l'acier, à l'échelle)
                    ezv = ez if vantail != "Porte_Vitree" or porte["type"] != "cite" else ez * 2.20 / 2.50
                    poser(vantail, *IM._point(ox, oy, lacet, s0 + baie[0], retrait), 0.0, lacet + a, exv, 1.0, ezv)
                    poser(vantail, *IM._point(ox, oy, lacet, s0 + baie[1], retrait), 0.0, lacet + b, exv, 1.0, ezv)
                continue
            if l < 0.05:
                continue
            if aveugle or l < 1.8:                           # reste trop court pour une travée : mur plein étiré
                poser(S["plein"], *IM._point(ox, oy, lacet, s0), 0.0, lacet, l / T, 1.0, ez_rdc)
                continue
            m = max(1, int(round(l / T)))
            for i in range(m):
                s = s0 + i * l / m
                piece = S["travee"][k % len(S["travee"])] if rue or style in ("ENTREPOT", "CITE", "MAISON", "RESIDENTIEL") \
                    else S["plein"]
                k += 1
                poser(piece, *IM._point(ox, oy, lacet, s), 0.0, lacet, l / (m * T), 1.0, ez_rdc)
                vitres(piece, ox, oy, lacet, s, l / (m * T), ez_rdc)
                if piece == "RDC_Vitrine":
                    if S["store"]:
                        poser(S["store"], *IM._point(ox, oy, lacet, s), 3.08 * ez_rdc, lacet, l / (m * T))
                    if grilles:
                        poser("Grille_Vitrine", *IM._point(ox, oy, lacet, s), 0.0, lacet, l / (m * T), 1.0, ez_rdc)
                if S["pilastre"] and rue and i > 0:
                    poser(S["pilastre"], *IM._point(ox, oy, lacet, s), 0.0, lacet, 1.0, 1.0, ez_rdc)
        # --- au-dessus du rez-de-chaussée : travées régulières sur toute la longueur
        for i in range(n):
            x, y = IM._point(ox, oy, lacet, i * pas)
            if S["bandeau"] and etages and not aveugle:
                poser(S["bandeau"], x, y, h_rdc, lacet, ex)
            for e in range(etages):
                z = h_rdc + e * h_etage
                if aveugle:
                    piece = S["etage_plein"]
                elif rue and S.get("lames") and i == 0 and n >= 3:
                    piece = S["lames"]
                elif rue or style in ("CITE", "MAISON", "ENTREPOT"):
                    piece = S["etage"][i % 2]
                else:
                    piece = S["etage"][1] if (i + (0 if n % 2 else e)) % 2 == 0 else S["etage_plein"]
                poser(piece, x, y, z, lacet, ex, 1.0, ez_et)
                if rue and S.get("nez"):
                    poser(S["nez"], x, y, z, lacet, ex)
            if S["cour"]:
                poser(S["cour"], x, y, haut, lacet, ex)
    # --- angles
    noms = [c[4] for c in IM._cotes(longueur, profondeur)]
    for k, (ox, oy, lacet, L, nom) in enumerate(IM._cotes(longueur, profondeur)):
        if nom in mitoyens and noms[k - 1] in mitoyens:
            continue
        if S["angle_rdc"]:
            poser(S["angle_rdc"][0], ox, oy, 0.0, lacet, 1.0, 1.0, h_rdc / S["angle_rdc"][1])
        if S["bandeau_angle"] and etages:
            poser(S["bandeau_angle"], ox, oy, h_rdc, lacet)
        if S["angle"]:
            for e in range(etages):
                poser(S["angle"], ox, oy, h_rdc + e * h_etage, lacet, 1.0, 1.0, h_etage / IM.ETAGE)
        if S["cour_angle"]:
            poser(S["cour_angle"], ox, oy, haut, lacet)
    # --- toit
    if S.get("toit") == "tuiles":
        d = 0.55                                             # débord du toit de tuiles
        poser("Toit_Tuiles", -d, -d, haut, 0.0, longueur + 2 * d, profondeur + 2 * d, max(1.5, 0.17 * min(longueur, profondeur)))
    elif S["cour"]:
        IM._toit(poser, rng, longueur, profondeur, haut + IM.H_TOIT)
        IM._escalier(poser, longueur, profondeur, acces, mitoyens, haut)
    else:
        IM._toit(poser, rng, longueur, profondeur, haut - 0.06, edicule=False)
    # --- intérieur : sol, plafond et pans de mur qui s'arrêtent aux portes (on entre et on sort par chacune) ; la boutique
    #     provisoire si on la demande
    if interieur:
        r = 0.27                                             # retrait du parement intérieur
        h_int = min(h_rdc - 0.5, 5.2) if h_rdc > 4.6 else h_rdc * 3.08 / 4.5 if S["ref_rdc"] == 4.5 else h_rdc - 0.25
        poser("Int_Sol", r, r, 0.02, 0.0, longueur - 2 * r, profondeur - 2 * r)
        poser("Int_Plafond", r, r, h_int, 0.0, longueur - 2 * r, profondeur - 2 * r)
        vitre = S["travee"][0] in ("RDC_Vitrine", "Mod_RDC_Vitrine")
        for ox, oy, lacet, L, nom in IM._cotes(longueur, profondeur):
            if nom == "rue" and vitre:
                continue                                     # devanture : on voit dedans par les vitrines
            for s0, l, p in composer(L, [(q["s"], PORTES[q["type"]][1], q) for q in portes if q["mur"] == nom]):
                pans = [(s0, s0 + l, 0.0)]
                if p and p["type"] == "vitrine_moderne":
                    pans = []                                # façade vitrée : on voit dedans
                if p and PORTES[p["type"]][3]:
                    piece, largeur, ref, baie, _, _ = PORTES[p["type"]]
                    k = l / largeur
                    pans = [(s0, s0 + baie[0] * k, 0.0), (s0 + baie[1] * k, s0 + l, 0.0),
                            (s0 + baie[0] * k, s0 + baie[1] * k, HAUTEUR_BAIE[p["type"]] * h_rdc / ref)]
                for a0, a1, z0 in pans:
                    if a1 - a0 > 0.02 and h_int - z0 > 0.05:
                        poser("Int_Mur", *IM._point(ox, oy, lacet, a0, r), z0, lacet, a1 - a0, 1.0, h_int - z0)
        if interieur == "boutique":
            poser("Comptoir", 0.9, 2.3, 0.0, 0.0)
            for j in range(int((longueur - 1.2) // 3.0)):
                if not any(q["mur"] == "fond" and abs((longueur - q["s"]) - (0.6 + j * 3.0 + 1.4)) < 2.4 for q in portes):
                    poser("Rayonnage", 0.6 + j * 3.0, profondeur - 0.75, 0.0, 0.0)      # jamais devant la porte du fond
    if enseigne:                                             # (pièce, mur, s, z) ou (pièce, mur, s, z, grossissement)
        piece, nom_mur, s, z = enseigne[:4]
        g = enseigne[4] if len(enseigne) > 4 else 1.0
        ox, oy, lacet, L, _ = next(c for c in IM._cotes(longueur, profondeur) if c[4] == nom_mur)
        poser(piece, *IM._point(ox, oy, lacet, s, -0.16 * g), z, lacet, g, g, g)
    return pieces


H_PARKING = 3.2


def parking(longueur, profondeur, niveaux=3, palette=("#D3E0E6", "#E3A72F"), entree=(3.0, 9.0)):
    """L'habillage d'un parking à étages (famille 9) : à chaque niveau, une rive (nez de dalle, garde-corps plein de couleur) et
    des poteaux, tout autour ; au sol, la façade sur rue reste libre entre `entree` (m). Les dalles et les rampes où l'on roule
    restent celles de la carte (`batiments.parking_etages` de S9) : ici, seulement ce qui se voit de la rue."""
    mur, accent = IM.PALETTES[palette] if isinstance(palette, str) else palette
    pieces = []

    def poser(piece, x, y, z, lacet=0.0, ex=1.0, ey=1.0, ez=1.0):
        pieces.append(dict(piece=piece, x=round(x, 4), y=round(y, 4), z=round(z, 4), lacet=round(lacet % 360.0, 3),
                           ex=round(ex, 4), ey=round(ey, 4), ez=round(ez, 4), mur=mur, accent=accent, salissure=IM.SALISSURE))
    for ox, oy, lacet, L, nom in IM._cotes(longueur, profondeur):
        n, ex = IM.travees(L)
        for i in range(n):
            x, y = IM._point(ox, oy, lacet, i * T * ex)
            for k in range(niveaux + 1):
                au_sol_libre = k == 0 and nom == "rue" and i * T * ex < entree[1] and (i + 1) * T * ex > entree[0]
                if k > 0:
                    poser("Parking_Rive", x, y, k * H_PARKING, lacet, ex)
                elif not au_sol_libre:
                    poser("Parking_Rive", x, y, 0.3, lacet, ex)
                if k < niveaux:
                    poser("Parking_Poteau", x, y, k * H_PARKING, lacet)
    poser("Enseigne_Parking", (entree[0] + entree[1]) / 2, -0.75, H_PARKING + 0.2, 0.0, 4.5, 4.5, 4.5)
    poser("Toit_Dalle", 0.0, 0.0, niveaux * H_PARKING - 0.02, 0.0, longueur, profondeur)
    return pieces


def entrees(longueur, profondeur, portes):
    """Les portes par où l'on entre : [(mur, (x, y) du milieu de la baie sur le plan du mur, (dx, dy) vers l'intérieur)], dans
    le repère du lieu, la porte de la rue d'abord. Pour l'essai en jouant et, plus tard, pour les policiers IA."""
    liste = []
    for ox, oy, lacet, L, nom in IM._cotes(longueur, profondeur):
        for s0, l, p in composer(L, [(q["s"], PORTES[q["type"]][1], q) for q in portes if q["mur"] == nom]):
            if p and PORTES[p["type"]][3]:
                baie, largeur = PORTES[p["type"]][3], PORTES[p["type"]][1]
                c = IM._point(ox, oy, lacet, s0 + (baie[0] + baie[1]) / 2 * l / largeur)
                d = IM._point(ox, oy, lacet, s0, 1.0)
                o = IM._point(ox, oy, lacet, s0, 0.0)
                liste.append((nom, c, (d[0] - o[0], d[1] - o[1])))
    return sorted(liste, key=lambda e: e[0] != "rue")


def chemin(longueur, profondeur, portes):
    """Le trajet d'essai d'un lieu : du trottoir, entrer par la porte de la rue, aller au milieu du lieu, puis sortir par une
    autre porte s'il y en a une (sinon par la même). [(x, y)] dans le repère du lieu ; le 3e point est dedans."""
    e = entrees(longueur, profondeur, portes)
    if not e:
        return []
    _, c, d = e[0]
    pts = [(c[0] - d[0] * 3.5, c[1] - d[1] * 3.5), (c[0] - d[0] * 0.8, c[1] - d[1] * 0.8), (c[0] + d[0] * 1.6, c[1] + d[1] * 1.6)]
    _, c2, d2 = e[1] if len(e) > 1 else e[0]
    if len(e) > 1:
        pts.append((c2[0] + d2[0] * 1.6, c2[1] + d2[1] * 1.6))
    else:
        pts.append((c[0] + d[0] * 3.2, c[1] + d[1] * 3.2))
        pts.append((c[0] + d[0] * 1.6, c[1] + d[1] * 1.6))
    pts += [(c2[0] - d2[0] * 0.8, c2[1] - d2[1] * 0.8), (c2[0] - d2[0] * 3.5, c2[1] - d2[1] * 3.5)]
    return pts


def cloture(longueur, profondeur, ouverture=(0.0, 0.0), palette="CREME", dx=0.0, dy=0.0):
    """La clôture d'un lot de longueur x profondeur (m), posée autour du point (dx, dy) du repère de la maison ; ouverture :
    (début, fin) le long du côté rue, laissée libre (le portail)."""
    mur, accent = IM.PALETTES[palette] if isinstance(palette, str) else palette
    pieces = []
    for ox, oy, lacet, L, nom in IM._cotes(longueur, profondeur):
        n, ex = IM.travees(L)
        for i in range(n):
            s0, s1 = i * T * ex, (i + 1) * T * ex
            if nom == "rue" and s0 < ouverture[1] and s1 > ouverture[0]:
                continue
            x, y = IM._point(ox, oy, lacet, s0)
            pieces.append(dict(piece="Cloture", x=round(x + dx, 4), y=round(y + dy, 4), z=0.0, lacet=lacet % 360.0, ex=round(ex, 4),
                               ey=1.0, ez=1.0, mur=mur, accent=accent, salissure=IM.SALISSURE))
    return pieces


def temoins():
    """Un témoin par famille de lieux, dans l'ordre de S9, avec les cotes de la carte et de S13 quand elles existent ;
    rangés de gauche à droite, 7 m entre deux lots."""
    def porte(mur, s, genre, **plus):
        return dict(mur=mur, s=s, type=genre, **plus)
    liste = []

    def ajouter(nom, L, P, pieces, lot=None, etages=0):
        liste.append(dict(nom=nom, longueur=L, profondeur=P, etages=etages, pieces=pieces, lot=lot or L, y=0.0, lacet=0.0,
                          portes=list(dernieres)))
        del dernieres[:]
    dernieres = []

    def lieu(style, L, P, **k):                              # assemble un lieu et garde ses portes (pour l'essai en jouant)
        dernieres[:] = k.get("portes", [])
        return coque(style, L, P, **k)

    # 1. commerce bas : la supérette (lot 12 x 8 m), porte décalée comme sur la carte, boutique provisoire
    ajouter("COMMERCE_BAS", 12.0, 8.0, lieu("COMMERCE", 12.0, 8.0, portes=[porte("rue", 4.0, "commerce"),
            porte("fond", 9.0, "service", ouverte=False)], numero=1, interieur="boutique", acces="droite",
            enseigne=("Enseigne_A", "rue", 7.0, 3.33)))
    # 2. banque : cotes de S13 (33,8 m de façade, 37,2 m de profondeur, rez-de-chaussée de 6 m, porte de devant de 2,4 m au
    #    milieu, porte de service libre de 3 m sur le mur du fond, centrée à y = 13,1 m du lot)
    Lb, Pb = 33.8, 37.2
    ajouter("BANQUE", Lb, Pb, lieu("BANQUE", Lb, Pb, etages=2, portes=[porte("rue", abscisse("rue", Lb, Pb), "grande"),
            porte("fond", abscisse("fond", Lb, Pb, y_lot=13.1), "service_large")], acces="gauche",
            enseigne=("Enseigne_Banque", "rue", Lb / 2, 5.05)) + [
            dict(piece="Banque_Fronton", x=Lb / 2, y=0.0, z=6.0 + 2 * 3.6 + IM.H_COURONNEMENT, lacet=0.0, ex=1.0, ey=1.0, ez=1.0,
                 mur=PALETTES_LIEU["BANQUE"][0], accent=PALETTES_LIEU["BANQUE"][1], salissure=IM.SALISSURE)], etages=2)
    # 3. maison (12 x 9 m sur un lot de 19 x 17 m, clôture) et villa (15 x 11 m, garage)
    ajouter("MAISON", 12.0, 9.0, lieu("MAISON", 12.0, 9.0, etages=1, portes=[porte("rue", 7.5, "maison", ouverte=False)],
            palette="SOLEIL") + cloture(19.0, 17.0, ouverture=(9.0, 12.5), palette="SOLEIL", dx=-3.5, dy=-4.0), lot=19.0, etages=1)
    ajouter("VILLA", 15.0, 11.0, lieu("MAISON", 15.0, 11.0, etages=1, portes=[porte("rue", 10.5, "maison", ouverte=False),
            porte("rue", 1.5, "garage"), porte("rue", 4.5, "garage")], palette="TERRE")
            + cloture(21.0, 17.0, ouverture=(3.0, 15.5), palette="TERRE", dx=-3.0, dy=-4.0), lot=21.0, etages=1)
    # 4. armurerie : cotes de S13 (boutique de 9,2 m sur 19,9 m ; porte de devant centrée à y = -4,0 m ; porte de service au
    #    fond, centrée à y = 3,8 m) ; grilles devant les vitrines
    La, Pa = 9.8, 20.25
    ajouter("ARMURERIE", La, Pa, lieu("COMMERCE", La, Pa, portes=[porte("rue", abscisse("rue", La, Pa, y_lot=-4.0), "commerce"),
            porte("fond", abscisse("fond", La, Pa, y_lot=3.8), "service", ouverte=False)], palette=PALETTES_LIEU["ARMURERIE"],
            grilles=True, enseigne=("Enseigne_Armurerie", "rue", 3.9, 3.33)))
    # 5. entrepôt (30 x 18 m, 9 m de haut) : porte de service et portes de quai devant, porte de service derrière
    ajouter("ENTREPOT", 30.0, 18.0, lieu("ENTREPOT", 30.0, 18.0, etages=1, portes=[porte("rue", 1.5, "entrepot", ouverte=False),
            porte("rue", 10.5, "camion"), porte("rue", 19.5, "camion"), porte("rue", 25.5, "camion"),
            porte("fond", 15.0, "entrepot", ouverte=False)], numero=0), etages=1)
    # 6. tour moderne (profil AFFAIRES : rez-de-chaussée de 6 m, étages de 3,8 m)
    ajouter("TOUR", 24.0, 24.0, lieu("MODERNE", 24.0, 24.0, etages=11, h_rdc=6.0, h_etage=3.8,
            portes=[porte("rue", 12.0, "hall")], numero=1, acces="fond"), etages=11)
    # 7. commissariat (lot 30 x 20 m) : porte au milieu, passage des voitures vers la cour
    ajouter("COMMISSARIAT", 30.0, 20.0, lieu("COMMISSARIAT", 30.0, 20.0, etages=2, portes=[porte("rue", 13.5, "immeuble",
            ouverte=False), porte("rue", 27.0, "service_large")], acces="fond", enseigne=("Enseigne_Police", "rue", 13.5, 3.45)),
            etages=2)
    # 8. immeuble d'habitation bas (rez-de-chaussée de 3,2 m, étages de 2,9 m)
    ajouter("HABITATION", 18.0, 12.0, lieu("RESIDENTIEL", 18.0, 12.0, etages=3, portes=[porte("rue", 7.5, "maison",
            ouverte=False)], numero=4, acces="fond"), etages=3)
    # 9. grands volumes : hypermarché (bardage de 9 m, façade vitrée et hall au milieu, grande enseigne) et parking à étages
    Lh = 48.0
    ajouter("HYPERMARCHE", Lh, 30.0, lieu("ENTREPOT", Lh, 30.0, etages=1, portes=[porte("rue", Lh / 2, "hall")] + [
            porte("rue", Lh / 2 + d, "vitrine_moderne") for d in (-9.0, -6.0, -3.0, 3.0, 6.0, 9.0)] + [
            porte("fond", 6.0, "entrepot", ouverte=False), porte("rue", 43.5, "camion")], numero=3,
            enseigne=("Enseigne_Hyper", "rue", Lh / 2, 6.55, 4.0)), etages=1)
    del dernieres[:]
    ajouter("PARKING", 30.0, 18.0, parking(30.0, 18.0), etages=3)
    x = 0.0
    for im in liste:
        im["x"] = x + (im["lot"] - im["longueur"]) / 2.0
        x += im["lot"] + 7.0
    return liste


if __name__ == "__main__":
    for im in temoins():
        print(im["nom"], round(im["x"], 1), len(im["pieces"]), IM.bilan(im["pieces"]))
