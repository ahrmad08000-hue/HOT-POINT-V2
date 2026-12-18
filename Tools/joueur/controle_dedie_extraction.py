# T01 (18/12) : sonde d'un client sur serveur dedie : le depart d'extraction de 10:00 (points ouverts, barre de 30 s, pause, depot) vu par ce joueur.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule fin -Dossier fin -Retard 100 -Pertes 1 -Port 17777
# Le serveur (deroule 55) : a t+10 le 1er joueur devient policier et la partie passe a 43:55 (bouclage a t+15, fin a t+75).
# Captures toutes les 5 s de +12 a +97 s apres l'apparition (decalees selon le processus), puis quitte a +110 s.
import os
import unreal

etat = {"t": None, "h": None, "fini": False, "photo": 2.0}  # T01 etape 4 : des t+2, l'ecran de depart (mise en place)
DECALAGE = 1.4 if os.getpid() % 2 else 0.0


def log(t):
    unreal.log_warning("TJ1 EXTRACTION : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def tic(dt):
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None or etat["fini"]:
        return
    try:
        # T01 etape 4 (01.16) : apres la fermeture, le serveur recharge la carte : un nouveau monde ; on attend d'y reapparaitre,
        # puis deux photos (l'ecran de depart de la nouvelle partie) et on quitte
        # un nouveau monde se reconnait a son horloge, repartie de zero (le chemin de la carte est le meme)
        heure = unreal.GameplayStatics.get_time_seconds(monde)
        if etat.get("heure") is not None and heure + 5.0 < etat["heure"] and etat["t"] is not None and not etat.get("nouvelle"):
            etat["nouvelle"] = True
            etat["t2"] = None
            log("NOUVELLE CARTE chargee")
        etat["heure"] = heure
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        if etat.get("nouvelle"):
            if etat.get("t2") is None:
                if not pc or not pc.get_controlled_pawn():
                    return
                etat["t2"] = 0.0
                log("joueur reapparu dans la nouvelle partie")
            etat["t2"] += dt
            for marque in (3.0, 9.0):
                if etat["t2"] >= marque and marque not in etat.setdefault("faites", []):
                    etat["faites"].append(marque)
                    log("CAPTURE NOUVELLE PARTIE a +%.0f" % etat["t2"])
                    cmd(monde, "shot showui")
            if etat["t2"] >= 12.0:
                fin(monde)
            return
        if etat["t"] is None:
            if not pc or not pc.get_controlled_pawn():
                return
            etat["t"] = 0.0
            log("joueur apparu")
        etat["t"] += dt
        t = etat["t"]
        if etat["photo"] <= 150.0 and t >= etat["photo"] + DECALAGE:
            log("CAPTURE a t+%.0f" % t)
            cmd(monde, "shot showui")
            etat["photo"] += 4.0
        if t >= 260.0:
            log("ABANDON : pas de nouvelle partie")
            fin(monde)
    except Exception as e:
        unreal.log_error("TJ1 EXTRACTION : erreur : %s" % e)


def fin(monde):
    etat["fini"] = True
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
