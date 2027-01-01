"""Constructeur de la ville neuve, maquette 1 faite dans Blender (fiche TASKS/TM3-ville-neuve.md, TM3d tâche 6). Script d'Unreal :

  1. blender.exe -b --factory-startup --python Tools/ville_neuve/blender/maquette.py
  2. blender.exe -b Saved/Claude/TM3/blender/maquette.blend --python Tools/ville_neuve/blender/exporter.py -- fbx
  3. python -I Tools/ville_neuve/lancer_unreal.py construire

Monte /Game/VilleNeuve/L_VilleNeuve (World Partition) d'après les fichiers de Blender (Saved/Claude/TM3/blender/) :
  - les maillages (fbx/*.fbx : sol, tabliers, eau, ouvrages, marquages, éclairage des tunnels, bâtiments ; une pièce par tuile de
    550 m), importés par FbxFactory (combine_meshes ; piège noté), matières par nom de case (matieres.json), collision
    « complexe = simple » pour ce qui se touche, aucune pour l'eau, les marquages et l'éclairage ;
  - les textures des façades (textures/*.png) ;
  - les arbres (arbres.csv) et le mobilier de rue (Data/VilleNeuve/Mobilier_VilleNeuve.csv) en instances (un composant à instances
    hiérarchiques par modèle), sans collision en TM3d : la casse de TM3e les rendra cassables ;
  - soleil de fin de journée, ciel, lumière du ciel, brume, départs, voitures garées, murs invisibles au bord.
Tout ce qui est posé porte l'étiquette ETIQUETTE et reste chargé en permanence ; reconstruire efface d'abord ce qui porte l'étiquette
et les maillages de la maquette précédente. Bilan : Saved/Claude/TM3/construire.txt.
"""
import csv
import glob
import json
import math
import os
import time

import unreal

import packs as PK
import plan as P

DOSSIER = "/Game/VilleNeuve"
CARTE = DOSSIER + "/L_VilleNeuve"
MAILLAGES = DOSSIER + "/Maillages"
MODELES = DOSSIER + "/Modeles"
TEXTURES = DOSSIER + "/Textures"
MATIERES = DOSSIER + "/Materiaux"
PHYSIQUE = DOSSIER + "/Physique"
# S9 decor-ville (11/11) : ce qui vient des fichiers fournis (Fab, itch) est rangé hors Git, comme les packs du créateur
FAB = "/Game/Fab_VilleNeuve"
FAB_TEXTURES = FAB + "/Textures"
FAB_MODELES = FAB + "/Modeles"
FAB_CHEMINS = set()
ETIQUETTE = "VilleNeuve"
BLENDER = os.path.join(P.SORTIE, "blender")
BILAN = os.path.join(P.SORTIE, "construire.txt")
SANS_COLLISION = ("VN_Eau_", "VN_Marquages_", "VN_Eclairage_", "VN_Decor_")     # le décor est hors de la zone de jeu
SOLIDES = {"VN_Mob_Barriere", "VN_Mob_Barriere_vauban"}
MARCHABLES = {"VN_Bateau_Yacht"}   # 06/11 : le yacht du milliardaire à quai : on monte à bord (collision complexe = simple)
# 08/11 : modèles importés même sans instance sur la carte (la plaque « verre brisé » que la casse pose sur une vitre cassée)
MODELES_SANS_INSTANCE = {"VN_Mob_Verre_brise"}
NANITE_OBJETS = {"VN_Mob_Lampadaire", "VN_Mob_Scooter", "VN_Mob_Barriere_vauban", "VN_Bateau_Yacht", "VN_Mob_Climatiseur"}
# objets des packs du créateur à la place de nos modèles (City Streets depuis le 06/11 ; S9 du 11/11 : DZ_Assets, Mega Street Props,
# reste de City Streets, FBX fournis par Fab) : Data/VilleNeuve/Packs.csv, lu par packs.py (nom -> maillages, échelle, lacet ajouté)
# matières physiques : les noms que lit le plugin de conduite (DVKVehicleComponent.cpp l. 51-53), et ce qui glisse (murs)
PHYSIQUES = {"PhysicalMaterial_Tarmac": None, "PhysicalMaterial_Curb": None, "PhysicalMaterial_Grass": None,
             "PM_VN_Glissiere": 0.1}
COMBINAISON_MIN = {"PM_VN_Glissiere"}
PHYSIQUE_DE = {"VN_Asphalte": "PhysicalMaterial_Tarmac", "VN_Paves": "PhysicalMaterial_Tarmac", "VN_Peinture": "PhysicalMaterial_Tarmac",
               "VN_Parking": "PhysicalMaterial_Tarmac", "VN_Terre": "PhysicalMaterial_Grass", "VN_Herbe": "PhysicalMaterial_Grass",
               "VN_Herbe_Ville": "PhysicalMaterial_Grass", "VN_Herbe_Parc": "PhysicalMaterial_Grass", "VN_Jardin": "PhysicalMaterial_Grass",
               "VN_Champ_Ble": "PhysicalMaterial_Grass", "VN_Champ_Vert": "PhysicalMaterial_Grass",
               "VN_Champ_Colza": "PhysicalMaterial_Grass", "VN_Champ_Lavande": "PhysicalMaterial_Grass", "VN_Champ_Vigne": "PhysicalMaterial_Grass", "VN_Sol_Foret": "PhysicalMaterial_Grass", "VN_Sable": "PhysicalMaterial_Grass",
               "VN_Roche": "PhysicalMaterial_Grass", "VN_Garde_Corps": "PM_VN_Glissiere", "VN_Beton": "PM_VN_Glissiere",
               "VN_Beton_Sol": "PhysicalMaterial_Curb"}
# fin de journée dorée (TM3g lot A, images d'ambiance) : soleil très bas à l'ouest-sud-ouest, au-dessus de la mer ; l'atmosphère le
# rougit d'elle-même ; nuages en volume, brume de distance (air et brume de hauteur), étalonnage chaud
SOLEIL = dict(pitch=-8.0, yaw=95.0, lux=8.0, temperature=5400.0)   # de côté pour les vues vers le nord (juges)        # l'atmosphère le rougit déjà (comparaison du 05/11)
NUAGES = dict(bas_km=3.0, epaisseur_km=1.8, couverture=0.09, densite=0.35, albedo=(1.0, 0.88, 0.8),   # rose-orangé (juges, tour 14)
              couvert_couverture=1.0, couvert_densite=1.6)   # ciel dégagé, soleil visible (image 1)
LUX_SOLEIL_JEU = 8.0           # en jeu comme dans l'éditeur (tour 25 : 14 ; la vraie cause du soleil faible était l'ombre des nuages)
HEURE_DE_DEPART = 14.0          # TM3g : l'heure tourne et la météo change ; 13/11 (chef et S15) : départ en plein jour, 14 h (19,9 avant :
#                                 soleil rasant, troncs orange et mer olive sur les captures)
# 06/11 (essai du créateur : « le temps dans le jeu doit être de 2 heures sur 24 heures ») : une journée de jeu = 2 h réelles
# (48 min avant, comme GTA V)
# 01/01/2027 (DA9) : 13 min de nuit sur une partie de 40 ; 1 h de jeu = 12 min (Config/DefaultEngine.ini fait foi)
MINUTES_PAR_JOUR = 288.0
# 06/11 (essai du créateur : « la ville pendant la nuit trop sombre on ne voit rien ») : photo de nuit du tour 27 à 12/255 de
# luminosité médiane, 46 % de noir. Méthode (fiche TM3, « Nuit lisible ») : les jeux trichent avec une lune douce et un
# remplissage du ciel, les zones les plus sombres juste au-dessus du noir, une lune bleutée (effet Purkinje) ; la nuit reste plus
# sombre que le jour d'environ 1 cran d'exposition au lieu de 2,6. Cible : médiane 35 à 55/255, moins de 10 % de noir.
# tour 28 (mesure) : 0,45 / 0,20 -> médiane 33/255, 26 % de noir : les ombres de la lune restent noires et le ciel paraît de jour ;
# tour 29 : plus de ciel pour déboucher les ombres, un peu moins de lune (ombres gardées, plus douces)
NUIT = dict(exposition=-1.0, lune=0.40, ciel=0.32, brume=0.15)     # avant le 06/11 au soir : -2.3, 0.14, 0.06, 0.08
# tour 18 (juges du tour 16, grille « stylisé » : « retirer le voile brun-orangé, ciel bleu franc, lointains bleutés, ombres
# bleutées » ; à garder : la lumière dorée et les couchers sur la mer) : le soleil garde sa couleur, la brume passe du brun au
# gris-bleu, la lueur orange se resserre autour du soleil, le blanc est moins chaud, le ciel n'a plus de teinte magenta
BRUME = dict(densite=0.0028, decroissance=0.10, teinte=(0.32, 0.35, 0.40), lueur_soleil=(1.0, 0.62, 0.40), exposant_lueur=16.0,
             debut_m=150.0, volume_km=4.0)
CIEL = dict(mie=0.007, anisotropie=0.88, perspective=1.0, debut_perspective_km=3.0, luminance=(0.98, 1.0, 1.04),
            diffusion_multiple=1.3)   # (ozone laissé au réglage du moteur, 0,001881 : à 1,7 le ciel devenait noir, tour 15)
# tour 27 (juges du tour 26) : le soleil revenu (ombres des nuages coupées), les réglages poussés vers le chaud pour compenser
# l'ancien soleil bloqué donnaient des façades « jaune fluo » et une herbe citron : saturation et gains ramenés vers le neutre,
# lumières moins saturées, ombres plus bleues, un tiers de diaphragme en moins
ETALONNAGE = dict(saturation=1.02, contraste=1.18, blanc_k=6500.0, gain=(0.99, 1.0, 1.02),    # moins sépia (juges du tour 8)
                  bloom=0.8, vignette=0.32, biais=-0.3,
                  gain_ombres=(0.92, 0.97, 1.10), gain_lumieres=(1.0, 0.99, 0.97), saturation_lumieres=0.92)
ACTEURS_DE = {"formes": (), "departs": ("Depart_",),
              "lumiere": ("VN_Soleil", "VN_Ciel", "VN_LumiereCiel", "VN_Brume", "VN_Nuages", "VN_Etalonnage"),
              "decor": ("VN_Decor",), "bords": ("VN_Bord_",), "kits": ("VN_Kit_",), "eau": ("VN_EauFlux_",), "reliefs": ("VN_Relief_",), "facades": ("VN_Fac_",),
              # S9 : arbres, mobilier, packs, voitures garées, bateaux, halos, détails (reconstruction partielle « instances »)
              "decalques": ("VN_Decal_",),
              "instances": ("VN_Arbres_et_mobilier", "VN_Arbre_", "VN_Mob_", "VN_Pack_", "VN_Voiture_", "VN_Bateau_", "VN_Halo_",
                            "VN_Detail_")}
DOSSIERS_FABRIQUES = [os.path.join(P.RACINE, "Content", "VilleNeuve"), os.path.join(P.RACINE, "Content", "__ExternalActors__", "VilleNeuve")]

ACTEURS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
NIVEAUX = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
bilan = []
compte = {"acteurs": 0, "maillages": 0, "triangles": 0, "instances": 0}


def note(texte):
    bilan.append(texte)
    unreal.log("TM3 construire : " + texte)


def lineaire(hexa):
    def un(c):
        c = c / 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return unreal.LinearColor(un(int(hexa[1:3], 16)), un(int(hexa[3:5], 16)), un(int(hexa[5:7], 16)), 1.0)


def charger_ou_creer(nom, dossier, classe, fabrique):
    chemin = f"{dossier}/{nom}"
    if EAL.does_asset_exist(chemin):
        return EAL.load_asset(chemin)
    return OUTILS.create_asset(nom, dossier, classe, fabrique)


def finir(acteur, nom):
    acteur.set_actor_label(nom)
    acteur.tags = [ETIQUETTE]
    acteur.set_editor_property("is_spatially_loaded", False)
    compte["acteurs"] += 1
    return acteur


# ---------------------------------------------------------------- matières

def _parametre(m, classe, nom, x, y):
    e = MEL.create_material_expression(m, classe, x, y)
    e.set_editor_property("parameter_name", nom)
    return e


def matiere_de_base(nom, texture):
    """M_VN_Base (couleur) ou M_VN_Facade (texture x couleur des sommets x couleur) : rugosité, métal, lumière."""
    chemin = f"{MATIERES}/{nom}"
    if EAL.does_asset_exist(chemin):
        EAL.delete_asset(chemin)
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    couleur = _parametre(m, unreal.MaterialExpressionVectorParameter, "Couleur", -900, -100)
    couleur.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    base = couleur
    if texture:
        tex = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Texture", -900, 150)
        sommets = MEL.create_material_expression(m, unreal.MaterialExpressionVertexColor, -900, 400)
        a = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -600, 100)
        MEL.connect_material_expressions(tex, "RGB", a, "A")
        MEL.connect_material_expressions(sommets, "", a, "B")
        b = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, 0)
        MEL.connect_material_expressions(a, "", b, "A")
        MEL.connect_material_expressions(couleur, "", b, "B")
        sale = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 0)
        MEL.connect_material_expressions(b, "", sale, "A")
        MEL.connect_material_expressions(_salissure(m, -700, -500), "", sale, "B")
        base = sale
        if METEO.get("enduit"):                             # S9 : grain d'enduit des murs
            facteur, normale = _enduit(m, -700, -1700)
            grain = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -120, 0)
            MEL.connect_material_expressions(sale, "", grain, "A")
            MEL.connect_material_expressions(facteur, "", grain, "B")
            base = grain
            MEL.connect_material_property(normale, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rug = _parametre(m, unreal.MaterialExpressionScalarParameter, "Rugosite", -900, 650)
    rug.set_editor_property("default_value", 0.85)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    met = _parametre(m, unreal.MaterialExpressionScalarParameter, "Metal", -900, 800)
    MEL.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)
    lum = _parametre(m, unreal.MaterialExpressionScalarParameter, "Lumiere", -900, 950)
    em = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, 900)
    MEL.connect_material_expressions(base, "", em, "A")
    MEL.connect_material_expressions(lum, "", em, "B")
    MEL.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    return m


def _salissure(m, x, y):
    """Facteur de salissure (≈0,62 à 1) d'une façade au point du monde : texture SALISSURE posée le long du mur (coordonnée u =
    position le long du mur, d'après la normale ; v = hauteur), 25 m x 12,5 m par motif ; « Salissure » règle la force (0 à 1)."""
    pos = _expr(m, unreal.MaterialExpressionWorldPosition, x - 900, y)
    nrm = _expr(m, unreal.MaterialExpressionVertexNormalWS, x - 900, y + 150)
    xy = _expr(m, unreal.MaterialExpressionComponentMask, x - 750, y, r=True, g=True, b=False, a=False)
    _lier(pos, "", xy, "")
    nx = _expr(m, unreal.MaterialExpressionComponentMask, x - 750, y + 120, r=True, g=False, b=False, a=False)
    _lier(nrm, "", nx, "")
    ny = _expr(m, unreal.MaterialExpressionComponentMask, x - 750, y + 200, r=False, g=True, b=False, a=False)
    _lier(nrm, "", ny, "")
    moins = _expr(m, unreal.MaterialExpressionMultiply, x - 620, y + 200, const_b=-1.0)
    _lier(ny, "", moins, "A")
    le_long = _expr(m, unreal.MaterialExpressionAppendVector, x - 500, y + 150)
    _lier(moins, "", le_long, "A")
    _lier(nx, "", le_long, "B")
    u = _expr(m, unreal.MaterialExpressionDotProduct, x - 380, y + 50)
    _lier(xy, "", u, "A")
    _lier(le_long, "", u, "B")
    z = _expr(m, unreal.MaterialExpressionComponentMask, x - 750, y - 120, r=False, g=False, b=True, a=False)
    _lier(pos, "", z, "")
    uv = _expr(m, unreal.MaterialExpressionAppendVector, x - 260, y)
    _lier(u, "", uv, "A")
    _lier(z, "", uv, "B")
    echelle = _expr(m, unreal.MaterialExpressionConstant2Vector, x - 260, y + 120, r=1.0 / 2500.0, g=-1.0 / 1250.0)
    uvs = _expr(m, unreal.MaterialExpressionMultiply, x - 150, y)
    _lier(uv, "", uvs, "A")
    _lier(echelle, "", uvs, "B")
    tex = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Coulures", x - 40, y)
    tex.set_editor_property("texture", METEO["salissure"])
    tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    _lier(uvs, "", tex, "UVs")
    force = _parametre(m, unreal.MaterialExpressionScalarParameter, "Salissure", x - 40, y + 220)
    force.set_editor_property("default_value", 1.0)
    un = _expr(m, unreal.MaterialExpressionConstant, x + 100, y - 60, r=1.0)
    f = _expr(m, unreal.MaterialExpressionLinearInterpolate, x + 200, y)
    _lier(un, "", f, "A")
    _lier(tex, "R", f, "B")
    _lier(force, "", f, "Alpha")
    return f


