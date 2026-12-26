"""TG2 (26/12) : corrige ce que controler_decor.py a relevé (éditeur ouvert, MCP ; lit Saved/Claude/TG2/controle.json, à refaire juste avant).
Règles : un arbre se pose au sol, ou disparaît s'il n'y en a pas (eau, pont, vide) ; un garde-corps sans rien dessous disparaît ; de deux objets
l'un dans l'autre, le moins utile s'en va ; un banc dans un garde-corps avance ; un abribus à l'envers se retourne ; un feuillage dans une façade rapetisse."""
import collections
import json
import math
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
V, R, T = unreal.Vector, unreal.Rotator, unreal.Transform
MONDE = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
RELEVE = os.path.join(RACINE, "Saved", "Claude", "TG2", "controle.json")      # ne sert qu'une fois : ses numéros changent dès qu'on retire un objet
D = json.load(open(RELEVE, encoding="utf-8")) if os.path.exists(RELEVE) else []
UTILE = ["FEU", "PANNEAU", "ABRIBUS", "LAMPADAIRE", "FONTAINE", "KIOSQUE", "GARDE_CORPS", "BARRIERE", "COLONNE", "TERRASSE", "BANC", "ARBRE", "CONTENEUR", "RANGE_VELO", "JARDINIERE", "BOITE", "POTELET", "BORNE",
         "CORBEILLE", "SCOOTER", "POUBELLE", "MASSIF", "BAC", "POT", "CAISSE", "CARTON", "SAC", "BUISSON"]
SOL = ("VN_Sol", "VN_RueModele", "VN_Decor", "VN_Rampe")
INTOUCHABLES = ("VN_Fac_Kit",)                                  # jardinières de fenêtre et bacs du kit : à leur place, au-dessus du sol


def dire(t):
    unreal.log_warning("TG2 " + t)


acteurs = {a.get_actor_label(): a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()}
IGNORER = [a for n, a in acteurs.items() if n.startswith(("VN_Mob_", "VN_Arbre_", "VN_Rives", "VN_Marina", "VN_Places", "VN_Pack"))]


def dessous(x, y, z0, z1):
    """Le premier solide sous un point : hauteur, acteur, verticalité."""
    h = unreal.SystemLibrary.line_trace_single(MONDE, V(x, y, z0), V(x, y, z1), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, IGNORER, unreal.DrawDebugTrace.NONE, True)
    if not h:
        return None
    d = h.to_tuple()
    return d[4].z, d[9].get_actor_label() if d[9] else "", d[6].z


actions = {}                                                    # (acteur, composant, indice) -> ("oter",) ou ("poser", dx, dy, dz, lacet, échelle)
bilan = collections.Counter()


def agir(o, quoi, raison, **k):
    c = (o["acteur"], o["comp"], o["i"])
    if o["acteur"].startswith(INTOUCHABLES):
        return
    if quoi == "oter":
        actions[c] = None
    elif actions.get(c, {}) is not None:
        actions.setdefault(c, {}).update(k)
    bilan[(raison, o["genre"], quoi)] += 1


