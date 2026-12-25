"""TM6. Appliquer le calage validé aux seuls acteurs externes verrouillés."""

import json
import os
from pathlib import Path

import plan
import unreal as u

D = Path(plan.SORTIE).parent / "TM6"
poses = json.loads((D / "poses.json").read_text())
chemins = json.loads((D / "paths.json").read_text())
attendus = {Path(f).stem for f in chemins.values()}
u.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")
if not u.get_editor_subsystem(u.LevelEditorSubsystem).load_level("/Game/VilleNeuve/L_VilleNeuve"):
    raise RuntimeError("Chargement de Ville Neuve impossible")
acteurs = {
    a.get_actor_label(): a
    for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    if a.get_actor_label() in chemins
}
assert set(chemins) == set(acteurs)
assert set(poses["edit"]) | {"VN_Fac_Kit", "VN_Arbres_et_mobilier"} == set(acteurs)


def remplacer(c, ts, couleurs=None):
    c.modify()
    valeurs = [
        (i, u.Transform(u.Vector(*t[:3]), u.Rotator(roll=0, pitch=0, yaw=t[3]), u.Vector(*t[4:])))
        for i, t in enumerate(ts)
        if t
    ]
    c.clear_instances()
    ids = c.add_instances([v for _, v in valeurs], True, True)
    assert len(ids) == len(valeurs)
    if couleurs:
        assert len(ts) == len(couleurs)
        for j, (i, _) in zip(ids, valeurs):
            for k, val in enumerate(couleurs[i]):
                c.set_custom_data_value(j, k, val, False)


def eclairage_ruelle(a):
    """Eclairage de la vitrine et de la lanterne au coude de la vieille ville."""
    sds = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    # 25/12 (rues naturelles) : la ruelle la plus proche de l'ancien coude, au lieu d'une position écrite en dur
    ville = plan.Plan()
    t, i = min(
        ((t, i) for t in ville.troncons if t.type.nom == "RUELLE" for i in range(2, len(t.points) - 3)),
        key=lambda c: plan.dist(c[0].points[c[1]], (-74.3, -464.5)),
    )

    def place(i, cote, haut):
        (ax, ay), (bx, by) = t.points[i][:2], t.points[i + 1][:2]
        n = plan.dist((ax, ay), (bx, by))
        x, y = ax - (by - ay) / n * cote, ay + (bx - ax) / n * cote
        return x * 100, y * 100, (ville.relief.hauteur((x, y)) + haut) * 100

    for tag, pos, intensite, couleur in (
        ("TM6_Lanterne", place(i, 2.4, 5.8), 19.0, (255, 215, 169)),
        ("TM6_Devanture", place(i + 1, -2.4, 5.0), 12.0, (255, 239, 211)),
    ):
        cs = [
            c
            for c in a.get_components_by_class(u.PointLightComponent)
            if tag in map(str, c.get_editor_property("component_tags"))
        ]
        if cs:
            (c,) = cs
        else:
            racine = sds.k2_gather_subobject_data_for_instance(a)[0]
            args = u.AddNewSubobjectParams(
                parent_handle=racine, new_class=u.PointLightComponent, blueprint_context=None
            )
            h, raison = sds.add_new_subobject(args)
            lib = u.SubobjectDataBlueprintFunctionLibrary
            assert lib.is_handle_valid(h), raison
            c = lib.get_object(lib.get_data(h))
            c.set_editor_property("component_tags", [tag])
        c.modify()
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_world_location(u.Vector(*pos), False, True)
        c.set_editor_property("intensity_units", u.LightUnits.CANDELAS)
        c.set_editor_property("light_color", u.Color(*couleur, 255))
        c.set_editor_property("intensity", intensite)
        c.set_editor_property("attenuation_radius", 1000.0)
        c.set_editor_property("source_radius", 36.0)
        c.set_editor_property("cast_shadows", False)
        c.set_editor_property("indirect_lighting_intensity", 0.0)
        c.set_editor_property("volumetric_scattering_intensity", 0.0)
        c.set_editor_property("max_draw_distance", 6500.0)
        c.set_editor_property("max_distance_fade_range", 2000.0)


def details(a):
    sds = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    for nom, ts in poses["details"].items():
        mat = u.load_asset("/Game/VilleNeuve/Materiaux/MI_VN_" + nom)
        assert mat
        tag = "TM6_" + nom
        cs = [
            c
            for c in a.get_components_by_class(u.InstancedStaticMeshComponent)
            if tag in map(str, c.get_editor_property("component_tags"))
        ]
        if cs:
            (c,) = cs
        else:
            racine = sds.k2_gather_subobject_data_for_instance(a)[0]
            args = u.AddNewSubobjectParams(
                parent_handle=racine, new_class=u.HierarchicalInstancedStaticMeshComponent, blueprint_context=None
            )
            h, raison = sds.add_new_subobject(args)
            lib = u.SubobjectDataBlueprintFunctionLibrary
            assert lib.is_handle_valid(h), raison
            c = lib.get_object(lib.get_data(h))
            c.set_editor_property("component_tags", [tag])
        c.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube"))
        c.set_material(0, mat)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_editor_property("cast_shadow", False)
        c.set_editor_property("instance_end_cull_distance", 10000)
        remplacer(c, ts)


if os.getenv("TM6_RUELLE") == "1":
    nom_rue = "VN_Arbres_et_mobilier"
    acteurs = {nom_rue: acteurs[nom_rue]}
    attendus = {Path(chemins[nom_rue]).stem}
for nom, a in acteurs.items():
    a.modify()
    cs = a.get_components_by_class(u.InstancedStaticMeshComponent)
    if nom == "VN_Fac_Kit":
        assert {c.static_mesh.get_name()[7:] for c in cs} == set(poses["fac"])
        for c in cs:
            k = c.static_mesh.get_name()[7:]
            remplacer(c, poses["fac"][k], poses["couleurs"][k])
    elif nom == "VN_Arbres_et_mobilier":
        if os.getenv("TM6_RUELLE") != "1":
            details(a)
        eclairage_ruelle(a)
    else:
        (c,) = cs
        remplacer(c, poses["edit"][nom])

sauve = u.EditorLoadingAndSavingUtils
paquets = {p.get_name(): p for p in list(sauve.get_dirty_map_packages()) + list(sauve.get_dirty_content_packages())}
selection = [p for n, p in paquets.items() if Path(n).name in attendus]
u.log("TM6 paquets " + str(list(paquets)[:6]))
assert len(selection) == len(attendus), (len(selection), len(attendus))
if not sauve.save_packages(selection, True):
    raise RuntimeError("Enregistrement incomplet")
u.log("TM6 enregistrés " + str(len(selection)))
