"""TG7 (27/12) : la nuit, une porte ou une fenêtre allumée de M_VN_Vitres était un aplat jaune pâle. On lui donne un dedans : voilage à plis,
lumière qui tombe du plafond, meubles sombres en bas. Un nœud au bout de l'émission (« TG7 dedans »), relançable. Avant :
git lfs lock Content/VilleNeuve/Materiaux/M_VN_Vitres.uasset. Éditeur ouvert (MCP). À relancer après construire.matiere_vitres."""
import unreal

M, E, P = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
CODE = r"""
struct FD { float h(float2 i) { return frac(sin(dot(fmod(i, 4096.0), float2(12.9898, 78.233))) * 43758.5453); }
    float n(float x) { float i = floor(x), f = frac(x); f = f*f*(3.0-2.0*f); return lerp(h(float2(i, 3)), h(float2(i + 1.0, 3)), f); } } D;
float3 n = normalize(Nw);
float u = dot(Pos.xy, normalize(float2(-n.y, n.x) + 1e-4)), z = Pos.z;
float px = max(fwidth(u), fwidth(z));
float plis = 0.80 + 0.20 * sin(u * 0.52 + 3.0 * D.n(u / 23.0)) * saturate(4.0 / px);
float ouvert = smoothstep(0.35, 0.60, D.n(u / 61.0 + 7.0));                 // le voilage est tire par endroits : on devine la piece
float etage = frac(z / 310.0);
float chute = lerp(0.38, 1.25, smoothstep(0.05, 0.85, etage));
float meuble = smoothstep(0.0, 8.0, z - (floor(z / 310.0) * 310.0 + 70.0 + 75.0 * D.h(float2(floor(u / 47.0), floor(z / 310.0)))));
float piece = lerp(0.16, 0.85, meuble);
float lampe = 1.0 + 1.6 * exp(-0.0016 * (pow(u - (floor(u / 260.0) + 0.5) * 260.0, 2.0) + pow((etage - 0.80) * 310.0, 2.0)));
return E * lerp(plis, piece * lampe, ouvert) * chute * float3(1.0, 0.93, 0.80);
"""
m = E.load_asset("/Game/VilleNeuve/Materiaux/M_VN_Vitres")
fin, sortie = M.get_material_property_input_node(m, P.MP_EMISSIVE_COLOR), M.get_material_property_input_node_output_name(m, P.MP_EMISSIVE_COLOR)
if isinstance(fin, unreal.MaterialExpressionCustom) and str(fin.get_editor_property("description")) == "TG7 dedans":
    fin.set_editor_property("code", CODE)
else:
    c = M.create_material_expression(m, unreal.MaterialExpressionCustom, 200, 1100)
    c.set_editor_property("description", "TG7 dedans")
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    c.set_editor_property("code", CODE)
    L = []
    for n in ("E", "Pos", "Nw"):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        L.append(i)
    c.set_editor_property("inputs", L)
    for a, s, n in ((fin, sortie, "E"), (M.create_material_expression(m, unreal.MaterialExpressionWorldPosition, 0, 1250), "", "Pos"),
                    (M.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, 0, 1350), "", "Nw")):
        assert M.connect_material_expressions(a, s, c, n), n
    assert M.connect_material_property(c, "", P.MP_EMISSIVE_COLOR)
unreal.log_warning(f"TG7 vitres erreurs {M.recompile_material(m)} {E.save_loaded_asset(m, False)}")