for o in D:
    q, g, x, y, z = o["quoi"], o["genre"], o["x"], o["y"], o["z"]
    if q in ("VIDE", "FLOTTE", "ENTERRE"):
        if g in ("ARBRE", "BUISSON") and o["acteur"] != "VN_RueModele":
            s = dessous(x, y, 20000, -4000)
            if s is None or not s[1].startswith(SOL) or s[2] < 0.55:
                agir(o, "oter", "sans sol")
            else:                                              # le plus bas de quatre points autour du pied : pas de racine en l'air sur une pente
                h = [s[0]] + [d[0] for a in range(4) for d in [dessous(x + 60 * math.cos(a * 1.57), y + 60 * math.sin(a * 1.57), s[0] + 300, s[0] - 300)] if d and d[1].startswith(SOL)]
                agir(o, "poser", "au sol", z=min(h) - 6)
        elif g in ("GARDE_CORPS", "BARRIERE"):
            p = [d for dx, dy in ((0, 0), (70, 0), (-70, 0), (0, 70), (0, -70)) for d in [dessous(x + dx, y + dy, z + 100, z - 160)] if d]
            if not p or q == "FLOTTE":
                agir(o, "oter", "sans sol")
    elif q == "DOUBLE":
        g2, a2, c2, i2 = o["avec"].split("|")
        o2 = dict(acteur=a2, comp=c2, i=int(i2), genre=g2)
        if {g, g2} == {"BANC", "GARDE_CORPS"}:
            b = o if g == "BANC" else o2
            if b is o:
                a = math.radians(o["lacet"])
                agir(o, "poser", "banc avancé", x=x - math.sin(a) * 50, y=y + math.cos(a) * 50)
        elif {g, g2} == {"ABRIBUS", "GARDE_CORPS"}:
            agir(o if g == "GARDE_CORPS" else o2, "oter", "dans un abribus")
        else:
            moindre = o if UTILE.index(g) > UTILE.index(g2) else o2
            if moindre["acteur"] == "VN_RueModele" and (o2 if moindre is o else o)["acteur"].startswith(INTOUCHABLES):
                pass
            agir(moindre, "oter", "l'un dans l'autre")
    elif q == "MUR":
        if g in ("BUISSON", "ARBRE") and o["acteur"] != "VN_RueModele":
            agir(o, "oter", "dans un mur")
        elif g == "RANGE_VELO":
            for k in range(8):                                  # s'écarter du mur
                a = k * math.pi / 4
                if not unreal.SystemLibrary.line_trace_single(MONDE, V(x, y, z + 90), V(x + 160 * math.cos(a), y + 160 * math.sin(a), z + 90), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, IGNORER,
                                                              unreal.DrawDebugTrace.NONE, True):
                    b = a + math.pi
                    if unreal.SystemLibrary.line_trace_single(MONDE, V(x, y, z + 90), V(x + 160 * math.cos(b), y + 160 * math.sin(b), z + 90), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, IGNORER,
                                                              unreal.DrawDebugTrace.NONE, True):
                        agir(o, "poser", "écarté du mur", x=x + 30 * math.cos(a), y=y + 30 * math.sin(a))
                        break
    elif q == "COURONNE":
        agir(o, "poser", "feuillage hors du mur", k=0.74)
    elif q == "PORTE" and g != "PORTE":
        agir(o, "oter", "devant une porte")
    elif q == "CHAUSSEE":
        agir(o, "oter", "sur la route")
    elif q == "DOS" and g == "ABRIBUS":
        agir(o, "poser", "demi-tour", lacet=o["lacet"] + 180)

