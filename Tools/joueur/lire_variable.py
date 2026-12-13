# TJ1 (15/11) : lit, sans rien modifier, comment une variable du composant principal du pack est repliquee et qui l'ecrit.
#   .\Tools\joueur\lancer_script.ps1 -Nom lire_variable -Motif "TJ1 VARIABLE"      (variable : Saved/Claude/TJ1/lire_variable.txt, defaut « Weapons »)
import os

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
f = racine + "Saved/Claude/TJ1/lire_variable.txt"
NOM = open(f, encoding="utf-8").read().strip() if os.path.exists(f) else "Weapons"
bp = unreal.EditorAssetLibrary.load_asset("/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent")
try:
    unreal.log_warning("TJ1 VARIABLE : %s : replication %s" % (NOM, BT.get_variable_replication(bp, NOM)))
except Exception as e:
    unreal.log_warning("TJ1 VARIABLE : replication illisible : %s" % str(e)[:150])
n = 0
for g in BT.list_graphs(bp):
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    if not ed:
        continue
    for x in ed.list_all_nodes():
        if isinstance(x, unreal.K2Node_VariableSet) and str(x.get_node_title()).replace(chr(10), " ").strip() in ("Set " + NOM, "Définir " + NOM):
            avant = []
            for p in x.list_all_pins():
                if str(p.get_pin_name()) == "execute":
                    avant = [str(c.get_owning_node().get_node_title()).replace(chr(10), " ") for c in p.list_connected_pins()]
            n += 1
            unreal.log_warning("TJ1 VARIABLE : ecrite dans « %s » apres : %s" % (g.get_name(), ", ".join(avant)[:150]))
unreal.log_warning("TJ1 VARIABLE : %d ecriture(s) de %s ; FINI" % (n, NOM))
