# Session Joueur (TJ1), branchement n° 19 (15/11) : LE SERVEUR DECIDE DES DEGATS DES TIRS du joueur du pack RPG_Engine.
# Decision du 14/11 (fiche TJ1, « qui decide des tirs ») : le client annonce, le serveur verifie et decide. Dans le pack, c'etait le
# joueur qui tracait sa balle, calculait ses degats et les envoyait au serveur (« Apply Damage Shot - Server (Damage, Hit, Critical) »).
# Trois gestes, dans notre copie du composant principal du pack (BP_MainComponent) seulement :
#   1. « Make Damage Linetrace » (le trace de chaque balle, chez le joueur qui tire) : juste avant le trace, un appel a
#      UHotPointPackJoueur::AnnoncerTirDuPack(depart, fin) : le depart et la fin du trace du pack sont annonces a NOTRE serveur
#      (Source/HotPoint/Player/HotPointJoueurPack : UHotPointTirPack, qui verifie, retrace et applique les degats de Data/Armes.csv).
#      Le trace du pack continue : il ne sert plus qu'a ce que le joueur VOIT (trait, impact, sang).
#   2. « Apply Damage Shot Solver » : le pack n'envoie plus ses degats (les deux sorties de son « Switch Has Authority » sont
#      debranchees : « Apply Damage Shot - Server » chez un client, « Apply Damage Shot » chez l'hote).
#   3. Graphe « Damage » : les deux portes par lesquelles un joueur pouvait dicter des degats au serveur ne menent plus a rien
#      (« Apply Damage Shot - Server » et « Apply Damage Shot For Group - Server » : balles explosives et electriques du pack,
#      qui ne sont pas dans notre jeu et ne blessent donc plus).
# Sauvegarde : Saved/Claude/TJ1/avant/. Sans danger si rejoue. A lancer apres la compilation du projet. Journal : « TJ1 BRANCHEMENT 19 ».
import os
import shutil

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT
COMPOSANT = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent"
PORTES = ["Apply Damage Shot - Server", "Apply Damage Shot For Group - Server"]
racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
vert = True
modifie = False


def log(m):
    unreal.log_warning("TJ1 BRANCHEMENT 19 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


def broche(n, nom, sens):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    return None


def sauvegarder():
    source = racine + "Content" + COMPOSANT[len("/Game"):] + ".uasset"
    copie = racine + "Saved/Claude/TJ1/avant/BP_MainComponent_avant_branchement_19.uasset"
    if os.path.exists(source) and not os.path.exists(copie):
        os.makedirs(os.path.dirname(copie), exist_ok=True)
        shutil.copy2(source, copie)
        log("sauvegarde : " + copie)


def couper(sortie, quoi):
    """Debranche tout ce qui suit cette sortie d'execution. Rend le nombre de liens coupes."""
    global modifie
    suites = list(sortie.list_connected_pins()) if sortie else []
    for x in suites:
        if not modifie:
            sauvegarder()
        sortie.break_single_pin_link(x)
        modifie = True
    log("%s : %s" % (quoi, ("%d lien(s) coupe(s) vers %s" % (len(suites), ", ".join(titre(x.get_owning_node()) for x in suites))) if suites else "deja coupe"))
    return len(suites)


bp = unreal.EditorAssetLibrary.load_asset(COMPOSANT)
graphes = {g.get_name(): g for g in BT.list_graphs(bp)} if bp else {}
if not unreal.load_class(None, "/Script/HotPoint.HotPointTirPack"):
    log("notre classe UHotPointTirPack est introuvable : le projet est-il compile ?")
    vert = False

# ---------------------------------------------------------------------------------------------- 1. l'annonce du tir
g = graphes.get("Make Damage Linetrace")
ed = unreal.BlueprintGraphEditor.get_graph_editor(g) if (g and vert) else None
traces = [n for n in ed.list_all_nodes() if titre(n) == "Multi Line Trace By Channel"] if ed else []
if len(traces) != 1:
    log("« Make Damage Linetrace » : %d trace(s) de balle trouve(s), 1 attendu : rien n'est branche" % len(traces))
    vert = False
else:
    trace = traces[0]
    entree = broche(trace, "execute", ENTREE)
    avant = list(entree.list_connected_pins())
    if any("Annoncer Tir Du Pack" in titre(x.get_owning_node()) or "AnnoncerTirDuPack" in titre(x.get_owning_node()) for x in avant):
        log("annonce du tir : deja branchee")
    else:
        depart = list(broche(trace, "Start", ENTREE).list_connected_pins())
        fin = list(broche(trace, "End", ENTREE).list_connected_pins())
        log("trace de balle trouve ; avant lui : %s ; depart : %s ; fin : %s" % (
            ", ".join(titre(x.get_owning_node()) for x in avant), ", ".join(titre(x.get_owning_node()) for x in depart), ", ".join(titre(x.get_owning_node()) for x in fin)))
        if len(avant) < 1 or len(depart) != 1 or len(fin) != 1:
            log("raccords inattendus : rien n'est branche")
            vert = False
        else:
            sauvegarder()
            appel = ed.add_call_function_node("/Script/HotPoint.HotPointPackJoueur:AnnoncerTirDuPack")
            ok = appel is not None
            if ok:
                for x in avant:
                    x.break_single_pin_link(entree)
                    ok = ok and x.try_create_connection(broche(appel, "execute", ENTREE))
                ok = ok and broche(appel, "then", SORTIE).try_create_connection(entree)
                ok = ok and depart[0].try_create_connection(broche(appel, "Depart", ENTREE))
                ok = ok and fin[0].try_create_connection(broche(appel, "Fin", ENTREE))
            modifie = True
            if not ok:
                log("annonce du tir : raccord refuse")
                vert = False
            else:
                log("annonce du tir branchee juste avant le trace de balle")

# ---------------------------------------------------------------------------------------------- 2. le pack n'envoie plus ses degats
g = graphes.get("Apply Damage Shot Solver")
ed = unreal.BlueprintGraphEditor.get_graph_editor(g) if (g and vert) else None
trouve = False
for n in (ed.list_all_nodes() if ed else []):
    if titre(n) != "Switch Has Authority":
        continue
    trouve = True
    couper(broche(n, "Remote", SORTIE), "« Apply Damage Shot Solver », chez un client")
    couper(broche(n, "Authority", SORTIE), "« Apply Damage Shot Solver », chez l'hote")
if vert and not trouve:
    log("« Apply Damage Shot Solver » : aiguillage introuvable")
    vert = False

# ---------------------------------------------------------------------------------------------- 3. les portes du serveur
restantes = list(PORTES)
for g in (graphes.values() if vert else []):
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    if not ed:
        continue
    for evenement in [n for n in ed.list_all_nodes() if isinstance(n, unreal.K2Node_CustomEvent)]:
        nom = next((p for p in restantes if titre(evenement) == p or titre(evenement).startswith(p + " /")), None)
        if nom:
            restantes.remove(nom)
            couper(broche(evenement, "then", SORTIE), "porte du serveur « %s » (graphe « %s »)" % (nom, g.get_name()))
if vert and restantes:
    log("porte(s) introuvable(s) : %s" % ", ".join(restantes))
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
    log("ROUGE : rien n'est enregistre (le Blueprint en memoire est abandonne)")
log("FINI " + ("vert" if vert else "ROUGE"))
