"""27/12 : remplace les marquages au sol de la ville par ceux de Saved/Claude/TM3/blender/sol (blender/ouvrages.py -- marquages), sans
toucher au reste. Avant : git lfs lock Content/VilleNeuve/Maillages/SM_VN_Marquages_[01][012].uasset. Éditeur ouvert sur /Engine/Maps/Entry :

  python -I -B Tools/mcp_unreal.py 18765 "D:/Hot Point/HotPoint" Tools/ville_neuve/poser_marquages.py

Bilan : Saved/Claude/marquages.txt
"""
import glob
import sys
import traceback

import unreal as u

R = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
bilan = []
sys.path[:0] = [R + "Tools/ville_neuve", R + "Tools/facades"]
try:
    f = R + "Tools/ville_neuve/construire.py"
    s = open(f, encoding="utf-8").read()
    d = {"__name__": "sol", "__file__": f}
    exec(compile(s[:s.rindex("\ntry:\n    main()")], f, "exec"), d)
    EAL, MEL, D = u.EditorAssetLibrary, u.MaterialEditingLibrary, "/Game/HotPoint/Style"
    # la piste cyclable : la peinture du sol, en brique passée, plus usée que le blanc
    nom = "MI_HP_Sol_PisteCyclable"
    mi = u.load_asset(f"{D}/{nom}") if EAL.does_asset_exist(f"{D}/{nom}") else u.AssetToolsHelpers.get_asset_tools().create_asset(
        nom, D, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, u.load_asset(f"{D}/M_HP_Marquage"))
    MEL.set_material_instance_vector_parameter_value(mi, "Couleur", u.LinearColor(0.205, 0.098, 0.066, 1))
    MEL.set_material_instance_scalar_parameter_value(mi, "Usure", 0.75)
    MEL.update_material_instance(mi)
    bilan.append(f"{nom} {EAL.save_loaded_asset(mi, False)}")
    mats = d["matieres_existantes"]()
    mats["VN_Piste_Cyclable"] = mi
    manque = set()
    for c in sorted(glob.glob(R + "Saved/Claude/TM3/blender/sol/VN_Marquages_*.fbx")):
        sm = d["importer_fbx"](c, d["MAILLAGES"])
        manque |= d["habiller"](sm, mats, False)
        bilan.append(f"{sm.get_name()} {sm.get_num_triangles(0)} triangles, enregistré {EAL.save_loaded_asset(sm, False)}")
    bilan.append(f"sans matière {sorted(manque)}")
except Exception as e:
    bilan.append("ERR " + traceback.format_exc())
open(R + "Saved/Claude/marquages.txt", "w", encoding="utf-8").write("\n".join(bilan + ["FIN"]))
