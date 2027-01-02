"""MCP, éditeur d'essai dédié uniquement. Import en mémoire sans sauvegarde ni pose."""
import json
import os
from pathlib import Path
import traceback
import unreal as u

racine = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dossier = racine/"Saved/Claude/Bob/DA12"
assert "-DA12ImportSeul" in u.SystemLibrary.get_command_line() and os.environ.get("DA12_IMPORT")=="1"
outils = u.AssetToolsHelpers.get_asset_tools()
sme = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
mel = u.MaterialEditingLibrary


def importer(nom):
    dest = f"/Game/DA12Volatile_{os.getpid()}/{nom}"
    assert not u.EditorAssetLibrary.does_directory_exist(dest)
    source = dossier/nom
    meta = json.loads((source/"export.json").read_text())
    t = u.AssetImportTask()
    t.filename = (source/"palette.glb").as_posix()
    t.destination_path = dest
    t.automated = True
    t.replace_existing = False
    t.save = False
    outils.import_asset_tasks([t])
    objets = list(t.get_objects())
    u.log_warning("DA12 import " + str([o.get_path_name() for o in objets]))
    mesh, = [o for o in objets if isinstance(o,u.StaticMesh)]
    assert mesh.get_path_name().startswith(dest+"/")
    b = mesh.get_bounding_box()
    dims = [round(v,3) for v in (b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z)]
    r = meta["collision_proposee_cm"]["rayon"]
    attendu = [2*r,2*r,meta["collision_proposee_cm"]["hauteur"]]
    u.log_warning(f"DA12 {nom} cm {dims}, base {b.min.z}")
    assert max(abs(a-b) for a,b in zip(dims,attendu))<.2 and abs(b.min.z)<.1
    assert len(mesh.get_editor_property("static_materials"))==1
    sme.remove_collisions(mesh)
    sme.add_simple_collisions(mesh,u.ScriptCollisionShapeType.NDOP10_Z)
    # UE 5.9 distingue les enveloppes convexes des primitives.
    assert sme.get_convex_collision_count(mesh)==1 and sme.get_simple_collision_count(mesh)==0
    textures = [o for o in objets if isinstance(o,u.Texture2D) and o.get_editor_property("srgb")]
    assert len(textures)==1, textures
    parent = u.load_asset("/Game/VilleNeuve/Materiaux/M_VN_Facade")
    mi = outils.create_asset("MI_DA12_"+nom,dest,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi,parent)
    assert mel.set_material_instance_texture_parameter_value(mi,"Texture",textures[0])
    assert mel.set_material_instance_scalar_parameter_value(mi,"Rugosite",.53)
    assert mel.set_material_instance_scalar_parameter_value(mi,"Metal",.18)
    mel.update_material_instance(mi)
    mesh.set_material(0,mi)
    assert mesh.get_material(0)==mi
    return dict(cm=dims,collision="NDOP10_Z",parent=parent.get_path_name(),texture=textures[0].get_name())


try:
    rapport = {}
    for nom in ("rue","quai","passage"):
        try:
            rapport[nom]=importer(nom)
        except Exception:
            rapport[nom]={"erreur":traceback.format_exc()}
            u.log_error(rapport[nom]["erreur"])
    (dossier/"import_ue.json").write_text(json.dumps(rapport,indent=2))
    u.log_warning("DA12 import terminé")
    controle = racine/"Tools/ville_neuve/controler_fournil.py"
    exec(compile(controle.read_text(encoding="utf-8"), str(controle),"exec"),{"__file__":str(controle)})
finally:
    u.SystemLibrary.quit_editor()
