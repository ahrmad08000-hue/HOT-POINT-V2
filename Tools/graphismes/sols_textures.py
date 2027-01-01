"""T10 (19/12), étape B : sols peints. À exécuter dans l'éditeur ouvert (MCP, execute_python).

Importe les textures de ChatGPT (préparées par preparer_textures_sol.py) dans /Game/HotPoint/Style/Sols et refait, SUR PLACE, le contenu de
M_HP_Sol (la carte s'en sert : ni la matière ni ses instances ne sont effacées). La teinte reste celle de l'instance ; la texture
apporte grain, relief et brillance. Coordonnées du monde (aucun raccord), face du dessus ou côtés selon la normale ; pour le bitume,
l'herbe et la pierre, deux poses tournées se mélangent par un bruit doux (la répétition ne se voit plus) ; pluie : sol sombre, luisant, flaques.
Remplace Tools/style/creer_sols.py (aplats du 13/11).
"""
import unreal

SOURCES = "D:/Hot Point/HorsProjet/codex_images/textures_sol/"
STYLE, SOLS = "/Game/HotPoint/Style", "/Game/HotPoint/Style/Sols"
M, E = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
NOMS = {"bitume": "Bitume", "trottoir": "Trottoir", "dalle": "Dalle", "herbe": "Herbe", "pierre_bordure": "Pierre"}

