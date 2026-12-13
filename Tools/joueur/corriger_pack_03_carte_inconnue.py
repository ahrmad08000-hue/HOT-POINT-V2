# TJ1 (14/11) : correction n° 3 du pack RPG_Engine : un niveau absent de sa table des cartes bloquait tout le demarrage.
# Constat (Tools\Jouer.bat sans fenetre, sonde de 15 h 02) : ecran de chargement du pack jamais retire ; le controleur n'a ni son composant
# principal ni son interface. Cause lue dans BP_RPG_PlayerController, graphe replie « AsyncLoadMapTextures » (au BeginPlay) : il lit la
# ligne de DT_MapsContainer qui porte le nom du niveau, charge les deux images (carte, mini-carte), puis sort par « Loaded ». Si le niveau
# n'a pas de ligne (notre ville : L_VilleNeuve), la sortie « ligne introuvable » n'est raccordee a rien : la suite du BeginPlay (interface,
# composant principal, inventaire, donnees de depart, apparence, retrait de l'ecran de chargement) ne s'execute jamais.
# Correction : la sortie « ligne introuvable » est raccordee a « Loaded » : le jeu demarre sans image de carte (carte et mini-carte vides)
# tant que le niveau n'a pas sa ligne. Notre copie seulement (Content/RPG_Engine, hors Git). Journal : « TJ1 CORR3 ».
import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT


def log(t):
    unreal.log_warning("TJ1 CORR3 : " + t)


def broche(n, nom, sens):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    return None


bp = unreal.EditorAssetLibrary.load_asset("/Game/RPG_Engine/Character/Blueprints/Controllers/BP_RPG_PlayerController")
vert = False
for g in BT.list_graphs(bp):
    if g.get_name() != "AsyncLoadMapTextures":
        continue
    ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
    table = sortie = None
    for n in ed.list_all_nodes():
        if isinstance(n, unreal.K2Node_GetDataTableRow):
            table = n
        elif isinstance(n, unreal.K2Node_Tunnel) and broche(n, "Loaded", ENTREE):
            sortie = n
    if not table or not sortie:
        log("noeuds introuvables (table %s, sortie %s)" % (bool(table), bool(sortie)))
        break
    log("broches de sortie de la lecture de table : " + ", ".join(str(p.get_pin_name()) for p in table.list_all_pins() if p.get_pin_direction() == SORTIE))
    absent = broche(table, "RowNotFound", SORTIE)
    if not absent:
        log("broche RowNotFound introuvable")
        break
    deja = [c.get_owning_node().get_name() for c in absent.list_connected_pins()]
    if deja:
        log("RowNotFound deja raccordee a %s : rien a faire" % deja)
        vert = True
        break
    if not absent.try_create_connection(broche(sortie, "Loaded", ENTREE)):
        log("raccord refuse")
        break
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    erreurs = []
    for g2 in BT.list_graphs(bp):
        ed2 = unreal.BlueprintGraphEditor.get_graph_editor(g2)
        if ed2:
            erreurs += [x.get_name() for x in ed2.list_nodes_with_errors()]
    log("raccord fait ; noeuds en erreur apres compilation : %d" % len(erreurs))
    if not erreurs:
        unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
        log("BP_RPG_PlayerController enregistre")
        vert = True
    break
log("FINI " + ("vert" if vert else "ROUGE"))
