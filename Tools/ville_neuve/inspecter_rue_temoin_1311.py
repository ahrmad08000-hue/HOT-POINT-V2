"""Rue témoin (13/11, ajout du créateur au §13 : arbres, route, trottoir, grillage pris dans ses packs) : boîtes (cm), Nanite,
triangles et niveaux de détail des clôtures et des arbres candidats, pour régler leur échelle et leur lacet dans Packs.csv et juger
leur coût avant de les poser. Rien n'est enregistré. Écrit Saved/Claude/S9/rue_temoin_1311.json.
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py inspecter_rue_temoin_1311` (sans fenêtre).
"""
import json
import os

import unreal

SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "S9", "rue_temoin_1311.json")
M1 = "/Game/Mega_Street_Props_Pack/Street_Props_Pack_V1/Mesh"
M2 = "/Game/Mega_Street_Props_Pack/Street_Props_pack_V2/Meshes"
CANDIDATS = [f"{M1}/SM_Fence_3", f"{M1}/SM_Fence_4", f"{M2}/SM_Fence_1_A", f"{M2}/SM_Fence_2_A", f"{M2}/SM_Fence_3_A",
             "/Game/City/Assets/MM00269_Fence_1/SM_MM00269_Fence_1_2m", "/Game/CityStreets/Meshes/ChainlinkFence/SM_ChainlinkFence",
             "/Game/City/Assets/Foliage/MM00293-Tree_Kit/SM_MM00293-Tree_01", "/Game/City/Assets/Foliage/MM00293-Tree_Kit/SM_MM00293-Tree_02",
             "/Game/City/Assets/Foliage/MM00293-Tree_Kit/SM_MM00293-Tree_03", "/Game/City/Assets/Foliage/MM00293-Tree_Kit/SM_MM00293-Tree_03_Var2",
             "/Game/CityStreets/Meshes/Foliage/Trees/SM_BeechTree01", "/Game/DZ_Assets/DZ_Trees/Meshes/Coconut_Tree/SM_Coconut_Tree_1",
             "/Game/CityStreets/Meshes/Street/SM_Curb01_4m", "/Game/Mega_Street_Props_Pack/Street_Props_pack_V2/Meshes/SM_Curb_1"] + \
            [f"/Game/CityStreets/Meshes/ChainlinkFence/SM_ChainlinkFence{s}" for s in ("", "_Mid", "_Corner", "_End_L", "_End_R")] + \
            [f"/Game/CityStreets/Meshes/WoodenFence/SM_WoodenFence{s}" for s in ("", "02", "03", "_Pole")]


def main():
    sortie = {}
    sml = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for chemin in CANDIDATS:
        m = unreal.EditorAssetLibrary.load_asset(chemin) if unreal.EditorAssetLibrary.does_asset_exist(chemin) else None
        if not isinstance(m, unreal.StaticMesh):
            sortie[chemin] = None
            continue
        b = m.get_bounding_box()
        d = {"min": [round(b.min.x), round(b.min.y), round(b.min.z)], "max": [round(b.max.x), round(b.max.y), round(b.max.z)],
             "lods": sml.get_lod_count(m)}
        try:
            d["nanite"] = bool(m.get_editor_property("nanite_settings").get_editor_property("enabled"))
        except Exception:
            d["nanite"] = None
        try:
            d["triangles_lod0"] = sml.get_number_triangles(m, 0) if hasattr(sml, "get_number_triangles") else m.get_num_triangles(0)
        except Exception:
            d["triangles_lod0"] = None
        d["matieres"] = [s.get_editor_property("material_interface").get_path_name().split(".")[0]
                         for s in m.get_editor_property("static_materials") if s.get_editor_property("material_interface")]
        sortie[chemin] = d
    os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
    with open(SORTIE, "w", encoding="utf-8") as f:
        json.dump(sortie, f, ensure_ascii=False, indent=1)
    unreal.log(f"inspecter_rue_temoin_1311 : {sum(1 for v in sortie.values() if v)} maillages -> {SORTIE}")


main()
