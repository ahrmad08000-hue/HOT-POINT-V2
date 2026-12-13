"""Textures du sol peintes par programme (fiche TASKS/TM3-ville-neuve.md, TM3g lot C) : pour chaque famille (asphalte, dalles,
pavés, béton, blocs de quai, herbe, champ, terre, roche, sable, sol de forêt, vagues), un grain en gris sans couture (la couleur vient
de la matière) et une carte de relief (normales), plus une variation à grande échelle commune (macro) qui casse la répétition.

Fichiers : Saved/Claude/TM3/blender/textures/sol_<famille>.png et sol_<famille>_n.png (1024², sans couture) ; sol_macro.png.
Unreal (construire.py) les pose par les coordonnées de texture du sol (en mètres) divisées par la taille de la famille.
"""
import os

import numpy as np

import bruit as Br
import commun as C

N = 1024
DOSSIER = os.path.join(C.SORTIE, "textures")
# famille -> taille de la texture sur le sol (m) ; force du relief
FAMILLES = {"asphalte": (3.0, 0.3), "dalles": (2.4, 2.0), "paves": (1.8, 3.0), "beton": (6.0, 1.0), "blocs": (2.2, 2.5),
            "herbe": (2.5, 1.5), "champ": (4.0, 2.0), "terre": (2.5, 1.5), "roche": (6.0, 3.0), "sable": (3.0, 1.0),
            "foret": (3.0, 2.5), "vagues": (16.0, 2.4)}       # vagues plus marquées : moins de miroir (juges)
# matière du sol -> famille (les autres gardent la couleur unie : peinture des marquages, lumières, garde-corps)
SOLS = {"VN_Asphalte": "asphalte", "VN_Parking": "asphalte", "VN_Trottoir": "dalles", "VN_Dalle": "dalles",
        "VN_Dalle_Grise": "dalles", "VN_Paves": "paves", "VN_Beton_Industriel": "beton", "VN_Beton": "beton",
        "VN_Beton_Sol": "beton", "VN_Bordure": "beton", "VN_Pierre_Quai": "blocs", "VN_Herbe_Ville": "herbe",
        "VN_Jardin": "herbe", "VN_Herbe": "herbe", "VN_Herbe_Parc": "herbe", "VN_Champ_Vert": "champ", "VN_Champ_Ble": "champ",
        "VN_Champ_Colza": "champ", "VN_Champ_Lavande": "champ", "VN_Champ_Vigne": "champ", "VN_Terre": "terre", "VN_Vase": "terre", "VN_Fond_Mer": "terre", "VN_Roche": "roche",
        "VN_Sable": "sable", "VN_Sable_Mouille": "sable", "VN_Sol_Foret": "foret"}
EAUX = {"VN_Eau": "vagues", "VN_Eau_Lac": "vagues"}
# seconde teinte, mêlée à la première par plaques de 20 à 60 m (TM3g : herbe moins uniforme, comme sur les images d'ambiance)
# tour 21 (juges des tours 16 et 19 : « herbe olive au lieu de vert citron, bitume gris chaud ») : teintes revues
TEINTES2 = {"VN_Herbe_Ville": "#86894E", "VN_Jardin": "#7C8248", "VN_Herbe": "#7A8049", "VN_Herbe_Parc": "#7D8A4C",
            "VN_Champ_Vert": "#8A8A55", "VN_Champ_Lavande": "#9A8DB4", "VN_Champ_Vigne": "#8C7A55", "VN_Sol_Foret": "#3E4A2A", "VN_Terre": "#7A6A52", "VN_Sable": "#DCC594",
            "VN_Asphalte": "#474644", "VN_Trottoir": "#B3ADA2", "VN_Roche": "#7C766C"}
