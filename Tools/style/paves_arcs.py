"""TG7 (27/12) : pavés des ruelles en arceaux (pose française traditionnelle : petits cubes de granit de 10 cm, en arcs de 1,30 m), à la place
des cellules irrégulières de creer_paves.py, qui faisaient « girafe ». Mêmes matière, instances et réglages de couleur ; le relief bombé des
pavés entre dans la normale. Avant : git lfs lock Content/HotPoint/Style/M_HP_Paves.uasset. Éditeur ouvert (MCP). Relançable."""
import unreal

MOTIF = r"""
struct FPave {
    float h(float2 i) { float3 p3 = frac(float3(i.xyx) * float3(0.1031, 0.1030, 0.0973)); p3 += dot(p3, p3.yzx + 33.33); return frac((p3.x + p3.y) * p3.z); }
    // x : hauteur du dos (0 au joint, 1 au milieu), y : hasard du pave, z : joint (0 ou 1), w : deuxieme hasard ; p en cm, px : taille d'un pixel en cm
    float4 lire(float2 p, float px) {
        const float W = 130.0, S = 10.6, R = 94.0;
        float col = floor(p.x / W), x = (frac(p.x / W) - 0.5) * W;
        float yy = p.y + R - sqrt(R*R - x*x) + 37.0 * h(float2(col, 3.0));
        yy += 1.1 * (sin(x * 0.11 + col * 2.0 + floor(yy / S) * 1.7));
        float rang = floor(yy / S), v = frac(yy / S) - 0.5;
        float a = R * asin(clamp(x / R, -0.99, 0.99));
        float u = a / (S * 1.06) + h(float2(rang, col)) ;
        float2 id = float2(floor(u) + col * 57.0, rang);
        float fu = frac(u) - 0.5, h1 = h(id + 0.5), h2 = h(id * 1.7 + 9.0);
        float2 demi = float2(S * 1.06, S) * 0.5 - 0.55 - 0.65 * float2(h1, h2);
        float r = 1.7 + 1.3 * h2;
        float2 q = abs(float2(fu * S * 1.06, v * S) - (float2(h2, h1) - 0.5) * 0.7) - demi + r;
        float d = length(max(q, 0.0)) - r + min(max(q.x, q.y), 0.0);
        d = max(d, 0.7 - (0.5 * W - abs(x)));
        float doux = max(0.35, px);
        return float4(saturate(-d / 3.2), h1, smoothstep(-doux, doux, d), h2);
    }
} V;
float px = max(length(fwidth(Pos.xy)), 0.02);
"""
COULEUR = MOTIF + r"""
float4 m = V.lire(Pos.xy, px);
float loin = smoothstep(2.0, 7.0, px);                                    // au loin : la teinte moyenne, sans fourmillement
float k = lerp(m.y, 0.5, loin);
float3 c = lerp(Couleur.rgb, Couleur2.rgb, k) * lerp(lerp(0.86, 1.10, m.w), 1.0, loin);
c = lerp(c, dot(c, 0.333).xxx * float3(1.03, 1.0, 0.955), 0.75);          // granit gris a peine chaud (les paves mauves faisaient decor de carton)
c *= lerp(1.0, 1.0 + Usure, m.x * m.x * (1.0 - loin) + 0.4 * loin);
float j = lerp(m.z, 0.24, loin);
c = lerp(c, CouleurJoint.rgb, j * 0.92);
// la pluie : pave fonce et luisant. La sortie A melange les brillances « pave » (0,55) et « joint » (0,95) : une valeur negative passe sous 0,55
float eau = saturate(Humide);
c *= lerp(1.0, 0.52, eau);
return float4(c, lerp(j, -0.98 + 0.75 * j, eau));
"""
NORMALE = MOTIF + r"""
float3 n = normalize(Nw);
if (abs(n.z) < 0.6) return n;
float2 q = Pos.xy * 0.01 / Taille;
float2 g = 0.22 * Force * saturate(1.2 / px) * (Texture2DSample(Tex, TexSampler, q).rg * 2.0 - 1.0);
float pres = 1.0 - smoothstep(0.8, 3.0, px);
if (pres > 0.01) {
    float e = max(0.5, px);
    float h0 = V.lire(Pos.xy, px).x;
    float2 b = float2(V.lire(Pos.xy + float2(e, 0), px).x - h0, V.lire(Pos.xy + float2(0, e), px).x - h0) / e;
    g -= pres * 0.95 * b;
}
return normalize(n + float3(g, 0.0));
"""
M, E, P = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
m = E.load_asset("/Game/HotPoint/Style/M_HP_Paves")
vus, pile, faits = set(), [M.get_material_property_input_node(m, p) for p in (P.MP_BASE_COLOR, P.MP_NORMAL)], []
while pile:
    n = pile.pop()
    if n is None or n.get_name() in vus:
        continue
    vus.add(n.get_name())
    if isinstance(n, unreal.MaterialExpressionCustom):
        d = str(n.get_editor_property("description"))
        if d.startswith("Pavés"):
            if "Humide" not in [str(i.get_editor_property("input_name")) for i in n.get_editor_property("inputs")]:
                avant, i = M.get_inputs_for_material_expression(m, n), unreal.CustomInput()
                i.set_editor_property("input_name", "Humide")
                n.set_editor_property("inputs", list(n.get_editor_property("inputs")) + [i])
                h = M.create_material_expression(m, unreal.MaterialExpressionCollectionParameter, -1000, 900)
                h.set_editor_property("collection", unreal.load_asset("/Game/VilleNeuve/Materiaux/MPC_VN_Meteo"))
                h.set_editor_property("parameter_name", "Humidite")
                assert M.connect_material_expressions(h, "", n, "Humide")
                assert all(a == b for a, b in zip(avant, M.get_inputs_for_material_expression(m, n))), "liaisons perdues"
            n.set_editor_property("code", COULEUR)
            faits.append("couleur")
        elif d == "TG3R relief":
            n.set_editor_property("code", NORMALE)
            faits.append("relief")
    pile += list(M.get_inputs_for_material_expression(m, n))
assert sorted(faits) == ["couleur", "relief"], faits
unreal.log_warning(f"TG7 paves {faits} erreurs {M.recompile_material(m)} {E.save_loaded_asset(m, False)}")
mi = E.load_asset("/Game/HotPoint/Style/MI_HP_Paves_Granit")
unreal.log_warning("TG7 paves couleurs " + " ".join(str([round(v, 3) for v in M.get_material_instance_vector_parameter_value(mi, c).to_tuple()[:3]]) for c in ("Couleur", "Couleur2", "CouleurJoint")))
