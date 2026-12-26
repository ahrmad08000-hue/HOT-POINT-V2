"""TG1F : importe la cathédrale dans l'éditeur ouvert (MCP) : textures, matières M_CAT_*, pièces SM_CAT_* (Nanite). Relançable.
Dossier : /Game/VilleNeuve/Cathedrale. CAT_SEULES="Nef,Crypte" : seulement ces pièces ; CAT_ETAPES="textures,matieres,pieces"."""
import glob
import json
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
S = os.path.join(RACINE, "Saved", "Claude", "TG1", "cathedrale")
D = "/Game/VilleNeuve/Cathedrale"
EAL, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
SMS = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
P = unreal.MaterialProperty
TUILE = dict(Pierre=4.8, Lisse=3.0, Ardoise=2.4, Sol=4.0, Bois=2.0)
ETAPES = (os.environ.get("CAT_ETAPES") or "textures,matieres,pieces").split(",")


def textures():
    for f in sorted(glob.glob(os.path.join(S, "textures", "T_CAT_*.png"))):
        n = os.path.basename(f)[:-4]
        t = unreal.AssetImportTask()
        t.filename, t.destination_path, t.destination_name = f, D + "/Textures", n
        t.replace_existing, t.automated, t.save = True, True, False
        OUTILS.import_asset_tasks([t])
        x = EAL.load_asset(f"{D}/Textures/{n}")
        if n.endswith("_N"):
            x.set_editor_property("srgb", False)
            x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        EAL.save_loaded_asset(x, False)
        unreal.log_warning("TG1 texture " + n)


