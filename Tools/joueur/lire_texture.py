# Session Joueur (TJ1) : ecrit une texture de notre copie du pack en PNG pour la regarder (rien n'est modifie).
#   chemins dans Saved/Claude/TJ1/lire_texture.txt (un par ligne) ; sorties dans Saved/Claude/TJ1/point_rouge/
import io
import os

import unreal

racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sortie = racine + "Saved/Claude/TJ1/point_rouge/"
os.makedirs(sortie, exist_ok=True)
for chemin in io.open(racine + "Saved/Claude/TJ1/lire_texture.txt", encoding="utf-8").read().split():
    t = unreal.EditorAssetLibrary.load_asset(chemin)
    if not t:
        unreal.log_warning("TJ1 TEXTURE : introuvable : " + chemin)
        continue
    tache = unreal.AssetExportTask()
    tache.set_editor_property("object", t)
    tache.set_editor_property("filename", sortie + t.get_name() + ".png")
    tache.set_editor_property("automated", True)
    tache.set_editor_property("prompt", False)
    tache.set_editor_property("replace_identical", True)
    ok = unreal.Exporter.run_asset_export_task(tache)
    unreal.log_warning("TJ1 TEXTURE : %s : %d x %d, sRGB %s, compression %s, adresse %s, ecrit %s" % (
        t.get_name(), t.blueprint_get_size_x(), t.blueprint_get_size_y(), t.get_editor_property("srgb"), t.get_editor_property("compression_settings"), t.get_editor_property("address_x"), ok))
unreal.log_warning("TJ1 TEXTURE : FINI")
