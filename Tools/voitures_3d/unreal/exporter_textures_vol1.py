"""Plaques fictives sur les voitures de Vehicles_Vol1 (fiche TC1 E24, S2, 13/11) : exporte en PNG la texture de couleur de chaque matière
de carrosserie du pack (paramètre « Base Color Texture » des MI_*-Body), pour y repérer et remplacer les plaques dans Blender. Sans écran,
aucune modification du pack :   python -I Tools/voitures_3d/lancer_unreal_tc1.py exporter_textures_vol1
Sortie : Saved/Claude/TC1/vol1/textures/<texture>.png et corps.json (matière -> texture)."""
import json
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TC1", "vol1", "textures")
EAL = unreal.EditorAssetLibrary
try:
    os.makedirs(SORTIE, exist_ok=True)
    corps = {}
    for a in EAL.list_assets("/Game/Vehicles_Vol1/Materials", recursive=True, include_folder=False):
        mi = unreal.load_asset(a)
        if not isinstance(mi, unreal.MaterialInstanceConstant) or not str(mi.get_name()).endswith(("-Body", "_Body")):
            continue
        for p in mi.get_editor_property("texture_parameter_values"):
            if str(p.get_editor_property("parameter_info").get_editor_property("name")) == "Base Color Texture":
                t = p.get_editor_property("parameter_value")
                if t is None:
                    continue
                task = unreal.AssetExportTask()
                task.object, task.filename, task.automated, task.replace_identical, task.prompt = t, os.path.join(SORTIE, t.get_name() + ".png"), True, True, False
                ok = unreal.Exporter.run_asset_export_task(task)
                corps[mi.get_name()] = {"texture": t.get_name(), "chemin": t.get_path_name(), "export": bool(ok), "taille": [t.blueprint_get_size_x(), t.blueprint_get_size_y()]}
    with open(os.path.join(os.path.dirname(SORTIE), "corps.json"), "w", encoding="utf-8") as f:
        json.dump(corps, f, ensure_ascii=False, indent=1)
    unreal.log_warning("TC1 VOL1 : textures de corps " + json.dumps(corps))
finally:
    unreal.SystemLibrary.quit_editor()
