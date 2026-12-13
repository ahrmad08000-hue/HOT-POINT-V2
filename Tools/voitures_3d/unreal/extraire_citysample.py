"""CitySampleVehicles (pack du créateur, 13/11 ; fiche TC1 E25, S2) : liste les maillages squelettiques de chaque véhicule (os, emplacements de
matière, triangles du LOD 0) et les exporte en FBX (LOD 0) pour les séparer en pièces dans Blender. Sans écran, aucune modification du pack :

  python -I Tools/voitures_3d/lancer_unreal_tc1.py extraire_citysample     [TC1_CITY=vehicle13_Car,vehicle02_Car,...]

Sortie : Saved/Claude/TC1/city/<véhicule>/infos.json et <maillage>.fbx
"""
import json
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TC1", "city")
BASE = "/Game/PoliceAI/DemoContent/CitySampleVehicles"
EAL = unreal.EditorAssetLibrary
INFOS = os.environ.get("TC1_CITY_INFOS") == "1"   # seulement les infos (rôles des matières), sans exporter de FBX (plantait en NullRHI pour les squelettiques)
voulus = [x for x in os.environ.get("TC1_CITY", "").split(",") if x] or [
    "vehicle13_Car", "vehicle02_Car", "vehicle03_Car", "vehicle05_Car", "vehicle06_Car", "vehicle07_Car", "vehicle12_Car", "vehicle04_Truck", "vehicle01_Van"]


def journal(*a):
    unreal.log_warning("TC1 CITY : " + " ".join(str(x) for x in a))


try:
    os.makedirs(SORTIE, exist_ok=True)
    for v in voulus:
        dossier = os.path.join(SORTIE, v)
        os.makedirs(dossier, exist_ok=True)
        infos = {"vehicule": v, "actifs": {}, "squelettiques": []}
        for chemin in EAL.list_assets(f"{BASE}/{v}", recursive=True, include_folder=False):
            d = EAL.find_asset_data(chemin)
            classe = str(d.asset_class_path.asset_name)
            infos["actifs"].setdefault(classe, []).append(str(d.package_name))
        for chemin in infos["actifs"].get("SkeletalMesh", []) + infos["actifs"].get("StaticMesh", []):
            sk = unreal.load_asset(chemin)
            if sk is None:
                continue
            if isinstance(sk, unreal.StaticMesh):
                infos["squelettiques"].append({"chemin": chemin, "nom": sk.get_name(), "statique": True,
                                               "materiaux": [str(m.get_editor_property("material_slot_name")) + "=" + (m.get_editor_property("material_interface").get_name() if m.get_editor_property("material_interface") else "-") for m in sk.get_editor_property("static_materials")]})
                t = unreal.AssetExportTask()
                t.object, t.filename, t.automated, t.replace_identical, t.prompt = sk, os.path.join(dossier, sk.get_name() + ".fbx"), True, True, False
                if not INFOS:
                    unreal.Exporter.run_asset_export_task(t)
                continue
            squelette = sk.get_editor_property("skeleton")
            os_ = [str(n) for n in squelette.get_bone_names()] if squelette and hasattr(squelette, "get_bone_names") else []
            mats = [str(m.get_editor_property("material_slot_name")) + "=" + (m.get_editor_property("material_interface").get_name() if m.get_editor_property("material_interface") else "-") for m in sk.get_editor_property("materials")]
            info = {"chemin": chemin, "nom": sk.get_name(), "os": os_, "materiaux": mats}
            try:
                info["lods"] = int(unreal.SkeletalMeshEditorSubsystem().get_lod_count(sk)) if hasattr(unreal, "SkeletalMeshEditorSubsystem") else -1
            except Exception as ex:
                info["lods"] = repr(ex)
            infos["squelettiques"].append(info)
            if INFOS or "Transparent" in chemin or "LOD" in sk.get_name():
                continue
            t = unreal.AssetExportTask()
            t.object = sk
            t.filename = os.path.join(dossier, sk.get_name() + ".fbx")
            t.automated = True
            t.replace_identical = True
            t.prompt = False
            opt = unreal.FbxExportOption()
            opt.set_editor_property("level_of_detail", False)
            t.options = opt
            info["export"] = bool(unreal.Exporter.run_asset_export_task(t))
        with open(os.path.join(dossier, "infos.json"), "w", encoding="utf-8") as f:
            json.dump(infos, f, ensure_ascii=False, indent=1)
        journal(v, {k: len(a) for k, a in infos["actifs"].items()}, [s["nom"] for s in infos["squelettiques"]])
finally:
    unreal.SystemLibrary.quit_editor()
