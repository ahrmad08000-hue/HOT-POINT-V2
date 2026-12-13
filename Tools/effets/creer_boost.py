"""Crée les matériaux du turbo réaliste (S17, 13/11) sous /Game/Vehicules/Effets/ : M_BoostFlamme, M_BoostChaleur, M_BoostTrainee.

À lancer dans l'éditeur sans écran (aucun Unreal ouvert, hors d'une compilation) :
  UnrealEditor-Cmd.exe HotPoint.uproject -ExecutePythonScript=<ce fichier> -nullrhi -unattended -nosplash

Faits par programme, sans texture à nous (seule texture : PaperNormal du moteur, pour l'air qui tremble). Le code qui s'en sert :
Source/HotPoint/Vehicles/Effets/HotPointEffetsVoiture.cpp (réglages : Data/Effets.csv, colonnes boost_*).
  - M_BoostFlamme  : sans éclairage, additif ; « Couleur » (vecteur) × « Force » (nombre). Posé sur des cônes emboîtés à l'échappement.
  - M_BoostChaleur : translucide, réfraction (« Indice ») plus forte au centre qu'au bord, normale qui défile : l'air chaud derrière les
                     échappements. Opacité presque nulle.
  - M_BoostTrainee : sans éclairage, additif, deux faces ; « Couleur » × « Force », effacé le long de U (de la voiture vers l'arrière) et
                     adouci sur les bords en V. Posé sur un plan derrière chaque feu arrière.
"""
import unreal

DOSSIER = "/Game/Vehicules/Effets"
mel = unreal.MaterialEditingLibrary
outils = unreal.AssetToolsHelpers.get_asset_tools()
MP = unreal.MaterialProperty


def creer(nom):
    chemin = f"{DOSSIER}/{nom}"
    if unreal.EditorAssetLibrary.does_asset_exist(chemin):
        unreal.EditorAssetLibrary.delete_asset(chemin)
    return outils.create_asset(nom, DOSSIER, unreal.Material, unreal.MaterialFactoryNew())


def noeud(mat, classe, x, y, **proprietes):
    n = mel.create_material_expression(mat, classe, x, y)
    for cle, valeur in proprietes.items():
        n.set_editor_property(cle, valeur)
    return n


def lier(a, b, entree, sortie=""):
    assert mel.connect_material_expressions(a, sortie, b, entree), (a, b, entree)


def finir(mat):
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log(f"creer_boost : {mat.get_path_name()} enregistré")


def flamme():
    mat = creer("M_BoostFlamme")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", False)
    couleur = noeud(mat, unreal.MaterialExpressionVectorParameter, -600, 0, parameter_name="Couleur", default_value=unreal.LinearColor(0.25, 0.5, 1.0, 1.0))
    force = noeud(mat, unreal.MaterialExpressionScalarParameter, -600, 250, parameter_name="Force", default_value=1.0)
    produit = noeud(mat, unreal.MaterialExpressionMultiply, -300, 100)
    lier(couleur, produit, "A")
    lier(force, produit, "B")
    assert mel.connect_material_property(produit, "", MP.MP_EMISSIVE_COLOR)
    finir(mat)