CODE = r"""
struct FB {
    float h(float2 i) { i = fmod(i, 4096.0); return frac(sin(dot(i, float2(12.9898, 78.233))) * 43758.5453); }
    float n(float2 x) { float2 i = floor(x), f = frac(x); float2 u = f*f*(3.0-2.0*f);
        return lerp(lerp(h(i), h(i+float2(1,0)), u.x), lerp(h(i+float2(0,1)), h(i+float2(1,1)), u.x), u.y); }
} B;
float3 N = normalize(Vn.xyz);
float plat = step(0.6, abs(N.z));
float2 cote = normalize(float2(-N.y, N.x) + 1e-4);
float2 p = plat > 0.5 ? Pos.xy : float2(dot(Pos.xy, cote), Pos.z);
float2 uv = p / max(Taille, 1.0);
float3 c1 = Texture2DSample(TexC, TexCSampler, uv).rgb;
float3 r1 = Texture2DSample(TexR, TexRSampler, uv).rgb;
r1.xy = r1.xy * 2.0 - 1.0;
if (Melange > 0.5)
{
    const float ca = 0.7986, sa = 0.6018;
    float2 uv2 = float2(ca*uv.x - sa*uv.y, sa*uv.x + ca*uv.y) * 0.83 + 0.37;
    float3 c2 = Texture2DSample(TexC, TexCSampler, uv2).rgb;
    float3 r2 = Texture2DSample(TexR, TexRSampler, uv2).rgb;
    r2.xy = r2.xy * 2.0 - 1.0;
    r2.xy = float2(ca*r2.x + sa*r2.y, -sa*r2.x + ca*r2.y);
    float m = smoothstep(0.35, 0.65, B.n(p / (Taille * 0.9) + 17.0));
    c1 = lerp(c1, c2, m); r1 = lerp(r1, r2, m);
}
// grandes variations douces (usure, poussière) : 2 échelles
float g = B.n(p / max(TailleVariation, 1.0)) * 0.65 + B.n(p / max(TailleVariation * 0.31, 1.0) + 31.0) * 0.35;
// Coups de brosse larges : aplats de couleur et details discrets, sans modifier
// la geographie des flaques. Les teintes vertes identifient le gazon du parc.
float feuille = smoothstep(0.10, 0.40, (Couleur.g - Couleur.r) / max(Couleur.g, 0.01));
float asphalte = (1.0 - smoothstep(0.105, 0.20, Couleur.r)) * (1.0 - feuille);
float tache = smoothstep(0.23, 0.80, g);
float3 c = lerp(Couleur.rgb, Couleur2.rgb, tache * Variation);
c *= lerp(float3(1,1,1), float3(1.10,1.10,1.06), asphalte);   // 26/12 : plus de bleu violet (« plus naturel »)
c = lerp(c, lerp(float3(0.058,0.086,0.026),float3(0.118,0.152,0.044),tache), feuille);   // TG7 : le vert des brins (il tirait au bleu : on voyait un tapis sous l'herbe)   // 26/12 (TG1 B) : moins fluo (avant : 0.19 et 0.435 de vert)
// La nuit, l'herbe ne reste pas vert vif sous la lune : sombre et bleutee.
c *= lerp(float3(1,1,1), float3(0.30,0.36,1.00), feuille * saturate(Nuit));
float detailPeint = lerp(0.65, 0.40, max(asphalte, feuille));
c *= lerp(1.0, saturate(c1) * 2.0, Detail * detailPeint);
// La route a vecu (26/12). Route.x : distance a l'axe [m], Route.y : demi-largeur [m], 0 a un carrefour (sol.py, route_uv).
float poliRoue = 0.0;
if (Traces > 0.5)
{
    float2 m = p * 0.01;
    float px = max(length(fwidth(m)), 0.002);
    float large = B.n(m / 31.0 + 3.0), moyen = B.n(m / 7.3 + 19.0), petit = B.n(m / 1.7 + 41.0);
    c *= lerp(0.70, 1.26, 0.55*large + 0.45*moyen);                                                     // goudron passe ou plus neuf
    c = lerp(c, c * float3(1.06, 1.02, 0.95), 0.5 * smoothstep(0.45, 0.8, moyen));                      // poussiere
    // craquelures (TG7, 27/12) : un faiencage tres fin (mailles de 28 cm, traits de 2 a 4 mm, a peine plus sombre), par petites plaques
    // usees seulement. Avant : de longs traits noirs tous les metres, visibles de loin, l'air dessines au feutre.
    float vieux = smoothstep(0.66, 0.82, B.n(m / 4.6 + 77.0)) * smoothstep(0.35, 0.70, B.n(m / 23.0 + 5.0));
    float fis = 0.0;
    if (vieux > 0.01 && px < 0.02)
    {
        float2 q = (m + 0.05 * float2(moyen + petit, B.n(m / 0.21 + 23.0) + petit)) / 0.28, qi = floor(q), qf = frac(q), mg = 0, mr = 0;
        float mini = 8.0;
        for (int j1 = -1; j1 <= 1; j1++) for (int i1 = -1; i1 <= 1; i1++)
        {
            float2 v = float2(i1, j1), r = v + float2(B.h(qi + v), B.h(qi + v + 57.0)) - qf;
            if (dot(r, r) < mini) { mini = dot(r, r); mr = r; mg = v; }
        }
        float ecart = 8.0;
        for (int j2 = -2; j2 <= 2; j2++) for (int i2 = -2; i2 <= 2; i2++)
        {
            float2 v = mg + float2(i2, j2), r = v + float2(B.h(qi + v), B.h(qi + v + 57.0)) - qf;
            if (dot(mr - r, mr - r) > 1e-4) ecart = min(ecart, dot(0.5 * (mr + r), normalize(r - mr)));
        }
        ecart *= 0.28;                                                                                  // en metres
        float trait = 0.0022 * smoothstep(0.25, 0.60, B.n(m / 0.33 + 11.0));
        fis = (1.0 - smoothstep(trait, trait + 0.002 + px, ecart)) * step(0.0003, trait) * saturate(0.006 / px) * vieux;
    }
    c *= lerp(1.0, 0.66, fis);
    float w = 1.0 - Route.y, d = abs(Route.x);          // Unreal retourne la 2e coordonnee a l'import (1 - v) : lu dans SM_VN_Sol_11 le 28/12
    // DA10 (01/01) : 0.93 et un fond poli, la moyenne d'une voie ; sans eux le carrefour se lisait comme un grand rectangle plus clair
    if (w <= 1.0) { float gomme = smoothstep(0.42, 0.74, B.n(m / 3.1 + 29.0) * 0.6 + B.n(m / 8.7 + 51.0) * 0.4); poliRoue = max(0.55 * gomme, 0.22); c *= 0.93 * lerp(1.0, 0.80, gomme); }
    if (w > 1.0)
    {
        float milieu = w > 15.5 ? w - 12.0 : 0.0;                                                       // terre-plein
        float voie = w > 15.5 ? 4.0 : (w > 8.9 ? (w > 11.5 ? 4.0 : 4.5) : (w > 7.5 ? 4.0 : w));
        float dv = max(d - milieu, 0.0);
        float x = abs(frac(dv / voie) - 0.5) * voie;                                                    // distance au milieu de la voie
        float force = lerp(0.35, 1.0, B.n(m / 19.0 + 9.0)) * step(milieu, d);
        poliRoue = (1.0 - smoothstep(0.16, 0.50, abs(x - 0.80 + 0.10*(moyen - 0.5)))) * force;
        c *= lerp(1.0, 0.85, poliRoue);                                                                // 28/12 : 0,68 faisait de grandes trainees floues
        c *= lerp(1.0, 0.90, (1.0 - smoothstep(0.05, 0.42, x)) * force * smoothstep(0.35, 0.75, petit)); // huile au milieu
        // le joint de pose de l'enrobe, au bord de chaque voie : un filet de bitume, interrompu, qui ondule de 3 cm
        float ds = Route.x < 0.0 ? -dv : dv;                                                            // un seul trait par bord de voie (deux : l'air d'un derapage)
        float jv = abs((frac(ds / voie + 0.5) - 0.5) * voie - 0.16 + 0.05*(petit - 0.5));
        float joint = (1.0 - smoothstep(0.006, 0.014 + px, jv)) * saturate(0.02 / px) * smoothstep(0.42, 0.58, B.n(m / 5.3 + 63.0)) * step(milieu + 1.0, d) * step(d, w - 1.0);
        c *= lerp(1.0, 0.62, joint);
        float bord = w - d + 0.35*(petit - 0.5);
        c = lerp(c, c * float3(0.66, 0.62, 0.55), (1.0 - smoothstep(0.10, 1.10, bord)) * lerp(0.55, 1.0, moyen));   // bord sali
        // TG7 : le caniveau de beton, 38 cm le long de la bordure, gris clair, tache, avec son joint
        float reel = w - d;
        float can = (1.0 - smoothstep(0.375, 0.385 + px, reel)) * step(0.0, reel);
        float3 beton = float3(0.155, 0.150, 0.138) * lerp(0.70, 1.12, 0.6*petit + 0.4*moyen) * lerp(1.0, 0.62, smoothstep(0.45, 0.85, B.n(m / 3.7 + 83.0)));
        c = lerp(c, beton, can * 0.92);
        c *= lerp(1.0, 0.50, (1.0 - smoothstep(0.008, 0.016 + px, abs(reel - 0.38))) * saturate(0.03 / px));
    }
}
if (Joints > 0.5)
{
    float2 d = abs(frac(p / max(PasJoints, 1.0) + 0.5) - 0.5) * PasJoints;
    float dj = plat > 0.5 ? min(d.x, d.y) : d.x;
    c = lerp(c, c * CouleurJoints.rgb, 1.0 - smoothstep(LargeurJoints * 0.5, LargeurJoints * 0.5 + 0.6, dj));
}
float rug = saturate(Rugosite + (r1.z - 0.5) * ContrasteRug + (g - 0.5) * 0.12);
// Les grandes plaques polies accrochent le soleil rasant. La pierre verticale et
// le gazon restent diffus. Le grain fin ne doit pas morceler les reflets lointains.
float eau = saturate(Humide);
float solDur = plat * saturate(Flaques);
float poli = smoothstep(0.26, 0.80, 0.72*g + 0.28*c1.g);
float grain = saturate(0.5 + 2.8*(r1.z - 0.5));
rug -= 0.10 * poliRoue;
rug = lerp(rug, clamp(rug - 0.055 - 0.17*poli + 0.09*(grain-0.5), 0.34, 0.96), solDur);
float flaque = 0.0;
float film = 0.0;
if (eau > 0.001 && solDur > 0.0)
{
    // Eau retenue dans les creux. Les deux echelles et les granulats cassent les bords.
    float creux = 0.64*B.n(p / 265.0 + 7.0) + 0.25*B.n(p / 61.0 - 4.0) + 0.11*grain;
    float niveau = creux - lerp(0.91, 0.54, eau);
    flaque = smoothstep(-0.035, 0.085, niveau) * solDur * eau;
    film = eau * solDur * (0.50 + 0.50*smoothstep(-0.42, 0.04, niveau));
}
c *= lerp(1.0, lerp(0.70, 0.49, film), eau);
rug = lerp(rug, rug * 0.57, eau);
rug = lerp(rug, 0.18 + 0.08*grain, film);
rug = lerp(rug, 0.065 + 0.045*grain, flaque);
float2 n2 = r1.xy * Relief * lerp(0.74, 0.47, max(asphalte,feuille)) * (1.0 - 0.22*solDur) * (1.0 - 0.56*film) * (1.0 - 0.97*flaque);
float3 t = plat > 0.5 ? float3(1, 0, 0) : float3(cote, 0);
float3 b = plat > 0.5 ? float3(0, 1, 0) : float3(0, 0, 1);
Normale = normalize(N + t * n2.x + b * n2.y);
Rug = rug;
return c;
"""
NOMBRES = [("Taille", 300.0), ("Melange", 1.0), ("Detail", 1.0), ("Relief", 0.8), ("Variation", 0.6), ("TailleVariation", 1200.0),
           ("Joints", 0.0), ("PasJoints", 100.0), ("LargeurJoints", 0.8), ("Rugosite", 0.75), ("ContrasteRug", 0.5), ("Flaques", 1.0), ("Traces", 0.0)]
