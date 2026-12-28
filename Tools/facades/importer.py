"""Importe le kit de façades stylisées dans Unreal et construit sa carte d'essai (fiche TASKS/TF1-facades-stylisees.md). Script
d'Unreal, sans écran :

  python -I -B Tools/facades/lancer.py importer

1. T_FAC_Grain (la seule texture) et M_FAC_Stylise (la seule matière) dans /Game/VilleNeuve/Facades.
2. Les pièces (Saved/Claude/TF1/fbx/SM_FAC_*.fbx) dans /Game/VilleNeuve/Facades/Pieces : Nanite, collision exacte.
3. La carte /Game/VilleNeuve/Facades/L_Facades_Essai : soleil fixe de plein jour, ciel, sol, la tuile de bâtiments de la ville qui
   contient l'immeuble actuel (lue seulement, à sa place), et les immeubles du kit en composants à instances (un par pièce). Deux
   variantes au même endroit : A (couleurs franches, visible) et B (plus réaliste, cachée en jeu : les photos l'échangent).
Rien d'autre n'est touché (ni L_VilleNeuve, ni les maillages de la ville). Bilan : Saved/Claude/TF1/import.json.

La matière M_FAC_Stylise lit :
  - la couleur des sommets (teinte peinte et ombre de contact, écrites en valeurs d'écran) et leur alpha (rugosité) ;
  - UV1 = (zone, métal) : zone 0 couleur fixe, 0,2 verre, 0,5 mur, 1 accent ; UV0 : grain d'enduit (mètres) ; UV2 : place dans
    la fenêtre (stores intérieurs) ;
  - 8 nombres par instance : couleur du mur (0-2), couleur d'accent (3-5), salissure (6), hasard (7 : store intérieur baissé
    plus ou moins, vitre plus ou moins sombre ; le hasard par instance du moteur, PerInstanceRandom, valait 0 ici, et un
    nombre tiré de la position de la pièce est le même sur tous les ordinateurs).

API vérifiée dans les en-têtes 5.8 : UInstancedStaticMeshComponent::SetCustomDataValue et NumCustomDataFloats
(Engine/Source/Runtime/Engine/Classes/Components/InstancedStaticMeshComponent.h l.181 et 323) ; PerInstanceCustomData3Vector
(Engine/Source/Runtime/Engine/Private/Materials/HLSLMaterialTranslator.cpp l.14659).
"""
import glob
import json
import math
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))         # lancé par -ExecutePythonScript : essai et immeuble
import essai as ES                                                     # noqa: E402
import immeuble as IM                                                  # noqa: E402

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TF1")
FBX = os.path.join(SORTIE, "fbx")
DOSSIER = "/Game/VilleNeuve/Facades"
PIECES = DOSSIER + "/Pieces"
CARTE = DOSSIER + "/L_Facades_Essai"
TUILES = "/Game/VilleNeuve/Maillages"
ETIQUETTE = "TF1"
NB_DONNEES = 8
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
ACTEURS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
NIVEAUX = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MAILLAGES = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
SANS_COLLISION = ("Store", "Enseigne_A", "Enseigne_B", "Enseigne_Banque", "Enseigne_Armurerie", "Enseigne_Police",
                  "Enseigne_Hyper", "Enseigne_Parking", "Porte_Vitree", "Porte_Bois", "Porte_Acier", "Rayonnage", "Grille_Vitrine",
                  "Lierre", "Lanterne_Mur", "Massif_Hortensias", "Loin_Ville", "Loin_Colline", "Bac_Fenetre", "Feuilles_Mortes",
                  "Enseigne_Boulangerie", "Enseigne_Fromagerie", "Enseigne_Fleurs", "Enseigne_Cafe", "Ardoise")
SANS_OMBRE = ("Sol_Trottoir", "Sol_Chaussee", "Vitre",      # la coque de la boutique porte ombre : sa lampe ne sort que par la porte
              "Sol_Paves", "Sol_Dalles", "Sol_Herbe", "Sol_Terre", "Toit_Zinc", "Loin_Ville", "Loin_Colline", "Feuilles_Mortes")
HETRES = "/Game/CityStreets/Meshes/Foliage/Trees/SM_BeechTree0%d"   # arbres du pack du créateur (règle : le décor vient des packs)
H_ARBRE_CM = 780.0
bilan = {"notes": []}


def note(texte):
    unreal.log("TF1 : " + texte)
    bilan["notes"].append(texte)


def lineaire(h):
    h = h.lstrip("#")
    return [(int(h[i:i + 2], 16) / 255.0) ** 2.2 for i in (0, 2, 4)]


