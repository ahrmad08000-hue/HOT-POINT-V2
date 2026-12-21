"""Relevé de la scène cuite dans les acteurs de Ville Neuve, sans modification."""

import json
import os

import plan
import unreal as u

DOSSIER = os.path.join(plan.SORTIE, "..", "TM6")
os.makedirs(DOSSIER, exist_ok=True)
u.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")
if not u.get_editor_subsystem(u.LevelEditorSubsystem).load_level("/Game/VilleNeuve/L_VilleNeuve"):
    raise RuntimeError("Chargement de Ville Neuve impossible")
acteurs = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()


def vec(v):
    return [round(x, 5) for x in (v.x, v.y, v.z)]


def pose(t):
    return vec(t.translation) + [round(t.rotation.rotator().yaw, 5)] + vec(t.scale3d)


obj = {}
sol = {}
for a in acteurs:
    nom = a.get_actor_label()
    if nom == "VN_Arbres_et_mobilier":
        for lampe in a.get_components_by_class(u.PointLightComponent):
            u.log(f"TM6 {lampe.get_name()} {vec(lampe.get_world_location())} {lampe.get_editor_property('intensity')} cd")
    for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
        sm = c.static_mesh
        if not sm:
            continue
        boite = sm.get_bounding_box()
        liste = [pose(c.get_instance_transform(i, True)) for i in range(c.get_instance_count())]
        obj.setdefault(nom, []).append([sm.get_name(), vec(boite.min), vec(boite.max), c.get_instance_count(), liste])
with open(os.path.join(DOSSIER, "obj.json"), "w") as f:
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
with open(os.path.join(DOSSIER, "sol.json"), "w") as f:
    json.dump(sol, f)
