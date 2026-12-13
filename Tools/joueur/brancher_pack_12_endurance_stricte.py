# Session Joueur (TJ1), branchement n° 12 : endurance STRICTE (2e essai du createur, 14/11, 13/20 : « meme lorsqu'elle est vide le joueur
# peut tout de meme courir et faire ses mouvements » ; modele : ARC Raiders ; planche 2 du dessin : « vide : on ne peut plus que marcher »).
# Le branchement n° 11 refusait la course rapide, mais l'allure retombait a la « course normale » du pack (500 cm/s) : ressenti comme
# « peut encore courir ». Ici, quand notre endurance (tenue par le serveur) dit « essouffle » :
#   1. BP_RPG_Character, « GetDesiredGait » : l'allure devient la MARCHE (la condition « le joueur veut marcher » recoit
#      OU UHotPointPackJoueur::EstEpuise(ce joueur)) ;
#   2. BP_MainComponent, « AC Can Dodge » et « AC Energy Is Not Empty » : l'ecart, l'elan et les autres gestes d'effort du pack sont
#      refuses (ET UHotPointPackJoueur::PeutAgir(proprietaire)). Le saut simple reste permis (regle du createur, 14/11, 21 h). Sans danger si rejoue. Apres la compilation du projet.
import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT
resultats = []


def log(m):
    unreal.log_warning("TJ1 BRANCHEMENT 12 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


def broche(n, nom, sens):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    return None


def erreurs(bp):
    r = []
    for g in BT.list_graphs(bp):
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if ed:
            r += [titre(x) for x in ed.list_nodes_with_errors()]
    return r


def brancher(chemin, graphe, mot_deja, faire):
    bp = unreal.EditorAssetLibrary.load_asset(chemin)
    nom = chemin.split("/")[-1]
    for g in BT.list_graphs(bp):
        if g.get_name() != graphe:
            continue
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        noeuds = list(ed.list_all_nodes())
        if any(mot_deja in titre(n).replace(" ", "") for n in noeuds):
            log("%s, « %s » : deja branche" % (nom, graphe))
            resultats.append(True)
            return
        if not faire(ed, noeuds):
            log("%s, « %s » : ECHEC du raccord" % (nom, graphe))
            resultats.append(False)
            return
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        e = erreurs(bp)
        log("%s, « %s » : branche ; noeuds en erreur apres compilation : %d %s" % (nom, graphe, len(e), e[:3]))
        if not e:
            unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
        resultats.append(not e)
        return
    log("%s : graphe « %s » introuvable" % (nom, graphe))
    resultats.append(False)


def allure(ed, noeuds):
    # la branche dont la condition vient de « WantsToWalk » (le joueur veut marcher)
    for n in noeuds:
        if not isinstance(n, unreal.K2Node_IfThenElse):
            continue
        cond = broche(n, "Condition", ENTREE)
        sources = list(cond.list_connected_pins()) if cond else []
        if len(sources) == 1 and str(sources[0].get_pin_name()).startswith("WantsToWalk"):
            veut = sources[0]
            notre = ed.add_call_function_node("/Script/HotPoint.HotPointPackJoueur:EstEpuise")
            ou = ed.add_call_function_node("/Script/Engine.KismetMathLibrary:BooleanOR")
            if not notre or not ou:
                return False
            veut.break_single_pin_link(cond)
            return bool(veut.try_create_connection(broche(ou, "A", ENTREE))
                        and broche(notre, "ReturnValue", SORTIE).try_create_connection(broche(ou, "B", ENTREE))
                        and broche(ou, "ReturnValue", SORTIE).try_create_connection(cond))
    return False


def ecart(ed, noeuds):
    retour = next((n for n in noeuds if isinstance(n, unreal.K2Node_FunctionResult)), None)
    entree = broche(retour, "ReturnValue", ENTREE) if retour else None
    sources = list(entree.list_connected_pins()) if entree else []
    if len(sources) != 1:
        return False
    avant = sources[0]
    proprietaire = ed.add_call_function_node("/Script/Engine.ActorComponent:GetOwner")
    notre = ed.add_call_function_node("/Script/HotPoint.HotPointPackJoueur:PeutAgir")
    et = ed.add_call_function_node("/Script/Engine.KismetMathLibrary:BooleanAND")
    if not proprietaire or not notre or not et:
        return False
    avant.break_single_pin_link(entree)
    return bool(broche(proprietaire, "ReturnValue", SORTIE).try_create_connection(broche(notre, "Joueur", ENTREE))
                and avant.try_create_connection(broche(et, "A", ENTREE))
                and broche(notre, "ReturnValue", SORTIE).try_create_connection(broche(et, "B", ENTREE))
                and broche(et, "ReturnValue", SORTIE).try_create_connection(entree))


brancher("/Game/RPG_Engine/Character/Blueprints/BP_RPG_Character", "GetDesiredGait", "EstEpuise", allure)
brancher("/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent", "AC Can Dodge", "PeutAgir", ecart)
# Le pack demande « mon energie n'est-elle pas vide ? » avant ses gestes d'effort (elan, ecart, double saut...) : la meme question
# recoit ET UHotPointPackJoueur::PeutAgir(proprietaire) : a endurance nulle, plus aucun de ces gestes (le saut simple reste permis).
brancher("/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent", "AC Energy Is Not Empty", "PeutAgir", ecart)
def efforts(ed, noeuds):
    """Dans « Additional Check By State Type », la verification propre a chaque geste d'effort recoit ET PeutAgir(proprietaire)."""
    gestes = ("UnusualSkills.SimpleDash", "UnusualSkills.JumpDash", "UnusualSkills.DoubleJump", "UnusualSkills.StepDodge", "Movement.Parkour")
    proprietaire = ed.add_call_function_node("/Script/Engine.ActorComponent:GetOwner")
    notre = ed.add_call_function_node("/Script/HotPoint.HotPointPackJoueur:PeutAgir")
    if not proprietaire or not notre or not broche(proprietaire, "ReturnValue", SORTIE).try_create_connection(broche(notre, "Joueur", ENTREE)):
        return False
    faits = []
    for n in noeuds:
        if not isinstance(n, unreal.K2Node_FunctionResult):
            continue
        execute = broche(n, "execute", ENTREE)
        venant = [str(c.get_pin_name()) for c in execute.list_connected_pins()] if execute else []
        geste = next((g for g in gestes if any(v.endswith(g) for v in venant)), None)
        entree = broche(n, "ReturnValue", ENTREE)
        sources = list(entree.list_connected_pins()) if entree else []
        if not geste or len(sources) != 1:
            continue
        avant = sources[0]
        et = ed.add_call_function_node("/Script/Engine.KismetMathLibrary:BooleanAND")
        avant.break_single_pin_link(entree)
        if not (et and avant.try_create_connection(broche(et, "A", ENTREE)) and broche(notre, "ReturnValue", SORTIE).try_create_connection(broche(et, "B", ENTREE))
                and broche(et, "ReturnValue", SORTIE).try_create_connection(entree)):
            return False
        faits.append(geste.split(".")[-1])
    log("gestes d'effort refuses a endurance nulle : " + ", ".join(faits))
    return len(faits) >= 3


# L'elan, l'elan en l'air, le double saut, l'ecart et le franchissement ont chacun leur verification dans le pack : a endurance nulle,
# toutes repondent non (le saut simple reste permis : regle du createur, 14/11, 21 h).
brancher("/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent", "Additional Check By State Type", "PeutAgir", efforts)
log("FINI " + ("vert" if resultats and all(resultats) else "ROUGE"))
