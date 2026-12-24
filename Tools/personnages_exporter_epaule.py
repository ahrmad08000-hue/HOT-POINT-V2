# T36 (24/12) : sort la chemise et le gilet de police (pose de référence) pour tailler les barrettes de grade dessus dans Blender.
# Lecture seule des assets. À lancer dans l'éditeur ouvert : py Tools/personnages_exporter_epaule.py
import os
import unreal

D = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Saved/Claude/T36/barrettes")
os.makedirs(D, exist_ok=True)
for chemin in ("/Game/Personnages/Pieces/CHEMISE_POLICE_BLEUE/SKM_Police_Shirt_Blue", "/Game/Personnages/Pieces/GILET_SERVICE_POLICE/SKM_Police_Vest"):
    o = unreal.load_asset(chemin)
    t = unreal.AssetExportTask()
    t.object = o
    t.filename = "%s/%s.fbx" % (D, chemin.split("/")[-1])
    t.automated = True
    t.prompt = False
    t.replace_identical = True
    t.options = unreal.FbxExportOption()
    t.options.set_editor_property("level_of_detail", False)
    ok = unreal.Exporter.run_asset_export_task(t)
    b = o.get_bounds()
    unreal.log_warning("T36 EXPORT %s %s origine %s taille %s" % (chemin, ok, b.origin, b.box_extent))
