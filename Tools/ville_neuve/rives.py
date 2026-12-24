"""24/12 (suite de T10 : « vues sur le fleuve ») : la végétation et les bancs des pelouses nues le long de l'eau.

Calcul en Python pur, d'après le relevé de la carte cuite (Saved/Claude/TM6/obj.json et sol.json, releve_voirie.py) :
  python -I -B Tools/ville_neuve/rives.py            écrit Saved/Claude/TM6/rives.json
Pose dans l'éditeur ouvert, par le MCP : import rives ; rives.appliquer() : UN acteur, VN_Rives (le refaire le remplace ; le
supprimer rend la carte d'avant).

Règle de composition : par tronçon continu de barrière au bord de l'eau, côté pelouse seulement, un motif de 24 m : un massif fleuri
et trois arbustes groupés contre la barrière, un banc tourné vers l'eau une fois sur deux, un petit arbre en retrait. Le reste reste
ouvert : on doit voir l'eau, tirer et courir (moitié du bord libre). Rien à moins de 3 m d'un objet existant, ni hors de l'herbe.
"""
import collections
import json
import math
import os
import random

ICI = os.path.dirname(os.path.abspath(__file__))
DOSSIER = os.path.join(os.path.dirname(os.path.dirname(ICI)), "Saved", "Claude", "TM6")
ACTEUR = "VN_Rives"
MOTIF_CM = 2400.0
MAILLAGES = {
    "massif": "/Game/VilleNeuve/Facades/Pieces/SM_FAC_Massif_Hortensias", "obstacle": "/Engine/BasicShapes/Cube",
    "arbuste": None, "arbuste_v2": None, "banc": None, "arbre": None,        # pris sur les acteurs de la carte (MODELES)
}
MODELES = {"arbuste": "VN_Arbre_Arbuste", "arbuste_v2": "VN_Arbre_Arbuste_v2", "banc": "VN_Mob_Banc",
           "arbre": "VN_Arbre_Platane_pack_v3"}
FIN_CM = {"massif": 12000, "arbuste": 12000, "arbuste_v2": 12000, "banc": 12000}


