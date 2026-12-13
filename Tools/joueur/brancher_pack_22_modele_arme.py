# Session Joueur (TJ1), branchement n° 22 (16/11) : LE TIR DU PACK PASSE PAR LE MODELE D'ARME (atelier B, Source/HotPoint/ModeleArme).
# Avant : dans « Make Damage Linetrace », le pack tracait sa balle vers « EndLocation_temp », ecartee par un hasard sans graine
# (« CalculateAccuracy » x 10), et notre noeud AnnoncerTirDuPack (branchement n° 19) annoncait cette direction au serveur.
# Apres, dans notre copie du composant principal du pack (BP_MainComponent) seulement :
#   - notre noeud devient UHotPointPackJoueur::TirerDuPack(Depart, Fin) -> FinCorrigee, au meme endroit (juste avant le trace) :
#     chez le joueur qui tire, le modele d'arme tire avec la graine commune, envoie le tir au serveur et rend la fin du trace dans
#     SA direction ; interrupteur HotPoint.JoueurPack.TirModele a 0 (ou modele absent) : l'ancienne annonce, FinCorrigee = Fin ;
#   - un « Set EndLocation_temp » <- FinCorrigee juste apres (le trait « rien touche » et l'explosion relisent cette variable) ;
#   - la broche « End » du trace est reliee a FinCorrigee.
# « CalculateAccuracy » n'est pas touche : son resultat est remplace, pas additionne. L'ancien noeud reste dans le graphe, debranche.
# Sauvegarde : Saved/Claude/TJ1/avant/. Sans danger si rejoue. A lancer apres la compilation du projet (la fonction doit exister).
# Journal : « TJ1 BRANCHEMENT 22 ».
import os
import shutil

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT
COMPOSANT = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent"
VARIABLE = "EndLocation_temp"
racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
vert = True
modifie = False


