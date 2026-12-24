# Porte 1 (24/12) : la police peut-elle marcher jusque dans chaque magasin ? Depuis la place du client (devant l'employe) et depuis celle
# de l'employe, chemins de navigation vers la rue (12 directions, 20 a 45 m).
#   .\Tools\joueur\controle.ps1 -Script controle_chemins -Dossier chemins -LimiteMin 4 -LigneEnPlus "-Lobby"
import math

import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
GS = unreal.GameplayStatics
N = unreal.NavigationSystemV1
V = unreal.Vector
etat = {"t": None, "h": None, "i": 0}


def log(t):
    unreal.log_warning("CHEMINS : " + t)


def relier(monde, ou, haut=100.0):
    """(chemins complets, points de rue trouves, ecart du sol des chemins sous ce point en cm)"""
    p = N.project_point_to_navigation(monde, ou, None, None, V(120, 120, haut))
    if p is None:
        return None
    bons = total = 0
    for k in range(12):
        a, d = math.radians(30 * k), 2000 + 500 * (k % 6)
        q = N.project_point_to_navigation(monde, p + V(math.cos(a) * d, math.sin(a) * d, 0), None, None, V(300, 300, 250))
        if q is None:
            continue
        total += 1
        c = N.find_path_to_location_synchronously(monde, q, p)
        bons += bool(c is not None and c.is_valid() and not c.is_partial())
    return bons, total, round(p.z - ou.z)


def dire(monde, genre, nom, ou, haut=100.0):
    r = relier(monde, ou, haut)
    etat.setdefault(genre, []).append(r is not None and r[0] > 0)
    log("%s %s %s : %s" % ("ok  " if r and r[0] else "NON ", genre, nom, "aucun chemin a cet endroit" if r is None else "%d sur %d vers la rue, sol %d cm" % r))


