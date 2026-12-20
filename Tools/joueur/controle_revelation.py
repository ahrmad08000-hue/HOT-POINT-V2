# T91 (20/12) : photos de la revelation par le niveau dans le vrai jeu, sans fenetre.
#   .\Tools\joueur\controle.ps1 -Script controle_revelation -Dossier revelation
# 1 repere au niveau 1 (sans la cause), 2 TAB au niveau 1, 3 repere au niveau 3 (avec la cause), 4 TAB au niveau 3, 5 chargement du debutant
import unreal

etat = {"attente": 30.0, "file": [], "erreurs": 0, "n": 0}


def log(t):
    unreal.log_warning("T91 PHOTO : " + t)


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
    f = []
    for n, source in ((1, "ALARME_LIEU"), (3, "PIEGE_LIEU")):
        f += [(1.0, c("HotPoint.Revelation.Niveau %d" % n)), (4.0, c("HotPoint.Piste.Signaler %s" % source)), (0.8, p("repere, niveau %d" % n)),
              (0.3, c("HotPoint.Interface.Consulter 1")), (1.2, p("TAB, niveau %d" % n)), (0.3, c("HotPoint.Interface.Consulter 0"))]
    return f + [(0.5, c("HotPoint.Entree.Montrer 8")), (3.0, p("chargement du debutant")), (1.5, fin)]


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
        unreal.log_error("T91 PHOTO : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 5:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
