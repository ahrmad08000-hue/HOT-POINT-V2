"""27/12 : refait M_HP_Sol d'après le CODE de sols_textures.py, sans toucher aux instances (leurs teintes ont pu être réglées depuis).
Avant : git lfs lock Content/HotPoint/Style/M_HP_Sol.uasset. Éditeur ouvert sur /Engine/Maps/Entry (MCP). Bilan : Saved/Claude/route.txt"""
import traceback

import unreal

R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
try:
    s = open(R + "Tools/graphismes/sols_textures.py", encoding="utf-8").read()
    d = {}
    exec(compile(s[:s.index('if "SANS_IMPORT" not in globals()')], "sols_textures", "exec"), d)
    m, rates, err = d["matiere"]()
    dit = f"liens ratés {rates} ; compilation {err} ; enregistrée {unreal.EditorAssetLibrary.save_loaded_asset(m, False)}"
except Exception:
    dit = "ERR " + traceback.format_exc()
open(R + "Saved/Claude/route.txt", "w", encoding="utf-8").write(dit + "\nFIN")
