"""Parcours instrumenté de Ville-Neuve. Les déplacements de préparation sont signalés.
Le test ne donne ni butin ni équipement. Il interagit par les touches du joueur.
Option -PC30Court pour rapprocher les jalons. Sinon l'horloge de partie est intacte.
Utiliser le lanceur isolé essai_pc30.ps1. Les captures ne mesurent pas la fluidité.
"""
import math
import traceback
import unreal as u

GS, V, M, S = u.GameplayStatics, u.Vector, u.MathLibrary, u.SystemLibrary
carte = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
court = "-PC30Court" in S.get_command_line()
centre = V(-53790, -9670, 0)
etat = dict(delai=0., parcours=None, temps=0., n=0)
angle = math.radians(92)


def monde():
    return u.find_object(None, carte)


def pc():
    return GS.get_player_controller(monde(), 0)


def joueur():
    return pc().get_controlled_pawn()


def log(texte):
    u.log_warning("PC30 %.1f " % etat["temps"] + texte)


def cmd(texte):
    S.execute_console_command(monde(), texte)


def photo(nom):
    etat["n"] += 1
    log("PHOTO %02d %s" % (etat["n"], nom))
    cmd("HotPoint.Partie.Etat")
    cmd("shot showui")


def lieu(x, y, z=1.2):
    return centre + V(100*(math.cos(angle)*x-math.sin(angle)*y),
                      100*(math.sin(angle)*x+math.cos(angle)*y), 100*z)


def viser(point):
    pc().set_control_rotation(M.find_look_at_rotation(joueur().get_actor_location() + V(0,0,64), point))


def placer(point, cible):
    log("PLACEMENT " + str(point))
    joueur().set_actor_location(point, False, True)
    viser(cible)


def invite():
    mains = joueur().get_component_by_class(u.HotPointMains)
    return str(mains.get_editor_property("invite")).replace("\n"," / ") if mains else ""


def action(nom, secondes):
    log(nom + " avant " + invite())
    photo(nom)
    yield .3
    cmd("HotPoint.JoueurPack.Touche E tenir")
    yield secondes
    cmd("HotPoint.JoueurPack.Touche E lacher")
    yield .55
    log(nom + " apres " + invite())
    photo(nom + " resultat")
    yield .5


def pres(classe, cible):
    objets = GS.get_all_actors_of_class(monde(), getattr(u, classe))
    a = min(objets, key=lambda a: (a.get_actor_location()-cible).length())
    distance = (a.get_actor_location()-cible).length()
    log("%s cible a %.0f cm du plan" % (classe, distance))
    if distance > 300:
        raise RuntimeError("position hors banque " + classe)
    return a


def utiliser(classe, nom, cible, motif, duree):
    a = pres(classe, cible)
    pos = a.get_actor_location()
    direction = a.get_actor_forward_vector()
    for d in (0, 30, -30, 75, -75, 180):
        avant = M.get_forward_vector(u.Rotator(roll=0, pitch=0, yaw=math.degrees(math.atan2(direction.y, direction.x))+d))
        point = V(pos.x,pos.y,120) + avant * 108
        regard = V(pos.x,pos.y, max(65.,pos.z))
        placer(point, regard)
        yield .4
        viser(regard)
        yield .4
        texte = invite().lower()
        if motif in texte:
            yield from action(nom,duree)
            return True
        log(nom+" invite inattendue "+texte)
    photo(nom+" inaccessible")
    return False


def trajet():
    log("DEBUT " + ("accelere par sauts" if court else "temps reel"))
    yield 3
    photo("titre")
    yield .4
    cmd("HotPoint.Lanceur.Touche")
    yield 1.5
    cmd("HotPoint.Lanceur.Touche entree")
    yield 5
    cmd("HotPoint.Lobby.ArmesOuvertes 0")
    cmd("HotPoint.Lobby.Onglet 0")
    yield 1
    cmd("HotPoint.Lobby.Demander camp 1")
    yield 1.5
    photo("salon")
    yield .4
    cmd("HotPoint.Lobby.Demander pret 1")
    yield 10
    photo("depart")
    yield 19
    photo("reperage")
    yield 1
    if court:
        cmd("HotPoint.Partie.AllerA 07:57")
        yield 4
    else:
        yield 474
    cmd("HotPoint.Heure 2")
    placer(lieu(25,0),lieu(0,0))
    yield 5
    photo("banque de nuit")
    yield .5
    cameras = yield from utiliser("HotPointPointBanque","cameras",lieu(-18,9.5), "couper",6.6)
    tiroir = yield from utiliser("HotPointPointBanque","tiroir",lieu(-4.62,15.51),"crocheter",12.6)
    porte = pres("HotPointPorteCoffres",lieu(-8.36,0))
    q = porte.get_actor_location()
    f = porte.get_actor_forward_vector()
    placer(q + V(0,0,105)+f*135, q+V(0,0,125))
    yield 1
    code = "entrer le code" in invite().lower()
    yield from action("porte",3.7)
    log("BANQUE cameras=%s tiroir=%s code=%s" % (cameras,tiroir,code))
    if code:
        # Le battant balaie près de 3 m côté couloir pendant 4 s.
        yield 80
        log("DECOMPTE "+invite())
        photo("decompte")
        cmd("HotPoint.JoueurPack.Touche S tenir")
        yield .87
        cmd("HotPoint.JoueurPack.Touche S lacher")
        yield .6
        viser(q+V(0,0,120))
        yield 14
        log("RECUL %.1f cm" % (joueur().get_actor_location()-q).dot(f))
        photo("porte apres delai")
        yield .5
        cmd("HotPoint.JoueurPack.Touche W tenir")
        yield 1.95
        cmd("HotPoint.JoueurPack.Touche W lacher")
        yield .6
        distance = (joueur().get_actor_location()-q).dot(f)
        log("PASSAGE distance signee %.1f cm" % distance)
        photo("passage")
        yield .5
        if distance < 0:
            yield from utiliser("HotPointObjectif","coffre",lieu(-9.96,-4.04), "e ",17)
    if court:
        for heure,nom in (("19:58","bonus"),("24:28","passeur"),("26:58","derniere chance"),("28:58","navette"),("29:57","bilan")):
            cmd("HotPoint.Partie.AllerA "+heure)
            yield 4.5
            photo(nom)
            yield .7
        cmd("HotPoint.Partie.AllerA 30:56")
        yield 17
        photo("reprise")
        yield 1
        cmd("HotPoint.Lobby.Demander pret 1")
        yield 30
        photo("deuxieme manche")
    else:
        while etat["temps"] < 1910:
            yield 30
            photo("suivi")
    yield 2
    log("FIN PARCOURS")


def tick(dt):
    if not monde() or not pc():
        return
    etat["temps"] += dt
    etat["delai"] -= dt
    if etat["delai"] > 0:
        return
    try:
        if etat["parcours"] is None:
            etat["parcours"] = trajet()
        etat["delai"] = next(etat["parcours"])
        return
    except StopIteration:
        pass
    except Exception:
        log("ERREUR "+traceback.format_exc())
    u.unregister_slate_post_tick_callback(etat["h"])
    cmd("quit")


etat["h"] = u.register_slate_post_tick_callback(tick)
