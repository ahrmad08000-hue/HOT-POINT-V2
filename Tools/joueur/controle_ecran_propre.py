# T86 (20/12) : photos de la regle d'ecran dans le vrai jeu, sans fenetre.
#   .\Tools\joueur\controle.ps1 -Script controle_ecran_propre -Dossier ecran169
#   .\Tools\joueur\controle.ps1 -Script controle_ecran_propre -Dossier ecran219 -Ecran 1720x720
# 1 arrivee (tout s'allume), 2 repos, 3 TAB maintenu, 4 combat (valeurs d'essai : Demo 1), 5 vie basse (Demo 2), 6 retour au repos
import unreal

etat = {"attente": 30.0, "file": [], "erreurs": 0, "n": 0}


def log(t):
    unreal.log_warning("T86 PHOTO : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def photo(monde, nom):
    etat["n"] += 1
    log("CAPTURE %d = %s" % (etat["n"], nom))
    cmd(monde, "shot showui")


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    cmd(monde, "quit")


def programme():
    c = lambda t: (lambda m: cmd(m, t))
    p = lambda t: (lambda m: photo(m, t))
    return [(1.0, p("arrivee")), (14.0, p("repos")),
            (0.3, c("HotPoint.Interface.Consulter 1")), (1.5, p("TAB maintenu")), (0.3, c("HotPoint.Interface.Consulter 0")),
            (2.0, c("HotPoint.Interface.Demo 1")), (1.5, p("combat")), (0.5, c("HotPoint.Interface.Demo 2")), (1.5, p("vie basse")),
            (0.3, c("HotPoint.Interface.Demo 0")), (14.0, p("retour au repos")), (1.5, fin)]


def tic(dt):
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None:
        return
    try:
        etat["attente"] -= dt
        if etat["attente"] > 0:
            return
        if not etat.get("pret"):
            pc = unreal.GameplayStatics.get_player_controller(monde, 0)
            if not pc or not pc.get_controlled_pawn():
                etat["attente"] = 3.0
                return
            etat["pret"] = True
            etat["file"] = programme()
            log("joueur apparu")
        if not etat["file"]:
            return
        _, action = etat["file"].pop(0)
        action(monde)
        etat["attente"] = etat["file"][0][0] if etat["file"] else 0.0
    except Exception as e:
        etat["erreurs"] += 1
        unreal.log_error("T86 PHOTO : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 5:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
