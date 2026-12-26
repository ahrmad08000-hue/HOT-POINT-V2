"""TG4. Relief du bâti et de la végétation, à relancer après les scripts des matières de base.
Une carte linéaire par famille, projection en centimètres monde, sans dépendance aux UV.
Les nœuds TG3R sont repris sur place. Lancer poser_grains.py dans l'éditeur."""
import unreal

M, E, P = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
GRAIN = "/Game/HotPoint/Style/Grain/T_HP_"
F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
# matière : (taille du grain en m, force)
CIBLES = {"/Game/VilleNeuve/Materiaux/M_VN_Base": (0.9, 1.0), "/Game/VilleNeuve/Mobilier/M_OBJ_Peint": (0.45, 0.7), "/Game/VilleNeuve/Nature/M_NAT_Ecorce": (0.6, 1.35),
          "/Game/HotPoint/Style/M_HP_Paves": (0.7, 1.3), "/Game/HotPoint/Style/M_HP_Marquage": (0.6, 0.6), "/Game/VilleNeuve/Cathedrale/M_CAT_Uni": (0.8, 0.8)}
CIBLES.update({
    "/Game/VilleNeuve/Facades/Vitrines/M_Vitrine_TM7": (0.32, 0.34),
    "/Game/VilleNeuve/Cathedrale/M_CAT_Tenture": (0.22, 0.54),
    "/Game/VilleNeuve/Cathedrale/M_CAT_Medaillon": (0.24, 0.48),
    "/Game/VilleNeuve/Cathedrale/M_CAT_Rose": (0.77, 0.28),
    "/Game/VilleNeuve/Cathedrale/M_CAT_Vitrail": (0.77, 0.28),
    "/Game/VilleNeuve/Mobilier/M_OBJ_Eau": (1.55, 0.42),
})
PLAN = r"""
float3 n = normalize(Nw), a = abs(n), p = Pos * 0.01 / Taille;
float3 u = a.z > max(a.x, a.y) ? float3(1,0,0) : (a.x > a.y ? float3(0,1,0) : float3(1,0,0));
float3 v = a.z > max(a.x, a.y) ? float3(0,1,0) : float3(0,0,1);
float2 q = float2(dot(p, u), dot(p, v));
float px = max(length(fwidth(q)), 1e-5), loin = saturate(0.035 / px);
"""
NORMALE = PLAN + r"""
float dose = 0.39 * Force * loin * smoothstep(0.18, 0.64, Rug);
float2 pente = Texture2DSample(Tex, TexSampler, q).rg * 2.0 - 1.0;
return normalize(n + dose * (u*pente.x + v*pente.y));
"""
BRILLANCE = PLAN + r"""
float rugosite = Texture2DSample(Tex, TexSampler, q).b - 0.5;
return clamp(Rug + rugosite * 0.32 * saturate(Force) * loin * smoothstep(0.1, 0.45, Rug), 0.025, 1.0);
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
    eau = chemin.endswith("_Eau")
    poli = eau or chemin.endswith(("_Rose", "_Vitrail", "_Medaillon", "_TM7"))
    tex = E.load_asset(GRAIN + ("Vernis" if poli else "Ecorce" if "Ecorce" in chemin else "Enduit"))
    normale, brillance = NORMALE, BRILLANCE
    if poli:
        normale = normale.replace("smoothstep(0.18, 0.64, Rug)", "0.68")
        brillance = brillance.replace("smoothstep(0.1, 0.45, Rug)", "0.32")
    if eau:
        # Les reflets suivent les jets et les bassins des fontaines.
        decalage = "q += float2(0.036, lerp(0.021, 0.28, abs(v.z))) * Temps;"
        normale = normale.replace("float px", decalage + "\nfloat px")
        brillance = brillance.replace("float px", decalage + "\nfloat px")
    assert tex, chemin
    type_tex = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    # relief dans le repère du monde : ne dépend pas du repère de texture des modèles
    m.set_editor_property("tangent_space_normal", False)
    n0, r0, rs = M.get_material_property_input_node(m, P.MP_NORMAL), M.get_material_property_input_node(m, P.MP_ROUGHNESS), M.get_material_property_input_node_output_name(m, P.MP_ROUGHNESS)
    if isinstance(n0, unreal.MaterialExpressionCustom) and str(n0.get_editor_property("description")).startswith("TG3R"):
        n0.set_editor_property("code", normale)
        r0.set_editor_property("code", brillance)
        for e in M.get_inputs_for_material_expression(m, n0):
            if isinstance(e, unreal.MaterialExpressionTextureObject):
                e.set_editor_property("texture", tex)
                e.set_editor_property("sampler_type", type_tex)
            nom = str(e.get_editor_property("desc"))
            if isinstance(e, unreal.MaterialExpressionConstant) and nom in ("taille", "force"):      # une brillance constante peut aussi être là
                e.set_editor_property("r", {"taille": taille, "force": force}[nom])
    else:
        assert n0 is None and r0 is not None, chemin + " : relief déjà là ou brillance absente"
        com = {"Pos": (noeud(m, unreal.MaterialExpressionWorldPosition, 500, 1500), ""), "Nw": (noeud(m, unreal.MaterialExpressionVertexNormalWS, 500, 1600), ""),
               "Tex": (noeud(m, unreal.MaterialExpressionTextureObject, 500, 1700, texture=tex, sampler_type=type_tex), ""),
               "Taille": (noeud(m, unreal.MaterialExpressionConstant, 500, 1850, r=taille, desc="taille"), ""),
               "Force": (noeud(m, unreal.MaterialExpressionConstant, 500, 1950, r=force, desc="force"), ""), "Rug": (r0, rs)}
        if eau:
            com["Temps"] = (noeud(m, unreal.MaterialExpressionTime, 500, 2070), "")
        assert M.connect_material_property(custom(m, "TG3R relief", F3, normale, com, 1500), "", P.MP_NORMAL)
        assert M.connect_material_property(custom(m, "TG3R brillance", F1, brillance, com, 1800), "", P.MP_ROUGHNESS)
    erreurs = M.recompile_material(m)
    if erreurs:
        raise RuntimeError((chemin, list(erreurs)))
    if not E.save_loaded_asset(m, False):
        raise RuntimeError(chemin)


for chemin, (taille, force) in CIBLES.items():
    traiter(chemin, taille, force)
    unreal.log_warning("TG4 relief " + chemin)
