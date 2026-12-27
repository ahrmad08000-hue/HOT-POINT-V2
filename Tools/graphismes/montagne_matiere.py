"""TG1 (26/12, créateur : « pas assez naturel ») : la matière des montagnes du décor. Éditeur ouvert (MCP).
Avant : la teinte des sommets sur de grandes facettes lisses (des bosses vertes en pâte à modeler). Maintenant : crêtes et ravines
calculées dans la matière (aucune géométrie en plus, les arbres posés dessus ne bougent pas), roche sur les pentes, herbe sèche et
sous-bois sombre ailleurs. La teinte d'origine reste à 30 % (raccord avec l'herbe du bord), entière pour la neige et la plage."""
import unreal

D, MI = "/Game/HotPoint/Style/M_HP_Montagne", "/Game/VilleNeuve/Materiaux/MI_VN_Decor"
M, E = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
CODE = r"""
struct FM {
    float h(float2 i) { i = fmod(abs(i), 4096.0); return frac(sin(dot(i, float2(12.9898, 78.233))) * 43758.5453); }
    float n(float2 x) { float2 i = floor(x), f = frac(x); float2 u = f*f*f*(f*(f*6.0-15.0)+10.0);
        return lerp(lerp(h(i), h(i+float2(1,0)), u.x), lerp(h(i+float2(0,1)), h(i+float2(1,1)), u.x), u.y); }
    float crete(float2 x) { float v = 1.0 - abs(2.0*n(x) - 1.0); return v*v; }
    // ravines : chaque octave s'efface quand elle devient plus fine qu'un pixel
    float haut(float2 p, float px) {
        float2 q = p + 22.0*float2(n(p/140.0), n(p/140.0 + 40.0));
        return 26.0*crete(q/170.0) + 11.0*crete(q/64.0 + 7.0)*saturate(26.0/px) + 4.2*crete(q/25.0 + 3.0)*saturate(10.0/px) + 1.5*n(q/8.0)*saturate(3.0/px); }
} F;
float3 p = Pos.xyz * 0.01;
float px = max(length(fwidth(p)), 0.02);
float e = max(1.2, px);
float h0 = F.haut(p.xy, px);
float2 g = float2(F.haut(p.xy + float2(e, 0), px) - h0, F.haut(p.xy + float2(0, e), px) - h0) / e;
float3 n0 = normalize(Vn.xyz);
float3 n = normalize(n0 - float3(g * 0.85, 0.0));
float grand = F.n(p.xy / 210.0 + 5.0), moyen = F.n(p.xy / 47.0 + 17.0), fin = lerp(0.5, F.n(p.xy / 6.0), saturate(3.0 / px));
float pente = 1.0 - n.z;
float roche = smoothstep(0.20, 0.42, pente + 0.55*(1.0 - n0.z) + 0.16*(moyen - 0.5));
float3 herbe = lerp(float3(0.082, 0.098, 0.045), float3(0.140, 0.138, 0.076), grand) * lerp(0.75, 1.20, fin);
// TG7 : la foret domine (maquis mediterraneen) ; des houppiers de 7 m, eclaires d'un cote, au lieu d'un aplat
float houp = lerp(0.5, F.n(p.xy / 3.4 + 11.0) * 0.6 + F.n(p.xy / 7.5) * 0.4, saturate(5.0 / px));
float3 bois = float3(0.030, 0.046, 0.023) * lerp(0.45, 1.75, houp);
float3 sol = lerp(herbe, bois, smoothstep(0.30, 0.46, 0.55*moyen + 0.30*(1.0 - grand) + 0.25*(houp - 0.3)));
float strate = 0.5 + 0.5*sin(p.z*0.85 + 5.0*moyen + 2.0*grand);
float3 pierre = lerp(float3(0.125, 0.118, 0.108), float3(0.300, 0.282, 0.255), saturate(0.45*strate + 0.55*fin)) * lerp(0.70, 1.10, saturate(h0 / 34.0));
float3 c = lerp(sol, pierre, roche);
float lv = dot(Teinte.rgb, float3(0.30, 0.59, 0.11));
float garde = max(smoothstep(0.55, 0.80, lv), (1.0 - smoothstep(3.0, 14.0, p.z)) * smoothstep(0.22, 0.38, lv));
c = lerp(lerp(c, Teinte.rgb * 0.55, 0.30), Teinte.rgb, garde);
Normale = normalize(lerp(n, n0, garde));
return c;
"""
m = E.load_asset(D) if E.does_asset_exist(D) else unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_HP_Montagne", "/Game/HotPoint/Style", unreal.Material, unreal.MaterialFactoryNew())
M.delete_all_material_expressions(m)
c = M.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
o = unreal.CustomOutput()
o.set_editor_property("output_name", "Normale")
o.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
c.set_editor_property("additional_outputs", [o])
L = []
for nom in ("Pos", "Vn", "Teinte"):
    i = unreal.CustomInput()
    i.set_editor_property("input_name", nom)
    L.append(i)
c.set_editor_property("inputs", L)
c.set_editor_property("code", CODE)
r = M.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 300)
r.set_editor_property("r", 0.93)
s = M.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 380)
s.set_editor_property("r", 0.15)
m.set_editor_property("tangent_space_normal", False)
P = unreal.MaterialProperty
ok = [M.connect_material_expressions(M.create_material_expression(m, cl, -800, 200 * k), "", c, nom) for k, (cl, nom) in enumerate(
    ((unreal.MaterialExpressionWorldPosition, "Pos"), (unreal.MaterialExpressionVertexNormalWS, "Vn"), (unreal.MaterialExpressionVertexColor, "Teinte")))]
ok += [M.connect_material_property(c, "", P.MP_BASE_COLOR), M.connect_material_property(c, "Normale", P.MP_NORMAL),
       M.connect_material_property(r, "", P.MP_ROUGHNESS), M.connect_material_property(s, "", P.MP_SPECULAR)]
m.set_editor_property("used_with_nanite", True)
m.set_editor_property("used_with_instanced_static_meshes", True)
M.recompile_material(m)
mi = E.load_asset(MI)
avant = mi.get_editor_property("parent").get_path_name()
if "M_HP_Montagne" not in avant:
    M.clear_all_material_instance_parameters(mi)
    M.set_material_instance_parent(mi, m)
    M.update_material_instance(mi)
unreal.log_warning("TG1 montagne : liens %s, parent avant %s, enregistrees %s %s" % (all(ok), avant, E.save_loaded_asset(m, False), E.save_loaded_asset(mi, False)))
