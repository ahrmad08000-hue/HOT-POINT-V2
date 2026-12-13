# Session Joueur (TJ1), defaut n° 6 : la mini-carte du pack ne suit pas le joueur dans une carte qui n'a pas ses « bornes ».
# Constat (capture du 14/11, 17 h 28) : dans notre ville la mini-carte reste figee sur le milieu de l'image, le joueur a beau marcher.
# Cause lue dans WB_Minimap, fonction « Initialization » : le minuteur qui met la mini-carte a jour (« Update Minimap ») n'est lance
# que DANS la boucle qui parcourt les acteurs BP_MapBoundary du niveau, apres avoir trouve la borne de la mini-carte. Un niveau sans
# cet acteur (toute carte qui n'est pas celle du pack) ne lance donc jamais le minuteur. Meme famille que le defaut n° 3.
# Correction : la sortie « Completed » de la boucle (raccordee a rien) rejoint le reglage du zoom, qui lance ensuite le minuteur.
# Sur la carte du pack rien ne change (le minuteur est simplement pose une deuxieme fois, sur le meme evenement).
# Sans danger si rejoue.
import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT


def log(m):
    unreal.log_warning("TJ1 CORRECTION 6 : " + m)


def broche(n, nom, sens):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    return None


wbp = unreal.EditorAssetLibrary.load_asset("/Game/RPG_Engine/UI/Widgets/Panels/InGame/Minimap/WB_Minimap")
vert = False
for g in BT.list_graphs(wbp):
    if g.get_name() != "Initialization":
        continue
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    boucle = zoom = None
    for n in ed.list_all_nodes():
        if isinstance(n, unreal.K2Node_MacroInstance) and broche(n, "Completed", SORTIE) and broche(n, "LoopBody", SORTIE):
            boucle = n
        p = broche(n, "ParameterName", ENTREE)
        if p and str(p.get_pin_value()) == "Zoom":
            zoom = n
    if not boucle or not zoom:
        log("noeuds introuvables (boucle %s, reglage du zoom %s)" % (bool(boucle), bool(zoom)))
        break
    fin = broche(boucle, "Completed", SORTIE)
    deja = [c.get_owning_node().get_name() for c in fin.list_connected_pins()]
    if deja:
        log("« Completed » deja raccordee a %s : rien a faire" % deja)
        vert = True
        break
    if not fin.try_create_connection(broche(zoom, "execute", ENTREE)):
        log("raccord refuse")
        break
    unreal.BlueprintEditorLibrary.compile_blueprint(wbp)
    erreurs = []
    for g2 in BT.list_graphs(wbp):
        ed2 = unreal.BlueprintGraphEditor.get_graph_editor(g2)
        if ed2:
            erreurs += [x.get_name() for x in ed2.list_nodes_with_errors()]
    log("raccord fait ; noeuds en erreur apres compilation : %d" % len(erreurs))
    if not erreurs:
        unreal.EditorAssetLibrary.save_loaded_asset(wbp, False)
        log("WB_Minimap enregistre")
        vert = True
    break
log("FINI " + ("vert" if vert else "ROUGE"))