def _enduit(m, x, y):
    """S9 : grain d'enduit (scan Megascans « Stucco Facade », 2 x 2 m) posé le long du mur comme les coulures, sur les murs
    seulement (pas les toits ni les sols) : (facteur de couleur ≈ 0,84 à 1,16, normales, force). « Enduit » règle la force (0 à 1)."""
    grain, relief = METEO["enduit"]
    pos = _expr(m, unreal.MaterialExpressionWorldPosition, x - 900, y)
    nrm = _expr(m, unreal.MaterialExpressionVertexNormalWS, x - 900, y + 150)
    xy = _expr(m, unreal.MaterialExpressionComponentMask, x - 750, y, r=True, g=True, b=False, a=False)
    _lier(pos, "", xy, "")
    nx = _expr(m, unreal.MaterialExpressionComponentMask, x - 750, y + 120, r=True, g=False, b=False, a=False)
    _lier(nrm, "", nx, "")
    ny = _expr(m, unreal.MaterialExpressionComponentMask, x - 750, y + 200, r=False, g=True, b=False, a=False)
    _lier(nrm, "", ny, "")
    nz = _expr(m, unreal.MaterialExpressionComponentMask, x - 750, y + 280, r=False, g=False, b=True, a=False)
    _lier(nrm, "", nz, "")
    moins = _expr(m, unreal.MaterialExpressionMultiply, x - 620, y + 200, const_b=-1.0)
    _lier(ny, "", moins, "A")
    le_long = _expr(m, unreal.MaterialExpressionAppendVector, x - 500, y + 150)
    _lier(moins, "", le_long, "A")
    _lier(nx, "", le_long, "B")
    u = _expr(m, unreal.MaterialExpressionDotProduct, x - 380, y + 50)
    _lier(xy, "", u, "A")
    _lier(le_long, "", u, "B")
    z = _expr(m, unreal.MaterialExpressionComponentMask, x - 750, y - 120, r=False, g=False, b=True, a=False)
    _lier(pos, "", z, "")
    uv = _expr(m, unreal.MaterialExpressionAppendVector, x - 260, y)
    _lier(u, "", uv, "A")
    _lier(z, "", uv, "B")
    echelle = _expr(m, unreal.MaterialExpressionConstant2Vector, x - 260, y + 120, r=1.0 / 200.0, g=-1.0 / 200.0)
    uvs = _expr(m, unreal.MaterialExpressionMultiply, x - 150, y)
    _lier(uv, "", uvs, "A")
    _lier(echelle, "", uvs, "B")
    g = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "EnduitGrain", x - 40, y)
    g.set_editor_property("texture", grain)
    g.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    _lier(uvs, "", g, "UVs")
    n = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "EnduitRelief", x - 40, y + 250)
    n.set_editor_property("texture", relief)
    n.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    _lier(uvs, "", n, "UVs")
    force = _parametre(m, unreal.MaterialExpressionScalarParameter, "Enduit", x - 40, y + 500)
    force.set_editor_property("default_value", 0.8)
    absz = _expr(m, unreal.MaterialExpressionAbs, x - 620, y + 300)
    _lier(nz, "", absz, "")
    inv = _expr(m, unreal.MaterialExpressionOneMinus, x - 500, y + 300)
    _lier(absz, "", inv, "")
    raide = _expr(m, unreal.MaterialExpressionMultiply, x - 380, y + 300, const_b=4.0)
    _lier(inv, "", raide, "A")
    mur = _expr(m, unreal.MaterialExpressionSaturate, x - 260, y + 300)
    _lier(raide, "", mur, "")
    f = _expr(m, unreal.MaterialExpressionMultiply, x + 120, y + 450)
    _lier(force, "", f, "A")
    _lier(mur, "", f, "B")
    g8 = _expr(m, unreal.MaterialExpressionMultiply, x + 120, y, const_b=0.8)
    _lier(g, "R", g8, "A")
    g6 = _expr(m, unreal.MaterialExpressionAdd, x + 220, y, const_b=0.6)
    _lier(g8, "", g6, "A")
    un = _expr(m, unreal.MaterialExpressionConstant, x + 220, y - 80, r=1.0)
    facteur = _expr(m, unreal.MaterialExpressionLinearInterpolate, x + 350, y)
    _lier(un, "", facteur, "A")
    _lier(g6, "", facteur, "B")
    _lier(f, "", facteur, "Alpha")
    plat = _expr(m, unreal.MaterialExpressionConstant3Vector, x + 220, y + 200, constant=unreal.LinearColor(0, 0, 1, 1))
    normale = _expr(m, unreal.MaterialExpressionLinearInterpolate, x + 350, y + 250)
    _lier(plat, "", normale, "A")
    _lier(n, "RGB", normale, "B")
    _lier(f, "", normale, "Alpha")
    return facteur, normale


def _expr(m, classe, x, y, **valeurs):
    e = MEL.create_material_expression(m, classe, x, y)
    for k, v in valeurs.items():
        e.set_editor_property(k, v)
    return e


def _lier(a, sortie, b, entree):
    if not MEL.connect_material_expressions(a, sortie, b, entree):
        raise RuntimeError(f"liaison refusée : {a.get_name()}.{sortie} -> {b.get_name()}.{entree}")


FENETRE_NUIT = (0.22, 0.13, 0.055)       # la lueur d'une fenêtre allumée (la même que Tools/facades/importer.py)
METEO = {}       # « mpc » : la collection de paramètres de la météo (Humidite, Pluie), posée par l'acteur du ciel (C++)


def collection_meteo():
    """MPC_VN_Meteo : Humidite (sol mouillé, 0 à 1) et Pluie (0 à 1), réglées en jeu par AHotPointCiel."""
    # gardée d'une construction à l'autre (les matières s'y réfèrent : l'effacer échouerait), ses paramètres réécrits
    mpc = charger_ou_creer("MPC_VN_Meteo", MATIERES, unreal.MaterialParameterCollection,
                           unreal.MaterialParameterCollectionFactoryNew())
    if mpc is None:
        raise RuntimeError("MPC_VN_Meteo : création impossible")
    existants = {str(c.get_editor_property("parameter_name")) for c in mpc.get_editor_property("scalar_parameters")}
    if existants == {"Humidite", "Pluie", "Nuit"}:
        METEO["mpc"] = mpc
        return mpc
    params = []
    for nom in ("Humidite", "Pluie", "Nuit"):
        c = unreal.CollectionScalarParameter()
        c.set_editor_property("parameter_name", nom)
        c.set_editor_property("default_value", 0.0)
        params.append(c)
    mpc.set_editor_property("scalar_parameters", params)
    EAL.save_loaded_asset(mpc)
    METEO["mpc"] = mpc
    return mpc


def matiere_pluie(texture):
    """M_VN_Pluie : rideau de pluie (cylindre autour de la caméra) : traits qui tombent, transparents, sans lumière."""
    nom = "M_VN_Pluie"
    # l'acteur du ciel de la carte ouverte s'y réfère : l'effacer échoue ; on la vide et on la refait
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        m = EAL.load_asset(f"{MATIERES}/{nom}")
        MEL.delete_all_material_expressions(m)
    else:
        m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    if m is None:
        raise RuntimeError("M_VN_Pluie : création impossible")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    uv = _expr(m, unreal.MaterialExpressionTextureCoordinate, -1400, 0, u_tiling=10.0, v_tiling=3.0)
    pan = _expr(m, unreal.MaterialExpressionPanner, -1150, 0, speed_x=0.0, speed_y=-1.7)
    _lier(uv, "", pan, "Coordinate")
    t = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Traits", -900, 0)
    t.set_editor_property("texture", texture)
    t.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    _lier(pan, "", t, "UVs")
    force = _parametre(m, unreal.MaterialExpressionScalarParameter, "Force", -900, 300)
    force.set_editor_property("default_value", 1.0)
    a = _expr(m, unreal.MaterialExpressionMultiply, -600, 100)
    _lier(t, "R", a, "A")
    _lier(force, "", a, "B")
    op = _expr(m, unreal.MaterialExpressionMultiply, -400, 200)
    k = _expr(m, unreal.MaterialExpressionConstant, -600, 300, r=0.4)
    _lier(a, "", op, "A")
    _lier(k, "", op, "B")
    MEL.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    em = _expr(m, unreal.MaterialExpressionMultiply, -400, 0)
    k2 = _expr(m, unreal.MaterialExpressionConstant, -600, -100, r=0.8)
    _lier(a, "", em, "A")
    _lier(k2, "", em, "B")
    MEL.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    METEO["pluie"] = m
    return m


def matiere_sol(defaut_grain, defaut_relief):
    """M_VN_Sol (TM3g lot C) : couleur x grain (texture en gris, sans couture, posée par les coordonnées du sol en mètres x
    Frequence) x variation à grande échelle (Macro) x Gain ; relief (normales) ; rugosité, métal."""
    nom = "M_VN_Sol"
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        EAL.delete_asset(f"{MATIERES}/{nom}")
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    T = unreal.MaterialSamplerType
    uv = _expr(m, unreal.MaterialExpressionTextureCoordinate, -1600, 0)
    freq = _parametre(m, unreal.MaterialExpressionScalarParameter, "Frequence", -1600, 150)
    freq.set_editor_property("default_value", 0.33)
    a = _expr(m, unreal.MaterialExpressionMultiply, -1400, 50)
    _lier(uv, "", a, "A")
    _lier(freq, "", a, "B")
    grain = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Grain", -1150, -150)
    grain.set_editor_property("texture", defaut_grain)
    grain.set_editor_property("sampler_type", T.SAMPLERTYPE_LINEAR_COLOR)
    _lier(a, "", grain, "UVs")
    relief = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Relief", -1150, 250)
    relief.set_editor_property("texture", defaut_relief)
    relief.set_editor_property("sampler_type", T.SAMPLERTYPE_NORMAL)
    _lier(a, "", relief, "UVs")
    mf = _parametre(m, unreal.MaterialExpressionScalarParameter, "FrequenceMacro", -1600, 450)
    mf.set_editor_property("default_value", 1.0 / 45.0)
    b = _expr(m, unreal.MaterialExpressionMultiply, -1400, 450)
    _lier(uv, "", b, "A")
    _lier(mf, "", b, "B")
    macro = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Macro", -1150, 500)
    macro.set_editor_property("texture", defaut_grain)
    macro.set_editor_property("sampler_type", T.SAMPLERTYPE_LINEAR_COLOR)
    _lier(b, "", macro, "UVs")
    bas = _expr(m, unreal.MaterialExpressionConstant, -900, 600, r=0.78)
    haut = _expr(m, unreal.MaterialExpressionConstant, -900, 680, r=1.18)
    var = _expr(m, unreal.MaterialExpressionLinearInterpolate, -750, 550)
    _lier(bas, "", var, "A")
    _lier(haut, "", var, "B")
    _lier(macro, "R", var, "Alpha")
    couleur1 = _parametre(m, unreal.MaterialExpressionVectorParameter, "Couleur", -1100, -350)
    couleur1.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    couleur2 = _parametre(m, unreal.MaterialExpressionVectorParameter, "Couleur2", -1100, -250)
    couleur2.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    lente = _expr(m, unreal.MaterialExpressionConstant, -1600, 650, r=0.37)
    b2 = _expr(m, unreal.MaterialExpressionMultiply, -1400, 650)
    _lier(b, "", b2, "A")
    _lier(lente, "", b2, "B")
    macro2 = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Macro2", -1150, 700)
    macro2.set_editor_property("texture", defaut_grain)
    macro2.set_editor_property("sampler_type", T.SAMPLERTYPE_LINEAR_COLOR)
    _lier(b2, "", macro2, "UVs")
    couleur = _expr(m, unreal.MaterialExpressionLinearInterpolate, -900, -300)
    _lier(couleur1, "", couleur, "A")
    _lier(couleur2, "", couleur, "B")
    _lier(macro2, "R", couleur, "Alpha")
    gain = _parametre(m, unreal.MaterialExpressionScalarParameter, "Gain", -900, -450)
    gain.set_editor_property("default_value", 1.0 / 0.72)
    c1 = _expr(m, unreal.MaterialExpressionMultiply, -600, -250)
    _lier(couleur, "", c1, "A")
    _lier(grain, "RGB", c1, "B")
    c2 = _expr(m, unreal.MaterialExpressionMultiply, -450, -150)
    _lier(c1, "", c2, "A")
    _lier(var, "", c2, "B")
    c3 = _expr(m, unreal.MaterialExpressionMultiply, -300, -150)
    _lier(c2, "", c3, "A")
    _lier(gain, "", c3, "B")
    humide = _expr(m, unreal.MaterialExpressionCollectionParameter, -600, 1000, collection=METEO["mpc"],
                   parameter_name="Humidite")
    sombre = _expr(m, unreal.MaterialExpressionLinearInterpolate, -150, -100)
    un = _expr(m, unreal.MaterialExpressionConstant, -300, -50, r=1.0)
    mouille = _expr(m, unreal.MaterialExpressionConstant, -300, 0, r=0.55)
    _lier(un, "", sombre, "A")
    _lier(mouille, "", sombre, "B")
    _lier(humide, "", sombre, "Alpha")
    c4 = _expr(m, unreal.MaterialExpressionMultiply, -50, -150)
    _lier(c3, "", c4, "A")
    _lier(sombre, "", c4, "B")
    MEL.connect_material_property(c4, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(relief, "RGB", unreal.MaterialProperty.MP_NORMAL)
    rug = _parametre(m, unreal.MaterialExpressionScalarParameter, "Rugosite", -600, 800)
    rug.set_editor_property("default_value", 0.85)
    luisant = _expr(m, unreal.MaterialExpressionConstant, -600, 900, r=0.12)
    r_ = _expr(m, unreal.MaterialExpressionLinearInterpolate, -300, 850)
    _lier(rug, "", r_, "A")
    _lier(luisant, "", r_, "B")
    _lier(humide, "", r_, "Alpha")
    MEL.connect_material_property(r_, "", unreal.MaterialProperty.MP_ROUGHNESS)
    met = _parametre(m, unreal.MaterialExpressionScalarParameter, "Metal", -600, 900)
    MEL.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)
    m.set_editor_property("used_with_instanced_static_meshes", True)   # casse (TM3e) : « fix material usage flag » sur MI_VN_Beton
    MEL.recompile_material(m)
    return m


