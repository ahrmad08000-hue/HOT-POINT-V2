"""TG3 (26/12) : /Game/HotPoint/Style/Ciel/M_HP_CielEclairage, le ciel peint vu par la lumière du ciel (HotPointCiel, VouteEclairage).
Le moteur ne capture que les matières « Is Sky », opaques : M_HP_Nuages, transparente, n'éclairait rien. Même code que M_HP_Nuages, moins
le disque du soleil (déjà donné par la lampe directionnelle : il compterait deux fois), plus un sol sous l'horizon et le réglage « Neutre »
(le bleu peint, plus vif qu'un vrai ciel, bleuissait la route).
Éditeur ouvert (MCP). À relancer après chaque changement de nuages_matiere.py."""
import unreal

M, E, P = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
D = "/Game/HotPoint/Style/Ciel"
SOURCE, CIBLE = D + "/M_HP_Nuages", D + "/M_HP_CielEclairage"
DISQUE = "bleu += ambre * direct * (16.0 * smoothstep(0.99993, 0.999976, s) + 2.1 * pow(s, 1250.0));"
FIN = "Alpha = a + ab * (1.0 - a);"

source = E.load_asset(SOURCE)
m = E.load_asset(CIBLE) if E.does_asset_exist(CIBLE) else E.duplicate_asset(SOURCE, CIBLE)
code = str(M.get_material_property_input_node(source, P.MP_EMISSIVE_COLOR).get_editor_property("code"))
assert code.count(DISQUE) == 1 and code.count(FIN) == 1, "nuages_matiere.py a changé : revoir ciel_eclairage.py"
code = code.replace(DISQUE, "").replace(FIN, "ab = 1.0;\nbleu = lerp(Horizon.rgb * 0.35, bleu, smoothstep(-6.0, 0.0, el));\n"
                                                 "bleu = lerp(bleu, dot(bleu, float3(0.2126, 0.7152, 0.0722)).xxx, saturate(Neutre));\n" + FIN)
for k, v in (("blend_mode", unreal.BlendMode.BLEND_OPAQUE), ("shading_model", unreal.MaterialShadingModel.MSM_UNLIT), ("two_sided", True), ("is_sky", True)):
    m.set_editor_property(k, v)
c = M.get_material_property_input_node(m, P.MP_EMISSIVE_COLOR)
if "Neutre" not in [str(i.get_editor_property("input_name")) for i in c.get_editor_property("inputs")]:
    avant, i = M.get_inputs_for_material_expression(m, c), unreal.CustomInput()
    i.set_editor_property("input_name", "Neutre")
    c.set_editor_property("inputs", list(c.get_editor_property("inputs")) + [i])
    n = M.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, 1700)
    n.set_editor_property("parameter_name", "Neutre")
    n.set_editor_property("default_value", 0.75)
    assert M.connect_material_expressions(n, "", c, "Neutre")
    assert all(a == b for a, b in zip(avant, M.get_inputs_for_material_expression(m, c))), "liaisons perdues"
c.set_editor_property("code", code)
erreurs = M.recompile_material(m)
unreal.log_warning("TG3 ciel : erreurs %s, is_sky %s, enregistree %s" % (erreurs, m.get_editor_property("is_sky"), E.save_loaded_asset(m, False)))
