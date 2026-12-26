"""TG1 B (26/12) : la cathédrale illuminée la nuit (cible_6), visible de toute la ville. Projecteurs au pied des murs, tournés vers le haut
(un mur opposé, à l'intérieur, reste hors du cône : rien ne passe au travers), sans ombre. HotPointCiel les allume au crépuscule (étiquette HP_Nuit).
Éditeur ouvert : ce script seul les refait ; poser.py l'appelle aussi."""
import math

import unreal as u

E = 5.4
OR = (1.0, 0.80, 0.60)
# pied (x, y, z), visé (x, y, z) dans le repère du lieu (m) ; candelas ; demi-angle (degrés) ; portée (m)
FORCE = 0.20                              # regardé de la ville et du parvis : la pierre garde son dessin
FEUX = [((42.0, b, E + 0.4), (33.0, b * 0.95, E + 24), 5200, 34, 62) for b in (-13.5, 0.0, 13.5)]
FEUX += [((27.0, s * 25.0, E + 0.4), (27.0, s * 17.0, E + 26), 4600, 32, 60) for s in (1, -1)]
FEUX += [((7.0, s * 20.5, E + 0.4), (7.0, s * 13.0, E + 15), 2200, 40, 34) for s in (1, -1)]
FEUX += [((-12.0, s * 28.0, E + 0.4), (-12.0, s * 21.0, E + 15), 2200, 38, 36) for s in (1, -1)]
FEUX += [((-51.0, 0.0, E + 0.4), (-43.0, 0.0, E + 15), 2200, 40, 36)] + [((-41.0, s * 20.0, E + 0.4), (-35.0, s * 12.0, E + 15), 2000, 40, 34) for s in (1, -1)]


JOUR = (1.0, 0.92, 0.80)
# le soleil par les vitraux du côté sud (+y) : dans l'embrasure, vers le bas ; éteints la nuit (étiquette HP_Jour)
# (avec ombres : les piliers les découpent ; c'est la seule lumière forte de la nef, le reste est faible)
# par les fenêtres hautes (mur y = 6, de E + 14,9 à E + 18), jusque sur l'allée
JOURS = [((q + 1.0, 12.0, E + 27.2), (q - 1.5, -3.0, E), 9000, 8.5, 44) for q in (11.5, 4.6, -2.4)]
JOURS += [((-12.0, 30.0, E + 15.0), (-14.0, 6.0, E), 7000, 13, 44)]


def poser(acteur):
    sds = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    lib = u.SubobjectDataBlueprintFunctionLibrary
    acteur.modify()
    poignees = sds.k2_gather_subobject_data_for_instance(acteur)
    vieux = [h for h in poignees if isinstance(lib.get_object(lib.get_data(h)), u.SpotLightComponent)]
    if vieux:
        sds.delete_subobjects(poignees[0], vieux, None)
    for pied, vise, cd, angle, portee, jour in [f + (False,) for f in FEUX] + [f + (True,) for f in JOURS]:
        h, raison = sds.add_new_subobject(u.AddNewSubobjectParams(parent_handle=sds.k2_gather_subobject_data_for_instance(acteur)[0], new_class=u.SpotLightComponent, blueprint_context=None))
        assert lib.is_handle_valid(h), raison
        c = lib.get_object(lib.get_data(h))
        d = [vise[i] - pied[i] for i in range(3)]
        c.set_editor_property("component_tags", ["HP_Jour" if jour else "HP_Nuit"])
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_editor_property("relative_location", u.Vector(*[v * 100 for v in pied]))
        c.set_editor_property("relative_rotation", u.Rotator(roll=0, pitch=math.degrees(math.atan2(d[2], math.hypot(d[0], d[1]))), yaw=math.degrees(math.atan2(d[1], d[0]))))
        c.set_editor_property("intensity_units", u.LightUnits.CANDELAS)
        c.set_editor_property("intensity", float(cd) if jour else cd * FORCE)
        c.set_editor_property("attenuation_radius", portee * 100.0)
        c.set_editor_property("outer_cone_angle", float(angle))
        c.set_editor_property("inner_cone_angle", angle * 0.35)
        t = JOUR if jour else OR
        c.set_editor_property("light_color", u.Color(r=255, g=int(255 * t[1] ** 0.4545), b=int(255 * t[2] ** 0.4545), a=255))
        if jour:
            c.set_editor_property("max_draw_distance", 9000.0)
            c.set_editor_property("max_distance_fade_range", 2000.0)
        c.set_editor_property("specular_scale", 0.0)
        c.set_editor_property("cast_shadows", jour)
        c.set_editor_property("volumetric_scattering_intensity", 2.5 if jour else 0.3)
        c.set_editor_property("source_radius", 30.0)
    return len(vieux), len(FEUX) + len(JOURS)


if __name__ == "__main__":
    ACTEUR = next(x for x in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors() if x.get_actor_label() == "VN_Cathedrale")
    BILAN = poser(ACTEUR)
    assert u.EditorLoadingAndSavingUtils.save_packages([ACTEUR.get_package()], False)
    u.log_warning("TG1 projecteurs : %d otes, %d poses" % BILAN)
