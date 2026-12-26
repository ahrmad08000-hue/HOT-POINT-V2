"""TG2 (26/12) : les arbres de Tools/nature/arbres.py dans Unreal : /Game/VilleNeuve/Nature (éditeur ouvert, par le MCP). Relançable.
Matières : M_NAT_Feuilles (lumière au travers, vent léger, normale de la touffe des deux côtés de la feuille), M_NAT_Ecorce (texture peinte)."""
import glob
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
FBX, IMAGES = os.path.join(RACINE, "Saved", "Claude", "TG2", "fbx"), os.path.join(RACINE, "Docs", "Style", "nature_2612")
D = "/Game/VilleNeuve/Nature"
EAL, MEL, MP = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.MaterialProperty
OUTILS, MAILLAGES = unreal.AssetToolsHelpers.get_asset_tools(), unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
M = unreal
PLEIN = 1.5                    # arbres.py : couleur = PLEIN x (couleur du sommet)²


def dire(t):
    unreal.log_warning("TG2 " + t)


def texture(fichier):
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = os.path.join(IMAGES, fichier), D + "/Textures", "T_NAT_" + fichier[:-4].capitalize()
    t.replace_existing, t.automated, t.save = True, True, True
    OUTILS.import_asset_tasks([t])
    return EAL.load_asset(f"{D}/Textures/{t.destination_name}")


def matiere(nom):
    c = f"{D}/{nom}"
    if EAL.does_asset_exist(c):
        m = EAL.load_asset(c)
        MEL.delete_all_material_expressions(m)
    else:
        m = OUTILS.create_asset(nom, D, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    return m


def N(m, classe, x, y, **p):
    e = MEL.create_material_expression(m, classe, x, y)
    for k, v in p.items():
        e.set_editor_property(k, v)
    return e


def fil(a, b, entree="", sortie=""):
    assert MEL.connect_material_expressions(a, sortie, b, entree), (a, b, entree)
    return b


def mul(m, a, b, x, y, sa="", sb=""):
    e = N(m, M.MaterialExpressionMultiply, x, y)
    fil(a, e, "A", sa), fil(b, e, "B", sb)
    return e


def couleur_sommets(m):
    v = N(m, M.MaterialExpressionVertexColor, -1400, 0)
    c = mul(m, v, v, -1200, 0)
    return mul(m, c, N(m, M.MaterialExpressionConstant, -1200, 150, r=PLEIN), -1050, 0)


def feuilles():
    m = matiere("M_NAT_Feuilles")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("tangent_space_normal", False)
    c = couleur_sommets(m)
    # chaque arbre a sa nuance : du vert profond au vert doré (hasard de l'instance)
    nuance = N(m, M.MaterialExpressionLinearInterpolate, -1050, -300)
    fil(N(m, M.MaterialExpressionVectorParameter, -1300, -420, parameter_name="Teinte_Fraiche", default_value=unreal.LinearColor(0.64, 0.70, 0.72, 1)), nuance, "A")
    fil(N(m, M.MaterialExpressionVectorParameter, -1300, -250, parameter_name="Teinte_Doree", default_value=unreal.LinearColor(0.92, 0.80, 0.74, 1)), nuance, "B")
    fil(N(m, M.MaterialExpressionPerInstanceRandom, -1300, -100), nuance, "Alpha")
    # « moins de couleur, plus de naturel » (créateur, 26/12) : une part de gris dans le vert ; réglable sans refaire les modèles
    vif = mul(m, c, nuance, -950, 0)
    base = N(m, M.MaterialExpressionDesaturation, -850, 0, luminance_factors=unreal.LinearColor(0.30, 0.59, 0.11, 0))
    fil(vif, base), fil(N(m, M.MaterialExpressionScalarParameter, -1000, 90, parameter_name="Sobriete", default_value=0.30), base, "Fraction")
    MEL.connect_material_property(base, "", MP.MP_BASE_COLOR)
    # la lumière qui traverse : plus jaune que la feuille
    trav = N(m, M.MaterialExpressionVectorParameter, -850, 200, parameter_name="Travers", default_value=unreal.LinearColor(0.50, 0.45, 0.18, 1))
    MEL.connect_material_property(mul(m, base, trav, -650, 150), "", MP.MP_SUBSURFACE_COLOR)
    MEL.connect_material_property(N(m, M.MaterialExpressionScalarParameter, -650, 300, parameter_name="Rugosite", default_value=0.62), "", MP.MP_ROUGHNESS)
    MEL.connect_material_property(N(m, M.MaterialExpressionScalarParameter, -650, 380, parameter_name="Reflet", default_value=0.25), "", MP.MP_SPECULAR)
    # la normale de la touffe, la même des deux côtés de la feuille (le moteur la retourne au dos : on défait ce retournement)
    n = mul(m, N(m, M.MaterialExpressionVertexNormalWS, -850, 480), N(m, M.MaterialExpressionTwoSidedSign, -850, 560), -650, 480)
    MEL.connect_material_property(n, "", MP.MP_NORMAL)
    # le vent : chaque touffe frémit (3 cm), par vagues qui traversent la ville ; coupé au loin par le composant
    vent = N(m, M.MaterialExpressionCustom, -650, 700, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3, description="Vent",
             code="float a = T * 1.15 + dot(P.xy, float2(0.0021, 0.0017));\nfloat b = T * 3.1 + dot(P, float3(0.019, 0.023, 0.017));\n"
                  "float g = 0.55 + 0.45 * sin(a * 0.37);\n"
                  "return F * g * float3(sin(a) * 0.9 + sin(b) * 0.55, cos(a * 0.83) * 0.7 + sin(b * 1.27) * 0.55, sin(b * 0.91) * 0.45);")
    entrees = []
    for nom in ("T", "P", "F"):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", nom)
        entrees.append(i)
    vent.set_editor_property("inputs", entrees)
    fil(N(m, M.MaterialExpressionTime, -900, 680), vent, "T")
    fil(N(m, M.MaterialExpressionWorldPosition, -900, 760), vent, "P")
    fil(N(m, M.MaterialExpressionScalarParameter, -900, 860, parameter_name="Vent", default_value=2.2), vent, "F")
    MEL.connect_material_property(vent, "", MP.MP_WORLD_POSITION_OFFSET)
    m.set_editor_property("max_world_position_offset_displacement", 6.0)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)
    return m