def log(m):
    unreal.log_warning("TJ1 BRANCHEMENT 22 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


def broche(n, nom, sens):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    return None


def est(n, *noms):
    t = titre(n).replace(" ", "").lower()
    return any(t == x.replace(" ", "").lower() for x in noms)


def sauvegarder():
    source = racine + "Content" + COMPOSANT[len("/Game"):] + ".uasset"
    copie = racine + "Saved/Claude/TJ1/avant/BP_MainComponent_avant_branchement_22.uasset"
    if os.path.exists(source) and not os.path.exists(copie):
        os.makedirs(os.path.dirname(copie), exist_ok=True)
        shutil.copy2(source, copie)
        log("sauvegarde : " + copie)


bp = unreal.EditorAssetLibrary.load_asset(COMPOSANT)
graphes = {g.get_name(): g for g in BT.list_graphs(bp)} if bp else {}
classe = unreal.load_class(None, "/Script/HotPoint.HotPointPackJoueur")
if not classe or not hasattr(unreal.HotPointPackJoueur, "tirer_du_pack"):
    log("notre fonction UHotPointPackJoueur::TirerDuPack est introuvable : le projet est-il compile ?")
    vert = False

g = graphes.get("Make Damage Linetrace")
ed = unreal.BlueprintGraphEditor.get_graph_editor(g) if (g and vert) else None
noeuds = list(ed.list_all_nodes()) if ed else []
traces = [n for n in noeuds if titre(n) == "Multi Line Trace By Channel"]
nouveaux = [n for n in noeuds if est(n, "Tirer Du Pack", "TirerDuPack")]
anciens = [n for n in noeuds if est(n, "Annoncer Tir Du Pack", "AnnoncerTirDuPack")]
if not ed:
    log("graphe « Make Damage Linetrace » introuvable")
    vert = False
elif len(traces) != 1:
    log("« Make Damage Linetrace » : %d trace(s) de balle trouve(s), 1 attendu : rien n'est branche" % len(traces))
    vert = False
elif nouveaux:
    # deja fait : on verifie seulement que le trace lit bien la fin corrigee
    fin = list(broche(traces[0], "End", ENTREE).list_connected_pins())
    ok = len(fin) == 1 and fin[0].get_owning_node() == nouveaux[0] and str(fin[0].get_pin_name()) == "FinCorrigee"
    log("deja branche ; la broche End du trace vient de : %s.%s : %s" % (titre(fin[0].get_owning_node()) if fin else "rien", fin[0].get_pin_name() if fin else "", "bon" if ok else "INATTENDU"))
    vert = vert and ok
else:
    trace = traces[0]
    entree = broche(trace, "execute", ENTREE)
    avant = list(entree.list_connected_pins())
    ancien = next((x.get_owning_node() for x in avant if x.get_owning_node() in anciens), None)
    if ancien is None or len(avant) != 1:
        log("avant le trace : %s ; notre annonce du branchement n° 19 n'y est pas seule : rien n'est branche (rejouer le n° 19 d'abord)" % ", ".join(titre(x.get_owning_node()) for x in avant))
        vert = False
    else:
        amont = list(broche(ancien, "execute", ENTREE).list_connected_pins())
        depart = list(broche(ancien, "Depart", ENTREE).list_connected_pins())
        fin = list(broche(ancien, "Fin", ENTREE).list_connected_pins())
        fin_trace = list(broche(trace, "End", ENTREE).list_connected_pins())
        locales = [str(x) for x in ed.list_local_variable_names()]
        log("trace trouve ; avant notre annonce : %s ; depart : %s ; fin : %s ; End du trace : %s ; « %s » est une variable %s" % (
            ", ".join(titre(x.get_owning_node()) for x in amont), ", ".join(titre(x.get_owning_node()) for x in depart), ", ".join(titre(x.get_owning_node()) for x in fin),
            ", ".join(titre(x.get_owning_node()) for x in fin_trace), VARIABLE, "LOCALE de la fonction" if VARIABLE in locales else "du composant (ou introuvable parmi les locales)"))
        if len(amont) < 1 or len(depart) != 1 or len(fin) != 1 or len(fin_trace) != 1:
            log("raccords inattendus : rien n'est branche")
            vert = False
        else:
            sauvegarder()
            appel = ed.add_call_function_node("/Script/HotPoint.HotPointPackJoueur:TirerDuPack")
            pose = ed.add_set_local_variable_node(VARIABLE) if VARIABLE in locales else ed.add_set_member_variable_node(VARIABLE)
            modifie = True
            ok = appel is not None and pose is not None
            corrigee = broche(appel, "FinCorrigee", SORTIE) if ok else None
            valeur = broche(pose, VARIABLE, ENTREE) if ok else None
            if not (corrigee and valeur):
                log("noeud refuse : appel %s, sortie FinCorrigee %s, « Set %s » %s, sa broche de valeur %s" % (appel is not None, corrigee is not None, VARIABLE, pose is not None, valeur is not None))
                ok = False
            if ok:
                # l'execution : amont -> TirerDuPack -> Set EndLocation_temp -> trace ; l'ancienne annonce est debranchee
                for x in amont:
                    x.break_single_pin_link(broche(ancien, "execute", ENTREE))
                    ok = ok and x.try_create_connection(broche(appel, "execute", ENTREE))
                broche(ancien, "then", SORTIE).break_single_pin_link(entree)
                ok = ok and broche(appel, "then", SORTIE).try_create_connection(broche(pose, "execute", ENTREE))
                ok = ok and broche(pose, "then", SORTIE).try_create_connection(entree)
                # les valeurs : memes depart et fin que l'ancienne annonce ; la fin corrigee va dans la variable ET dans le trace
                ok = ok and depart[0].try_create_connection(broche(appel, "Depart", ENTREE))
                ok = ok and fin[0].try_create_connection(broche(appel, "Fin", ENTREE))
                ok = ok and corrigee.try_create_connection(valeur)
                fin_trace[0].break_single_pin_link(broche(trace, "End", ENTREE))
                ok = ok and corrigee.try_create_connection(broche(trace, "End", ENTREE))
                # l'ancienne annonce ne lit plus rien (elle reste dans le graphe, sans fil)
                depart[0].break_single_pin_link(broche(ancien, "Depart", ENTREE))
                fin[0].break_single_pin_link(broche(ancien, "Fin", ENTREE))
            if not ok:
                log("raccord refuse")
                vert = False
            else:
                log("tir par le modele branche : amont -> TirerDuPack -> Set %s -> trace (End <- FinCorrigee)" % VARIABLE)

if modifie and vert:
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    erreurs = []
    for gg in BT.list_graphs(bp):
        e2 = unreal.BlueprintGraphEditor.get_graph_editor(gg)
        if e2:
            erreurs += [titre(x) for x in e2.list_nodes_with_errors()]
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
