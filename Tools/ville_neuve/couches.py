"""25/12 : les finitions posées par-dessus la ville (à refaire après chaque nouveau plan), en une fois et sans fenêtre.
  COUCHES=rives,marina,pignons,foret,devantures,commissariat  python -I -B Tools/ville_neuve/lancer_unreal.py couches [--rendu]
Avant : releve_voirie, voirie, appliquer_voirie, puis le calcul de rives, marina, pignons et foret (Python pur). Après : navigation.py.
"""
import importlib
import json
import os
import sys
import time

import unreal as u

ICI = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()), "Tools", "ville_neuve")
u.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")
if not u.get_editor_subsystem(u.LevelEditorSubsystem).load_level("/Game/VilleNeuve/L_VilleNeuve"):
    raise RuntimeError("Chargement de Ville Neuve impossible")
bilan = {}
for nom in [n for n in os.environ.get("COUCHES", "rives,marina,pignons,foret,devantures,commissariat").split(",") if n]:
    t = time.time()
    if nom == "commissariat":
        import commissariat_unreal as C
        r = C.releve()
        C.lumieres(r["plafond"])
        for a in C.ACTEURS.get_all_level_actors():
            if C.ETIQUETTE in [str(e) for e in a.tags]:
                assert u.EditorLoadingAndSavingUtils.save_packages([a.get_package()], False)
        bilan[nom] = r
    else:
        bilan[nom] = importlib.import_module(nom).appliquer()
    u.log(f"COUCHE {nom} : {time.time() - t:.0f} s : {str(bilan[nom])[:1500]}")
assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
with open(os.path.join(ICI, "..", "..", "Saved", "Claude", "TM3", "couches.json"), "w", encoding="utf-8") as f:
    json.dump(bilan, f, ensure_ascii=False, indent=1, default=str)
