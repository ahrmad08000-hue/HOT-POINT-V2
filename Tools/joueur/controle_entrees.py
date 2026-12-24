# Porte 1 (24/12) : peut-on ENTRER a pied, depuis la rue, jusqu'a chaque employe et chaque objectif de vol ? (murs a une seule face : on peut
# en sortir sans pouvoir y entrer, donc chaque pas est essaye dans le sens de l'entree). Puis marche vraie contre quelques facades.
#   .\Tools\joueur\controle.ps1 -Script controle_entrees -Dossier entrees -LimiteMin 5 -LigneEnPlus "-Lobby"
import math

import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
GS, S, V = unreal.GameplayStatics, unreal.SystemLibrary, unreal.Vector
RIEN = unreal.DrawDebugTrace.NONE
PAS, LOIN = 35.0, 2600.0
etat = {"t": None, "h": None, "i": 0, "bilan": {}}


def log(t):
    unreal.log_warning("ENTREES : " + t)


def bloque(monde, p, q, sauf):
    r = S.capsule_trace_single_by_profile(monde, p, q, 30.0, 62.0, "Pawn", False, sauf, RIEN, True)
    h = r.to_tuple() if r else None
    return bool(h and (h[0] or h[1]))


def sol(monde, p, sauf):
    r = S.line_trace_single_by_profile(monde, p + V(0, 0, 60), p - V(0, 0, 330), "Pawn", False, sauf, RIEN, True)
    h = r.to_tuple() if r else None
    return h[4].z if h and h[0] else None


def entrer(monde, but, sauf):
    """Du but vers la rue, chaque pas essaye a l'envers (de la case de dehors vers celle de dedans). Vrai si l'on arrive a LOIN du but."""
    z0 = sol(monde, but, sauf)
    if z0 is None:
        return None, 0
    departs = [(i, j) for i in range(-5, 6) for j in range(-5, 6) if math.hypot(i, j) * PAS <= 190]
    ou = lambda k, z: V(but.x + k[0] * PAS, but.y + k[1] * PAS, z + 40.0 + 62.0)      # noqa: E731
    vu, file = {}, []
    for k in departs:
        p = ou(k, z0)
        if not bloque(monde, p + V(0, 0, 1), p, sauf):
            vu[k] = z0
            file.append(k)
    n = 0
    # le plus loin d'abord : on sort vite s'il y a une sortie
    while file and n < 9000:
        file.sort(key=lambda k: -math.hypot(*k)) if n % 60 == 0 else None
        k = file.pop(0)
        n += 1
        if math.hypot(*k) * PAS > LOIN:
            return True, n
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            v = (k[0] + dx, k[1] + dy)
            if v in vu:
                continue
            z = sol(monde, ou(v, vu[k]) - V(0, 0, 62), sauf)
            if z is None or abs(z - vu[k]) > 45:
                continue
            haut = max(z, vu[k])
            if not bloque(monde, ou(v, haut), ou(k, haut), sauf):
                vu[v] = z
                file.append(v)
    return False, n


def controle(genre, classe):
    def f(monde):
        joueur = GS.get_player_pawn(monde, 0)
        pas_a_eviter = [joueur] + list(GS.get_all_actors_of_class(monde, unreal.HotPointEmploye)) + list(GS.get_all_actors_of_class(monde, unreal.HotPointVoiture)) \
            + list(GS.get_all_actors_of_class(monde, unreal.HotPointObjectif))
        bons = tous = 0
        lieux = {}
        for a in GS.get_all_actors_of_class(monde, getattr(unreal, classe)):
            l = a.get_actor_location()
            cle = (round(l.x / 1200), round(l.y / 1200))
            ok, n = entrer(monde, l, pas_a_eviter)
            tous += 1
            bons += ok is True
            log("%s %s %s %d %d %.1f (%s cases)" % ("ok " if ok else "NON", genre, a.get_name(), l.x / 100, l.y / 100, l.z / 100, n))
        log("TOTAL %s : on entre a pied chez %d sur %d" % (genre, bons, tous))
    return f


def c(texte):
    return lambda m: S.execute_console_command(m, texte)


def face(k):
    """Dehors, a 7 m devant l'employe k, face a lui"""
    def f(monde):
        a = [x for x in GS.get_all_actors_of_class(monde, unreal.HotPointEmploye)][k]
        l, d = a.get_actor_location(), a.get_actor_forward_vector()
        pion = GS.get_player_pawn(monde, 0)
        for r in range(1500, 500, -100):
            ou = l + d * r + V(0, 0, 30)
            if not bloque(monde, ou + V(0, 0, 2), ou, [pion]):
                break
        pion.set_actor_location(ou, False, True)
        GS.get_player_controller(monde, 0).set_control_rotation(unreal.MathLibrary.find_look_at_rotation(ou, l))
        etat["face"] = a
    return f


def loin(monde):
    c("HotPoint.JoueurPack.Touche W lacher")(monde)
    log("MARCHE REELLE vers %s : reste a %.1f m" % (etat["face"].get_name(), (GS.get_player_pawn(monde, 0).get_actor_location() - etat["face"].get_actor_location()).length() / 100))
    log("CAPTURE")
    S.execute_console_command(monde, "shot showui")


PLAN = [(6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Demander pret 1")), (22.0, controle("EMPLOYE", "HotPointEmploye")),
        (0.2, controle("OBJECTIF", "HotPointObjectif"))]
for _k in (7, 11, 17, 19):
    PLAN += [(0.5, face(_k)), (1.0, c("HotPoint.JoueurPack.Touche W tenir")), (4.5, loin), (0.7, lambda m: None)]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None or GS.get_player_pawn(monde, 0) is None:
        return
    if etat["t"] is None:
        etat["t"] = 0.0
        return
    etat["t"] += min(dt, 0.2)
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
        S.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
