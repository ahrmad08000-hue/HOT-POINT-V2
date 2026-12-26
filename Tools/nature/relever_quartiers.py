"""TV5. Inventaire de Ville-Neuve depuis la carte ouverte. Positions en mètres."""
from pathlib import Path
import json
import os
import unreal as u

racine = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / 'Claude' / 'TV5'
racine.mkdir(exist_ok=True, parents=True)
acteurs = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
assert any(a.get_actor_label() == 'VN_Fac_Kit' for a in acteurs), 'Ouvrir Ville-Neuve'
liste = []
for a in acteurs:
    nom = a.get_actor_label()
    for c in a.get_components_by_class(u.StaticMeshComponent):
        if not c.static_mesh:
            continue
        sm = c.static_mesh.get_name()
        inst = isinstance(c, u.InstancedStaticMeshComponent)
        n = c.get_instance_count() if inst else 1
        b = c.static_mesh.get_bounding_box()
        pos = []
        if (sm.startswith(('SM_NAT_', 'SM_OBJ_', 'SM_VN_Mob_', 'SM_VN_Arbre_', 'SM_FAC_Bac','SM_FAC_Pot',
                           'SM_FAC_Massif','SM_FAC_Borne','SM_Trash','SM_Cardboard','SM_PlasticCrate','SM_MetalTrash'))
            or nom.startswith(('VN_Mob','VN_Arbre','VN_Marina','VN_Rives','VN_Foret','VN_Places','VN_Pack'))
            or any(t in sm.lower() for t in ('arbre','tree','fosse','palm','buisson','obstacle','platane'))):
            for i in range(n):
                t = c.get_instance_transform(i,True) if inst else c.get_world_transform()
                v,r,s = t.translation,t.rotation.rotator(),t.scale3d
                pos.append([round(z,4) for z in (v.x/100,v.y/100,v.z/100,r.yaw,s.x,s.y,s.z)])
        liste.append(dict(a=nom,p=a.get_package().get_name(),c=c.get_name(),sm=sm,n=n,inst=inst,
                          visible=c.get_editor_property('visible') and not c.get_editor_property('hidden_in_game'),
                          b=[round(z/100,3) for z in (b.min.x,b.min.y,b.min.z,b.max.x,b.max.y,b.max.z)],pos=pos))
(racine / ('apres.json' if (racine/'plan.json').exists() else 'ville.json')).write_text(json.dumps(liste,separators=(',',':')),encoding='utf8')
u.log_warning('TV5 inventaire %d groupes, %d positions' % (len(liste),sum(len(c['pos']) for c in liste)))

# Même relevé géométrique que releve_voirie.py, sans changer de niveau ni de carte.
def vec(v):
    return [round(x, 5) for x in (v.x, v.y, v.z)]


def pose(t):
    return vec(t.translation) + [round(t.rotation.rotator().yaw, 5)] + vec(t.scale3d)


obj = {}
sol = {}
for a in acteurs:
    nom = a.get_actor_label()
    if nom != "VN_Fac_Kit": continue
    for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
        sm = c.static_mesh
        if not sm:
            continue
        boite = sm.get_bounding_box()
        liste = [pose(c.get_instance_transform(i, True)) for i in range(c.get_instance_count())]
        obj.setdefault(nom, []).append([sm.get_name(), vec(boite.min), vec(boite.max), c.get_instance_count(), liste])
with open(os.path.join(racine, "obj.json"), "w") as f:
    json.dump(obj, f)
for a in acteurs:
    for c in a.get_components_by_class(u.StaticMeshComponent):
        sm = c.static_mesh
        if not sm or not sm.get_name().startswith(
            ("SM_VN_Sol_", "SM_VN_Tablier_", "SM_VN_Batiments_", "SM_VN_Marquages_")
        ):
            continue
        t = c.get_world_transform()
        sections = []
        for i in range(sm.get_num_sections(0)):
            v, tri, *_ = u.ProceduralMeshLibrary.get_section_from_static_mesh(sm, 0, i)
            sections.append(
                [c.get_material(i).get_name(), [vec(u.MathLibrary.transform_location(t, p)) for p in v], list(tri)]
            )
        sol[sm.get_name()] = sections
with open(os.path.join(racine, "sol.json"), "w") as f:
    json.dump(sol, f)

u.log_warning("TV5 sol fini")
