# T22 (20/12) : l'onglet CARRIERE du salon, joueur d'essai seulement (jamais le profil du createur) :
#   .\Tools\joueur\controle.ps1 -Script controle_carriere -Dossier t22 -Lanceur Saved\Claude\T11\Jouer_essai.bat -LigneEnPlus "-Lobby"
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None, "ville": None, "total": 0.0}


def log(t):
    unreal.log_warning("T22 CARRIERE : " + t)


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


PLAN = [
    (6.0, c("HotPoint.Lobby.Onglet 1 0")), (1.5, photo("equipement : le bouton")),
    (0.3, c("HotPoint.Lobby.Onglet 1 5")), (1.5, photo("plans : joueur neuf")),
    (0.3, c("HotPoint.Carriere.Exemple")), (1.0, c("HotPoint.Carriere.Demander plan GROS_COUP")), (1.5, photo("niveau 18 : le gros coup choisi")),
    (0.3, c("HotPoint.Plan.Tous 1")), (0.5, c("HotPoint.Lobby.Onglet 1 5 CLIENT")), (1.5, photo("client : plan ferme")),
    (0.3, c("HotPoint.Lobby.Demander camp 2")), (1.5, c("HotPoint.Lobby.Onglet 1 5")), (1.0, photo("policier : pas de plan")),
]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    pc = unreal.GameplayStatics.get_player_controller(monde, 0) if monde else None
    if pc is None:
        return
    if etat["t"] is None:
        etat["t"] = 0.0
        log("DEPART")
        return
    etat["t"] += dt
    while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
        attente, action = PLAN[etat["i"]]
        etat["t"] -= attente
        etat["i"] += 1
        action(monde)
    if etat["i"] >= len(PLAN) and etat["t"] > 2.0:
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")