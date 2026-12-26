"""TG2 (26/12) : les deux esplanades vides de la vieille ville (rues 106 et 108, vues au tour de la ville). Elles sont en pente : pas de fontaine,
mais des tilleuls dans leur fosse au bord de la pelouse, des bancs, des terrasses et des bacs fleuris. Éditeur ouvert, MCP. Relançable."""
import unreal

V, R, T = unreal.Vector, unreal.Rotator, unreal.Transform
MONDE = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
ACTEURS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
sds, lib = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem), unreal.SubobjectDataBlueprintFunctionLibrary
# (objet, x m, y m, lacet) ; la face regarde +Y à lacet 0, donc vers la rue (-X) à 90
PLAN = [("NAT_Tilleul_A", 9.0, -455.0, 10), ("NAT_Tilleul_A", 8.0, -463.0, 80), ("NAT_Tilleul_A", 6.5, -471.0, 200), ("NAT_Tilleul_A", 5.0, -479.0, 300),
        ("OBJ_Banc", 7.2, -459.0, 90), ("OBJ_Banc", 5.8, -467.0, 90), ("OBJ_Banc", 4.4, -475.0, 90),
        ("OBJ_Jardiniere", 3.0, -457.0, 0), ("OBJ_Jardiniere", 2.4, -465.0, 40), ("OBJ_Jardiniere", 1.6, -473.0, 90), ("OBJ_Colonne_Affiches", 4.0, -451.5, 0),
        ("NAT_Tilleul_A", 36.0, -371.0, 30), ("NAT_Tilleul_A", 40.0, -364.0, 120), ("NAT_Tilleul_A", 43.5, -357.0, 250),
        ("OBJ_Terrasse_Rouge", 31.5, -365.0, 20), ("OBJ_Terrasse", 32.0, -360.8, 75), ("OBJ_Terrasse_Rouge", 35.6, -358.2, 140), ("OBJ_Terrasse", 35.8, -362.6, 200),
        ("OBJ_Banc", 38.2, -367.5, 90), ("OBJ_Banc", 41.8, -360.5, 90), ("OBJ_Jardiniere", 31.0, -370.5, 0), ("OBJ_Jardiniere", 38.8, -355.0, 60), ("OBJ_Jardiniere", 30.0, -357.0, 30)]


def dire(t):
    unreal.log_warning("TG2 " + t)


tous = {a.get_actor_label(): a for a in ACTEURS.get_all_level_actors()}
ignorer = [a for n, a in tous.items() if n.startswith(("VN_Mob_", "VN_Arbre_", "VN_Rives", "VN_Places"))]


def sol(x, y):
    h = unreal.SystemLibrary.line_trace_single(MONDE, V(x, y, 9000), V(x, y, -2000), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, ignorer, unreal.DrawDebugTrace.NONE, True)
    d = h.to_tuple() if h else None
    return (d[4].z, d[6]) if d and d[9].get_actor_label().startswith("VN_Sol") else None


poses = {}
for nom, x, y, lacet in PLAN + [("OBJ_Fosse_Arbre", x, y, 0) for n, x, y, _ in PLAN if n.startswith("NAT")]:
    s = sol(x * 100, y * 100)
    if s is None:
        dire(f"hors du sol : {nom} {x} {y}")
        continue
    z, n = s
    if nom.startswith("NAT"):
        r = R(roll=0, pitch=0, yaw=lacet)
    else:                                                       # meubles et fosses suivent la pente ; un arbre pousse droit
        q = unreal.MathLibrary.make_rot_from_zx(n, unreal.MathLibrary.get_forward_vector(R(roll=0, pitch=0, yaw=lacet)))
        r = q
    poses.setdefault(nom, []).append(T(V(x * 100, y * 100, z + (0.5 if "Fosse" in nom else 0)), r, V(1, 1, 1)))
a = tous.get("VN_Places_Vides")
if a is None:
    a = ACTEURS.spawn_actor_from_class(unreal.Actor, V(0, 0, 0))
    a.set_actor_label("VN_Places_Vides")
    a.tags = list(tous["VN_Mob_Banc"].tags)
    a.set_editor_property("is_spatially_loaded", False)
a.modify()
deja = {str(e): c for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent) for e in c.get_editor_property("component_tags")}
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
    solide = nom == "OBJ_Colonne_Affiches"
    c.set_collision_profile_name("BlockAll" if solide else "NoCollision")
    c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS if solide else unreal.CollisionEnabled.NO_COLLISION)
    dire(f"{len(liste)} {nom}")
dire("paquet " + a.get_package().get_name())
dire("PLACES AMENAGEES")
