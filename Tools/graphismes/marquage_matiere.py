"""T10 (19/12) : la peinture blanche au sol (traits, passages piétons). Les passages piétons du maillage VN_Marquages sont à la hauteur exacte
de la chaussée (ouvrages.py, passages_pietons : les 2 cm manquaient ; corrigé à la source pour le prochain export) : les deux surfaces se
disputaient l'affichage. La matière relève la peinture de 1,5 cm et lui donne le grain et l'usure du bitume. Éditeur ouvert (MCP)."""
import unreal
M, E = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
D, N = "/Game/HotPoint/Style", "M_HP_Marquage"
m = unreal.load_asset(f"{D}/{N}") if E.does_asset_exist(f"{D}/{N}") else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    N, D, unreal.Material, unreal.MaterialFactoryNew())
M.delete_all_material_expressions(m)
CODE = r"""
struct FB {
    float h(float2 i) { i = fmod(i, 4096.0); return frac(sin(dot(i, float2(12.9898, 78.233))) * 43758.5453); }
    float n(float2 x) { float2 i = floor(x), f = frac(x); float2 u = f*f*(3.0-2.0*f);
        return lerp(lerp(h(i), h(i+float2(1,0)), u.x), lerp(h(i+float2(0,1)), h(i+float2(1,1)), u.x), u.y); }
} B;
float2 p = Pos.xy;
float g = dot(Grain.rgb, float3(0.3, 0.59, 0.11));
// l'usure : plaques larges où la peinture part par le grain du bitume
float u = B.n(p / 140.0) * 0.6 + B.n(p / 33.0 + 11.0) * 0.4;
// TG7 (27/12) : peinture de rue de quelques années : le grain perce partout un peu, les plaques larges s'effacent, un voile gris de gomme
float fin = B.n(p / 9.0 + 3.0) * 0.5 + B.n(p / 3.1 + 7.0) * 0.5;
float use = saturate(smoothstep(0.40, 0.80, u) * smoothstep(0.70, 0.36, g) + 0.55 * smoothstep(0.55, 0.80, fin) * smoothstep(0.30, 0.65, u)) * Usure;
float eau = saturate(Humide);
float3 blanc = Couleur.rgb * lerp(0.86, 1.06, smoothstep(0.25, 0.65, g)) * lerp(1.0, 0.90, B.n(p / 420.0 + 5.0)) * lerp(1.0, 0.80, smoothstep(0.35, 0.75, B.n(p / 75.0 + 21.0)));
Rug = lerp(lerp(0.62, 0.78, use), 0.30, eau);
return lerp(blanc, float3(0.075, 0.075, 0.085), use) * lerp(1.0, 0.62, eau);
"""
c = M.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
o = unreal.CustomOutput()
o.set_editor_property("output_name", "Rug")
o.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
c.set_editor_property("additional_outputs", [o])
L = []
for n in ("Pos", "Grain", "Humide", "Usure", "Couleur"):
    e = unreal.CustomInput()
    e.set_editor_property("input_name", n)
    L.append(e)
c.set_editor_property("inputs", L)
c.set_editor_property("code", CODE)


def noeud(genre, y, **r):
    x = M.create_material_expression(m, genre, -900, y)
    for k, v in r.items():
        x.set_editor_property(k, v)
    return x


pos = noeud(unreal.MaterialExpressionWorldPosition, 0)
xy = noeud(unreal.MaterialExpressionComponentMask, 100, r=True, g=True, b=False, a=False)
div = noeud(unreal.MaterialExpressionDivide, 180, const_b=260.0)
tex = noeud(unreal.MaterialExpressionTextureSampleParameter2D, 260, parameter_name="Grain", texture=unreal.load_asset(D + "/Sols/T_HP_Sol_Bitume_C"),
            sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
eau = noeud(unreal.MaterialExpressionCollectionParameter, 500, collection=unreal.load_asset("/Game/VilleNeuve/Materiaux/MPC_VN_Meteo"), parameter_name="Humidite")
us = noeud(unreal.MaterialExpressionScalarParameter, 580, parameter_name="Usure", default_value=0.85)
col = noeud(unreal.MaterialExpressionVectorParameter, 660, parameter_name="Couleur", default_value=unreal.LinearColor(0.74, 0.72, 0.67, 1))
haut = noeud(unreal.MaterialExpressionConstant3Vector, 860, constant=unreal.LinearColor(0, 0, 1.5, 0))
P = unreal.MaterialProperty
C = M.connect_material_expressions
ok = [C(pos, "", xy, ""), C(xy, "", div, "A"), C(div, "", tex, "UVs"), C(pos, "", c, "Pos"), C(tex, "", c, "Grain"), C(eau, "", c, "Humide"), C(us, "", c, "Usure"),
      C(col, "", c, "Couleur"), M.connect_material_property(c, "", P.MP_BASE_COLOR), M.connect_material_property(c, "Rug", P.MP_ROUGHNESS),
      M.connect_material_property(haut, "", P.MP_WORLD_POSITION_OFFSET)]
for u in ("used_with_nanite", "used_with_instanced_static_meshes"):
    m.set_editor_property(u, True)
err = M.recompile_material(m)
ok.append(E.save_loaded_asset(m, False))
n = "MI_HP_Sol_Marquage"
mi = unreal.load_asset(f"{D}/{n}") if E.does_asset_exist(f"{D}/{n}") else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    n, D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
M.set_material_instance_parent(mi, m)
M.update_material_instance(mi)
ok.append(E.save_loaded_asset(mi, False))
r = unreal.load_asset("/Game/VilleNeuve/Materiaux/MI_VN_Peinture")          # comme SOLS_STYLE de Tools/ville_neuve/construire.py
M.clear_all_material_instance_parameters(r)
M.set_material_instance_parent(r, mi)
M.update_material_instance(r)
ok.append(E.save_loaded_asset(r, False))
open(unreal.Paths.project_saved_dir() + "Claude/T10/marquage_bilan.txt", "w").write(f"{ok} {err}")
