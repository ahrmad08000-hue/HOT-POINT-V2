"""Les chemins de la police IA dans la ville (T37, 24/12) : un volume et une carte de navigation calculée d'avance, enregistrée avec la carte.

Sans elle, aucun policier IA, SWAT ou garde ne peut marcher en ville (1 053 apparitions sur 1 053 « hors du maillage » avant le 24/12).
À refaire après chaque changement de sol, d'immeuble ou de mobilier solide. Éditeur ouvert sur L_VilleNeuve, par le MCP :
    poser()          # 1er appel : le volume ; le moteur crée la carte des chemins juste après
    calculer()       # 2e appel (à part : au premier, la carte n'est pas encore inscrite et la commande du moteur ne fait rien) ; attendre
                     # aussi la fin du chargement de la ville (sinon « build is locked (flags: 0x20) » au journal) ; bloque l'éditeur
    verifier(); enregistrer()
Chaque appel du MCP recharge ce fichier : exec(open(r"D:/Hot Point/HotPoint/Tools/ville_neuve/navigation.py", encoding="utf-8").read(), globals())
"""
import time

import unreal

VOLUME = "VN_Navigation"
FINE, CASE_FINE, DALLE = "VN_Nav_Fine_", 9.5, 988.0
# le sol de l'île (VN_Sol_*) [cm] : x -970..370 m, y -770..1050 m, z -60..90 m ; la mer et les montagnes n'y sont pas
MIN, MAX = (-98000.0, -78000.0, -6500.0), (38000.0, 106000.0, 9000.0)
RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())


def _ponts():
    """Milieu de chaque pont [cm] et demi-longueur vers ses deux bouts, d'après le plan des rues (plus 20 m de part et d'autre)"""
    import math
    import sys
    if RACINE + "Tools/ville_neuve" not in sys.path:
        sys.path.insert(0, RACINE + "Tools/ville_neuve")
    import plan
    ville, sortie = plan.Plan(), []
    ville.analyser()
    for _, a, b, _l in ville.ponts:
        l = math.dist(a[:2], b[:2]) or 1.0
        k = 50.0 * (l + 40.0) / l
        sortie.append(((a[0] + b[0]) * 50, (a[1] + b[1]) * 50, (b[0] - a[0]) * k, (b[1] - a[1]) * k))
    return sortie


_A = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def _monde():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def _tous(classe):
    return [a for a in _A.get_all_level_actors() if isinstance(a, classe)]


def note(t):
    unreal.log_warning("NAVIGATION : " + t)


def poser():
    v = next((a for a in _tous(unreal.NavMeshBoundsVolume) if a.get_actor_label() == VOLUME), None)
    centre = unreal.Vector(*[(a + b) / 2 for a, b in zip(MIN, MAX)])
    if v is None:
        v = _A.spawn_actor_from_class(unreal.NavMeshBoundsVolume, centre)
        v.set_actor_label(VOLUME)
    v.set_actor_location(centre, False, False)
    v.set_actor_scale3d(unreal.Vector(1, 1, 1))
    e = v.get_actor_bounds(False)[1]
    v.set_actor_scale3d(unreal.Vector(*[(b - a) / 2 / max(1.0, t) for a, b, t in zip(MIN, MAX, (e.x, e.y, e.z))]))
    v.set_editor_property("is_spatially_loaded", False)
    o, e = v.get_actor_bounds(False)
    note("volume o=%s e=%s" % (o, e))
    affiner()


