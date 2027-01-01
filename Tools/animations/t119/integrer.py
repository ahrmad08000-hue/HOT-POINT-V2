"""Transférer uniquement les sept actions propres à T119, puis relire les os en jeu."""
from pathlib import Path
import json
import unreal as u

d = Path(u.Paths.project_dir()) / "Saved/Claude/T119/Blender"
dest = "/Game/Animations/Reciblees/PointChaud/T119"
m = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
sk = m.get_editor_property('skeleton')
tools = u.AssetToolsHelpers.get_asset_tools()
opts = u.AnimPoseEvaluationOptions()
opts.set_editor_property("optional_skeletal_mesh", m)
lib = u.AnimPoseExtensions
names = 'PLAQUAGE MATRAQUE MELEE GRENADE TASER TIR_IA SPRAY_POIVRE'.split()
for name in names+[n+'_FP' for n in names]:
    f = json.loads((d/(name+'.json')).read_text(encoding="utf-8"))
    title = 'AS_PC_'+name
    path = dest+'/'+title
    if u.EditorAssetLibrary.does_asset_exist(path):
        anim=u.load_asset(path)
        assert anim.get_editor_property("skeleton")==sk
    else:
        factory = u.AnimSequenceFactory()
        factory.set_editor_property("target_skeleton",sk)
        anim=tools.create_asset(title,dest,u.AnimSequence,factory)
    c = anim.get_editor_property("controller")
    c.open_bracket(u.Text('Blender T119 '+name),False)
    try:
        c.set_frame_rate(u.FrameRate(30,1),False)
        c.set_number_of_frames(u.FrameNumber(45),False)
        c.remove_all_bone_tracks(False)
        for n,keys in f['tracks'].items():
            assert len(keys)==46
            c.add_bone_curve(n,False)
            p=[u.Vector(*k[:3]) for k in keys]
            r=[u.Quat(k[4],k[5],k[6],k[3]) for k in keys]
            c.set_bone_track_keys(n,p,r,[u.Vector(1,1,1)]*46,False)
    finally:
        c.close_bracket(False)
    anim.set_editor_property("enable_root_motion",False)
    assert u.EditorAssetLibrary.save_asset(path,False)
    err=0
    for i,points in enumerate(f['points']):
        pose=lib.get_anim_pose_at_time(anim,i/30,opts)
        if isinstance(pose,tuple):pose=pose[0]
        for n,xyz in points.items():
            p=lib.get_bone_pose(pose,n,u.AnimPoseSpaces.WORLD).translation
            err=max(err,(p-u.Vector(*xyz)).length())
    u.log_warning(f'T119 {name} durée {anim.get_play_length()} écart maximal Blender {err:.3f} cm')
    assert err<1.0,err
u.log_warning('T119 intégration terminée')