def chaleur():
    mat = creer("M_BoostChaleur")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property("two_sided", False)
    # la normale qui défile : PaperNormal du moteur, agrandie, deux fois plus vite en V
    uv = noeud(mat, unreal.MaterialExpressionTextureCoordinate, -1100, 0, u_tiling=2.0, v_tiling=2.0)
    defile = noeud(mat, unreal.MaterialExpressionPanner, -900, 0, speed_x=0.15, speed_y=0.9)
    lier(uv, defile, "Coordinate")
    texture = unreal.load_asset("/Engine/EngineMaterials/PaperNormal")
    normale = noeud(mat, unreal.MaterialExpressionTextureSample, -700, 0, texture=texture, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    lier(defile, normale, "UVs")
    assert mel.connect_material_property(normale, "RGB", MP.MP_NORMAL)
    # la réfraction : « Indice » au centre de la forme, 1 (rien) sur son bord (1 - Fresnel, au carré)
    bord = noeud(mat, unreal.MaterialExpressionFresnel, -900, 350, exponent=1.0, base_reflect_fraction=0.0)
    centre = noeud(mat, unreal.MaterialExpressionOneMinus, -700, 350)
    lier(bord, centre, "")
    carre = noeud(mat, unreal.MaterialExpressionMultiply, -550, 350)
    lier(centre, carre, "A")
    lier(centre, carre, "B")
    un = noeud(mat, unreal.MaterialExpressionConstant, -550, 500, r=1.0)
    indice = noeud(mat, unreal.MaterialExpressionScalarParameter, -550, 600, parameter_name="Indice", default_value=1.06)
    melange = noeud(mat, unreal.MaterialExpressionLinearInterpolate, -300, 450)
    lier(un, melange, "A")
    lier(indice, melange, "B")
    lier(carre, melange, "Alpha")
    assert mel.connect_material_property(melange, "", MP.MP_REFRACTION)
    opacite = noeud(mat, unreal.MaterialExpressionConstant, -300, 200, r=0.01)
    assert mel.connect_material_property(opacite, "", MP.MP_OPACITY)
    noir = noeud(mat, unreal.MaterialExpressionConstant3Vector, -300, 0, constant=unreal.LinearColor(0.0, 0.0, 0.0, 1.0))
    assert mel.connect_material_property(noir, "", MP.MP_BASE_COLOR)
    zero = noeud(mat, unreal.MaterialExpressionConstant, -300, 100, r=0.0)
    assert mel.connect_material_property(zero, "", MP.MP_SPECULAR)
    finir(mat)


def trainee():
    mat = creer("M_BoostTrainee")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    uv = noeud(mat, unreal.MaterialExpressionTextureCoordinate, -1200, 0)
    u = noeud(mat, unreal.MaterialExpressionComponentMask, -1000, -100, r=True, g=False, b=False, a=False)
    v = noeud(mat, unreal.MaterialExpressionComponentMask, -1000, 100, r=False, g=True, b=False, a=False)
    lier(uv, u, "")
    lier(uv, v, "")
    # le long : (1 - U)², de la voiture (U = 0) vers l'arrière (U = 1)
    reste = noeud(mat, unreal.MaterialExpressionOneMinus, -800, -100)
    lier(u, reste, "")
    long = noeud(mat, unreal.MaterialExpressionMultiply, -650, -100)
    lier(reste, long, "A")
    lier(reste, long, "B")
    # en travers : 4 V (1 - V), au carré (bords doux)
    autre = noeud(mat, unreal.MaterialExpressionOneMinus, -800, 150)
    lier(v, autre, "")
    cloche = noeud(mat, unreal.MaterialExpressionMultiply, -650, 100)
    lier(v, cloche, "A")
    lier(autre, cloche, "B")
    quatre = noeud(mat, unreal.MaterialExpressionConstant, -650, 250, r=4.0)
    cloche4 = noeud(mat, unreal.MaterialExpressionMultiply, -500, 150)
    lier(cloche, cloche4, "A")
    lier(quatre, cloche4, "B")
    travers = noeud(mat, unreal.MaterialExpressionMultiply, -350, 150)
    lier(cloche4, travers, "A")
    lier(cloche4, travers, "B")
    forme = noeud(mat, unreal.MaterialExpressionMultiply, -200, 0)
    lier(long, forme, "A")
    lier(travers, forme, "B")
    couleur = noeud(mat, unreal.MaterialExpressionVectorParameter, -500, -400, parameter_name="Couleur", default_value=unreal.LinearColor(1.0, 0.08, 0.03, 1.0))
    force = noeud(mat, unreal.MaterialExpressionScalarParameter, -500, -250, parameter_name="Force", default_value=1.0)
    teinte = noeud(mat, unreal.MaterialExpressionMultiply, -200, -300)
    lier(couleur, teinte, "A")
    lier(force, teinte, "B")
    final = noeud(mat, unreal.MaterialExpressionMultiply, 0, -100)
    lier(teinte, final, "A")
    lier(forme, final, "B")
    assert mel.connect_material_property(final, "", MP.MP_EMISSIVE_COLOR)
    finir(mat)


for etape in (flamme, chaleur, trainee):
    try:
        etape()
    except Exception as erreur:  # une erreur n'empêche pas les autres matériaux ; elle est écrite au journal
        unreal.log_error(f"creer_boost : {etape.__name__} : {erreur!r}")
unreal.log("creer_boost : fini")