# ---------------------------------------------------------------- texture et matière

def texture():
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = os.path.join(FBX, "T_FAC_Grain.png"), DOSSIER, "T_FAC_Grain"
    t.replace_existing, t.automated, t.save = True, True, False
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset(DOSSIER + "/T_FAC_Grain")
    if tex is None:
        raise RuntimeError("T_FAC_Grain non importée")
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    EAL.save_loaded_asset(tex, False)
    return tex


def matiere(tex):
    chemin = DOSSIER + "/M_FAC_Stylise"
    m = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else OUTILS.create_asset(
        "M_FAC_Stylise", DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    compteur = [0]

    def E(classe, **props):
        compteur[0] += 1
        e = MEL.create_material_expression(m, classe, -2000 + (compteur[0] % 10) * 180, -900 + (compteur[0] // 10) * 160)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def L(source, cible, entree):
        """source : une expression, ou (expression, sortie)."""
        a, sortie = source if isinstance(source, tuple) else (source, "")
        if not MEL.connect_material_expressions(a, sortie, cible, entree):
            raise RuntimeError(f"liaison refusée : {a.get_name()}.{sortie} -> {cible.get_name()}.{entree}")

    def op(classe, a, b, **props):
        """Opération à deux entrées A et B ; un nombre devient la constante de l'entrée."""
        for nom, v in (("const_a", a), ("const_b", b)):
            if isinstance(v, (int, float)):
                props[nom] = float(v)
        e = E(classe, **props)
        for nom, v in (("A", a), ("B", b)):
            if not isinstance(v, (int, float)):
                L(v, e, nom)
        return e

    def fois(a, b):
        return op(unreal.MaterialExpressionMultiply, a, b)

    def moins(a, b):
        return op(unreal.MaterialExpressionSubtract, a, b)

    def plus(a, b):
        return op(unreal.MaterialExpressionAdd, a, b)

    def un(classe, a, entree=""):
        e = E(classe)
        L(a, e, entree)
        return e

    def sature(a):
        return un(unreal.MaterialExpressionSaturate, a)

    def frac(a):
        return un(unreal.MaterialExpressionFrac, a)

    def melange(a, b, alpha):
        props = {}
        for nom, v in (("const_a", a), ("const_b", b), ("const_alpha", alpha)):
            if isinstance(v, (int, float)):
                props[nom] = float(v)
        e = E(unreal.MaterialExpressionLinearInterpolate, **props)
        for nom, v in (("A", a), ("B", b), ("Alpha", alpha)):
            if not isinstance(v, (int, float)):
                L(v, e, nom)
        return e

    def canal(a, c):
        e = E(unreal.MaterialExpressionComponentMask, r=c == "r", g=c == "g", b=c == "b", a=False)
        L(a, e, "")
        return e

    def marche(a, seuil, pente=200.0):                       # 0 sous le seuil, 1 au-dessus
        return sature(fois(moins(a, seuil), pente))

    def echantillon(u, v):
        uv = E(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0, u_tiling=u, v_tiling=v)
        t = E(unreal.MaterialExpressionTextureSample, texture=tex, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        L(uv, t, "UVs")
        return t

    blanc = unreal.LinearColor(1, 1, 1, 1)
    sommets = E(unreal.MaterialExpressionVertexColor)
    rugosite = (sommets, "A")
    peint = E(unreal.MaterialExpressionPower, const_exponent=2.2)      # sommets écrits en valeurs d'écran
    L(sommets, peint, "Base")
    donnees = E(unreal.MaterialExpressionTextureCoordinate, coordinate_index=1)
    zone, metal = canal(donnees, "r"), canal(donnees, "g")
    s10, s35, accent = marche(zone, 0.10), marche(zone, 0.35), marche(zone, 0.75)
    verre, mur = moins(s10, s35), moins(s35, accent)
    mat = sature(fois(moins(rugosite, 0.7), 10.0))            # surfaces mates : enduit, pierre (pas le verre, le métal, la peinture)
    # --- teinte de l'instance
    t_mur = E(unreal.MaterialExpressionPerInstanceCustomData3Vector, data_index=0, const_default_value=blanc)
    t_acc = E(unreal.MaterialExpressionPerInstanceCustomData3Vector, data_index=3, const_default_value=blanc)
    sal = E(unreal.MaterialExpressionPerInstanceCustomData, data_index=6, const_default_value=IM.SALISSURE)
    c1 = E(unreal.MaterialExpressionConstant3Vector, constant=blanc)
    c = fois(fois(peint, melange(c1, t_mur, mur)), melange(c1, t_acc, accent))
    # --- grain d'enduit (1,7 m par motif) : il éclaircit et fonce un peu la couleur, et donne la normale
    fin = echantillon(0.6, 0.6)
    c = fois(c, plus(1.0, fois(fois(moins(canal((fin, "RGB"), "r"), 0.5), 0.30), mat)))
    # --- salissure peinte, dosée par immeuble : variation lente de la teinte (14 m) et coulures de pluie (bandes verticales)
    lente = melange(0.86, 1.08, (echantillon(0.07, 0.07), "B"))
    coulures = melange(0.68, 1.07, (echantillon(0.33, 0.012), "B"))
    c = fois(c, melange(1.0, fois(lente, coulures), fois(sal, mat)))
    # --- vitres : plus ou moins sombres d'une fenêtre à l'autre, store intérieur clair baissé au hasard (2 fenêtres sur 3)
    hasard = E(unreal.MaterialExpressionPerInstanceCustomData, data_index=7, const_default_value=0.5)
    c = fois(c, melange(1.0, melange(0.72, 1.18, frac(fois(hasard, 5.77))), verre))
    place = canal(E(unreal.MaterialExpressionTextureCoordinate, coordinate_index=2), "g")
    hauteur = plus(0.30, fois(frac(fois(hasard, 7.13)), 0.62))
    a_store = fois(fois(marche(moins(place, hauteur), 0.0, 80.0), marche(frac(fois(hasard, 3.31)), 0.33, 1000.0)), verre)
    lames = melange(0.84, 1.0, marche(frac(fois(place, 26.0)), 0.16, 10.0))
    store = fois(E(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.80, 0.75, 0.64, 1.0)), lames)
    c = melange(c, store, a_store)
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    # --- une face marquée « métal = 1 » éclaire (verre des lanternes) : sa couleur peinte, de jour comme de nuit
    lum = marche(metal, 0.9)
    emissif = fois(fois(c, lum), 14.0)
    # --- la nuit (MPC_VN_Meteo.Nuit, réglé par le ciel du jeu comme pour les immeubles actuels) : 4 fenêtres sur 10 s'allument
    mpc = EAL.load_asset("/Game/VilleNeuve/Materiaux/MPC_VN_Meteo")
    if mpc is not None:
        nuit = E(unreal.MaterialExpressionCollectionParameter, collection=mpc, parameter_name="Nuit")
        allumee = fois(fois(marche(frac(fois(hasard, 9.37)), 0.60, 1000.0), verre), nuit)
        # dosage : 0,9 au plus (13/11 : à 2,6 les fenêtres sortaient blanches sur la capture de nuit) ; à régler avec le ciel de S15
        chaude = E(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.22, 0.13, 0.055, 1.0))  # 27/12 : 0,9 sortait blanc avec la nuit de TG3
        emissif = plus(emissif, fois(fois(chaude, melange(1.0, lames, a_store)), allumee))
    else:
        note("MPC_VN_Meteo absente : pas de fenêtres allumées la nuit")
    MEL.connect_material_property(emissif, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(melange(rugosite, 0.65, a_store), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(fois(melange(metal, 0.0, a_store), moins(1.0, lum)), "", unreal.MaterialProperty.MP_METALLIC)
    # --- normale : la pente du grain, sur les surfaces mates seulement
    rg = E(unreal.MaterialExpressionComponentMask, r=True, g=True, b=False, a=False)
    L((fin, "RGB"), rg, "")
    pente = fois(moins(rg, 0.5), fois(mat, 0.9))
    n3 = E(unreal.MaterialExpressionAppendVector)
    L(pente, n3, "A")
    L(E(unreal.MaterialExpressionConstant, r=1.0), n3, "B")
    MEL.connect_material_property(un(unreal.MaterialExpressionNormalize, n3, "VectorInput"), "", unreal.MaterialProperty.MP_NORMAL)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)
    return m


def matiere_parquet(tex):
    """Lames de chene verni au format reel, quelle que soit la taille de la salle."""
    nom = "M_FAC_Parquet"
    chemin = DOSSIER + "/" + nom
    m = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else OUTILS.create_asset(
        nom, DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    code = r"""
float2 p = Pos.xy;
float2 uv = p / float2(155.0, 17.5);
float rangee = floor(uv.y);
uv.x += frac(rangee * 0.618034);
float2 id = floor(uv);
float hasard = frac(sin(dot(fmod(id, 4096.0),float2(12.9898,78.233)))*43758.5453);
float2 local = frac(uv);
float2 e = local - 0.5;
float2 dist = (0.5-abs(e))*float2(155.0,17.5);
float2 empreinte = max(fwidth(p),0.015);
float2 joint = 1.0-smoothstep(float2(0,0),0.16+empreinte,dist);
joint *= saturate(0.26/empreinte);
float2 biseau = sign(e)*joint;
float bord = max(joint.x,joint.y);
// Le veinage change de phase a chaque lame. Les derivees restent continues aux joints.
float2 bois = p/float2(235.0,32.0);
float2 coord = bois + float2(hasard,hasard*7.0);
float3 grain = Texture2DSampleGrad(Grain,GrainSampler,coord,ddx(bois),ddy(bois)).rgb;
float onde = sin(6.2831853*(local.y*13.0 + grain.b*1.35 + hasard*2.7 + 0.24*sin(9.0*local.x)));
float fil = onde*(1.0-smoothstep(0.18,0.82,empreinte.y));
float3 chene = lerp(float3(0.20,0.102,0.051), float3(0.36,0.208,0.112),hasard);
chene *= (0.75+0.47*grain.r+0.052*fil)*(1.0-0.60*bord);
Rug = saturate(0.28+0.105*hasard+0.08*(grain.b-0.5)+0.30*bord);
Normale = normalize(float3(0.16*biseau + float2(0.012,0.035)*(grain.rg-0.5),1.0));
return chene;
"""
    noeud = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -400, 0)
    noeud.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    sorties = []
    for nom_sortie, ty in (("Rug", unreal.CustomMaterialOutputType.CMOT_FLOAT1), ("Normale", unreal.CustomMaterialOutputType.CMOT_FLOAT3)):
        sortie = unreal.CustomOutput()
        sortie.set_editor_property("output_name", nom_sortie)
        sortie.set_editor_property("output_type", ty)
        sorties.append(sortie)
    noeud.set_editor_property("additional_outputs", sorties)
    entrees = []
    for nom_entree in ("Pos", "Grain"):
        entree = unreal.CustomInput()
        entree.set_editor_property("input_name", nom_entree)
        entrees.append(entree)
    noeud.set_editor_property("inputs", entrees)
    noeud.set_editor_property("code", code)
    grain = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObject, -850, 150)
    grain.set_editor_property("texture", tex)
    grain.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    position = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -850, 0)
    prop = unreal.MaterialProperty
    liens = [MEL.connect_material_expressions(grain, "", noeud, "Grain"),
             MEL.connect_material_expressions(position, "", noeud, "Pos"),
             MEL.connect_material_property(noeud, "", prop.MP_BASE_COLOR),
             MEL.connect_material_property(noeud, "Rug", prop.MP_ROUGHNESS),
             MEL.connect_material_property(noeud, "Normale", prop.MP_NORMAL)]
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    m.set_editor_property("tangent_space_normal", False)
    erreurs = MEL.recompile_material(m)
    if not all(liens) or erreurs or not EAL.save_loaded_asset(m, False):
        raise RuntimeError(f"Parquet : {liens} {erreurs}")
    return m


def matiere_vitre():
    """M_FAC_Vitre : le verre transparent des devantures (on voit la boutique), plus opaque et plus brillant de biais (Fresnel) ;
    il reflète le ciel. Translucide : pas de Nanite pour ses pièces (4 à 7 carrés par immeuble)."""
    chemin = DOSSIER + "/M_FAC_Vitre"
    m = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else OUTILS.create_asset(
        "M_FAC_Vitre", DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    # couleur : le reflet peint dans les sommets de la pièce (dégradé bleu et bandes claires en biais)
    sommets = MEL.create_material_expression(m, unreal.MaterialExpressionVertexColor, -900, 0)
    teinte = MEL.create_material_expression(m, unreal.MaterialExpressionPower, -700, 0)
    teinte.set_editor_property("const_exponent", 2.2)
    MEL.connect_material_expressions(sommets, "", teinte, "Base")
    MEL.connect_material_property(teinte, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for prop, valeur, y in ((unreal.MaterialProperty.MP_ROUGHNESS, 0.04, 150), (unreal.MaterialProperty.MP_SPECULAR, 1.0, 300)):
        c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -600, y)
        c.set_editor_property("r", valeur)
        MEL.connect_material_property(c, "", prop)
    biais = MEL.create_material_expression(m, unreal.MaterialExpressionFresnel, -800, 450)
    biais.set_editor_property("exponent", 3.0)
    biais.set_editor_property("base_reflect_fraction", 0.05)
    op = MEL.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -500, 450)
    op.set_editor_property("const_a", 0.16)
    op.set_editor_property("const_b", 0.85)
    MEL.connect_material_expressions(biais, "", op, "Alpha")
    # les bandes claires du reflet peint (rouge des sommets fort) et le haut de la vitre sont plus opaques : on lit une vitre
    bande = MEL.create_material_expression(m, unreal.MaterialExpressionSubtract, -900, 650)
    bande.set_editor_property("const_b", 0.30)
    MEL.connect_material_expressions(sommets, "R", bande, "A")
    bande2 = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -750, 650)
    bande2.set_editor_property("const_b", 0.75)
    MEL.connect_material_expressions(bande, "", bande2, "A")
    bande3 = MEL.create_material_expression(m, unreal.MaterialExpressionSaturate, -600, 650)
    MEL.connect_material_expressions(bande2, "", bande3, "")
    somme = MEL.create_material_expression(m, unreal.MaterialExpressionAdd, -350, 500)
    MEL.connect_material_expressions(op, "", somme, "A")
    MEL.connect_material_expressions(bande3, "", somme, "B")
    borne = MEL.create_material_expression(m, unreal.MaterialExpressionSaturate, -200, 500)
    MEL.connect_material_expressions(somme, "", borne, "")
    MEL.connect_material_property(borne, "", unreal.MaterialProperty.MP_OPACITY)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)
    return m


