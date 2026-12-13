# Session Joueur (TJ1), correction n° 15 du pack RPG_Engine : SES REGLAGES D'IMAGE NE S'APPLIQUENT PLUS (15/11).
# A chaque lancement, l'instance de jeu du pack (BP_GameInstance_RPG, « InitializeGameSettings ») parcourt sa liste de reglages et
# appelle « Apply Indexed Settings » pour chacun : mode de fenetre, resolution, synchro verticale, limite d'images, qualites des
# textures, des ombres, des effets, de la vegetation, de la distance d'affichage, du post-traitement, des matieres, des reflets...
# Ces valeurs sont ecrites dans les reglages d'affichage du moteur (GameUserSettings), par-dessus ce que le joueur a choisi.
# Mesure le 15/11 dans le journal d'un lancement : qualites a 3 au demarrage, puis anti-crenelage, eclairage et terrain remis au
# niveau « cinema » par le pack ; mode « plein ecran, 1920 x 1080 » ecrit dans le fichier de reglages alors que le jeu est en fenetre.
# Depuis le 15/11 les reglages d'image se choisissent dans le menu du createur (page Image, UI/HotPointMenusPack) : UNE seule source.
# La correction vide « Apply Indexed Settings » (son entree ne mene plus a rien) : le menu de reglages du pack, que notre jeu n'ouvre
# pas, n'applique donc plus rien non plus. Les autres reglages du pack (nombres : « Apply Float Settings ») ne sont pas touches.
# Sauvegarde : Saved/Claude/TJ1/avant/. Sans danger si rejouee.
import os
import shutil

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

CHEMIN = "/Game/RPG_Engine/General/Blueprints/GameInstance/BP_GameInstance_RPG"
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT


def log(m):
    unreal.log_warning("TJ1 CORRECTION 15 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
source = racine + "Content/RPG_Engine/General/Blueprints/GameInstance/BP_GameInstance_RPG.uasset"
copie = racine + "Saved/Claude/TJ1/avant/BP_GameInstance_RPG_avant_correction_15.uasset"
if os.path.exists(source) and not os.path.exists(copie):
    os.makedirs(os.path.dirname(copie), exist_ok=True)
    shutil.copy2(source, copie)
    log("sauvegarde : " + copie)

bp = unreal.EditorAssetLibrary.load_asset(CHEMIN)
vert, coupes, trouve = True, 0, False
for g in BT.list_graphs(bp):
    if g.get_name() != "Apply Indexed Settings":
        continue
    trouve = True
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    for n in ed.list_all_nodes():
        if isinstance(n, unreal.K2Node_FunctionEntry):
            for p in n.list_all_pins():
                if p.get_pin_direction() == SORTIE and str(p.get_pin_name()) == "then":
                    for c in list(p.list_connected_pins()):
                        p.break_single_pin_link(c)
                        coupes += 1
                        log("debranche : entree de « Apply Indexed Settings » -> %s" % titre(c.get_owning_node()))
if not trouve:
    vert = False
    log("graphe « Apply Indexed Settings » introuvable")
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
        log("BP_GameInstance_RPG enregistre")
else:
    log("rien a changer (deja debranche)")
log("FINI " + ("vert" if vert else "ROUGE"))
