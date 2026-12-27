"""TG7 (27/12) : retouches de la carte après la critique indépendante. Éditeur ouvert sur la ville (MCP), relançable.
1) un seul métier par boutique : les étalages d'une même devanture deviennent tous du même genre (on lisait fleuriste, libraire et potier sous
   un même store) ; deux boutiques voisines ont des métiers différents ; 2) le bas nu des pignons (VN_Pignons) reçoit un vrai rez-de-chaussée de
pierre ; 3) les marquages au sol ne portent plus d'ombre (ils avaient l'air de plaques posées) ; 4) les grilles d'arbre sont encastrées."""
import collections
import math
import random

import unreal as u

V, Ro, T = u.Vector, u.Rotator, u.Transform
tous = list(u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors())
sds, lib = u.get_engine_subsystem(u.SubobjectDataSubsystem), u.SubobjectDataBlueprintFunctionLibrary
paquets = {}


def comps(prefixe):
    for a in tous:
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            if c.static_mesh and c.static_mesh.get_name().startswith(prefixe):
                yield a, c


# ---- 1. les étalages
etals, par = [], {}
for a, c in comps("SM_FAC_Etal_"):
    m = c.static_mesh.get_name()[12:]
    par.setdefault(a.get_actor_label(), {})[m] = (a, c)
    etals += [(a.get_actor_label(), m, c.get_instance_transform(i, True)) for i in range(c.get_instance_count())]
