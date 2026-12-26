"""TG2 (26/12) : le mobilier de Tools/nature/mobilier.py dans Unreal : /Game/VilleNeuve/Mobilier (éditeur ouvert, par le MCP). Relançable."""
import glob
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
source = open(os.path.join(RACINE, "Tools", "nature", "importer.py"), encoding="utf-8").read().split("\nunreal.SystemLibrary.execute_console_command(None, \"Interchange")[0]
G = {"__name__": "importer_nature"}
exec(compile(source, "importer.py", "exec"), G)
N, fil, mul, MEL, MP, EAL, dire, M = (G[k] for k in ("N", "fil", "mul", "MEL", "MP", "EAL", "dire", "M"))
FBX, D = os.path.join(RACINE, "Saved", "Claude", "TG2", "fbx_obj"), "/Game/VilleNeuve/Mobilier"
G["D"] = D
MPC = unreal.load_asset("/Game/VilleNeuve/Materiaux/MPC_VN_Meteo")


def nuit(m, x, y):
    return N(m, M.MaterialExpressionCollectionParameter, x, y, collection=MPC, parameter_name="Nuit")


def voie(m, e, x, y, **k):
    return fil(e, N(m, M.MaterialExpressionComponentMask, x, y, **dict(dict(r=False, g=False, b=False, a=False), **k)))


def peint():
    """Couleur des sommets, nuancée par un grain peint ; rugosité et métal dans le 2e jeu d'UV ; lumière de nuit dans le 3e."""
    m = G["matiere"]("M_OBJ_Peint")
    c = G["couleur_sommets"](m)
    pos = N(m, M.MaterialExpressionWorldPosition, -1500, 350)
    gros = N(m, M.MaterialExpressionNoise, -1250, 350, scale=0.045, quality=1, levels=3, noise_function=unreal.NoiseFunction.NOISEFUNCTION_GRADIENT_TEX3D,
             output_min=0.80, output_max=1.18, turbulence=False)
    fil(pos, gros)
    base = mul(m, c, gros, -850, 0)
    MEL.connect_material_property(base, "", MP.MP_BASE_COLOR)
    uv = N(m, M.MaterialExpressionTextureCoordinate, -1250, 600, coordinate_index=1)
    rug = voie(m, uv, -1050, 560, r=True)
    r2 = mul(m, rug, gros, -850, 560)
    MEL.connect_material_property(r2, "", MP.MP_ROUGHNESS)
    met = N(m, M.MaterialExpressionOneMinus, -850, 680)                      # l'import retourne le V des UV
    fil(voie(m, uv, -1050, 680, g=True), met)
    MEL.connect_material_property(met, "", MP.MP_METALLIC)
    lum = voie(m, N(m, M.MaterialExpressionTextureCoordinate, -1250, 850, coordinate_index=2), -1050, 850, r=True)
    force = N(m, M.MaterialExpressionLinearInterpolate, -850, 950, const_a=0.25, const_b=14.0)
    fil(nuit(m, -1050, 980), force, "Alpha")
    MEL.connect_material_property(mul(m, mul(m, c, lum, -650, 850), force, -500, 850), "", MP.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)
    return m


def eau():
    """Eau peinte, opaque (Nanite) : elle brille, et des reflets clairs descendent les filets."""
    m = G["matiere"]("M_OBJ_Eau")
    c = G["couleur_sommets"](m)
    onde = N(m, M.MaterialExpressionCustom, -1000, 350, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1, description="Reflets",
             code="float a = sin(P.z * 0.23 + T * 11.0 + sin(P.x * 0.21 + P.y * 0.17) * 3.0);\nfloat b = sin(P.x * 0.13 + T * 1.7) * sin(P.y * 0.12 - T * 1.3 + P.x * 0.05);\n"
                  "return 1.0 + 0.16 * a + 0.35 * smoothstep(0.55, 0.95, b);")
    e = []
    for nom in ("T", "P"):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", nom)
        e.append(i)
    onde.set_editor_property("inputs", e)
    fil(N(m, M.MaterialExpressionTime, -1250, 330), onde, "T"), fil(N(m, M.MaterialExpressionWorldPosition, -1250, 420), onde, "P")
    base = mul(m, c, onde, -800, 0)
    MEL.connect_material_property(base, "", MP.MP_BASE_COLOR)
    MEL.connect_material_property(mul(m, base, N(m, M.MaterialExpressionConstant, -800, 200, r=0.10), -600, 150), "", MP.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(N(m, M.MaterialExpressionConstant, -600, 300, r=0.08), "", MP.MP_ROUGHNESS)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)
    return m


unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
mats = {"Peint": peint(), "Eau": eau(), "Feuilles": unreal.load_asset("/Game/VilleNeuve/Nature/M_NAT_Feuilles")}
seules = [n for n in os.environ.get("OBJ_SEULS", "").split(",") if n]
for f in sorted(glob.glob(os.path.join(FBX, "SM_OBJ_*.fbx"))):
    nom = os.path.basename(f)[:-4]
    if seules and nom[7:] not in seules:
        continue
    G["maillage"](f, {"feuilles": mats["Feuilles"], "brune": mats["Peint"], "platane": mats["Peint"]})
    sm = EAL.load_asset(f"{D}/{nom}")
    for i, s in enumerate(sm.get_editor_property("static_materials")):
        n = str(s.get_editor_property("imported_material_slot_name"))
        sm.set_material(i, next((m for k, m in mats.items() if k in n), mats["Peint"]))
    ns = sm.get_editor_property("nanite_settings")
    ns.set_editor_property("shape_preservation", unreal.NaniteShapePreservation.NONE)
    G["MAILLAGES"].set_nanite_settings(sm, ns, True)
    # collision : une boîte par forme convexe simple (la casse et les voitures se servent de la leur) ; exacte pour ce qu'on contourne à pied
    corps = sm.get_editor_property("body_setup")
    corps.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    EAL.save_loaded_asset(sm, False)
dire("MOBILIER IMPORTE")
