# TG1F (26/12) : le grand coup de la cathedrale joue du debut a la fin dans la vraie ville, avec les vraies touches (E tenue, Avancer
# tenue) : coffret, secretaire du sacristain, couloir des faisceaux, code, attente, porte ronde, reliquaires, troncs, calices.
#   .\Tools\joueur\controle.ps1 -Script controle_coup -Dossier coup -LimiteMin 9 -LigneEnPlus "-Lobby"
import math

import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
GS, S, V, M = unreal.GameplayStatics, unreal.SystemLibrary, unreal.Vector, unreal.MathLibrary
CENTRE = V(17500, -57500, 2630)
A = math.radians(121.5)
etat = {"attente": 0.0, "h": None, "g": None}


def log(t):
    unreal.log_warning("COUP : " + t)


def monde():
    return unreal.find_object(None, VILLE)


def pion():
    return GS.get_player_pawn(monde(), 0)


def c(texte):
    S.execute_console_command(monde(), texte)


def lieu(x, y, z):
    """Repere de la cathedrale (m) -> monde (cm)"""
    return V(17500 + (math.cos(A) * x - math.sin(A) * y) * 100, -57500 + (math.sin(A) * x + math.cos(A) * y) * 100, 2630 + z * 100)


def local(p):
    d = (p - CENTRE) / 100
    return "%.1f ; %.1f ; %.1f" % (math.cos(A) * d.x + math.sin(A) * d.y, -math.sin(A) * d.x + math.cos(A) * d.y, d.z)


def ici(classe):
    return [a for a in GS.get_all_actors_of_class(monde(), getattr(unreal, classe)) if (a.get_actor_location() - CENTRE).length() < 9000]


def invite():
    k = pion().get_component_by_class(unreal.HotPointMains)
    return str(k.get_editor_property("invite")).replace("\n", " / ") if k else "?"


def regarder(p):
    GS.get_player_controller(monde(), 0).set_control_rotation(M.find_look_at_rotation(pion().get_actor_location() + V(0, 0, 64), p))


def photo(nom):
    log("CAPTURE " + nom)
    c("shot showui")


def ANGLES(a):
    """L'avant de la chose d'abord (le cote de la piece), puis le tour"""
    f = a.get_actor_forward_vector()
    d = int(math.degrees(math.atan2(f.y, f.x)))
    return [d + e for e in (0, 25, -25, 50, -50, 90, -90, 130, -130, 180)]


def devant(a):
    """Debout devant cette chose, la ou un corps tient et la voit ; faux si aucune place"""
    centre, taille = a.get_actor_bounds(True)
    if taille.length() < 1:
        centre, taille = a.get_actor_bounds(False)
    for loin in (75, 100, 130):
        for angle in ANGLES(a):
            d = M.get_forward_vector(unreal.Rotator(0, 0, angle))
            r = max(taille.x, taille.y) + loin
            haut = V(centre.x + d.x * r, centre.y + d.y * r, centre.z + 60)
            sol = S.line_trace_single(monde(), haut, haut - V(0, 0, 400), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [pion(), a], unreal.DrawDebugTrace.NONE, True)
            t = sol.to_tuple() if sol is not None else None
            if not t or not t[0]:
                continue
            ou = V(haut.x, haut.y, t[4].z + 100)
            if pion().set_actor_location(ou, False, True) is False:
                continue
            vue = ou + V(0, 0, 64)
            choc = S.line_trace_single(monde(), vue, centre, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [pion(), a], unreal.DrawDebugTrace.NONE, True)
            if choc is not None and choc.to_tuple()[0]:
                continue
            regarder(centre)
            return centre
    return None


def tenir(a, nom, maxi):
    """E tenue devant la chose tant que son invite est la"""
    centre = devant(a)
    if centre is None:
        log("NON %s : aucune place devant (%s)" % (nom, local(a.get_actor_location())))
        return
    yield 0.5
    regarder(centre)
    yield 0.5
    avant = invite()
    log("%s a %s : %s" % (nom, local(pion().get_actor_location()), avant))
    if not avant or avant == "None":
        log("NON %s : pas d'invite" % nom)
        photo(nom)
        return
    c("HotPoint.JoueurPack.Touche E tenir")
    t = 0.0
    while t < maxi:
        yield 0.5
        t += 0.5
        if t == 1.0:
            photo(nom)
        if t > 1.5 and invite() in ("", "None"):
            break
    c("HotPoint.JoueurPack.Touche E lacher")
    yield 0.4
    log("%s apres %.1f s : %s" % (nom, t, invite() or "(plus rien)"))


def de_dos(rang):
    """Le vigile de nuit vient de tourner le dos au couloir : on attend ce moment (14 s au plus)"""
    v = min(ici("HotPointEmploye"), key=lambda a: (a.get_actor_location() - lieu(-8, 0, 1)).length())
    vers = M.get_forward_vector(unreal.Rotator(0, 0, 121.5 + 180))
    t, avant = 0.0, None
    while t < 30.0:
        dos = v.get_actor_forward_vector().dot(vers) < -0.2
        if dos and avant is False:
            break
        avant = dos
        yield 0.1
        t += 0.1
    log("vigile de dos apres %.1f s d'attente (%s)" % (t, rang))


