"""Ajouter les frontons sur la carte actuellement chargée, par groupes d'instances.
python -I Tools/ville_neuve/lancer_unreal.py poser_frontons --rendu
TJ8_IMPORT=1 importe les six FBX. TJ8_CONTROLE=1 ne fait que relire la carte.
"""
from pathlib import Path
import os
import plan
import unreal as u
from plan_frontons import MODELES,planifier,teintes

SORTIE=Path(plan.SORTIE).parent/'TJ8'
DOSSIER='/Game/VilleNeuve/Facades/Frontons'
E=u.EditorAssetLibrary
A=u.AssetToolsHelpers.get_asset_tools()
CONTROLE=os.environ.get('TJ8_CONTROLE')=='1'

def importer(path, mat):
    t = u.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = str(path), DOSSIER, path.stem
    t.replace_existing, t.automated, t.save = True, True, False
    ui = u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,
                    import_animations=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():
        ui.set_editor_property(k,v)
    data = ui.get_editor_property('static_mesh_import_data')
    for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,
                    import_uniform_scale=1.0,vertex_color_import_option=u.VertexColorImportOption.REPLACE,
                    normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        data.set_editor_property(k,v)
    # La réimportation FBX atomique réutilise les réglages enregistrés sur le mesh.
    # Sans remplacement, les sommets déplacés peuvent perdre leurs couleurs.
    if E.does_asset_exist(DOSSIER+'/'+path.stem):
        ancien = E.load_asset(DOSSIER+'/'+path.stem)
        donnees = ancien.get_editor_property('asset_import_data')
        donnees.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
    t.replace_existing_settings = True
    t.options = ui
    t.factory = u.FbxFactory()
    A.import_asset_tasks([t])
    sm = E.load_asset(DOSSIER+'/'+path.stem)
    assert sm and t.get_editor_property('imported_object_paths'),path
    sm.set_material(0,mat)
    box = sm.get_bounding_box()
    u.log(f'TJ8 {path.stem} {box.min} {box.max}')
    assert abs(box.max.x-482)<1 and abs(box.min.z+2)<1 and 200<box.max.z<340
    bs=sm.get_editor_property('body_setup')
    bs.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    assert E.save_loaded_asset(sm,False)

def transformations(c):
    for i in range(c.get_instance_count()):
        t=c.get_instance_transform(i, True)
        v,k=t.translation,t.scale3d
        yield [v.x,v.y,v.z,t.rotation.rotator().yaw,k.x,k.y,k.z]


def installer():
    u.SystemLibrary.execute_console_command(None,'Editor.AsyncStaticMeshCompilation 0')
    if not CONTROLE and os.environ.get('TJ8_IMPORT')=='1':
        mat=u.load_asset('/Game/VilleNeuve/Facades/M_FAC_Stylise')
        assert mat
        for nom in MODELES:
            importer(SORTIE/f'SM_FAC_Fronton_{nom}.fbx',mat)
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/VilleNeuve/L_VilleNeuve')
    a,=[a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
        if a.get_actor_label()=='VN_Fac_Kit']
    # Stopper si la carte a été reconstruite depuis le relevé et le verrouillage.
    assert a.get_package().get_name().endswith('/2/S5/OUAFY9YSLO8QBIKO05LALD')
    composants=a.get_components_by_class(u.InstancedStaticMeshComponent)
    kit={c.static_mesh.get_name()[7:]:c for c in composants if c.static_mesh}
    lots,colonnes=planifier(list(transformations(kit['Toit_Dalle'])),list(transformations(kit['Couronnement'])))
    assert len(colonnes)>4000
    sds=u.get_engine_subsystem(u.SubobjectDataSubsystem)
    if not CONTROLE:
        a.modify()
    for nom,liste in lots.items():
        nom='Fronton_'+nom
        modele=u.load_asset(DOSSIER+'/SM_FAC_'+nom)
        assert modele
        c=kit.get(nom)
        if not CONTROLE:
            if not c:
                h=sds.k2_gather_subobject_data_for_instance(a)[0]
                param=u.AddNewSubobjectParams(parent_handle=h,new_class=u.HierarchicalInstancedStaticMeshComponent,blueprint_context=None)
                handle,raison=sds.add_new_subobject(param)
                lib=u.SubobjectDataBlueprintFunctionLibrary
                assert lib.is_handle_valid(handle),raison
                c=lib.get_object(lib.get_data(handle))
            c.modify()
            c.clear_instances()
            c.set_static_mesh(modele)
            c.set_editor_property('component_tags',['TJ8_'+nom])
            c.set_collision_profile_name('BlockAll')
            c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS)
            c.set_editor_property('generate_overlap_events',False)
            c.set_editor_property('instance_end_cull_distance',27000)
            c.set_editor_property('num_custom_data_floats',8)
            ts=[u.Transform(u.Vector(*t[:3]),u.Rotator(yaw=t[3],pitch=0,roll=0),u.Vector(*t[4:7])) for t in liste]
            ids=c.add_instances(ts,True,True)
            for i,t in zip(ids,liste):
                for k,v in enumerate(t[7:]):
                    c.set_custom_data_value(i,k,v,False)
        assert c and c.static_mesh==modele and c.get_instance_count()==len(liste)
        assert c.get_collision_enabled()==u.CollisionEnabled.QUERY_AND_PHYSICS
        for pose,t in zip(transformations(c),liste):
            assert max(abs(x-y) for x,y in zip(pose,t))<.09
        u.log(f'TJ8 {nom} {len(liste)}')
    n=0
    for nom,c in kit.items():
        if not nom.startswith(('Etage_','RDC_','Couronnement','Bandeau','Angle_','Store')):
            continue
        if c.get_editor_property('num_custom_data_floats')!=8:
            continue
        if not CONTROLE:
            c.modify()
        for i,t in enumerate(transformations(c)):
            valeurs=teintes(t,colonnes)
            if valeurs:
                n+=1
                if not CONTROLE:
                    for k,v in enumerate(valeurs):
                        c.set_custom_data_value(i,k,v,False)
    if not CONTROLE:
        assert u.EditorLoadingAndSavingUtils.save_packages([a.get_package()],True)
    u.log(f'TJ8 contrôle={CONTROLE} {sum(map(len,lots.values()))} frontons et {n} pièces repérées')


installer()
