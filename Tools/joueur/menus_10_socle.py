# Session Joueur (TJ1), pack de menus du createur (Content/UltimateMenu, copie hors Git), correction n° 10 : LE SOCLE.
# Le pack de menus tient tout dans son instance de jeu (UMS_GameInstance : elle cree le widget maitre et sert les ecrans). Notre jeu
# tourne avec l'instance de jeu du pack du joueur (BP_GameInstance_RPG), et il n'y en a qu'une. Aucun nom commun entre les deux (verifie
# le 14/11) et celle du joueur traite elle-meme son demarrage : on la fait donc HERITER de celle des menus, sans toucher a un graphe.
#   1. UMS_GameInstance : l'erreur reseau ne renvoie plus au niveau de menu de demonstration du pack (notre jeu gere ses erreurs) ;
#      ouvrir le menu de pause ne met plus le jeu en pause (jeu en ligne : personne n'arrete la partie) ;
#   2. BP_GameInstance_RPG herite de UMS_GameInstance ;
#   3. WB_InGame (l'ecran que le pack montre « en jeu », menu ferme) : son faux affichage de demonstration (mini-carte, cadres) est retire.
# Sauvegardes avant modification : Saved/Claude/TJ1/avant/. Sans danger si rejoue. Journal : « TJ1 MENUS 10 ».
import os
import shutil

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

UMS = "/Game/UltimateMenu/Blueprints/Framework/UMS_GameInstance"
RPG = "/Game/RPG_Engine/General/Blueprints/GameInstance/BP_GameInstance_RPG"
ENJEU = "/Game/UltimateMenu/UserInterface/Examples/InGame/WB_InGame"
ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT
vert = True


def log(m):
    unreal.log_warning("TJ1 MENUS 10 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


def sauvegarder(chemin):
    racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
    source = racine + "Content" + chemin[len("/Game"):] + ".uasset"
    copie = racine + "Saved/Claude/TJ1/avant/menus/" + chemin.split("/")[-1] + ".uasset"
    if os.path.exists(source) and not os.path.exists(copie):
        os.makedirs(os.path.dirname(copie), exist_ok=True)
        shutil.copy2(source, copie)


def erreurs(bp):
    r = []
    for g in BT.list_graphs(bp):
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if ed:
            r += ["%s :: %s" % (g.get_name(), titre(x)) for x in ed.list_nodes_with_errors()]
    return r


def finir(bp, nom, change):
    global vert
    if not change:
        log(nom + " : rien a changer (deja fait)")
        return
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    e = erreurs(bp)
    log("%s : compile ; noeuds en erreur : %d %s" % (nom, len(e), e[:3]))
    if e:
        vert = False
    else:
        unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
        log(nom + " enregistre")


# ---------------------------------------------------------------- 1. l'instance de jeu des menus
sauvegarder(UMS)
ums = unreal.EditorAssetLibrary.load_asset(UMS)
coupes = 0
for g in BT.list_graphs(ums):
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    if not ed:
        continue
    for n in ed.list_all_nodes():
        t = titre(n)
        if isinstance(n, unreal.K2Node_Event) and ("NetworkError" in t or "TravelError" in t):
            for p in n.list_all_pins():
                if p.get_pin_direction() == SORTIE and str(p.get_pin_name()) == "then":
                    for c in list(p.list_connected_pins()):
                        p.break_single_pin_link(c)
                        coupes += 1
                        log("erreur reseau : %s ne mene plus a %s" % (t, titre(c.get_owning_node())))
        if isinstance(n, unreal.K2Node_CallFunction) and t.replace(" ", "").lower() in ("setgamepaused", "definirlejeuenpause", "setgamepaused/targetisgameplaystatics"):
            pause = [p for p in n.list_all_pins() if str(p.get_pin_name()) == "bPaused"]
            if pause and str(pause[0].get_pin_value()).lower() == "true":
                for p in n.list_all_pins():
                    if p.get_pin_direction() == ENTREE and str(p.get_pin_name()) == "execute":
                        for c in list(p.list_connected_pins()):
                            c.break_single_pin_link(p)
                            coupes += 1
                            log("pause : « %s » du graphe « %s » n'est plus appele" % (t, g.get_name()))
finir(ums, "UMS_GameInstance", coupes)

# ---------------------------------------------------------------- 2. l'instance de jeu du joueur herite de celle des menus
sauvegarder(RPG)
rpg = unreal.EditorAssetLibrary.load_asset(RPG)
classe_ums = ums.generated_class()
if not unreal.MathLibrary.class_is_child_of(rpg.generated_class(), classe_ums):
    unreal.BlueprintEditorLibrary.reparent_blueprint(rpg, classe_ums)
    finir(rpg, "BP_GameInstance_RPG", 1)
    herite = unreal.MathLibrary.class_is_child_of(rpg.generated_class(), classe_ums)
    log("BP_GameInstance_RPG : herite de UMS_GameInstance = %s" % herite)
    if not herite:
        vert = False
else:
    log("BP_GameInstance_RPG : herite deja de UMS_GameInstance")

# ---------------------------------------------------------------- 3. l'ecran « en jeu » du pack, vide
sauvegarder(ENJEU)
enjeu = unreal.EditorAssetLibrary.load_asset(ENJEU)
outil = unreal.get_default_object(unreal.UMGToolSet)
retires = 0
for nom in ("Overlay_19",):
    w = unreal.find_object(None, "%s.WB_InGame:WidgetTree.%s" % (ENJEU, nom))
    if w is not None and outil.call_method("RemoveWidget", (enjeu, w)):
        retires += 1
        log("WB_InGame : %s retire (faux affichage de demonstration)" % nom)
finir(enjeu, "WB_InGame", retires)
log("FINI " + ("vert" if vert else "ROUGE"))
