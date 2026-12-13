"""Lit les matériaux des voitures de Vehicles_Vol1 (fiche TC1 E24, S2, 13/11) : parent, paramètres (vecteurs, scalaires, textures) de chaque
instance de matière des 5 voitures, pour savoir quel paramètre donne la couleur de la carrosserie. Sans écran, aucune modification.

  python -I Tools/voitures_3d/lancer_unreal_tc1.py lire_materiaux_vol1
"""
import json
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TC1", "vol1", "materiaux.json")
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
sortie = {}
try:
    chemins = [str(a) for a in EAL.list_assets("/Game/Vehicles_Vol1/Materials", recursive=True, include_folder=False)]
    for c in sorted(chemins):
        a = unreal.load_asset(c)
        if a is None:
            continue
        nom = a.get_name()
        info = {"classe": a.get_class().get_name(), "chemin": c}
        if isinstance(a, unreal.MaterialInstanceConstant):
            info["parent"] = a.get_editor_property("parent").get_path_name() if a.get_editor_property("parent") else None
            info["vecteurs"] = {str(p.get_editor_property("parameter_info").get_editor_property("name")): [round(p.get_editor_property("parameter_value").r, 3), round(p.get_editor_property("parameter_value").g, 3), round(p.get_editor_property("parameter_value").b, 3)] for p in a.get_editor_property("vector_parameter_values")}
            info["scalaires"] = {str(p.get_editor_property("parameter_info").get_editor_property("name")): round(p.get_editor_property("parameter_value"), 3) for p in a.get_editor_property("scalar_parameter_values")}
            info["textures"] = {str(p.get_editor_property("parameter_info").get_editor_property("name")): (p.get_editor_property("parameter_value").get_path_name() if p.get_editor_property("parameter_value") else None) for p in a.get_editor_property("texture_parameter_values")}
        elif isinstance(a, unreal.Material):
            info["vecteurs"] = [str(n) for n in MEL.get_vector_parameter_names(a)]
            info["scalaires"] = [str(n) for n in MEL.get_scalar_parameter_names(a)]
            info["textures"] = [str(n) for n in MEL.get_texture_parameter_names(a)]
            info["modele"] = str(a.get_editor_property("shading_model"))
            info["melange"] = str(a.get_editor_property("blend_mode"))
        sortie[nom] = info
    # les textures de carrosserie des voitures, exportées pour les regarder (PNG)
    dossier_tex = os.path.join(os.path.dirname(SORTIE), "textures")
    os.makedirs(dossier_tex, exist_ok=True)
    for c in chemins:
        a_ = unreal.load_asset(c) if "Body" in c else None
        for tex in ("/Game/Vehicles_Vol1/Assets/Vehicles/MM00617-Police_Car/T_MM00617_Body_BaseColor", "/Game/Vehicles_Vol1/Assets/Vehicles/MM00588-Civilian_Car_01/T_MM00588_Body_BaseColor"):
            pass
    for tex in ("/Game/Vehicles_Vol1/Assets/Vehicles/MM00617-Police_Car/T_MM00617_Body_BaseColor", "/Game/Vehicles_Vol1/Assets/Vehicles/MM00588-Civilian_Car_01/T_MM00588_Body_BaseColor",
                "/Game/Vehicles_Vol1/Assets/Vehicles/MM00589-Civilian_Car_03/T_MM00589_Body_BaseColor"):
        t = unreal.load_asset(tex)
        if t is None:
            unreal.log_warning("TC1 VOL1 : texture absente " + tex)
            continue
        task = unreal.AssetExportTask()
        task.object = t
        task.filename = os.path.join(dossier_tex, t.get_name() + ".png")
        task.automated = True
        task.prompt = False
        task.replace_identical = True
        unreal.log_warning(f"TC1 VOL1 : export {t.get_name()} {unreal.Exporter.run_asset_export_task(task)}")
    with open(SORTIE, "w", encoding="utf-8") as f:
        json.dump(sortie, f, ensure_ascii=False, indent=1)
    unreal.log_warning(f"TC1 VOL1 : {len(sortie)} matières lues -> {SORTIE}")
finally:
    unreal.SystemLibrary.quit_editor()
