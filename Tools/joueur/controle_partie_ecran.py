# 01.1 (06/12, session Developpement) : le bandeau de la partie en jeu seul (la partie demarre seule sur la ville) ; sauts d'horloge.
#   .\Tools\joueur\controle.ps1 -Script controle_partie_ecran -Dossier partie_ecran
import unreal

etat = {"attente": 40.0, "file": [], "erreurs": 0, "n": 0}


def log(t):
    unreal.log_warning("TJ1 PARTIE ECRAN : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def monde_en_cours():
    return unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")


def photo(monde, nom):
    etat["n"] += 1
    log("CAPTURE %d = %s" % (etat["n"], nom))
    cmd(monde, "shot showui")


def programme():
    f = [(2.0, lambda m: cmd(m, "HotPoint.Interface.Chrono")), (0.5, lambda m: photo(m, "partie au depart (demarree seule sur la ville)"))]
    f += [(0.3, lambda m: cmd(m, "HotPoint.Partie.AllerA 19:50")), (1.5, lambda m: cmd(m, "HotPoint.Interface.Chrono")), (0.2, lambda m: photo(m, "19:51 : SWAT dans 0:09"))]
    f += [(10.0, lambda m: cmd(m, "HotPoint.Interface.Chrono")), (0.2, lambda m: photo(m, "20:01 : acte 2, le SWAT"))]
    f += [(0.3, lambda m: cmd(m, "HotPoint.Partie.AllerA 43:58")), (4.0, lambda m: cmd(m, "HotPoint.Interface.Chrono")), (0.2, lambda m: photo(m, "44:02 : bouclage"))]
    f += [(1.0, fin)]
    return f


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    cmd(monde, "quit")


def tic(dt):
    monde = monde_en_cours()
    if monde is None:
        return
    try:
        etat["attente"] -= dt
        if etat["attente"] > 0:
            return
        if not etat.get("pret"):
            pc = unreal.GameplayStatics.get_player_controller(monde, 0)
            if not pc or not pc.get_controlled_pawn():
                etat["attente"] = 5.0
                return
            etat["pret"] = True
            etat["file"] = programme()
            log("joueur apparu ; %d etapes" % len(etat["file"]))
        if not etat["file"]:
            return
        _, action = etat["file"].pop(0)
        action(monde)
        etat["attente"] = etat["file"][0][0] if etat["file"] else 0.0
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 6:
            unreal.log_error("TJ1 PARTIE ECRAN : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 10:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