def matiere(nom):
    ch = f"{D}/M_CAT_{nom}"
    m = EAL.load_asset(ch) if EAL.does_asset_exist(ch) else OUTILS.create_asset("M_CAT_" + nom, D, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    k = [0]

    def E(c, **pr):
        k[0] += 1
        e = MEL.create_material_expression(m, c, -1600 + (k[0] % 6) * 220, -600 + (k[0] // 6) * 200)
        for a, b in pr.items():
            e.set_editor_property(a, b)
        return e

    def L(a, sortie, b, entree):
        assert MEL.connect_material_expressions(a, sortie, b, entree), (nom, sortie, entree)

    def tex(n, uv, normale=False):
        t = E(unreal.MaterialExpressionTextureSample, texture=EAL.load_asset(f"{D}/Textures/T_CAT_{n}"),
              sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normale else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        if uv is not None:
            L(uv, "", t, "UVs")
        return t

    def calcul(code, sortie, **entrees):
        c = E(unreal.MaterialExpressionCustom, code=code, output_type=sortie)
        l = []
        for n in entrees:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", n)
            l.append(i)
        c.set_editor_property("inputs", l)
        for n, (e, s) in entrees.items():
            L(e, s, c, n)
        return c
    f1, f3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    vc = E(unreal.MaterialExpressionVertexColor)
    if nom in TUILE:
        uv = E(unreal.MaterialExpressionTextureCoordinate, u_tiling=1 / TUILE[nom], v_tiling=1 / TUILE[nom])
        loin = E(unreal.MaterialExpressionTextureCoordinate, u_tiling=1 / 27.0, v_tiling=1 / 27.0)
        t, g, n = tex(nom, uv), tex("Lisse", loin), tex(nom + "_N", uv, True)
        # la teinte vient des sommets (valeurs d'écran) ; une grande tache lente casse la répétition
        c = calcul("return pow(max(V, 0.0), 2.2) * T * lerp(0.80, 1.12, saturate((G.g - 0.62) * 2.4));", f3, V=(vc, ""), T=(t, "RGB"), G=(g, "RGB"))
        MEL.connect_material_property(c, "", P.MP_BASE_COLOR)
        MEL.connect_material_property(n, "RGB", P.MP_NORMAL)
        if nom == "Sol":
            r = calcul("return lerp(0.30, 0.55, saturate(1.4 - 1.5 * T.g));", f1, T=(t, "RGB"))
            MEL.connect_material_property(r, "", P.MP_ROUGHNESS)
        else:
            MEL.connect_material_property(vc, "A", P.MP_ROUGHNESS)
    elif nom in ("Vitrail", "Rose"):
        t = tex(nom, None)
        nuit = E(unreal.MaterialExpressionCollectionParameter, collection=EAL.load_asset("/Game/VilleNeuve/Materiaux/MPC_VN_Meteo"), parameter_name="Nuit")
        force = E(unreal.MaterialExpressionScalarParameter, parameter_name="Force", default_value=1.0)
        # sommet rouge = 1 : la face du dehors. Le jour, le verre brille dedans ; la nuit, c'est la ville qui le voit briller
        c = calcul("float j = 1.0 - saturate(N); float d = V.r; return T * T * F * lerp(lerp(1.3, 9.0, j), lerp(1.8, 0.45, j), d);", f3,
                   T=(t, "RGB"), V=(vc, ""), N=(nuit, ""), F=(force, ""))
        MEL.connect_material_property(c, "", P.MP_EMISSIVE_COLOR)
        b = calcul("return T * 0.45;", f3, T=(t, "RGB"))
        MEL.connect_material_property(b, "", P.MP_BASE_COLOR)
        MEL.connect_material_property(E(unreal.MaterialExpressionConstant, r=0.22), "", P.MP_ROUGHNESS)
    elif nom in ("Medaillon", "Tenture"):
        t = tex(nom, None)
        MEL.connect_material_property(t, "RGB", P.MP_BASE_COLOR)
        MEL.connect_material_property(E(unreal.MaterialExpressionConstant, r=0.35 if nom == "Medaillon" else 0.92), "", P.MP_ROUGHNESS)
    else:
        c = calcul("return pow(max(V, 0.0), 2.2);", f3, V=(vc, ""))
        MEL.connect_material_property(c, "", P.MP_BASE_COLOR)
        MEL.connect_material_property(vc, "A", P.MP_ROUGHNESS)
        if nom == "Lueur":
            force = E(unreal.MaterialExpressionScalarParameter, parameter_name="Force", default_value=6.0)
            e = calcul("return pow(max(V, 0.0), 2.2) * F;", f3, V=(vc, ""), F=(force, ""))
            MEL.connect_material_property(e, "", P.MP_EMISSIVE_COLOR)
        else:                                               # rugosité sous 0,36 : or et bronze
            MEL.connect_material_property(calcul("return A < 0.36 ? 0.85 : 0.0;", f1, A=(vc, "A")), "", P.MP_METALLIC)
    # sans ce drapeau, le jeu dessine le maillage de secours (détails perdus) au lieu de Nanite
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)
    return m


def simple(nom, c, lueur):
    """Matière unie pour les pièces que le jeu pose lui-même (faisceaux) : lit une couleur, éclaire si lueur > 0."""
    ch = f"{D}/M_CAT_{nom}"
    m = EAL.load_asset(ch) if EAL.does_asset_exist(ch) else OUTILS.create_asset("M_CAT_" + nom, D, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    e = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 0)
    e.set_editor_property("constant", unreal.LinearColor(*c, 1.0))
    MEL.connect_material_property(e, "", P.MP_BASE_COLOR)
    if lueur:
        f = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 200)
        f.set_editor_property("constant", unreal.LinearColor(*[v * lueur for v in c], 1.0))
        MEL.connect_material_property(f, "", P.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)


MATIERES = ["Pierre", "Lisse", "Ardoise", "Sol", "Bois", "Uni", "Vitrail", "Rose", "Medaillon", "Tenture", "Lueur"]


def pieces():
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    plan = json.load(open(os.path.join(S, "plan.json")))
    seules = [n for n in os.environ.get("CAT_SEULES", "").split(",") if n]
    for f in sorted(glob.glob(os.path.join(S, "fbx", "SM_CAT_*.fbx"))):
        nom = os.path.basename(f)[:-4]
        court = nom[7:]
        if seules and court not in seules:
            continue
        ch = f"{D}/{nom}"
        if EAL.does_asset_exist(ch):
            EAL.load_asset(ch).get_editor_property("asset_import_data").set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
        t = unreal.AssetImportTask()
        t.filename, t.destination_path, t.destination_name = f, D, nom
        t.replace_existing, t.automated, t.save = True, True, False
        ui = unreal.FbxImportUI()
        for a, b in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False, import_animations=False,
                         mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH).items():
            ui.set_editor_property(a, b)
        d = ui.get_editor_property("static_mesh_import_data")
        for a, b in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, import_uniform_scale=1.0,
                         vertex_color_import_option=unreal.VertexColorImportOption.REPLACE, normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
            d.set_editor_property(a, b)
        t.options, t.factory = ui, unreal.FbxFactory()
        OUTILS.import_asset_tasks([t])
        sm = EAL.load_asset(ch)
        assert sm, nom
        slots = [str(x.material_slot_name) for x in sm.static_materials]
        for i, s in enumerate(slots):
            m = s.replace("M_CAT_", "").split("_")[0]
            assert m in MATIERES, (nom, slots)
            sm.set_material(i, EAL.load_asset(f"{D}/M_CAT_{m}"))
        if plan["collision"][court]:
            sm.get_editor_property("body_setup").set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        ns = sm.get_editor_property("nanite_settings")
        ns.set_editor_property("enabled", True)
        if plan["collision"][court]:                       # la collision vient du maillage de secours : gardé entier
            ns.set_editor_property("fallback_target", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
            ns.set_editor_property("fallback_percent_triangles", 1.0)
            ns.set_editor_property("fallback_relative_error", 0.0)
        else:
            ns.set_editor_property("shape_preservation", unreal.NaniteShapePreservation.PRESERVE_AREA)
        SMS.set_nanite_settings(sm, ns, True)
        EAL.save_loaded_asset(sm, False)
        b = sm.get_bounding_box()
        unreal.log_warning(f"TG1 {court} : {sm.get_num_triangles(0)} tri, {[round(v) for v in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)]}, {[s[6:] for s in slots]}")


if "textures" in ETAPES:
    textures()
if "matieres" in ETAPES:
    for n in MATIERES:
        matiere(n)
    simple("Faisceau", (1.0, 0.02, 0.02), 30.0)
    simple("Boitier", (0.02, 0.02, 0.025), 0.0)
    unreal.log_warning("TG1 matières faites")
if "pieces" in ETAPES:
    pieces()
