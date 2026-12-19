"""T10 : réglages et textures des 4 matières de feuilles de la ville ; lecture seule. Écrit Saved/Claude/T10/feuilles.txt, photos des textures à côté."""
import unreal
M = unreal.MaterialEditingLibrary
out = []
for c in ("/Game/CityStreets/Materials/Foliage/Trees/BeechTree/SmallTree/MI_BeachTree_Leaves_Tree2_NoWind",
          "/Game/City/Materials/Instances/Foliage/MI_MT00515-Tree_Leaves", "/Game/City/Materials/Instances/Foliage/MI_MM00305-Shrub_Flowers",
          "/Game/CityStreets/Materials/Foliage/Bushes/Shrub/MI_Shrub01",
          "/Game/DZ_Assets/DZ_Trees/Material_Instances/Cork_Oak/MI_Cork_Oak_Leaves_1", "/Game/CityStreets/Materials/Foliage/Grass/MI_Grass02b",
          "/Game/VilleNeuve/Materiaux/MI_VN_Feuille", "/Game/VilleNeuve/Materiaux/MI_VN_Feuille_Aiguilles"):
    mi = unreal.load_asset(c)
    b = mi.get_base_material()
    out.append(f"== {c} mode={b.get_editor_property('shading_model')} clip={b.get_editor_property('opacity_mask_clip_value')} masque={M.get_material_property_input_node(b, unreal.MaterialProperty.MP_OPACITY_MASK)}")
    for n in M.get_texture_parameter_names(b):
        t = M.get_material_instance_texture_parameter_value(mi, n)
        if t:
            out.append(f"  T {n} = {t.get_path_name()} {t.blueprint_get_size_x()}")
            if c.startswith(("/Game/City", "/Game/DZ")) and "euil" not in c:
                task = unreal.AssetExportTask()
                task.object, task.automated, task.replace_identical, task.prompt = t, True, True, False
                task.filename = unreal.Paths.project_saved_dir() + "Claude/T10/feuilles/" + t.get_name() + ".png"
                task.exporter = unreal.TextureExporterPNG()
                unreal.Exporter.run_asset_export_task(task)
    for n in M.get_vector_parameter_names(b):
        v = M.get_material_instance_vector_parameter_value(mi, n)
        out.append(f"  V {n} = {v.r:.3f} {v.g:.3f} {v.b:.3f}")
    for n in M.get_scalar_parameter_names(b):
        out.append(f"  S {n} = {M.get_material_instance_scalar_parameter_value(mi, n):.3f}")
open(unreal.Paths.project_saved_dir() + "Claude/T10/feuilles.txt", "w", encoding="utf-8").write("\n".join(out))