# ---------------------------------------------------------------- pièces

def importer_piece(chemin, mat):
    nom = os.path.splitext(os.path.basename(chemin))[0]
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = chemin, PIECES, nom
    t.replace_existing, t.automated, t.save = True, True, False
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    d = ui.get_editor_property("static_mesh_import_data")
    d.set_editor_property("combine_meshes", True)
    d.set_editor_property("auto_generate_collision", False)
    d.set_editor_property("generate_lightmap_u_vs", False)
    d.set_editor_property("import_uniform_scale", 1.0)
    d.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    d.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    t.options = ui
    t.factory = unreal.FbxFactory()
    OUTILS.import_asset_tasks([t])
    sm = EAL.load_asset(f"{PIECES}/{nom}")
    if sm is None:
        raise RuntimeError(f"pièce non importée : {chemin}")
    sm.set_material(0, mat)
    court = nom[len("SM_FAC_"):]
    if court not in SANS_COLLISION:
        # collision exacte (les triangles) : on passe par les portes ouvertes, on marche sur le toit et sur le rebord
        corps = sm.get_editor_property("body_setup")
        corps.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    ns = sm.get_editor_property("nanite_settings")
    ns.set_editor_property("enabled", court != "Vitre")      # le verre transparent n'est pas dessiné par Nanite
    MAILLAGES.set_nanite_settings(sm, ns, True)
    EAL.save_loaded_asset(sm, False)
    b = sm.get_bounding_box()
    return sm, [round(v, 1) for v in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)]


