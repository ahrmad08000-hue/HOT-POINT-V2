# 01.1 (06/12, session Developpement) : sonde d'un client sur serveur dedie : l'horloge de la partie vue par ce joueur.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule partie -Dossier partie -Retard 100 -Pertes 1
# Toutes les 5 s de l'heure du PC (les deux clients ecrivent donc au meme instant), ecrit le bandeau de la partie de son ecran
# (HotPoint.Interface.Chrono) et l'etat de la partie (HotPoint.Partie.Etat) ; deux captures ; 38 releves (3 min) puis quitte.
# Le bilan compare les deux clients (bilan_partie.py) : ecart de l'heure de partie a la meme heure du PC.
import time
import unreal

etat = {"pret": False, "attente": 30.0, "n": 0, "dernier": -1, "photos": 0, "h": None}
RELEVES = 38      # 3 min 10 s de releves : essai « 3 min sans chute » (chef, 06/12)


def log(t):
    unreal.log_warning("TJ1 PARTIE : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def monde_en_cours():
    return unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    cmd(monde, "quit")


def tic(dt):
    monde = monde_en_cours()
    if monde is None:
        return
    try:
        if not etat["pret"]:
            etat["attente"] -= dt
            pc = unreal.GameplayStatics.get_player_controller(monde, 0)
            if etat["attente"] > 0 or not pc or not pc.get_controlled_pawn():
                return
            etat["pret"] = True
            log("joueur apparu")
        tranche = int(time.time() // 5)
        if tranche == etat["dernier"]:
            return
        etat["dernier"] = tranche
        etat["n"] += 1
        cmd(monde, "HotPoint.Interface.Chrono")
        cmd(monde, "HotPoint.Partie.Etat")
        if etat["n"] in (3, 36):
            etat["photos"] += 1
            log("CAPTURE %d" % etat["photos"])
            cmd(monde, "shot showui")
        if etat["n"] >= RELEVES:
            fin(monde)
    except Exception as e:
        unreal.log_error("TJ1 PARTIE : erreur : %s" % e)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
