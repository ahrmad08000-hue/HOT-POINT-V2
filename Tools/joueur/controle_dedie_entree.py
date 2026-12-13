# 07.24 (2e partie, 07/12, session Developpement) : sonde d'un client sur serveur dedie : l'ecran d'entree en partie.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule entree -Dossier entree -Retard 100 -Pertes 1
# Le chargement lui-meme est mesure par le jeu (lignes « ENTREE : » du journal). Sans fenetre, l'ecran du chargement ne se
# photographie pas : 20 s apres l'apparition (le serveur a fait du 2e joueur un policier a t+5), la sonde remontre le MEME ecran
# (HotPoint.Entree.Montrer 12), avec le camp recu du serveur, et le photographie deux fois (l'astuce change a 8 s), puis quitte.
import unreal

etat = {"t": None, "photos": 0, "h": None, "montre": False, "fini": False}


def log(t):
    unreal.log_warning("TJ1 ENTREE : " + t)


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
        if t >= 20.0 and not etat["montre"]:
            etat["montre"] = True
            cmd(monde, "HotPoint.Entree.Montrer 12")
        if (t >= 21.5 and etat["photos"] == 0) or (t >= 30.0 and etat["photos"] == 1):
            etat["photos"] += 1
            log("CAPTURE %d" % etat["photos"])
            cmd(monde, "shot showui")
        if t >= 34.0:
            etat["fini"] = True
            unreal.unregister_slate_post_tick_callback(etat["h"])
            log("FINI")
            cmd(monde, "quit")
    except Exception as e:
        unreal.log_error("TJ1 ENTREE : erreur : %s" % e)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
