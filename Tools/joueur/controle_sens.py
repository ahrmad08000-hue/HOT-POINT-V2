# T27 (20/12) : les fleches des sons entendus (image).  .\Tools\joueur\controle.ps1 -Script controle_sens -Dossier t27 -Lanceur Saved\Claude\T11\Jouer_essai.bat
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None}


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


PLAN = [(3.0, c("HotPoint.Partie.AllerA 300")), (3.0, c("HotPoint.Sens.Bruit TIR_LEGER 60")), (0.1, c("HotPoint.Sens.Bruit ALARME -100")), (2.0, c("HotPoint.Sens.Bruit VITRE 170")), (0.6, c("shot showui")), (1.0, c(""))]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None or unreal.GameplayStatics.get_player_pawn(monde, 0) is None:
        return
    etat["t"] = 0.0 if etat["t"] is None else etat["t"] + dt
    while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
        attente, action = PLAN[etat["i"]]
        etat["t"] -= attente
        etat["i"] += 1
        action(monde)
    if etat["i"] >= len(PLAN) and etat["t"] > 1.5:
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
