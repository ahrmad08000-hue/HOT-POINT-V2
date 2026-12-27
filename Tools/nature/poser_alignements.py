"""TG7 (27/12) : plante les platanes d'alignement calculés par plan_alignements.py dans la ville ouverte (éditeur, MCP). Relançable.
Un seul acteur, VN_Alignements ; aucun obstacle solide ajouté : la casse du jeu (Cassables.csv) gère le choc d'une voiture.
Chaque pied est contrôlé par un rayon (vrai trottoir dessous, rien au-dessus à moins de 14 m, aucun mur à moins de 2,6 m) et reçoit sa fosse."""
import json

import unreal

V, Ro, T = unreal.Vector, unreal.Rotator, unreal.Transform
R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
MONDE = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
ACTEURS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
sds, lib = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem), unreal.SubobjectDataBlueprintFunctionLibrary
tous = {a.get_actor_label(): a for a in ACTEURS.get_all_level_actors()}
ignorer = [a for n, a in tous.items() if n.startswith(("VN_Mob_", "VN_Arbre_", "VN_Rives", "VN_Places", "VN_Alignements"))]


def rayon(a, b):
    h = unreal.SystemLibrary.line_trace_single(MONDE, a, b, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, ignorer, unreal.DrawDebugTrace.NONE, True)
    d = h.to_tuple() if h else None
    return (d[4], d[6], d[9].get_actor_label() if d[9] else "") if d else None


poses, refus = {}, {}
for m, x, y, z, lacet, e, rue in json.load(open(R + "Saved/Claude/TG7/alignements.json")):
    x, y, z = x * 100, y * 100, z * 100
    s = rayon(V(x, y, z + 200), V(x, y, z - 300))
    motif = None
    if s is None or not s[2].startswith(("VN_Sol", "VN_Tablier")):
        motif = "pas de trottoir " + (s[2] if s else "vide")
    elif rayon(V(x, y, z + 250), V(x, y, z + 1400)):
        motif = "sous un toit"
    else:
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1), (.7, .7), (-.7, .7), (.7, -.7), (-.7, -.7)):
            h = rayon(V(x, y, z + 250), V(x + dx * 260, y + dy * 260, z + 250))
            if h and not h[2].startswith("VN_Sol"):
                motif = "mur " + h[2][:14]
                break
    if motif:
        refus[motif] = refus.get(motif, 0) + 1
        continue
    pied = s[0].z
    poses.setdefault("NAT_" + m, []).append(T(V(x, y, pied - 4), Ro(roll=0, pitch=0, yaw=lacet), V(e, e, e)))
    q = unreal.MathLibrary.make_rot_from_zx(s[1], unreal.MathLibrary.get_forward_vector(Ro(roll=0, pitch=0, yaw=round(lacet / 90) * 90)))
    poses.setdefault("OBJ_Fosse_Arbre", []).append(T(V(x, y, pied + 0.5), q, V(1, 1, 1)))
a = tous.get("VN_Alignements")
if a is None:
    a = ACTEURS.spawn_actor_from_class(unreal.Actor, V(0, 0, 0))
    a.set_actor_label("VN_Alignements")
    a.tags = list(next(b for n, b in tous.items() if n.startswith("VN_Arbre_")).tags)
    a.set_editor_property("is_spatially_loaded", False)
a.modify()
deja = {str(t): c for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent) for t in c.get_editor_property("component_tags")}
for c in deja.values():
    c.clear_instances()
for nom, liste in poses.items():
    c = deja.get(nom)
    if c is None:
        h, _ = sds.add_new_subobject(unreal.AddNewSubobjectParams(parent_handle=sds.k2_gather_subobject_data_for_instance(a)[0],
                                                                  new_class=unreal.HierarchicalInstancedStaticMeshComponent, blueprint_context=None))
        c = lib.get_object(lib.get_data(h))
        c.set_editor_property("component_tags", [nom])
    c.set_static_mesh(unreal.load_asset(("/Game/VilleNeuve/Nature/SM_" if nom.startswith("NAT") else "/Game/VilleNeuve/Mobilier/SM_") + nom))
    c.add_instances(liste, False, True)
    c.set_collision_profile_name("NoCollision")
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    c.set_editor_property("world_position_offset_disable_distance", 4000)
    unreal.log_warning(f"TG7 {len(liste)} {nom}")
unreal.log_warning(f"TG7 refus {refus}")
p = a.get_package()
unreal.log_warning(f"TG7 paquet {p.get_name()} enregistre {unreal.EditorLoadingAndSavingUtils.save_packages([p], False)}")
unreal.log_warning("TG7 ALIGNEMENTS POSES")
