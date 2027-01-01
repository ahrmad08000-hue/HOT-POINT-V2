# Session Joueur (TJ1) : les pieces de NOTRE interface de jeu (Source/HotPoint/UI/HotPointInterfaceJeu, dessin officiel du QG du 14/11).
# Elles ne dependent d'aucun pack :
#   1. la carte de la ville, le NORD EN HAUT, dessinee depuis Data/VilleNeuve (dessiner_carte_ville.py), importee dans
#      /Game/HotPoint/Interface/T_HP_Carte_VilleNeuve ; son cadre dans le monde est ecrit dans Data/Interface/CarteVille.csv ;
#   2. la matiere de la mini-carte ronde (/Game/HotPoint/Interface/M_HP_MiniCarteJeu) : bord blanc de 3 pour 190 de diametre comme sur
#      la planche 1 ; notre code lui donne le centre de la vue (PosU, PosV) a chaque image.
# Sans danger si rejoue : tout est refait a l'identique. Lancement : .\Tools\joueur\lancer_script.ps1 -Nom faire_interface_jeu
import io
import os
import sys

import unreal

PROJET = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ICI = os.path.join(PROJET, "Tools", "joueur")
DOSSIER = "/Game/HotPoint/Interface"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
NL = chr(10)


def log(m):
    unreal.log_warning("TJ1 INTERFACE : " + m)


vert = False
try:
    sys.path.insert(0, ICI)
    import dessiner_carte_ville as D
    png = os.path.join(PROJET, "Saved", "Claude", "TJ1", "carte", "carte_ville_nord.png")
    cadre = D.dessiner(png, 2048, nord_en_haut=True, sombre=True)     # fond sombre et routes grises du dessin officiel
    # 01/01 (DA10) : la carte en relief rendue par Blender (Tools/ville_neuve/carte_3d_blender.py) a le meme cadre et remplace le dessin
    relief = os.path.join(PROJET, "Saved", "Claude", "DA10", "carte", "carte_ville_3d.png")
    if os.path.isfile(relief):
        png = relief
    else:
        log("carte en relief absente (carte_3d_blender.py) : le dessin plat est importe")
    os.makedirs(os.path.join(PROJET, "Data", "Interface"), exist_ok=True)
    io.open(os.path.join(PROJET, "Data", "Interface", "CarteVille.csv"), "w", encoding="utf-8", newline=NL).write(
        "Name,origine_x_cm,origine_y_cm,cote_cm,notes" + NL
        + "L_VilleNeuve,%.0f,%.0f,%.0f,cadre de la carte de la mini-carte (nord en haut) ; ecrit par Tools/joueur/faire_interface_jeu.py" % (
            cadre["origine_x_cm"], cadre["origine_y_cm"], cadre["cote_cm"]) + NL)
    t = unreal.AssetImportTask()
    for k, v in (("filename", png), ("destination_path", DOSSIER), ("destination_name", "T_HP_Carte_VilleNeuve"), ("automated", True), ("replace_existing", True), ("save", True)):
        t.set_editor_property(k, v)
    AT.import_asset_tasks([t])
    tex = EAL.load_asset(DOSSIER + "/T_HP_Carte_VilleNeuve")
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("never_stream", True)
    EAL.save_loaded_asset(tex, False)
    log("carte importee ; cadre %s" % cadre)

    ch = DOSSIER + "/M_HP_MiniCarteJeu"
    m = EAL.load_asset(ch) if EAL.does_asset_exist(ch) else AT.create_asset("M_HP_MiniCarteJeu", DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)

    def scalaire(nom, v, y):
        e = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -1100, y)
        e.set_editor_property("parameter_name", nom)
        e.set_editor_property("default_value", v)
        return e

    def code(texte, sortie, entrees, x):
        c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, x, 0)
        c.set_editor_property("code", texte)
        c.set_editor_property("output_type", sortie)
        liste = []
        for nom, _, _ in entrees:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", nom)
            liste.append(i)
        c.set_editor_property("inputs", liste)
        for nom, source, broche in entrees:
            if not MEL.connect_material_expressions(source, broche, c, nom):
                raise RuntimeError("raccord refuse vers « %s »" % nom)
        return c

    uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1100, -200)
    # 0,12 de la carte de 2 km dans le rond : 240 m de ville, on voit les rues voisines
    place = code("return (UV - 0.5) * Zoom + float2(PosU, PosV);", unreal.CustomMaterialOutputType.CMOT_FLOAT2,
                 [("UV", uv, ""), ("PosU", scalaire("PosU", 0.5, -100), ""), ("PosV", scalaire("PosV", 0.5, 0), ""), ("Zoom", scalaire("Zoom", 0.12, 100), "")], -700)
    carte = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -450, 0)
    carte.set_editor_property("parameter_name", "Carte")
    carte.set_editor_property("texture", tex)
    if not MEL.connect_material_expressions(place, "", carte, "UVs"):
        raise RuntimeError("raccord refuse vers les coordonnees de la texture")
    rond = code(NL.join([
        "float d = length(UV - 0.5) * 2.0;",
        "float e = max(fwidth(d) * 1.5, 0.0001);",
        "float a = saturate((1.0 - d) / e);",
        "float anneau = saturate((d - 0.968) / e);",
        "float3 rvb = lerp(Carte, float3(1.0, 1.0, 1.0), anneau * 0.9);",
        "return float4(rvb, a);"]), unreal.CustomMaterialOutputType.CMOT_FLOAT4, [("UV", uv, ""), ("Carte", carte, "RGB")], -250)
    rvb = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -100, -60)
    a = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -100, 80)
    for k, v1, v2 in (("r", True, False), ("g", True, False), ("b", True, False), ("a", False, True)):
        rvb.set_editor_property(k, v1)
        a.set_editor_property(k, v2)
    MEL.connect_material_expressions(rond, "", rvb, "")
    MEL.connect_material_expressions(rond, "", a, "")
    MEL.connect_material_property(rvb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(a, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)
    log("matiere de la mini-carte faite")
    vert = True
except Exception as e:
    log("ECHEC : %s" % str(e)[:400])
log("FINI " + ("vert" if vert else "ROUGE"))