# TM3g : textures photographiées CC0 (Poly Haven, ambientCG), téléchargées avec l'accord du créateur (05/11) dans
# Saved/Claude/TM3/telechargements/<id>/ (couleur.jpg, normale_dx.jpg, rugosite.jpg) ; licences : Data/VilleNeuve/LICENCES.md.
# matière -> (texture, taille réelle en m, teinte sRGB multipliée) ; sans téléchargement, on garde le grain peint.
TELECHARGEMENTS = os.path.join(C.SORTIE, "..", "telechargements")
# matière -> (texture, taille réelle m, couleur moyenne visée sRGB, part de gris) : la photo est recolorée (comparaison du 05/11 :
# asphalt_03 est brune, moyenne 82,67,56 ; sable trop foncé), voir photo_recoloree()
PHOTOS = {"VN_Asphalte": ("asphalt_03", 2.05, "#424140", 0.9), "VN_Parking": ("asphalt_03", 2.05, "#4B4A48", 0.9),
          "VN_Trottoir": ("concrete_pavement_02", 1.8, "#A6A29A", 0.6), "VN_Dalle": ("concrete_pavement_02", 1.8, "#B9AE9C", 0.5),
          "VN_Dalle_Grise": ("concrete_pavement_02", 1.8, "#A3A6A8", 0.8), "VN_Paves": ("PavingStones151", 2.0, "#8C8378", 0.5),
          "VN_Herbe_Ville": ("Grass004", 2.5, "#53663A", 0.0), "VN_Jardin": ("Grass004", 2.5, "#5A6E3C", 0.0),
          "VN_Herbe": ("Grass004", 2.5, "#556638", 0.0), "VN_Herbe_Parc": ("Grass004", 2.5, "#506A37", 0.0),
          "VN_Sable": ("sand_03", 5.0, "#D6BF8E", 0.2), "VN_Sable_Mouille": ("damp_beach_sand_02", 1.87, "#A08A64", 0.2),
          "VN_Roche": ("coast_land_rocks_01", 20.0, "#8A8274", 0.3)}
# S9 decor-ville (11/11) : textures fournies par le créateur (Fab Megascans 2K, itch « Mediterranean Ground and Walls »), mises au
# format de la chaîne par textures_s9.py ; recolorées vers la même palette que les photos d'avant (aucune teinte ne change)
PHOTOS.update({
    "VN_Asphalte": ("ms_asphalt_road", 2.0, "#424140", 0.9),     # scan de 2 x 2 m, plus fin qu'asphalt_03 (granulats, usure)
    "VN_Parking": ("ms_asphalt_road", 2.0, "#4B4A48", 0.9),
    "VN_Terre": ("med_earth_cracked_01", 3.0, "#7A6A52", 0.2),   # terre sèche craquelée : chantier, pistes, bas-côtés
    "VN_Champ_Vigne": ("med_soil_vineyard_02", 4.0, "#8C7A55", 0.2),
    "VN_Sol_Foret": ("med_floor_pine_01", 3.0, "#3E4A2A", 0.2),  # aiguilles de pin : la pinède méditerranéenne
    "VN_Pierre_Quai": ("med_wall_drystone_02", 3.0, "#B5A68C", 0.3),   # juges du 06/11 : « murs de quai en pierre »
})
# 13/11 (ajout du créateur, consigne §13 : chaussée et trottoirs pris dans ses packs) : textures de CityStreets (exportées de
# Unreal par exporter_textures_packs.py, mises au format par textures_s9.py --citystreets), couleurs du pack gardées (cible None :
# pas de recoloration vers le gris, qui donnait des aplats sur les captures)
# tailles lues sur les textures : sidewalk_02 = 4 x 4 carreaux de ~55 cm ; sidewalk_01 = 2 x 2 dalles de ~1,5 m ; asphalte sans motif
# (4 m) ; T_Curbs01 est un atlas (bande jaune, bordure, plaque podotactile) : pas utilisable sur nos bordures, qui gardent leur béton
CS_SOL = {"VN_Asphalte": ("cs_road_asphalt_01", 4.0, None, 0.0), "VN_Parking": ("cs_road_asphalt_02", 4.0, None, 0.0),
          "VN_Trottoir": ("cs_sidewalk_02", 2.2, None, 0.0), "VN_Dalle": ("cs_sidewalk_01", 3.0, None, 0.0),
          "VN_Dalle_Grise": ("cs_sidewalk_01", 3.0, None, 0.0)}
