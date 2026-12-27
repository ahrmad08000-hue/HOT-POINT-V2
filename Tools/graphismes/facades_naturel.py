"""TG7 (27/12) : remet dans M_FAC_Stylise les codes de pierre_matiere.py et usure_facades.py (nœuds retrouvés par leur description), sans
refaire le graphe ni toucher aux vitres. Avant : git lfs lock Content/VilleNeuve/Facades/M_FAC_Stylise.uasset. Éditeur ouvert (MCP)."""
import unreal

R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Tools/graphismes/"
MEL, EAL = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary


def lire(f):
    s, d = open(R + f, encoding="utf-8").read(), {}
    exec(compile(s[:s.rindex("\nmain()")], f, "exec"), d)
    return d


p, us = lire("pierre_matiere.py"), lire("usure_facades.py")
codes = {"TG1 pierre peinte": p["CODE"], "TG1 sol mouille": p["CODE_RUG"], "TG1U usure": us["COULEUR"], "TG1U relief": us["NORMALE"], "TG1U repere": us["REPERE"]}
m = EAL.load_asset("/Game/VilleNeuve/Facades/M_FAC_Stylise")
vus, pile, faits = set(), [], []
for prop in (unreal.MaterialProperty.MP_BASE_COLOR, unreal.MaterialProperty.MP_NORMAL, unreal.MaterialProperty.MP_ROUGHNESS):
    n = MEL.get_material_property_input_node(m, prop)
    if n:
        pile.append(n)
while pile:
    e = pile.pop()
    if e is None or e.get_name() in vus:
        continue
    vus.add(e.get_name())
    if isinstance(e, unreal.MaterialExpressionCustom):
        d = str(e.get_editor_property("description"))
        if d in codes:
            e.set_editor_property("code", codes[d])
            faits.append(d)
    pile += list(MEL.get_inputs_for_material_expression(m, e))
assert "TG1 pierre peinte" in faits and "TG1U usure" in faits and "TG1U relief" in faits, faits
err = MEL.recompile_material(m)
unreal.log_warning(f"TG7 facades : {faits} erreurs {err} enregistree {EAL.save_loaded_asset(m, False)}")
