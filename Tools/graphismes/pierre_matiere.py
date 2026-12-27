"""TG1 : grain de pierre peint dans M_FAC_Stylise (toutes les façades du kit), ajouté au bout du graphe existant, dans l'éditeur ouvert.

La couleur calculée par la matière est multipliée par la texture peinte (ramenée à une moyenne de 1 : la teinte de l'immeuble ne change
pas), sur les surfaces mates seulement (enduit, pierre, pavés) : sommets d'alpha (rugosité) supérieur à 0,7. Deux échelles : 2,4 m et 9 m.
Relançable : les nœuds ajoutés portent la description « TG1 », ils sont ôtés avant d'être remis. PIERRE : la texture (remplaçable)."""
import unreal

M, E = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
CHEMIN, PIERRE = "/Game/VilleNeuve/Facades/M_FAC_Stylise", "/Game/HotPoint/Style/Sols/T_HP_Sol_Pierre_C"
CODE = r"""
// surfaces mates : enduit et pierre ; pavés (zone 0,03 dans UV1) : grain plus léger
float m = saturate((Rug - 0.70) * 10.0) * ((Zone > 0.9 || (Rug > 0.835 && Rug < 0.865)) ? 0.0 : 1.0);     // TG7 : la toile des stores n'est pas de la pierre
m = max(m * 0.62, (Zone > 0.015 && Zone < 0.06) ? 0.75 : 0.0);
float3 a = Texture2DSample(Tex, TexSampler, UV / 2.4).rgb;
float b = dot(Texture2DSample(Tex, TexSampler, UV / 11.0 + 0.37).rgb, 0.333);
float3 moy = max(Texture2DSampleLevel(Tex, TexSampler, float2(0.5, 0.5), 20.0).rgb, 0.02);
float l = dot(a, 0.333) / dot(moy, 0.333);
float g = b / dot(moy, 0.333);
// TG7 (27/12) : l'enduit peint reste calme (a 60 %, il faisait « moquette ») ; la pierre garde plus de grain
float enduit = (Zone > 0.4 && Zone < 0.6) ? 1.0 : 0.0;
float3 k = lerp(1.0, l, lerp(0.34, 0.13, enduit)) * lerp(1.0, g, lerp(0.34, 0.20, enduit)) * lerp(float3(0.96, 0.98, 1.05), float3(1.06, 1.0, 0.90), saturate(g * 1.6 - 1.1));
// pluie : pavés, dalles et bordures foncent (Humidite, réglée par le ciel du jeu)
float sol = (Zone > 0.015 && Zone < 0.06) ? saturate(Humide) : 0.0;
return C * lerp(1.0, clamp(k, 0.6, 1.4), m) * lerp(1.0, 0.58, sol);
"""


def relier_zone(m, c):
    uv1 = M.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, 100, 600)
    uv1.set_editor_property("coordinate_index", 1)
    r = M.create_material_expression(m, unreal.MaterialExpressionComponentMask, 250, 600)
    for n, v in (("r", True), ("g", False), ("b", False), ("a", False)):
        r.set_editor_property(n, v)
    assert M.connect_material_expressions(uv1, "", r, "") and M.connect_material_expressions(r, "", c, "Zone")


def ajouter_entree(c, nom):
    i = unreal.CustomInput()
    i.set_editor_property("input_name", nom)
    c.set_editor_property("inputs", list(c.get_editor_property("inputs")) + [i])


CODE_RUG = r"""
// sol mouillé : reflets nets dans les creux, plus doux ailleurs ; sec : inchangé
float sol = (Zone > 0.015 && Zone < 0.06) ? saturate(Humide) : 0.0;
float g = dot(Texture2DSample(Tex, TexSampler, UV / 5.0 + 0.13).rgb, 0.333) / max(dot(Texture2DSampleLevel(Tex, TexSampler, float2(0.5, 0.5), 20.0).rgb, 0.333), 0.02);
return lerp(R, lerp(0.10, 0.34, saturate((g - 0.80) * 2.5)), sol);
"""


def humide(m, y):
    h = M.create_material_expression(m, unreal.MaterialExpressionCollectionParameter, 100, y)
    h.set_editor_property("collection", E.load_asset("/Game/VilleNeuve/Materiaux/MPC_VN_Meteo"))
    h.set_editor_property("parameter_name", "Humidite")
    return h


