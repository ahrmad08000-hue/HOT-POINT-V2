"""TG2 (26/12) : le mobilier de /Game/VilleNeuve/Mobilier dans la carte ouverte (éditeur, MCP).
1) les anciens objets sont remplacés aux mêmes places (même sol, même sens) ; 2) l'acteur VN_Places_Decor reçoit fontaines, kiosques,
colonnes d'affiches et boîtes aux lettres, posés sur les places là où rien ne gêne (contrôlé par rayons). Relançable."""
import csv
import math
import os
import random
import sys

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
D = "/Game/VilleNeuve/Mobilier/SM_OBJ_"
V, R, T = unreal.Vector, unreal.Rotator, unreal.Transform
# ancien maillage : [(nouveau, centre dans l'ancien (cm), lacet en plus, échelle en plus)…] ; la face d'un objet neuf regarde +Y
CHOIX = {
    "SM_OutdoorBench_02": [("Banc", (0, 0), -90, 1)], "SM_Bench_3": [("Banc", (110, -40), 0, 1)], "SM_Bench_4": [("Banc", (110, -30), 0, 1)],
    "SM_StreetTrashBin": [("Corbeille", (0, 0), 0, 1)], "SM_Trash": [("Corbeille", (30, -25), 0, 1)],
    "SM_VN_Mob_Lampadaire": [("Lampadaire", (0, 0), 0, 1)], "SM_Lamp_1": [("Lampadaire", (0, 0), 0, 1)],
    "SM_StreetLight_02": [("Lampadaire_Double", (0, 0), 90, 1.5)],
    "SM_VN_Mob_Potelet": [("Potelet", (0, 0), 0, 1)], "SM_Barrier_1": [("Potelet", (0, 0), 0, 1)],
    "SM_Flower_Pot": [("Jardiniere", (x, -5), a, 1) for x, a in ((40, 20), (150, 140), (260, 250))],
    "SM_Bicycle_Stand_1": [("Range_Velo", (52, -14), 0, 1)], "SM_Bicycle_Stand_2": [("Range_Velo", (127, -14), 0, 1)],
    "SM_VN_Mob_Terrasse": [("Terrasse", (0, 0), 0, 1), ("Terrasse_Rouge", (0, 0), 0, 1)],     # une sur deux
    "SM_Bus_stop": [("Abribus", (206, -100), 0, 1)], "SM_Bus_Stop_2": [("Abribus", (150, 62), 0, 1)],
    "SM_Fence_3": [("Garde_Corps", (100, 0), 0, 1)],
}
AU_CHOIX = {"SM_VN_Mob_Terrasse"}                               # une variante par place, au lieu de toutes ensemble


def dire(t):
    unreal.log_warning("TG2 " + t)


ACTEURS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
sds, lib = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem), unreal.SubobjectDataBlueprintFunctionLibrary


def composant(a, etiquette):
    for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
        if etiquette in [str(t) for t in c.get_editor_property("component_tags")]:
            return c
    racine = sds.k2_gather_subobject_data_for_instance(a)[0]
    h, raison = sds.add_new_subobject(unreal.AddNewSubobjectParams(parent_handle=racine, new_class=unreal.HierarchicalInstancedStaticMeshComponent, blueprint_context=None))
    assert lib.is_handle_valid(h), raison
    c = lib.get_object(lib.get_data(h))
    c.set_editor_property("component_tags", [etiquette])
    return c


gc = unreal.load_asset(D + "Garde_Corps")                       # solide : une boîte simple, comme avant (elle retient voitures et piétons)
corps = gc.get_editor_property("body_setup")
corps.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_DEFAULT)
SME = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
SME.remove_collisions(gc)
SME.add_simple_collisions(gc, unreal.ScriptCollisionShapeType.BOX)
unreal.EditorAssetLibrary.save_loaded_asset(gc, False)

