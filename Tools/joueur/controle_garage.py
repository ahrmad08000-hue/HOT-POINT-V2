"""Contrôle du départ sur le lanceur du pack. Exécuter avec controle.ps1 -Script controle_garage -Dossier garage.
Vérifie la vue de départ, un appui trop bref, l'ouverture avec les clés et l'absence de chaleur.
"""
import unreal as u

etat = {"t": 0.0, "etape": 0, "ok": True}


def verifier(test, message):
    if test:
        u.log("GARAGE TEST OK " + message)
    else:
        etat["ok"] = False
        u.log_error("GARAGE TEST ECHEC " + message)


def tic(dt):
    w = u.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if not w:
        return
    pc = u.GameplayStatics.get_player_controller(w, 0)
    if not pc or not pc.get_controlled_pawn():
        return

    def cmd(commande):
        u.SystemLibrary.execute_console_command(w, commande, pc)

    etat["t"] += dt
    t = etat["t"]
    i = etat["etape"]
    try:
        if i == 0 and t > 8:
            cmd("HotPoint.MenusPack.Memoriser")
            cmd("shot showui")
            etat["p"] = pc.get_controlled_pawn()
        elif i == 1 and t > 10:
            p = etat["p"]
            ici = p.get_actor_location()
            voitures = u.GameplayStatics.get_all_actors_of_class(w, u.HotPointVoiture)
            libres = [v for v in voitures if not v.get_editor_property("garee") and not v.get_controller()]
            v = min(libres, key=lambda a: (a.get_actor_location() - ici).length())
            d = (v.get_actor_location() - ici).length()
            verifier(550 < d < 1050, "distance %.2f m" % (d / 100))
            etat["v"] = v
            p.set_actor_location(v.get_actor_location() - v.get_actor_right_vector() * 200 + u.Vector(0, 0, 65), False, True)
            pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(p.get_actor_location(), v.get_actor_location()))
        elif i == 2 and t > 12:
            invite = u.HotPointPackJoueur.invite_voiture_de(etat["p"])
            verifier("verrouiller" in invite.lower(), "invite " + invite)
            cmd("shot showui")
            cmd("HotPoint.JoueurPack.Touche E tenir")
        elif i == 3 and t > 12.15:
            cmd("HotPoint.JoueurPack.Touche E lacher")
        elif i == 4 and t > 13:
            verifier(pc.get_controlled_pawn() == etat["p"], "appui trop bref")
            cmd("HotPoint.JoueurPack.Touche E tenir")
        elif i == 5 and t > 13.9:
            cmd("HotPoint.JoueurPack.Touche E lacher")
        elif i == 6 and t > 15:
            verifier(pc.get_controlled_pawn() == etat["v"], "au volant de sa voiture")
            cmd("HotPoint.JoueurPack.Chaleur garage")
            cmd("shot showui")
        elif i == 7 and t > 16:
            cmd("HotPoint.JoueurPack.Touche E")
        elif i == 8 and t > 18:
            verifier(pc.get_controlled_pawn() == etat["p"], "descente")
            u.log("GARAGE TEST FIN " + str(etat["ok"]))
            cmd("HotPoint.MenusPack.Remettre")
            cmd("quit")
            u.unregister_slate_post_tick_callback(etat["h"])
        else:
            return
        etat["etape"] += 1
    except Exception as erreur:
        verifier(False, str(erreur))
        u.unregister_slate_post_tick_callback(etat["h"])
        cmd("HotPoint.MenusPack.Remettre")
        cmd("quit")


etat["h"] = u.register_slate_post_tick_callback(tic)
