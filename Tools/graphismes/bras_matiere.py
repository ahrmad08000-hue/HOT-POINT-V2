"""T10 (19/12) : /Game/HotPoint/Style/Joueur/M_HP_BrasTenue, la matière des bras vus par le joueur lui-même (mannequin du pack) : tissu sombre
tramé et gants au lieu du métal argenté. Posée en jeu par HotPointAssemblage.cpp. À exécuter dans l'éditeur ouvert (MCP)."""
import unreal
M, E = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
D, N = "/Game/HotPoint/Style/Joueur", "M_HP_BrasTenue"
T = "/Game/MultiplayerFPSKIT/Demo/Character/Mannequins/Textures/Manny/T_Manny_0%d_%s"
m = unreal.load_asset(f"{D}/{N}") if E.does_asset_exist(f"{D}/{N}") else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    N, D, unreal.Material, unreal.MaterialFactoryNew())
M.delete_all_material_expressions(m)
CODE = r"""
float g = dot(Tex.rgb, float3(0.3, 0.59, 0.11));
float2 p = UV * 900.0;
float trame = 0.5 + 0.25 * sin(p.x * 6.2832) * sin(p.y * 6.2832) + 0.25 * sin((p.x + p.y) * 3.1416);
trame = lerp(trame, 0.5, saturate(max(length(ddx(p)), length(ddy(p))) * 1.6));      // la trame s'efface avant de scintiller
Rug = lerp(0.92, 0.70, smoothstep(0.02, 0.25, g));
return lerp(Creux.rgb, Tissu.rgb, smoothstep(0.02, 0.35, g)) * (0.88 + 0.24 * trame);
"""
c = M.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
o = unreal.CustomOutput()
o.set_editor_property("output_name", "Rug")
o.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
c.set_editor_property("additional_outputs", [o])
L = []
for n in ("Tex", "UV", "Tissu", "Creux"):
    e = unreal.CustomInput()
    e.set_editor_property("input_name", n)
    L.append(e)
c.set_editor_property("inputs", L)
c.set_editor_property("code", CODE)


def image(nom, suffixe, y, genre):
    x = M.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -800, y)
    x.set_editor_property("parameter_name", nom)
    x.set_editor_property("texture", unreal.load_asset(T % (2, suffixe)))
    x.set_editor_property("sampler_type", genre)
    return x


tex = image("Base", "D", 0, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
nor = image("Relief", "N", 600, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
uv = M.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -800, 200)
ok = [M.connect_material_expressions(tex, "", c, "Tex"), M.connect_material_expressions(uv, "", c, "UV")]
for k, (n, v) in enumerate((("Tissu", (0.060, 0.064, 0.078)), ("Creux", (0.018, 0.018, 0.022)))):
    w = M.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -800, 300 + 150 * k)
    w.set_editor_property("parameter_name", n)
    w.set_editor_property("default_value", unreal.LinearColor(*v, 1))
    ok.append(M.connect_material_expressions(w, "", c, n))
P = unreal.MaterialProperty
ok += [M.connect_material_property(c, "", P.MP_BASE_COLOR), M.connect_material_property(c, "Rug", P.MP_ROUGHNESS), M.connect_material_property(nor, "", P.MP_NORMAL)]
m.set_editor_property("used_with_skeletal_mesh", True)
err = M.recompile_material(m)
r = E.save_loaded_asset(m, False)
for i in (1, 2):      # 1 : tête et jambes, 2 : torse et bras
    n = f"MI_HP_BrasTenue_{i}"
    mi = unreal.load_asset(f"{D}/{n}") if E.does_asset_exist(f"{D}/{n}") else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        n, D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mi, m)
    M.set_material_instance_texture_parameter_value(mi, "Base", unreal.load_asset(T % (i, "D")))
    M.set_material_instance_texture_parameter_value(mi, "Relief", unreal.load_asset(T % (i, "N")))
    M.update_material_instance(mi)
    ok.append(E.save_loaded_asset(mi, False))
open(unreal.Paths.project_saved_dir() + "Claude/T10/bras_bilan.txt", "w").write(f"{ok} {err} {r}")
