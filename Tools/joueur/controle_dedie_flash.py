# 07.6 / 07.7 (10/12, session Developpement) : sonde d'un client sur serveur dedie : la balance et le flash info vus par ce joueur.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule flash -Dossier flash -Retard 100 -Pertes 1 -Port 17777
# Le serveur (deroule 53) compte 1200 $ extraits et met la partie a 19:54 a t+20 : « SWAT en ville » tombe 6 s apres, chez tous.
# Le journal du client ecrit chaque flash affiche (FLASH ECRAN, code du jeu) ; ici : captures toutes les 3 s de +15 a +45 s apres
# l'apparition (decalees selon le processus : les deux clients ecrivent dans le meme dossier), puis quitte a +60 s.
import os
import unreal

etat = {"t": None, "h": None, "fini": False, "photo": 15.0}
DECALAGE = 1.4 if os.getpid() % 2 else 0.0


def log(t):
    unreal.log_warning("TJ1 FLASH : " + t)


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
        if etat["photo"] <= 45.0 and t >= etat["photo"] + DECALAGE:
            log("CAPTURE a t+%.0f" % t)
            cmd(monde, "shot showui")
            etat["photo"] += 3.0
        if t >= 60.0:
            etat["fini"] = True
            unreal.unregister_slate_post_tick_callback(etat["h"])
            log("FINI")
            cmd(monde, "quit")
    except Exception as e:
        unreal.log_error("TJ1 FLASH : erreur : %s" % e)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
