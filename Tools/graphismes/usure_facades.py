"""TG1 (26/12, créateur : « pas assez naturel ») : murs vieillis de toutes les façades du kit (M_FAC_Stylise). Éditeur ouvert (MCP).
Avant : chaque pièce de 3 m portait le même grain, sans relief. Maintenant le dessin suit la position dans la ville (deux murs
voisins diffèrent, aucun raccord entre pièces) : taches larges, coulures de pluie, enduit et pierre en relief, blanc des moulures sali.
La couleur moyenne du mur ne change pas (le créateur n'a pas encore tranché sur les teintes). À lancer après pierre_matiere.py ;
relançable : ses nœuds portent « TG1U » et ne sont créés qu'une fois (ensuite, seul leur code est remis)."""
import unreal

M, E = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
CHEMIN, PIERRE = "/Game/VilleNeuve/Facades/M_FAC_Stylise", "/Game/HotPoint/Style/Sols/T_HP_Sol_Pierre_C"
P = unreal.MaterialProperty
F1, F2, F3 = (getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % k) for k in (1, 2, 3))

REPERE = r"""
// place sur le mur, en mètres : le long de la façade et la hauteur (l'axe vient de l'instance : précis à 2 km du centre)
float3 n = normalize(Nw), x = normalize(Ax), y = normalize(Ay), p = Pos * 0.01;
if (abs(n.z) > 0.7) return float2(dot(p, x), dot(p, y));
return float2(abs(dot(n, x)) > 0.7 ? dot(p, y) : dot(p, x), p.z);
"""
COULEUR = r"""
// TG7 (27/12) : l'ombre peinte du kit tirait au violet (cadres et tableaux des fenetres mauves) : ramenee a une ombre de pierre neutre
float mn = min(C.r, C.b), vio = mn / max(C.g, 1e-4);
if (Zone < 0.01 && vio > 1.0) { float v = saturate((1.50 - vio) * 6.0); C.g = lerp(C.g, mn * 0.985, v); C.b = lerp(C.b, C.b * 0.93, v); }
if (Zone > 0.015 && Zone < 0.06) C = lerp(C, dot(C, 0.333).xxx * float3(1.04, 1.0, 0.94), 0.72);      // TG7 : paves et dalles de granit, plus mauves
float enduit = (Zone > 0.4 && Zone < 0.6) ? 1.0 : 0.0;
C = lerp(C, dot(C, float3(0.30, 0.59, 0.11)).xxx * float3(1.03, 1.0, 0.95), 0.15 * enduit);      // TG7 : les grands pignons orange et verts sautaient aux yeux
float moy = max(dot(Texture2DSampleLevel(Tex, TexSampler, float2(0.5, 0.5), 20.0).rgb, 0.333), 0.02);
float mat = saturate((Rug - 0.66) * 25.0) * ((Zone > 0.015 && Zone < 0.06) ? 0.0 : 1.0) * ((Zone > 0.9 || (Rug > 0.835 && Rug < 0.865)) ? 0.0 : 1.0);     // TG7 : ni la toile des stores (elle avait un grain de pierre), ni la peinture des volets
     // ni vitre, ni peinture, ni métal, ni pavés
float mur = saturate((Rug - 0.76) * 20.0);
float t1 = dot(Texture2DSample(Tex, TexSampler, UV / 23.0 + 0.31).rgb, 0.333) / moy;
float t2 = dot(Texture2DSample(Tex, TexSampler, UV / 6.7 + 0.77).rgb, 0.333) / moy;
float tache = clamp(0.55 * t1 + 0.45 * t2, 0.6, 1.4);
// coulures : bruit très étiré en hauteur, seulement là où une tache large est sombre
float c1 = dot(Texture2DSample(Tex, TexSampler, float2(UV.x / 1.9, UV.y / 31.0)).rgb, 0.333) / moy;
float c2 = dot(Texture2DSample(Tex, TexSampler, float2(UV.x / 0.6 + 0.4, UV.y / 17.0)).rgb, 0.333) / moy;
float coulure = saturate((1.02 - 0.6 * c1 - 0.4 * c2) * 3.5) * saturate((1.12 - t1) * 3.0);
float dose = mat * lerp(0.7, 1.3, saturate(Sal));
float3 k = lerp(1.0, tache, lerp(0.34, 0.20, enduit) * dose);
k *= lerp(float3(1.0, 1.0, 1.0), float3(0.66, 0.645, 0.61), coulure * dose * lerp(0.55, 0.85, mur));
k *= lerp(float3(0.985, 1.0, 1.02), float3(1.025, 1.0, 0.96), saturate(t2 - 0.5));
return C * lerp(1.0, k * 1.05, mat);
"""
NORMALE = r"""
// relief : la pente de la texture de pierre, à deux tailles, dans le repère du monde puis ramenée à celui de la surface
float mat = saturate((Rug - 0.66) * 25.0) * ((Zone > 0.015 && Zone < 0.06) ? 0.0 : 1.0) * ((Zone > 0.9 || (Rug > 0.835 && Rug < 0.865)) ? 0.0 : 1.0);     // TG7 : ni la toile des stores (elle avait un grain de pierre), ni la peinture des volets

float px = max(length(fwidth(UV)), 1e-4);
float loin = saturate(0.030 / px);
if (mat * loin < 0.01) return N0;
float3 n = normalize(Nw), x = normalize(Ax), y = normalize(Ay);
float3 u = abs(n.z) > 0.7 ? x : (abs(dot(n, x)) > 0.7 ? y : x);
float3 v = abs(n.z) > 0.7 ? y : float3(0, 0, 1);
float e = max(0.012, px);
float2 g = 0;
for (int i = 0; i < 2; i++) {
    float t = i == 0 ? 2.4 : 0.8, a = i == 0 ? 0.011 : 0.004;      // TG7 : avant 0,030 et 0,010 : la pierre taillee avait l'air d'un crepi
    float h0 = dot(Texture2DSample(Tex, TexSampler, UV / t).rgb, 0.333);
    g += a * float2(dot(Texture2DSample(Tex, TexSampler, (UV + float2(e, 0)) / t).rgb, 0.333) - h0,
                    dot(Texture2DSample(Tex, TexSampler, (UV + float2(0, e)) / t).rgb, 0.333) - h0) / e;
}
g = clamp(g, -0.6, 0.6) * mat * loin;
float3 pente = mul(Parameters.TangentToWorld, -(g.x * u + g.y * v));
return normalize(N0 + float3(pente.xy, 0.0));
"""


