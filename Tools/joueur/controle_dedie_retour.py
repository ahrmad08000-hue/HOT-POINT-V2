# 05.7 bis / 07.20 bis / 01.4 bis (09/12, session Developpement) : sonde d'un client sur serveur dedie : le retour en jeu du voleur.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule retour -Dossier retour -Retard 100 -Pertes 1
# Le serveur (deroule 52) remplit la reserve du 1er joueur a t+5 et l'abat a t+49 (agonie 6 s) : l'ecran de retour s'ouvre ~t+55.
# Toutes les 4 s, de t+20 a t+100, ce client DEMANDE au serveur le choix « gilet + munitions + pansement » (HotPoint.Salon.Retour) :
# hors de l'ecran, le serveur doit refuser ; pendant l'ecran (1er joueur seulement), il doit retenir, puis donner a la reapparition.
# 01.4 bis : « Valider » envoye a t+50 (refuse) et t+68 (accepte pour le 1er joueur).
# Captures pendant l'ecran (decalees selon le processus, les deux clients ecrivent dans le meme dossier). Quitte a t+110.
import os
import unreal

etat = {"t": None, "h": None, "fini": False, "dem": 0.0, "photos": [58.0, 64.0, 70.0], "valide": []}
DECALAGE = 0.8 if os.getpid() % 2 else 0.0


def log(t):
    unreal.log_warning("TJ1 RETOUR : " + t)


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
        if 20.0 <= t <= 100.0 and t - etat["dem"] >= 4.0:
            etat["dem"] = t
            log("demande a t+%.0f" % t)
            cmd(monde, "HotPoint.Salon.Retour GILET_CIVIL_1 MUN_LEGER_V SOIN_PANSEMENT")
        # 01.4 bis : « Valider » a t+50 (hors ecran : refuse) puis a t+68 (ecran ouvert ~t+55, valide des +10 s : accepte, retour avant les 20 s)
        for v in (50.0, 68.0):
            if v not in etat["valide"] and t >= v:
                etat["valide"].append(v)
                log("VALIDER a t+%.0f" % t)
                cmd(monde, "HotPoint.Partie.ValiderRetour")
        if etat["photos"] and t >= etat["photos"][0] + DECALAGE:
            etat["photos"].pop(0)
            log("CAPTURE a t+%.0f" % t)
            cmd(monde, "shot showui")
        if t >= 110.0:
            etat["fini"] = True
            unreal.unregister_slate_post_tick_callback(etat["h"])
            log("FINI")
            cmd(monde, "quit")
    except Exception as e:
        unreal.log_error("TJ1 RETOUR : erreur : %s" % e)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