def ecorce(textures):
    m = matiere("M_NAT_Ecorce")
    t = N(m, M.MaterialExpressionTextureSampleParameter2D, -900, -300, parameter_name="Ecorce", texture=textures["platane"])
    MEL.connect_material_property(mul(m, couleur_sommets(m), t, -700, -100, sb="RGB"), "", MP.MP_BASE_COLOR)
    MEL.connect_material_property(N(m, M.MaterialExpressionConstant, -500, 200, r=0.88), "", MP.MP_ROUGHNESS)
    MEL.connect_material_property(N(m, M.MaterialExpressionConstant, -500, 280, r=0.2), "", MP.MP_SPECULAR)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)
    sortie = {}
    for nom, tex in textures.items():
        c = f"{D}/MI_NAT_Ecorce_{nom.capitalize()}"
        mi = EAL.load_asset(c) if EAL.does_asset_exist(c) else OUTILS.create_asset(c.rsplit("/", 1)[1], D, unreal.MaterialInstanceConstant,
                                                                                 unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, m)
        MEL.set_material_instance_texture_parameter_value(mi, "Ecorce", tex)
        EAL.save_loaded_asset(mi, False)
        sortie[nom] = mi
    return sortie


def maillage(f, mats):
    nom = os.path.basename(f)[:-4]
    avant = EAL.load_asset(f"{D}/{nom}") if EAL.does_asset_exist(f"{D}/{nom}") else None
    if avant:                                                  # piège TG1 : sinon les anciennes couleurs des sommets restent
        avant.get_editor_property("asset_import_data").set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = f, D, nom
    t.replace_existing, t.automated, t.save = True, True, False
    ui = unreal.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False, import_animations=False,
                     mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH).items():
        ui.set_editor_property(k, v)
    d = ui.get_editor_property("static_mesh_import_data")
    for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, import_uniform_scale=1.0,
                     vertex_color_import_option=unreal.VertexColorImportOption.REPLACE,
                     normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        d.set_editor_property(k, v)
    t.options, t.factory = ui, unreal.FbxFactory()
    OUTILS.import_asset_tasks([t])
    sm = EAL.load_asset(f"{D}/{nom}")
    assert sm, f
    platane = "Platane" in nom
    for i, s in enumerate(sm.get_editor_property("static_materials")):
        n = str(s.get_editor_property("imported_material_slot_name"))
        sm.set_material(i, mats["feuilles"] if "Feuilles" in n else mats["platane" if platane else "brune"])
    ns = sm.get_editor_property("nanite_settings")
    ns.set_editor_property("enabled", True)
    ns.set_editor_property("shape_preservation", unreal.NaniteShapePreservation.PRESERVE_AREA)
    MAILLAGES.set_nanite_settings(sm, ns, True)
    EAL.save_loaded_asset(sm, False)
    b = sm.get_bounding_box()
    dire(f"{nom} : {round(b.max.x - b.min.x)} x {round(b.max.y - b.min.y)} x {round(b.max.z)} cm, matières "
         + ", ".join(m.material_interface.get_name() for m in sm.get_editor_property("static_materials")))


unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
tex = {"platane": texture("ecorce_platane.png"), "brune": texture("ecorce_brune.png")}
mats = ecorce(tex)
mats["feuilles"] = feuilles()
seules = [n for n in os.environ.get("NAT_SEULES", "").split(",") if n]
for f in sorted(glob.glob(os.path.join(FBX, "SM_NAT_*.fbx"))):
    if not seules or os.path.basename(f)[7:-4] in seules:
        maillage(f, mats)
dire("IMPORT FINI")
