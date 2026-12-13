# TJ1 (14/11) : correction n° 1 du pack RPG_Engine : ses 4 Blueprints qui ne compilent plus en 5.8.4 (BP_MainComponent, BP_Face_Mutable,
# BP_RPG_Character, BP_RPG_AI). Dans NOTRE copie (Content/RPG_Engine, hors Git) ; l'original du createur n'est pas touche.
# Ce qui a change dans le moteur entre 5.5 et 5.8 (verifie dans les en-tetes 5.8) :
#   - Mutable, CustomizableSkeletalComponent.h : la propriete CustomizableObjectInstance n'est plus lisible ni inscriptible en Blueprint
#     -> fonctions GetCustomizableObjectInstance() et SetCustomizableObjectInstance() ;
#   - Mutable, CustomizableObject.h : FindParameter(nom), GetParameterType(indice) et GetIntParameterAvailableOption(indice, k) n'existent plus
#     -> GetParameterTypeByName(nom), GetParameterName(indice), GetEnumParameterValue(nom, k) ; les Get...ParameterDefaultValue ont une broche
#     « ParameterName » a la place de « InParameterName » ;
#   - ContextualAnimSceneActorComponent n'est plus un composant de scene (UActorComponent) : « Get World Transform » dessus ne compile plus
#     -> la position de l'acteur (GetTransform) ; ne sert qu'a monter dans les vehicules du pack ;
#   - deux noeuds « vector + vector » a broches eclatees ont perdu leur fonction au chargement -> refaits en additions de nombres et Make Vector.
# Sans ecran. Journal : « TJ1 CORR ». Enregistre un Blueprint seulement s'il n'a plus aucun noeud en erreur.
import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

R = "/Game/RPG_Engine/"
BPS = [R + "Character/Blueprints/Components/BP_MainComponent", R + "Mutable/Blueprints/Face/BP_Face_Mutable",
       R + "Character/Blueprints/BP_RPG_Character", R + "AI/Blueprints/Character/BP_RPG_AI"]
ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT
CSC = "/Script/CustomizableObject.CustomizableSkeletalComponent:"
CO = "/Script/CustomizableObject.CustomizableObject:"
MATH = "/Script/Engine.KismetMathLibrary:"
bilan = {}


def log(t):
    unreal.log_warning("TJ1 CORR : " + t)


def titre(n):
    return str(n.get_node_title()).replace("\n", " / ")


def broche(n, nom, sens, obligatoire=True):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    if obligatoire:
        raise RuntimeError("broche %s absente de %s (%s)" % (nom, n.get_name(), titre(n)))
    return None


def sources(n, nom):
    p = broche(n, nom, ENTREE, False)
    return list(p.list_connected_pins()) if p else []


def relier(sortie, entree):
    if not sortie.try_create_connection(entree):
        raise RuntimeError("raccord impossible : %s.%s -> %s.%s" % (sortie.get_owning_node().get_name(), sortie.get_pin_name(),
                                                                    entree.get_owning_node().get_name(), entree.get_pin_name()))


def reprendre_entree(vieux, nom_vieux, neuf, nom_neuf):
    """Ce qui entrait dans vieux.nom_vieux entre dans neuf.nom_neuf (lien, ou valeur ecrite)."""
    pv = broche(vieux, nom_vieux, ENTREE, False)
    if not pv:
        return
    pn = broche(neuf, nom_neuf, ENTREE)
    liens = list(pv.list_connected_pins())
    for s in liens:
        relier(s, pn)
    if not liens:
        v = str(pv.get_pin_value())
        if v and v != str(pn.get_pin_value()):
            pn.set_pin_value(v)


def reprendre_sorties(vieux, nom_vieux, neuf, nom_neuf):
    pv = broche(vieux, nom_vieux, SORTIE, False)
    if not pv:
        return
    pn = broche(neuf, nom_neuf, SORTIE)
    for c in list(pv.list_connected_pins()):
        pv.break_single_pin_link(c)
        relier(pn, c)


def appel(ed, chemin, vieux):
    n = ed.add_call_function_node(chemin)
    if not n:
        raise RuntimeError("fonction introuvable : " + chemin)
    n.set_node_pos(vieux.get_node_pos())
    return n


def compter(quoi):
    bilan[quoi] = bilan.get(quoi, 0) + 1