METIERS = sorted({m for _, m, _ in etals})
G = collections.defaultdict(list)
for i, (_, _, t) in enumerate(etals):
    G[int(t.translation.x // 1000), int(t.translation.y // 1000)].append(i)


def voisins(i, d):
    p = etals[i][2].translation
    k = int(d // 1000) + 1
    cx, cy = int(p.x // 1000), int(p.y // 1000)
    for x in range(cx - k, cx + k + 1):
        for y in range(cy - k, cy + k + 1):
            for j in G.get((x, y), ()):
                q = etals[j][2].translation
                if j != i and math.hypot(p.x - q.x, p.y - q.y) < d and abs(p.z - q.z) < 250:
                    yield j


portes = collections.defaultdict(list)
for a, c in comps("SM_FAC_RDC_Porte_Commerce"):
    for i in range(c.get_instance_count()):
        p = c.get_instance_transform(i, True).transform_location(V(150, 0, 0))
        portes[int(p.x // 500), int(p.y // 500)].append((p.x, p.y))


def porte_au(x, y):
    return any(math.hypot(px - x, py - y) < 190 for a in (-1, 0, 1) for b in (-1, 0, 1) for px, py in portes.get((int(x // 500) + a, int(y // 500) + b), ()))


chef = list(range(len(etals)))


def racine(i):
    while chef[i] != i:
        chef[i] = chef[chef[i]]
        i = chef[i]
    return i


for i in range(len(etals)):                                    # une devanture : des étalages à moins de deux travées (la porte de la boutique entre eux), même mur
    li = etals[i][2].rotation.rotator().yaw
    for j in voisins(i, 660.0):
        if abs((etals[j][2].rotation.rotator().yaw - li + 180) % 360 - 180) < 8:
            p, q = etals[i][2].translation, etals[j][2].translation
            # deux vitrines séparées par une travée : la même boutique si cette travée est SA porte, deux boutiques si c'est celle de l'immeuble
            if math.hypot(p.x - q.x, p.y - q.y) < 400 or porte_au((p.x + q.x) / 2, (p.y + q.y) / 2):
                chef[racine(j)] = racine(i)
boutiques = collections.defaultdict(list)
for i in range(len(etals)):
    boutiques[racine(i)].append(i)
choix, neuf = {}, {}
for r in sorted(boutiques, key=lambda r: (round(etals[r][2].translation.x), round(etals[r][2].translation.y))):
    p = etals[r][2].translation
    proches = {choix[racine(j)] for i in boutiques[r] for j in voisins(i, 2600.0) if racine(j) in choix}
    libres = [m for m in METIERS if m not in proches] or METIERS
    choix[r] = random.Random(int(p.x) * 31 + int(p.y)).choice(libres)
    for i in boutiques[r]:
        neuf[i] = choix[r]
for acteur, d in par.items():
    a = next(iter(d.values()))[0]
    if set(d) != set(METIERS):
        u.log_warning(f"TG7 etals : {acteur} n'a que {sorted(d)}, laisse")
        continue
    a.modify()
    lots = collections.defaultdict(list)
    for i, (qui, _, t) in enumerate(etals):
        if qui == acteur:
            lots[neuf[i]].append(t)
    for m, (_, c) in d.items():
        c.modify()
        c.clear_instances()
        c.add_instances(lots[m], False, True)
    paquets[a.get_package().get_name()] = a.get_package()
    u.log_warning(f"TG7 etals {acteur} : {len(boutiques)} boutiques, " + ", ".join(f"{m} {len(v)}" for m, v in sorted(lots.items())))

# ---- 2. le bas des pignons
D = "/Game/VilleNeuve/Facades/Pieces/SM_FAC_"
for a in tous:
    if a.get_actor_label() != "VN_Pignons":
        continue
    cs = {c.static_mesh.get_name()[7:]: c for c in a.get_components_by_class(u.InstancedStaticMeshComponent) if c.static_mesh}
    mur = cs["Mur_Uni"]
    nb = mur.get_editor_property("num_custom_data_floats")
    data, garde, pierre = list(mur.get_editor_property("per_instance_sm_custom_data")), [], collections.defaultdict(list)
    for i in range(mur.get_instance_count()):
        t, d = mur.get_instance_transform(i, True), data[i * nb:(i + 1) * nb]
        L, h = t.scale3d.x, t.scale3d.z
        if L < 2.0 or not 3.6 < h < 5.6:
            garde.append((t, d))
            continue
        n = max(1, round(L / 3.0))
        ex, r = L / n / 3.0, t.rotation.rotator()
        for k in range(n):
            p = t.transform_location(V(k / n * 100.0, 0, 0))
            pierre["RDC_Fenetre" if n == 1 or k % 2 == (n % 2 == 0) else "RDC_Plein"].append((T(V(p.x, p.y, t.translation.z), Ro(roll=0, pitch=0, yaw=r.yaw), V(ex, 1, h / 4.5)), d))
    a.modify()
    for nom, liste in [("Mur_Uni", garde)] + list(pierre.items()):
        c = cs.get(nom)
        if c is None:
            h, _ = sds.add_new_subobject(u.AddNewSubobjectParams(parent_handle=sds.k2_gather_subobject_data_for_instance(a)[0], new_class=mur.get_class(), blueprint_context=None))
            c = lib.get_object(lib.get_data(h))
            c.set_static_mesh(u.load_asset(D + nom))
            c.set_editor_property("num_custom_data_floats", nb)
            c.set_editor_property("component_tags", [nom])
            c.set_collision_profile_name("BlockAll")
            c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS)
        elif nom != "Mur_Uni":                                 # relance : on ajoute à ce qui est déjà là
            v = list(c.get_editor_property("per_instance_sm_custom_data"))
            liste = [(c.get_instance_transform(i, True), v[i * nb:(i + 1) * nb]) for i in range(c.get_instance_count())] + liste
        c.modify()
        c.clear_instances()
        c.add_instances([e[0] for e in liste], False, True)
        c.set_editor_property("per_instance_sm_custom_data", [x for e in liste for x in e[1]])
        u.log_warning(f"TG7 pignons {nom} {len(liste)}")
    paquets[a.get_package().get_name()] = a.get_package()

# ---- 3. et 4. peinture sans ombre, grilles encastrées
for a in tous:
    if "Marquages" in a.get_actor_label():
        for c in a.get_components_by_class(u.StaticMeshComponent):
            c.modify()
            c.set_editor_property("cast_shadow", False)
            c.set_editor_property("cast_contact_shadow", False)
        paquets[a.get_package().get_name()] = a.get_package()
n = 0
for a, c in comps("SM_OBJ_Fosse_Arbre"):
    tags = [str(t) for t in c.get_editor_property("component_tags")]
    if "TG7_encastree" in tags:
        continue
    ts = [c.get_instance_transform(i, True) for i in range(c.get_instance_count())]
    a.modify(), c.modify()
    c.clear_instances()
    c.add_instances([T(V(t.translation.x, t.translation.y, t.translation.z - 2.6), t.rotation.rotator(), t.scale3d) for t in ts], False, True)
    c.set_editor_property("component_tags", tags + ["TG7_encastree"])
    paquets[a.get_package().get_name()] = a.get_package()
    n += len(ts)
u.log_warning(f"TG7 grilles encastrees {n}")
u.log_warning(f"TG7 retouches enregistrees {u.EditorLoadingAndSavingUtils.save_packages(list(paquets.values()), False)} {list(paquets)}")
u.log_warning("TG7 VILLE RETOUCHEE")