def matiere_photo(couleur, relief, rugosite, macro):
    """M_VN_Photo (TM3g) : une texture photographiée (couleur, normales DirectX, rugosité) à sa taille réelle ; la même couleur prise
    une seconde fois, plus grande et décalée, mêlée par plaques (Macro2) pour casser la répétition ; variation de clarté (Macro) ;
    sol mouillé (MPC_VN_Meteo.Humidite) : plus sombre et luisant."""
    nom = "M_VN_Photo"
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        EAL.delete_asset(f"{MATIERES}/{nom}")
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    T = unreal.MaterialSamplerType
    uv = _expr(m, unreal.MaterialExpressionTextureCoordinate, -1800, 0)
    freq = _parametre(m, unreal.MaterialExpressionScalarParameter, "Frequence", -1800, 150)
    freq.set_editor_property("default_value", 0.5)
    a = _expr(m, unreal.MaterialExpressionMultiply, -1600, 50)
    _lier(uv, "", a, "A")
    _lier(freq, "", a, "B")
    grand = _expr(m, unreal.MaterialExpressionConstant, -1800, 300, r=0.43)
    b = _expr(m, unreal.MaterialExpressionMultiply, -1600, 250)
    _lier(a, "", b, "A")
    _lier(grand, "", b, "B")
    decal = _expr(m, unreal.MaterialExpressionConstant, -1800, 380, r=0.17)
    b2 = _expr(m, unreal.MaterialExpressionAdd, -1450, 250)
    _lier(b, "", b2, "A")
    _lier(decal, "", b2, "B")
    c1 = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Couleur", -1250, -200)
    c1.set_editor_property("texture", couleur)
    _lier(a, "", c1, "UVs")
    c2 = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Couleur2", -1250, 50)
    c2.set_editor_property("texture", couleur)
    _lier(b2, "", c2, "UVs")
    n1 = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Relief", -1250, 300)
    n1.set_editor_property("texture", relief)
    n1.set_editor_property("sampler_type", T.SAMPLERTYPE_NORMAL)
    _lier(a, "", n1, "UVs")
    r1 = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Rugosite", -1250, 550)
    r1.set_editor_property("texture", rugosite)
    r1.set_editor_property("sampler_type", T.SAMPLERTYPE_LINEAR_COLOR)
    _lier(a, "", r1, "UVs")
    mf = _parametre(m, unreal.MaterialExpressionScalarParameter, "FrequenceMacro", -1800, 700)
    mf.set_editor_property("default_value", 1.0 / 45.0)
    mm = _expr(m, unreal.MaterialExpressionMultiply, -1600, 700)
    _lier(uv, "", mm, "A")
    _lier(mf, "", mm, "B")
    macro_ = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Macro", -1250, 800)
    macro_.set_editor_property("texture", macro)
    macro_.set_editor_property("sampler_type", T.SAMPLERTYPE_LINEAR_COLOR)
    _lier(mm, "", macro_, "UVs")
    lente = _expr(m, unreal.MaterialExpressionConstant, -1800, 900, r=0.37)
    mm2 = _expr(m, unreal.MaterialExpressionMultiply, -1600, 900)
    _lier(mm, "", mm2, "A")
    _lier(lente, "", mm2, "B")
    macro2 = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Macro2", -1250, 1000)
    macro2.set_editor_property("texture", macro)
    macro2.set_editor_property("sampler_type", T.SAMPLERTYPE_LINEAR_COLOR)
    _lier(mm2, "", macro2, "UVs")
    melange = _expr(m, unreal.MaterialExpressionLinearInterpolate, -950, -100)
    _lier(c1, "RGB", melange, "A")
    _lier(c2, "RGB", melange, "B")
    _lier(macro2, "R", melange, "Alpha")
    bas = _expr(m, unreal.MaterialExpressionConstant, -1000, 700, r=0.86)
    haut = _expr(m, unreal.MaterialExpressionConstant, -1000, 760, r=1.12)
    var = _expr(m, unreal.MaterialExpressionLinearInterpolate, -800, 700)
    _lier(bas, "", var, "A")
    _lier(haut, "", var, "B")
    _lier(macro_, "R", var, "Alpha")
    teinte = _parametre(m, unreal.MaterialExpressionVectorParameter, "Teinte", -1000, -350)
    teinte.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    x1 = _expr(m, unreal.MaterialExpressionMultiply, -700, -150)
    _lier(melange, "", x1, "A")
    _lier(teinte, "", x1, "B")
    x2 = _expr(m, unreal.MaterialExpressionMultiply, -550, -100)
    _lier(x1, "", x2, "A")
    _lier(var, "", x2, "B")
    humide = _expr(m, unreal.MaterialExpressionCollectionParameter, -800, 1150, collection=METEO["mpc"],
                   parameter_name="Humidite")
    un = _expr(m, unreal.MaterialExpressionConstant, -600, 1100, r=1.0)
    mouille = _expr(m, unreal.MaterialExpressionConstant, -600, 1160, r=0.55)
    sombre = _expr(m, unreal.MaterialExpressionLinearInterpolate, -400, 1100)
    _lier(un, "", sombre, "A")
    _lier(mouille, "", sombre, "B")
    _lier(humide, "", sombre, "Alpha")
    x3 = _expr(m, unreal.MaterialExpressionMultiply, -300, -50)
    _lier(x2, "", x3, "A")
    _lier(sombre, "", x3, "B")
    MEL.connect_material_property(x3, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(n1, "RGB", unreal.MaterialProperty.MP_NORMAL)
    facteur = _parametre(m, unreal.MaterialExpressionScalarParameter, "FacteurRugosite", -1000, 600)
    facteur.set_editor_property("default_value", 1.0)
    r2 = _expr(m, unreal.MaterialExpressionMultiply, -800, 560)
    _lier(r1, "R", r2, "A")
    _lier(facteur, "", r2, "B")
    r3 = _expr(m, unreal.MaterialExpressionSaturate, -650, 560)
    _lier(r2, "", r3, "")
    luisant = _expr(m, unreal.MaterialExpressionConstant, -600, 650, r=0.12)
    rr = _expr(m, unreal.MaterialExpressionLinearInterpolate, -400, 600)
    _lier(r3, "", rr, "A")
    _lier(luisant, "", rr, "B")
    _lier(humide, "", rr, "Alpha")
    MEL.connect_material_property(rr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    m.set_editor_property("used_with_instanced_static_meshes", True)   # casse (TM3e) : « fix material usage flag » sur MI_VN_Beton
    MEL.recompile_material(m)
    return m


def matiere_eau(defaut_relief):
    """M_VN_Eau (TM3g lot C) : couleur, très lisse ; deux vagues (la même carte de normales à deux échelles) qui glissent dans deux
    directions, additionnées."""
    nom = "M_VN_Eau"
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        EAL.delete_asset(f"{MATIERES}/{nom}")
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    uv = _expr(m, unreal.MaterialExpressionTextureCoordinate, -1600, 0)
    freq = _parametre(m, unreal.MaterialExpressionScalarParameter, "Frequence", -1600, 150)
    freq.set_editor_property("default_value", 1.0 / 12.0)
    a = _expr(m, unreal.MaterialExpressionMultiply, -1400, 50)
    _lier(uv, "", a, "A")
    _lier(freq, "", a, "B")
    lent = _expr(m, unreal.MaterialExpressionConstant, -1600, 300, r=0.37)
    b = _expr(m, unreal.MaterialExpressionMultiply, -1400, 250)
    _lier(a, "", b, "A")
    _lier(lent, "", b, "B")
    p1 = _expr(m, unreal.MaterialExpressionPanner, -1200, 50, speed_x=0.018, speed_y=0.009)
    _lier(a, "", p1, "Coordinate")
    p2 = _expr(m, unreal.MaterialExpressionPanner, -1200, 250, speed_x=-0.011, speed_y=0.015)
    _lier(b, "", p2, "Coordinate")
    sorties = []
    for k, (pan, y) in enumerate(((p1, 0), (p2, 250))):
        t = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Relief" + ("" if k == 0 else "2"), -950, y)
        t.set_editor_property("texture", defaut_relief)
        t.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        _lier(pan, "", t, "UVs")
        sorties.append(t)
    somme = _expr(m, unreal.MaterialExpressionAdd, -700, 100)
    _lier(sorties[0], "RGB", somme, "A")
    _lier(sorties[1], "RGB", somme, "B")
    norme = _expr(m, unreal.MaterialExpressionNormalize, -550, 100)
    _lier(somme, "", norme, "VectorInput")
    MEL.connect_material_property(norme, "", unreal.MaterialProperty.MP_NORMAL)
    couleur = _parametre(m, unreal.MaterialExpressionVectorParameter, "Couleur", -900, -250)
    sommets = _expr(m, unreal.MaterialExpressionVertexColor, -900, -400)
    teinte = _expr(m, unreal.MaterialExpressionMultiply, -700, -300)
    _lier(couleur, "", teinte, "A")
    _lier(sommets, "", teinte, "B")
    MEL.connect_material_property(teinte, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rug = _parametre(m, unreal.MaterialExpressionScalarParameter, "Rugosite", -600, 500)
    rug.set_editor_property("default_value", 0.04)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    spec = _expr(m, unreal.MaterialExpressionConstant, -600, 600, r=0.3)        # la mer montre son bleu
    MEL.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)
    MEL.recompile_material(m)
    return m


def matiere_vitres(defaut_tex, defaut_masque, defaut_relief):
    """M_VN_Vitres (TM3g lot E) : comme M_VN_Facade (texture x couleur des sommets x couleur), plus un masque des vitres (lisses,
    elles reflètent le ciel) et les normales du relief peint (fenêtres en creux, appuis, bandeaux)."""
    nom = "M_VN_Vitres"
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        EAL.delete_asset(f"{MATIERES}/{nom}")
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    T = unreal.MaterialSamplerType
    tex = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Texture", -1100, -200)
    tex.set_editor_property("texture", defaut_tex)
    masque = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Masque", -1100, 150)
    masque.set_editor_property("texture", defaut_masque)
    masque.set_editor_property("sampler_type", T.SAMPLERTYPE_LINEAR_COLOR)
    relief = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Relief", -1100, 450)
    relief.set_editor_property("texture", defaut_relief)
    relief.set_editor_property("sampler_type", T.SAMPLERTYPE_NORMAL)
    sommets = _expr(m, unreal.MaterialExpressionVertexColor, -1100, -450)
    couleur = _parametre(m, unreal.MaterialExpressionVectorParameter, "Couleur", -1100, -650)
    couleur.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    a = _expr(m, unreal.MaterialExpressionMultiply, -800, -300)
    _lier(tex, "RGB", a, "A")
    _lier(sommets, "", a, "B")
    b = _expr(m, unreal.MaterialExpressionMultiply, -600, -300)
    _lier(a, "", b, "A")
    _lier(couleur, "", b, "B")
    sale = _expr(m, unreal.MaterialExpressionMultiply, -450, -300)
    _lier(b, "", sale, "A")
    _lier(_salissure(m, -900, -1100), "", sale, "B")
    if METEO.get("enduit"):                                 # S9 : grain d'enduit des murs, pas sur les vitres
        facteur, normale = _enduit(m, -900, -2600)
        grain = _expr(m, unreal.MaterialExpressionMultiply, -300, -300)
        _lier(sale, "", grain, "A")
        _lier(facteur, "", grain, "B")
        sale = grain
    MEL.connect_material_property(sale, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rug = _parametre(m, unreal.MaterialExpressionScalarParameter, "Rugosite", -800, 0)
    rug.set_editor_property("default_value", 0.85)
    lisse = _expr(m, unreal.MaterialExpressionConstant, -800, 80, r=0.05)
    r = _expr(m, unreal.MaterialExpressionLinearInterpolate, -500, 50)
    _lier(rug, "", r, "A")
    _lier(lisse, "", r, "B")
    _lier(masque, "R", r, "Alpha")
    MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    s1 = _expr(m, unreal.MaterialExpressionConstant, -800, 200, r=0.5)
    s2 = _expr(m, unreal.MaterialExpressionConstant, -800, 260, r=1.0)
    sp = _expr(m, unreal.MaterialExpressionLinearInterpolate, -500, 220)
    _lier(s1, "", sp, "A")
    _lier(s2, "", sp, "B")
    _lier(masque, "R", sp, "Alpha")
    MEL.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)
    met = _parametre(m, unreal.MaterialExpressionScalarParameter, "Metal", -800, 350)
    MEL.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)
    if METEO.get("enduit"):
        # mélange « whiteout » : (r.xy + e.xy, r.z * e.z), le grain effacé sur les vitres (masque)
        hors = _expr(m, unreal.MaterialExpressionOneMinus, -700, 600)
        _lier(masque, "R", hors, "")
        plat = _expr(m, unreal.MaterialExpressionConstant3Vector, -700, 700, constant=unreal.LinearColor(0, 0, 1, 1))
        e = _expr(m, unreal.MaterialExpressionLinearInterpolate, -550, 650)
        _lier(plat, "", e, "A")
        _lier(normale, "", e, "B")
        _lier(hors, "", e, "Alpha")
        r_xy = _expr(m, unreal.MaterialExpressionComponentMask, -550, 450, r=True, g=True, b=False, a=False)
        _lier(relief, "RGB", r_xy, "")
        e_xy = _expr(m, unreal.MaterialExpressionComponentMask, -400, 650, r=True, g=True, b=False, a=False)
        _lier(e, "", e_xy, "")
        r_z = _expr(m, unreal.MaterialExpressionComponentMask, -550, 520, r=False, g=False, b=True, a=False)
        _lier(relief, "RGB", r_z, "")
        e_z = _expr(m, unreal.MaterialExpressionComponentMask, -400, 720, r=False, g=False, b=True, a=False)
        _lier(e, "", e_z, "")
        somme = _expr(m, unreal.MaterialExpressionAdd, -250, 500)
        _lier(r_xy, "", somme, "A")
        _lier(e_xy, "", somme, "B")
        prod = _expr(m, unreal.MaterialExpressionMultiply, -250, 600)
        _lier(r_z, "", prod, "A")
        _lier(e_z, "", prod, "B")
        app = _expr(m, unreal.MaterialExpressionAppendVector, -120, 550)
        _lier(somme, "", app, "A")
        _lier(prod, "", app, "B")
        norm = _expr(m, unreal.MaterialExpressionNormalize, -20, 550)
        _lier(app, "", norm, "")
        MEL.connect_material_property(norm, "", unreal.MaterialProperty.MP_NORMAL)
    else:
        MEL.connect_material_property(relief, "RGB", unreal.MaterialProperty.MP_NORMAL)
    # la nuit : une vitre sur 2,5 s'allume, tirée par case de texture (une fenêtre) : hasard = frac(sin(dot(floor(uv), k)) * 43758)
    uv = _expr(m, unreal.MaterialExpressionTextureCoordinate, -1600, 900)
    case = _expr(m, unreal.MaterialExpressionFloor, -1450, 900)
    _lier(uv, "", case, "")
    k = _expr(m, unreal.MaterialExpressionConstant2Vector, -1450, 1000, r=12.9898, g=78.233)
    pt = _expr(m, unreal.MaterialExpressionDotProduct, -1300, 900)
    _lier(case, "", pt, "A")
    _lier(k, "", pt, "B")
    sinus = _expr(m, unreal.MaterialExpressionSine, -1150, 900)
    _lier(pt, "", sinus, "")
    grand = _expr(m, unreal.MaterialExpressionConstant, -1150, 1000, r=43758.5453)
    mul = _expr(m, unreal.MaterialExpressionMultiply, -1000, 900)
    _lier(sinus, "", mul, "A")
    _lier(grand, "", mul, "B")
    hasard = _expr(m, unreal.MaterialExpressionFrac, -850, 900)
    _lier(mul, "", hasard, "")
    seuil = _expr(m, unreal.MaterialExpressionConstant, -850, 1000, r=0.27)        # une fenêtre sur 3,7 (photo de nuit)
    ecart = _expr(m, unreal.MaterialExpressionSubtract, -700, 900)
    _lier(seuil, "", ecart, "A")
    _lier(hasard, "", ecart, "B")
    raide = _expr(m, unreal.MaterialExpressionConstant, -700, 1000, r=40.0)
    marche = _expr(m, unreal.MaterialExpressionMultiply, -550, 900)
    _lier(ecart, "", marche, "A")
    _lier(raide, "", marche, "B")
    allumee = _expr(m, unreal.MaterialExpressionSaturate, -400, 900)
    _lier(marche, "", allumee, "")
    nuit = _expr(m, unreal.MaterialExpressionCollectionParameter, -550, 1100, collection=METEO["mpc"], parameter_name="Nuit")
    lampe = _expr(m, unreal.MaterialExpressionConstant3Vector, -550, 1200, constant=unreal.LinearColor(*FENETRE_NUIT, 1.0))  # 27/12 : 5 sortait blanc
    e1 = _expr(m, unreal.MaterialExpressionMultiply, -250, 950)
    _lier(allumee, "", e1, "A")
    _lier(masque, "R", e1, "B")
    e2 = _expr(m, unreal.MaterialExpressionMultiply, -150, 1050)
    _lier(e1, "", e2, "A")
    _lier(nuit, "", e2, "B")
    e3 = _expr(m, unreal.MaterialExpressionMultiply, -50, 1100)
    _lier(e2, "", e3, "A")
    _lier(lampe, "", e3, "B")
    MEL.connect_material_property(e3, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    MEL.recompile_material(m)
    return m


def matiere_feuillage():
    """M_VN_Feuillage (TM3g lot D) : couleur des sommets x couleur, deux faces, faite pour Nanite et les instances."""
    nom = "M_VN_Feuillage"
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        EAL.delete_asset(f"{MATIERES}/{nom}")
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    couleur = _parametre(m, unreal.MaterialExpressionVectorParameter, "Couleur", -900, -100)
    couleur.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    sommets = _expr(m, unreal.MaterialExpressionVertexColor, -900, 150)
    a = _expr(m, unreal.MaterialExpressionMultiply, -500, 0)
    _lier(couleur, "", a, "A")
    _lier(sommets, "", a, "B")
    MEL.connect_material_property(a, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rug = _parametre(m, unreal.MaterialExpressionScalarParameter, "Rugosite", -900, 400)
    rug.set_editor_property("default_value", 0.75)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    return m


def matiere_feuillage_carte(defaut_tex):
    """M_VN_Feuillage_Carte (TM3g) : texture de feuilles à transparence x couleur des sommets x couleur ; masquée, deux faces,
    pour Nanite et les instances."""
    nom = "M_VN_Feuillage_Carte"
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        EAL.delete_asset(f"{MATIERES}/{nom}")
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    tex = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Texture", -1000, 0)
    tex.set_editor_property("texture", defaut_tex)
    sommets = _expr(m, unreal.MaterialExpressionVertexColor, -1000, 300)
    couleur = _parametre(m, unreal.MaterialExpressionVectorParameter, "Couleur", -1000, -250)
    couleur.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    a = _expr(m, unreal.MaterialExpressionMultiply, -700, 50)
    _lier(tex, "RGB", a, "A")
    _lier(sommets, "", a, "B")
    b = _expr(m, unreal.MaterialExpressionMultiply, -500, 0)
    _lier(a, "", b, "A")
    _lier(couleur, "", b, "B")
    MEL.connect_material_property(b, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(tex, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    rug = _parametre(m, unreal.MaterialExpressionScalarParameter, "Rugosite", -700, 400)
    rug.set_editor_property("default_value", 0.7)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    return m


def matiere_halo():
    """M_VN_Halo (TM3g) : la flaque de lumière d'un lampadaire sur le sol, la nuit : additive, sans lumière propre, chaude, qui
    s'éteint vers le bord du disque et le jour (MPC_VN_Meteo.Nuit)."""
    nom = "M_VN_Halo"
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        m = EAL.load_asset(f"{MATIERES}/{nom}")
        MEL.delete_all_material_expressions(m)
    else:
        m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    uv = _expr(m, unreal.MaterialExpressionTextureCoordinate, -1200, 0)
    milieu = _expr(m, unreal.MaterialExpressionConstant2Vector, -1200, 120, r=0.5, g=0.5)
    dist = _expr(m, unreal.MaterialExpressionDistance, -1000, 50)
    _lier(uv, "", dist, "A")
    _lier(milieu, "", dist, "B")
    deux = _expr(m, unreal.MaterialExpressionConstant, -1000, 160, r=2.0)
    x = _expr(m, unreal.MaterialExpressionMultiply, -850, 50)
    _lier(dist, "", x, "A")
    _lier(deux, "", x, "B")
    un_moins = _expr(m, unreal.MaterialExpressionOneMinus, -700, 50)
    _lier(x, "", un_moins, "")
    sat = _expr(m, unreal.MaterialExpressionSaturate, -560, 50)
    _lier(un_moins, "", sat, "")
    carre = _expr(m, unreal.MaterialExpressionMultiply, -420, 50)
    _lier(sat, "", carre, "A")
    _lier(sat, "", carre, "B")
    nuit = _expr(m, unreal.MaterialExpressionCollectionParameter, -560, 200, collection=METEO["mpc"], parameter_name="Nuit")
    lampe = _expr(m, unreal.MaterialExpressionConstant3Vector, -560, 300, constant=unreal.LinearColor(1.2, 0.72, 0.36, 1.0))
    e1 = _expr(m, unreal.MaterialExpressionMultiply, -280, 100)
    _lier(carre, "", e1, "A")
    _lier(nuit, "", e1, "B")
    e2 = _expr(m, unreal.MaterialExpressionMultiply, -150, 150)
    _lier(e1, "", e2, "A")
    _lier(lampe, "", e2, "B")
    MEL.connect_material_property(e2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    MEL.recompile_material(m)
    return m


IMPORTEES = {}


def texture_de(chemin, genre):
    """Importe une fois chaque image ; genre : « grain » (gris linéaire) ou « relief » (normales)."""
    if chemin in IMPORTEES:
        return IMPORTEES[chemin]
    tex = importer_texture(chemin)
    tex.set_editor_property("srgb", genre == "couleur")
    if genre == "relief":
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    IMPORTEES[chemin] = tex
    return tex


def texture_feuilles(chemin):
    """Une carte de feuilles à transparence : ses mips gardent autant de pixels au-dessus du seuil du masque (0,33) que l'image
    pleine ; sinon, de loin, l'arbre perd ses feuilles et il ne reste que le tronc."""
    if chemin in IMPORTEES:
        return IMPORTEES[chemin]
    tex = importer_texture(chemin)
    tex.set_editor_property("do_scale_mips_for_alpha_coverage", True)
    tex.set_editor_property("alpha_coverage_thresholds", unreal.Vector4(0.0, 0.0, 0.0, 0.3333))
    # S9 (photos du 11/11) : avec les textures des packs, la réserve de textures se remplit et les feuilles des arbres lointains
    # descendaient à un petit mip (arbres nus au port) : les quelques cartes de feuilles restent entières (StreamableRenderAsset.h l. 370, NeverStream)
    tex.set_editor_property("never_stream", True)
    IMPORTEES[chemin] = tex
    return tex


def _nom_texture(chemin):
    """Le nom de l'image dans Unreal : son nom de fichier ; pour une photo téléchargée (couleur.jpg…), « T_<id>_<carte> »."""
    nom = os.path.splitext(os.path.basename(chemin))[0]
    parent = os.path.basename(os.path.dirname(chemin))
    if nom in ("couleur", "normale_dx", "rugosite", "ao"):
        nom = f"T_{parent}_{nom}"
    return nom


def _fab(chemin):
    """S9 : une texture tirée des fichiers fournis (Megascans, itch) : hors Git, dans /Game/Fab_VilleNeuve/Textures."""
    d = os.path.basename(os.path.dirname(chemin))
    return chemin in FAB_CHEMINS or d.startswith(("ms_", "med_"))


def importer_texture(chemin):
    nom = _nom_texture(chemin)
    dossier = FAB_TEXTURES if _fab(chemin) else TEXTURES
    t = unreal.AssetImportTask()
    t.filename = chemin
    t.destination_path = dossier
    t.destination_name = nom
    t.replace_existing = True
    t.automated = True
    t.save = False
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset(f"{dossier}/{nom}")
    if tex is None:
        raise RuntimeError(f"texture non importée : {chemin}")
    return tex


def matieres():
    physiques = {}
    for nom, frottement in PHYSIQUES.items():
        pm = charger_ou_creer(nom, PHYSIQUE, unreal.PhysicalMaterial, unreal.PhysicalMaterialFactoryNew())
        if frottement is not None:
            pm.set_editor_property("friction", frottement)
        if nom in COMBINAISON_MIN:
            pm.set_editor_property("override_friction_combine_mode", True)
            pm.set_editor_property("friction_combine_mode", unreal.FrictionCombineMode.MIN)
        physiques[nom] = pm
    with open(os.path.join(BLENDER, "matieres.json"), encoding="utf-8") as f:
        table = json.load(f)
    for d in table.values():                                # S9 : photos tirées des fichiers fournis (Megascans, itch)
        if d.get("photo", {}).get("fab"):
            FAB_CHEMINS.update(d["photo"][k] for k in ("couleur", "normale_dx", "rugosite"))
    METEO["salissure"] = texture_de(os.path.join(BLENDER, "textures", "salissure.png"), "grain")
    enduit = os.path.join(P.SORTIE, "telechargements", "ms_stucco_facade")
    if os.path.exists(os.path.join(enduit, "grain.png")) and "sans_enduit" not in os.environ.get("TM3_DIAG_S9", ""):
        METEO["enduit"] = (texture_de(os.path.join(enduit, "grain.png"), "grain"),
                           texture_de(os.path.join(enduit, "normale_dx.png"), "relief"))
    base, facade = matiere_de_base("M_VN_Base", False), matiere_de_base("M_VN_Facade", True)
    collection_meteo()
    matiere_pluie(texture_de(os.path.join(BLENDER, "textures", "pluie.png"), "grain"))
    sols = [d["sol"] for d in table.values() if "sol" in d]
    eaux = [d["eau"] for d in table.values() if "eau" in d]
    sol = matiere_sol(texture_de(sols[0]["grain"], "grain"), texture_de(sols[0]["relief"], "relief")) if sols else None
    eau = matiere_eau(texture_de(eaux[0]["relief"], "relief")) if eaux else None
    feuillage = matiere_feuillage() if any(d.get("feuillage") for d in table.values()) else None
    cartes = [d for d in table.values() if d.get("carte_feuilles")]
    feuillage_carte = matiere_feuillage_carte(texture_feuilles(cartes[0]["texture"])) if cartes else None
    halo = matiere_halo()
    photos = [d["photo"] for d in table.values() if "photo" in d]
    photo = matiere_photo(texture_de(photos[0]["couleur"], "couleur"), texture_de(photos[0]["normale_dx"], "relief"),
                          texture_de(photos[0]["rugosite"], "grain"), texture_de(photos[0]["macro"], "grain")) if photos else None
    avec_vitres = [d for d in table.values() if "masque" in d]
    vitres = matiere_vitres(importer_texture(avec_vitres[0]["texture"]), texture_de(avec_vitres[0]["masque"], "grain"),
                            texture_de(avec_vitres[0]["relief"], "relief")) if avec_vitres else None
    sortie = {}
    for nom, d in table.items():
        mi = charger_ou_creer("MI_" + nom, MATIERES, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        if d.get("carte_feuilles"):
            MEL.set_material_instance_parent(mi, feuillage_carte)
            MEL.set_material_instance_texture_parameter_value(mi, "Texture", texture_feuilles(d["texture"]))
        elif nom == "VN_Halo":
            MEL.set_material_instance_parent(mi, halo)
        elif d.get("feuillage"):
            MEL.set_material_instance_parent(mi, feuillage)
        elif "photo" in d:
            o = d["photo"]
            MEL.set_material_instance_parent(mi, photo)
            for p_, c_, g_ in (("Couleur", "couleur", "couleur"), ("Couleur2", "couleur", "couleur"), ("Relief", "normale_dx", "relief"),
                               ("Rugosite", "rugosite", "grain"), ("Macro", "macro", "grain"), ("Macro2", "macro", "grain")):
                MEL.set_material_instance_texture_parameter_value(mi, p_, texture_de(o[c_], g_))
            MEL.set_material_instance_scalar_parameter_value(mi, "Frequence", 1.0 / o["taille_m"])
            MEL.set_material_instance_vector_parameter_value(mi, "Teinte", lineaire(o["teinte"]))
            MEL.set_material_instance_scalar_parameter_value(mi, "FacteurRugosite", 1.6 if o["id"] == "Grass004" else 1.0)
        elif "masque" in d:
            MEL.set_material_instance_parent(mi, vitres)
            MEL.set_material_instance_texture_parameter_value(mi, "Texture", importer_texture(d["texture"]))
            MEL.set_material_instance_texture_parameter_value(mi, "Masque", texture_de(d["masque"], "grain"))
            MEL.set_material_instance_texture_parameter_value(mi, "Relief", texture_de(d["relief"], "relief"))
        elif "sol" in d:
            o = d["sol"]
            MEL.set_material_instance_parent(mi, sol)
            MEL.set_material_instance_texture_parameter_value(mi, "Grain", texture_de(o["grain"], "grain"))
            MEL.set_material_instance_texture_parameter_value(mi, "Relief", texture_de(o["relief"], "relief"))
            MEL.set_material_instance_texture_parameter_value(mi, "Macro", texture_de(o["macro"], "grain"))
            MEL.set_material_instance_texture_parameter_value(mi, "Macro2", texture_de(o["macro"], "grain"))
            MEL.set_material_instance_vector_parameter_value(mi, "Couleur2", lineaire(o.get("couleur2", d["couleur"])))
            MEL.set_material_instance_scalar_parameter_value(mi, "Frequence", 1.0 / o["taille_m"])
            MEL.set_material_instance_scalar_parameter_value(mi, "Gain", 1.0 / o["moyenne"])
            MEL.set_material_instance_vector_parameter_value(mi, "Couleur", lineaire(d["couleur"]))
        elif "eau" in d:
            o = d["eau"]
            MEL.set_material_instance_parent(mi, eau)
            for p_ in ("Relief", "Relief2"):
                MEL.set_material_instance_texture_parameter_value(mi, p_, texture_de(o["relief"], "relief"))
            MEL.set_material_instance_scalar_parameter_value(mi, "Frequence", 1.0 / o["taille_m"])
            MEL.set_material_instance_vector_parameter_value(mi, "Couleur", lineaire(d["couleur"]))
        elif "texture" in d:
            MEL.set_material_instance_parent(mi, facade)
            MEL.set_material_instance_texture_parameter_value(mi, "Texture", importer_texture(d["texture"]))
            if "teinte" in d:                         # objets 3D TRELLIS.2 : peinture d'origine x teinte
                MEL.set_material_instance_vector_parameter_value(mi, "Couleur", unreal.LinearColor(*d["teinte"], 1.0))
            if nom.startswith(("VN_Decor", "T_Toit", "T_Tuiles", "T_Zinc", "VN_Auto3D", "VN_Objet3D")):
                # pas de coulures sur les montagnes du décor ni sur les toits (relecture du 06/11)
                MEL.set_material_instance_scalar_parameter_value(mi, "Salissure", 0.0)
                MEL.set_material_instance_scalar_parameter_value(mi, "Enduit", 0.0)      # S9 : ni grain d'enduit
        else:
            MEL.set_material_instance_parent(mi, base)
            MEL.set_material_instance_vector_parameter_value(mi, "Couleur", lineaire(d["couleur"]))
        MEL.set_material_instance_scalar_parameter_value(mi, "Rugosite", d["rugosite"])
        MEL.set_material_instance_scalar_parameter_value(mi, "Metal", d["metal"])
        MEL.set_material_instance_scalar_parameter_value(mi, "Lumiere", d.get("lumiere", 0.0))
        pm = PHYSIQUE_DE.get(nom)
        if pm is None and nom.startswith(("VN_Trottoir", "VN_Bordure", "VN_Dalle", "VN_Beton_Industriel", "VN_Pierre")):
            pm = "PhysicalMaterial_Curb"
        if pm:
            mi.set_editor_property("phys_material", physiques[pm])
        sortie[nom] = mi
    note(f"{len(sortie)} matières ({sum(1 for d in table.values() if 'texture' in d)} à texture)")
    # 13/11, 16 h 35 (chef, S15) : sols lisses au style A de S15 (Content/HotPoint/Style/MI_HP_Sol_*, table de
    # Tools/style/versions.py --sols ; gain de style net, coût nul) : nos matières de sol deviennent leurs enfants, sans réglage à
    # nous (leur matière physique reste : même adhérence) ; SOLS_STYLE = {} les remet
    poses_sol = []
    for n, cible in SOLS_STYLE.items():
        chemin = "/Game/HotPoint/Style/" + cible
        if n in sortie and EAL.does_asset_exist(chemin):
            mi = sortie[n]
            try:
                MEL.clear_all_material_instance_parameters(mi)
            except Exception:
                pass
            MEL.set_material_instance_parent(mi, EAL.load_asset(chemin))
            poses_sol.append(f"{n} -> {cible}")
    if poses_sol:
        note(f"sols au style de S15 : {poses_sol}")
    caches = [n for n in INVISIBLES if n in sortie]
    if caches:
        invisible = matiere_invisible()
        for n in caches:
            MEL.set_material_instance_parent(sortie[n], invisible)
        note(f"rendus invisibles (style A, créateur : « les balcons sont inutiles », décor sans rôle) : {caches}")
    return sortie


# 13/11 : nos garde-corps des balcons filants (0,85 m) et nos anciens stores (1,5 m) traversaient le kit de façades de S19 posé
# devant nos murs ; décor sans rôle dans le jeu (créateur : « les balcons sont inutiles ») : invisibles (ni pixel ni ombre) ;
# INVISIBLES = () les remet
INVISIBLES = ("VN_T_Ferronnerie", "VN_Store_1", "VN_Store_2", "VN_Store_3", "VN_Store_4", "VN_Store_5", "VN_Store_6")
SOLS_STYLE = {"VN_Asphalte": "MI_HP_Sol_Bitume", "VN_Rustine": "MI_HP_Sol_Rustine", "VN_Peinture": "MI_HP_Sol_Marquage", "VN_Trottoir": "MI_HP_Sol_Trottoir", "VN_Dalle": "MI_HP_Sol_Dalle",
              "VN_Dalle_Grise": "MI_HP_Sol_Dalle", "VN_Bordure": "MI_HP_Sol_Bordure", "VN_Paves": "MI_HP_Paves_Granit",   # 14/11 (S15, rue témoin) : pavés de granit sombres, irréguliers
             
              "VN_Beton_Sol": "MI_HP_Sol_Dalle", "VN_Herbe": "MI_HP_Sol_Herbe", "VN_Herbe_Ville": "MI_HP_Sol_Herbe",
              "VN_Herbe_Parc": "MI_HP_Sol_Herbe",
              # S15 (16 h 32) : l'herbe fluo du quai : gazon synthétique ou jardins
              "VN_Gazon_Synthetique": "MI_HP_Sol_Herbe", "VN_Jardin": "MI_HP_Sol_Herbe"}
# 13/11, 16 h 35 (chef) : les plaques de réparation de la chaussée font une tache sombre sur le bitume lisse de S15 : retirées
DECALQUES_RETIRES = ("RUSTINE",)


def matiere_invisible():
    """M_VN_Invisible : masquée, opacité 0 (aucun pixel, aucune ombre)."""
    nom = "M_VN_Invisible"
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        EAL.delete_asset(f"{MATIERES}/{nom}")
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    zero = _expr(m, unreal.MaterialExpressionConstant, -300, 0, r=0.0)
    MEL.connect_material_property(zero, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    return m


# ---------------------------------------------------------------- maillages

def importer_fbx(chemin, dossier):
    nom = "SM_" + os.path.splitext(os.path.basename(chemin))[0]
    t = unreal.AssetImportTask()
    t.filename = chemin
    t.destination_path = dossier
    t.destination_name = nom
    t.replace_existing = True
    t.automated = True
    t.save = False
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    d = ui.get_editor_property("static_mesh_import_data")
    d.set_editor_property("combine_meshes", True)
    d.set_editor_property("auto_generate_collision", False)
    d.set_editor_property("generate_lightmap_u_vs", False)
    d.set_editor_property("import_uniform_scale", 1.0)
    d.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    d.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    t.options = ui
    t.factory = unreal.FbxFactory()
    OUTILS.import_asset_tasks([t])
    sm = EAL.load_asset(f"{dossier}/{nom}")
    if sm is None:
        raise RuntimeError(f"maillage non importé : {chemin}")
    return sm


def habiller(sm, mats, collision):
    manquantes = set()
    for i, s in enumerate(sm.get_editor_property("static_materials")):
        nom = str(s.get_editor_property("material_slot_name"))
        mi = mats.get(nom)
        if mi is None:
            base = nom.split(".")[0]                       # « VN_Herbe.001 » : doublon de Blender
            mi = mats.get(base)
        if mi is None:
            manquantes.add(nom)
            continue
        sm.set_material(i, mi)
    corps = sm.get_editor_property("body_setup")
    if corps is None:
        raise RuntimeError(f"{sm.get_name()} : aucun corps de collision")
    # 25/12 : ré-importer dans le même asset lui ajoute une enveloppe solide (un marquage au sol devenait un bloc invisible sur tout un
    # quartier) : la solidité vient de la forme exacte, ou de rien
    unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).remove_collisions(sm)
    corps.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE if collision
                              else unreal.CollisionTraceFlag.CTF_USE_DEFAULT)
    compte["triangles"] += unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).get_number_verts(sm, 0) // 2
    return manquantes


def poser(sm, nom, collision):
    a = ACTEURS.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
    a.static_mesh_component.set_static_mesh(sm)
    if not collision:
        a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    a.static_mesh_component.set_editor_property("cast_shadow", not nom.startswith(("VN_Marquages", "VN_Eau", "VN_Eclairage")))
    return finir(a, nom)


def matieres_existantes():
    """25/12 : les matières déjà dans la carte, telles qu'elles sont (réglées depuis par T10, TC2…) : rien n'est refait."""
    with open(os.path.join(BLENDER, "matieres.json"), encoding="utf-8") as f:
        noms = json.load(f)
    sortie = {n: EAL.load_asset(f"{MATIERES}/MI_{n}") for n in noms if EAL.does_asset_exist(f"{MATIERES}/MI_{n}")}
    absentes = sorted(set(noms) - set(sortie))
    if absentes:
        raise RuntimeError(f"matières absentes, passer par l'étape « matieres » : {absentes}")
    note(f"{len(sortie)} matières gardées telles quelles")
    return sortie


def formes_en_place(mats):
    """25/12 (rues naturelles) : les nouvelles formes du sol, des immeubles, de l'eau… dans les MÊMES assets et les mêmes acteurs."""
    manquantes, poses = set(), {a.get_actor_label() for a in ACTEURS.get_all_level_actors()}
    fichiers = sorted(glob.glob(os.path.join(BLENDER, "fbx", "*.fbx")))
    noms = {os.path.splitext(os.path.basename(c))[0] for c in fichiers}
    vieux = {c.rsplit(".", 1)[-1][3:] for c in EAL.list_assets(MAILLAGES, True, False)} - noms
    if vieux:
        raise RuntimeError(f"pièces de l'ancienne ville sans remplaçante : {sorted(vieux)}")
    for chemin in fichiers:
        nom = os.path.splitext(os.path.basename(chemin))[0]
        collision = not nom.startswith(SANS_COLLISION)
        sm = importer_fbx(chemin, MAILLAGES)
        manquantes |= habiller(sm, mats, collision)
        if nom not in poses:
            poser(sm, nom, collision)
        compte["maillages"] += 1
    if manquantes:
        raise RuntimeError(f"cases sans matière : {sorted(manquantes)}")
    note(f"{len(fichiers)} pièces remplacées en place")


def maillages(mats):
    fichiers = sorted(glob.glob(os.path.join(BLENDER, "fbx", "*.fbx")))
    if not fichiers:
        raise RuntimeError("aucun FBX : lancer d'abord Tools/ville_neuve/blender/exporter.py -- fbx")
    manquantes = set()
    bornes = {}
    for chemin in fichiers:
        nom = os.path.splitext(os.path.basename(chemin))[0]
        collision = not nom.startswith(SANS_COLLISION)
        sm = importer_fbx(chemin, MAILLAGES)
        manquantes |= habiller(sm, mats, collision)
        a = poser(sm, nom, collision)
        o, e = a.get_actor_bounds(False)
        bornes[nom] = (o.x / 100, o.y / 100, e.x / 100, e.y / 100)
        compte["maillages"] += 1
    if manquantes:
        raise RuntimeError(f"cases sans matière : {sorted(manquantes)}")
    # contrôle du repère : la tuile 00 est au sud-ouest du sol, la dernière au nord-est (étape 1 : sol rectangulaire)
    derniere = f"VN_Sol_{P.TUILES_SOL[0] - 1}{P.TUILES_SOL[1] - 1}"
    s00 = bornes.get("VN_Sol_00")
    s33 = bornes.get(derniere)
    if not s00 or not s33:
        raise RuntimeError(f"tuile VN_Sol_00 ou {derniere} absente : contrôle du repère impossible")
    if not (s00[0] < P.CX and s00[1] < P.CY and s33[0] > P.CX and s33[1] > P.CY):
        raise RuntimeError(f"repère faux après import : VN_Sol_00 centré en {s00[:2]}, {derniere} en {s33[:2]}")
    note(f"{len(fichiers)} maillages importés et posés ; VN_Sol_00 centré en ({s00[0]:.0f}, {s00[1]:.0f}) m, demi-taille "
         f"({s00[2]:.0f}, {s00[3]:.0f}) m" if s00 else f"{len(fichiers)} maillages importés")


# ---------------------------------------------------------------- arbres et mobilier (instances)

def _transformations(lignes):
    sortie = []
    for x, y, z, lacet, ech in lignes:
        sortie.append(unreal.Transform(unreal.Vector(x * 100, y * 100, z * 100), unreal.Rotator(roll=0, pitch=0, yaw=lacet),
                                       unreal.Vector(ech, ech, ech)))
    return sortie


def _composant_instances(acteur):
    sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    racine = sds.k2_gather_subobject_data_for_instance(acteur)[0]
    params = unreal.AddNewSubobjectParams(parent_handle=racine,
                                          new_class=unreal.HierarchicalInstancedStaticMeshComponent, blueprint_context=None)
    poignee, raison = sds.add_new_subobject(params)
    if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(poignee):
        raise RuntimeError(f"composant à instances refusé : {raison}")
    donnees = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(poignee)
    return unreal.SubobjectDataBlueprintFunctionLibrary.get_object(donnees)


def _voitures_s2(nom, lignes, v, VS2):
    """13/11 (chef) : la carrosserie légère et les roues de S2 (Data/CarrosseriesLegeres.csv) à la place de notre voiture garée en
    boîte ; sans collision (notre boîte, invisible, la garde). Faux si un maillage de S2 manque (notre boîte reste visible)."""
    if not (EAL.does_asset_exist(v["caisse"]) and EAL.does_asset_exist(v["roue"])):
        note(f"{nom} : voiture de S2 absente ({v['nom']}) : notre boîte reste")
        return False
    caisses, roues = VS2.poses(lignes, v)
    a = ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
    for chemin, liste, ombre in ((v["caisse"], caisses, True), (v["roue"], roues, False)):
        h = _composant_instances(a)
        h.set_static_mesh(EAL.load_asset(chemin))
        h.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        h.set_editor_property("cast_shadow", ombre)
        h.add_instances([unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=l), unreal.Vector(1, 1, 1))
                         for x, y, z, l in liste], False, True)
    finir(a, f"{nom}_S2_{v['nom']}")
    return True


VENT_FIN_CM = 6000      # 13/11 (S15) : le vent des feuilles (décalage des sommets, WPO) n'est calculé qu'à moins de 60 m


def _vent_proche(comp):
    """PrimitiveComponent.h (WorldPositionOffsetDisableDistance) : au-delà, les sommets ne bougent plus (ombres et Nanite moins chers)."""
    try:
        comp.set_editor_property("world_position_offset_disable_distance", VENT_FIN_CM)
    except Exception as erreur:
        note(f"vent des arbres : réglage refusé ({erreur})")


def instances(mats):
    places = {}
    for fichier, prefixe in ((os.path.join(BLENDER, "arbres.csv"), "VN_Arbre_"),
                             (os.path.join(P.DATA, "Mobilier_VilleNeuve.csv"), "VN_Mob_"),
                             (os.path.join(BLENDER, "voitures.csv"), "VN_Voiture_"),
                             (os.path.join(BLENDER, "marine.csv"), "VN_Bateau_"),
                             (os.path.join(BLENDER, "halos.csv"), "VN_Halo_"),
                             (os.path.join(BLENDER, "details.csv"), "VN_Detail_"),
                             (os.path.join(BLENDER, "facades.csv"), "VN_Mob_"),      # 06/11 : climatiseurs des façades
                             (os.path.join(BLENDER, "packs.csv"), "VN_Pack_")):      # S9 : conteneurs et bittes du port
        if not os.path.exists(fichier):
            continue
        with open(fichier, newline="", encoding="utf-8") as f:
            for l in csv.DictReader(f):
                places.setdefault(prefixe + l["type"].capitalize(), []).append(
                    (float(l["x_m"]), float(l["y_m"]), float(l["z_m"]), float(l["lacet_deg"]), float(l.get("echelle") or 1.0)))
    racine = ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
    finir(racine, "VN_Arbres_et_mobilier")
    packs = {} if "sans_packs" in os.environ.get("TM3_DIAG_S9", "") else PK.lire()     # S9 : diagnostic (rien d'enregistré)
    if packs:
        bouges = PK.temoin(places)      # 13/11 : rue témoin : arbres et garde-corps des packs (packs.ZONES_TEMOIN)
        note(f"rue témoin (packs.ZONES_TEMOIN = {PK.ZONES_TEMOIN}) : {bouges}")
    # 13/11 : les objets posés dans l'épaisseur du kit de façades (corbeilles, arceaux, sacs contre nos murs) le traverseraient
    import facades_kit as FK
    bandes_kit = FK.bandes()
    if bandes_kit:
        otes = 0
        for nom_ in list(places):
            if nom_.startswith(("VN_Mob_", "VN_Detail_")):
                garde = [p for p in places[nom_] if not FK.dans_bande(p[0], p[1], bandes_kit)]
                otes += len(places[nom_]) - len(garde)
                places[nom_] = garde
        note(f"kit de façades : {otes} objets ôtés de l'épaisseur du kit ({len(bandes_kit)} façades)")
    import voitures_s2 as VS2
    voitures_s2 = VS2.lire()
    fbx = {os.path.splitext(os.path.basename(c))[0]: c for c in glob.glob(os.path.join(BLENDER, "fbx", "modeles", "*.fbx"))}
    for nom in sorted(set(fbx) | {n for n in packs if n in places}):
        if nom not in places and nom not in MODELES_SANS_INSTANCE:
            continue
        lignes_inst = places.get(nom, [])
        if nom in packs and lignes_inst and poser_packs(nom, packs[nom], lignes_inst):
            continue                                        # S9 : posé avec les maillages des packs (Packs.csv)
        if nom not in fbx:
            note(f"{nom} : pack absent et aucun modèle à nous : {len(lignes_inst)} instance(s) sautée(s)")
            continue
        sm = importer_fbx(fbx[nom], MODELES)
        habiller(sm, mats, nom in MARCHABLES)
        if not lignes_inst:                                 # 08/11 : modèle sans instance (verre brisé de la casse)
            continue
        # modèles TRELLIS.2 et BlendSwap posés par milliers : Nanite (noms exacts : jamais un maillage d'un pack hors Git)
        if nom.startswith(("VN_Arbre_", "VN_Mob_Civil")) or nom in NANITE_OBJETS or (nom.startswith("VN_Voiture_") and "3d_" in nom):
            # TM3g lot D : des milliers de feuilles par arbre, 18 000 arbres : Nanite (EngineTypes.h, FMeshNaniteSettings)
            ns = sm.get_editor_property("nanite_settings")
            ns.set_editor_property("enabled", True)
            # au loin, Nanite simplifie et les petites feuilles disparaissent (arbres « morts ») : garder leur surface
            if nom.startswith("VN_Arbre_"):
                ns.set_editor_property("shape_preservation", unreal.NaniteShapePreservation.PRESERVE_AREA)
            sm.set_editor_property("nanite_settings", ns)
        a = ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
        hism = _composant_instances(a)
        hism.set_static_mesh(sm)
        if nom in MARCHABLES:
            hism.set_collision_profile_name("BlockAll")
            hism.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
        elif nom in SOLIDES or nom.startswith("VN_Voiture_"):      # TM3g lot F : on ne traverse pas une voiture garée
            # les barrières retiennent les voitures et les piétons au bord de l'eau (relecture du 05/11)
            unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).add_simple_collisions(
                sm, unreal.ScriptCollisionShapeType.BOX)
            hism.set_collision_profile_name("BlockAll")
            hism.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
        else:
            hism.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        hism.set_editor_property("cast_shadow", not nom.startswith(("VN_Halo_", "VN_Detail_")))   # mobilier et voitures aussi (comparaison du 05/11)
        if nom.startswith("VN_Arbre_"):
            _vent_proche(hism)
        hism.add_instances(_transformations(lignes_inst), False, True)
        finir(a, nom)
        type_voiture = nom[len("VN_Voiture_"):].upper() if nom.startswith("VN_Voiture_") else ""
        if type_voiture in voitures_s2 and _voitures_s2(nom, lignes_inst, voitures_s2[type_voiture], VS2):
            hism.set_visibility(False)          # notre boîte reste pour la collision ; la voiture de S2 se dessine
        compte["instances"] += len(lignes_inst)
    par_pack = ", ".join(f"{k} {v}" for k, v in sorted(compte.get("par_pack", {}).items()))
    note(f"arbres et mobilier : {compte['instances']} instances (sans collision : la casse vient en TM3e), "
         f"dont {compte.get('pack', 0)} objets des packs ({par_pack})")


# ---------------------------------------------------------------- S9 : décalques (City Streets)

PAR_ACTEUR_DECALQUES = 150


def decalques(plan):
    """S9 : fissures, reprises, taches, saleté du caniveau, chaussée abîmée et tags (Data/VilleNeuve/Decalques.csv, decalques.py),
    une composante « decal » par décalque, 150 au plus par acteur (pas un acteur par décalque : moins de 1 000 acteurs).
    DecalComponent.h l. 31 (DecalMaterial), 42 (FadeScreenSize), 82 (DecalSize : demi-tailles) ; la boîte projette selon son x."""
    import decalques as DQ
    poses = DQ.placer(plan, [f for f in DQ.lire() if f["nom"] not in DECALQUES_RETIRES])
    sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    lib = unreal.SubobjectDataBlueprintFunctionLibrary
    mats, par_famille = {}, {}
    for d in poses:
        par_famille.setdefault(d[0], []).append(d)
    total = 0
    for famille, tous in sorted(par_famille.items()):
        n = 0
        for morceau in range(0, len(tous), PAR_ACTEUR_DECALQUES):      # au plus 150 composantes par acteur (ajouts rapides)
            a = ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
            racine = sds.k2_gather_subobject_data_for_instance(a)[0]
            for _, chemin, x, y, z, lacet, longueur, largeur, genre in tous[morceau:morceau + PAR_ACTEUR_DECALQUES]:
                if chemin not in mats:
                    mats[chemin] = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else None
                if mats[chemin] is None:
                    continue
                poignee, raison = sds.add_new_subobject(unreal.AddNewSubobjectParams(
                    parent_handle=racine, new_class=unreal.DecalComponent, blueprint_context=None))
                if not lib.is_handle_valid(poignee):
                    raise RuntimeError(f"décalque refusé : {raison}")
                c = lib.get_object(lib.get_data(poignee))
                c.set_decal_material(mats[chemin])
                if genre == "sol":
                    c.set_editor_property("decal_size", unreal.Vector(DQ.DEMI_EPAISSEUR_SOL_M * 100, largeur * 50, longueur * 50))
                    rot = unreal.Rotator(roll=0.0, pitch=-90.0, yaw=lacet)
                else:
                    c.set_editor_property("decal_size", unreal.Vector(DQ.DEMI_EPAISSEUR_MUR_M * 100, longueur * 50, largeur * 50))
                    rot = unreal.Rotator(roll=0.0, pitch=0.0, yaw=lacet + 180.0)       # x vers l'intérieur du mur
                c.set_editor_property("fade_screen_size", 0.015)          # S9 (images/s) : effacé plus tôt au loin
                c.set_relative_location_and_rotation(unreal.Vector(x * 100, y * 100, z * 100), rot, False, False)
                n += 1
            finir(a, f"VN_Decal_{famille.capitalize()}_{morceau // PAR_ACTEUR_DECALQUES + 1}")
        total += n
        note(f"décalques {famille} : {n}")
    absents = sorted(c_ for c_, m in mats.items() if m is None)
    note(f"décalques : {total} posés" + (f" ; matières absentes (pack hors de ce PC) : {absents}" if absents else ""))


# ---------------------------------------------------------------- S9 : maillages des packs et FBX fournis

FAB_IMPORTES = {}       # FBX fourni -> (maillage, correction)
TEINTES_FAB = {}        # (FBX, teinte) -> instance de matière


def _maillage_pack(v):
    """(maillage, correction) d'une variante de Packs.csv ; (None, None) si le pack n'est pas sur ce PC. Correction (FBX fournis
    seulement) : (échelle, décalage x y z en cm dans le repère du maillage, lacet ajouté) qui pose l'objet au sol, centré, à la
    taille voulue, le plus grand côté selon x (comme nos boîtes)."""
    if v["maillage"]:
        if not EAL.does_asset_exist(v["maillage"]):
            return None, None
        return EAL.load_asset(v["maillage"]), None
    chemin = os.path.join(P.RACINE, v["fab_fbx"])
    if not PK.fourni(v["fab_fbx"]) or "sans_fab" in os.environ.get("TM3_DIAG_S9", ""):
        return None, None
    if chemin not in FAB_IMPORTES:
        sm = importer_fab(chemin)
        bb = sm.get_bounding_box()
        mn, mx = bb.min, bb.max
        dx, dy, dz = mx.x - mn.x, mx.y - mn.y, mx.z - mn.z
        if v["taille_m"] > 0:
            s_ = v["taille_m"] * 100.0 / max(dx, dy)
        elif v["hauteur_m"] > 0:
            s_ = v["hauteur_m"] * 100.0 / max(dz, 1e-3)
        else:
            s_ = 1.0
        corr = (s_, (-(mn.x + mx.x) / 2, -(mn.y + mx.y) / 2, -mn.z), 90.0 if dy > dx else 0.0)
        if v["matieres"] and os.path.exists(chemin):        # source absente : l'objet importé garde ses matières
            _matieres_fournies(sm, os.path.dirname(chemin), v["matieres"])
        FAB_IMPORTES[chemin] = (sm, corr)
        note(f"FBX fourni {os.path.basename(chemin)} : {dx / 100:.2f} x {dy / 100:.2f} x {dz / 100:.2f} m -> échelle {s_:.3f}")
    return FAB_IMPORTES[chemin]


def _taille_cm(sm):
    bb = sm.get_bounding_box()
    return max(bb.max.x - bb.min.x, bb.max.y - bb.min.y, bb.max.z - bb.min.z)


def importer_fab(chemin):
    """Un FBX fourni (Fab), importé une fois dans /Game/Fab_VilleNeuve/Modeles/<nom> avec ses matières et ses textures ; Nanite
    (posé par centaines) ; une boîte de collision (on ne traverse pas un conteneur). Ses matières importées sont marquées Nanite et
    instances. 11/11 (essais par élimination, Saved/Claude/S9/diag_*.png) : sans ce marquage et ce réimport, les feuilles de NOS
    arbres disparaissaient à mi-distance dès que ces FBX étaient dans la carte. Un FBX en mètres lu en centimètres (quelques cm) est
    réimporté avec une échelle d'import x 100 ; l'import FBX de 5.8 garde pourtant sa taille : la mise à la taille reste dans
    l'instance (correction de _maillage_pack)."""
    base = os.path.splitext(os.path.basename(chemin))[0]
    nom = base if base.startswith("SM_") else "SM_" + base
    dossier = f"{FAB_MODELES}/{nom}"
    existe = EAL.does_asset_exist(f"{dossier}/{nom}")
    echelle = 1.0
    if existe and _taille_cm(EAL.load_asset(f"{dossier}/{nom}")) < 30.0:
        existe, echelle = False, 100.0
    for _ in range(2):
        if existe:
            break
        t = unreal.AssetImportTask()
        t.filename = chemin
        t.destination_path = dossier
        t.destination_name = nom
        t.replace_existing = True
        t.automated = True
        t.save = False
        ui = unreal.FbxImportUI()
        ui.set_editor_property("import_mesh", True)
        ui.set_editor_property("import_as_skeletal", False)
        ui.set_editor_property("import_materials", True)
        ui.set_editor_property("import_textures", True)
        ui.set_editor_property("import_animations", False)
        ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
        d = ui.get_editor_property("static_mesh_import_data")
        d.set_editor_property("combine_meshes", True)
        d.set_editor_property("auto_generate_collision", False)
        d.set_editor_property("generate_lightmap_u_vs", False)
        d.set_editor_property("import_uniform_scale", echelle)
        t.options = ui
        t.factory = unreal.FbxFactory()
        OUTILS.import_asset_tasks([t])
        existe = True
        if echelle == 1.0 and _taille_cm(EAL.load_asset(f"{dossier}/{nom}")) < 30.0:
            existe, echelle = False, 100.0                  # en mètres : on recommence x 100
    sm = EAL.load_asset(f"{dossier}/{nom}")
    if sm is None:
        raise RuntimeError(f"FBX fourni non importé : {chemin}")
    ns = sm.get_editor_property("nanite_settings")
    ns.set_editor_property("enabled", True)
    sm.set_editor_property("nanite_settings", ns)
    # ses matières importées servent sur Nanite et en instances (sinon : avertissement de la carte, et matière par défaut une fois cuit)
    for s_ in sm.get_editor_property("static_materials"):
        mat = s_.get_editor_property("material_interface")
        base = mat.get_base_material() if mat else None
        if base and base.get_path_name().startswith(FAB):
            base.set_editor_property("used_with_nanite", True)
            base.set_editor_property("used_with_instanced_static_meshes", True)
    sse = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    sse.remove_collisions(sm)
    sse.add_simple_collisions(sm, unreal.ScriptCollisionShapeType.BOX)
    return sm


def matiere_fab(feuillage):
    """M_VN_Fab (opaque) ou M_VN_Fab_Feuillage (masqué par l'alpha de la couleur, deux faces) : un objet fourni avec ses propres
    textures (couleur, normales) ; rugosité réglable."""
    nom = "M_VN_Fab_Feuillage" if feuillage else "M_VN_Fab"
    if nom in TEINTES_FAB:
        return TEINTES_FAB[nom]
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        EAL.delete_asset(f"{MATIERES}/{nom}")
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    T = unreal.MaterialSamplerType
    tex = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Couleur", -700, -100)
    tex.set_editor_property("texture", EAL.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
    MEL.connect_material_property(tex, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    rel = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Relief", -700, 250)
    rel.set_editor_property("texture", EAL.load_asset("/Engine/EngineMaterials/DefaultNormal"))
    rel.set_editor_property("sampler_type", T.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(rel, "RGB", unreal.MaterialProperty.MP_NORMAL)
    rug = _parametre(m, unreal.MaterialExpressionScalarParameter, "Rugosite", -700, 500)
    rug.set_editor_property("default_value", 0.85)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if feuillage:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        m.set_editor_property("two_sided", True)
        m.set_editor_property("opacity_mask_clip_value", 0.33)
        MEL.connect_material_property(tex, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    TEINTES_FAB[nom] = m
    return m


def _matieres_fournies(sm, dossier_fbx, spec):
    """Les matières d'un FBX fourni dont les textures sont livrées à côté (Packs.csv, colonne matieres) : une instance par
    emplacement, posée sur le maillage (rangé hors Git) ; arbre : Nanite garde la surface des feuilles au loin."""
    feuilles = False
    for i, s_ in enumerate(sm.get_editor_property("static_materials")):
        place = str(s_.get_editor_property("material_slot_name"))
        if place not in spec:
            continue
        genre, couleur, normales = spec[place]
        feuilles |= genre == "feuillage"
        c = os.path.join(dossier_fbx, couleur)
        FAB_CHEMINS.add(c)
        mi = charger_ou_creer(f"MI_{place}", f"{FAB_MODELES}/{sm.get_name()}", unreal.MaterialInstanceConstant,
                              unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, matiere_fab(genre == "feuillage"))
        MEL.set_material_instance_texture_parameter_value(
            mi, "Couleur", texture_feuilles(c) if genre == "feuillage" else texture_de(c, "couleur"))
        if normales:
            n = os.path.join(dossier_fbx, normales)
            FAB_CHEMINS.add(n)
            MEL.set_material_instance_texture_parameter_value(mi, "Relief", texture_de(n, "relief"))
        sm.set_material(i, mi)
    if feuilles:
        ns = sm.get_editor_property("nanite_settings")
        ns.set_editor_property("shape_preservation", unreal.NaniteShapePreservation.PRESERVE_AREA)
        sm.set_editor_property("nanite_settings", ns)
    note(f"{sm.get_name()} : matières fournies {sorted(spec)}")


def _textures_fab(sm):
    """Couleur et normales importées avec un FBX fourni (d'après leur nom), ou None."""
    dossier = sm.get_path_name().rsplit("/", 1)[0]
    couleur = relief = None
    for chemin in EAL.list_assets(dossier, True, False):
        chemin = chemin.split(".")[0]
        a = EAL.load_asset(chemin)
        if not isinstance(a, unreal.Texture2D):
            continue
        n = chemin.rsplit("/", 1)[-1].lower()
        if "normal" in n or n.endswith(("_n", "_nrm", "_nor")):
            relief = relief or a
        elif any(k in n for k in ("basecolor", "base_color", "albedo", "diffuse", "color", "_bc", "_d", "_col")):
            couleur = couleur or a
    return couleur, relief


def matiere_teinte():
    """M_VN_Teinte (S9) : un objet fourni repeint : sa texture de couleur ramenée à sa clarté moyenne (mip le plus petit = moyenne)
    puis multipliée par la teinte ; ses normales ; rugosité et métal réglables. Sans texture : teinte unie."""
    nom = "M_VN_Teinte"
    if EAL.does_asset_exist(f"{MATIERES}/{nom}"):
        EAL.delete_asset(f"{MATIERES}/{nom}")
    m = OUTILS.create_asset(nom, MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    T = unreal.MaterialSamplerType
    blanc = EAL.load_asset("/Engine/EngineResources/WhiteSquareTexture")
    tex = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Couleur", -1100, -200)
    tex.set_editor_property("texture", blanc)
    moy = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "CouleurMoyenne", -1100, 100)
    moy.set_editor_property("texture", blanc)
    # le plus petit mip = la couleur moyenne (MaterialExpressionTextureSample.h l. 61 et 101 : MipValueMode, ConstMipValue)
    moy.set_editor_property("mip_value_mode", unreal.TextureMipValueMode.TMVM_MIP_LEVEL)
    moy.set_editor_property("const_mip_value", 14)
    poids = _expr(m, unreal.MaterialExpressionConstant3Vector, -1100, 400, constant=unreal.LinearColor(0.2126, 0.7152, 0.0722, 1))
    l1 = _expr(m, unreal.MaterialExpressionDotProduct, -850, -150)
    _lier(tex, "RGB", l1, "A")
    _lier(poids, "", l1, "B")
    l2 = _expr(m, unreal.MaterialExpressionDotProduct, -850, 100)
    _lier(moy, "RGB", l2, "A")
    _lier(poids, "", l2, "B")
    l2b = _expr(m, unreal.MaterialExpressionMax, -700, 100, const_b=0.02)
    _lier(l2, "", l2b, "A")
    detail = _expr(m, unreal.MaterialExpressionDivide, -550, -50)
    _lier(l1, "", detail, "A")
    _lier(l2b, "", detail, "B")
    borne = _expr(m, unreal.MaterialExpressionClamp, -400, -50, min_default=0.35, max_default=1.8)
    _lier(detail, "", borne, "")
    teinte = _parametre(m, unreal.MaterialExpressionVectorParameter, "Teinte", -550, -300)
    teinte.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    c = _expr(m, unreal.MaterialExpressionMultiply, -250, -150)
    _lier(teinte, "", c, "A")
    _lier(borne, "", c, "B")
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rel = _parametre(m, unreal.MaterialExpressionTextureSampleParameter2D, "Relief", -1100, 600)
    rel.set_editor_property("texture", EAL.load_asset("/Engine/EngineMaterials/DefaultNormal"))
    rel.set_editor_property("sampler_type", T.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(rel, "RGB", unreal.MaterialProperty.MP_NORMAL)
    rug = _parametre(m, unreal.MaterialExpressionScalarParameter, "Rugosite", -550, 300)
    rug.set_editor_property("default_value", 0.55)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    met = _parametre(m, unreal.MaterialExpressionScalarParameter, "Metal", -550, 400)
    MEL.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    return m


def _matiere_fab(sm, chemin_fbx, teinte):
    """L'instance de matière (une par FBX et par teinte) qui repeint un objet fourni ; None : on garde ses matières à lui, sauf si
    l'import n'en a donné aucune (alors gris foncé, comme la fonte d'une bitte)."""
    def neutre(s):
        mat = s.get_editor_property("material_interface")
        return mat is None or "WorldGrid" in mat.get_name() or "DefaultMaterial" in mat.get_name()
    sans = any(neutre(s) for s in sm.get_editor_property("static_materials"))
    if not teinte and not sans:
        return None
    teinte = teinte or "#2B2B2B"
    cle = (chemin_fbx, teinte)
    if cle not in TEINTES_FAB:
        if "parent" not in TEINTES_FAB:
            TEINTES_FAB["parent"] = matiere_teinte()
        couleur, relief = _textures_fab(sm)
        nom = f"MI_{sm.get_name()}_{teinte[1:]}"
        mi = charger_ou_creer(nom, f"{FAB_MODELES}/{sm.get_name()}", unreal.MaterialInstanceConstant,
                              unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, TEINTES_FAB["parent"])
        if couleur is not None:
            MEL.set_material_instance_texture_parameter_value(mi, "Couleur", couleur)
            MEL.set_material_instance_texture_parameter_value(mi, "CouleurMoyenne", couleur)
        if relief is not None:
            MEL.set_material_instance_texture_parameter_value(mi, "Relief", relief)
        MEL.set_material_instance_vector_parameter_value(mi, "Teinte", lineaire(teinte))
        note(f"teinte {teinte} sur {sm.get_name()} : couleur {couleur.get_name() if couleur else 'aucune'}, "
             f"normales {relief.get_name() if relief else 'aucune'}")
        TEINTES_FAB[cle] = mi
    return TEINTES_FAB[cle]


# 13/11 (mesure A/B de S15 : les 2 986 hêtres CityStreets, PAS en Nanite, coûtent 1,4 ms, Basepass et Prepass) : ces maillages
# du pack passent en Nanite, avec la surface des feuilles gardée au loin (comme nos arbres : sinon arbres « morts ») ; réglage de
# l'asset du pack sur ce PC (hors Git, réversible : enabled = False), enregistré une fois
NANITE_PACKS = {"SM_BeechTree01", "SM_BeechTree02", "SM_BeechTree03"}


def _nanite_pack(sm):
    if sm.get_name() not in NANITE_PACKS:
        return
    ns = sm.get_editor_property("nanite_settings")
    if ns.get_editor_property("enabled"):
        return
    ns.set_editor_property("enabled", True)
    ns.set_editor_property("shape_preservation", unreal.NaniteShapePreservation.PRESERVE_AREA)
    sm.set_editor_property("nanite_settings", ns)
    EAL.save_loaded_asset(sm, False)
    note(f"{sm.get_name()} : passé en Nanite (feuilles gardées au loin), enregistré")


def poser_packs(nom, variantes, lignes_inst):
    """Pose les instances de `nom` avec les maillages de ses variantes (Packs.csv) ; faux si aucun pack n'est sur ce PC (on garde
    alors notre modèle)."""
    dispo = []
    for v in variantes:
        sm, corr = _maillage_pack(v)
        if sm is not None:
            _nanite_pack(sm)
            dispo.append((v, sm, corr))
    if not dispo:
        note(f"{nom} : packs absents ({', '.join(PK.nom_court(v['maillage'] or v['fab_fbx']) for v in variantes)})")
        return False
    par = PK.repartir(lignes_inst, [v for v, _, _ in dispo])
    for k, ((v, sm, corr), lignes) in enumerate(zip(dispo, par)):
        if not lignes:
            continue
        a = ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
        hism = _composant_instances(a)
        hism.set_static_mesh(sm)
        if corr is None:
            transfos = _transformations(lignes)
        else:
            s_, (ox, oy, oz), lacet_plus = corr
            transfos = []
            for x, y, z, l, e in lignes:
                t_ = math.radians(l + lacet_plus)
                k_ = s_ * e
                dx = (ox * math.cos(t_) - oy * math.sin(t_)) * k_
                dy = (ox * math.sin(t_) + oy * math.cos(t_)) * k_
                transfos.append(unreal.Transform(unreal.Vector(x * 100 + dx, y * 100 + dy, z * 100 + oz * k_),
                                                 unreal.Rotator(roll=0, pitch=0, yaw=l + lacet_plus), unreal.Vector(k_, k_, k_)))
            mi = None if v["matieres"] else _matiere_fab(sm, v["fab_fbx"], v["teinte"])
            if mi is not None:
                for i in range(len(sm.get_editor_property("static_materials"))):
                    hism.set_material(i, mi)
        if v["collision"] == "boite":
            hism.set_collision_profile_name("BlockAll")
            hism.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
        else:
            hism.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)    # comme nos instances : la casse s'en charge
        # S9 (images/s) : petits objets sans ombre et plus dessinés au loin (InstancedStaticMeshComponent.h l. 213-217)
        hism.set_editor_property("cast_shadow", v["ombre"] and v["collision"] != "traverse")
        if nom.startswith("VN_Arbre_"):
            _vent_proche(hism)
        if v["fin_m"] > 0:
            hism.set_editor_property("instance_end_cull_distance", int(v["fin_m"] * 100))
        hism.add_instances(transfos, False, True)
        finir(a, nom if k == 0 else f"{nom}_v{k + 1}")
        compte["instances"] += len(lignes)
        compte["pack"] = compte.get("pack", 0) + len(lignes)
        source = v["source"] or "pack"
        compte.setdefault("par_pack", {})[source] = compte.get("par_pack", {}).get(source, 0) + len(lignes)
    return True


# ---------------------------------------------------------------- lumière, départs, bords

def lumiere():
    soleil = ACTEURS.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000),
                                            unreal.Rotator(roll=0, pitch=SOLEIL["pitch"], yaw=SOLEIL["yaw"]))
    c = soleil.get_component_by_class(unreal.DirectionalLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("atmosphere_sun_light", True)
    c.set_editor_property("intensity", SOLEIL["lux"])
    c.set_editor_property("use_temperature", True)
    c.set_editor_property("temperature", SOLEIL["temperature"])
    # tour 26 (06/11, diagnostic `photos.py` TM3_DIAG, vues 09/18/22) : avec les ombres des nuages, le soleil était bloqué
    # presque partout (aucune ombre portée depuis le 05/11 au soir, lumière terne et « voilée ») ; coupées, ainsi que les
    # ombres par champs de distance (au-delà des 400 m des cascades) : ombres longues et façades dorées reviennent
    c.set_editor_property("cast_cloud_shadows", False)
    c.set_editor_property("use_ray_traced_distance_field_shadows", False)
    c.set_editor_property("cast_shadows_on_clouds", True)
    c.set_editor_property("light_source_angle", 1.0)                    # le disque du soleil se voit, ombres encore nettes
    c.set_editor_property("enable_light_shaft_bloom", True)
    c.set_editor_property("bloom_scale", 0.2)
    c.set_editor_property("bloom_tint", unreal.Color(r=255, g=170, b=110, a=255))
    c.set_editor_property("contact_shadow_length", 0.04)    # ombres au pied des objets (juges du tour 8)
    # tour 24 (juges du tour 23 : « ombres faibles » ; ombres virtuelles coupées depuis le plantage du 23/10, donc ombres en
    # cascades) : la portée par défaut d'un soleil mobile est de 200 m (DirectionalLightComponent.h, l. 59) ; 400 m en 4 cascades
    # (le maximum, l. 73), réparties plus près de la caméra (l. 80) ; coût mesuré par mesurer_fps.py
    c.set_editor_property("dynamic_shadow_distance_movable_light", 40000.0)
    c.set_editor_property("dynamic_shadow_cascades", 4)
    c.set_editor_property("cascade_distribution_exponent", 2.6)
    finir(soleil, "VN_Soleil")
    air = ACTEURS.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    ca = air.get_component_by_class(unreal.SkyAtmosphereComponent)
    ca.set_editor_property("mie_scattering_scale", CIEL["mie"])
    ca.set_editor_property("aerial_pespective_view_distance_scale", CIEL["perspective"])
    ca.set_editor_property("mie_anisotropy", CIEL["anisotropie"])
    ca.set_editor_property("aerial_perspective_start_depth", CIEL["debut_perspective_km"])
    ca.set_editor_property("sky_luminance_factor", unreal.LinearColor(*CIEL["luminance"], 1.0))
    ca.set_editor_property("multi_scattering_factor", CIEL["diffusion_multiple"])
    finir(air, "VN_Ciel")
    nuages = ACTEURS.spawn_actor_from_class(unreal.VolumetricCloud, unreal.Vector(0, 0, 0))
    cn = nuages.get_component_by_class(unreal.VolumetricCloudComponent)
    matiere = EAL.load_asset("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst")
    if matiere is None:
        raise RuntimeError("matière des nuages du moteur introuvable")
    # instance fixe (pas dynamique : plantage connu) : plus de nuages, plus fins, un peu chauds (comparaison du 05/11)
    soir = charger_ou_creer("MI_VN_Nuages_Soir", MATIERES, unreal.MaterialInstanceConstant,
                            unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(soir, matiere)
    MEL.set_material_instance_scalar_parameter_value(soir, "Cloud_GlobalCoverage", NUAGES["couverture"])
    MEL.set_material_instance_scalar_parameter_value(soir, "Cloud_GlobalDensity", NUAGES["densite"])
    MEL.set_material_instance_vector_parameter_value(soir, "Cloud_AlbedoColor", unreal.LinearColor(*NUAGES["albedo"], 1.0))
    cn.set_editor_property("material", soir)
    # ciel couvert (nuageux, pluie, orage) : une 2e instance fixe, échangée par HotPointCiel (planche météo : pluie sous ciel bleu)
    couvert = charger_ou_creer("MI_VN_Nuages_Couvert", MATIERES, unreal.MaterialInstanceConstant,
                               unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(couvert, matiere)
    MEL.set_material_instance_scalar_parameter_value(couvert, "Cloud_GlobalCoverage", NUAGES["couvert_couverture"])
    MEL.set_material_instance_scalar_parameter_value(couvert, "Cloud_GlobalDensity", NUAGES["couvert_densite"])
    MEL.set_material_instance_vector_parameter_value(couvert, "Cloud_AlbedoColor", unreal.LinearColor(0.82, 0.83, 0.86, 1.0))
    # nuages d'orage du moteur (gris, épais) : sans eux la couverture laissait encore du bleu (planche météo du tour 11)
    MEL.set_material_instance_scalar_parameter_value(couvert, "StormClouds", 0.85)
    cn.set_editor_property("sky_light_cloud_bottom_occlusion", 0.2)
    cn.set_editor_property("layer_bottom_altitude", NUAGES["bas_km"])
    cn.set_editor_property("layer_height", NUAGES["epaisseur_km"])
    finir(nuages, "VN_Nuages")
    ciel = ACTEURS.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500))
    capture = ciel.get_component_by_class(unreal.SkyLightComponent)
    capture.set_mobility(unreal.ComponentMobility.MOVABLE)
    capture.set_editor_property("real_time_capture", True)
    capture.set_editor_property("intensity", 1.05)                      # ombres plus franches au soleil bas (juges du tour 10)
    finir(ciel, "VN_LumiereCiel")
    brume = ACTEURS.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
    b = brume.get_component_by_class(unreal.ExponentialHeightFogComponent)
    b.set_mobility(unreal.ComponentMobility.MOVABLE)
    b.set_editor_property("fog_density", BRUME["densite"])
    b.set_editor_property("fog_height_falloff", BRUME["decroissance"])
    b.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(*BRUME["teinte"], 1.0))
    b.set_editor_property("directional_inscattering_luminance", unreal.LinearColor(*BRUME["lueur_soleil"], 1.0))
    b.set_editor_property("directional_inscattering_exponent", BRUME["exposant_lueur"])
    b.set_editor_property("start_distance", BRUME["debut_m"] * 100)
    b.set_editor_property("fog_max_opacity", 1.0)       # la brume couvre l'horizon (plus de bande sombre : juges du 06/11)
    b.set_editor_property("enable_volumetric_fog", True)
    b.set_editor_property("volumetric_fog_distance", BRUME["volume_km"] * 100000)
    finir(brume, "VN_Brume")
    volume = ACTEURS.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    finir(volume, "VN_Etalonnage")
    volume.set_editor_property("unbound", True)
    r = volume.get_editor_property("settings")
    e = ETALONNAGE
    for nom, valeur in (("color_saturation", unreal.Vector4(e["saturation"], e["saturation"], e["saturation"], 1.0)),
                        ("color_contrast", unreal.Vector4(e["contraste"], e["contraste"], e["contraste"], 1.0)),
                        ("color_gain", unreal.Vector4(*e["gain"], 1.0)),
                        ("white_temp", e["blanc_k"]), ("bloom_intensity", e["bloom"]), ("vignette_intensity", e["vignette"]),
                        ("auto_exposure_bias", e["biais"]),
                        ("color_gain_shadows", unreal.Vector4(*e["gain_ombres"], 1.0)),
                        ("color_gain_highlights", unreal.Vector4(*e["gain_lumieres"], 1.0)),
                        ("color_saturation_highlights", unreal.Vector4(*([e["saturation_lumieres"]] * 3), 1.0)),   # Scene.h
                        ("depth_of_field_focal_distance", 0.0)):      # 0 : pas de flou de profondeur (juges : « flou sur les bords »)
        r.set_editor_property("override_" + nom, True)
        r.set_editor_property(nom, valeur)
    volume.set_editor_property("settings", r)
    classe = unreal.load_class(None, "/Script/HotPoint.HotPointCiel")
    if classe is None:
        raise RuntimeError("classe HotPointCiel absente : compiler d'abord le C++ (heure et météo)")
    mpc = EAL.load_asset(f"{MATIERES}/MPC_VN_Meteo")
    pluie = EAL.load_asset(f"{MATIERES}/M_VN_Pluie")
    if mpc is None or pluie is None:
        raise RuntimeError("MPC_VN_Meteo ou M_VN_Pluie absente : construire d'abord les matières")
    meteo = ACTEURS.spawn_actor_from_class(classe, unreal.Vector(0, 0, 3000))
    for nom, valeur in (("soleil", soleil), ("lumiere_ciel", ciel), ("brume", brume), ("nuages", nuages),
                        ("etalonnage", volume), ("parametres_meteo", mpc), ("matiere_pluie", pluie),
                        ("nuages_couverts", EAL.load_asset(f"{MATIERES}/MI_VN_Nuages_Couvert")),
                        ("heure_de_depart", HEURE_DE_DEPART),
                        ("minutes_par_jour", MINUTES_PAR_JOUR),
                        ("exposition_nuit", NUIT["exposition"]), ("lux_lune", NUIT["lune"]), ("ciel_nuit", NUIT["ciel"]),
                        ("brume_nuit", NUIT["brume"]),
                        # tour 25 (juges du tour 24 : « presque aucune ombre portée en rue ») : HotPointCiel règle le soleil à
                        # LuxSoleil (7 par défaut, HotPointCiel.h l. 72) et la lumière du ciel à 1,25 (HotPointCiel.cpp l. 384) ;
                        # à 8° de hauteur l'atmosphère affaiblit encore le soleil : le ciel l'emportait, les ombres s'effaçaient
                        ("lux_soleil", LUX_SOLEIL_JEU)):
        meteo.set_editor_property(nom, valeur)
    finir(meteo, "VN_Ciel_Meteo")
    note(f"fin de journée : soleil {SOLEIL['pitch']}° / {SOLEIL['yaw']}°, nuages en volume, brume volumique, étalonnage ; "
         f"heure et météo (HotPointCiel) : départ {HEURE_DE_DEPART} h, une journée en {MINUTES_PAR_JOUR} min")


def departs(plan):
    """Trois départs à pied sur le trottoir de l'avenue du centre, six voitures garées le long de ce trottoir."""
    t = plan.par_nom["AV_CENTRE_NORD"]
    i = len(t.points) // 3
    a, b = t.points[i], t.points[i + 2]
    ux, uy = b[0] - a[0], b[1] - a[1]
    n = math.hypot(ux, uy) or 1
    ux, uy = ux / n, uy / n
    dx, dy = uy, -ux                                    # à droite du sens de marche
    lacet = math.degrees(math.atan2(uy, ux))
    bord = t.type.chaussee / 2
    for k in range(3):
        # entre le lampadaire (0,7 m) et les platanes (3,3 m) ; regard tourné de 18° vers la chaussée (planche météo : un tronc
        # coupait la vue de la caméra placée derrière le joueur)
        p = (a[0] + dx * (bord + 2.0) + ux * 2.5 * k, a[1] + dy * (bord + 2.0) + uy * 2.5 * k)
        z = plan.relief.hauteur(p) + 0.12 + 1.0
        c18, s18 = math.cos(math.radians(18)), math.sin(math.radians(18))
        regard = math.degrees(math.atan2(uy * c18 - dy * s18, ux * c18 - dx * s18))
        finir(ACTEURS.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(p[0] * 100, p[1] * 100, z * 100),
                                             unreal.Rotator(roll=0, pitch=0, yaw=regard)), f"Depart_{k + 1}")
    voiture = unreal.load_class(None, "/Script/HotPoint.HotPointVoiture")
    posees = 0
    if voiture:
        for k in range(6):
            p = (a[0] + dx * (bord - 2.2) + ux * (12 + 9 * k), a[1] + dy * (bord - 2.2) + uy * (12 + 9 * k))
            z = plan.relief.hauteur(p) + 0.6
            v = ACTEURS.spawn_actor_from_class(voiture, unreal.Vector(p[0] * 100, p[1] * 100, z * 100),
                                               unreal.Rotator(roll=0, pitch=0, yaw=lacet))
            if v:
                finir(v, f"VN_Voiture_{k + 1}")
                posees += 1
    note(f"3 départs et {posees} voitures garées sur {t.nom}")


def kits():
    """12/11 au soir : les bâtiments des packs du créateur sur leurs lieux (kits.py ; lots réservés par la maquette, kits.csv) :
    maisons et villa (HQ_ResidentialHouse), armureries (Gun_Shop), entrepôt du port (modules de HM_Warehouse). Les assets du
    créateur sont posés tels quels (collision, matières et Blueprints du pack) ; un pack absent de ce PC est sauté (noté)."""
    import kits as K
    chemin = os.path.join(BLENDER, "kits.csv")
    if not os.path.exists(chemin):
        note("kits : kits.csv absent (maquette d'avant le 12/11 au soir)")
        return
    table = K.lire()
    classes, maillages_, absents = {}, {}, set()
    poses, instances_, remplacees = 0, 0, 0
    with open(chemin, newline="", encoding="utf-8") as f:
        lignes = list(csv.DictReader(f))
    for l in lignes:
        elems = K.placer(K.elements(l["type"], float(l["longueur_m"]), float(l["largeur_m"]), table),
                         float(l["x_m"]), float(l["y_m"]), float(l["z_m"]), float(l["lacet_deg"]))
        groupes = {}                    # 13/11 : les maillages répétés d'un lieu en un seul acteur à instances (images/s)
        for k, (asset, genre, x, y, z, lacet, tangage, roulis, e) in enumerate(elems):
            if asset in absents:
                continue
            if not EAL.does_asset_exist(asset):
                absents.add(asset)
                continue
            t_ = unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(roll=roulis, pitch=tangage, yaw=lacet), unreal.Vector(*e))
            if genre == "BP":
                if asset not in classes:
                    classes[asset] = EAL.load_blueprint_class(asset)
                a = ACTEURS.spawn_actor_from_class(classes[asset], t_.translation, t_.rotation.rotator())
                a.set_actor_scale3d(unreal.Vector(*e))
                finir(a, f"VN_Kit_{l['lieu']}_{k:03d}")
                poses += 1
            else:
                groupes.setdefault(asset, []).append(t_)
        for j, (asset, transfos) in enumerate(sorted(groupes.items())):
            if asset not in maillages_:
                maillages_[asset] = EAL.load_asset(asset)
            if len(transfos) == 1:
                t_ = transfos[0]
                a = ACTEURS.spawn_actor_from_class(unreal.StaticMeshActor, t_.translation, t_.rotation.rotator())
                a.set_actor_scale3d(t_.scale3d)
                a.static_mesh_component.set_static_mesh(maillages_[asset])
                remplacees += _remplacer_matieres(a.static_mesh_component, maillages_[asset], K.MATIERES_REMPLACEES)
            else:
                a = ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
                ism = _composant_instances(a)
                ism.set_static_mesh(maillages_[asset])
                ism.set_collision_profile_name("BlockAll")
                ism.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
                ism.add_instances(transfos, False, True)
                remplacees += _remplacer_matieres(ism, maillages_[asset], K.MATIERES_REMPLACEES)
                instances_ += len(transfos)
            finir(a, f"VN_Kit_{l['lieu']}_M{j:03d}")
            poses += 1
    note(f"kits : {len(lignes)} lieux, {poses} acteurs des packs ({instances_} instances, {remplacees} matières remplacées)"
         + (f" ; absents : {sorted(absents)}" if absents else ""))


def _remplacer_matieres(comp, maillage, table):
    """Matières d'un composant remplacées sur NOS acteurs (kits.MATIERES_REMPLACEES) ; l'asset du pack reste tel quel."""
    n = 0
    for i, m in enumerate(maillage.get_editor_property("static_materials")):
        mi = m.get_editor_property("material_interface")
        cle = mi.get_path_name().split(".")[0] if mi else ""
        if cle in table and EAL.does_asset_exist(table[cle]):
            comp.set_material(i, EAL.load_asset(table[cle]))
            n += 1
    return n


def murs_des_batiments():
    """24/12 : les murs verticaux des immeubles cuits de la carte chargée (SM_VN_Batiments_*) : [(x0, y0, x1, y1, z bas, z haut)] en m,
    pour reliefs.avec_mur (pas de moulure là où il n'y a pas de mur)."""
    murs = set()
    for a in ACTEURS.get_all_level_actors():
        for c in a.get_components_by_class(unreal.StaticMeshComponent):
            sm = c.static_mesh
            if not sm or not sm.get_name().startswith("SM_VN_Batiments_"):
                continue
            t = c.get_world_transform()
            for i in range(sm.get_num_sections(0)):
                v, tri, *_ = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(sm, 0, i)
                pts = [unreal.MathLibrary.transform_location(t, p).to_tuple() for p in v]
                tri = list(tri)
                for k in range(0, len(tri), 3):
                    q = [pts[n] for n in tri[k:k + 3]]
                    xy = sorted({(round(p[0], 1), round(p[1], 1)) for p in q})
                    if len(xy) == 2:
                        murs.add((xy[0][0] / 100, xy[0][1] / 100, xy[1][0] / 100, xy[1][1] / 100,
                                  min(p[2] for p in q) / 100, max(p[2] for p in q) / 100))
    return murs


def reliefs():
    """13/11 (consigne §13, budget de S15) : corniches et bandeaux du pack City le long des façades côté rue (reliefs.py) ; un
    composant à instances par maillage (une poignée d'appels de dessin), sans collision, fin d'affichage à 150 m, ombre pour la
    corniche seulement. Zone : reliefs.ZONE (rue témoin) ou toute la carte (TM3_RELIEFS=carte)."""
    import reliefs as R
    import facades_kit as FK
    sauf = {r["Name"] for r, _, _ in FK.choisir()}          # chef : les corniches du pack City ne servent plus sur les immeubles du kit
    poses = R.calculer(table=[r for r in R.lire() if r["Name"] not in sauf])
    faits = {}
    murs = murs_des_batiments()
    for nom, liste in sorted(poses.items()):
        m = R.MODULES[nom]
        if murs:
            liste, _ = R.avec_mur(liste, murs, nom)
        if not liste or not EAL.does_asset_exist(m["chemin"]):
            continue
        a = ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
        hism = _composant_instances(a)
        hism.set_static_mesh(EAL.load_asset(m["chemin"]))
        hism.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        hism.set_editor_property("cast_shadow", m["ombre"])
        hism.set_editor_property("instance_end_cull_distance", 15000)
        hism.add_instances([unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=l), unreal.Vector(*e))
                            for x, y, z, l, e in liste], False, True)
        finir(a, f"VN_Relief_{nom}")
        faits[nom] = len(liste)
    # grillage CityStreets autour des cours du port et derrière la zone commerciale (toute la carte), solide comme les clôtures
    import kits as K
    g, ecartes = R.grillages(plan=P.Plan())
    chemin = K.MODULES_CLOTURE["grillage"]["chemin"]
    if g and EAL.does_asset_exist(chemin):
        a = ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
        hism = _composant_instances(a)
        hism.set_static_mesh(EAL.load_asset(chemin))
        hism.set_collision_profile_name("BlockAll")
        hism.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
        hism.set_editor_property("cast_shadow", False)
        hism.set_editor_property("instance_end_cull_distance", 20000)
        hism.add_instances([unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=l), unreal.Vector(*e))
                            for x, y, z, l, e in g], False, True)
        finir(a, "VN_Relief_grillage")
        faits["grillage"] = len(g)
    note(f"reliefs des façades (zone {R.ZONE}) et grillages : {faits} ; {ecartes} modules de grillage écartés (rue ou bâtiment)")


