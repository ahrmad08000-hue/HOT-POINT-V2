"""Façades en relief (13/11, consigne §13, avec S15) : boîtes (cm), Nanite, triangles et niveaux de détail des corniches et bandeaux
du pack City candidats (corniche sous les toits, bandeau au-dessus du rez-de-chaussée), pour les poser le long des façades. Rien n'est enregistré. Écrit Saved/Claude/S9/corniches_1311.json.
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py inspecter_corniches_1311` (sans fenêtre).
"""
import json
import os

import unreal

SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "S9", "corniches_1311.json")
M1 = "/Game/Mega_Street_Props_Pack/Street_Props_Pack_V1/Mesh"
M2 = "/Game/Mega_Street_Props_Pack/Street_Props_pack_V2/Meshes"
CANDIDATS = [
    "/Game/City/Assets/Buildings/MM00249-Building_02/SM_MM00249_Building_02_Roof_Trim_Tall",
    "/Game/City/Assets/Buildings/MM00249-Building_02/SM_MM00249_Building_02_Roof_Trim_Tall_left_Corner",
    "/Game/City/Assets/Buildings/MM00251-Building_04/SM_MM00251-Building_04_Roof_Trim",
    "/Game/City/Assets/Buildings/MM00251-Building_04/SM_MM00251-Building_04_Roof_Trim_Corner_left",
    "/Game/City/Assets/Buildings/MM00255-Building_08/SM_MM00255_Rooftop_Trim",
    "/Game/City/Assets/Buildings/MM00256-Building_09/SM_MM00256_Rooftop_Trim",
    "/Game/City/Assets/Buildings/MM00252-Building_05/SM_MM00252-Roof_Trim_01",
    "/Game/City/Assets/Buildings/MM00257-Building_10/SM_MM00257_Middle_Trim",
]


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
    unreal.log(f"inspecter_corniches_1311 : {sum(1 for v in sortie.values() if v)} maillages -> {SORTIE}")


main()
