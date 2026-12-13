"""TSA-1 (S15) : crée le matériau de post-traitement du style et ses 3 versions, dans l'éditeur sans écran.

  python -I Tools/style/lancer.py creer_style

/Game/HotPoint/Style/M_PP_Style : matériau de post-traitement après l'étalonnage (BL_SceneColorAfterTonemapping,
Engine/Classes/Engine/BlendableInterface.h l.75), un seul nœud de code (contour par profondeur et normales, saturation,
aplats de lumière, contraste). Paramètres réglés par les instances MI_PP_Style_A (« Fortnite »), _B (« ROB RUN »), _C (mélange).
Lecture des textures de la scène : SceneTextureFetch(Index, décalage en pixels) (Shaders/Private/MaterialTemplate.ush l.3429-3449),
index PPI_SceneDepth 1, PPI_WorldNormal 8, PPI_PostProcessInput0 14 (même fichier, l.68-81).
Ne touche à aucun pack : tout est neuf, dans /Game/HotPoint/Style.
"""
import unreal

DOSSIER = "/Game/HotPoint/Style"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

CODE = r"""
float3 res = Couleur.rgb;
float d0 = Profondeur.r;
if (ForceContour > 0.001)
{
    float3 n0 = SceneTextureFetch(8, float2(0, 0)).xyz;
    const float2 o[8] = { float2(1,0), float2(-1,0), float2(0,1), float2(0,-1), float2(1,1), float2(-1,-1), float2(1,-1), float2(-1,1) };
    float dmax = 0, nmax = 0;
    for (int i = 0; i < 8; i++)
    {
        float2 p = o[i] * Epaisseur;
        float d = SceneTextureFetch(1, p).r;
        dmax = max(dmax, (d - d0) / max(d0, 1.0));          // voisin plus loin : ce pixel est le bord du premier plan
        float3 n = SceneTextureFetch(8, p).xyz;
        nmax = max(nmax, 1.0 - saturate(dot(n, n0)));
    }
    float e = max(saturate((dmax - SeuilProf) * 25.0), saturate((nmax - SeuilNorm) * 4.0) * GainNorm);
    e *= 1.0 - saturate((d0 - DistanceContour) / max(DistanceContour, 1.0));   // les traits s'effacent au loin
    res = lerp(res, res * CouleurContour.rgb, saturate(e * ForceContour));
}
float L = dot(res, float3(0.299, 0.587, 0.114));
res = max(lerp(L.xxx, res, Saturation), 0);
if (Bandes > 0.5)
{
    float L2 = max(dot(res, float3(0.299, 0.587, 0.114)), 1e-4);
    float Lq = (floor(L2 * Bandes) + 0.5) / Bandes;
    float lisse = smoothstep(0.0, 1.0, frac(L2 * Bandes));
    Lq = lerp(Lq, (floor(L2 * Bandes) + 1.0 + 0.5) / Bandes, saturate((lisse - 0.85) / 0.15) * 0.5);
    res = lerp(res, res * (Lq / L2), MelangeBandes);
}
res = saturate((res - 0.5) * Contraste + 0.5);
return res;
"""

PARAMS = [  # nom, défaut
    ("Saturation", 1.0), ("Contraste", 1.0), ("Bandes", 0.0), ("MelangeBandes", 0.0), ("ForceContour", 0.0),
    ("Epaisseur", 1.0), ("DistanceContour", 3000.0), ("SeuilProf", 0.02), ("SeuilNorm", 0.35), ("GainNorm", 1.0),
]

VERSIONS = {
    # A « Fortnite » : pas de trait, couleurs vives mais douces, contraste à peine relevé (la lumière et l'étalonnage font le reste)
    "A": {"Saturation": 1.28, "Contraste": 1.06, "Bandes": 0, "MelangeBandes": 0, "ForceContour": 0.0},
    # B « ROB RUN » : dessin animé simple, très coloré : traits sombres, lumière en aplats nets, couleurs poussées
    "B": {"Saturation": 1.38, "Contraste": 1.1, "Bandes": 5, "MelangeBandes": 0.55, "ForceContour": 0.9, "Epaisseur": 1.5,
          "DistanceContour": 4000.0, "SeuilProf": 0.015, "SeuilNorm": 0.3, "GainNorm": 1.0},
    # C mélange : trait fin et léger au premier plan, aplats doux, couleurs entre les deux
    "C": {"Saturation": 1.38, "Contraste": 1.08, "Bandes": 6, "MelangeBandes": 0.4, "ForceContour": 0.55, "Epaisseur": 1.0,
          "DistanceContour": 2500.0, "SeuilProf": 0.02, "SeuilNorm": 0.4, "GainNorm": 0.6},
}
COULEUR_TRAIT = {"A": (0.3, 0.25, 0.4), "B": (0.12, 0.1, 0.18), "C": (0.3, 0.25, 0.38)}


def materiau():
    chemin = f"{DOSSIER}/M_PP_Style"
    if EAL.does_asset_exist(chemin):
        EAL.delete_asset(chemin)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_PP_Style", DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    m.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    custom = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
    custom.set_editor_property("code", CODE)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("description", "Style POINT CHAUD")
    noms = ["Couleur", "Profondeur"] + [p for p, _ in PARAMS] + ["CouleurContour"]
    entrees = []
    for n in noms:
        e = unreal.CustomInput()                # structure sans constructeur à mots-clés en Python
        e.set_editor_property("input_name", n)
        entrees.append(e)
    custom.set_editor_property("inputs", entrees)
    couleur = MEL.create_material_expression(m, unreal.MaterialExpressionSceneTexture, -800, -200)
    couleur.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    MEL.connect_material_expressions(couleur, "Color", custom, "Couleur")
    prof = MEL.create_material_expression(m, unreal.MaterialExpressionSceneTexture, -800, -50)
    prof.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_SCENE_DEPTH)
    MEL.connect_material_expressions(prof, "Color", custom, "Profondeur")
    normale = MEL.create_material_expression(m, unreal.MaterialExpressionSceneTexture, -800, 100)
    normale.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_WORLD_NORMAL)   # déclare l'usage des normales
    y = 250
    for nom, defaut in PARAMS:
        p = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, y)
        p.set_editor_property("parameter_name", nom)
        p.set_editor_property("default_value", defaut)
        MEL.connect_material_expressions(p, "", custom, nom)
        y += 80
    v = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -800, y)
    v.set_editor_property("parameter_name", "CouleurContour")
    v.set_editor_property("default_value", unreal.LinearColor(0.2, 0.18, 0.25, 1.0))
    MEL.connect_material_expressions(v, "", custom, "CouleurContour")
    MEL.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    EAL.save_asset(chemin)
    return m


def instances(m):
    for k, reglages in VERSIONS.items():
        chemin = f"{DOSSIER}/MI_PP_Style_{k}"
        if EAL.does_asset_exist(chemin):
            EAL.delete_asset(chemin)
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(f"MI_PP_Style_{k}", DOSSIER, unreal.MaterialInstanceConstant,
                                                                    unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", m)
        for nom, val in reglages.items():
            MEL.set_material_instance_scalar_parameter_value(mi, nom, float(val))
        r, g, b = COULEUR_TRAIT[k]
        MEL.set_material_instance_vector_parameter_value(mi, "CouleurContour", unreal.LinearColor(r, g, b, 1.0))
        EAL.save_asset(chemin)


m = materiau()
instances(m)
unreal.log("TSA creer_style : M_PP_Style et MI_PP_Style_A/B/C enregistrés dans " + DOSSIER)