def facades():
    """13/11 (chef ; kit de S19, version A choisie par le créateur) : les immeubles du kit de façades stylisées sur la rue témoin du
    départ du joueur (facades_kit.py : posés 31 cm devant nos façades, sans boutique d'essai, jamais sur un lieu de jeu). Un acteur,
    un composant à instances par pièce (une vingtaine d'appels de dessin), 8 nombres par instance (couleurs, salissure, hasard)."""
    import facades_kit as FK
    par_piece, noms = FK.poses()
    if not par_piece:
        note(f"façades du kit : aucune (zone {FK.ZONE})")
        return
    a = ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
    absents, total = [], 0
    for piece, liste in sorted(par_piece.items()):
        chemin = FK.PIECES + piece
        if not EAL.does_asset_exist(chemin):
            absents.append(piece)
            continue
        h = _composant_instances(a)
        h.set_static_mesh(EAL.load_asset(chemin))
        h.set_editor_property("num_custom_data_floats", 8)
        if piece in FK.SANS_COLLISION:
            h.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        else:
            h.set_collision_profile_name("BlockAll")
            h.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
        h.set_editor_property("cast_shadow", piece in FK.OMBRE)
        if piece in FK.FIN_150M:
            h.set_editor_property("instance_end_cull_distance", 15000)
        transfos = [unreal.Transform(unreal.Vector(*pos), unreal.Rotator(roll=0, pitch=0, yaw=l), unreal.Vector(*e))
                    for pos, l, e, _ in liste]
        indices = h.add_instances(transfos, True, True)
        for i, (_, _, _, donnees) in zip(indices, liste):
            try:
                h.set_custom_data(i, donnees, False)          # les 8 nombres d'un coup (InstancedStaticMeshComponent.h, SetCustomData)
            except Exception:
                for k, v in enumerate(donnees):
                    h.set_custom_data_value(i, k, v, False)
        total += len(liste)
    finir(a, "VN_Fac_Kit")
    note(f"façades du kit (zone {FK.ZONE}) : {len(noms)} immeubles, {total} instances, {len(par_piece) - len(absents)} pièces"
         + (f" ; pièces absentes : {absents}" if absents else ""))


