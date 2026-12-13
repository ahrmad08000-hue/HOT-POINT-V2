"""Pavés de granit de la vieille ville (S15, 14/11 ; consigne §22, rue témoin VIEILLE_VILLE_004, image cible_3 du créateur) :
pavés sombres, irréguliers, usés, joints irréguliers ; aucune texture photo (style A, STYLE.md §3).

  python -I Tools/style/lancer.py creer_paves     -> /Game/HotPoint/Style/M_HP_Paves et MI_HP_Paves_Granit

Méthode éprouvée des pavés procéduraux (« Voronoi cobblestones », bruit cellulaire de Worley) : le sol est découpé en cellules
autour de points tirés au hasard dans une grille du monde (un point par case, décalé de « Desordre ») ; chaque cellule est un
pavé. Distance au bord du pavé = F2 - F1 (les deux points les plus proches) : sous « Joint », c'est le joint (sombre, rugueux) ;
au-dessus, le dos du pavé s'éclaircit vers le centre (usure, pavé bombé) ; chaque pavé tire sa teinte entre Couleur et Couleur2
(hachage de son point, « hash22 » de D. Hoskins, stable aux grandes coordonnées). Les cases sont étirées en X (« Allonge ») :
pavés rectangulaires posés en rangs, comme une rue ancienne. Coordonnées du monde : aucun raccord, même taille partout.
"""
import unreal

DOSSIER = "/Game/HotPoint/Style"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

CODE = r"""
float2 p = Pos.xy / max(Taille, 1.0);
p.x /= max(Allonge, 0.2);
float2 i = floor(p), f = frac(p);
float d1 = 8.0, d2 = 8.0;
float2 id = i;
for (int y = -1; y <= 1; y++)
{
    for (int x = -1; x <= 1; x++)
    {
        float2 g = float2(x, y);
        float3 p3 = frac(float3((i + g).xyx) * float3(0.1031, 0.1030, 0.0973));
        p3 += dot(p3, p3.yzx + 33.33);
        float2 h = frac((p3.xx + p3.yz) * p3.zy);
        float2 r = g + 0.5 + (h - 0.5) * Desordre - f;
        float d = dot(r, r);
        if (d < d1) { d2 = d1; d1 = d; id = i + g; }
        else if (d < d2) { d2 = d; }
    }
}
float bord = sqrt(d2) - sqrt(d1);                       // 0 au joint, grandit vers le centre du pavé
float3 q3 = frac(float3(id.xyx) * float3(0.1031, 0.1030, 0.0973));
q3 += dot(q3, q3.yzx + 33.33);
float k = frac((q3.x + q3.y) * q3.z);                    // la teinte de ce pavé
float3 c = lerp(Couleur.rgb, Couleur2.rgb, k);
c *= lerp(1.0, 1.0 + Usure, smoothstep(Joint, Joint + 0.45, bord));    // dos du pavé poli par les pas
float j = 1.0 - smoothstep(Joint, Joint + Doux, bord);   // le joint
c = lerp(c, CouleurJoint.rgb, j);
return float4(c, j);
"""

SCALAIRES = [("Taille", 13.0), ("Allonge", 1.35), ("Desordre", 0.85), ("Joint", 0.07), ("Doux", 0.06), ("Usure", 0.35),
             ("RugositePave", 0.55), ("RugositeJoint", 0.95), ("Reflet", 0.4)]
VECTEURS = [("Couleur", (0.05, 0.05, 0.058)), ("Couleur2", (0.11, 0.1, 0.095)), ("CouleurJoint", (0.025, 0.022, 0.02))]

INSTANCES = {"MI_HP_Paves_Granit": {}}


def creer():
    chemin = DOSSIER + "/M_HP_Paves"
    if EAL.does_asset_exist(chemin):
        m = EAL.load_asset(chemin)          # utilisé par la carte : on ne l'efface pas, on reprend le code et les réglages
        MEL.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_HP_Paves", DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    custom = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -400, 0)
    custom.set_editor_property("code", CODE)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("description", "Pavés de granit")
    noms = ["Pos", "Taille", "Allonge", "Desordre", "Joint", "Doux", "Usure", "Couleur", "Couleur2", "CouleurJoint"]
    entrees = []
    for n in noms:
        e = unreal.CustomInput()
        e.set_editor_property("input_name", n)
        entrees.append(e)
    custom.set_editor_property("inputs", entrees)
    pos = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1000, -250)
    MEL.connect_material_expressions(pos, "", custom, "Pos")
    params = {}
    y = -150
    for nom, defaut in SCALAIRES:
        p = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -1000, y)
        p.set_editor_property("parameter_name", nom)
        p.set_editor_property("default_value", defaut)
        params[nom] = p
        y += 70
    for nom, (r, g, b) in VECTEURS:
        v = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -1000, y)
        v.set_editor_property("parameter_name", nom)
        v.set_editor_property("default_value", unreal.LinearColor(r, g, b, 1.0))
        params[nom] = v
        y += 70
    for n in noms[1:]:
        MEL.connect_material_expressions(params[n], "", custom, n)
    # couleur = RGB ; rugosité = mélange pavé / joint selon le masque du joint (A)
    masque = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -150, 0)
    for k, v in (("r", True), ("g", True), ("b", True), ("a", False)):
        masque.set_editor_property(k, v)
    MEL.connect_material_expressions(custom, "", masque, "")
    MEL.connect_material_property(masque, "", unreal.MaterialProperty.MP_BASE_COLOR)
    alpha = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -150, 150)
    for k, v in (("r", False), ("g", False), ("b", False), ("a", True)):
        alpha.set_editor_property(k, v)
    MEL.connect_material_expressions(custom, "", alpha, "")
    rug = MEL.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -150, 300)
    MEL.connect_material_expressions(params["RugositePave"], "", rug, "A")
    MEL.connect_material_expressions(params["RugositeJoint"], "", rug, "B")
    MEL.connect_material_expressions(alpha, "", rug, "Alpha")
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(params["Reflet"], "", unreal.MaterialProperty.MP_SPECULAR)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    EAL.save_asset(chemin)
    for nom, reglages in INSTANCES.items():
        ci = f"{DOSSIER}/{nom}"
        mi = EAL.load_asset(ci) if EAL.does_asset_exist(ci) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            nom, DOSSIER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", m)
        for k, v in reglages.items():
            MEL.set_material_instance_scalar_parameter_value(mi, k, float(v))
        EAL.save_asset(ci)


creer()
unreal.log("TSA creer_paves : M_HP_Paves et " + str(len(INSTANCES)) + " instance(s) enregistrées dans " + DOSSIER)
