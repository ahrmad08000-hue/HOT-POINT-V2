# Session Joueur (TJ1), branchement n° 11 : la course du joueur du pack obeit a NOTRE endurance (regle de jeu, GAME_DESIGN.md §18,
# Data/Arrestation.csv : reserve 50 ; courir -2/s ; vide : on ne peut plus que marcher ; la course revient a 4).
# L'endurance est tenue par le serveur (Source/HotPoint/Player/HotPointJoueurPack : UHotPointEnduranceJoueur). Ici on branche la seule
# question que le pack pose avant de laisser courir : BP_RPG_Character, fonction « CanSprint » :
#     avant : resultat = (le joueur veut courir) ET (il va a peu pres droit devant)
#     apres : resultat = (avant) ET UHotPointPackJoueur::PeutCourir(ce joueur)
# L'energie du pack lui-meme n'est pas touchee (elle ne baisse pas en courant : releve du 14/11).
# Sans danger si rejoue. A lancer apres la compilation du projet (le noeud appelle notre code).
import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT


def log(m):
    unreal.log_warning("TJ1 BRANCHEMENT 11 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


def broche(n, nom, sens):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    return None


bp = unreal.EditorAssetLibrary.load_asset("/Game/RPG_Engine/Character/Blueprints/BP_RPG_Character")
vert = False
for g in BT.list_graphs(bp):
    if g.get_name() != "CanSprint":
        continue
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    noeuds = list(ed.list_all_nodes())
    if any("Peut Courir" in titre(n) or "PeutCourir" in titre(n) for n in noeuds):
        log("deja branche : rien a faire")
        vert = True
        break
    retour = next((n for n in noeuds if isinstance(n, unreal.K2Node_FunctionResult)), None)
    entree = broche(retour, "ReturnValue", ENTREE) if retour else None
    sources = list(entree.list_connected_pins()) if entree else []
    if len(sources) != 1:
        log("retour de CanSprint inattendu (%d sources)" % len(sources))
        break
    avant = sources[0]
    notre = ed.add_call_function_node("/Script/HotPoint.HotPointPackJoueur:PeutCourir")
    et = ed.add_call_function_node("/Script/Engine.KismetMathLibrary:BooleanAND")
    if not notre or not et:
        log("noeuds non crees (notre fonction %s, ET %s) : le projet est-il compile ?" % (bool(notre), bool(et)))
        break
    log("broches de notre noeud : " + ", ".join(str(p.get_pin_name()) for p in notre.list_all_pins()))
    avant.break_single_pin_link(entree)
    ok = (avant.try_create_connection(broche(et, "A", ENTREE))
          and broche(notre, "ReturnValue", SORTIE).try_create_connection(broche(et, "B", ENTREE))
          and broche(et, "ReturnValue", SORTIE).try_create_connection(entree))
    if not ok:
        log("raccord refuse")
        break
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    erreurs = []
    for g2 in BT.list_graphs(bp):
        ed2 = unreal.BlueprintGraphEditor.get_graph_editor(g2)
        if ed2:
            erreurs += [titre(x) for x in ed2.list_nodes_with_errors()]
    log("branche ; noeuds en erreur apres compilation : %d %s" % (len(erreurs), erreurs[:3]))
    if not erreurs:
        unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
        log("BP_RPG_Character enregistre")
        vert = True
    break
log("FINI " + ("vert" if vert else "ROUGE"))
