"""TG7 (27/12) : pose les façades de raccord calculées par raccords.py (acteur VN_Fac_Raccords). Éditeur ouvert sur la ville (MCP).
Après : chemins de la police (navigation.py), portes (34 sur 34)."""
import json
import sys

import unreal as u

R = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
sys.path.insert(0, R + "Tools/ville_neuve")
sys.modules.pop("instances", None)
import instances  # noqa: E402

poses = json.load(open(R + "Saved/Claude/TG7/raccords.json"))
D = "/Game/VilleNeuve/Facades/Pieces/SM_FAC_"
for k in poses:
    assert u.EditorAssetLibrary.does_asset_exist(D + k), k
OMBRE = ("Couronnement", "Bandeau", "Etage_Noble", "RDC_Plein")
b = instances.appliquer(u, "VN_Fac_Raccords", {k: dict(maillage=D + k, collision=True, ombre=k in OMBRE or k.startswith("Etage"), poses=v) for k, v in poses.items()})
u.log_warning(f"TG7 raccords {b}")
u.log_warning("TG7 RACCORDS POSES")
