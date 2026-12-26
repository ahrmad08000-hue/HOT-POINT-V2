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
GRIS = dict(Pierre=0.56, Lisse=0.56, Ardoise=0.74, Sol=0.45, Bois=0.35)          # part de couleur ôtée
USURE = dict(Pierre=1.0, Lisse=0.8, Ardoise=0.7, Sol=0.35, Bois=0.3)
UNI = """
struct FB {
    float h(float2 i) { i = fmod(i, 4096.0); return frac(sin(dot(i, float2(12.9898, 78.233))) * 43758.5453); }
    float n(float2 x) { float2 i = floor(x), f = frac(x); float2 u = f*f*(3.0-2.0*f);
        return lerp(lerp(h(i), h(i+float2(1,0)), u.x), lerp(h(i+float2(0,1)), h(i+float2(1,1)), u.x), u.y); }
} B;
float3 c = pow(max(V.rgb, 0.0), 2.2);
float l = dot(c, float3(0.30, 0.59, 0.11));
float r = A;
float3 nn = abs(normalize(N)) + 0.001; nn /= nn.x + nn.y + nn.z;
#define G3(t) (nn.x*B.n(P.yz/t + 3.0) + nn.y*B.n(P.xz/t + 7.0) + nn.z*B.n(P.xy/t + 11.0))
float g = 0.55*G3(19.0) + 0.45*G3(5.0);
if (A < 0.36)
{
    float creux = smoothstep(0.42, 0.75, g);
    c = lerp(l * float3(1.28, 0.98, 0.58), c, 0.35) * lerp(0.42, 0.95, creux);
    r = lerp(0.58, 0.27, creux);
}
else if (A > 0.9)
{
    float2 ax = float2(-0.5225, 0.8526);
    float2 w = float2(dot(P.xy, ax), dot(P.xy, float2(-ax.y, ax.x))) + P.z * float2(0.0, 1.0);
    float pres = saturate(1.0 - fwidth(w.x) / 0.5);
    float fil = lerp(1.0, 0.72 + 0.28 * abs(sin(w.x * 2.6) * cos(w.y * 2.6)) * 1.6, pres);
    float use = 0.55*B.n(w / float2(210.0, 60.0)) + 0.45*B.n(w / 31.0);
    c = lerp(l.xxx * float3(1.15, 0.95, 0.9), c, 0.74) * fil * lerp(0.42, 0.78, use);
    r = 0.96;
}
else { c *= lerp(0.72, 1.08, g); r = saturate(A + (g - 0.5) * 0.18); }
"""
PATINE = """
struct FB {
    float h(float2 i) { i = fmod(i, 4096.0); return frac(sin(dot(i, float2(12.9898, 78.233))) * 43758.5453); }
    float n(float2 x) { float2 i = floor(x), f = frac(x); float2 u = f*f*(3.0-2.0*f);
        return lerp(lerp(h(i), h(i+float2(1,0)), u.x), lerp(h(i+float2(0,1)), h(i+float2(1,1)), u.x), u.y); }
} B;
float3 c = pow(max(V.rgb, 0.0), 2.2) * T * lerp(0.80, 1.12, saturate((G.g - 0.62) * 2.4));
float l = dot(c, float3(0.30, 0.59, 0.11));
c = lerp(c, l * float3(1.045, 1.0, 0.915), Gris);
float3 n = normalize(N);
float mur = 1.0 - smoothstep(0.25, 0.6, abs(n.z));
float2 cote = normalize(float2(-n.y, n.x) + 1e-4);
float u = dot(P.xy, cote);
// coulures : longues dans la hauteur, serrées en largeur, par plaques
float coul = smoothstep(0.50, 0.86, 0.6*B.n(float2(u / 46.0, P.z / 620.0)) + 0.4*B.n(float2(u / 17.0, P.z / 330.0 + 9.0))) * smoothstep(0.30, 0.70, B.n(float2(u / 520.0, P.z / 460.0) + 3.0));
// pied des murs humide, dessus noircis par la pluie, grandes différences d'un pan à l'autre
float pied = 1.0 - smoothstep(0.0, 1.0, (P.z - 3165.0) / 420.0 + 0.55*B.n(float2(u / 130.0, 5.0)) - 0.15);
pied *= step(3120.0, P.z);
float dessus = smoothstep(0.35, 0.9, n.z);
float pan = 0.6*B.n(float2(u / 900.0, P.z / 800.0) + 21.0) + 0.4*B.n(float2(u / 260.0, P.z / 210.0) + 40.0);
float sale = saturate(mur * (0.50*coul + 0.34*pied) + 0.30*dessus);
c *= lerp(1.0, lerp(0.84, 1.10, pan), Usure);
c *= lerp(float3(1,1,1), float3(0.44, 0.44, 0.43), sale * Usure);
return c;
"""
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
        # la teinte vient des sommets (valeurs d'écran) ; une grande tache lente casse la répétition.
        # 26/12 (créateur : « beaucoup trop coloré, pas assez naturel ») : pierre grise à peine chaude, coulures, pied des murs et dessus salis
        lieu, norm = E(unreal.MaterialExpressionWorldPosition), E(unreal.MaterialExpressionVertexNormalWS)
        gris = E(unreal.MaterialExpressionScalarParameter, parameter_name="Gris", default_value=GRIS[nom])
        usure = E(unreal.MaterialExpressionScalarParameter, parameter_name="Usure", default_value=USURE[nom])
        c = calcul(PATINE, f3, V=(vc, ""), T=(t, "RGB"), G=(g, "RGB"), P=(lieu, ""), N=(norm, ""), Gris=(gris, ""), Usure=(usure, ""))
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
        # dehors ou dedans : d'après le côté de l'église que la vitre regarde (l'étiquette du sommet était fausse au chevet)
        lieu, norm = E(unreal.MaterialExpressionWorldPosition), E(unreal.MaterialExpressionVertexNormalWS)
        c = calcul("float2 ax = float2(-0.5225, 0.8526); float2 q = Pw.xy - float2(17500, -57500); float2 r = q - ax * clamp(dot(q, ax), -3400, 3000);"
                   "float s = dot(normalize(Nw.xy + 1e-4), normalize(r + 1e-3)); float j = 1.0 - saturate(N); float d = abs(s) > 0.3 ? step(0.0, s) : V.r; return T * T * F * lerp(lerp(1.3, 6.0, j), lerp(1.0, 0.03, j), d);", f3,
                   T=(t, "RGB"), V=(vc, ""), N=(nuit, ""), F=(force, ""), Pw=(lieu, ""), Nw=(norm, ""))
        MEL.connect_material_property(c, "", P.MP_EMISSIVE_COLOR)
        b = calcul("return T * 0.16;", f3, T=(t, "RGB"))
        MEL.connect_material_property(b, "", P.MP_BASE_COLOR)
        MEL.connect_material_property(E(unreal.MaterialExpressionConstant, r=0.22), "", P.MP_ROUGHNESS)
    elif nom in ("Medaillon", "Tenture"):
        t = tex(nom, None)
        MEL.connect_material_property(t, "RGB", P.MP_BASE_COLOR)
        MEL.connect_material_property(E(unreal.MaterialExpressionConstant, r=0.35 if nom == "Medaillon" else 0.92), "", P.MP_ROUGHNESS)
    else:
        if nom == "Lueur":
            c = calcul("return pow(max(V, 0.0), 2.2);", f3, V=(vc, ""))
            MEL.connect_material_property(vc, "A", P.MP_ROUGHNESS)
        else:
            # 26/12 : l'or patiné (creux bruns, éclat inégal), le tissu tissé et usé au passage ; avant, deux aplats de couleur
            lieu, norm = E(unreal.MaterialExpressionWorldPosition), E(unreal.MaterialExpressionVertexNormalWS)
            entrees = dict(V=(vc, ""), A=(vc, "A"), P=(lieu, ""), N=(norm, ""))
            c = calcul(UNI + "return c;", f3, **entrees)
            MEL.connect_material_property(calcul(UNI + "return r;", f1, **entrees), "", P.MP_ROUGHNESS)
        MEL.connect_material_property(c, "", P.MP_BASE_COLOR)
        if nom == "Lueur":
            force = E(unreal.MaterialExpressionScalarParameter, parameter_name="Force", default_value=6.0)
            e = calcul("return pow(max(V, 0.0), 2.2) * F;", f3, V=(vc, ""), F=(force, ""))
            MEL.connect_material_property(e, "", P.MP_EMISSIVE_COLOR)
        else:                                               # rugosité sous 0,36 : or et bronze
            MEL.connect_material_property(calcul("return A < 0.36 ? 0.85 : 0.0;", f1, A=(vc, "A")), "", P.MP_METALLIC)
    # sans ce drapeau, le jeu dessine le maillage de secours (détails perdus) au lieu de Nanite
    m.set_editor_property("two_sided", nom == "Ardoise")      # le dessous du toit ferme la vue par les joints des voûtes (fente bleue)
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
