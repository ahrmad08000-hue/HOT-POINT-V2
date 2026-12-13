# 07.8 a 07.10 (06/12, session Developpement) : captures des ecrans du corps (a terre, menotte, etiquettes), valeurs d'essai.
#   .\Tools\joueur\controle.ps1 -Script controle_ecrans_corps -Dossier corps                      (fenetre 1600x900)
#   .\Tools\joueur\controle.ps1 -Script controle_ecrans_corps -Dossier corps_large -Ecran 1190x500 (ecran large 21:9 ; la fenetre est bornee par la taille du bureau)
# Demo 3 : a terre, abandon grise « dans 0:11 » ; Demo 4 : menotte, reddition en cours ; Demo 5 : a terre, policier trop proche + 2 etiquettes.
import unreal

etat = {"attente": 40.0, "file": [], "erreurs": 0, "n": 0}


def log(t):
    unreal.log_warning("TJ1 CORPS : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def monde_en_cours():
    return unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")


def photo(monde, nom):
    etat["n"] += 1
    log("CAPTURE %d = %s" % (etat["n"], nom))
    cmd(monde, "shot showui")


def programme():
    f = [(4.0, lambda m: photo(m, "au repos"))]
    for n, nom in ((3, "a terre, abandon grise (dans 0:11)"), (4, "menotte, reddition en cours"), (5, "a terre 0:31 (anneau rouge), policier trop proche, 2 etiquettes")):
        f += [(0.3, lambda m, n=n: cmd(m, "HotPoint.Interface.Demo %d" % n)), (1.0, lambda m, nom=nom: photo(m, nom))]
    f += [(0.3, lambda m: cmd(m, "HotPoint.Interface.Demo 0")), (1.0, lambda m: photo(m, "retour au repos"))]
    # 07.3 : marge d'ecran et taille de l'interface (remises a 0 et 100 a la fin : reglages enregistres du joueur)
    f += [(0.3, lambda m: cmd(m, "HotPoint.Interface.Demo 1")), (0.3, lambda m: cmd(m, "HotPoint.Reglages.MargeEcran 5")), (1.0, lambda m: photo(m, "marge 5 %, taille 100 %"))]
    f += [(0.3, lambda m: cmd(m, "HotPoint.Reglages.TailleInterface 125")), (1.0, lambda m: photo(m, "marge 5 %, taille 125 %"))]
    f += [(0.3, lambda m: cmd(m, "HotPoint.Reglages.MargeEcran 0")), (0.3, lambda m: cmd(m, "HotPoint.Reglages.TailleInterface 75")), (1.0, lambda m: photo(m, "marge 0 %, taille 75 %"))]
    f += [(0.3, lambda m: cmd(m, "HotPoint.Reglages.TailleInterface 100")), (0.3, lambda m: cmd(m, "HotPoint.Interface.Demo 0")), (1.0, fin)]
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
            unreal.log_error("TJ1 CORPS : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 10:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