def affiner():
    """25/12 : autour de chaque lieu où l'on entre, une carte deux fois plus fine. Une porte de 1,30 m moins l'épaisseur d'un homme laisse
    60 cm : avec des cases de 19 cm, 12 portes sur 34 disparaissaient selon l'orientation du mur. NavMeshResolution, NavModifierVolume.h:42 ;
    taille des cases fines : Config/DefaultEngine.ini, [/Script/NavigationSystem.RecastNavMesh]."""
    import csv
    import math
    import unreal as u
    for c in [u.get_default_object(u.RecastNavMesh)] + _cartes():
        r = c.get_editor_property("nav_mesh_resolution_params")
        fine = r[2]
        fine.set_editor_property("cell_size", CASE_FINE)
        r[2] = fine
        c.set_editor_property("nav_mesh_resolution_params", r)
        c.set_editor_property("tile_size_uu", DALLE)         # multiple des deux tailles de case, sinon les dalles ne se raccordent pas
    with open(RACINE + "Data/VilleNeuve/Batiments_VilleNeuve.csv", newline="", encoding="utf-8-sig") as f:
        lots = {FINE + r["lieu"]: r for r in csv.DictReader(f) if r["lieu"]}
    deja = {a.get_actor_label(): a for a in _tous(unreal.NavModifierVolume) if a.get_actor_label().startswith(FINE)}
    for nom in set(deja) - set(lots):
        _A.destroy_actor(deja[nom])
    paquets = []
    for nom, r in lots.items():
        ou = unreal.Vector(float(r["x_m"]) * 100, float(r["y_m"]) * 100, float(r["z_m"]) * 100 + 200)
        a = deja.get(nom) or _A.spawn_actor_from_class(unreal.NavModifierVolume, ou)
        a.set_actor_label(nom)
        a.set_folder_path("VN_Navigation_Portes")
        a.set_actor_location(ou, False, False)
        a.set_actor_rotation(unreal.Rotator(), False)
        a.set_actor_scale3d(unreal.Vector(1, 1, 1))
        e = a.get_actor_bounds(False)[1]
        ny, nx = math.sin(math.radians(float(r["lacet_deg"]))), math.cos(math.radians(float(r["lacet_deg"])))
        L, P = float(r["longueur_m"]) * 50 + 250, float(r["profondeur_m"]) * 50 + 250
        a.set_actor_scale3d(unreal.Vector((abs(nx) * P + abs(ny) * L) / e.x, (abs(ny) * P + abs(nx) * L) / e.y, 400 / e.z))
        a.set_editor_property("area_class", None)
        a.set_editor_property("nav_mesh_resolution", unreal.NavigationDataResolution.HIGH)
        a.set_editor_property("is_spatially_loaded", False)
        paquets.append(a.get_package())
    assert unreal.EditorLoadingAndSavingUtils.save_packages(paquets, False)
    note("%d zones fines" % len(paquets))


def _cartes():
    return [a for a in unreal.GameplayStatics.get_all_actors_of_class(_monde(), unreal.RecastNavMesh)]


def deverrouiller():
    """Si le calcul répond « build is locked (flags: 0x20) » : le moteur attend la fin d'une compilation de ressource pour lever ce verrou
    (UpdateDelayedUnlockeRegistration, NavigationSystem.cpp) et peut l'attendre pour rien. Une matière temporaire, jamais enregistrée, le réveille ;
    attendre ensuite une dizaine de secondes avant calculer()."""
    unreal.MaterialEditingLibrary.recompile_material(unreal.new_object(unreal.Material))


def calculer():
    """Une seule carte, non découpée (is_world_partitioned faux : ses cases s'enregistrent avec elle, RecastNavMesh.h:949) et toujours chargée"""
    for n in _cartes():
        n.set_editor_property("is_spatially_loaded", False)
        note("carte %s, découpée %s, génération %s" % (n.get_name(), n.get_editor_property("is_world_partitioned"), n.get_editor_property("runtime_generation")))
    t = time.time()
    unreal.SystemLibrary.execute_console_command(_monde(), "RebuildNavigation")
    note("calcul en %.0f s" % (time.time() - t))


def _sol(w, x, y):
    """Le sol de l'île sous ce point (acteurs VN_Sol_*), sans s'arrêter aux toits ni aux arbres"""
    for t in unreal.SystemLibrary.line_trace_multi(w, unreal.Vector(x, y, MAX[2]), unreal.Vector(x, y, MIN[2]), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,
                                                   True, [], unreal.DrawDebugTrace.NONE, True) or []:
        h = t.to_tuple()
        if h[9] and h[9].get_actor_label().startswith("VN_Sol_"):
            return h[4]
    return None


