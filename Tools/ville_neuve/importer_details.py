"""TG7 (27/12) : réimporte SM_VN_Detail_Plaque et _Rustine (blender/details_sol.py) sur place, matières gardées. Éditeur ouvert (MCP)."""
import unreal

R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
D = "/Game/VilleNeuve/Modeles/"
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
for n in ("SM_VN_Detail_Plaque", "SM_VN_Detail_Rustine"):
    sm = unreal.load_asset(D + n)
    mat, b0 = sm.get_material(0), sm.get_bounding_box()
    if not isinstance(sm.get_editor_property("asset_import_data"), unreal.FbxStaticMeshImportData):
        sm.set_editor_property("asset_import_data", unreal.new_object(unreal.FbxStaticMeshImportData, sm))
    sm.get_editor_property("asset_import_data").scripted_add_filename(R + f"Saved/Claude/TG7/fbx_sol/{n}.fbx", 0, "")      # sans fichier source, l'import garde l'ancien modèle sans rien dire
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = R + f"Saved/Claude/TG7/fbx_sol/{n}.fbx", D[:-1], n
    t.replace_existing, t.automated, t.save = True, True, False
    ui = unreal.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False, mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH).items():
        ui.set_editor_property(k, v)
    d = ui.get_editor_property("static_mesh_import_data")
    for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False).items():
        d.set_editor_property(k, v)
    t.options, t.factory = ui, unreal.FbxFactory()
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    sm = unreal.load_asset(D + n)
    sm.set_material(0, mat)
    b = sm.get_bounding_box()
    unreal.log_warning(f"TG7 {n} {mat.get_name()} {round(b0.max.x - b0.min.x)}x{round(b0.max.y - b0.min.y)} -> {round(b.max.x - b.min.x)}x{round(b.max.y - b.min.y)} cm {unreal.EditorAssetLibrary.save_loaded_asset(sm, False)}")
