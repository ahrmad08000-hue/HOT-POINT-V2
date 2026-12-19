# TL3 (19/12) : sort les icones du projet en PNG (Saved/Claude/TL3/icones) ; detourees ensuite par Tools/lobby/icones.py. Lance sans fenetre.
import os
import unreal
LISTE = [l.strip() for l in open(unreal.Paths.project_dir() + "Saved/Claude/TL3/icones/liste.txt") if l.strip()]
for c in LISTE:
    t = unreal.load_asset(c)
    if not t:
        unreal.log_warning("ICONE ABSENTE " + c)
        continue
    x = unreal.AssetExportTask()
    x.object = t
    x.filename = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TL3/icones/" + t.get_name() + ".png"
    x.automated = True
    x.prompt = False
    x.replace_identical = True
    x.exporter = unreal.TextureExporterPNG()
    ok = unreal.Exporter.run_asset_export_task(x)
    unreal.log_warning("ICONE %s %s %dx%d %s" % (ok, c, t.blueprint_get_size_x(), t.blueprint_get_size_y(), t.get_editor_property("compression_settings")))
