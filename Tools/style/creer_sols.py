"""REMPLACÉ le 19/12 par Tools/graphismes/sols_textures.py (T10) : ne plus lancer, il effacerait les sols peints.

Sols au style A (S15, 13/11 ; consigne §16, note de S19 : « ce qui jure le plus : les sols », grandes surfaces à l'aspect
photo) : une matière maîtresse sans texture photo et ses instances (bitume, trottoir, dalles, bordure, pavés, herbe).

  python -I Tools/style/lancer.py creer_sols      -> /Game/HotPoint/Style/M_HP_Sol et MI_HP_Sol_*

Méthode (sols de Fortnite : couleur franche presque unie, variation douce à grande échelle, joints nets dessinés, pas de grain) :
couleur de base = mélange de deux teintes par un bruit doux en coordonnées du monde (pas d'UV : aucun raccord, même échelle
partout) ; joints de dalles en grille du monde (largeur et pas réglables), un peu plus sombres ; rugosité réglable. Aucun texte,
aucune texture : léger en mémoire. Les instances remplacent MI_VN_Asphalte, MI_VN_Trottoir… (carte de S9) : d'abord en jeu
pour les captures (Tools/style/versions.py --sols), puis dans la construction de la carte par S9 si le créateur valide.
"""
import unreal

DOSSIER = "/Game/HotPoint/Style"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

CODE = r"""
float2 p = Pos.xy;
// bruit de valeur doux (2 octaves), en coordonnées du monde
float2 q = p / max(TailleVariation, 1.0);
float n = 0;
float a = 0.65;
for (int o = 0; o < 2; o++)
{
    float2 i = floor(q), f = frac(q);
    float h00 = frac(sin(dot(i, float2(127.1, 311.7))) * 43758.5453);
    float h10 = frac(sin(dot(i + float2(1, 0), float2(127.1, 311.7))) * 43758.5453);
    float h01 = frac(sin(dot(i + float2(0, 1), float2(127.1, 311.7))) * 43758.5453);
    float h11 = frac(sin(dot(i + float2(1, 1), float2(127.1, 311.7))) * 43758.5453);
    float2 u = f * f * (3.0 - 2.0 * f);
    n += a * lerp(lerp(h00, h10, u.x), lerp(h01, h11, u.x), u.y);
    q *= 2.7; a *= 0.35;
}
float3 c = lerp(Couleur.rgb, Couleur2.rgb, saturate(n) * Variation);
// joints en grille (dalles, pavés) : lignes nettes, un peu plus sombres
if (Joints > 0.5)
{
    float2 g = abs(frac(p / max(PasJoints, 1.0) + 0.5) - 0.5) * PasJoints;     // distance au joint, en cm
    float j = 1.0 - smoothstep(LargeurJoints * 0.5, LargeurJoints * 0.5 + 0.6, min(g.x, g.y));
    c = lerp(c, c * CouleurJoints.rgb, j);
}
return c;
"""

SCALAIRES = [("Variation", 0.35), ("TailleVariation", 900.0), ("Joints", 0.0), ("PasJoints", 60.0), ("LargeurJoints", 1.2),
             ("Rugosite", 0.85), ("Reflet", 0.35)]
VECTEURS = [("Couleur", (0.2, 0.2, 0.22)), ("Couleur2", (0.24, 0.23, 0.24)), ("CouleurJoints", (0.7, 0.7, 0.72))]

INSTANCES = {   # nom : (couleur, couleur2, réglages) ; 13/11 19 h 15 : sols qui reflètent un peu (8 images : rugosité 0,5-0,6) ; 15 h 40 : bitume plus foncé et neutre-chaud (lilas au soleil), trottoirs et
                # dalles moins blancs, herbe moins fluo (1res photos, Saved/Claude/S15/sols)
    "MI_HP_Sol_Bitume": ((0.07, 0.068, 0.066), (0.095, 0.092, 0.088), {"Variation": 0.6, "TailleVariation": 1400, "Rugosite": 0.6,
                                                                       "Reflet": 0.35}),
    "MI_HP_Sol_Trottoir": ((0.42, 0.38, 0.33), (0.47, 0.43, 0.37), {"Joints": 1, "PasJoints": 60, "LargeurJoints": 1.0,
                                                                     "Variation": 0.5, "Rugosite": 0.55, "Reflet": 0.4}),
    "MI_HP_Sol_Dalle": ((0.44, 0.42, 0.39), (0.49, 0.47, 0.43), {"Joints": 1, "PasJoints": 45, "LargeurJoints": 0.8,
                                                                  "Variation": 0.45, "Rugosite": 0.5, "Reflet": 0.42}),
    "MI_HP_Sol_Bordure": ((0.55, 0.48, 0.38), (0.6, 0.53, 0.42),   # 14/11 : pierre blonde (rue témoin, cible_3)
                          {"Joints": 1, "PasJoints": 100, "LargeurJoints": 0.8,
                                                                    "Variation": 0.3, "Rugosite": 0.6, "Reflet": 0.35}),
    "MI_HP_Sol_Paves": ((0.36, 0.3, 0.25), (0.42, 0.35, 0.29), {"Joints": 1, "PasJoints": 18, "LargeurJoints": 1.4,
                                                                 "Variation": 0.6, "Rugosite": 0.5, "Reflet": 0.4}),
    # 17 h 20 : encore fluo au soleil dans le vrai lanceur : vert plus sourd
    "MI_HP_Sol_Herbe": ((0.06, 0.13, 0.035), (0.085, 0.17, 0.045), {"Variation": 0.8, "TailleVariation": 600, "Rugosite": 0.95,
                                                                     "Reflet": 0.15}),
}


