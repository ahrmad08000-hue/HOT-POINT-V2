"""04.5 — les entrées réelles des deux clients, synchronisées sur le départ serveur."""
import os
import re
import unreal as u

ligne = u.SystemLibrary.get_command_line()
role = re.search(r"-TJ1Role=(\w+)", ligne)[1]
dossier = re.search(r"-TJ1Dossier=(\S+)", ligne)[1]
journal = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()),
                       "Claude", "TJ1", dossier, "journal_dedie.log")
etat = {"origine": None, "actions": set(), "temps": 0.0}


def log(message):
    u.log_warning("TJ1 RESEAU " + role + " : " + message)


def une(cle):
    if cle in etat["actions"]:
        return False
    etat["actions"].add(cle)
    return True


def jouer(dt):
    etat["temps"] += dt
    monde = u.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if not monde:
        return

    def cmd(texte):
        u.SystemLibrary.execute_console_command(monde, texte)

    if etat["temps"] > 230:
        log("ABANDON")
        u.unregister_slate_post_tick_callback(etat["h"])
        cmd("quit")
        return
    pc = u.GameplayStatics.get_player_controller(monde, 0)
    joueur = pc.get_controlled_pawn() if pc else None
    gs = u.GameplayStatics.get_game_state(monde)
    if not joueur or not gs:
        return
    if etat["origine"] is None:
        with open(journal, "rb") as f:
            m = re.search(rb"t\+0 a l'heure du serveur ([0-9.]+)", f.read())
        if not m:
            return
        etat["origine"] = float(m[1])
    t = gs.get_server_world_time_seconds() - etat["origine"]
    if t < 2:
        return
    voleur = u.HotPointPriseGilet.camp_de(joueur) == 2
    if t >= 47:
        log("FINI")
        u.unregister_slate_post_tick_callback(etat["h"])
        cmd("quit")
        return
    if t < 7:
        but = (-51670, 34220, 165)
    elif t < 13:
        but = (-51268, 34220, 142) if t < 9.5 else (-51800, 34220, 170)
    elif t < 24:
        but = (-51610, 34690, 138)
    elif t < 36:
        but = (-51530, 34690, 85)
    else:
        but = (-2374, -26794, 142)
    pos = joueur.get_actor_location()
    pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(
        u.Vector(pos.x, pos.y, pos.z + 60), u.Vector(*but)))
    if ((voleur and 4 < t < 6) or (not voleur and 25 < t < 27)) and une("triche"):
        # Appel direct sur le pion possédé, sans invite. Hors portée puis mauvais camp.
        joueur.get_component_by_class(u.HotPointActionMagasin).serveur_agir("CAISSE", True)
    if voleur:
        for seconde, touche in [(4, "One"), (8.5, "E tenir"), (9.4, "E lacher"),
                                (9.6, "W tenir"), (10.95, "W lacher"),
                                (14, "RightMouseButton tenir"), (22, "RightMouseButton lacher"),
                                (26, "E tenir"), (34, "E lacher"), (38, "LeftShift tenir"),
                                (38.5, "E tenir"), (42, "E lacher"), (42.5, "LeftShift lacher")]:
            if t >= seconde and une(("touche", seconde)):
                cmd("HotPoint.JoueurPack.Touche " + touche)
    elif t >= 27 and une("police"):
        cmd("HotPoint.JoueurPack.Touche E tenir")
    elif t >= 34 and une("fin police"):
        cmd("HotPoint.JoueurPack.Touche E lacher")
    if une(("sac", int(t))):
        log("04.5 t=%d %s %s vise=%s arme=%s" % (
            t, "VOLEUR" if voleur else "POLICE", u.HotPointPackJoueur.sac_vu_de(joueur),
            joueur.vise_fps(), joueur.case_fps()))
    for seconde in ([5, 9.5, 11.9, 13.9, 17.5, 21, 29, 33, 40] if voleur else [18.5, 30, 41]):
        if t >= seconde and une(("capture", seconde)):
            log("04.5 photo %.1f" % t)
            cmd("shot showui")


def tic(dt):
    try:
        jouer(dt)
    except Exception as e:
        if une(str(e)):
            u.log_error("04.5 erreur " + repr(e))


etat["h"] = u.register_slate_post_tick_callback(tic)
