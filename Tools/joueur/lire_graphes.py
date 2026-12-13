# TJ1 : ecrit en texte les noeuds des graphes demandes, pour les lire sans ouvrir l'editeur. Rien n'est modifie.
# Demande : Saved/Claude/TJ1/lire_demande.txt, une ligne par Blueprint :
#   « chemin »                 tous les graphes
#   « chemin | nom »           les graphes dont le nom contient « nom » ; « chemin | - » : seulement la liste des graphes
#   « chemin | *mot »          dans tous les graphes, les noeuds dont le titre contient « mot »
#   « ? chemin »               qui se sert de cet asset
# Sortie : Saved/Claude/TJ1/lire_sortie.txt
import io

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

NL = chr(10)
ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT
RIEN = ("", "0", "0.0", "false", "None", "0, 0, 0", "0.000000")


def pins(n):
    def un(p):
        liens = ",".join("%s.%s" % (c.get_owning_node().get_name(), c.get_pin_name()) for c in p.list_connected_pins())
        v = str(p.get_pin_value())
        if not liens and v in RIEN:
            return ""
        return "%s%s%s" % (p.get_pin_name(), ("=" + v[:80]) if (v and not liens) else "", ("->" + liens) if liens else "")
    e = [x for x in (un(p) for p in n.list_all_pins() if p.get_pin_direction() == ENTREE) if x]
    o = [x for x in (un(p) for p in n.list_all_pins() if p.get_pin_direction() == SORTIE) if x]
    return NL + "      IN : " + " ; ".join(e) + NL + "      OUT: " + " ; ".join(o)


P = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/"
sortie = []
reg = unreal.AssetRegistryHelpers.get_asset_registry()
for ligne in io.open(P + "lire_demande.txt", encoding="utf-8-sig").read().splitlines():
    ligne = ligne.strip()
    if not ligne:
        continue
    if ligne.startswith("?"):
        chemin = ligne[1:].strip()
        opt = unreal.AssetRegistryDependencyOptions(include_soft_package_references=True, include_hard_package_references=True)
        refs = reg.get_referencers(chemin, opt) or []
        sortie.append("##### QUI SE SERT DE %s : %s" % (chemin, ", ".join(str(r) for r in refs)))
        continue
    chemin, _, filtre = [x.strip() for x in ligne.partition("|")]
    bp = unreal.EditorAssetLibrary.load_asset(chemin)
    if not bp:
        sortie.append("##### %s : introuvable" % chemin)
        continue
    graphes = BT.list_graphs(bp)
    sortie.append("##### %s : graphes = %s" % (chemin, ", ".join(g.get_name() for g in graphes)))
    mot = filtre[1:].lower() if filtre.startswith("*") else None
    for g in graphes:
        if filtre == "-" or (mot is None and filtre and filtre.lower() not in g.get_name().lower()):
            continue
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if not ed:
            continue
        bloc = []
        for n in ed.list_all_nodes():
            t = str(n.get_node_title()).replace(NL, " / ")
            if mot is not None and mot not in t.lower():
                continue
            bloc.append("  %s = %s%s" % (n.get_name(), t, pins(n)))
        if bloc:
            sortie.append("=== %s" % g.get_name() + NL + NL.join(bloc))
io.open(P + "lire_sortie.txt", "w", encoding="utf-8").write(NL.join(sortie) + NL)
unreal.log_warning("TJ1 LIRE : FINI, %d blocs" % len(sortie))