def custom(m, nom, sortie, code, entrees, x, y):
    c = M.create_material_expression(m, unreal.MaterialExpressionCustom, x, y)
    c.set_editor_property("description", nom)
    c.set_editor_property("output_type", sortie)
    c.set_editor_property("code", code)
    noms = []
    for n in entrees:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        noms.append(i)
    c.set_editor_property("inputs", noms)
    for n, (a, so) in entrees.items():
        assert M.connect_material_expressions(a, so, c, n), (nom, n)
    return c


def bout(m, prop):
    return M.get_material_property_input_node(m, prop), M.get_material_property_input_node_output_name(m, prop)


def deja(e):
    return isinstance(e, unreal.MaterialExpressionCustom) and str(e.get_editor_property("description")).startswith("TG1U")


def main():
    m = E.load_asset(CHEMIN)
    (c0, sc), (n0, sn) = bout(m, P.MP_BASE_COLOR), bout(m, P.MP_NORMAL)
    if deja(c0):
        c0.set_editor_property("code", COULEUR)
        n0.set_editor_property("code", NORMALE)
        rep = next(e for e in M.get_inputs_for_material_expression(m, c0) if deja(e))
        rep.set_editor_property("code", REPERE)
    else:
        def neuf(cl, y, **k):
            e = M.create_material_expression(m, cl, 700, y)
            for a, b in k.items():
                e.set_editor_property(a, b)
            return e

        def axe(v, y):
            k = neuf(unreal.MaterialExpressionConstant3Vector, y, constant=unreal.LinearColor(*v, 1.0))
            t = neuf(unreal.MaterialExpressionTransform, y + 60, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,
                     transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
            assert M.connect_material_expressions(k, "", t, "")
            return t
        ax, ay = axe((1, 0, 0), 1300), axe((0, 1, 0), 1500)
        nw = neuf(unreal.MaterialExpressionVertexNormalWS, 1700)
        pos = neuf(unreal.MaterialExpressionWorldPosition, 1800)
        som = neuf(unreal.MaterialExpressionVertexColor, 1900)
        uv1 = neuf(unreal.MaterialExpressionTextureCoordinate, 2000, coordinate_index=1)
        zone = neuf(unreal.MaterialExpressionComponentMask, 2060, r=True, g=False, b=False, a=False)
        assert M.connect_material_expressions(uv1, "", zone, "")
        sal = neuf(unreal.MaterialExpressionPerInstanceCustomData, 2150, data_index=6, const_default_value=0.5)
        tex = neuf(unreal.MaterialExpressionTextureObject, 2250, texture=E.load_asset(PIERRE))
        rep = custom(m, "TG1U repere", F2, REPERE, {"Nw": (nw, ""), "Ax": (ax, ""), "Ay": (ay, ""), "Pos": (pos, "")}, 950, 1500)
        c = custom(m, "TG1U usure", F3, COULEUR, {"C": (c0, sc), "Rug": (som, "A"), "Zone": (zone, ""), "Sal": (sal, ""), "UV": (rep, ""), "Tex": (tex, "")}, 1250, 0)
        n = custom(m, "TG1U relief", F3, NORMALE, {"N0": (n0, sn), "Rug": (som, "A"), "Zone": (zone, ""), "UV": (rep, ""), "Tex": (tex, ""),
                                                    "Nw": (nw, ""), "Ax": (ax, ""), "Ay": (ay, "")}, 1250, 700)
        assert M.connect_material_property(c, "", P.MP_BASE_COLOR) and M.connect_material_property(n, "", P.MP_NORMAL)
    erreurs = M.recompile_material(m)
    unreal.log_warning("TG1 usure : erreurs %s, instructions %s, enregistree %s" % (
        erreurs, M.get_statistics(m).get_editor_property("num_pixel_shader_instructions"), E.save_loaded_asset(m, False)))


main()