COULEURS = [("Couleur", (0.06, 0.062, 0.072)), ("Couleur2", (0.09, 0.09, 0.10)), ("CouleurJoints", (0.6, 0.6, 0.62))]
INSTANCES = {
    "MI_HP_Sol_Bitume": ("Bitume", (0.050, 0.052, 0.056), (0.080, 0.082, 0.086),
                         {"Taille": 135, "Melange": 1, "Detail": 1.0, "Relief": 0.9, "Variation": 1.0, "TailleVariation": 1300, "Rugosite": 0.74, "ContrasteRug": 0.6, "Traces": 1}),
    # les reprises de bitume posées en dur sur la chaussée (VN_Detail_Rustine) : un bitume plus neuf, plus sombre et plus fin
    "MI_HP_Sol_Rustine": ("Bitume", (0.040, 0.042, 0.050), (0.066, 0.067, 0.076),
                          {"Taille": 190, "Melange": 1, "Detail": 1.0, "Relief": 0.7, "Variation": 1.0, "TailleVariation": 500, "Rugosite": 0.74, "ContrasteRug": 0.6}),
    "MI_HP_Sol_Trottoir": ("Trottoir", (0.31, 0.285, 0.25), (0.40, 0.365, 0.32),
                           {"Taille": 240, "Melange": 0, "Detail": 1.0, "Relief": 0.9, "Variation": 1.0, "TailleVariation": 700, "Rugosite": 0.66, "ContrasteRug": 0.5}),
    "MI_HP_Sol_Dalle": ("Dalle", (0.32, 0.30, 0.27), (0.41, 0.38, 0.34),
                        {"Taille": 225, "Melange": 0, "Detail": 1.0, "Relief": 0.8, "Variation": 1.0, "TailleVariation": 800, "Rugosite": 0.60, "ContrasteRug": 0.5}),
    "MI_HP_Sol_Bordure": ("Pierre", (0.46, 0.40, 0.32), (0.56, 0.49, 0.39),
                          {"Taille": 100, "Melange": 1, "Detail": 1.0, "Relief": 0.7, "Variation": 0.8, "TailleVariation": 300, "Joints": 1, "PasJoints": 100,
                           "LargeurJoints": 1.2, "Rugosite": 0.7, "ContrasteRug": 0.4, "Flaques": 0}),
    "MI_HP_Sol_Paves": ("Pierre", (0.36, 0.30, 0.25), (0.42, 0.35, 0.29),
                        {"Taille": 100, "Melange": 1, "Detail": 1.0, "Relief": 0.7, "Variation": 0.8, "TailleVariation": 400, "Joints": 1, "PasJoints": 18,
                         "LargeurJoints": 1.4, "Rugosite": 0.6, "ContrasteRug": 0.4}),
    "MI_HP_Sol_Herbe": ("Herbe", (0.110, 0.165, 0.026), (0.185, 0.230, 0.036),
                        {"Taille": 200, "Melange": 1, "Detail": 1.0, "Relief": 1.0, "Variation": 1.0, "TailleVariation": 900, "Rugosite": 0.85, "ContrasteRug": 0.2, "Flaques": 0}),
}


