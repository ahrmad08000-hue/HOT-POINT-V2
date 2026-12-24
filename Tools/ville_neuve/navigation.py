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
# le sol de l'île (VN_Sol_*) [cm] : x -970..370 m, y -770..1050 m, z -60..90 m ; la mer et les montagnes n'y sont pas
MIN, MAX = (-98000.0, -78000.0, -6500.0), (38000.0, 106000.0, 9000.0)
# milieu de chaque pont [cm] et demi-longueur vers ses deux bouts (plan.py, Plan.analyser().ponts, relevé du 24/12)
PONTS = ((-65370, 1858, -555, 9100), (-31000, -9805, 0, 4400), (-31000, 18455, 0, 5300), (-12500, -13400, 0, 4800),
         (-12500, 22400, 0, 4800), (6000, -7372, 0, 4800), (6000, 13973, 0, 3400), (23080, 7643, 500, 7900))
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
    # les rives ne se touchent que par les ponts (PONTS : milieux des 8 ponts du plan, chacun relié à la grille de part et d'autre)
    for x, y, dx, dy in PONTS:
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