# ---------------------------------------------------------------- carte d'essai

def finir(acteur, nom, etiquettes=()):
    acteur.set_actor_label(nom)
    acteur.tags = [ETIQUETTE] + list(etiquettes)
    return acteur


def composant_instances(acteur):
    sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    racine = sds.k2_gather_subobject_data_for_instance(acteur)[0]
    params = unreal.AddNewSubobjectParams(parent_handle=racine, new_class=unreal.HierarchicalInstancedStaticMeshComponent,
                                          blueprint_context=None)
    poignee, raison = sds.add_new_subobject(params)
    if not unreal.SubobjectDataBlueprintFunctionLibrary.is_handle_valid(poignee):
        raise RuntimeError(f"composant à instances refusé : {raison}")
    return unreal.SubobjectDataBlueprintFunctionLibrary.get_object(unreal.SubobjectDataBlueprintFunctionLibrary.get_data(poignee))


def poser(nom, pieces, maillages, etiquettes=(), cache=False):
    """Un acteur, un composant à instances par pièce ; pieces : (pièce, position cm, lacet, échelle, mur, accent, salissure
    [, pente]) ; pente (degrés, repère du kit) : le bout +X de la pièce descend, donc tangage d'Unreal = -pente."""
    acteur = finir(ACTEURS.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0)), nom, etiquettes)
    par_piece = {}
    for p in pieces:
        par_piece.setdefault(p[0], []).append(p)
    for piece, liste in sorted(par_piece.items()):
        h = composant_instances(acteur)
        h.set_static_mesh(maillages[piece])
        h.set_editor_property("num_custom_data_floats", NB_DONNEES)
        if piece in SANS_COLLISION or cache:
            h.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        else:
            h.set_collision_profile_name("BlockAll")
        h.set_editor_property("cast_shadow", piece not in SANS_OMBRE)
        for _, pos, lacet, ech, mur, accent, salissure, *reste in liste:
            i = h.add_instance(unreal.Transform(unreal.Vector(*pos), unreal.Rotator(roll=0, pitch=-(reste[0] if reste else 0.0),
                                                                                    yaw=lacet), unreal.Vector(*ech)), True)
            # hasard de l'instance : tiré de sa position (le même à chaque import et sur chaque ordinateur)
            hasard = math.modf(abs(math.sin(pos[0] * 0.0127 + pos[1] * 0.0311 + pos[2] * 0.0473) * 43758.5453))[0]
            for k, v in enumerate(lineaire(mur) + lineaire(accent) + [salissure, hasard]):
                h.set_custom_data_value(i, k, v, False)
    if cache:
        acteur.set_actor_hidden_in_game(True)
    return len(par_piece)