FLUX_OCEAN = "/Game/FluidFlux/Surface/Templates/Ocean/BP_FluxSurface_Ocean"
FLUX_VAGUES = "/Game/FluidFlux/Waves/Blueprints/BP_FluxOceanWave"
FLUX_COULEUR = "/Game/FluidFlux/Surface/Templates/Color/CP_OceanBlue_03"   # mer de la côte : bleue (préréglages du pack)


def eau(plan):
    """13/11 (consigne §13) : l'eau du pack FluidFlux (surface d'océan et ses vagues, au niveau de la mer) à la place de la nôtre
    (mer et fleuve, VN_Eau_* et VN_Decor_Mer*, cachés mais gardés), seulement avec TM3_EAU=fluidflux (13/11 midi : notre mer par
    défaut tant que FluidFlux n'est pas validé à l'écran) ; reconstruction partielle TM3_ETAPES=eau, quelques minutes. Le pack est
    posé tel quel (pas d'essai de l'asset)."""
    nos_eaux = [a for a in ACTEURS.get_all_level_actors()
                if ETIQUETTE in [str(x) for x in a.tags] and a.get_actor_label().startswith(("VN_Eau_", "VN_Decor_Mer"))]
    # 13/11 midi : notre mer par défaut tant que FluidFlux n'est pas validé à l'écran (photos de l'éditeur : surface plate et olive,
    # bande brune au large, même réglée selon le pack) ; essai du créateur à 19 h : « jamais de carte cassée ». TM3_EAU=fluidflux.
    flux = os.environ.get("TM3_EAU", "maison") == "fluidflux" and EAL.does_asset_exist(FLUX_OCEAN)
    for a in nos_eaux:
        a.set_actor_hidden_in_game(flux)
        a.static_mesh_component.set_visibility(not flux)
    if not flux:
        note(f"eau : la nôtre ({len(nos_eaux)} pièces visibles)")
        return
    z = (plan.relief.mers[0][1] if plan.relief.mers else plan.fleuve.z_eau) * 100
    poses = {}
    for chemin, nom in ((FLUX_VAGUES, "VN_EauFlux_Vagues"), (FLUX_OCEAN, "VN_EauFlux_Ocean")):
        if not EAL.does_asset_exist(chemin):
            continue
        a = ACTEURS.spawn_actor_from_class(EAL.load_blueprint_class(chemin), unreal.Vector(P.CX * 100, P.CY * 100, z))
        finir(a, nom)
        poses[nom] = a
    # 13/11 : posée brute, la surface était plate, olive et finie (bande brune au large). Méthode du pack (documentation Fluid Flux,
    # « Recreating Ocean », imaginaryblend.com) : Surface->SurfaceMeshMode = grille infinie Niagara, Surface->OceanWaveActor =
    # l'acteur de vagues, MeshRendering->BaseColorPreset = un préréglage d'océan. Ni domaine de simulation ni modificateur de vagues
    # (côte simulée : coût pour 14 joueurs, à voir plus tard). Les réglages passent par set_editor_property (notification : le
    # script de construction du Blueprint est relancé).
    ocean, vagues, reglages = poses.get("VN_EauFlux_Ocean"), poses.get("VN_EauFlux_Vagues"), []
    if ocean:
        try:
            mode = ocean.get_editor_property("SurfaceMeshMode")
            voulu = getattr(type(mode), "INFINITE_GRID_NIAGARA", None)
            if voulu is None:
                reglages.append(f"grille infinie introuvable ({type(mode).__name__} : "
                                f"{[n for n in dir(type(mode)) if n.isupper()][:12]})")
            else:
                ocean.set_editor_property("SurfaceMeshMode", voulu)
                reglages.append(f"maillage {ocean.get_editor_property('SurfaceMeshMode')}")
        except Exception as erreur:
            reglages.append(f"SurfaceMeshMode : {erreur}")
        for propriete, valeur in (("OceanWaveActor", vagues),
                                  ("BaseColorPreset", EAL.load_asset(FLUX_COULEUR) if EAL.does_asset_exist(FLUX_COULEUR) else None)):
            if valeur is None:
                continue
            try:
                ocean.set_editor_property(propriete, valeur)
                reglages.append(f"{propriete} = {valeur.get_name()}")
            except Exception as erreur:
                reglages.append(f"{propriete} : {erreur}")
    if vagues:
        for propriete in ("OceanWaveHeight", "OceanWaveLength"):
            try:
                reglages.append(f"{propriete} {vagues.get_editor_property(propriete)}")
            except Exception:
                pass
    note(f"eau : FluidFlux (océan et vagues à z = {z / 100:.1f} m ; {' ; '.join(reglages)}) ; nos {len(nos_eaux)} pièces d'eau cachées")


