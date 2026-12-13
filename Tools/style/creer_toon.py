"""Rendu cartoon par post-traitement (S15, 13/11 ; consigne §16, STYLE.md §1 : « dessin animé comme Fortnite / ROB RUN ») :
lumière en tons doux, couleurs gardées, appliqué à TOUT ce qui est dessiné (immeubles, arbres, voitures, personnages, objets)
sans toucher à une seule matière.

  python -I Tools/style/lancer.py creer_toon       -> /Game/HotPoint/Style/M_PP_Toon et MI_PP_Toon

Méthode (ombrage cartoon en post-traitement, éprouvée dans les jeux stylisés sous Unreal) : l'éclairage d'un pixel = couleur de
l'image / couleur de base de sa matière (PPI_BaseColor 5, Shaders/Private/MaterialTemplate.ush l.72) ; on remplace cet éclairage
par 3 tons à bords doux (ombre, mi-teinte, lumière) puis on remet la couleur de base : les textures restent, seule la lumière
devient « dessin animé ». Le ciel (profondeur lointaine), les lampes et vitres allumées (éclairage très fort) ne sont pas touchés.
Plus : saturation légère, trait très fin et coloré seulement aux grands sauts de profondeur, effacé au loin (pas de gros contours
noirs, consigne §16). Pourquoi pas le « Substrate Toon BSDF » de la 5.8 (MaterialExpressionSubstrate.h l.860, ToonProfile.h) :
expérimental, il demande r.Substrate.Experimental.ToonUnifiedDiffuse (lecture seule au démarrage, RenderUtils.cpp l.2214 : tous
les shaders du projet recompilés) et une matière Toon pour chaque asset ; voie suivante, après le choix du créateur.
"""
import unreal

DOSSIER = "/Game/HotPoint/Style"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

CODE = r"""
float3 C = Couleur.rgb;
float d0 = Profondeur.r;
if (d0 > 2000000.0) { return C; }
                       // le ciel
// l'éclairage, lissé sur quelques pixels (13/11, 13 h : sans lissage, les textures fines du trottoir et de l'herbe cassaient en
// marches : le grain de la texture était pris pour de la lumière) ; le facteur appliqué est donc doux, le détail de la texture reste
float2 oL[5] = { float2(0, 0), float2(Lissage, Lissage), float2(-Lissage, Lissage), float2(Lissage, -Lissage), float2(-Lissage, -Lissage) };
float lc = 0, lb = 0;
for (int k = 0; k < 5; k++)
{
    lc += dot(SceneTextureFetch(14, oL[k]).rgb, float3(0.299, 0.587, 0.114));    // PPI_PostProcessInput0
    lb += max(dot(SceneTextureFetch(5, oL[k]).rgb, float3(0.299, 0.587, 0.114)), 0.03);   // PPI_BaseColor
}
float s = lc * Expo.r / lb;                              // l'éclairage moyen, exposé (avant l'étalonnage : linéaire)
float3 res = C;
if (s < Plafond)                                          // lampes, vitres allumées, reflets forts : gardés
{
    // 3 tons : ombre, mi-teinte, lumière, à bords doux
    float t1 = smoothstep(Seuil1 - Doux, Seuil1 + Doux, s);
    float t2 = smoothstep(Seuil2 - Doux, Seuil2 + Doux, s);
    float sq = lerp(lerp(TonOmbre, TonMilieu, t1), TonLumiere, t2);
    float3 toon = C * (sq / max(s, 0.001));
    // ombres colorées (bleu-violet, comme Fortnite) : plus fortes dans le ton d'ombre, nulles en pleine lumière
    float ombre = 1.0 - lerp(t1 * 0.5, 1.0, t2);
    toon *= lerp(float3(1, 1, 1), TeinteOmbre.rgb, ombre);
    res = lerp(C, toon, Force);
}
// trait fin et coloré aux grands sauts de profondeur, effacé au loin
if (Trait > 0.001)
{
    float dmax = 0;
    const float2 o[4] = { float2(1,0), float2(-1,0), float2(0,1), float2(0,-1) };
    for (int i = 0; i < 4; i++)
    {
        float d = SceneTextureFetch(1, o[i]).r;
        dmax = max(dmax, (d - d0) / max(d0, 1.0));
    }
    float e = saturate((dmax - 0.03) * 20.0) * (1.0 - saturate((d0 - PorteeTrait) / max(PorteeTrait, 1.0)));
    res = lerp(res, res * float3(0.35, 0.3, 0.45), e * Trait);
}
float L = dot(res, float3(0.299, 0.587, 0.114));
res = max(lerp(L.xxx, res, Saturation), 0);
return res;
"""

PARAMS = [("Force", 0.85), ("Seuil1", 0.16), ("Seuil2", 0.40), ("Doux", 0.10), ("TonOmbre", 0.11), ("TonMilieu", 0.27),
          ("TonLumiere", 0.62), ("Plafond", 2.5), ("Trait", 0.0), ("Saturation", 1.15), ("PorteeTrait", 2500.0), ("Lissage", 3.0)]

# les 3 forces de l'interrupteur HotPoint.Rendu.Toon (1, 2, 3) : léger (celui du 13/11 midi), moyen, fort
NIVEAUX = {
    "MI_PP_Toon": ({}, (0.97, 0.97, 1.03)),
    "MI_PP_Toon_Moyen": ({"Force": 1.0, "TonOmbre": 0.14, "TonMilieu": 0.30, "TonLumiere": 0.66, "Doux": 0.12, "Lissage": 6.0,
                          "Saturation": 1.3, "Trait": 0.0, "PorteeTrait": 1800.0}, (0.80, 0.84, 1.18)),
    "MI_PP_Toon_Fort": ({"TonOmbre": 0.16, "TonMilieu": 0.34, "TonLumiere": 0.70, "Doux": 0.12, "Lissage": 6.0, "Force": 0.85,
                         "Seuil1": 0.14, "Seuil2": 0.36, "Saturation": 1.45, "Trait": 0.0, "PorteeTrait": 1500.0},
                        (0.70, 0.74, 1.30)),
}


def creer():
    chemin = DOSSIER + "/M_PP_Toon"
    if EAL.does_asset_exist(chemin):
        EAL.delete_asset(chemin)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_PP_Toon", DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    # avant l'étalonnage (image linéaire) : l'éclairage s'y lit juste (après, la courbe du tonemapper le déforme : taches)
    m.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_DOF)
    custom = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
    custom.set_editor_property("code", CODE)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("description", "Toon POINT CHAUD")
    noms = ["Couleur", "Profondeur", "Expo"] + [p for p, _ in PARAMS] + ["TeinteOmbre"]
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
    MEL.recompile_material(m)
    EAL.save_asset(chemin)
    for nom, (reglages, teinte) in NIVEAUX.items():
        chemin_mi = DOSSIER + "/" + nom
        if EAL.does_asset_exist(chemin_mi):
            EAL.delete_asset(chemin_mi)
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, unreal.MaterialInstanceConstant,
                                                                    unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", m)
        for k, v in reglages.items():
            MEL.set_material_instance_scalar_parameter_value(mi, k, float(v))
        MEL.set_material_instance_vector_parameter_value(mi, "TeinteOmbre", unreal.LinearColor(teinte[0], teinte[1], teinte[2], 1))
        EAL.save_asset(chemin_mi)


creer()
unreal.log("TSA creer_toon : M_PP_Toon et MI_PP_Toon, _Moyen, _Fort enregistrés dans " + DOSSIER)
