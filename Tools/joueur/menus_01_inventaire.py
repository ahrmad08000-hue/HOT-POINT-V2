# Session Joueur (TJ1), pack de menus du createur (Content/UltimateMenu, copie hors Git) : INVENTAIRE et compilation en 5.8.4.
# Rien n'est modifie ni enregistre. Charge chaque asset du pack, compile chaque Blueprint (ecrans compris), releve les noeuds en erreur,
# et ecrit Saved/Claude/TJ1/menus_inventaire.txt : une ligne par asset (classe, parent), puis le detail des erreurs.
#   .\Tools\joueur\lancer_script.ps1 -Nom menus_01_inventaire -Motif "TJ1 MENUS"
import io

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

RACINE = "/Game/UltimateMenu"
NL = chr(10)


def log(t):
    unreal.log_warning("TJ1 MENUS : " + t)


def titre(n):
    return str(n.get_node_title()).replace(NL, " / ")


registre = unreal.AssetRegistryHelpers.get_asset_registry()
donnees = sorted(registre.get_assets_by_path(RACINE, recursive=True), key=lambda d: str(d.package_name))
lignes, erreurs, classes = [], [], {}
for d in donnees:
    chemin = str(d.package_name)
    classe = str(d.asset_class_path.asset_name)
    classes[classe] = classes.get(classe, 0) + 1
    if classe in ("World", "MapBuildDataRegistry"):
        lignes.append("%s | %s" % (chemin, classe))
        continue
    try:
        a = unreal.EditorAssetLibrary.load_asset(chemin)
    except Exception as e:
        erreurs.append("%s : CHARGEMENT IMPOSSIBLE : %s" % (chemin, str(e)[:200]))
        continue
    if a is None:
        erreurs.append("%s : CHARGEMENT IMPOSSIBLE (None)" % chemin)
        continue
    parent = ""
    if isinstance(a, unreal.Blueprint):
        try:
            gc = a.generated_class()
            parent = str(unreal.SystemLibrary.get_class_display_name(unreal.SystemLibrary.get_class_parent_class(gc))) if hasattr(unreal.SystemLibrary, "get_class_parent_class") else ""
        except Exception:
            parent = "?"
        try:
            unreal.BlueprintEditorLibrary.compile_blueprint(a)
        except Exception as e:
            erreurs.append("%s : COMPILATION : %s" % (chemin, str(e)[:200]))
        mauvais = []
        try:
            for g in BT.list_graphs(a):
                ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
                if ed:
                    for x in ed.list_nodes_with_errors():
                        mauvais.append("%s :: %s (%s)" % (g.get_name(), titre(x), x.get_class().get_name()))
        except Exception as e:
            erreurs.append("%s : LECTURE DES GRAPHES : %s" % (chemin, str(e)[:200]))
        for m in mauvais:
            erreurs.append("%s : NOEUD EN ERREUR : %s" % (chemin, m))
        graphes = []
        try:
            graphes = [g.get_name() for g in BT.list_graphs(a)]
        except Exception:
            pass
        lignes.append("%s | %s | parent %s | %d noeuds en erreur | graphes : %s" % (chemin, classe, parent, len(mauvais), ", ".join(graphes)))
    else:
        lignes.append("%s | %s" % (chemin, classe))

sortie = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/menus_inventaire.txt"
with io.open(sortie, "w", encoding="utf-8", newline=NL) as f:
    f.write("##### CLASSES : " + ", ".join("%s %d" % (k, v) for k, v in sorted(classes.items(), key=lambda x: -x[1])) + NL)
    f.write("##### ERREURS (%d)" % len(erreurs) + NL + NL.join(erreurs) + NL)
    f.write("##### ASSETS (%d)" % len(lignes) + NL + NL.join(lignes) + NL)
log("%d assets ; classes : %s" % (len(donnees), ", ".join("%s %d" % (k, v) for k, v in sorted(classes.items(), key=lambda x: -x[1]))))
log("%d erreurs" % len(erreurs))
for e in erreurs[:25]:
    log("  " + e[len(RACINE) + 1:][:260])
log("FINI ; detail : " + sortie)