class Sol:
    """Matière et hauteur du sol cuit en un point (cm), par une grille de 10 m."""

    def __init__(self, sections):
        self.g = collections.defaultdict(list)
        for nom, secs in sections.items():
            if not nom.startswith("SM_VN_Sol"):
                continue
            for mat, v, t in secs:
                for i in range(0, len(t), 3):
                    p = [v[k] for k in t[i:i + 3]]
                    a = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1])
                    if abs(a) < 1:
                        continue
                    for x in range(int(min(q[0] for q in p) // 1000), int(max(q[0] for q in p) // 1000) + 1):
                        for y in range(int(min(q[1] for q in p) // 1000), int(max(q[1] for q in p) // 1000) + 1):
                            self.g[x, y].append((mat, p, a))

    def en(self, x, y):
        haut = None
        for mat, p, a in self.g.get((int(x // 1000), int(y // 1000)), ()):
            w0 = ((p[1][0] - x) * (p[2][1] - y) - (p[2][0] - x) * (p[1][1] - y)) / a
            w1 = ((p[2][0] - x) * (p[0][1] - y) - (p[0][0] - x) * (p[2][1] - y)) / a
            if min(w0, w1, 1 - w0 - w1) >= -1e-6:
                z = w0 * p[0][2] + w1 * p[1][2] + (1 - w0 - w1) * p[2][2]
                if haut is None or z > haut[1]:
                    haut = (mat, z)
        return haut


def troncons(barrieres, sol):
    """Suites de barrières bout à bout, eau d'un côté et herbe de l'autre : [[(x, y, z, (ux, uy), (nx, ny) vers l'herbe)]]."""
    bords = []
    for x, y, z, lacet, ex, *_ in barrieres:
        l = math.radians(lacet)
        ux, uy = math.cos(l), math.sin(l)
        mx, my = x + ux * 100 * ex, y + uy * 100 * ex
        cotes = [(s, sol.en(mx - uy * 200 * s, my + ux * 200 * s)) for s in (1, -1)]
        herbe = [s for s, q in cotes if q and q[0] == "MI_VN_Herbe" and abs(q[1] - z) < 60]
        eau = [s for s, q in cotes if q and q[1] < z - 200]
        if len(herbe) == 1 and eau == [-herbe[0]]:
            s = herbe[0]
            bords.append((mx, my, z, (ux, uy), (-uy * s, ux * s)))
    libres, suites = set(range(len(bords))), []
    cases = collections.defaultdict(list)
    for i, b in enumerate(bords):
        cases[int(b[0] // 300), int(b[1] // 300)].append(i)

    def voisin(i, sens):
        b = bords[i]
        for a in range(-1, 2):
            for c in range(-1, 2):
                for j in cases.get((int(b[0] // 300) + a, int(b[1] // 300) + c), ()):
                    if j in libres and math.hypot(bords[j][0] - b[0], bords[j][1] - b[1]) < 260:
                        d = (bords[j][0] - b[0]) * -b[4][1] + (bords[j][1] - b[1]) * b[4][0]
                        if d * sens > 100:
                            return j
        return None
    while libres:
        i = min(libres)
        libres.discard(i)
        suite = [i]
        for sens in (1, -1):
            while True:
                j = voisin(suite[-1] if sens > 0 else suite[0], sens)
                if j is None:
                    break
                libres.discard(j)
                suite.append(j) if sens > 0 else suite.insert(0, j)
        suites.append([bords[k] for k in suite])
    return suites


def calculer(obj, sections, graine=2412):
    sol, rng = Sol(sections), random.Random(graine)
    pris = collections.defaultdict(list)

    def noter(x, y, r):
        pris[int(x // 1000), int(y // 1000)].append((x, y, r))
    for nom, groupes in obj.items():
        if nom in ("VN_Mob_Barriere_pack",) or not nom.startswith(("VN_Arbre_", "VN_Mob_")) or "Herbe_rue" in nom:
            continue
        for _, _, _, _, poses in groupes:
            for p in poses:
                noter(p[0], p[1], 300)

    def libre(x, y, r):
        return not any(math.hypot(x - a, y - b) < max(r, k) for i in range(-1, 2) for j in range(-1, 2)
                       for a, b, k in pris.get((int(x // 1000) + i, int(y // 1000) + j), ()))

    def herbe(x, y, r):
        z = [sol.en(x + r * math.cos(k * math.pi / 3), y + r * math.sin(k * math.pi / 3)) for k in range(6)] + [sol.en(x, y)]
        return z[-1][1] if all(q and q[0] == "MI_VN_Herbe" for q in z) and max(q[1] for q in z) - min(q[1] for q in z) < 40 else None

    poses = collections.defaultdict(list)
    suites = troncons(obj["VN_Mob_Barriere_pack"][0][4], sol)
    for suite in suites:
        longueur = len(suite) * 200.0
        if longueur < 1200:
            continue
        for m in range(int(longueur // MOTIF_CM) or 1):
            def pose(genre, le_long, recul, lacet, ech, rayon, ecart):
                i = int((m * MOTIF_CM + le_long) // 200)
                if i >= len(suite):
                    return
                bx, by, _, _, n = suite[i]
                x, y = bx + n[0] * recul, by + n[1] * recul
                z = herbe(x, y, rayon)
                if z is None or not libre(x, y, ecart):
                    return
                poses[genre].append([round(v, 1) for v in (x, y, z, math.degrees(math.atan2(n[1], n[0])) + lacet)] + [round(ech, 2)] * 3)
                nouveaux.append((x, y, rayon))
            nouveaux = []
            d = rng.uniform(0, 400)
            # le massif : 2 m le long de son axe x, le long de la barrière ; ses fleurs vers la pelouse
            pose("massif", d + 200, 80, -90, rng.uniform(1.0, 1.25), 90, 100)
            for k, g in enumerate(("arbuste", "arbuste_v2", "arbuste")):
                pose(g, d + 460 + 170 * k, 100 + rng.uniform(0, 60), rng.uniform(0, 360), rng.uniform(0.85, 1.25), 70, 100)
            if m % 2 == 0:
                pose("banc", d + 1300, 200, LACET_BANC, 1.0, 110, 200)
            pose("arbre", d + 1800 + rng.uniform(-200, 200), rng.uniform(420, 620), rng.uniform(0, 360), rng.uniform(0.9, 1.15), 150, 450)
            for x, y, r in nouveaux:
                noter(x, y, r)
    # les modèles de la carte sont sans collision (des boîtes invisibles la portent) : une boîte par tronc et par banc
    poses["obstacle"] = [[x, y, z + 150, l, 0.35, 0.35, 3.0] for x, y, z, l, *_ in poses["arbre"]] \
        + [[x, y, z + 40, l, 0.7, 1.75, 0.8] for x, y, z, l, *_ in poses["banc"]]
    return poses, suites


LACET_BANC = 0.0            # l'avant du banc est le -x du maillage (photo 57 du 24/12) : vers l'eau


def appliquer():
    import unreal as u
    with open(os.path.join(DOSSIER, "rives.json")) as f:
        poses = json.load(f)
    ges = u.get_editor_subsystem(u.EditorActorSubsystem)
    acteurs = {a.get_actor_label(): a for a in ges.get_all_level_actors()}
    sds, lib = u.get_engine_subsystem(u.SubobjectDataSubsystem), u.SubobjectDataBlueprintFunctionLibrary
    a = acteurs.get(ACTEUR)
    if a is None:
        a = ges.spawn_actor_from_class(u.Actor, u.Vector(0, 0, 0))
        a.set_actor_label(ACTEUR)
        a.tags = list(acteurs[MODELES["banc"]].tags)
        a.set_editor_property("is_spatially_loaded", False)
    a.modify()
    deja = {str(t): c for c in a.get_components_by_class(u.InstancedStaticMeshComponent) for t in c.get_editor_property("component_tags")}
    bilan = {}
    for genre, liste in poses.items():
        c = deja.get(genre)
        if c is None:
            racine = sds.k2_gather_subobject_data_for_instance(a)[0]
            h, raison = sds.add_new_subobject(u.AddNewSubobjectParams(
                parent_handle=racine, new_class=u.HierarchicalInstancedStaticMeshComponent, blueprint_context=None))
            assert lib.is_handle_valid(h), raison
            c = lib.get_object(lib.get_data(h))
            c.set_editor_property("component_tags", [genre])
        if genre in MODELES:                                # mêmes maillage, matières, collision et distances que sur la carte
            (m,) = acteurs[MODELES[genre]].get_components_by_class(u.InstancedStaticMeshComponent)
            c.set_static_mesh(m.static_mesh)
            for i, mat in enumerate(m.get_materials()):
                c.set_material(i, mat)
            c.set_collision_profile_name(m.get_collision_profile_name())
            c.set_collision_enabled(m.get_collision_enabled())
            c.set_editor_property("cast_shadow", m.get_editor_property("cast_shadow"))
            fin = m.get_editor_property("instance_end_cull_distance")
            c.set_editor_property("instance_end_cull_distance", fin or FIN_CM.get(genre, 0))
        else:
            c.set_static_mesh(u.load_asset(MAILLAGES[genre]))
            if genre == "obstacle":
                c.set_collision_profile_name("BlockAll")
                c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS)
                c.set_editor_property("hidden_in_game", True)
                c.set_editor_property("visible", False)
            else:
                c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
                c.set_editor_property("num_custom_data_floats", 8)       # M_FAC_Stylise : couleurs, salissure, hasard
            c.set_editor_property("cast_shadow", False)
            c.set_editor_property("instance_end_cull_distance", FIN_CM.get(genre, 0))
        c.clear_instances()
        c.add_instances([u.Transform(u.Vector(*p[:3]), u.Rotator(roll=0, pitch=0, yaw=p[3]), u.Vector(*p[4:])) for p in liste], False, True)
        assert c.get_instance_count() == len(liste), genre
        if genre == "massif":
            for i in range(len(liste)):
                for k, v in enumerate((0.78, 0.64, 0.39, 0.04, 0.14, 0.26, 0.0, (i * 0.37) % 1.0)):
                    c.set_custom_data_value(i, k, v, False)
        bilan[genre] = len(liste)
    assert u.EditorLoadingAndSavingUtils.save_packages([a.get_package()], True), "enregistrement incomplet"
    bilan["fichier"] = a.get_package().get_name()
    return bilan


if __name__ == "__main__":
    obj = json.load(open(os.path.join(DOSSIER, "obj.json")))
    poses, suites = calculer(obj, json.load(open(os.path.join(DOSSIER, "sol.json"))))
    with open(os.path.join(DOSSIER, "rives.json"), "w") as f:
        json.dump(poses, f)
    print(len(suites), "tronçons,", sum(len(s) for s in suites) * 2, "m de berge ;", {k: len(v) for k, v in poses.items()})
    print("tronçons (m) :", sorted((len(s) * 2 for s in suites), reverse=True)[:25])
    for nom, x, y in (("vue 48", -88000, -6000), ("vue 42", -39000, 11000)):
        print(nom, min(math.hypot(p[0] - x, p[1] - y) for l in poses.values() for p in l) / 100, "m de la plante la plus proche")
