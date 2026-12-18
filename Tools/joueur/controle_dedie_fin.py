# 01.9 / 01.10 (18/12) : sonde d'un client sur serveur dedie : bouclage (44:00) et fin de partie (45:00) vus par ce joueur.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule fin -Dossier fin -Retard 100 -Pertes 1 -Port 17777
# Le serveur (deroule 55) : a t+10 le 1er joueur devient policier et la partie passe a 43:55 (bouclage a t+15, fin a t+75).
# Captures toutes les 5 s de +12 a +97 s apres l'apparition (decalees selon le processus), puis quitte a +110 s.
import os
import unreal

etat = {"t": None, "h": None, "fini": False, "photo": 12.0}
DECALAGE = 1.4 if os.getpid() % 2 else 0.0


def log(t):
    unreal.log_warning("TJ1 FIN : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def tic(dt):
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None or etat["fini"]:
        return
    try:
        if etat["t"] is None:
            pc = unreal.GameplayStatics.get_player_controller(monde, 0)
            if not pc or not pc.get_controlled_pawn():
                return
            etat["t"] = 0.0
            log("joueur apparu")
        etat["t"] += dt
        t = etat["t"]
        if etat["photo"] <= 97.0 and t >= etat["photo"] + DECALAGE:
            log("CAPTURE a t+%.0f" % t)
            cmd(monde, "shot showui")
            etat["photo"] += 5.0
        if t >= 110.0:
            etat["fini"] = True
            unreal.unregister_slate_post_tick_callback(etat["h"])
            log("FINI")
            cmd(monde, "quit")
    except Exception as e:
        unreal.log_error("TJ1 FIN : erreur : %s" % e)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
