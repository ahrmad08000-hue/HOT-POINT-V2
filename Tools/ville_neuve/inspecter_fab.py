"""Mesure des maillages des paquets Fab ajoutés au projet le 06/11 (session « ressources ») avant de les poser sur la ville neuve
(règle du créateur : se renseigner d'abord, pas d'essais à tâtons) : boîte englobante (cm), triangles du LOD 0, nombre de LOD,
Nanite, matières. Lit tous les StaticMesh des dossiers DOSSIERS. Écrit Saved/Claude/TM3/inventaire_fab.json.
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py inspecter_fab` (sans fenêtre). Rien n'est modifié ni enregistré.
"""
import json
import os

import unreal

SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "TM3", "inventaire_fab.json")
DOSSIERS = ["/Game/DZ_Assets", "/Game/Mega_Street_Props_Pack", "/Game/RoadMarkings"]
EAL = unreal.EditorAssetLibrary
SML = unreal.EditorStaticMeshLibrary


def mesurer(sm):
    b = sm.get_bounding_box()
    ns = sm.get_editor_property("nanite_settings")
    try:
        tris = SML.get_number_verts(sm, 0)
    except Exception:  # noqa: BLE001
        tris = None
    return {"taille_cm": [round(b.max.x - b.min.x), round(b.max.y - b.min.y), round(b.max.z - b.min.z)],
            "min_cm": [round(b.min.x), round(b.min.y), round(b.min.z)],
            "sommets_lod0": tris, "lods": SML.get_lod_count(sm), "nanite": bool(ns.get_editor_property("enabled")),
            "matieres": [str(m.get_editor_property("material_interface").get_name()) if m.get_editor_property("material_interface")
                         else None for m in sm.get_editor_property("static_materials")]}


def main():
    sortie = {}
    for dossier in DOSSIERS:
        for chemin in EAL.list_assets(dossier, recursive=True, include_folder=False):
            donnees = EAL.find_asset_data(chemin)
            if str(donnees.asset_class_path.asset_name) != "StaticMesh":
                continue
            sm = EAL.load_asset(chemin)
            if sm is not None:
                sortie[chemin.split(".")[0]] = mesurer(sm)
    os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
    with open(SORTIE, "w", encoding="utf-8") as f:
        json.dump(sortie, f, indent=1)
    unreal.log(f"TM3 inspecter_fab : {len(sortie)} maillages mesurés -> {SORTIE}")


main()
