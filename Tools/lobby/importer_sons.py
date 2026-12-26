# UI1 (26/12) : importe les bruits des menus dans /Game/HotPoint/Audio (editeur ouvert, par le MCP) :
#   python -I -B Tools/mcp_unreal.py <port> "D:/Hot Point/HotPoint" Tools/lobby/importer_sons.py
# Les WAV (48 kHz, crete a -3 dB) viennent de Saved/Claude/UI1/wav ; l'air du QG est une boucle.
import glob
import os
import unreal

SOURCE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/UI1/wav/"
taches = []
for f in sorted(glob.glob(SOURCE + "HP_*.wav")):
    t = unreal.AssetImportTask()
    t.filename = f
    t.destination_path = "/Game/HotPoint/Audio"
    t.destination_name = os.path.splitext(os.path.basename(f))[0]
    t.automated = True
    t.replace_existing = True
    t.save = False
    t.factory = unreal.SoundFactory()
    t.factory.set_editor_property("auto_create_cue", False)
    taches.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(taches)
for t in taches:
    s = unreal.load_asset(t.destination_path + "/" + t.destination_name)
    if not s:
        unreal.log_error("UI1 SON ABSENT " + t.destination_name)
        continue
    s.set_editor_property("looping", t.destination_name == "HP_AmbianceQG")
    ok = unreal.EditorAssetLibrary.save_loaded_asset(s, only_if_is_dirty=False)
    unreal.log_warning("UI1 SON %s %.2f s boucle %s enregistre %s" % (t.destination_name, s.get_editor_property("duration"), s.get_editor_property("looping"), ok))
unreal.log_warning("UI1 SONS FINI")
