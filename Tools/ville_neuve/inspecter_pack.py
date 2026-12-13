"""Mesure des objets du pack City Streets (déjà dans le projet : carte L_Ville) que la ville neuve peut reprendre à la place de ses
modèles faits par programme (juges du tour 8 : « mobilier en boîtes ») : boîte englobante (cm), triangles, Nanite. Écrit
Saved/Claude/TM3/pack_citystreets.json. Lancé par `python -I Tools/ville_neuve/lancer_unreal.py inspecter_pack`.
"""
import json
import os

import unreal

SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "TM3", "pack_citystreets.json")
M = "/Game/CityStreets/Meshes"
OBJETS = [f"{M}/TrafficStreetLights/SM_StreetLight_01", f"{M}/TrafficStreetLights/SM_StreetLight_02",
          f"{M}/TrafficStreetLights/SM_TrafficLightsDouble_01", f"{M}/TrafficStreetLights/SM_PredestrianSignal",
          f"{M}/Bench/SM_Bench", f"{M}/OutdoorBench/SM_OutdoorBench", f"{M}/OutdoorBench/SM_OutdoorBench_02",
          f"{M}/OutdoorBench/SM_OutdoorBench_03", f"{M}/OutdoorBench/SM_OutdoorBench_04", f"{M}/StreetBin/SM_StreetTrashBin",
          f"{M}/TrashProps/SM_BoulevardBin", f"{M}/TrashProps/SM_TrashCollect", f"{M}/Planters/SM_Planter01_2m",
          f"{M}/Planters/SM_Planter01_3m", f"{M}/Foliage/SM_Shrub01", f"{M}/Foliage/SM_Shrub01_b", f"{M}/Foliage/SM_BeechTree01",
          f"{M}/Foliage/SM_BeechTree02", f"{M}/Foliage/SM_BeechTree03", f"{M}/ChainlinkFence/SM_ChainlinkFence",
          f"{M}/OutdoorFurniture/SM_OutsideChair", f"{M}/OutdoorFurniture/SM_OutsideTable", f"{M}/OutdoorFurniture/SM_GardenTable",
          f"{M}/OutdoorFurniture/SM_GardenChair", f"{M}/Pots/SM_Pot01", f"{M}/ParkingCurbs/SM_ParkingCurb_1",
          f"{M}/Hydrant/SM_Hydrant"]


def main():
    sortie = {}
    for chemin in OBJETS:
        sm = unreal.EditorAssetLibrary.load_asset(chemin)
        if sm is None:
            sortie[chemin] = None
            continue
        b = sm.get_bounding_box()
        ns = sm.get_editor_property("nanite_settings")
        sortie[chemin] = {"min": [round(b.min.x, 1), round(b.min.y, 1), round(b.min.z, 1)],
                          "max": [round(b.max.x, 1), round(b.max.y, 1), round(b.max.z, 1)],
                          "nanite": bool(ns.get_editor_property("enabled")),
                          "matieres": [str(m.get_editor_property("material_interface").get_name()) if m.get_editor_property("material_interface") else None
                                       for m in sm.get_editor_property("static_materials")]}
    # où est la masse du haut (dossier d'un banc, tête d'un lampadaire) : moyenne des sommets au-dessus de 65 % de la hauteur
    for chemin, v in sortie.items():
        if not v:
            continue
        sm = unreal.EditorAssetLibrary.load_asset(chemin)
        try:
            sommets = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(sm, 0, 0)[0]
        except Exception as e:  # noqa: BLE001
            v["haut"] = str(e)[:80]
            continue
        zmax = v["max"][2]
        haut = [q for q in sommets if q.z > 0.65 * zmax]
        if haut:
            v["haut"] = [round(sum(q.x for q in haut) / len(haut), 1), round(sum(q.y for q in haut) / len(haut), 1), len(haut)]
    with open(SORTIE, "w", encoding="utf-8") as f:
        json.dump(sortie, f, indent=1)
    unreal.log(f"TM3 inspecter_pack : {sum(1 for v in sortie.values() if v)} objets mesurés -> {SORTIE}")


main()
