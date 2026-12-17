# 03.4 / 03.5 (17/12) : sonde d'un client sur serveur dedie : ecrans du policier et du voleur recherche.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule ecrans -Dossier ecrans -Retard 100 -Pertes 1 -Port 17777
# Le serveur (deroule 54) : a t+5 le 1er joueur devient policier ; a t+10 le 2e est recherche, arme, a moitie oublie, repere par un
# policier IA a 6 m sur sa droite, et l'alarme d'un lieu part a sa place (en grand chez le policier).
# Captures toutes les 2 s de +11 a +23 s apres l'apparition (decalees selon le processus), puis quitte a +30 s.
import os
import unreal

etat = {"t": None, "h": None, "fini": False, "photo": 11.0}
DECALAGE = 1.4 if os.getpid() % 2 else 0.0


def log(t):
    unreal.log_warning("TJ1 ECRANS : " + t)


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
        if etat["photo"] <= 23.0 and t >= etat["photo"] + DECALAGE:
            log("CAPTURE a t+%.0f" % t)
            cmd(monde, "shot showui")
            etat["photo"] += 2.0
        if t >= 30.0:
            etat["fini"] = True
            unreal.unregister_slate_post_tick_callback(etat["h"])
            log("FINI")
            cmd(monde, "quit")
    except Exception as e:
        unreal.log_error("TJ1 ECRANS : erreur : %s" % e)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
