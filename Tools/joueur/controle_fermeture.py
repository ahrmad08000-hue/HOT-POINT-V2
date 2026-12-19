# Le jeu se ferme-t-il proprement ? Entre en ville, attend 6 s, quitte (le code de fin est lu par controle.ps1 : 0 attendu)
import unreal

etat = {"t": 0.0, "h": None}


def tic(dt):
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    pc = unreal.GameplayStatics.get_player_controller(monde, 0) if monde else None
    if pc is None or pc.get_controlled_pawn() is None:
        return
    etat["t"] += dt
    if etat["t"] > 6.0:
        unreal.log_warning("FERMETURE : quitter")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
