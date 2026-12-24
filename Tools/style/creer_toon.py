"""Rendu cartoon de POINT CHAUD. Met à jour les quatre matériaux sur place.
Lancer avec python -I Tools/style/lancer.py creer_toon dans le projet.
"""
import unreal

DOSSIER = "/Game/HotPoint/Style"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

CODE = r"""
float3 C = max(Couleur.rgb, 0.0);
float z = Profondeur.r;
if (z > 2000000.0 || z <= 0.0) return C;
const float3 poids = float3(0.2126, 0.7152, 0.0722);
float lumi = dot(C, poids);
float base = max(dot(Albedo.rgb, poids), 0.045);
float e = max(Expo.r, 0.0001);
float intensite = lumi * e;
float s = intensite / base;

// Le filtre s'arrete aux silhouettes. Limiter le lissage aux faibles ecarts
// de luminosite preserve les visages, les motifs des tenues et les reflets.
float3 somme = C * 2.0;
float total = 2.0;
float bord = 0.0;
const float2 offsets[4] = { float2(1,0), float2(-1,0), float2(0,1), float2(0,-1) };
[unroll] for (int k = 0; k < 4; ++k)
{
    float2 delta = offsets[k] * Lissage;
    float dz = (SceneTextureFetch(1, delta).r - z) / max(z, 1.0);
    // Comme le noeud Couleur, retirer la preexposition avant la comparaison.
    float3 voisin = SceneTextureFetch(14, delta).rgb * View.OneOverPreExposure;
    float contraste = abs(dot(voisin, poids) - lumi) / (lumi + 0.028/e);
    float w = (1.0-smoothstep(0.008,0.038,abs(dz))) * (1.0-smoothstep(0.13,0.52,contraste));
    somme += w * voisin;
    total += w;
    bord = max(bord, smoothstep(0.048, 0.25, dz));
}
float proche = 1.0-smoothstep(900.0, PorteeTrait, z);
float lisse = 1.0-smoothstep(0.34,1.3,intensite);
float3 peinture = lerp(C, somme / total, 0.60*lisse);

// Trois plages de lumiere continues : la teinte varie sans paliers.
// Aucun remplacement de la luminance des noirs ou des sources lumineuses.
float ombre = 1.0-smoothstep(0.04, 0.67, s);
float soleil = smoothstep(0.44, 1.55, s);
float protege = 1.0-smoothstep(0.62, 1.8, intensite);
float3 teinte = lerp(float3(1,1,1), TeinteOmbre.rgb, ombre);
teinte *= lerp(float3(1,1,1),float3(1.075,1.022,0.944),soleil);
peinture *= lerp(float3(1,1,1),teinte,protege);
peinture += (float3(0.003,0.0048,0.012)/e) * ombre * smoothstep(0.0,0.065,intensite);

// Feuilles vertes et herbe : vert jade dans les ombres, anis au soleil.
float vert = smoothstep(0.03,0.26,(Albedo.g - max(Albedo.r,Albedo.b)) / base);
peinture *= lerp(float3(1,1,1),lerp(float3(0.69,1.08,1.24),float3(1.06,1.12,0.86),soleil),vert*protege);
float v = dot(peinture, poids);
float sat = saturate((max(peinture.r,max(peinture.g,peinture.b))-min(peinture.r,min(peinture.g,peinture.b))) / max(v,0.001));
peinture = lerp(v.xxx, peinture, 1.0 + Saturation*(1.0-0.64*sat)*protege);
peinture *= lerp(float3(1,1,1),float3(0.26,0.24,0.44),Trait*bord*proche);
return max(lerp(C, peinture, Force), 0.0);
"""

PARAMS = [("Force", 0.85), ("Saturation", 0.27), ("Trait", 0.14), ("PorteeTrait", 3000.0), ("Lissage", 1.0)]
NIVEAUX = {
    "MI_PP_Toon": ({"Force": 0.55, "Saturation": 0.15, "Trait": 0.07}, (0.93, 0.99, 1.20)),
    "MI_PP_Toon_Moyen": ({"Force": 0.90, "Saturation": 0.29, "Trait": 0.16}, (0.87, 0.97, 1.36)),
    "MI_PP_Toon_Fort": ({"Force": 1.0, "Saturation": 0.46, "Trait": 0.36, "Lissage": 1.6}, (0.79, 0.91, 1.52)),
}

def creer():
    chemin = DOSSIER + "/M_PP_Toon"
    if EAL.does_asset_exist(chemin):
        m = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_PP_Toon", DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    # avant l'étalonnage (image linéaire) : l'éclairage s'y lit juste (après, la courbe du tonemapper le déforme : taches)
    m.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_DOF)
    custom = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
    custom.set_editor_property("code", CODE)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("description", "Toon POINT CHAUD")
    noms = ["Couleur", "Profondeur", "Expo", "Albedo"] + [p for p, _ in PARAMS] + ["TeinteOmbre"]
    entrees = []
    for n in noms:
        e = unreal.CustomInput()
        e.set_editor_property("input_name", n)
        entrees.append(e)
    custom.set_editor_property("inputs", entrees)
    for nom, ident, y in (("Couleur", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0, -200),
                          ("Profondeur", unreal.SceneTextureId.PPI_SCENE_DEPTH, -50)):
        st = MEL.create_material_expression(m, unreal.MaterialExpressionSceneTexture, -800, y)
        st.set_editor_property("scene_texture_id", ident)
        MEL.connect_material_expressions(st, "Color", custom, nom)
    expo = MEL.create_material_expression(m, unreal.MaterialExpressionEyeAdaptation, -800, 30)   # exposition de la caméra
    MEL.connect_material_expressions(expo, "", custom, "Expo")
    base = MEL.create_material_expression(m, unreal.MaterialExpressionSceneTexture, -800, 100)
    base.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_BASE_COLOR)   # déclare l'usage de la couleur de base
    MEL.connect_material_expressions(base, "Color", custom, "Albedo")
    y = 250
    for nom, defaut in PARAMS:
        p = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, y)
        p.set_editor_property("parameter_name", nom)
        p.set_editor_property("default_value", defaut)
        MEL.connect_material_expressions(p, "", custom, nom)
        y += 80
    t = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -800, y)
    t.set_editor_property("parameter_name", "TeinteOmbre")
    t.set_editor_property("default_value", unreal.LinearColor(0.97, 0.97, 1.03, 1.0))
    MEL.connect_material_expressions(t, "", custom, "TeinteOmbre")
    MEL.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    erreurs = MEL.recompile_material(m)
    if erreurs or not EAL.save_loaded_asset(m, False):
        raise RuntimeError(f"Compilation de M_PP_Toon : {erreurs}")
    for nom, (reglages, teinte) in NIVEAUX.items():
        chemin_mi = DOSSIER + "/" + nom
        if EAL.does_asset_exist(chemin_mi):
            mi = EAL.load_asset(chemin_mi)
            MEL.clear_all_material_instance_parameters(mi)
        else:
            mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, unreal.MaterialInstanceConstant,
                                                                    unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, m)
        for k, v in reglages.items():
            MEL.set_material_instance_scalar_parameter_value(mi, k, float(v))
        MEL.set_material_instance_vector_parameter_value(mi, "TeinteOmbre", unreal.LinearColor(teinte[0], teinte[1], teinte[2], 1))
        MEL.update_material_instance(mi)
        if not EAL.save_loaded_asset(mi, False):
            raise RuntimeError(chemin_mi)


creer()
unreal.log("TSA creer_toon : M_PP_Toon et MI_PP_Toon, _Moyen, _Fort enregistrés dans " + DOSSIER)
