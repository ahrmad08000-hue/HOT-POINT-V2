# Session Joueur (TJ1), correction n° 21 (15/11, demande du chef) : LE COMPTEUR DE BALLES DU PACK SE DEREGLAIT SOUS RETARD RESEAU.
# Constat (essai serveur dedie + 2 clients, 100 ms simules dans chaque sens, 280 ms mesures) : le joueur tirait 58 fois avant de
# recharger au lieu de 30. Cause, lue dans BP_MainComponent (graphe « Inventory ») : a chaque balle le joueur envoie TOUTE sa liste
# d'armes au serveur (« ReplicateWeapons - Server ») ; le serveur la diffuse a tout le monde, auteur compris (« ReplicateWeapons- ALL »,
# qui ecrit la liste). Avec plus de 110 ms de retard aller-retour (une balle toutes les 111 ms), la copie qui revient est plus
# vieille que le compteur du joueur et l'ecrase : des balles lui sont « rendues ».
# Et la liste d'armes (variable « Weapons ») est AUSSI une variable repliquee : le moteur renvoie donc de lui-meme la copie du serveur
# au joueur (constate le 15/11 : couper le seul message ne changeait rien, le compteur remontait toujours : 29 28 29 28 27 26 27...).
# Correction la plus petite, en deux parties :
#   A. la variable « Weapons » n'est plus repliquee A SON PROPRIETAIRE (condition « sauf le proprietaire » : le serveur l'envoie toujours
#      aux autres joueurs). Notre commande d'editeur HotPoint.Atelier.ConditionReplication regle cette condition.
#   B. le joueur n'applique plus l'echo de son propre envoi (il a deja plus recent). Deux appels a notre code :
#   1. « ReplicateWeapons Solver », branche « Remote » (le joueur, pas le serveur) : avant l'envoi au serveur,
#      UHotPointPackJoueur::EchoArmesEnvoye (le joueur note qu'il attend un echo) ;
#   2. « ReplicateWeapons- ALL » : avant d'ecrire la liste, UHotPointPackJoueur::EchoArmesRecu, a deux sorties : « Appliquer » (comme
#      avant : chez le serveur, chez les autres joueurs, et chez l'auteur pour une liste qui vient du serveur lui-meme) et
#      « Ignorer » (chez l'auteur, tant qu'il attend un echo).
# Sauvegarde : Saved/Claude/TJ1/avant/. Sans danger si rejoue. A lancer apres la compilation du projet. Journal : « TJ1 CORRECTION 21 ».
import os
import shutil

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT
COMPOSANT = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent"
racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
vert = True
modifie = False


def log(m):
    unreal.log_warning("TJ1 CORRECTION 21 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


def broche(n, nom, sens):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    return None


def sauvegarder():
    source = racine + "Content" + COMPOSANT[len("/Game"):] + ".uasset"
    copie = racine + "Saved/Claude/TJ1/avant/BP_MainComponent_avant_correction_21.uasset"
    if os.path.exists(source) and not os.path.exists(copie):
        os.makedirs(os.path.dirname(copie), exist_ok=True)
        shutil.copy2(source, copie)
        log("sauvegarde : " + copie)


def inserer(ed, sortie, fonction, sortie_du_noeud, quoi):
    """Insere un appel a notre fonction entre `sortie` (une sortie d'execution) et ce qui la suivait."""
    global vert, modifie
    suites = list(sortie.list_connected_pins()) if sortie else []
    if any(fonction in titre(x.get_owning_node()).replace(" ", "") for x in suites):
        log("%s : deja branche" % quoi)
        return
    if not suites:
        log("%s : rien ne suit cette sortie, rien n'est branche" % quoi)
        vert = False
        return
    if not modifie:
        sauvegarder()
    appel = ed.add_call_function_node("/Script/HotPoint.HotPointPackJoueur:" + fonction)
    ok = appel is not None and broche(appel, sortie_du_noeud, SORTIE) is not None
    if ok:
        for x in suites:
            sortie.break_single_pin_link(x)
        ok = sortie.try_create_connection(broche(appel, "execute", ENTREE))
        for x in suites:
            ok = ok and broche(appel, sortie_du_noeud, SORTIE).try_create_connection(x)
    modifie = True
    if not ok:
        log("%s : raccord refuse (sorties du noeud : %s)" % (quoi, [str(p.get_pin_name()) for p in appel.list_all_pins()] if appel else "noeud non cree"))
        vert = False
    else:
        log("%s : branche (avant : %s)" % (quoi, ", ".join(titre(x.get_owning_node()) for x in suites)))


bp = unreal.EditorAssetLibrary.load_asset(COMPOSANT)
if not unreal.load_class(None, "/Script/HotPoint.HotPointTirPack") or not bp:
    log("Blueprint ou code du projet introuvable : le projet est-il compile ?")
    vert = False
# ---- A. la variable n'est plus repliquee a son proprietaire
if vert:
    unreal.SystemLibrary.execute_console_command(None, "HotPoint.Atelier.ConditionReplication %s.%s Weapons COND_SkipOwner" % (COMPOSANT, COMPOSANT.rsplit("/", 1)[1]))
    modifie = True      # le Blueprint est recompile et enregistre plus bas (sans effet s'il etait deja regle)
    sauvegarder()
# ---- B. l'echo du message
faits = set()
for g in (BT.list_graphs(bp) if vert else []):
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    if not ed:
        continue
    for n in ed.list_all_nodes():
        # 1. l'envoi : l'appel « ReplicateWeapons - Server » qui suit la sortie « Remote » d'un « Switch Has Authority »
        if titre(n) == "Switch Has Authority":
            remote = broche(n, "Remote", SORTIE)
            suites = list(remote.list_connected_pins()) if remote else []
            noms = [titre(x.get_owning_node()).replace(" ", "") for x in suites]
            if any(nom in ("ReplicateWeapons-Server", "EchoArmesEnvoye") for nom in noms):
                if "EchoArmesEnvoye" in noms:
                    log("envoi de la liste d'armes (graphe « %s ») : deja branche" % g.get_name())
                else:
                    inserer(ed, remote, "EchoArmesEnvoye", "then", "envoi de la liste d'armes (graphe « %s »)" % g.get_name())
                faits.add("envoi")
        # 2. la reception : l'evenement « ReplicateWeapons- ALL »
        if isinstance(n, unreal.K2Node_CustomEvent) and titre(n).startswith("ReplicateWeapons- ALL"):
            inserer(ed, broche(n, "then", SORTIE), "EchoArmesRecu", "Appliquer", "reception de la liste d'armes (graphe « %s »)" % g.get_name())
            faits.add("reception")
if vert and faits != {"envoi", "reception"}:
    log("points de branchement trouves : %s ; il en faut deux (envoi, reception)" % sorted(faits))
    vert = False
if modifie and vert:
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    erreurs = []
    for g in BT.list_graphs(bp):
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if ed:
            erreurs += [titre(x) for x in ed.list_nodes_with_errors()]
    log("noeuds en erreur apres compilation : %d %s" % (len(erreurs), erreurs[:3]))
    if erreurs:
        vert = False
    elif not unreal.EditorAssetLibrary.save_loaded_asset(bp, False):
        log("ENREGISTREMENT REFUSE (fichier tenu par un jeu ouvert ?)")
        vert = False
    else:
        log("BP_MainComponent enregistre")
elif modifie:
    log("ROUGE : rien n'est enregistre")
log("FINI " + ("vert" if vert else "ROUGE"))
