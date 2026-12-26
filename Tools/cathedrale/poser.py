"""TG1F : pose la cathédrale dans la carte ouverte (MCP). Relançable. CAT_POSE="volume,arbres,acteur" choisit les étapes.
1. volume : ôte l'ancien volume (deux boîtes blanches) de SM_VN_Batiments_10 ; 2. arbres : ôte ceux de l'emprise (liste gardée dans
Saved/Claude/TG1/cathedrale/arbres_otes.json) ; 3. acteur : VN_Cathedrale, un composant par pièce, et les lampes (LAMPES)."""
import json
import math
import os
import sys

import unreal as u

RACINE = os.path.normpath(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0, os.path.join(RACINE, "Tools", "cathedrale"))
from emprise import emprise  # noqa: E402
import projecteurs  # noqa: E402

S = os.path.join(RACINE, "Saved", "Claude", "TG1", "cathedrale")
D = "/Game/VilleNeuve/Cathedrale"
X, Y, Z, LACET = 175.0, -575.0, 26.3, 121.5
E = 5.4
ETAPES = (os.environ.get("CAT_POSE") or "volume,arbres,acteur").split(",")
A_PART = ("Reliquaire", "Tronc", "Calices", "Secretaire", "MurTresor")      # posées par le jeu (Banque.csv, Banque_Mobilier.csv)
GES = u.get_editor_subsystem(u.EditorActorSubsystem)
ACT = {a.get_actor_label(): a for a in GES.get_all_level_actors()}
CHAUD, BOUGIE = (1.0, 0.89, 0.74), (1.0, 0.79, 0.55)

# x, y, z (repère du lieu, m), candelas, portée m, couleur, ombre
# 26/12 : deux à trois fois plus douces (tout était éclairé pareil : lumière plate) ; le jour vient des vitraux (JOURS)
LAMPES = [(q, 0, E + 7.4, 26, 13, CHAUD, 0) for q in (18.5, 11.5, 4.5, -2.5)] + [(-12, 0, E + 8.6, 60, 18, CHAUD, 1), (-24, 0, E + 7.2, 46, 13, CHAUD, 0)]
LAMPES += [(q, s * 9.2, E + 3.6, 6, 7, CHAUD, 0) for q in (18.4, 11.5, 4.6, -2.4, -24) for s in (1, -1)]
LAMPES += [(-12, s * 14.5, E + 7.0, 18, 13, CHAUD, 0) for s in (1, -1)] + [(-39.0, 0, E + 3.6, 40, 9, CHAUD, 0), (-35.5, 6.8, E + 3.6, 34, 8, CHAUD, 0), (-35.5, -6.8, E + 3.6, 34, 8, CHAUD, 0)]
LAMPES += [(27, 0, E + 4.4, 60, 10, CHAUD, 0), (26, 0, E + 14.5, 90, 13, CHAUD, 0)] + [(27, s * 12, z, 34, 8.5, CHAUD, 0) for s in (1, -1) for z in (E + 3.0, E + 12.5, E + 23, E + 33.5)]
LAMPES += [(q, s * 9.2, E + 11.0, 14, 7, BOUGIE, 0) for q in (15, 1) for s in (1, -1)]
LAMPES += [(-27.0, 16.8, E + 2.7, 40, 7, CHAUD, 0), (-20.6, 16.8, E + 2.7, 34, 6, CHAUD, 0)]
LAMPES += [(-8.8, q, 2.0, 26, 6.5, BOUGIE, 0) for q in (-9.4, 0, 9.4)] + [(-15.6, q, 2.0, 26, 6.5, BOUGIE, 0) for q in (-13, -4.5, 4.5, 13)]
LAMPES += [(-20.5, 0, 2.2, 20, 6, BOUGIE, 0), (-25.2, 0, 2.2, 20, 6, BOUGIE, 0), (-31.0, 0, 2.6, 60, 9, CHAUD, 0), (-38.6, 0, 2.4, 60, 8.5, CHAUD, 0), (-21.7, -7.4, 2.2, 30, 6, CHAUD, 0)]
LAMPES += [(q, 9.6, 1.9, 12, 5.5, BOUGIE, 0) for q in (-22, -29, -36, -43)]
LAMPES += [(43.5, s * 17, 7.0, 70, 13, CHAUD, 0) for s in (1, -1)] + [(q, 18.6, 6.1, 60, 12, CHAUD, 0) for q in (48, 58, 68)] + [(68, -18.6, 6.1, 60, 12, CHAUD, 0)]
LAMPES += [(33.5, y, E + 3.2, 15, 8, CHAUD, 0) for y in (-12, 0, 12)]


def local(x, y):
    a = math.radians(LACET)
    dx, dy = x - X, y - Y
    return dx * math.cos(a) + dy * math.sin(a), -dx * math.sin(a) + dy * math.cos(a)