def lumiere(scene):
    # soleil fixe de plein jour (la carte d'essai ne dépend pas du ciel du jeu, en cours de remplacement) : 50° de hauteur, il
    # éclaire les façades sur rue de trois quarts ; ombres en cascades (les ombres virtuelles sont coupées dans les lanceurs)
    az = math.degrees(math.atan2(-scene.n[1], -scene.n[0])) + 40.0
    soleil = finir(ACTEURS.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 3000),
                                                  unreal.Rotator(roll=0, pitch=-50.0, yaw=az)), "TF1_Soleil")
    c = soleil.get_component_by_class(unreal.DirectionalLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity", 7.0)
    c.set_editor_property("dynamic_shadow_distance_movable_light", 30000.0)
    c.set_editor_property("dynamic_shadow_cascades", 4)
    c.set_editor_property("cascade_distribution_exponent", 2.6)
    finir(ACTEURS.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)), "TF1_Ciel")
    finir(ACTEURS.spawn_actor_from_class(unreal.VolumetricCloud, unreal.Vector(0, 0, 0)), "TF1_Nuages")
    ciel = finir(ACTEURS.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500)), "TF1_LumiereCiel")
    cc = ciel.get_component_by_class(unreal.SkyLightComponent)
    cc.set_mobility(unreal.ComponentMobility.MOVABLE)
    cc.set_editor_property("real_time_capture", True)
    cc.set_editor_property("intensity", 1.1)
    brume = finir(ACTEURS.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0)), "TF1_Brume")
    b = brume.get_component_by_class(unreal.ExponentialHeightFogComponent)
    b.set_mobility(unreal.ComponentMobility.MOVABLE)
    b.set_editor_property("fog_density", 0.004)