def importer():
    taches = []
    for f, n in NOMS.items():
        for s in "CR":
            t = unreal.AssetImportTask()
            t.filename, t.destination_path, t.destination_name = f"{SOURCES}{f}_{s}.png", SOLS, f"T_HP_Sol_{n}_{s}"
            t.automated = t.replace_existing = True
            t.save = False
            taches.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(taches)
    for n in NOMS.values():
        for s in "CR":
            t = unreal.load_asset(f"{SOLS}/T_HP_Sol_{n}_{s}")
            t.set_editor_property("srgb", s == "C")
            t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT if s == "C" else unreal.TextureCompressionSettings.TC_BC7)
            t.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
            E.save_loaded_asset(t, False)


def matiere():
    m = unreal.load_asset(STYLE + "/M_HP_Sol")
    M.delete_all_material_expressions(m)
    c = M.create_material_expression(m, unreal.MaterialExpressionCustom, -350, 0)
    c.set_editor_property("description", "Sol peint (T10)")
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    sorties = []
    for n, ty in (("Normale", unreal.CustomMaterialOutputType.CMOT_FLOAT3), ("Rug", unreal.CustomMaterialOutputType.CMOT_FLOAT1)):
        o = unreal.CustomOutput()
        o.set_editor_property("output_name", n)
        o.set_editor_property("output_type", ty)
        sorties.append(o)
    c.set_editor_property("additional_outputs", sorties)
    entrees = []
    for n in ["Pos", "Vn", "Route", "TexC", "TexR", "Humide", "Nuit"] + [x for x, _ in NOMBRES] + [x for x, _ in COULEURS]:
        e = unreal.CustomInput()
        e.set_editor_property("input_name", n)
        entrees.append(e)
    c.set_editor_property("inputs", entrees)
    c.set_editor_property("code", CODE)
    lies = []

    def lier(e, n):
        lies.append((n, M.connect_material_expressions(e, "", c, n)))
    lier(M.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, -300), "Pos")
    lier(M.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -900, -200), "Vn")
    lier(M.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, -120), "Route")
    for i, (n, t, ty) in enumerate((("TexC", "T_HP_Sol_Bitume_C", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR),
                                    ("TexR", "T_HP_Sol_Bitume_R", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))):
        x = M.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -1200, -300 + 250 * i)
        x.set_editor_property("parameter_name", n)
        x.set_editor_property("texture", unreal.load_asset(f"{SOLS}/{t}"))
        x.set_editor_property("sampler_type", ty)
        lier(x, n)
    for i, (p, n) in enumerate((("Humidite", "Humide"), ("Nuit", "Nuit"))):
        h = M.create_material_expression(m, unreal.MaterialExpressionCollectionParameter, -900 - 250 * i, -50)
        h.set_editor_property("collection", unreal.load_asset("/Game/VilleNeuve/Materiaux/MPC_VN_Meteo"))
        h.set_editor_property("parameter_name", p)
        lier(h, n)
    y = 50
    for n, d in NOMBRES:
        x = M.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, y)
        x.set_editor_property("parameter_name", n)
        x.set_editor_property("default_value", d)
        lier(x, n)
        y += 70
    for n, v in COULEURS:
        x = M.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, y)
        x.set_editor_property("parameter_name", n)
        x.set_editor_property("default_value", unreal.LinearColor(*v, 1.0))
        lier(x, n)
        y += 90
    x = M.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -350, 400)
    x.set_editor_property("parameter_name", "Reflet")
    x.set_editor_property("default_value", 0.4)
    m.set_editor_property("tangent_space_normal", False)
    P = unreal.MaterialProperty
    lies += [("couleur", M.connect_material_property(c, "", P.MP_BASE_COLOR)), ("normale", M.connect_material_property(c, "Normale", P.MP_NORMAL)),
             ("rug", M.connect_material_property(c, "Rug", P.MP_ROUGHNESS)), ("reflet", M.connect_material_property(x, "", P.MP_SPECULAR))]
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    err = M.recompile_material(m)
    return m, [n for n, ok in lies if not ok], err