def sortie_a_pied(monde, a):
    """De la place du client au dehors, de case en case (30 cm), avec la capsule du joueur levee de 40 cm (une marche se monte) :
    ou passe la sortie, et ou les chemins s'arretent le long de ce trajet"""
    l = a.get_actor_location()
    d0 = l + a.get_actor_forward_vector() * 150.0
    sol, pas = l.z - 90.0, 30.0
    S = unreal.SystemLibrary
    rien = unreal.DrawDebugTrace.NONE

    def libre(p, q):
        r = S.capsule_trace_single_by_profile(monde, p, q, 32.0, 65.0, "Pawn", False, [a, GS.get_player_pawn(monde, 0)], rien, True)
        h = r.to_tuple() if r else None
        return (not h or not (h[0] or h[1])), h

    def place(k):
        return V(d0.x + k[0] * pas, d0.y + k[1] * pas, sol + 105.0)
    # la premiere place libre devant lui (le comptoir est entre les deux)
    f, dr, base = a.get_actor_forward_vector(), a.get_actor_right_vector(), d0
    for av, co in [(av, co) for av in range(60, 500, 40) for co in (0, 60, -60, 120, -120, 180, -180)]:
        d0 = base + f * av + dr * co
        if all(libre(place((0, 0)), place(v))[0] for v in ((1, 0), (-1, 0), (0, 1), (0, -1))):
            break
    vu, file, bout, bute = {(0, 0): None}, [(0, 0)], None, {}
    while file and len(vu) < 6000:
        k = file.pop(0)
        if math.hypot(*k) * pas > 1300:
            bout = k
            break
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            v = (k[0] + dx, k[1] + dy)
            if v in vu:
                continue
            ok, h = libre(place(k), place(v))
            if ok:
                vu[v] = k
                file.append(v)
            elif h and h[9]:
                n = "%s/%s" % (h[9].get_actor_label() if hasattr(h[9], "get_actor_label") else h[9].get_name(), h[10].get_name() if h[10] else "-")
                bute[n] = bute.get(n, 0) + 1
    if bout is None:
        return "ENFERME (%d cases) contre %s" % (len(vu), sorted(bute.items(), key=lambda x: -x[1])[:6])
    trajet = []
    while bout is not None:
        trajet.append(bout)
        bout = vu[bout]
    trajet.reverse()
    dessin, trou = "", []
    premier = N.project_point_to_navigation(monde, place((0, 0)) - V(0, 0, 85), None, None, V(60, 60, 80))
    for k in trajet:
        p = N.project_point_to_navigation(monde, place(k) - V(0, 0, 85), None, None, V(16, 16, 80))
        relie = False
        if p and premier:
            c = N.find_path_to_location_synchronously(monde, premier, p)
            relie = c is not None and c.is_valid() and not c.is_partial()
        dessin += "o" if relie else ("x" if p else ".")
        if p is None:
            trou.append(k)
    texte = "sort en %d cases  %s" % (len(trajet), dessin)
    if trou:
        q = place(trou[len(trou) // 2])
        texte += "  trou au milieu %d %d" % (q.x, q.y)
        # l'ouverture : l'axe du passage, la hauteur du sol tous les 10 cm, la largeur libre a 3 hauteurs, le linteau
        k0, k1 = trajet[max(0, trajet.index(trou[0]) - 1)], trajet[min(len(trajet) - 1, trajet.index(trou[-1]) + 1)]
        axe = (place(k1) - place(k0)).normal()
        etat.setdefault("trous", {})[int(a.get_name().split("_")[-1])] = (q, axe)
        if abs(axe.x * axe.y) > 0.05:
            texte += " (porte de biais)"
        yaw = math.degrees(math.atan2(axe.y, axe.x))

        def rayon(p1, p2):
            r = S.line_trace_single(monde, p1, p2, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], rien, True)
            h = r.to_tuple() if r else None
            return h[4] if h and h[0] else None
        profil = []
        for m in range(-15, 16):
            pt = q + axe * (m * 10.0)
            h = rayon(V(pt.x, pt.y, sol + 150), V(pt.x, pt.y, sol - 100))
            profil.append("?" if h is None else "%d" % (h.z - sol))
        cote = V(-axe.y, axe.x, 0)
        largeurs = []
        for haut in (15, 30, 60, 120, 190):
            pires = []
            for m in range(-6, 7):
                pt = q + axe * (m * 10.0)
                pt.z = sol + haut
                g, dd = rayon(pt, pt + cote * 300), rayon(pt, pt - cote * 300)
                pires.append((g - pt).length() + (dd - pt).length() if g and dd else 999)
            largeurs.append("%d:%d" % (haut, min(pires)))
        h = rayon(V(q.x, q.y, sol + 120), V(q.x, q.y, sol + 500))
        texte += " | lacet %.0f | sol %s | largeur la plus petite %s | linteau %s" % (yaw, " ".join(profil), " ".join(largeurs), "libre" if h is None else "%d" % (h.z - sol))
    return texte


def controle(monde):
    for n in GS.get_all_actors_of_class(monde, unreal.RecastNavMesh):
        for k in ("agent_radius", "AgentRadius", "agent_height", "runtime_generation", "nav_mesh_resolution_params", "NavMeshResolutionParams"):
            try:
                log("MAILLAGE %s = %s" % (k, n.get_editor_property(k)))
            except Exception:
                pass
    for i, a in enumerate(GS.get_all_actors_of_class(monde, unreal.HotPointEmploye)):
        if i >= 5:
            log("A PIED %s : %s" % (a.get_name(), sortie_a_pied(monde, a)))
    for a in GS.get_all_actors_of_class(monde, unreal.HotPointEmploye):
        l = a.get_actor_location()
        nom = "%s %d %d" % (a.get_name(), l.x / 100, l.y / 100)
        dire(monde, "CLIENT", nom, l + a.get_actor_forward_vector() * 220.0 - V(0, 0, 90))
        dire(monde, "EMPLOYE", nom, l - V(0, 0, 90))
    for classe in ("HotPointObjectif", "HotPointPointDepart"):
        for a in GS.get_all_actors_of_class(monde, getattr(unreal, classe)) if hasattr(unreal, classe) else []:
            l = a.get_actor_location()
            dire(monde, classe, "%s %d %d" % (a.get_name(), l.x / 100, l.y / 100), l, 200.0)
    joueur = GS.get_player_pawn(monde, 0).get_actor_location()
    dire(monde, "JOUEUR EN RUE", "temoin", joueur - V(0, 0, 90))
    for g in ("CLIENT", "EMPLOYE", "HotPointObjectif", "JOUEUR EN RUE"):
        log("TOTAL %s : %d relies sur %d" % (g, sum(etat.get(g, [])), len(etat.get(g, []))))


def c(texte):
    return lambda m: unreal.SystemLibrary.execute_console_command(m, texte)


def devant(k, dehors):
    """Photo depuis la rue (ou depuis le magasin) vers la coupure du magasin k"""
    def f(monde):
        a = GS.get_all_actors_of_class(monde, unreal.HotPointEmploye)[k]
        l = a.get_actor_location()
        q, axe = etat["trous"][k]
        pion, pc = GS.get_player_pawn(monde, 0), GS.get_player_controller(monde, 0)
        ou = V(q.x, q.y, l.z + 20) + axe * (450.0 if dehors else -180.0)
        pion.set_actor_location(ou, False, True)
        pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(ou, V(q.x, q.y, l.z + 30) - axe * (0.0 if dehors else -400.0)))
    return f


def photo(m):
    log("CAPTURE")
    unreal.SystemLibrary.execute_console_command(m, "shot showui")


def pousser(m):
    unreal.SystemLibrary.execute_console_command(m, "HotPoint.JoueurPack.Touche W tenir")


def ou_est(k):
    def f(m):
        unreal.SystemLibrary.execute_console_command(m, "HotPoint.JoueurPack.Touche W lacher")
        q, axe = etat["trous"][k]
        d = GS.get_player_pawn(m, 0).get_actor_location() - q
        log("MARCHE %d : apres 3 s vers la rue, %.1f m au-dela de la facade" % (k, d.dot(axe) / 100))
    return f


PLAN = [(6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Demander pret 1")), (22.0, controle), (0.5, lambda m: None)]
for _k in (7, 13, 19, 22):
    PLAN += [(0.5, devant(_k, True)), (2.5, photo), (0.7, devant(_k, False)), (1.5, photo), (0.5, pousser), (3.0, ou_est(_k))]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None or GS.get_player_pawn(monde, 0) is None:
        return
    if etat["t"] is None:
        etat["t"] = 0.0
        return
    etat["t"] += dt
    while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
        attente, action = PLAN[etat["i"]]
        etat["t"] -= attente
        etat["i"] += 1
        try:
            action(monde)
        except Exception as e:
            log("RATE %s" % e)
    if etat["i"] >= len(PLAN):
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
