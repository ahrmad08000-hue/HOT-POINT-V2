# T102 (27/12) : photos des écrans de l'argent (garage, réserve, logements, bilan), joueur d'essai seulement (jamais le profil du créateur) :
#   .\Tools\joueur\controle.ps1 -Script controle_t102 -Dossier t102 -Lanceur Saved\Claude\UI1\Jouer_essai.bat -LigneEnPlus "-Titre"
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None}


def log(t):
    unreal.log_warning("T102 : " + t)


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


PLAN = [
    (2.0, c("HotPoint.Lanceur.Touche")), (1.5, c("HotPoint.Lanceur.Touche entree")), (4.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Carriere.Exemple")),
    (0.5, c("HotPoint.Salon.Donner 5000 20000")),
    (0.5, c("HotPoint.Lobby.Onglet 4 0 VOITURE_Taipan")), (4.0, photo("garage : voiture a vendre")),
    (0.3, c("HotPoint.Lobby.Onglet 4 0 VOITURE_Thunderbolt_T40")), (4.0, photo("garage : niveau trop bas")),
    (0.3, c("HotPoint.Lobby.Demander acheter VOITURE_Taipan")), (0.5, c("HotPoint.Lobby.Onglet 4 0 VOITURE_Taipan")), (3.0, photo("garage : en livraison")),
    (0.3, c("HotPoint.Lobby.Demander express VOITURE_car_017")), (0.5, c("HotPoint.Lobby.Demander assurer VOITURE_car_017")),
    (0.5, c("HotPoint.Lobby.Demander prendre VOITURE_car_017")), (0.5, c("HotPoint.Lobby.Onglet 4 0 VOITURE_car_017")), (4.0, photo("garage : a lui, assuree")),
    (0.3, c("HotPoint.Lobby.Demander acheter ARME_FUSIL_ASSAUT_V")), (0.3, c("HotPoint.Lobby.Demander prendre ARME_FUSIL_ASSAUT_V")),
    (0.3, c("HotPoint.Lobby.Onglet 2 0 ARME_FUSIL_ASSAUT_V")), (3.0, photo("reserve : revendre")),
    (0.3, c("HotPoint.Lobby.Onglet 8 2")), (1.5, photo("planque : logements")),
    (0.3, c("HotPoint.Lobby.Demander camp 2")), (1.5, c("HotPoint.Lobby.Onglet 4 0 VOITURE_car_048")), (4.0, photo("police : garage")),
    (0.3, c("HotPoint.Lobby.Onglet 0")), (0.5, c("HotPoint.Lobby.Demander pret 1")), (35.0, c("HotPoint.Partie.AllerA 1500")), (3.0, c("HotPoint.Partie.AllerA 1801")),
    (6.0, c("HotPoint.Lobby.Demander retour")), (5.0, photo("bilan au lobby")),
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
    if etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
        action = PLAN[etat["i"]][1]
        etat["t"] = 0.0
        etat["i"] += 1
        action(monde)
    if etat["i"] >= len(PLAN) and etat["t"] > 2.0:
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
