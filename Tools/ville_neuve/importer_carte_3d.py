"""Installe la carte en relief (rendue par carte_3d_blender.py) dans /Game/HotPoint/Interface/T_HP_Carte_VilleNeuve.

Dans l'éditeur ouvert (MCP) :  python -I -B Tools/mcp_unreal.py 18765 "<projet>" Tools/ville_neuve/importer_carte_3d.py
Le verrou LFS de la texture se prend avant (git lfs lock). Seule la texture change : la matière de la mini-carte n'est pas touchée.
"""
import os

import unreal

PROJET = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
PNG = os.path.join(PROJET, "Saved", "Claude", "DA10", "carte", "carte_ville_3d.png")
DOSSIER = "/Game/HotPoint/Interface"
NOM = "T_HP_Carte_VilleNeuve"


def installer():
    if not os.path.isfile(PNG):
        raise RuntimeError("image absente : lancer d'abord carte_3d_blender.py dans Blender")
    t = unreal.AssetImportTask()
    for k, v in (("filename", PNG), ("destination_path", DOSSIER), ("destination_name", NOM), ("automated", True),
                 ("replace_existing", True), ("save", True)):
        t.set_editor_property(k, v)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    tex = unreal.EditorAssetLibrary.load_asset(DOSSIER + "/" + NOM)
    # image d'interface : couleurs sRGB, compression soignée, réductions (la mini-carte la montre très rapetissée)
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("never_stream", True)
    ok = unreal.EditorAssetLibrary.save_loaded_asset(tex, False)
    unreal.log_warning("DA10 CARTE : importee %dx%d, enregistree=%s" % (tex.blueprint_get_size_x(), tex.blueprint_get_size_y(), ok))


installer()