def volume():
    sm = u.load_asset("/Game/VilleNeuve/Maillages/SM_VN_Batiments_10")
    dm = u.DynamicMesh()
    A, SEL = u.GeometryScript_AssetUtils, u.GeometryScript_MeshSelection
    A.copy_mesh_from_static_mesh_v2(sm, dm, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
    avant = dm.get_triangle_count()
    boite = u.Box(u.Vector((X - 45) * 100, (Y - 45) * 100, 1800), u.Vector((X + 45) * 100, (Y + 45) * 100, 9500))
    s = SEL.select_mesh_elements_in_box(dm, boite, u.GeometryScriptMeshSelectionType.TRIANGLES, False, 3)
    s = next(q for q in (s if isinstance(s, tuple) else (s,)) if isinstance(q, u.GeometryScriptMeshSelection))
    u.GeometryScript_MeshEdits.delete_selected_triangles_from_mesh(dm, s)
    apres = dm.get_triangle_count()
    u.log_warning(f"TG1 ancien volume : {avant} -> {apres} triangles")
    if apres == avant:
        return
    assert avant - apres < 400, "trop de triangles"
    o = u.GeometryScriptCopyMeshToAssetOptions()
    o.set_editor_property("replace_materials", False)
    o.set_editor_property("enable_recompute_normals", False)
    o.set_editor_property("enable_recompute_tangents", False)
    A.copy_mesh_to_static_mesh(dm, sm, o, u.GeometryScriptMeshWriteLOD())
    u.EditorAssetLibrary.save_loaded_asset(sm, False)


def arbres():
    otes, paquets = {}, []
    for nom, a in ACT.items():
        if not nom.startswith("VN_") or nom in ("VN_Cathedrale", "VN_RueModele"):
            continue
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            ids = []
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True)
                p = t.translation
                if emprise(*local(p.x / 100, p.y / 100)):
                    ids.append(i)
                    r = t.rotation.rotator() if hasattr(t.rotation, "rotator") else t.rotation
                    otes.setdefault(nom, []).append([round(v, 1) for v in (p.x, p.y, p.z, r.yaw, t.scale3d.x)])
            if ids:
                a.modify()
                c.remove_instances(ids)
                paquets.append(a.get_package())
    if otes:
        json.dump(otes, open(os.path.join(S, "arbres_otes.json"), "w"))
        assert u.EditorLoadingAndSavingUtils.save_packages(paquets, True)
    u.log_warning("TG1 ôtés : %s ; fichiers %s" % ({k: len(v) for k, v in otes.items()}, [p.get_name() for p in paquets]))


def acteur():
    # détruire l'acteur ne supprime pas son fichier : l'ancien revenait au chargement suivant (six cathédrales superposées le 25/12)
    for a in [a for a in GES.get_all_level_actors() if a.get_actor_label() == "VN_Cathedrale"]:
        vieux = os.path.join(RACINE, "Content", a.get_package().get_name()[6:] + ".uasset")
        GES.destroy_actor(a)
        if os.path.exists(vieux):
            os.replace(vieux, os.path.join(S, "ancien_" + os.path.basename(vieux)))
    plan = json.load(open(os.path.join(S, "plan.json")))
    sds, lib = u.get_engine_subsystem(u.SubobjectDataSubsystem), u.SubobjectDataBlueprintFunctionLibrary
    a = GES.spawn_actor_from_class(u.Actor, u.Vector(0, 0, 0))
    a.set_actor_label("VN_Cathedrale")
    a.tags = list(ACT["VN_Mob_Banc"].tags)
    a.set_editor_property("is_spatially_loaded", False)

    def ajouter(classe):
        racine = sds.k2_gather_subobject_data_for_instance(a)[0]
        h, raison = sds.add_new_subobject(u.AddNewSubobjectParams(parent_handle=racine, new_class=classe, blueprint_context=None))
        assert lib.is_handle_valid(h), raison
        return lib.get_object(lib.get_data(h))
    a.modify()
    for nom, solide in plan["collision"].items():
        if nom in A_PART:
            continue
        c = ajouter(u.StaticMeshComponent)
        c.set_static_mesh(u.load_asset(f"{D}/SM_CAT_{nom}"))
        c.set_editor_property("component_tags", ["CAT_" + nom])
        if solide:
            c.set_collision_profile_name("BlockAll")
        else:
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            c.set_editor_property("can_ever_affect_navigation", False)
        if nom == "Vitraux":
            c.set_editor_property("cast_shadow", False)     # le verre laisse passer le jour
        if nom == "Barrieres":
            c.set_editor_property("hidden_in_game", True)
            c.set_editor_property("visible", False)
            c.set_editor_property("cast_shadow", False)
    for x, y, z, cd, portee, coul, ombre in LAMPES:
        c = ajouter(u.PointLightComponent)
        c.set_editor_property("component_tags", ["CAT_Lampe"])
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_editor_property("relative_location", u.Vector(x * 100, y * 100, z * 100))
        c.set_editor_property("intensity_units", u.LightUnits.CANDELAS)
        c.set_editor_property("intensity", float(cd))
        c.set_editor_property("attenuation_radius", portee * 100.0)
        c.set_editor_property("light_color", u.LinearColor(*coul, 1.0).to_rgbe() if False else u.Color(r=int(255 * coul[0]), g=int(255 * coul[1] ** 0.4545), b=int(255 * coul[2] ** 0.4545), a=255))
        c.set_editor_property("source_radius", 20.0)
        c.set_editor_property("specular_scale", 0.0)         # pas de tache blanche sur les vitraux
        c.set_editor_property("cast_shadows", bool(ombre))
        c.set_editor_property("max_draw_distance", 14000.0 if ombre else 9000.0)
        c.set_editor_property("max_distance_fade_range", 2000.0)
        c.set_editor_property("volumetric_scattering_intensity", 0.15)
    projecteurs.poser(a)
    a.set_actor_location_and_rotation(u.Vector(X * 100, Y * 100, Z * 100), u.Rotator(roll=0, pitch=0, yaw=LACET), False, True)
    assert u.EditorLoadingAndSavingUtils.save_packages([a.get_package()], True)
    b = a.get_actor_bounds(False)
    u.log_warning(f"TG1 posée : {len(plan['collision']) - len(A_PART)} pièces, {len(LAMPES)} lampes, {a.get_package().get_name()}, centre {b[0]}, demi {b[1]}")


for e in ETAPES:
    globals()[e]()