def carte(maillages):
    scene = ES.Scene()
    if EAL.does_asset_exist(CARTE):
        NIVEAUX.load_level(CARTE)
        for a in [a for a in ACTEURS.get_all_level_actors() if ETIQUETTE in [str(t) for t in a.tags]]:
            ACTEURS.destroy_actor(a)
    elif not NIVEAUX.new_level(CARTE):
        raise RuntimeError("new_level a échoué")
    lumiere(scene)
    # l'immeuble actuel : la tuile de bâtiments de la ville qui le contient, à sa place (origine du monde)
    x, y = scene.centre_ancien[0] * 100.0, scene.centre_ancien[1] * 100.0
    tuiles = []
    for chemin in sorted(EAL.list_assets(TUILES, recursive=False)):
        if "SM_VN_Batiments_" not in chemin:
            continue
        sm = EAL.load_asset(chemin.split(".")[0])
        b = sm.get_bounding_box()
        if b.min.x <= x <= b.max.x and b.min.y <= y <= b.max.y:
            finir(ACTEURS.spawn_actor_from_object(sm, unreal.Vector(0, 0, 0)), "TF1_Ancien_" + sm.get_name())
            tuiles.append(sm.get_name())
    if not tuiles:
        raise RuntimeError(f"aucune tuile SM_VN_Batiments_* ne contient {ES.ANCIEN}")
    note(f"immeuble actuel {ES.ANCIEN} : tuile(s) {tuiles}")
    # le sol : trottoir (4,5 m devant les façades) et chaussée
    sols = [("Sol_Trottoir", scene.monde(-70.0, -4.5, 0.0), scene.lacet, (150.0, 49.5, 1.0), "#FFFFFF", "#FFFFFF", 0.0),
            ("Sol_Chaussee", scene.monde(-70.0, -74.5, -0.03), scene.lacet, (150.0, 78.0, 1.0), "#FFFFFF", "#FFFFFF", 0.0)]
    poser("TF1_Sol", sols, maillages)
    total = 0

    hetres = [EAL.load_asset(HETRES % k) for k in (1, 2, 3) if EAL.does_asset_exist(HETRES % k)]
    note(f"arbres : {len(hetres)} hêtres du pack CityStreets" if hetres else "arbres : pack absent, arbre du kit à la place")

    def immeuble(sc, im, etiquette):
        pieces = [(p["piece"],) + sc.piece(im, p) + (p["mur"], p["accent"], p["salissure"], p.get("pente", 0.0))
                  for p in im["pieces"]]
        if hetres:                                           # les arbres : ceux du pack du créateur, pas ceux du kit
            arbres = [p for p in pieces if p[0] == "Arbre_Rue"]
            pieces = [p for p in pieces if p[0] != "Arbre_Rue"]
            for k, (_, pos, lacet, *_r) in enumerate(arbres):
                sm = hetres[k % len(hetres)]
                b = sm.get_bounding_box()
                a = finir(ACTEURS.spawn_actor_from_object(sm, unreal.Vector(pos[0], pos[1], pos[2] - 10.0),
                                                          unreal.Rotator(roll=0, pitch=0, yaw=lacet)),
                          f"TF1_Arbre_{im['nom']}_{k}", (etiquette,))
                e = H_ARBRE_CM / max(1.0, b.max.z - b.min.z) * (0.9 + 0.2 * ((k * 37) % 10) / 10.0)
                a.set_actor_scale3d(unreal.Vector(e, e, e))
        if not pieces:
            return 0
        n = poser(f"TF1_{im['nom']}", pieces, maillages, (etiquette,))
        note(f"{im['nom']} : {len(pieces)} instances, {n} composants (un appel de dessin par pièce)")
        # une lampe dans la boutique (provisoire, comme sa coque) : on voit l'intérieur par la porte et les vitrines
        coque = next((p for p in im["pieces"] if p["piece"] in ("RDC_Coque", "Int_Sol")), None)
        if coque:
            pos = sc.monde(im["x"] + coque["x"] + coque["ex"] / 2, im["y"] + coque["y"] + min(2.5, coque["ey"] / 2), 2.6)
            lampe = finir(ACTEURS.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*pos)), "TF1_Lampe_" + im["nom"])
            cl = lampe.get_component_by_class(unreal.PointLightComponent)
            cl.set_mobility(unreal.ComponentMobility.MOVABLE)
            cl.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
            cl.set_editor_property("intensity", 90.0)
            cl.set_editor_property("attenuation_radius", 800.0)
            cl.set_editor_property("light_color", unreal.Color(r=255, g=226, b=190, a=255))
            cl.set_editor_property("cast_shadows", True)        # sinon elle éclaire la façade à travers le mur
        return n
    # le témoin et son voisin (palette A, choisie par le créateur ; la variante B reste dans immeuble.temoins("B"), non posée)
    for im in ES.immeubles("A"):
        total += immeuble(scene, im, "TF1_KIT_A")
    # les autres familles, sur leur terrain (3 km plus loin)
    terrain = ES.SceneFamilles()
    poser("TF1_Sol_Familles", [
        ("Sol_Trottoir", terrain.monde(-40.0, -4.5, 0.0), terrain.lacet, (520.0, 70.0, 1.0), "#FFFFFF", "#FFFFFF", 0.0),
        ("Sol_Chaussee", terrain.monde(-40.0, -164.5, -0.03), terrain.lacet, (520.0, 168.0, 1.0), "#FFFFFF", "#FFFFFF", 0.0)],
        maillages)
    for im in terrain.immeubles():
        immeuble(terrain, im, "TF1_FAMILLES")
    # la rue témoin en pente (image cible_3 du créateur), à 2 km : maisons de pierre, sols pavés, mobilier, lointain
    rue = ES.SceneRue()
    for im in rue.immeubles():
        immeuble(rue, im, "TF1_RUE")
    for k, pos in enumerate(rue.lampes()):                   # une lampe par lanterne : sans ombre (23 lampes), portée courte
        lampe = finir(ACTEURS.spawn_actor_from_class(unreal.PointLight, unreal.Vector(pos[0], pos[1], pos[2] - 35.0)),
                      f"TF1_Lanterne_{k}", ("TF1_RUE",))
        cl = lampe.get_component_by_class(unreal.PointLightComponent)
        cl.set_mobility(unreal.ComponentMobility.MOVABLE)
        cl.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        cl.set_editor_property("intensity", 22.0)
        cl.set_editor_property("attenuation_radius", 650.0)
        cl.set_editor_property("light_color", unreal.Color(r=255, g=176, b=96, a=255))
        cl.set_editor_property("cast_shadows", False)
    # la rangée de maisons de pierre sur terrain plat (pierre.py : la règle pour la carte)
    vieille = ES.ScenePierre()
    poser("TF1_Sol_Pierre", [
        ("Sol_Trottoir", vieille.monde(-40.0, -4.5, 0.0), vieille.lacet, (200.0, 60.0, 1.0), "#FFFFFF", "#FFFFFF", 0.0),
        ("Sol_Chaussee", vieille.monde(-40.0, -124.5, -0.03), vieille.lacet, (200.0, 128.0, 1.0), "#FFFFFF", "#FFFFFF", 0.0)],
        maillages)
    for im in vieille.immeubles():
        immeuble(vieille, im, "TF1_PIERRE")
    v = scene.vues()[0]
    finir(ACTEURS.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(v[1][0], v[1][1], v[1][2] + 100.0),
                                         unreal.Rotator(roll=0, pitch=0, yaw=v[3])), "TF1_Depart")
    if not NIVEAUX.save_current_level():
        raise RuntimeError("carte non enregistrée")
    return total