def mouiller(m, c):
    """Ajoute la pluie : entrée Humide de la couleur, et un nœud au bout de la rugosité."""
    if "Humide" not in [str(i.get_editor_property("input_name")) for i in c.get_editor_property("inputs")]:
        ajouter_entree(c, "Humide")
        assert M.connect_material_expressions(humide(m, 750), "", c, "Humide")
    prop = unreal.MaterialProperty.MP_ROUGHNESS
    fin, sortie = M.get_material_property_input_node(m, prop), M.get_material_property_input_node_output_name(m, prop)
    if isinstance(fin, unreal.MaterialExpressionCustom) and str(fin.get_editor_property("description")).startswith("TG1"):
        fin.set_editor_property("code", CODE_RUG)
        return
    r = M.create_material_expression(m, unreal.MaterialExpressionCustom, 400, 900)
    r.set_editor_property("description", "TG1 sol mouille")
    r.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    r.set_editor_property("code", CODE_RUG)
    entrees = []
    for n in ("R", "UV", "Tex", "Zone", "Humide"):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        entrees.append(i)
    r.set_editor_property("inputs", entrees)
    uv = M.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, 100, 900)
    t = M.create_material_expression(m, unreal.MaterialExpressionTextureObject, 100, 1000)
    t.set_editor_property("texture", E.load_asset(PIERRE))
    for a, so, n in ((fin, sortie, "R"), (uv, "", "UV"), (t, "", "Tex"), (humide(m, 1100), "", "Humide")):
        assert M.connect_material_expressions(a, so, r, n), n
    relier_zone(m, r)
    assert M.connect_material_property(r, "", prop)


def main():
    m = E.load_asset(CHEMIN)
    prop = unreal.MaterialProperty.MP_BASE_COLOR
    fin, sortie = M.get_material_property_input_node(m, prop), M.get_material_property_input_node_output_name(m, prop)
    if isinstance(fin, unreal.MaterialExpressionCustom) and str(fin.get_editor_property("description")).startswith("TG1"):
        fin.set_editor_property("code", CODE)
        noms = [str(i.get_editor_property("input_name")) for i in fin.get_editor_property("inputs")]
        if "Zone" not in noms:                                # premier passage du 25/12 : sans la zone
            i = unreal.CustomInput()
            i.set_editor_property("input_name", "Zone")
            liste = list(fin.get_editor_property("inputs")) + [i]
            anciennes = M.get_inputs_for_material_expression(m, fin)
            fin.set_editor_property("inputs", liste)
            relier_zone(m, fin)
            assert all(a == b for a, b in zip(anciennes, M.get_inputs_for_material_expression(m, fin))), "liaisons perdues"
        t = next(e for e in M.get_inputs_for_material_expression(m, fin) if isinstance(e, unreal.MaterialExpressionTextureObject))
        t.set_editor_property("texture", E.load_asset(PIERRE))
    else:
        c = M.create_material_expression(m, unreal.MaterialExpressionCustom, 400, 0)
        c.set_editor_property("description", "TG1 pierre peinte")
        c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        c.set_editor_property("code", CODE)
        entrees = []
        for n in ("C", "Rug", "UV", "Tex", "Zone"):
            i = unreal.CustomInput()
            i.set_editor_property("input_name", n)
            entrees.append(i)
        c.set_editor_property("inputs", entrees)
        s = M.create_material_expression(m, unreal.MaterialExpressionVertexColor, 100, 200)
        uv = M.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, 100, 350)
        t = M.create_material_expression(m, unreal.MaterialExpressionTextureObject, 100, 450)
        t.set_editor_property("texture", E.load_asset(PIERRE))
        for a, so, n in ((fin, sortie, "C"), (s, "A", "Rug"), (uv, "", "UV"), (t, "", "Tex")):
            assert M.connect_material_expressions(a, so, c, n), n
        relier_zone(m, c)
        assert M.connect_material_property(c, "", prop)
    mouiller(m, M.get_material_property_input_node(m, prop))
    M.recompile_material(m)
    E.save_loaded_asset(m, False)
    unreal.log_warning("TG1 matière : pierre peinte posée")


main()