PHOTOS.update(CS_SOL)
FAB = ("ms_", "med_", "cs_")       # ces textures restent hors Git (construire.py : /Game/Fab_VilleNeuve/Textures)
TOITS = {"T_Zinc": ("roof_slates_03", 3.0, "#5A6372", 0.85), "T_Tuiles": ("clay_roof_tiles_02", 2.5, None, 0.0)}


def photo_recoloree(ident, cible, gris, nom):
    """La photo couleur de `ident`, rapprochée du gris (part `gris`) puis recolorée pour que sa couleur moyenne soit `cible`
    (sRGB) ; le grain et les contrastes de la photo restent. Écrite une fois : textures/photo_<nom>.png."""
    cartes = photo(ident)
    if cartes is None:
        return None
    if cible is None:
        return cartes["couleur"]
    import bpy
    sortie = os.path.join(DOSSIER, f"photo_{nom}.png")
    if os.path.exists(sortie) and os.path.getmtime(sortie) > os.path.getmtime(__file__):
        return sortie
    img = bpy.data.images.load(cartes["couleur"])
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(h, w, 4)
    c = px[..., :3].astype(np.float64)
    lum = (0.2126 * c[..., 0] + 0.7152 * c[..., 1] + 0.0722 * c[..., 2])[..., None]
    c = c + (lum - c) * gris
    vise = np.array([int(cible[i:i + 2], 16) / 255 for i in (1, 3, 5)])
    c = c * (vise / np.maximum(c.reshape(-1, 3).mean(0), 1e-3))
    px[..., :3] = np.clip(c, 0, 1)
    neuve = bpy.data.images.new(f"photo_{nom}", w, h, alpha=False)
    neuve.pixels.foreach_set(px.ravel())
    neuve.filepath_raw = sortie
    neuve.file_format = "PNG"
    neuve.save()
    bpy.data.images.remove(img)
    return sortie


def photo(ident):
    """Les trois cartes d'une texture téléchargée, ou None si elle manque."""
    d = os.path.normpath(os.path.join(TELECHARGEMENTS, ident))
    cartes = {}
    for k in ("couleur", "normale_dx", "rugosite"):
        c = next((os.path.join(d, k + e) for e in (".jpg", ".png") if os.path.exists(os.path.join(d, k + e))), None)
        if c is None:
            return None
        cartes[k] = c                                       # S9 : .png aussi (textures_s9.py écrit sans perte)
    return cartes


MOYENNE = 0.72              # gris moyen visé de chaque grain : Unreal multiplie par 1 / MOYENNE (la couleur reste celle d'avant)


def _grille(n=N):
    t = np.arange(n) / n
    return np.meshgrid(t, t)          # u (colonnes), v (lignes), dans [0, 1[


def _cellules(u, v, nu, nv, decalage_rangs=0.0):
    """Indices et position locale dans une grille de nu x nv cases (rangs décalés de `decalage_rangs` case un rang sur deux)."""
    rang = np.floor(v * nv).astype(int)
    uu = u * nu + (rang % 2) * decalage_rangs
    col = np.floor(uu).astype(int)
    return col % nu, rang % nv, uu - np.floor(uu), v * nv - np.floor(v * nv)


def _alea_case(col, rang, graine):
    rng = np.random.default_rng(graine)
    table = rng.random((64, 64))
    return table[col % 64, rang % 64]


def _joint(fu, fv, largeur):
    """1 au milieu d'une case, 0 dans le joint (largeur en fraction de case), bord adouci."""
    d = np.minimum(np.minimum(fu, 1 - fu), np.minimum(fv, 1 - fv))
    return Br.lisse(largeur * 0.5, largeur * 1.5, d)