def une_piece(noms):
    """FAC_SEULES="M_RDC_Porte_Boutique" : ces pièces seulement, avec la matière déjà là (rien d'autre n'est refait)."""
    mat = EAL.load_asset(DOSSIER + "/M_FAC_Stylise")
    for nom in noms:
        _, boite = importer_piece(os.path.join(FBX, f"SM_FAC_{nom}.fbx"), mat)
        unreal.log(f"TF1 pièce importée : {nom} {boite}")


def main():
    seules = [n for n in os.environ.get("FAC_SEULES", "").split(",") if n]
    if seules:
        return une_piece(seules)
    tex = texture()
    mat = matiere(tex)
    maillages, boites = {}, {}
    verre = matiere_vitre()
    parquet = matiere_parquet(tex)
    special = {"SM_FAC_Vitre.fbx": verre, "SM_FAC_Int_Sol.fbx": parquet}
    for chemin in sorted(glob.glob(os.path.join(FBX, "SM_FAC_*.fbx"))):
        sm, boite = importer_piece(chemin, special.get(os.path.basename(chemin), mat))
        court = sm.get_name()[len("SM_FAC_"):]
        maillages[court], boites[court] = sm, boite
    bilan["boites_cm"] = boites
    # une pièce retirée du kit (plus de FBX) quitte aussi le dossier des pièces
    for chemin in EAL.list_assets(PIECES, recursive=False):
        nom = chemin.split(".")[0].rsplit("/", 1)[1]
        if nom.startswith("SM_FAC_") and nom[len("SM_FAC_"):] not in maillages:
            EAL.delete_asset(chemin.split(".")[0])
            note(f"pièce retirée du kit : {nom}")
    # contrôle du repère : le store descend vers la rue (Blender y de -1,28 à 0) ; dans Unreal la rue doit être du côté des Y
    # positifs de la pièce (y de 0 à 128)
    s = boites["Store"]
    if not (s[4] > 100.0 and s[1] > -10.0):
        raise RuntimeError(f"repère inattendu : boîte du store {s} (y attendu de 0 à 128 cm)")
    note(f"{len(maillages)} pièces importées (Nanite) ; repère contrôlé sur le store {s}")
    bilan["composants"] = carte(maillages)
    EAL.save_directory(DOSSIER, only_if_is_dirty=True, recursive=True)
    disque = os.path.join(RACINE, "Content", "VilleNeuve", "Facades")
    bilan["disque_ko"] = round(sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(disque) for f in fs) / 1024.0)
    note("terminé")


try:
    main()
except Exception as e:                                       # l'erreur va dans le bilan : le lanceur la lit
    bilan["erreur"] = repr(e)
    unreal.log_error(f"TF1 ERREUR : {e!r}")
    raise
finally:
    os.makedirs(SORTIE, exist_ok=True)
    with open(os.path.join(SORTIE, "import.json"), "w", encoding="utf-8") as f:
        json.dump(bilan, f, ensure_ascii=False, indent=1)
