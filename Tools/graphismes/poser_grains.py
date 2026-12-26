"""Après grains.py, dans l'éditeur MCP ouvert sur Entry. Ne touche aucune instance ni aucun modèle."""
import importlib
import os
from pathlib import Path
import sys
import unreal as u

racine = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
style = "/Game/HotPoint/Style/Grain"
for famille in ("Enduit", "Ecorce", "Vernis"):
    nom = "T_HP_" + famille
    task = u.AssetImportTask()
    task.filename = str(racine / "Saved" / "Claude" / "TG4" / (nom + ".tga"))
    task.destination_path, task.destination_name = style, nom
    task.automated = task.replace_existing = True
    task.save = False
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    assert task.imported_object_paths, nom
    t = u.EditorAssetLibrary.load_asset(style + "/" + nom)
    t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_BC7)
    t.set_editor_property("srgb", False)
    assert u.EditorAssetLibrary.save_loaded_asset(t, False), nom
    u.log_warning("TG4 carte " + nom)

exec((racine / "Tools/graphismes/relief_commun.py").read_text(encoding="utf-8"), {})
sys.path.insert(0, str(racine / "Tools/voitures_3d/unreal"))
ancien = os.environ.get("TC1_SANS_MAIN")
try:
    os.environ["TC1_SANS_MAIN"] = "1"
    iv = importlib.import_module("importer_voitures")
    importlib.reload(iv.finition)
    for refaire in (iv.matiere_peinture, iv.matiere_circulation_caisse, iv.matiere_detail, iv.finition.vitrage):
        u.log_warning("TG4 " + refaire().get_name())
finally:
    if ancien is None:
        del os.environ["TC1_SANS_MAIN"]
    else:
        os.environ["TC1_SANS_MAIN"] = ancien
    sys.path.pop(0)
u.log_warning("TG4 FINI")