def famille(nom):
    """(gris, hauteur) de la famille : deux tableaux N x N."""
    u, v = _grille()
    g = lambda graine, cellules, octaves=4, gain=0.5: Br.tuile(N, graine, cellules, octaves, gain)  # noqa: E731
    rng = np.random.default_rng(len(nom) * 97 + 11)
    if nom == "asphalte":
        grain = g(11, 128, 2)
        taches = g(12, 4, 3)
        points = rng.random((N, N))
        h = grain + 0.6 * (points > 0.992)
        gris = 0.70 + 0.16 * (grain - 0.5) + 0.10 * (taches - 0.5) + 0.20 * (points > 0.994) - 0.12 * (points < 0.004)
    elif nom in ("dalles", "blocs", "paves", "beton"):
        nu, nv, dec, joint, ton = {"dalles": (4, 4, 0.0, 0.035, 0.07), "blocs": (4, 8, 0.5, 0.05, 0.10),
                                   "paves": (10, 12, 0.5, 0.10, 0.14), "beton": (2, 2, 0.0, 0.012, 0.05)}[nom]
        col, rang, fu, fv = _cellules(u, v, nu, nv, dec)
        j = _joint(fu, fv, joint)
        tons = _alea_case(col, rang, len(nom))
        grain = g(21, 96, 2)
        bosse = 1.0 if nom != "paves" else (1 - ((fu - 0.5) ** 2 + (fv - 0.5) ** 2) * 2.0)
        h = j * (0.6 * bosse + 0.25 * grain + 0.1 * tons)
        gris = (0.73 + ton * (tons - 0.5) + 0.10 * (grain - 0.5)) * (0.55 + 0.45 * j) + 0.06 * (g(22, 6, 3) - 0.5)
    elif nom == "herbe":
        brins = g(31, 256, 2)
        touffes = g(32, 12, 4)
        h = 0.6 * brins + 0.4 * touffes
        gris = 0.62 + 0.30 * (brins - 0.5) + 0.22 * (touffes - 0.5)
    elif nom == "champ":
        rangs = 0.5 + 0.5 * np.cos(2 * np.pi * v * 16)          # 16 rangs sur la texture (25 cm)
        brins = g(41, 192, 2)
        h = 0.6 * rangs + 0.4 * brins
        gris = 0.62 + 0.20 * (rangs - 0.5) + 0.22 * (brins - 0.5)
    elif nom in ("terre", "foret"):
        base = g(51, 16, 5)
        cailloux = g(52, 64, 2)
        h = 0.5 * base + 0.5 * (cailloux > 0.68)
        gris = 0.68 + 0.22 * (base - 0.5) + 0.14 * (cailloux > 0.7) - (0.10 * (g(53, 32, 3) > 0.62) if nom == "foret" else 0)
    elif nom == "roche":
        fentes = Br.tuile(N, 61, 8, 5, 0.55)
        strates = 0.5 + 0.5 * np.sin(2 * np.pi * (v * 6 + 0.4 * g(62, 4, 3)))
        h = 0.7 * fentes + 0.3 * strates
        gris = 0.70 + 0.25 * (fentes - 0.5) + 0.10 * (strates - 0.5) - 0.18 * (np.abs(fentes - 0.5) < 0.03)
    elif nom == "sable":
        rides = 0.5 + 0.5 * np.sin(2 * np.pi * (u * 9 + 1.2 * g(71, 4, 3)))
        grain = g(72, 256, 1)
        h = 0.7 * rides + 0.3 * grain
        gris = 0.74 + 0.06 * (rides - 0.5) + 0.14 * (grain - 0.5)
    elif nom == "vagues":
        h = 0.6 * Br.tuile(N, 81, 6, 5, 0.55) + 0.4 * Br.tuile(N, 82, 24, 3, 0.5)
        gris = np.full((N, N), MOYENNE)
    else:
        raise KeyError(nom)
    gris = np.clip(gris * (MOYENNE / max(1e-6, float(np.mean(gris)))), 0.05, 1.0)
    return gris, h