def bords():
    """Les murs invisibles de la zone de jeu (étape 1, 12/11) : un mur de 2 m d'épaisseur le long de chaque côté du polygone
    plan.CONTOUR, posé juste dehors, 1 m plus long à chaque bout (les coins se recouvrent)."""
    cube = EAL.load_asset("/Engine/BasicShapes/Cube")
    poly = P.CONTOUR
    sens = 1.0 if sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(poly, poly[1:] + poly[:1])) > 0 else -1.0
    for k, (a, b) in enumerate(zip(poly, poly[1:] + poly[:1])):
        dx, dy = b[0] - a[0], b[1] - a[1]
        long_ = math.hypot(dx, dy)
        # normale vers l'extérieur (polygone dans le sens direct : la droite du parcours est dehors)
        nx, ny = sens * dy / long_, -sens * dx / long_
        x, y = (a[0] + b[0]) / 2 + nx, (a[1] + b[1]) / 2 + ny
        mur = ACTEURS.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x * 100, y * 100, 0),
                                             unreal.Rotator(roll=0, pitch=0, yaw=math.degrees(math.atan2(dy, dx))))
        mur.static_mesh_component.set_static_mesh(cube)
        mur.set_actor_scale3d(unreal.Vector(long_ + 2, 2, 600))      # ±300 m : au-dessus des montagnes du bord
        mur.set_actor_hidden_in_game(True)
        mur.static_mesh_component.set_visibility(False)              # invisible aussi dans l'éditeur (photos), la collision reste
        finir(mur, f"VN_Bord_{k:02d}")


