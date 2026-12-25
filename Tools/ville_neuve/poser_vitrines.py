"""TM7. Installer les modules uniquement dans le paquet mobilier verrouillé de Ville-Neuve.
Lancer avec python -I Tools/ville_neuve/lancer_unreal.py poser_vitrines
TM7_CONTROLE=1 effectue un contrôle en lecture seule après réouverture de la carte.
"""
from pathlib import Path
import csv
import json
import os

import plan
import unreal as u
from implantation_vitrines import vitrines, reserves, NOMS

SORTIE = Path(plan.SORTIE).parent / 'TM7'
CONTROLE = os.getenv('TM7_CONTROLE') == '1'
u.SystemLibrary.execute_console_command(None, 'Editor.AsyncStaticMeshCompilation 0')
if not u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/VilleNeuve/L_VilleNeuve'):
    raise RuntimeError('Carte absente')
acteurs = {a.get_actor_label():a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
           if a.get_actor_label() in ('VN_Fac_Kit','VN_Arbres_et_mobilier')}
cible = acteurs['VN_Arbres_et_mobilier']
PAQUET = Path(cible.get_package().get_name()).name          # 25/12 : le nom change à chaque reconstruction
sds = u.get_engine_subsystem(u.SubobjectDataSubsystem)


def pose(t):
    p, e = t.translation, t.scale3d
    return [p.x,p.y,p.z,t.rotation.rotator().yaw,e.x,e.y,e.z]


def instances(c):
    return [pose(c.get_instance_transform(i, True)) for i in range(c.get_instance_count())]


def groupe(tag):
    deja = [c for c in cible.get_components_by_class(u.InstancedStaticMeshComponent)
            if tag in map(str,c.get_editor_property('component_tags'))]
    if deja:
        c, = deja
        return c
    assert not CONTROLE,tag
    racine = sds.k2_gather_subobject_data_for_instance(cible)[0]
    args = u.AddNewSubobjectParams(parent_handle=racine,new_class=u.HierarchicalInstancedStaticMeshComponent,
                                   blueprint_context=None)
    h,raison = sds.add_new_subobject(args)
    lib = u.SubobjectDataBlueprintFunctionLibrary
    assert lib.is_handle_valid(h),raison
    c = lib.get_object(lib.get_data(h))
    c.set_editor_property('component_tags',[tag])
    return c


def poser():
    kit = {c.static_mesh.get_name()[7:]:instances(c)
           for c in acteurs['VN_Fac_Kit'].get_components_by_class(u.InstancedStaticMeshComponent)
           if c.static_mesh and c.static_mesh.get_name() in ('SM_FAC_Vitre','SM_FAC_RDC_Vitrine')}
    with open(Path(plan.DATA)/'Lieux_VilleNeuve.csv',encoding='utf-8-sig') as f:
        lots = vitrines(kit,reserves(csv.DictReader(f)))
    if not CONTROLE:
        cible.modify()
    for nom in NOMS:
        modele = u.load_asset('/Game/VilleNeuve/Facades/Vitrines/SM_FAC_Etal_'+nom)
        assert modele
        liste = lots[nom]
        c = groupe('TM7_Etal_'+nom)
        if not CONTROLE:
            c.modify()
            c.clear_instances()
            c.set_static_mesh(modele)
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            c.set_editor_property('generate_overlap_events',False)
            c.set_editor_property('cast_shadow',False)
            c.set_editor_property('instance_end_cull_distance',6200)
            ts = [u.Transform(u.Vector(*t[:3]),u.Rotator(yaw=t[3],pitch=0,roll=0),u.Vector(*t[4:])) for t in liste]
            c.add_instances(ts,False,True)
        assert c.static_mesh == modele and c.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION
        assert not c.get_editor_property('generate_overlap_events')
        assert not c.get_editor_property('cast_shadow')
        assert c.get_editor_property('instance_end_cull_distance') == 6200
        assert c.get_instance_count() == len(liste)
        for t,attendu in zip(instances(c),liste):
            assert max(abs(a-b) for a,b in zip(t,attendu))<.05,(t,attendu)
        u.log(f'TM7 {nom} {len(liste)}')
    SORTIE.mkdir(exist_ok=True,parents=True)
    (SORTIE/'plan.json').write_text(json.dumps(lots))
    if not CONTROLE:
        sauve = u.EditorLoadingAndSavingUtils
        paquets = list(sauve.get_dirty_map_packages()) + list(sauve.get_dirty_content_packages())
        selection = [p for p in paquets if Path(p.get_name()).stem==PAQUET]
        assert len(selection)==1,[p.get_name() for p in paquets][:5]
        if not sauve.save_packages(selection,True):
            raise RuntimeError('Échec enregistrement')
    u.log(f'TM7 {"contrôlés" if CONTROLE else "posés"} {sum(map(len,lots.values()))} éléments')


poser()
