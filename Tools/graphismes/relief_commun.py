"""TG3 (26/12) : relief fin et brillance vivante pour les matières de la ville qui étaient parfaitement lisses (relevé : relever_matieres.py).
Un seul nœud, le même partout : grain tiré de la texture de pierre du jeu, posé selon la place dans la ville, effacé au loin.
La dose suit la matière : fort sur le mat (enduit, écorce, pavé), presque rien sur le lisse (vernis, verre, métal poli). La couleur ne change pas.
Éditeur ouvert (MCP). Relançable : les nœuds portent « TG3R » et ne sont créés qu'une fois ; ensuite seul leur code est remis.
Laissées lisses exprès : peinture et vitres des voitures, vitraux, eau, lampes."""
import unreal

M, E, P = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
GRAIN = "/Game/HotPoint/Style/Sols/T_HP_Sol_Pierre_C"
F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
# matière : (taille du grain en m, force)
CIBLES = {"/Game/VilleNeuve/Materiaux/M_VN_Base": (0.9, 1.0), "/Game/VilleNeuve/Mobilier/M_OBJ_Peint": (0.45, 0.7), "/Game/VilleNeuve/Nature/M_NAT_Ecorce": (0.5, 1.8),
          "/Game/HotPoint/Style/M_HP_Paves": (0.7, 1.3), "/Game/HotPoint/Style/M_HP_Marquage": (0.6, 0.6), "/Game/VilleNeuve/Cathedrale/M_CAT_Uni": (0.8, 0.8)}
PLAN = r"""
float3 n = normalize(Nw), a = abs(n), p = Pos * 0.01 / Taille;
float3 u = a.z > max(a.x, a.y) ? float3(1,0,0) : (a.x > a.y ? float3(0,1,0) : float3(1,0,0));
float3 v = a.z > max(a.x, a.y) ? float3(0,1,0) : float3(0,0,1);
float2 q = float2(dot(p, u), dot(p, v));
float px = max(length(fwidth(q)), 1e-5), loin = saturate(0.035 / px);
"""
NORMALE = PLAN + r"""
float dose = Force * loin * smoothstep(0.22, 0.70, Rug);
if (dose < 0.01) return n;
float e = max(0.012, px);
float h = dot(Texture2DSample(Tex, TexSampler, q).rgb, 0.333);
float2 g = float2(dot(Texture2DSample(Tex, TexSampler, q + float2(e, 0)).rgb, 0.333) - h, dot(Texture2DSample(Tex, TexSampler, q + float2(0, e)).rgb, 0.333) - h) / e;
g = clamp(g * 0.11, -0.5, 0.5) * dose;
return normalize(n - (g.x * u + g.y * v));
"""
BRILLANCE = PLAN + r"""
float moy = max(dot(Texture2DSampleLevel(Tex, TexSampler, float2(0.5, 0.5), 20.0).rgb, 0.333), 0.02);
float k = dot(Texture2DSample(Tex, TexSampler, q * 0.37 + 0.21).rgb, 0.333) / moy;
return clamp(Rug * lerp(1.0, clamp(2.0 - k, 0.75, 1.25), 0.55 * saturate(Force) * loin), 0.02, 1.0);
"""


def noeud(m, classe, x, y, **k):
    e = M.create_material_expression(m, classe, x, y)
    for a, b in k.items():
        e.set_editor_property(a, b)
    return e


def custom(m, nom, sortie, code, entrees, y):
    c = noeud(m, unreal.MaterialExpressionCustom, 900, y, description=nom, output_type=sortie, code=code)
    noms = []
    for n in entrees:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        noms.append(i)
    c.set_editor_property("inputs", noms)
    for n, (a, so) in entrees.items():
        assert M.connect_material_expressions(a, so, c, n), (nom, n)
    return c


def traiter(chemin, taille, force):
    m = E.load_asset(chemin)
    # relief dans le repère du monde : ne dépend pas du repère de texture des modèles
    m.set_editor_property("tangent_space_normal", False)
    n0, r0, rs = M.get_material_property_input_node(m, P.MP_NORMAL), M.get_material_property_input_node(m, P.MP_ROUGHNESS), M.get_material_property_input_node_output_name(m, P.MP_ROUGHNESS)
    if isinstance(n0, unreal.MaterialExpressionCustom) and str(n0.get_editor_property("description")).startswith("TG3R"):
        n0.set_editor_property("code", NORMALE)
        r0.set_editor_property("code", BRILLANCE)
        for e in M.get_inputs_for_material_expression(m, n0):
            nom = str(e.get_editor_property("desc"))
            if isinstance(e, unreal.MaterialExpressionConstant) and nom in ("taille", "force"):      # une brillance constante peut aussi être là
                e.set_editor_property("r", {"taille": taille, "force": force}[nom])
    else:
        assert n0 is None and r0 is not None, chemin + " : relief déjà là ou brillance absente"
        com = {"Pos": (noeud(m, unreal.MaterialExpressionWorldPosition, 500, 1500), ""), "Nw": (noeud(m, unreal.MaterialExpressionVertexNormalWS, 500, 1600), ""),
               "Tex": (noeud(m, unreal.MaterialExpressionTextureObject, 500, 1700, texture=E.load_asset(GRAIN)), ""),
               "Taille": (noeud(m, unreal.MaterialExpressionConstant, 500, 1850, r=taille, desc="taille"), ""),
               "Force": (noeud(m, unreal.MaterialExpressionConstant, 500, 1950, r=force, desc="force"), ""), "Rug": (r0, rs)}
        assert M.connect_material_property(custom(m, "TG3R relief", F3, NORMALE, com, 1500), "", P.MP_NORMAL)
        assert M.connect_material_property(custom(m, "TG3R brillance", F1, BRILLANCE, com, 1800), "", P.MP_ROUGHNESS)
    return M.recompile_material(m), E.save_loaded_asset(m, False)


for chemin, (taille, force) in CIBLES.items():
    unreal.log_warning("TG3R %s : erreurs %s, enregistree %s" % ((chemin,) + tuple(traiter(chemin, taille, force))))
unreal.log_warning("TG3R FINI")
