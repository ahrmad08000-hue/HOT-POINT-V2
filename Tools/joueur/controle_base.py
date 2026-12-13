# TJ1 (14/11) : controle du vrai lanceur Tools\Jouer.bat, lance SANS FENETRE par Saved/Claude/TJ1/photos_jouer.ps1.
# Ce script tourne DANS le jeu (py ...) : il attend que la ville soit chargee, ecrit au journal les classes du joueur, prend une
# capture a pied, pose le joueur a la portiere de la voiture la plus proche, capture, monte (la demande que fait la touche E,
# ServeurDebutInteraction), capture au volant, puis ferme le jeu. Lignes du journal : « TJ1 PHOTOS ».
import math

import unreal

DOSSIER = "D:/Hot Point/HotPoint/Saved/Claude/TJ1/photos"
etat = {"pas": "attendre", "attente": 30.0, "erreurs": 0, "voiture": None}


def log(t):
    unreal.log_warning("TJ1 PHOTOS : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def photo(monde, nom):
    cmd(monde, 'HighResShot 1600x900 filename="%s/%s.png"' % (DOSSIER, nom))


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    cmd(monde, "quit")


def tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None:
        etat["attente"] = 2.0
        return
    try:
        pas(monde)
    except Exception as e:
        unreal.log_error("TJ1 PHOTOS : erreur a l'etape %s : %s" % (etat["pas"], e))
        etat["erreurs"] += 1
        etat["attente"] = 2.0
        if etat["erreurs"] > 3:
            fin(monde)


def suite(nom, attente):
    etat["pas"], etat["attente"] = nom, attente


def pas(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    pion = pc.get_controlled_pawn() if pc else None
    e = etat["pas"]
    if e == "attendre":
        if pion is None:
            etat["attente"] = 2.0
            return
        ps = pc.get_editor_property("player_state")
        mode = unreal.GameplayStatics.get_game_mode(monde)
        log("mode de jeu = %s ; pion = %s ; controleur = %s ; etat de joueur = %s" % (
            mode.get_class().get_name(), pion.get_class().get_name(), pc.get_class().get_name(), ps.get_class().get_name() if ps else "aucun"))
        for nom, c in (("pion", pion.get_class()), ("controleur", pc.get_class()), ("etat de joueur", ps.get_class() if ps else None)):
            du_pack = False
            for chemin in ("/Script/NarrativeArsenal.NarrativeCharacter", "/Script/NarrativeArsenal.NarrativePlayerController", "/Script/NarrativeArsenal.NarrativePlayerState"):
                mere = unreal.load_class(None, chemin)
                du_pack = du_pack or bool(c and mere and unreal.MathLibrary.class_is_child_of(c, mere))
            log("%s : herite d une classe de Narrative = %s" % (nom, du_pack))
        p = pion.get_actor_location()
        log("joueur a pied en (%.0f ; %.0f ; %.0f) cm" % (p.x, p.y, p.z))
        cmd(monde, "shot showui")
        suite("photo_pied", 2.0)
    elif e == "photo_pied":
        photo(monde, "01_a_pied")
        suite("voiture", 3.0)
    elif e == "voiture":
        classe = unreal.load_class(None, "/Script/HotPoint.HotPointVoiture")
        voitures = unreal.GameplayStatics.get_all_actors_of_class(monde, classe)
        ici = pion.get_actor_location()
        libres = sorted(voitures, key=lambda v: (v.get_actor_location() - ici).length())
        log("%d voitures dans la ville" % len(voitures))
        if not libres:
            fin(monde)
            return
        v = libres[0]
        etat["voiture"] = v
        pv = v.get_actor_location()
        d = v.get_actor_right_vector()
        log("voiture la plus proche : %s (%s) a %.0f m" % (v.get_name(), v.get_class().get_name(), (pv - ici).length() / 100.0))
        # a 2,6 m sur le cote gauche (portiere du conducteur), un peu au-dessus du sol, tourne vers la voiture
        place = unreal.Vector(pv.x - d.x * 260.0, pv.y - d.y * 260.0, pv.z + 110.0)
        pion.set_actor_location(place, False, True)
        lacet = math.degrees(math.atan2(pv.y - place.y, pv.x - place.x))
        pc.set_control_rotation(unreal.Rotator(roll=0, pitch=-12.0, yaw=lacet))
        suite("photo_portiere", 4.0)
    elif e == "photo_portiere":
        cmd(monde, "shot showui")
        suite("photo_portiere2", 2.0)
    elif e == "photo_portiere2":
        photo(monde, "02_a_la_portiere")
        suite("monter", 2.0)
    elif e == "monter":
        v = etat["voiture"]
        pion.call_method("ServeurDebutInteraction", (v, False, unreal.GameplayStatics.get_time_seconds(monde)))
        log("demande de la touche E envoyee sur %s" % v.get_name())
        suite("au_volant", 9.0)
    elif e == "au_volant":
        log("apres E : pion du joueur = %s (%s)" % (pion.get_name() if pion else "aucun", pion.get_class().get_name() if pion else "-"))
        cmd(monde, "shot showui")
        suite("photo_volant", 2.0)
    elif e == "photo_volant":
        photo(monde, "03_apres_E")
        suite("fin", 3.0)
    else:
        fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