def avancer(depuis, vers, duree, nom):
    pion().set_actor_location(depuis + V(0, 0, 100), False, True)
    regarder(vers + V(0, 0, 165))
    yield 0.4
    c("HotPoint.JoueurPack.Touche W tenir")
    yield duree
    c("HotPoint.JoueurPack.Touche W lacher")
    log("%s : arrive a %s" % (nom, local(pion().get_actor_location())))


def coup():
    yield 6.0
    c("HotPoint.Lobby.ArmesOuvertes 0")
    yield 0.3
    c("HotPoint.Lobby.Demander camp 1")
    yield 1.5
    c("HotPoint.Lobby.Demander pret 1")
    yield 28.0
    c("HotPoint.Heure 2")
    pion().set_actor_location(lieu(40, 0, 6.5), False, True)
    yield 6.0
    points, objets, portes = ici("HotPointPointBanque"), ici("HotPointObjectif"), ici("HotPointPorteCoffres")
    log("%d points, %d objectifs, %d porte" % (len(points), len(objets), len(portes)))
    # du dehors, colle au mur, on ne doit rien pouvoir faire : le secretaire et les calices sont juste derriere (26/12)
    for x in (-24.6, -22.9, -22.4, -21.9, -21.4):
        pion().set_actor_location(lieu(x, 21.5, 6.45), False, True)
        for but in sorted(points, key=lambda a: a.get_actor_location().z)[-1:] + sorted(objets, key=lambda a: (a.get_actor_location() - lieu(-24.6, 13.4, 5.9)).length())[:1]:
            regarder(but.get_actor_location())
            yield 0.35
            log("%s DEHORS x %.1f (%s) : %s" % ("ok " if invite() in ("", "None") else "NON", x, local(pion().get_actor_location()), invite()))
    photo("dehors")
    yield from tenir(min(objets, key=lambda a: (a.get_actor_location() - lieu(-24.6, 13.4, 5.9)).length()), "CALICES", 16.0)
    if "-Verif" in S.get_command_line():
        # a travers chaque vitrail de la sacristie : le regard s'arrete au verre
        for x in (-21.0, -24.2, -27.4):
            h = S.line_trace_single(monde(), lieu(x, 23, 7.4), lieu(x, 18.5, 7.4), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [pion()], unreal.DrawDebugTrace.NONE, True)
            log("%s VITRAIL x %.1f" % ("ok " if h is not None and h.to_tuple()[0] else "NON", x))
        pion().set_actor_location(lieu(60, 0, 6), False, True)
        c("HotPoint.Heure 13")
        yield 2.0
        c("HotPoint.JoueurPack.Touche M")
        yield 1.2
        photo("carte")
        yield 0.6
        return
    # le coffret d'abord : sans lui, cameras et faisceaux
    points.sort(key=lambda a: a.get_actor_location().z)
    for p in points:
        yield from tenir(p, "POINT %s" % local(p.get_actor_location()), 17.0)
    pion().set_actor_location(lieu(-22, -5.5, 1.1), False, True)      # la salle des gardes, hors de sa vue
    yield from de_dos("couloir")
    yield from avancer(lieu(-17.5, 0, 0.1), lieu(-30, 0, 0), 3.2, "couloir des faisceaux")
    porte = portes[0]
    f = porte.get_actor_forward_vector()
    q = porte.get_actor_location()
    pion().set_actor_location(V(q.x, q.y, q.z + 100) + f * 130, False, True)
    regarder(q + V(0, 0, 120))
    yield 0.8
    log("PORTE a %s : %s" % (local(pion().get_actor_location()), invite()))
    photo("porte")
    c("HotPoint.JoueurPack.Touche E tenir")
    yield 4.0
    c("HotPoint.JoueurPack.Touche E lacher")
    yield 0.5
    log("PORTE code entre : %s" % invite())
    pion().set_actor_location(lieu(-22, -5.5, 1.1), False, True)      # caches pendant l'attente
    t = 0.0
    while t < 94.0:
        yield 2.0
        t += 2.0
        if t % 20 == 0:
            log("PORTE %.0f s : %s" % (t, invite()))
    yield from de_dos("salle du tresor")
    photo("porte ouverte")
    yield from avancer(V(q.x, q.y, q.z) + f * 170, V(q.x, q.y, q.z) - f * 500, 1.6, "porte franchie")
    yield 0.3
    for i, o in enumerate(sorted(objets, key=lambda a: a.get_actor_location().z)):
        if "-Court" in S.get_command_line() and i not in (0, 3, 7, 8):      # deux reliquaires, un tronc, les calices
            continue
        yield from tenir(o, "BUTIN %d (%s)" % (i + 1, local(o.get_actor_location())), 20.0)
    photo("fin")
    yield from avancer(lieu(20, 0, 5.5), lieu(60, 0, 5), 5.0, "sortie par le grand portail")


def tic(dt):
    if monde() is None or pion() is None:
        return
    if etat["g"] is None:
        etat["g"] = coup()
        return
    etat["attente"] -= min(dt, 0.2)
    if etat["attente"] > 0:
        return
    try:
        etat["attente"] = next(etat["g"])
        return
    except StopIteration:
        log("FINI")
    except Exception as e:
        log("RATE %s" % e)
    unreal.unregister_slate_post_tick_callback(etat["h"])
    c("quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