# ---------------------------------------------------------------- tout

def verifier_ecriture():
    """Après un clone ou une fusion, Git LFS sort les fichiers fabriqués en lecture seule (« lockable ») : on s'arrête net."""
    bloques = [os.path.join(d, f) for dossier in DOSSIERS_FABRIQUES if os.path.isdir(dossier)
               for d, _, fichiers in os.walk(dossier) for f in fichiers if not os.access(os.path.join(d, f), os.W_OK)]
    if bloques:
        exemples = ", ".join(os.path.relpath(b, P.RACINE) for b in bloques[:3])
        raise RuntimeError(f"{len(bloques)} fichier(s) fabriqué(s) en lecture seule ({exemples}…) : les verrouiller d'abord "
                           f"(git lfs lock <fichier>, fiche TM3 « Git ») ; rien n'a été modifié")


def preparer_carte():
    if EAL.does_asset_exist(CARTE):
        NIVEAUX.load_level(CARTE)
        anciens = [a for a in ACTEURS.get_all_level_actors() if ETIQUETTE in [str(t) for t in a.tags]]
        for a in anciens:
            ACTEURS.destroy_actor(a)
        note(f"carte rouverte, {len(anciens)} acteurs effacés")
    else:
        if not NIVEAUX.new_level(CARTE, True):
            raise RuntimeError("new_level a échoué")
        note("carte neuve (World Partition)")
    # les maillages de la maquette précédente (TM3b, ou une construction plus ancienne)
    for dossier in (MAILLAGES, MODELES):
        if EAL.does_directory_exist(dossier):
            vieux = EAL.list_assets(dossier, recursive=True, include_folder=False)
            for chemin in vieux:
                if not EAL.delete_asset(chemin):
                    raise RuntimeError(f"impossible d'effacer {chemin} (fichier en lecture seule ou utilisé ?)")
            note(f"{len(vieux)} anciens maillages effacés de {dossier}")
    # les matières de TM3b (MI_VN_ASPHALTE…, en capitales) : remplacées par celles de Blender (MI_VN_Asphalte…) ; sous Windows
    # les noms ne distinguent pas les capitales, il faut donc les effacer d'abord
    for nom in ANCIENNES_MATIERES:
        chemin = f"{MATIERES}/{nom}"
        if EAL.does_asset_exist(chemin) and not EAL.delete_asset(chemin):
            raise RuntimeError(f"impossible d'effacer {chemin}")


