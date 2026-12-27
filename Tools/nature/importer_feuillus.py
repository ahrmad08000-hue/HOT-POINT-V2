"""TG7 (27/12) : importe seulement des modèles d'arbres (Saved/Claude/TG2/fbx) avec les matières déjà en place, sans refaire celles-ci
(TG4 les a changées depuis). Éditeur ouvert sur /Engine/Maps/Entry (MCP). Liste : NOMS (vide = tous ceux de feuillus.py)."""
import os

import unreal

R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
s, d = open(R + "Tools/nature/importer.py", encoding="utf-8").read(), {}
exec(compile(s[:s.index("unreal.SystemLibrary.execute_console_command(None, \"Interchange")], "importer", "exec"), d)
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
N = "/Game/VilleNeuve/Nature/"
mats = {"feuilles": unreal.load_asset(N + "M_NAT_Feuilles"), "platane": unreal.load_asset(N + "MI_NAT_Ecorce_Platane"), "brune": unreal.load_asset(N + "MI_NAT_Ecorce_Brune")}
assert all(mats.values())
liste = R + "Saved/Claude/TG7/noms.txt"
NOMS = open(liste).read().split() if os.path.exists(liste) else "Platane_A Platane_B Platane_C Platane_D Platane_E Tilleul_A Tilleul_B Chene_A Chene_B Olivier_A".split()
for n in NOMS:
    d["maillage"](os.path.join(d["FBX"], f"SM_NAT_{n}.fbx"), mats)
unreal.log_warning("TG7 IMPORT FINI")
