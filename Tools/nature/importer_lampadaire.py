"""DA3 (28/12) : le lampadaire moderne de mobilier.py à la place de l'ancien, sous le même nom (les poses, la casse et les
lumières de nuit ne changent pas). Éditeur sans fenêtre ; la matière M_OBJ_Peint ne change pas. Relançable."""
import os

import unreal as u

FBX = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()), "Saved", "Claude", "TG2", "fbx_obj", "SM_OBJ_Lampadaire.fbx")
D, NOM = "/Game/VilleNeuve/Mobilier", "SM_OBJ_Lampadaire"
EAL = u.EditorAssetLibrary
assert os.path.isfile(FBX), FBX
u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
ancien = EAL.load_asset(f"{D}/{NOM}")
ancien.get_editor_property("asset_import_data").set_editor_property("vertex_color_import_option", u.VertexColorImportOption.REPLACE)
peint = ancien.get_material(0)
t = u.AssetImportTask()
t.filename, t.destination_path, t.destination_name = FBX, D, NOM
t.replace_existing, t.automated, t.save = True, True, False
ui = u.FbxImportUI()
for k, v in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False, import_animations=False,
                 mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():
    ui.set_editor_property(k, v)
d = ui.get_editor_property("static_mesh_import_data")
for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, import_uniform_scale=1.0,
                 vertex_color_import_option=u.VertexColorImportOption.REPLACE,
                 normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
    d.set_editor_property(k, v)
t.options, t.factory = ui, u.FbxFactory()
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
sm = EAL.load_asset(f"{D}/{NOM}")
for i in range(len(sm.get_editor_property("static_materials"))):
    sm.set_material(i, peint)
sm.get_editor_property("body_setup").set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
assert EAL.save_loaded_asset(sm, False)

# les voitures aux couleurs de l'image du créateur : argent, blanc, anthracite, bleu nuit, sarcelle, rouge sombre
PALETTE = {"argent": (0.42, 0.44, 0.46), "blanc": (0.72, 0.72, 0.70), "anthracite": (0.045, 0.05, 0.058),
           "bleu_nuit": (0.018, 0.045, 0.11), "sarcelle": (0.02, 0.17, 0.19), "rouge": (0.20, 0.012, 0.012),
           "gris": (0.17, 0.18, 0.19), "sable": (0.30, 0.25, 0.18)}
ORDRE = ("argent", "blanc", "sarcelle", "anthracite", "bleu_nuit", "gris", "rouge", "argent", "blanc", "sable")
ML = u.MaterialEditingLibrary
peintures = []
for chemin in EAL.list_assets("/Game/VilleNeuve/Materiaux", recursive=False):
    nom = chemin.split(".")[0].rsplit("/", 1)[1]
    if nom.startswith("MI_VN_Peinture_Auto_"):
        peintures.append((chemin.split(".")[0], ("Couleur",)))
for chemin in EAL.list_assets("/Game/Vehicules/Modeles3D/Legeres", recursive=True):
    court = chemin.split(".")[0]
    nom = court.rsplit("/", 1)[1]
    if nom.startswith("MI_") and nom.endswith("_Caisse"):
        peintures.append((court, ("Teinte", "Usine")))
for n, (chemin, parametres) in enumerate(sorted(peintures)):
    mi = EAL.load_asset(chemin)
    r, g, b = PALETTE[ORDRE[n % len(ORDRE)]]
    for p in parametres:
        ML.set_material_instance_vector_parameter_value(mi, p, u.LinearColor(r, g, b, 1))
    assert EAL.save_loaded_asset(mi, False), chemin
b = sm.get_bounding_box()
u.log_warning(f"LAMPE {round(b.max.x - b.min.x)} x {round(b.max.y - b.min.y)} x {round(b.max.z)} cm ; voitures recolorées : {len(peintures)}")