def retirer_si_libre(ed, n, nom_sortie="ReturnValue"):
    p = broche(n, nom_sortie, SORTIE, False)
    if p is None or not list(p.list_connected_pins()):
        ed.remove_nodes([n])
        return True
    return False


def corriger_graphe(ed):
    fautifs = list(ed.list_nodes_with_errors())
    orphelins = []
    # 1) lecture et ecriture de la propriete CustomizableObjectInstance
    for n in fautifs:
        t = titre(n)
        if isinstance(n, unreal.K2Node_VariableGet) and t == "Get CustomizableObjectInstance":
            neuf = appel(ed, CSC + "GetCustomizableObjectInstance", n)
            reprendre_entree(n, "self", neuf, "self")
            reprendre_sorties(n, "CustomizableObjectInstance", neuf, "ReturnValue")
            ed.remove_nodes([n])
            compter("lecture de CustomizableObjectInstance -> GetCustomizableObjectInstance")
        elif isinstance(n, unreal.K2Node_VariableSet) and t == "Set CustomizableObjectInstance":
            neuf = appel(ed, CSC + "SetCustomizableObjectInstance", n)
            valeur = sources(n, "CustomizableObjectInstance")
            reprendre_entree(n, "self", neuf, "self")
            reprendre_entree(n, "CustomizableObjectInstance", neuf, "Instance")
            reprendre_entree(n, "execute", neuf, "execute")
            reprendre_sorties(n, "then", neuf, "then")
            sortie = broche(n, "Output_Get", SORTIE, False)
            if sortie and valeur:
                for c in list(sortie.list_connected_pins()):
                    sortie.break_single_pin_link(c)
                    relier(valeur[0], c)
            ed.remove_nodes([n])
            compter("ecriture de CustomizableObjectInstance -> SetCustomizableObjectInstance")
    # 2) fonctions de CustomizableObject
    # (d'abord les noeuds qui lisent le resultat d'un autre noeud en erreur, puis les autres)
    for passe, n in [(1, x) for x in list(ed.list_nodes_with_errors())] + [(2, None)]:
        if passe == 2:
            break
        t = titre(n)
        if not isinstance(n, unreal.K2Node_CallFunction) or t not in ("Get Parameter Type", "Get Int Parameter Available Option"):
            continue
        if t == "Get Parameter Type":
            indice = sources(n, "ParamIndex")
            cherche = indice[0].get_owning_node() if indice else None
            neuf = appel(ed, CO + "GetParameterTypeByName", n)
            reprendre_entree(n, "self", neuf, "self")
            if cherche is not None and titre(cherche) == "Find Parameter":
                reprendre_entree(cherche, "Name", neuf, "Name")
                orphelins.append(cherche)
                compter("FindParameter + GetParameterType -> GetParameterTypeByName")
            else:
                nom = appel(ed, CO + "GetParameterName", n)
                reprendre_entree(n, "self", nom, "self")
                reprendre_entree(n, "ParamIndex", nom, "ParamIndex")
                relier(broche(nom, "ReturnValue", SORTIE), broche(neuf, "Name", ENTREE))
                compter("GetParameterType(indice) -> GetParameterName + GetParameterTypeByName")
            reprendre_sorties(n, "ReturnValue", neuf, "ReturnValue")
            ed.remove_nodes([n])
        elif t == "Get Int Parameter Available Option":
            indice = sources(n, "ParamIndex")
            cherche = indice[0].get_owning_node() if indice else None
            if cherche is None or titre(cherche) != "Find Parameter":
                raise RuntimeError("GetIntParameterAvailableOption sans FindParameter : " + n.get_name())
            neuf = appel(ed, CO + "GetEnumParameterValue", n)
            reprendre_entree(n, "self", neuf, "self")
            reprendre_entree(cherche, "Name", neuf, "ParameterName")
            reprendre_entree(n, "K", neuf, "ValueIndex")
            reprendre_sorties(n, "ReturnValue", neuf, "ReturnValue")
            orphelins.append(cherche)
            ed.remove_nodes([n])
            compter("FindParameter + GetIntParameterAvailableOption -> GetEnumParameterValue")
    for n in list(ed.list_nodes_with_errors()):
        t = titre(n)
        if not isinstance(n, unreal.K2Node_CallFunction):
            continue
        if t in ("GetEnumParameterDefaultValue", "GetFloatParameterDefaultValue", "GetColorParameterDefaultValue") and broche(n, "InParameterName", ENTREE, False):
            neuf = appel(ed, CO + t, n)
            reprendre_entree(n, "self", neuf, "self")
            reprendre_entree(n, "InParameterName", neuf, "ParameterName")
            reprendre_sorties(n, "ReturnValue", neuf, "ReturnValue")
            ed.remove_nodes([n])
            compter("Get...ParameterDefaultValue : broche ParameterName")
        elif t == "Get World Transform":
            # 3) animation contextuelle : le composant n'est plus un composant de scene -> la position de son acteur
            origine = sources(n, "self")
            cherche = origine[0].get_owning_node() if origine else None
            classe = str(broche(cherche, "ComponentClass", ENTREE).get_pin_value()) if cherche is not None and broche(cherche, "ComponentClass", ENTREE, False) else ""
            if "ContextualAnimSceneActorComponent" not in classe:
                continue
            neuf = appel(ed, "/Script/Engine.Actor:GetTransform", n)
            reprendre_entree(cherche, "self", neuf, "self")
            reprendre_sorties(n, "ReturnValue", neuf, "ReturnValue")
            ed.remove_nodes([n])
            orphelins.append(cherche)
            compter("Get World Transform du composant d'animation contextuelle -> GetTransform de l'acteur")
    for n in orphelins:
        try:
            retirer_si_libre(ed, n)
        except Exception:
            pass
    # 4) « vector + vector » a broches eclatees qui a perdu sa fonction : somme axe par axe, puis Make Vector
    for n in list(ed.list_nodes_with_errors()):
        if not isinstance(n, unreal.K2Node_PromotableOperator) or not titre(n).startswith("vector + vector"):
            continue
        fabrique = appel(ed, MATH + "MakeVector", n)
        for axe in ("X", "Y", "Z"):
            liens = []
            for p in n.list_all_pins():
                nom = str(p.get_pin_name())
                if p.get_pin_direction() == ENTREE and nom.endswith("_" + axe):
                    liens += list(p.list_connected_pins())
                    v = str(p.get_pin_value())
                    if not list(p.list_connected_pins()) and v not in ("", "0", "0.0", "0.000000"):
                        raise RuntimeError("valeur ecrite non nulle sur %s.%s" % (n.get_name(), nom))
            if not liens:
                continue
            courant = liens[0]
            for autre in liens[1:]:
                plus = appel(ed, MATH + "Add_DoubleDouble", n)
                relier(courant, broche(plus, "A", ENTREE))
                relier(autre, broche(plus, "B", ENTREE))
                courant = broche(plus, "ReturnValue", SORTIE)
            relier(courant, broche(fabrique, axe, ENTREE))
        reprendre_sorties(n, "ReturnValue", fabrique, "ReturnValue")
        ed.remove_nodes([n])
        compter("vector + vector eclate -> additions + Make Vector")


def erreurs(bp):
    reste = []
    for g in BT.list_graphs(bp):
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if ed:
            reste += ["%s | %s = %s" % (g.get_name(), n.get_name(), titre(n)) for n in ed.list_nodes_with_errors()]
    return reste


vert = True
for chemin in BPS:
    nom = chemin.split("/")[-1]
    bp = unreal.EditorAssetLibrary.load_asset(chemin)
    if not bp:
        log("%s introuvable" % nom)
        vert = False
        continue
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    avant = len(erreurs(bp))
    try:
        for g in BT.list_graphs(bp):
            ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
            if ed and list(ed.list_nodes_with_errors()):
                corriger_graphe(ed)
    except Exception as e:
        log("%s : ARRET, %s ; rien d'enregistre pour ce Blueprint" % (nom, str(e)[:300]))
        vert = False
        continue
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    reste = erreurs(bp)
    log("%s : %d noeuds en erreur avant, %d apres" % (nom, avant, len(reste)))
    for r in reste[:12]:
        log("   reste : " + r)
    if not reste:
        unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
        log("%s enregistre" % nom)
    else:
        vert = False
for k in sorted(bilan):
    log("%3d x %s" % (bilan[k], k))
log("FINI " + ("vert" if vert else "ROUGE"))
