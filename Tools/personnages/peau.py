"""TP1, tâche 5 : la matière de peau des joueurs (Python d'Unreal, sans écran).

Lancé par : python -I Tools/personnages/lancer.py peau
Fabrique /Game/Personnages/Materiaux/M_Personnage_Peau et 3 instances (MI_Peau_Tete, MI_Peau_Bras, MI_Peau_Corps) d'après les
matières du pack police (MI_Head / MI_Head_Afro, MI_Arms / MI_Arms_Afro, MI_Body / MI_Body_Afro : Saved/Claude/TP1/matieres_textures.csv).

La matière (méthode, étape 3) :
  - couleur = mélange de la texture claire et de la texture foncée du pack (Custom Primitive Data, case 3), puis ramenée à la couleur
    moyenne visée (cases 0 à 2, linéaires, Data/Personnages/Peaux.csv) : couleur × teinte / moyenne de la texture. La moyenne est lue
    par la carte graphique dans le plus petit niveau de la texture (1 pixel) : aucune mesure à faire à la main ;
  - relief et rugosité : ceux du pack (Normal, ORM : occlusion, rugosité, métal).
Le pack n'est jamais modifié : les instances pointent vers ses textures. Relancer le script refait la matière à l'identique.
"""
import unreal

DOSSIER = "/Game/Personnages/Materiaux"
NOM = "M_Personnage_Peau"
PACK = "/Game/Modular_Police/Materials/Male_Body"
INSTANCES = {   # notre instance : (matière claire du pack, matière foncée du pack)
    "MI_Peau_Tete": ("MI_Head", "MI_Head_Afro"),
    "MI_Peau_Bras": ("MI_Arms", "MI_Arms_Afro"),
    "MI_Peau_Corps": ("MI_Body", "MI_Body_Afro"),
}
MIP_MOYENNE = 14      # au-delà du dernier niveau : le moteur prend le plus petit (1 × 1 pixel, la moyenne de la texture)
PEAU_DEFAUT = unreal.LinearColor(0.6939, 0.3712, 0.2122, 0.25)   # PEAU_3 : aperçu dans l'éditeur seulement

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary


def journal(texte):
    unreal.log("TP1 peau : " + texte)


def texture_de(mi, parametre):
    tex = MEL.get_material_instance_texture_parameter_value(mi, parametre)
    if not tex:
        raise RuntimeError(f"ERREUR {mi.get_name()} : pas de texture {parametre}")
    return tex


def type_echantillon(tex):
    if tex.get_editor_property("compression_settings") == unreal.TextureCompressionSettings.TC_NORMALMAP:
        return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    if not tex.get_editor_property("srgb"):
        return unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    return unreal.MaterialSamplerType.SAMPLERTYPE_COLOR


def noeud_texture(mat, parametre, tex, x, y, mip=None):
    e = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    e.set_editor_property("parameter_name", parametre)
    e.set_editor_property("texture", tex)
    e.set_editor_property("sampler_type", type_echantillon(tex))
    if mip is not None:
        e.set_editor_property("mip_value_mode", unreal.TextureMipValueMode.TMVM_MIP_LEVEL)
        e.set_editor_property("const_mip_value", mip)
    return e


def noeud(mat, classe, x, y):
    return MEL.create_material_expression(mat, classe, x, y)


def relier(a, sortie, b, entree):
    if not MEL.connect_material_expressions(a, sortie, b, entree):
        raise RuntimeError(f"ERREUR liaison {a.get_name()}.{sortie} -> {b.get_name()}.{entree}")


