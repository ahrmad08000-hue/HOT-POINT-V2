"""Lecture des ancrages de la carte effectivement installée."""
from pathlib import Path
import json
import plan
import unreal as u

assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/VilleNeuve/L_VilleNeuve')
s = Path(plan.SORTIE).parent/'TJ8'
s.mkdir(exist_ok=True,parents=True)
lots = {}
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    if a.get_actor_label() not in ('VN_Fac_Kit','VN_Arbres_et_mobilier','VN_Marina','VN_Rives'):
        continue
    u.log('TJ8 '+a.get_actor_label()+' '+a.get_package().get_name())
    for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
        if not c.static_mesh:
            continue
        nom = c.static_mesh.get_name()
        if 'TM7' in str(c.get_editor_property('component_tags')):
            u.log('TJ8 '+nom+' '+str(c.get_instance_count()))
        if nom not in ('SM_FAC_Toit_Dalle','SM_FAC_Couronnement','SM_FAC_Angle_RDC','SM_FAC_Etage_Fenetre','SM_FAC_Toit_Edicule'):
            continue
        ts=[]
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, True)
            v, k = t.translation, t.scale3d
            ts.append([v.x,v.y,v.z,t.rotation.rotator().yaw,k.x,k.y,k.z])
        lots[nom[7:]]=ts
        u.log('TJ8 '+nom+' n='+str(len(ts))+' '+str(c.get_material(0).get_path_name()))
(s/'ville.json').write_text(json.dumps(lots))
