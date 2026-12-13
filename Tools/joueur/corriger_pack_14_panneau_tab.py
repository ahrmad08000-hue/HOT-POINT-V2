# Session Joueur (TJ1), correction n° 14 : la touche TAB n'ouvre plus le panneau de developpement du pack (14/11, 3e essai).
# Dans BP_RPG_PlayerController, graphe « Inputs », un noeud de touche « Tab » ouvrait WB_RPGEngineWidget : un panneau en anglais
# (« Helpful Buttons (PIE Only) », liste des touches du pack, teleportations rapides) qui n'a pas sa place dans le jeu du createur.
# La correction debranche la sortie « Pressed » de ce noeud (le noeud et le panneau restent dans le pack, rien n'est supprime).
# Sauvegarde du Blueprint avant modification : Saved/Claude/TJ1/avant/. Sans danger si rejouee.
import os
import shutil

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

CHEMIN = "/Game/RPG_Engine/Character/Blueprints/Controllers/BP_RPG_PlayerController"
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT


def log(m):
    unreal.log_warning("TJ1 CORRECTION 14 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
source = racine + "Content/RPG_Engine/Character/Blueprints/Controllers/BP_RPG_PlayerController.uasset"
copie = racine + "Saved/Claude/TJ1/avant/BP_RPG_PlayerController.uasset"
if os.path.exists(source) and not os.path.exists(copie):
    os.makedirs(os.path.dirname(copie), exist_ok=True)
    shutil.copy2(source, copie)
    log("sauvegarde : " + copie)

bp = unreal.EditorAssetLibrary.load_asset(CHEMIN)
vert, coupes, trouves = True, 0, 0
for g in BT.list_graphs(bp):
    if g.get_name() != "Inputs":
        continue
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    for n in ed.list_all_nodes():
        if not isinstance(n, unreal.K2Node_InputKey) or titre(n).strip() != "Tab":
            continue
        trouves += 1
        for p in n.list_all_pins():
            if p.get_pin_direction() != SORTIE:
                continue
            for c in list(p.list_connected_pins()):
                p.break_single_pin_link(c)
                coupes += 1
                log("debranche : Tab.%s -> %s.%s" % (p.get_pin_name(), titre(c.get_owning_node()), c.get_pin_name()))
if not trouves:
    vert = False
    log("noeud de touche « Tab » introuvable dans le graphe « Inputs »")
elif coupes:
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    mauvais = []
    for g in BT.list_graphs(bp):
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if ed:
            mauvais += [titre(x) for x in ed.list_nodes_with_errors()]
    log("compile ; noeuds en erreur : %d %s" % (len(mauvais), mauvais[:3]))
    if mauvais:
        vert = False
    else:
        unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
        log("BP_RPG_PlayerController enregistre")
else:
    log("rien a changer (deja debranche)")
log("FINI " + ("vert" if vert else "ROUGE"))
