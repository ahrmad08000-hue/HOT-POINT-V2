"""T10 (19/12) : importe le panorama des nuages peints et crée /Game/HotPoint/Style/Ciel/M_HP_Nuages (sans éclairage, transparente, sans brume).
À exécuter dans l'éditeur ouvert (MCP). La voûte est posée et réglée en jeu par HotPointCiel.cpp (Teinte, Presence, Decalage)."""
import unreal
D = "/Game/HotPoint/Style/Ciel"
M, E = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
t = unreal.AssetImportTask()
t.filename, t.destination_path, t.destination_name = "D:/Hot Point/HorsProjet/codex_images/nuages_panorama.png", D, "T_HP_Nuages"
t.automated = t.replace_existing = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
tex = unreal.load_asset(D + "/T_HP_Nuages")
for k, v in (("srgb", True), ("compression_settings", unreal.TextureCompressionSettings.TC_BC7), ("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS),
             ("never_stream", True), ("address_x", unreal.TextureAddress.TA_WRAP), ("address_y", unreal.TextureAddress.TA_CLAMP), ("lod_group", unreal.TextureGroup.TEXTUREGROUP_SKYBOX)):
    tex.set_editor_property(k, v)
E.save_loaded_asset(tex, False)
CODE = r"""
float3 d = normalize(Pos.xyz - Cam.xyz);
float el = asin(clamp(d.z, -1.0, 1.0)) * 57.29578;
float2 uv = float2(frac(atan2(d.y, d.x) / 6.2831853 + Decalage), (70.0 - el) / 72.0);
float dedans = step(0.0, uv.y) * step(uv.y, 1.0);
float4 c = Texture2DSampleLevel(Tex, TexSampler, uv, 0);
float a = c.a * dedans * saturate(Presence) * smoothstep(-0.5, 2.5, el);
// le bleu peint : du clair à l'horizon au profond en haut ; plus clair et plus chaud vers le soleil
float3 bleu = lerp(Horizon.rgb, Zenith.rgb, pow(saturate(el / 62.0), 0.55));
float s = saturate(dot(d, normalize(Soleil.xyz)));
bleu += float3(1.0, 0.72, 0.42) * (0.30 * pow(s, 6.0) + 0.5 * pow(s, 60.0)) * Horizon.b;
float ab = saturate(Bleu) * smoothstep(-2.0, 1.0, el);
bleu += float3(1.0, 0.86, 0.62) * (7.0 * smoothstep(0.99955, 0.99975, s) + 0.9 * pow(s, 900.0)) * Horizon.b;      // le disque du soleil et sa couronne
float3 nuage = c.rgb * Teinte.rgb;
nuage = lerp(lerp(nuage, Horizon.rgb * 1.15, 0.28), nuage, smoothstep(0.0, 14.0, el));      // l'air voile les nuages lointains
nuage += c.rgb * float3(1.0, 0.75, 0.45) * 0.5 * pow(s, 8.0) * Teinte.r;
Alpha = a + ab * (1.0 - a);
return (nuage * a + bleu * ab * (1.0 - a)) / max(Alpha, 1e-4);
"""
chemin = D + "/M_HP_Nuages"
m = unreal.load_asset(chemin) if E.does_asset_exist(chemin) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    "M_HP_Nuages", D, unreal.Material, unreal.MaterialFactoryNew())
M.delete_all_material_expressions(m)
for k, v in (("material_domain", unreal.MaterialDomain.MD_SURFACE), ("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT), ("shading_model", unreal.MaterialShadingModel.MSM_UNLIT),
             ("two_sided", True), ("use_translucency_vertex_fog", False)):
    m.set_editor_property(k, v)
c = M.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
o = unreal.CustomOutput()
o.set_editor_property("output_name", "Alpha")
o.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
c.set_editor_property("additional_outputs", [o])
L = []
for n in ("Pos", "Cam", "Tex", "Teinte", "Presence", "Decalage", "Bleu", "Horizon", "Zenith", "Soleil"):
    e = unreal.CustomInput()
    e.set_editor_property("input_name", n)
    L.append(e)
c.set_editor_property("inputs", L)
c.set_editor_property("code", CODE)
x = M.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -800, 0)
x.set_editor_property("parameter_name", "Nuages")
x.set_editor_property("texture", tex)
x.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
v = M.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -800, 250)
v.set_editor_property("parameter_name", "Teinte")
v.set_editor_property("default_value", unreal.LinearColor(1.5, 1.3, 1.1, 1))
p = M.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, 450)
p.set_editor_property("parameter_name", "Presence")
p.set_editor_property("default_value", 1.0)
q = M.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, 550)
q.set_editor_property("parameter_name", "Decalage")
b = M.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, 650)
b.set_editor_property("parameter_name", "Bleu")
extra = [M.connect_material_expressions(b, "", c, "Bleu")]
for k, (n, val) in enumerate((("Horizon", (0.42, 0.68, 1.05)), ("Zenith", (0.05, 0.20, 0.78)), ("Soleil", (0.5, 0.5, 0.5)))):
    w = M.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -800, 750 + 200 * k)
    w.set_editor_property("parameter_name", n)
    w.set_editor_property("default_value", unreal.LinearColor(*val, 1))
    extra.append(M.connect_material_expressions(w, "", c, n))
P = unreal.MaterialProperty
ok = [M.connect_material_expressions(M.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -800, -250), "", c, "Pos"),
      M.connect_material_expressions(M.create_material_expression(m, unreal.MaterialExpressionCameraPositionWS, -800, -150), "", c, "Cam"),
      M.connect_material_expressions(x, "", c, "Tex"), M.connect_material_expressions(v, "", c, "Teinte"),
      M.connect_material_expressions(p, "", c, "Presence"), M.connect_material_expressions(q, "", c, "Decalage"),
      M.connect_material_property(c, "", P.MP_EMISSIVE_COLOR), M.connect_material_property(c, "Alpha", P.MP_OPACITY)]
err = M.recompile_material(m)
open(unreal.Paths.project_saved_dir() + "Claude/T10/nuages_bilan.txt", "w", encoding="utf-8").write(f"liens {ok + extra} compilation {err} enregistrée {E.save_loaded_asset(m, False)} texture {tex.blueprint_get_size_x()}x{tex.blueprint_get_size_y()}")
