# Session Joueur (TJ1) : LE MENU DU PACK DE MENUS du createur, en jeu sans fenetre : ouverture sur la pause, chaque page, les reglages
# relies a nos valeurs, le retour au jeu. Une capture par etape ; lignes « TJ1 MENUS » du journal.
#   .\Tools\joueur\controle.ps1 -Script controle_menus -Dossier menus
# Le programme (liste d'etapes) est lu dans Saved/Claude/TJ1/menus_programme.txt s'il existe (une etape par ligne :
# « attente | commande de console | nom de la capture »), sinon le programme par defaut ci-dessous.
import io
import os

import unreal

R = "/Game/UltimateMenu/UserInterface/Examples/"
etat = {"attente": 40.0, "file": [], "erreurs": 0, "n": 0}
DEFAUT = [
    (6.0, "HotPoint.MenusPack.Etat", "en jeu, avant"),
    (0.5, "HotPoint.MenusPack.Ouvrir", ""),
    (2.5, "HotPoint.MenusPack.Etat", "pause"),
    (0.3, "HotPoint.MenusPack.Page " + R + "InGame/WB_PausedSettingsPanel.WB_PausedSettingsPanel_C", ""),
    (2.0, "HotPoint.MenusPack.Etat", "reglages"),
    (0.3, "HotPoint.MenusPack.Page " + R + "InGame/WB_PausedGameplaySettings.WB_PausedGameplaySettings_C", ""),
    (2.0, "HotPoint.MenusPack.Etat", "reglages, jeu"),
    (0.3, "HotPoint.MenusPack.Page " + R + "InGame/WB_PausedAudioSettings.WB_PausedAudioSettings_C", ""),
    (2.0, "HotPoint.MenusPack.Etat", "reglages, son"),
    (0.3, "HotPoint.MenusPack.Page " + R + "InGame/WB_PausedVideoSettings.WB_PausedVideoSettings_C", ""),
    (2.0, "HotPoint.MenusPack.Etat", "reglages, image"),
    (0.3, "HotPoint.MenusPack.Page " + R + "Settings/WB_PausedKeybindingsPanel.WB_PausedKeybindingsPanel_C", ""),
    (2.0, "HotPoint.MenusPack.Etat", "reglages, touches"),
]


def log(t):
    unreal.log_warning("TJ1 MENUS : " + t)


def programme():
    p = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/menus_programme.txt"
    if not os.path.exists(p):
        return list(DEFAUT)
    f = []
    for ligne in io.open(p, encoding="utf-8-sig").read().splitlines():
        if ligne.strip() and not ligne.startswith("#"):
            a, c, n = [x.strip() for x in (ligne.split("|") + ["", ""])[:3]]
            f.append((float(a), c, n))
    return f


def etape(monde, commande, nom):
    if commande:
        unreal.SystemLibrary.execute_console_command(monde, commande)
    if nom:
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
        etat["n"] += 1
        log("capture %d = %s" % (etat["n"], nom))


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    unreal.SystemLibrary.execute_console_command(monde, "quit")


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
            if pc is None or pc.get_controlled_pawn() is None:
                etat["attente"] = 5.0
                return
            etat["pret"] = True
            etat["file"] = programme()
            etat["attente"] = etat["file"][0][0]
            return
        if not etat["file"]:
            fin(monde)
            return
        _, commande, nom = etat["file"].pop(0)
        etape(monde, commande, nom)
        etat["attente"] = etat["file"][0][0] if etat["file"] else 1.0
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 5:
            unreal.log_error("TJ1 MENUS : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 8:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