if "SANS_IMPORT" not in globals():          # les textures n'ont pas bougé : matière et instances seulement
    importer()
m, rates, err = matiere()
bilan = [f"liens ratés : {rates}", f"compilation : {err}", f"M_HP_Sol enregistrée : {E.save_loaded_asset(m, False)}"]
for nom, (tex, c1, c2, r) in INSTANCES.items():
    chemin = f"{STYLE}/{nom}"
    mi = unreal.load_asset(chemin) if E.does_asset_exist(chemin) else None
    if not mi:
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, STYLE, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        M.set_material_instance_parent(mi, m)
    M.clear_all_material_instance_parameters(mi)
    M.set_material_instance_texture_parameter_value(mi, "TexC", unreal.load_asset(f"{SOLS}/T_HP_Sol_{tex}_C"))
    M.set_material_instance_texture_parameter_value(mi, "TexR", unreal.load_asset(f"{SOLS}/T_HP_Sol_{tex}_R"))
    M.set_material_instance_vector_parameter_value(mi, "Couleur", unreal.LinearColor(*c1, 1.0))
    M.set_material_instance_vector_parameter_value(mi, "Couleur2", unreal.LinearColor(*c2, 1.0))
    for k, v in r.items():
        M.set_material_instance_scalar_parameter_value(mi, k, float(v))
    M.update_material_instance(mi)
    bilan.append(f"{nom} parent={mi.get_editor_property('parent').get_name()} enregistrée : {E.save_loaded_asset(mi, False)}")
r = unreal.load_asset("/Game/VilleNeuve/Materiaux/MI_VN_Rustine")          # comme SOLS_STYLE de Tools/ville_neuve/construire.py
M.clear_all_material_instance_parameters(r)
M.set_material_instance_parent(r, unreal.load_asset(STYLE + "/MI_HP_Sol_Rustine"))
M.update_material_instance(r)
bilan.append(f"MI_VN_Rustine -> {r.get_editor_property('parent').get_name()} {E.save_loaded_asset(r, False)}")
open(unreal.Paths.project_saved_dir() + "Claude/T10/sols_bilan.txt", "w", encoding="utf-8").write("\n".join(bilan))