ANCIENNES_MATIERES = ["M_VN_Couleur"] + ["MI_VN_" + n for n in ("AFFAIRES", "ASPHALTE", "BORD", "CENTRE", "CITE", "COLLINE", "EAU",
                                                                "FAUBOURG", "GLISSIERE", "MARQUAGE", "PAVILLONS", "PORT", "SUD",
                                                                "TERRE_PLEIN", "TROTTOIR")]


def main():
    debut = time.time()
    unreal.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")
    verifier_ecriture()
    plan = P.Plan()
    erreurs, _ = plan.controler()
    if erreurs:
        raise RuntimeError(f"le plan a {len(erreurs)} erreur(s) : python -I Tools/ville_neuve/plan.py")
    etapes = ("matieres", "maillages", "instances", "decalques", "kits", "reliefs", "facades", "eau", "lumiere", "departs", "bords")
    seules = [e for e in os.environ.get("TM3_ETAPES", "").split(",") if e]
    if seules == ["nouveau_plan"]:
        # 25/12 : un nouveau plan de rues : tout ce qui en dépend, rien d'autre (ciel, lumière, matières, décor lointain, murs gardés)
        seules = ["formes", "instances", "decalques", "kits", "reliefs", "facades", "departs"]
    if seules:
        # reconstruction partielle (réglages de lumière, décor) : seuls les acteurs de ces étapes sont refaits
        if not EAL.does_asset_exist(CARTE):
            raise RuntimeError("carte absente : construire d'abord tout")
        NIVEAUX.load_level(CARTE)
        prefixes = tuple(p for e in seules for p in ACTEURS_DE[e])
        anciens = [a for a in ACTEURS.get_all_level_actors() if ETIQUETTE in [str(t) for t in a.tags]
                   and a.get_actor_label().startswith(prefixes)]
        for a in anciens:
            ACTEURS.destroy_actor(a)
        note(f"reconstruction partielle {seules} : {len(anciens)} acteurs effacés")
        etapes = [e for e in etapes if e in seules] + [e for e in seules if e not in etapes]
        if "formes" in etapes:
            etapes.remove("formes")
            etapes.insert(0, "formes")
            mats = matieres_existantes()
        elif "instances" in etapes and "matieres" not in etapes:
            etapes.insert(0, "matieres")                    # S9 : nos modèles ont besoin des matières
    else:
        preparer_carte()
    for etape in etapes:
        t = time.time()
        if etape == "matieres":
            mats = matieres()
        elif etape == "formes":
            formes_en_place(mats)
        elif etape == "maillages":
            maillages(mats)
        elif etape == "instances":
            instances(mats)
        elif etape == "decalques":
            decalques(plan)
        elif etape == "kits":
            kits()
        elif etape == "reliefs":
            reliefs()
        elif etape == "facades":
            facades()
        elif etape == "eau":
            eau(plan)
        elif etape == "lumiere":
            lumiere()
        elif etape == "departs":
            departs(plan)
        elif etape == "bords":
            bords()
        else:
            raise RuntimeError(f"étape inconnue : {etape}")
        note(f"  {etape} ({time.time() - t:.0f} s)")
    monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    monde.get_world_settings().set_editor_property("kill_z", -5000.0)
    if not NIVEAUX.save_current_level():
        raise RuntimeError("la carte n'a pas pu être enregistrée")
    if not EAL.save_directory(DOSSIER, False, True):
        raise RuntimeError(f"les fichiers de {DOSSIER} n'ont pas tous pu être enregistrés")
    # S9 : les modèles et textures tirés des fichiers fournis (hors Git) ; sans ça, la carte pointe vers des fichiers absents
    if EAL.does_directory_exist(FAB) and not EAL.save_directory(FAB, False, True):
        raise RuntimeError(f"les fichiers de {FAB} n'ont pas tous pu être enregistrés")
    note(f"TM3d construit : {compte['acteurs']} acteurs, {compte['maillages']} maillages (~{compte['triangles']} triangles), "
         f"{compte['instances']} instances, en {time.time() - debut:.0f} s")
    os.makedirs(P.SORTIE, exist_ok=True)
    with open(BILAN, "w", encoding="utf-8") as f:
        f.write("\n".join(bilan) + "\n")


try:
    main()
except Exception:
    import traceback
    bilan.append("ERREUR : " + traceback.format_exc())
    os.makedirs(P.SORTIE, exist_ok=True)
    with open(BILAN, "w", encoding="utf-8") as f:
        f.write("\n".join(bilan) + "\n")
    raise