def normales(h, force):
    """Carte de normales (espace tangent, vert vers le haut de la texture) d'une hauteur sans couture."""
    dx = (np.roll(h, -1, axis=1) - np.roll(h, 1, axis=1)) * 0.5 * force * (N / 256)
    dy = (np.roll(h, -1, axis=0) - np.roll(h, 1, axis=0)) * 0.5 * force * (N / 256)
    n = np.stack([-dx, -dy, np.ones_like(h)], axis=-1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return 0.5 + 0.5 * n


def _ecrire(tableau_rgb, chemin):
    import facades as F
    t = F.Toile.__new__(F.Toile)
    t.w = t.hp = tableau_rgb.shape[0]
    t.c = np.ones((t.hp, t.w, 4))
    t.c[..., :3] = tableau_rgb
    t.enregistrer(chemin)
    # Blender enregistre l'image en sRGB depuis des valeurs linéaires : on écrit des valeurs déjà « vues » (gris, normales) ;
    # Unreal lit les normales sans sRGB (construire.py) : les octets doivent être les valeurs mêmes -> pas de conversion ici
    return chemin


def pluie():
    """Traits de pluie (512², sans couture) : fines lignes verticales claires sur fond noir (le noir est transparent dans Unreal)."""
    n = 512
    rng = np.random.default_rng(97)
    c = np.zeros((n, n))
    for _ in range(1700):                                   # plus fine et plus dense (juges du 06/11)
        x = int(rng.integers(0, n))
        y0 = int(rng.integers(0, n))
        longueur = int(rng.integers(10, 42))
        force = rng.uniform(0.25, 0.75)
        ys = (y0 + np.arange(longueur)) % n
        c[ys, x] = np.maximum(c[ys, x], force * np.linspace(0.2, 1.0, longueur))
    return _ecrire(np.repeat(c[..., None], 3, axis=2), os.path.join(DOSSIER, "pluie.png"))


def salissure():
    """Coulures des façades (512², sans couture, gris de 0,62 à 1) : traînées verticales fines et irrégulières, plus marquées par
    plaques ; posées dans Unreal à l'échelle du monde (25 m x 12,5 m), elles ne se répètent pas d'une travée à l'autre."""
    n = 512
    trainees = Br.tuile(n, 404, cellules=48, octaves=3, gain=0.5)[0]           # une rangée : position des traînées (x)
    plaques = Br.tuile(n, 405, cellules=3, octaves=3, gain=0.5)                 # où la façade est sale (x, y)
    longues = Br.tuile(n, 406, cellules=2, octaves=2, gain=0.5)[:, 0]           # une colonne : longueur des traînées (y)
    t = np.clip((trainees[None, :] - 0.45) * 3.0, 0.0, 1.0) * np.clip((longues[:, None] - 0.25) * 2.0, 0.0, 1.0)
    p = np.clip((plaques - 0.35) * 2.5, 0.0, 1.0)
    c = 1.0 - 0.38 * np.clip(0.75 * t + 0.45 * p * (0.4 + 0.6 * t), 0.0, 1.0)
    return _ecrire(np.repeat(c[..., None], 3, axis=2), os.path.join(DOSSIER, "salissure.png"))


def construire():
    """Écrit toutes les textures ; rend {famille: (chemin du grain, chemin des normales, taille m)} et le chemin du macro."""
    os.makedirs(DOSSIER, exist_ok=True)
    sortie = {}
    for nom, (taille, force) in FAMILLES.items():
        gris, h = famille(nom)
        a = _ecrire(np.repeat(gris[..., None], 3, axis=2), os.path.join(DOSSIER, f"sol_{nom}.png"))
        b = _ecrire(normales(h, force), os.path.join(DOSSIER, f"sol_{nom}_n.png"))
        sortie[nom] = (a, b, taille)
    pluie()
    salissure()
    macro = Br.tuile(512, 91, 4, 5, 0.6)
    m = _ecrire(np.repeat(macro[..., None], 3, axis=2)[:512, :512], os.path.join(DOSSIER, "sol_macro.png"))
    return sortie, m