# ---- ce que le tour à pied a montré (456 photos, 26/12) : la matière du sol dit si l'objet est à sa place
import csv  # noqa: E402
import sys  # noqa: E402
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
import plan as P  # noqa: E402
FOSSES = json.load(open(os.path.join(RACINE, "Data", "VilleNeuve", "Fosses_Existantes.json")))        # celles de la voirie [m ou cm]
ech = 1 if max(abs(f[0]) for f in FOSSES) > 3000 else 100
cases = collections.defaultdict(list)
for f in FOSSES:
    cases[(int(f[0] * ech // 500), int(f[1] * ech // 500))].append((f[0] * ech, f[1] * ech))
if "VN_Mob_TG2" in acteurs:                                      # relançable : les fosses déjà ajoutées comptent
    for c in acteurs["VN_Mob_TG2"].get_components_by_class(unreal.InstancedStaticMeshComponent):
        if c.static_mesh and c.static_mesh.get_name() == "SM_OBJ_Fosse_Arbre":
            for i in range(c.get_instance_count()):
                q = c.get_instance_transform(i, True).translation
                cases[(int(q.x // 500), int(q.y // 500))].append((q.x, q.y))
SEGS = collections.defaultdict(list)
for tr in P.Plan().troncons:
    for (ax, ay), (bx, by) in zip(tr.points, tr.points[1:]):
        for i in range(int(min(ax, bx) // 40) - 1, int(max(ax, bx) // 40) + 2):
            for j in range(int(min(ay, by) // 40) - 1, int(max(ay, by) // 40) + 2):
                SEGS[(i, j)].append((ax * 100, ay * 100, bx * 100, by * 100, tr))


def rue(x, y):
    """La rue la plus proche : distance à l'axe, tronçon, point de l'axe, direction en degrés."""
    m = None
    for ax, ay, bx, by, tr in SEGS.get((int(x // 4000), int(y // 4000)), ()):
        l2 = (bx - ax) ** 2 + (by - ay) ** 2 or 1e-9
        k = max(0, min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / l2))
        px, py = ax + k * (bx - ax), ay + k * (by - ay)
        d = math.hypot(x - px, y - py)
        if m is None or d - tr.type.chaussee * 50 < m[0] - m[1].type.chaussee * 50:
            m = (d, tr, px, py, math.degrees(math.atan2(by - ay, bx - ax)))
    return m


def matiere(x, y, z):
    h = unreal.SystemLibrary.line_trace_single(MONDE, V(x, y, z + 150), V(x, y, z - 600), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, IGNORER, unreal.DrawDebugTrace.NONE, True)
    if not h:
        return "RIEN", z
    d = h.to_tuple()
    r = d[10].get_material_from_collision_face_index(d[15])
    m = r[0] if isinstance(r, tuple) else r
    return (m.get_name() if m else ""), d[4].z


DALLES = ("MI_VN_Trottoir", "MI_VN_Dalle", "MI_VN_Paves")
neufs = collections.defaultdict(list)                           # objets ajoutés, dans VN_Decor_TG2
bacs = []
for nom_a, a in acteurs.items():
    if not nom_a.startswith(("VN_Arbre_", "VN_Mob_", "VN_Rives", "VN_Marina")) or nom_a.endswith("_loin"):
        continue
    for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
        sm = c.static_mesh.get_name() if c.static_mesh else ""
        for i in range(c.get_instance_count()):
            cle = (nom_a, c.get_name(), i)
            if cle in actions and actions[cle] is None:
                continue
            t = c.get_instance_transform(i, True)
            x, y, z, lacet = t.translation.x, t.translation.y, t.translation.z, t.rotation.rotator().yaw
            o = dict(acteur=nom_a, comp=c.get_name(), i=i)
            if sm.startswith(("SM_NAT_", "SM_VN_Arbre_")):
                buisson = "Buisson" in sm
                m, zs = matiere(x, y, z)
                o["genre"] = "BUISSON" if buisson else "ARBRE"
                if m in ("RIEN", "MI_VN_Eau", "MI_VN_Pierre_Quai", "M_FAC_Stylise"):
                    agir(o, "oter", "sans terre")
                elif m in DALLES and buisson:                   # un buisson ne pousse pas dans une dalle : un bac fleuri sur deux places, rien sur un trottoir
                    agir(o, "oter", "buisson sur une dalle")
                    if m == "MI_VN_Dalle" and i % 3 == 0:
                        neufs["Jardiniere"].append((x, y, zs, (i * 47) % 360, 1.0))
                elif m in DALLES:
                    if not any(math.hypot(x - fx, y - fy) < 130 for p in range(-1, 2) for q in range(-1, 2) for fx, fy in cases.get((int(x // 500) + p, int(y // 500) + q), ())):
                        r = rue(x, y)
                        neufs["Fosse_Arbre"].append((x, y, zs + 0.5, r[4] if r else lacet, 1.0 if "Tilleul" in sm else 1.15))
            elif sm.startswith("SM_OBJ_Garde_Corps"):
                r = rue(x, y)
                if r and r[0] < r[1].type.largeur * 50 - 20:
                    e = abs((lacet - r[4] + 90) % 180 - 90)
                    m = matiere(x, y, z)[0]
                    if e > 40 and (m in DALLES or "Asphalte" in m or "Marqu" in m or "Bordure" in m):
                        agir(dict(o, genre="GARDE_CORPS"), "oter", "en travers d'une rue")
            elif sm.startswith("SM_VN_Mob_Scooter"):
                r = rue(x, y)
                if r and r[0] < r[1].type.largeur * 50 + 50:    # garé le long de la bordure, dans le sens de la rue
                    d = r[1].type.chaussee * 50 + 50
                    k = d / max(1.0, r[0])
                    agir(dict(o, genre="SCOOTER"), "poser", "rangé au bord", x=r[2] + (x - r[2]) * k, y=r[3] + (y - r[3]) * k, lacet=r[4] + (0 if i % 2 else 180))
            elif sm.startswith(("SM_Trashbag", "SM_Cardboard", "SM_PlasticCrate", "SM_MetalTrashCan")):
                r = rue(x, y)
                if r and r[1].type.nom in ("RUELLE", "PETITE_RUE") and r[1].type.chaussee * 50 < r[0] < r[1].type.largeur * 50:
                    d = r[1].type.largeur * 50 + 15             # contre la façade ou la pelouse, pas au milieu du passage
                    k = d / max(1.0, r[0])
                    nx, ny = r[2] + (x - r[2]) * k, r[3] + (y - r[3]) * k
                    if not unreal.SystemLibrary.line_trace_single(MONDE, V(x, y, z + 40), V(nx + (nx - x) * 0.4, ny + (ny - y) * 0.4, z + 40), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, IGNORER,
                                                                  unreal.DrawDebugTrace.NONE, True):
                        agir(dict(o, genre="SAC"), "poser", "poussé sur le côté", x=nx, y=ny, z=matiere(nx, ny, z)[1])
            elif sm.startswith("SM_Trash_2"):                   # « TRASH », en anglais : remplacé par le point de tri de la famille
                b = c.static_mesh.get_bounding_box()
                p = t.transform_location(V((b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2, 0))
                r = rue(p.x, p.y)
                agir(dict(o, genre="CONTENEUR"), "oter", "remplacé par un point de tri")
                neufs["Bac_Tri"].append((p.x, p.y, matiere(p.x, p.y, z)[1], math.degrees(math.atan2(r[3] - p.y, r[2] - p.x)) - 90 if r else lacet, 1.0))

recales = 0
for nom_a, a in acteurs.items():                                # le sol des rues a été refait : tout ce qui y est posé le suit, au centimètre
    if not nom_a.startswith(("VN_Mob_", "VN_Rives", "VN_Marina", "VN_Places_Decor", "VN_Arbre_")) or nom_a.endswith("_loin"):
        continue
    for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
        sm = c.static_mesh.get_name() if c.static_mesh else ""
        for i in range(c.get_instance_count()):
            cle = (nom_a, c.get_name(), i)
            if cle in actions:
                continue
            p = c.get_instance_transform(i, True).translation
            s = dessous(p.x, p.y, p.z + 60, p.z - 60)
            if s and s[1].startswith(("VN_Sol", "VN_Tablier")) and s[2] > 0.9:
                d = s[0] - p.z + (0.5 if "Fosse" in sm else -4 if "Fleurs" in sm else 0)
                if 1.5 < abs(d) < 45 and not ("NAT_" in sm and abs(d) < 8):
                    actions[cle] = dict(z=p.z + d)
                    recales += 1
dire(f"recalés sur le sol : {recales}")

cubes = next((a for n, a in acteurs.items() if n.startswith("VN_Decor_Fleurs_Giratoire")), None)
if cubes and all(c.is_visible() for c in cubes.get_components_by_class(unreal.StaticMeshComponent)):                          # les cubes du grand rond-point -> quatre anneaux de vraies fleurs, sur l'herbe
    o_, e_ = cubes.get_actor_bounds(False)
    for k, (part, nom) in enumerate(((0.96, "Fleurs_Rouge"), (0.90, "Fleurs_Blanc"), (0.62, "Fleurs_Violet"), (0.56, "Fleurs_Rose"))):
        R0 = min(e_.x, e_.y) * part
        nb = int(2 * math.pi * R0 / 105)
        for i in range(nb):
            if (i * 8 // nb) % 2 and k > 1:                     # les anneaux du dedans laissent des passages
                continue
            a = 2 * math.pi * (i + 0.5 * (k % 2)) / nb
            x, y = o_.x + R0 * math.cos(a), o_.y + R0 * math.sin(a)
            IGNORER.append(cubes) if cubes not in IGNORER else None
            m, zs = matiere(x, y, o_.z + 300)
            if m.startswith("MI_VN_Herbe") or m == "MI_VN_Jardin":
                neufs[nom].append((x, y, zs - 4, (i * 77) % 360, 1.15))

par = collections.defaultdict(dict)
for (a, c, i), v in actions.items():
    par[(a, c)][i] = v
changes = set()
for (a, nom_c), fait in par.items():
    acteur = acteurs[a]
    c = next(c for c in acteur.get_components_by_class(unreal.InstancedStaticMeshComponent) if c.get_name() == nom_c)
    poses = []
    for i in range(c.get_instance_count()):
        t = c.get_instance_transform(i, True)
        if i in fait:
            f = fait[i]
            if f is None:
                continue
            p, r, s = t.translation, t.rotation.rotator(), t.scale3d
            k = f.get("k", 1.0)
            t = T(V(f.get("x", p.x), f.get("y", p.y), f.get("z", p.z)), R(roll=r.roll, pitch=r.pitch, yaw=f.get("lacet", r.yaw)), V(s.x * k, s.y * k, s.z * k))
        poses.append(t)
    acteur.modify(), c.modify()
    c.clear_instances()
    c.add_instances(poses, False, True)
    changes.add(a)
A_ = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
sds, lib = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem), unreal.SubobjectDataBlueprintFunctionLibrary
deco = acteurs.get("VN_Mob_TG2")
if deco is None:
    deco = A_.spawn_actor_from_class(unreal.Actor, V(0, 0, 0))
    deco.set_actor_label("VN_Mob_TG2")
    deco.tags = list(acteurs["VN_Mob_Banc"].tags)
    deco.set_editor_property("is_spatially_loaded", False)
    acteurs["VN_Mob_TG2"] = deco
deja = {str(e): c for c in deco.get_components_by_class(unreal.InstancedStaticMeshComponent) for e in c.get_editor_property("component_tags")}
for nom, liste in neufs.items():
    c = deja.get(nom)
    if c is None:
        h, r = sds.add_new_subobject(unreal.AddNewSubobjectParams(parent_handle=sds.k2_gather_subobject_data_for_instance(deco)[0],
                                                                  new_class=unreal.HierarchicalInstancedStaticMeshComponent, blueprint_context=None))
        c = lib.get_object(lib.get_data(h))
        c.set_editor_property("component_tags", [nom])
        c.set_static_mesh(unreal.load_asset("/Game/VilleNeuve/Mobilier/SM_OBJ_" + nom))
        c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        c.set_editor_property("cast_shadow", nom != "Fosse_Arbre")
    c.add_instances([T(V(x, y, z), R(roll=0, pitch=0, yaw=l), V(k, k, k)) for x, y, z, l, k in liste], False, True)
    dire(f"ajoutés : {len(liste)} {nom}")
changes.add("VN_Mob_TG2")
if cubes and neufs.get("Fleurs_Rouge"):
    cubes.modify()
    cubes.set_actor_hidden_in_game(True)
    for c in cubes.get_components_by_class(unreal.StaticMeshComponent):
        c.set_visibility(False)
    changes.add(cubes.get_actor_label())
for (raison, g, quoi), n in sorted(bilan.items(), key=lambda x: -x[1]):
    dire(f"{n:4} {g:12} {quoi:6} : {raison}")
for p in sorted({acteurs[a].get_package().get_name() for a in changes}):
    dire("paquet " + p)
if D:
    os.replace(RELEVE, RELEVE.replace("controle", "controle_fait"))
dire(f"CORRECTION FINIE : {len(actions)} objets, {len(changes)} acteurs")
