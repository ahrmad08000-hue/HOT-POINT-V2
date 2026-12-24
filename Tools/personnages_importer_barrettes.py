# T36 (24/12) : importe les 7 barrettes de grade (Tools/blender/barrettes_grades.py) et leurs deux matières. Éditeur ouvert (MCP).
import unreal

SRC = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/T36/barrettes/"
DST = "/Game/Personnages/Grades"
eal, outils, mel = unreal.EditorAssetLibrary, unreal.AssetToolsHelpers.get_asset_tools(), unreal.MaterialEditingLibrary

mat = unreal.load_asset(DST + "/M_Barrettes") if eal.does_asset_exist(DST + "/M_Barrettes") else None
if not mat:
    mat = outils.create_asset("M_Barrettes", DST, unreal.Material, unreal.MaterialFactoryNew())
    c = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -400, 0)
    c.set_editor_property("parameter_name", "Couleur")
    mel.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for i, (nom, prop) in enumerate((("Metal", unreal.MaterialProperty.MP_METALLIC), ("Rugosite", unreal.MaterialProperty.MP_ROUGHNESS))):
        s = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -400, 250 + 120 * i)
        s.set_editor_property("parameter_name", nom)
        mel.connect_material_property(s, "", prop)
    mel.recompile_material(mat)

instances = {}
for nom, couleur, metal, rug in (("Tissu", (0.008, 0.012, 0.03), 0.0, 0.85), ("Or", (0.95, 0.55, 0.08), 0.6, 0.32)):
    chemin = DST + "/MI_Barrettes_" + nom
    mi = unreal.load_asset(chemin) if eal.does_asset_exist(chemin) else outils.create_asset("MI_Barrettes_" + nom, DST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, mat)
    mel.set_material_instance_vector_parameter_value(mi, "Couleur", unreal.LinearColor(*couleur, 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Metal", metal)
    mel.set_material_instance_scalar_parameter_value(mi, "Rugosite", rug)
    instances[nom] = mi

for g in range(1, 8):
    t = unreal.AssetImportTask()
    t.filename = SRC + "SM_Barrettes_%d.fbx" % g
    t.destination_path = DST
    t.destination_name = "SM_Barrettes_%d" % g
    t.automated, t.replace_existing, t.save = True, True, False
    ui = unreal.FbxImportUI()
    ui.import_materials = ui.import_textures = ui.import_as_skeletal = False
    ui.import_mesh = True
    ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    ui.static_mesh_import_data.combine_meshes = True
    ui.static_mesh_import_data.auto_generate_collision = False
    t.options = ui
    outils.import_asset_tasks([t])
    m = unreal.load_asset(DST + "/SM_Barrettes_%d" % g)
    noms = [str(x.material_slot_name) for x in m.static_materials]
    for i, n in enumerate(noms):
        m.set_material(i, instances["Or" if "Or" in n else "Tissu"])
    b = m.get_bounding_box()
    unreal.log_warning("T36 BARRETTES %d %s min %s max %s triangles %s" % (g, noms, b.min, b.max, m.get_num_triangles(0)))
eal.save_directory(DST, False, True)
unreal.log_warning("T36 BARRETTES FINI %s" % eal.list_assets(DST))
