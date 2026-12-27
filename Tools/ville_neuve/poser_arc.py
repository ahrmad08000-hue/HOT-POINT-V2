"""TG7 (27/12) : pose l'Arc sculpté (Tools/facades/arc.py) autour de l'ancien volume de la place de l'Arc (acteur VN_Arc_Place). MCP."""
import sys

import unreal as u

sys.path.insert(0, u.Paths.convert_relative_path_to_full(u.Paths.project_dir()) + "Tools/ville_neuve")
sys.modules.pop("instances", None)
import instances  # noqa: E402

M = "/Game/VilleNeuve/Facades/Pieces/SM_FAC_Arc_Place"
assert u.EditorAssetLibrary.does_asset_exist(M)
# les 8 nombres de l'instance : mur blanc, accent blanc, salissure, hasard ; l'avenue passe le long de Y (Reperes_VilleNeuve.csv : ARC)
b = instances.appliquer(u, "VN_Arc_Place", {"Arc_Place": dict(maillage=M, collision=True, ombre=True, poses=[[-31000.0, 70000.0, 10.0, 0.0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0.45, 0.5]])})
u.log_warning(f"TG7 arc {b}")
