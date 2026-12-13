# Session Joueur (TJ1), branchement n° 16 : NOTRE CHALEUR est portee par le joueur du pack RPG_Engine (15/11, demande du createur :
# « nous avons oublie le point chaud ? La barre de chaleur ? »). Regle : GAME_DESIGN.md §5 ; code : Source/HotPoint/Heat/HotPointChaleur
# (le serveur decide), Data/Chaleur.csv, Data/ChaleurActes.csv. Deux branchements, dans notre copie du pack seulement :
#   1. L ETAT DE JOUEUR. Notre chaleur vit dans notre etat de joueur (Core/HotPointEtatJoueur, replique). Le mode de jeu du pack
#      (BP_RPG_Gamemode) donne le sien : s il est un Blueprint du pack, on le fait HERITER du notre (aucun graphe touche) ; s il est
#      l etat de joueur du moteur, on inscrit le notre dans le mode de jeu du pack.
#   2. LE TIR. Chaque tir du pack diffuse ses effets a tous par le serveur (BP_MainComponent, graphe « Effects », evenements
#      « Spawn Shot Effects - ALL » quand il touche et « Spawn Shot Effects No Hit - ALL » quand il rate ; lu le 15/11 : « Make Damage
#      Linetrace » finit toujours par l un des deux). On y ajoute un appel a UHotPointPackJoueur::TirDuPack : chez le serveur seulement,
#      le tir est declare comme delit (meme regle des rafales que nos armes), ce qui fait monter la chaleur.
#      (L evenement « Replicate Play Shot Sound Effects », essaye d abord, n est appele par personne dans le pack.)
# Sauvegardes : Saved/Claude/TJ1/avant/. Sans danger si rejoue. A lancer apres la compilation du projet. Journal : « TJ1 BRANCHEMENT 16 ».
import os
import shutil

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT
MODE = "/Game/RPG_Engine/World/Blueprints/Gamemode/BP_RPG_Gamemode"
COMPOSANT = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent"
# chaque tir du pack finit par l une de ces deux diffusions a tous, lancees par le serveur (touche, ou rate)
EVENEMENTS = ["Spawn Shot Effects - ALL", "Spawn Shot Effects No Hit - ALL"]
racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
vert = True


def log(m):
    unreal.log_warning("TJ1 BRANCHEMENT 16 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


def broche(n, nom, sens):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    return None


def sauvegarder(chemin_jeu, suffixe):
    source = racine + "Content" + chemin_jeu[len("/Game"):] + ".uasset"
    copie = racine + "Saved/Claude/TJ1/avant/" + os.path.basename(source).replace(".uasset", "_avant_" + suffixe + ".uasset")
    if os.path.exists(source) and not os.path.exists(copie):
        os.makedirs(os.path.dirname(copie), exist_ok=True)
        shutil.copy2(source, copie)
        log("sauvegarde : " + copie)


def erreurs_de(bp):
    liste = []
    for g in BT.list_graphs(bp):
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if ed:
            liste += [titre(x) for x in ed.list_nodes_with_errors()]
    return liste


# ---------------------------------------------------------------------------------------------- 1. l etat de joueur
notre = unreal.load_class(None, "/Script/HotPoint.HotPointEtatJoueur")
mode = unreal.EditorAssetLibrary.load_asset(MODE)
if not notre or not mode:
    log("classe ou mode de jeu introuvable (notre etat %s, mode %s) : le projet est-il compile ?" % (bool(notre), bool(mode)))
    vert = False
else:
    defaut = unreal.get_default_object(mode.generated_class())
    etat = defaut.get_editor_property("player_state_class")
    log("etat de joueur du mode de jeu du pack : %s" % (etat.get_path_name() if etat else "aucun"))
    if etat and unreal.MathLibrary.class_is_child_of(etat, notre):
        log("l etat de joueur est deja le notre : rien a faire")
    elif etat and etat.get_path_name().startswith("/Game/"):
        chemin = etat.get_path_name().split(".")[0]
        sauvegarder(chemin, "branchement_16")
        bp = unreal.EditorAssetLibrary.load_asset(chemin)
        unreal.BlueprintEditorLibrary.reparent_blueprint(bp, notre)
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        e = erreurs_de(bp)
        log("%s herite de notre etat de joueur ; noeuds en erreur : %d %s" % (bp.get_name(), len(e), e[:3]))
        if e:
            vert = False
        else:
            unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
    else:
        sauvegarder(MODE, "branchement_16")
        defaut.set_editor_property("player_state_class", notre)
        unreal.BlueprintEditorLibrary.compile_blueprint(mode)
        relu = unreal.get_default_object(mode.generated_class()).get_editor_property("player_state_class")
        log("notre etat de joueur inscrit dans le mode de jeu du pack ; relu : %s" % (relu.get_path_name() if relu else "aucun"))
        if relu != notre:
            vert = False
        else:
            unreal.EditorAssetLibrary.save_loaded_asset(mode, False)

# ---------------------------------------------------------------------------------------------- 2. le tir
bp = unreal.EditorAssetLibrary.load_asset(COMPOSANT)
restants = list(EVENEMENTS)
modifie = False
for g in BT.list_graphs(bp) if bp else []:
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    if not ed:
        continue
    for evenement in [n for n in ed.list_all_nodes() if isinstance(n, unreal.K2Node_CustomEvent)]:
        nom = next((e for e in restants if titre(evenement).startswith(e)), None)
        if not nom:
            continue
        restants.remove(nom)
        sortie = broche(evenement, "then", SORTIE)
        suites = list(sortie.list_connected_pins()) if sortie else []
        if any("Tir Du Pack" in titre(x.get_owning_node()) or "TirDuPack" in titre(x.get_owning_node()) for x in suites):
            log("« %s » : deja branche" % nom)
            continue
        log("« %s » trouve dans le graphe « %s » ; %d suite(s) : %s" % (nom, g.get_name(), len(suites), ", ".join(titre(x.get_owning_node()) for x in suites)))
        if not modifie:
            sauvegarder(COMPOSANT, "branchement_16")
        appel = ed.add_call_function_node("/Script/HotPoint.HotPointPackJoueur:TirDuPack")
        if not appel or not sortie:
            log("noeud non cree : le projet est-il compile ?")
            vert = False
            continue
        ok = True
        for x in suites:
            sortie.break_single_pin_link(x)
        ok = ok and sortie.try_create_connection(broche(appel, "execute", ENTREE))
        for x in suites:
            ok = ok and broche(appel, "then", SORTIE).try_create_connection(x)
        if not ok:
            log("« %s » : raccord refuse" % nom)
            vert = False
        modifie = True
if restants:
    log("evenement(s) introuvable(s) dans BP_MainComponent : %s" % ", ".join(restants))
    vert = False
if modifie and vert:
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    e = erreurs_de(bp)
    log("tir branche ; noeuds en erreur apres compilation : %d %s" % (len(e), e[:3]))
    if e:
        vert = False
    else:
        unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
        log("BP_MainComponent enregistre")
log("FINI " + ("vert" if vert else "ROUGE"))