def verifier():
    """Chaque départ de voleur et de policier doit être sur les chemins, et relié au premier"""
    w = _monde()
    N = unreal.NavigationSystemV1
    departs = [a for a in _A.get_all_level_actors() if a.get_class().get_name().startswith(("PlayerStart", "HotPointPointDepart", "HotPointArmoirePolice"))]
    points = []
    for a in departs:
        p = N.project_point_to_navigation(w, a.get_actor_location(), None, None, unreal.Vector(300, 300, 300))
        points.append((a.get_actor_label(), p))
        if p is None:
            note("HORS DES CHEMINS : %s %s" % (a.get_actor_label(), a.get_actor_location()))
    bons = [(n, p) for n, p in points if p is not None]
    relies = 0
    for n, p in bons[1:]:
        c = N.find_path_to_location_synchronously(w, bons[0][1], p)
        ok = c is not None and c.is_valid() and not c.is_partial()
        relies += ok
        if not ok:
            note("PAS RELIÉ à %s : %s" % (bons[0][0], n))
    note("%d departs, %d sur les chemins, %d reliés à %s" % (len(points), len(bons), relies, bons[0][0] if bons else "-"))
    # toute la ville, un point tous les 40 m au niveau du sol, relié de proche en proche (un long trajet dépasse max_search_nodes : ce n'est pas une coupure)
    pas, grille = 4000, {}
    for i, x in enumerate(range(int(MIN[0]), int(MAX[0]), pas)):
        for j, y in enumerate(range(int(MIN[1]), int(MAX[1]), pas)):
            sol = _sol(w, x, y)
            p = N.project_point_to_navigation(w, sol, None, None, unreal.Vector(1200, 1200, 150)) if sol else None
            if p is not None:
                grille[(i, j)] = p
    chef = {k: k for k in grille}

    def racine(k):
        while chef[k] != k:
            k = chef[k]
        return k
    for (i, j), p in grille.items():
        for v in ((i + 1, j), (i, j + 1), (i + 1, j + 1), (i + 1, j - 1)):
            if v in grille and racine(v) != racine((i, j)):
                c = N.find_path_to_location_synchronously(w, p, grille[v])
                if c is not None and c.is_valid() and not c.is_partial():
                    chef[racine(v)] = racine((i, j))
    # les rives ne se touchent que par les ponts (chacun des ponts du plan relié à la grille de part et d'autre)
    for x, y, dx, dy in _ponts():
        bouts = [N.project_point_to_navigation(w, unreal.Vector(x + s * dx, y + s * dy, 10), None, None, unreal.Vector(300, 300, 300)) for s in (-1, 1)]
        if None in bouts:
            note("PONT COUPÉ en %d %d" % (x, y))
            continue
        c = N.find_path_to_location_synchronously(w, *bouts)
        if c is None or not c.is_valid() or c.is_partial():
            note("PONT COUPÉ en %d %d" % (x, y))
            continue
        proches = []
        for b in bouts:
            for k in sorted(grille, key=lambda k: (grille[k] - b).length())[:6]:
                c = N.find_path_to_location_synchronously(w, b, grille[k])
                if c is not None and c.is_valid() and not c.is_partial():
                    proches.append(k)
                    break
        if len(proches) == 2:
            chef[racine(proches[0])] = racine(proches[1])
    tas = {}
    for k in grille:
        tas.setdefault(racine(k), []).append(k)
    tas = sorted(tas.values(), key=len, reverse=True)
    note("grille : %d points au sol sur les chemins ; morceaux %s" % (len(grille), [len(t) for t in tas[:12]]))
    for t in tas[1:8]:
        note("morceau à part de %d points, vers %s" % (len(t), grille[t[0]]))
    note("VERIFIE")


def enregistrer():
    ok = [unreal.EditorLoadingAndSavingUtils.save_packages([a.get_package()], False) for a in _tous(unreal.NavMeshBoundsVolume) + _cartes()]
    note("enregistré %s" % ok)