def creer():
    chemin = DOSSIER + "/M_HP_Sol"
    if EAL.does_asset_exist(chemin):      # 13/11, 17 h 20 : la carte de S9 s'en sert ; on ne l'efface plus, on met à jour les instances
        return maj(EAL.load_asset(chemin))
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_HP_Sol", DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    custom = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -350, 0)
    custom.set_editor_property("code", CODE)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("description", "Sol style A")
    noms = ["Pos"] + [n for n, _ in SCALAIRES if n not in ("Rugosite", "Reflet")] + [n for n, _ in VECTEURS]
    entrees = []
    for n in noms:
        e = unreal.CustomInput()
        e.set_editor_property("input_name", n)
        entrees.append(e)
    custom.set_editor_property("inputs", entrees)
    pos = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, -200)
    MEL.connect_material_expressions(pos, "", custom, "Pos")
    y = -100
    for nom, defaut in SCALAIRES:
        p = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, y)
        p.set_editor_property("parameter_name", nom)
        p.set_editor_property("default_value", defaut)
        if nom == "Rugosite":
            MEL.connect_material_property(p, "", unreal.MaterialProperty.MP_ROUGHNESS)
        elif nom == "Reflet":
            MEL.connect_material_property(p, "", unreal.MaterialProperty.MP_SPECULAR)
        else:
            MEL.connect_material_expressions(p, "", custom, nom)
        y += 80
    for nom, (r, g, b) in VECTEURS:
        v = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, y)
        v.set_editor_property("parameter_name", nom)
        v.set_editor_property("default_value", unreal.LinearColor(r, g, b, 1.0))
        MEL.connect_material_expressions(v, "", custom, nom)
        y += 80
    MEL.connect_material_property(custom, "", unreal.MaterialProperty.MP_BASE_COLOR)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    EAL.save_asset(chemin)
    for nom, (c1, c2, reglages) in INSTANCES.items():
        ci = f"{DOSSIER}/{nom}"
        if EAL.does_asset_exist(ci):
            EAL.delete_asset(ci)
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, unreal.MaterialInstanceConstant,
                                                                    unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", m)
        MEL.set_material_instance_vector_parameter_value(mi, "Couleur", unreal.LinearColor(*c1, 1.0))
        MEL.set_material_instance_vector_parameter_value(mi, "Couleur2", unreal.LinearColor(*c2, 1.0))
        for k, v in reglages.items():
            MEL.set_material_instance_scalar_parameter_value(mi, k, float(v))
        EAL.save_asset(ci)


def maj(m):
    for nom, (c1, c2, reglages) in INSTANCES.items():
        ci = f"{DOSSIER}/{nom}"
        mi = EAL.load_asset(ci) if EAL.does_asset_exist(ci) else None
        if not mi:
            mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, unreal.MaterialInstanceConstant,
                                                                        unreal.MaterialInstanceConstantFactoryNew())
            mi.set_editor_property("parent", m)
        MEL.set_material_instance_vector_parameter_value(mi, "Couleur", unreal.LinearColor(*c1, 1.0))
        MEL.set_material_instance_vector_parameter_value(mi, "Couleur2", unreal.LinearColor(*c2, 1.0))
        for k, v in reglages.items():
            MEL.set_material_instance_scalar_parameter_value(mi, k, float(v))
        EAL.save_asset(ci)


creer()
unreal.log("TSA creer_sols : M_HP_Sol et " + str(len(INSTANCES)) + " instances enregistrées dans " + DOSSIER)
