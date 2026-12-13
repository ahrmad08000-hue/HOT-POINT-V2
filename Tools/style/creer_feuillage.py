"""Feuillage en masses simples aux couleurs franches (S15, 13/11 ; ordre du chef, consigne §16 : dessin animé comme Fortnite /
ROB RUN) : mêmes arbres des packs, seule la matière des feuilles change (rien n'est modifié dans les packs : instances à part,
posées en jeu par Tools/style/versions.py --arbres, puis dans la construction de S9 si validé).

  python -I Tools/style/lancer.py creer_feuillage   -> /Game/HotPoint/Style/M_HP_Feuillage et MI_HP_Feuillage_*

Méthode éprouvée des arbres stylisés (« spherical / proxy normals » : les normales des cartes de feuilles sont remplacées par
celles d'une boule autour du houppier, l'arbre s'éclaire alors comme une seule masse, sans le bruit des centaines de cartes) :
  - normale = direction (pixel - centre du houppier), mélangée un peu à la vraie ; centre = position de l'instance + hauteur
    réglable (MaterialTemplate.ush l.1878-1896 : pour les instances, « Object Position » = origine de l'instance) ;
  - couleur = dégradé franc du bas (ombre colorée) vers le haut (lumière), variation par arbre (hachage de sa position), un peu
    du détail de la texture d'origine (Detail) ;
  - transparence = celle de la texture de feuilles d'origine, même seuil : aucune feuille perdue (le biais de mip du 13/11 midi
    les effaçait ; ici aucune texture n'est floutée).
"""
import json
import os
import unreal

DOSSIER = "/Game/HotPoint/Style"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
# rempli d'après Tools/style/lire_arbres.py : matière d'origine -> texture de feuilles (couleur + transparence en alpha) et seuil
TABLE = os.path.join(RACINE, "Tools", "style", "feuillage.json")

COULEUR = r"""
float3 o = ObjPos.xyz;
float h = saturate((Pos.z - o.z - Base) / max(Hauteur, 1.0));
float k = frac(sin(dot(floor(o.xy / 50.0), float2(12.9898, 78.233))) * 43758.5453);      // une teinte par arbre
float3 c = lerp(CouleurBas.rgb, CouleurHaut.rgb, smoothstep(0.0, 1.0, h));
c *= lerp(1.0 - Variation, 1.0 + Variation, k);
float l = dot(Tex.rgb, float3(0.299, 0.587, 0.114));
c *= lerp(1.0, saturate(l / max(LumMoyenne, 0.01)), Detail);
return c;
"""
NORMALE = r"""
float3 centre = ObjPos.xyz + float3(0, 0, Centre);
float3 s = normalize(Pos.xyz - centre);
return normalize(lerp(Vn.xyz, s, Spherique));
"""
SCALAIRES = [("Base", 250.0), ("Hauteur", 900.0), ("Variation", 0.12), ("Detail", 0.25), ("LumMoyenne", 0.25), ("Centre", 700.0),
             ("Spherique", 0.85), ("Rugosite", 0.8), ("Reflet", 0.2)]
VECTEURS = [("CouleurBas", (0.05, 0.16, 0.06)), ("CouleurHaut", (0.32, 0.58, 0.12))]


def custom(m, code, noms, x, y, desc):
    c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, x, y)
    c.set_editor_property("code", code)
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    c.set_editor_property("description", desc)
    entrees = []
    for n in noms:
        e = unreal.CustomInput()
        e.set_editor_property("input_name", n)
        entrees.append(e)
    c.set_editor_property("inputs", entrees)
    return c


def maitre(clip):
    nom = "M_HP_Feuillage"
    chemin = f"{DOSSIER}/{nom}"
    if EAL.does_asset_exist(chemin):
        EAL.delete_asset(chemin)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("tangent_space_normal", False)          # la normale est donnée dans le repère du monde
    m.set_editor_property("opacity_mask_clip_value", clip)
    tex = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -1300, 0)
    tex.set_editor_property("parameter_name", "Feuilles")
    pos = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1300, -300)
    obj = MEL.create_material_expression(m, unreal.MaterialExpressionObjectPositionWS, -1300, -200)
    vn = MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -1300, 300)
    params = {}
    y = 400
    for n, d in SCALAIRES:
        p = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -1300, y)
        p.set_editor_property("parameter_name", n)
        p.set_editor_property("default_value", d)
        params[n] = p
        y += 70
    for n, (r, g, b) in VECTEURS:
        p = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -1300, y)
        p.set_editor_property("parameter_name", n)
        p.set_editor_property("default_value", unreal.LinearColor(r, g, b, 1))
        params[n] = p
        y += 70
    cc = custom(m, COULEUR, ["Pos", "ObjPos", "Tex", "Base", "Hauteur", "Variation", "Detail", "LumMoyenne", "CouleurBas",
                             "CouleurHaut"], -600, -100, "Couleur du feuillage")
    MEL.connect_material_expressions(pos, "", cc, "Pos")
    MEL.connect_material_expressions(obj, "", cc, "ObjPos")
    MEL.connect_material_expressions(tex, "RGB", cc, "Tex")
    for n in ("Base", "Hauteur", "Variation", "Detail", "LumMoyenne", "CouleurBas", "CouleurHaut"):
        MEL.connect_material_expressions(params[n], "", cc, n)
    cn = custom(m, NORMALE, ["Pos", "ObjPos", "Vn", "Centre", "Spherique"], -600, 250, "Normale en boule (houppier)")
    MEL.connect_material_expressions(pos, "", cn, "Pos")
    MEL.connect_material_expressions(obj, "", cn, "ObjPos")
    MEL.connect_material_expressions(vn, "", cn, "Vn")
    MEL.connect_material_expressions(params["Centre"], "", cn, "Centre")
    MEL.connect_material_expressions(params["Spherique"], "", cn, "Spherique")
    MEL.connect_material_property(cc, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(cn, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(tex, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    MEL.connect_material_property(params["Rugosite"], "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(params["Reflet"], "", unreal.MaterialProperty.MP_SPECULAR)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    EAL.save_asset(chemin)
    return m


def creer():
    t = json.load(open(TABLE, encoding="utf-8"))
    m = maitre(t.get("seuil", 0.33))
    for nom, r in t["instances"].items():
        ci = f"{DOSSIER}/{nom}"
        if EAL.does_asset_exist(ci):
            EAL.delete_asset(ci)
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, unreal.MaterialInstanceConstant,
                                                                    unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", m)
        MEL.set_material_instance_texture_parameter_value(mi, "Feuilles", unreal.load_asset(r["texture"]))
        for k, v in r.get("scalaires", {}).items():
            MEL.set_material_instance_scalar_parameter_value(mi, k, float(v))
        for k, v in r.get("couleurs", {}).items():
            MEL.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(v[0], v[1], v[2], 1))
        EAL.save_asset(ci)
    unreal.log(f"TSA creer_feuillage : M_HP_Feuillage et {len(t['instances'])} instances")


creer()