tous, change = ACTEURS.get_all_level_actors(), []
points, etiquettes = [], []                                     # tout ce qui est déjà posé, pour ne rien chevaucher
for a in tous:
    if a.get_actor_label() == "VN_Places_Decor":
        continue
    for c in list(a.get_components_by_class(unreal.InstancedStaticMeshComponent)):
        sm = c.static_mesh
        nom = sm.get_name() if sm else ""
        n = c.get_instance_count()
        if nom not in CHOIX:
            if nom.startswith(("SM_NAT_", "SM_OBJ_", "SM_VN_Mob", "SM_VN_Arbre")) and "loin" not in nom:
                points += [(t.translation.x, t.translation.y) for t in (c.get_instance_transform(i, True) for i in range(n))]
            continue
        a.modify(), c.modify()
        variantes, poses = CHOIX[nom], {}
        for i in range(n):
            t = c.get_instance_transform(i, False)
            points.append((t.translation.x, t.translation.y))
            for neuf, (x, y), lacet, e in ([variantes[i % len(variantes)]] if nom in AU_CHOIX else variantes):
                p = t.transform_location(V(x, y, 0))
                r = t.rotation.rotator()
                k = e * (t.scale3d.x if neuf == "Garde_Corps" else 1.0)
                poses.setdefault(neuf, []).append(T(V(p.x, p.y, t.translation.z), R(roll=r.roll, pitch=r.pitch, yaw=r.yaw + lacet), V(k, e, e)))
        for j, (neuf, liste) in enumerate(poses.items()):
            cc = c if j == 0 else composant(a, "TG2_" + neuf)
            if j:                                              # mêmes réglages que le premier
                cc.set_collision_profile_name(c.get_collision_profile_name())
                cc.set_collision_enabled(c.get_collision_enabled())
            cc.set_editor_property("override_materials", [])
            cc.set_static_mesh(unreal.load_asset(D + neuf))
            cc.clear_instances()
            cc.add_instances(liste, False, False)
            cc.set_editor_property("cast_shadow", True)
            dire(f"{len(liste):5} {a.get_actor_label()} : {nom} -> {neuf} ; collision {cc.get_collision_enabled()}")
        change.append(a)

# ---- les places ; on n'approche ni un rendez-vous du fourgon, ni un point de départ des joueurs
INTERDITS = []
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
import plan as P  # noqa: E402
RUES = [((a[0] * 100, a[1] * 100), (b[0] * 100, b[1] * 100), t.type.largeur * 50) for t in P.Plan().troncons for a, b in zip(t.points, t.points[1:])]


def rue_a(p, rayon, rues):
    """Vrai si un cercle touche une rue, trottoirs compris."""
    for (ax, ay), (bx, by), demi in rues:
        l2 = (bx - ax) ** 2 + (by - ay) ** 2 or 1e-9
        t = max(0, min(1, ((p[0] - ax) * (bx - ax) + (p[1] - ay) * (by - ay)) / l2))
        if math.dist(p, (ax + t * (bx - ax), ay + t * (by - ay))) < demi + rayon + 40:
            return True
    return False


for fichier, r in (("Partie/AiresRDV.csv", 900), ("Partie/SortiesVille.csv", 900), ("VilleNeuve/PointsApparition.csv", 350), ("VilleNeuve/Lieux_VilleNeuve.csv", 700)):
    for l in csv.DictReader(open(os.path.join(RACINE, "Data", fichier), encoding="utf-8-sig")):
        INTERDITS.append((float(l["x_m"]) * 100, float(l["y_m"]) * 100, r))
monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def sol(x, y):
    h = unreal.SystemLibrary.line_trace_single(monde, V(x, y, 9000), V(x, y, -2000), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    if not h:
        return None
    d = h.to_tuple()
    comp = d[10] if isinstance(d[10], unreal.ActorComponent) else None
    sm = comp.static_mesh.get_name() if isinstance(comp, unreal.StaticMeshComponent) and comp.static_mesh else ""
    return d[4].z, sm


def dans(p, poly):
    d, j = False, len(poly) - 1
    for i in range(len(poly)):
        (xi, yi), (xj, yj) = poly[i], poly[j]
        if (yi > p[1]) != (yj > p[1]) and p[0] < (xj - xi) * (p[1] - yi) / (yj - yi) + xi:
            d = not d
        j = i
    return d


def bord(p, poly):
    m = 1e9
    for (ax, ay), (bx, by) in zip(poly, poly[1:] + poly[:1]):
        l2 = (bx - ax) ** 2 + (by - ay) ** 2 or 1e-9
        t = max(0, min(1, ((p[0] - ax) * (bx - ax) + (p[1] - ay) * (by - ay)) / l2))
        m = min(m, math.dist(p, (ax + t * (bx - ax), ay + t * (by - ay))))
    return m


def libre(p, rayon, poly, marge=150):
    if any(math.dist(p, q[:2]) < rayon + q[2] for q in INTERDITS):
        return None
    if rue_a(p, rayon, rues_ici):
        return None
    if not dans(p, poly) or bord(p, poly) < rayon + marge or any(math.dist(p, q) < rayon + marge for q in points):
        return None
    zs = []
    for k in range(9):
        a, r = k * math.pi / 4, 0 if k == 8 else rayon
        s = sol(p[0] + r * math.cos(a), p[1] + r * math.sin(a))
        if s is None or not s[1].startswith("SM_VN_Sol"):
            return None
        zs.append(s[0])
    return min(zs) if max(zs) - min(zs) < 14 else None


poses = {}
for l in csv.DictReader(open(os.path.join(RACINE, "Data", "VilleNeuve", "Places.csv"), encoding="utf-8-sig")):
    poly = [tuple(float(v) * 100 for v in q.split(":")) for q in l["polygone"].split("|")]
    cx, cy = sum(p[0] for p in poly) / len(poly), sum(p[1] for p in poly) / len(poly)
    xs, ys = [p[0] for p in poly], [p[1] for p in poly]
    grille = [(x, y) for x in range(int(min(xs)), int(max(xs)), 150) for y in range(int(min(ys)), int(max(ys)), 150)]
    grille.sort(key=lambda p: math.dist(p, (cx, cy)))
    rng = random.Random(l["Name"])
    rues_ici = [r for r in RUES if min(r[0][0], r[1][0]) < max(xs) + 4000 and max(r[0][0], r[1][0]) > min(xs) - 4000
                and min(r[0][1], r[1][1]) < max(ys) + 4000 and max(r[0][1], r[1][1]) > min(ys) - 4000]
    tout, points = points, [q for q in points if min(xs) - 900 < q[0] < max(xs) + 900 and min(ys) - 900 < q[1] < max(ys) + 900]
    for nom, rayon, combien, ecart in (("Fontaine", 215, 1, 0), ("Kiosque", 195, 1, 1150), ("Colonne_Affiches", 75, 2, 1100), ("Boite_Lettres", 30, 1, 700), ("Jardiniere", 55, 4, 520)):
        faits = 0
        for p in grille:
            if faits >= combien:
                break
            if ecart and math.dist(p, (cx, cy)) < ecart:
                continue
            sous = None
            if nom == "Fontaine":                               # le grand rond fleuri si la place le permet, sinon le petit, sinon rien dessous
                for sous, r in (("Rond_Fleuri", 740), ("Rond_Petit", 405), (None, 215)):
                    essais = [q for q in grille if math.dist(q, (cx, cy)) < (1500 if r > 700 else 900)] if r > 215 else grille
                    trouve = next(((q, h) for q in essais for h in [libre(q, r, poly, 60)] if h is not None), None)
                    if trouve:
                        p, z = trouve
                        break
                else:
                    break                                      # aucune place pour une fontaine ici
            else:
                z = libre(p, rayon, poly)
                if z is None:
                    continue
            lacet = math.degrees(math.atan2(cy - p[1], cx - p[0])) - 90 if nom != "Fontaine" else rng.uniform(0, 90)     # la face vers le centre
            poses.setdefault(nom, []).append(T(V(p[0], p[1], z), R(roll=0, pitch=0, yaw=lacet), V(1, 1, 1)))
            points.append(p)
            if sous:
                poses.setdefault(sous, []).append(T(V(p[0], p[1], z), R(roll=0, pitch=0, yaw=45.0), V(1, 1, 1)))
                R0 = 480 if sous == "Rond_Fleuri" else 330
                for k in range(4):                             # quatre bancs face à l'eau
                    a = k * math.pi / 2
                    poses.setdefault("Banc", []).append(T(V(p[0] + R0 * math.cos(a), p[1] + R0 * math.sin(a), z + 4), R(roll=0, pitch=0, yaw=math.degrees(a) + 90), V(1, 1, 1)))
                rr = 760 if sous == "Rond_Fleuri" else 420
                points += [(p[0] + rr * math.cos(k * math.pi / 8), p[1] + rr * math.sin(k * math.pi / 8)) for k in range(16)]
            faits += 1
            if ecart:                                           # les suivants ailleurs sur la place, pas en tas
                grille.sort(key=lambda q: -min(math.dist(q, w) for w in points[-6:]) if math.dist(q, (cx, cy)) < 2600 else 1e9)
        dire(f"{l['Name']} : {nom} {faits} sur {combien}")
    points = tout + points
a = next((x for x in tous if x.get_actor_label() == "VN_Places_Decor"), None)
if a is None:
    a = ACTEURS.spawn_actor_from_class(unreal.Actor, V(0, 0, 0))
    a.set_actor_label("VN_Places_Decor")
    a.tags = list(next(x for x in tous if x.get_actor_label() == "VN_Mob_Banc").tags)
    a.set_editor_property("is_spatially_loaded", False)
a.modify()
for nom, liste in poses.items():
    c = composant(a, nom)
    c.set_static_mesh(unreal.load_asset(D + nom))
    c.clear_instances()
    c.add_instances(liste, False, True)
    c.set_collision_profile_name("BlockAll")
    c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
    dire(f"places : {len(liste)} {nom} : " + " ".join(f"({t.translation.x / 100:.0f};{t.translation.y / 100:.0f})" for t in liste))
change.append(a)
for p in sorted({x.get_package().get_name() for x in change}):
    dire("paquet " + p)
dire("MOBILIER POSE")