def fabriquer_matiere(claire, foncee):
    """La matière mère, à partir des textures du corps (valeurs par défaut ; chaque instance met les siennes)."""
    chemin = f"{DOSSIER}/{NOM}"
    if EAL.does_asset_exist(chemin):
        mat = unreal.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NOM, DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_skeletal_mesh", True)

    t_claire = texture_de(claire, "BaseColor")
    t_foncee = texture_de(foncee, "BaseColor")
    c = noeud_texture(mat, "CouleurClaire", t_claire, -1400, -300)
    f = noeud_texture(mat, "CouleurFoncee", t_foncee, -1400, 0)
    mc = noeud_texture(mat, "CouleurClaire", t_claire, -1400, 300, MIP_MOYENNE)
    mf = noeud_texture(mat, "CouleurFoncee", t_foncee, -1400, 600, MIP_MOYENNE)
    n = noeud_texture(mat, "Normale", texture_de(claire, "Normal"), -600, 700)
    orm = noeud_texture(mat, "ORM", texture_de(claire, "ORM"), -600, 400)

    peau = noeud(mat, unreal.MaterialExpressionVectorParameter, -1400, -650)
    peau.set_editor_property("parameter_name", "Peau")
    peau.set_editor_property("default_value", PEAU_DEFAUT)
    peau.set_editor_property("use_custom_primitive_data", True)
    peau.set_editor_property("primitive_data_index", 0)

    detail = noeud(mat, unreal.MaterialExpressionLinearInterpolate, -1000, -150)
    relier(c, "RGB", detail, "A")
    relier(f, "RGB", detail, "B")
    relier(peau, "A", detail, "Alpha")

    moyenne = noeud(mat, unreal.MaterialExpressionLinearInterpolate, -1000, 400)
    relier(mc, "RGB", moyenne, "A")
    relier(mf, "RGB", moyenne, "B")
    relier(peau, "A", moyenne, "Alpha")

    plancher = noeud(mat, unreal.MaterialExpressionMax, -800, 400)
    plancher.set_editor_property("const_b", 0.001)
    relier(moyenne, "", plancher, "A")

    gain = noeud(mat, unreal.MaterialExpressionDivide, -600, -450)
    relier(peau, "", gain, "A")
    relier(plancher, "", gain, "B")

    couleur = noeud(mat, unreal.MaterialExpressionMultiply, -400, -200)
    relier(detail, "", couleur, "A")
    relier(gain, "", couleur, "B")

    borne = noeud(mat, unreal.MaterialExpressionSaturate, -200, -200)
    relier(couleur, "", borne, "")

    MEL.connect_material_property(borne, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(orm, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    MEL.connect_material_property(orm, "G", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(n, "RGB", unreal.MaterialProperty.MP_NORMAL)

    MEL.recompile_material(mat)
    EAL.save_asset(chemin, only_if_is_dirty=False)
    journal(f"{chemin} fabriquée")
    return mat


def fabriquer_instance(mat, nom, claire, foncee):
    chemin = f"{DOSSIER}/{nom}"
    if EAL.does_asset_exist(chemin):
        mi = unreal.load_asset(chemin)
    else:
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, unreal.MaterialInstanceConstant,
                                                                     unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, mat)
    MEL.set_material_instance_texture_parameter_value(mi, "CouleurClaire", texture_de(claire, "BaseColor"))
    MEL.set_material_instance_texture_parameter_value(mi, "CouleurFoncee", texture_de(foncee, "BaseColor"))
    MEL.set_material_instance_texture_parameter_value(mi, "Normale", texture_de(claire, "Normal"))
    MEL.set_material_instance_texture_parameter_value(mi, "ORM", texture_de(claire, "ORM"))
    MEL.update_material_instance(mi)
    EAL.save_asset(chemin, only_if_is_dirty=False)
    journal(f"{chemin} : {claire.get_name()} / {foncee.get_name()}")


def main():
    pack = {nom: unreal.load_asset(f"{PACK}/{nom}") for paire in INSTANCES.values() for nom in paire}
    manquants = [n for n, m in pack.items() if not m]
    if manquants:
        raise RuntimeError(f"ERREUR matières du pack introuvables : {manquants}")
    mat = fabriquer_matiere(pack["MI_Body"], pack["MI_Body_Afro"])
    for nom, (claire, foncee) in INSTANCES.items():
        fabriquer_instance(mat, nom, pack[claire], pack[foncee])
    journal("fin")


main()
