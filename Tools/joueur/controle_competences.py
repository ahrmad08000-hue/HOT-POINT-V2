# T13, T15 (25/12) : les onglets COMPETENCES et PLANQUE du salon, joueur d'essai seulement (jamais le profil du createur) :
#   .\Tools\joueur\controle.ps1 -Script controle_competences -Dossier t13 -Lanceur Saved\Claude\T13\Jouer_essai.bat -LigneEnPlus "-Lobby"
# (Jouer_essai.bat : Tools\Jouer.bat sans -StableNullID, sinon HotPoint.Planque.Exemple refuse)
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None}


def log(t):
    unreal.log_warning("T13 ECRANS : " + t)


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


PLAN = [
    (6.0, c("HotPoint.Lobby.Onglet 7")), (1.5, photo("joueur neuf : competences")),
    (0.3, c("HotPoint.Lobby.Onglet 8")), (1.0, photo("joueur neuf : planque")),
    (0.3, c("HotPoint.Carriere.Exemple")), (1.0, c("HotPoint.Planque.Exemple")),
    (1.0, c("HotPoint.Lobby.Onglet 7 1 MARCHAND")), (1.2, photo("niveau 18 : branche Butin")),
    (0.3, c("HotPoint.Lobby.Onglet 7 2 SIXIEME_SENS")), (1.0, photo("Cavale : porte fermee")),
    (0.3, c("HotPoint.Lobby.Onglet 8 0 BLANCHIMENT")), (1.0, photo("planque : projet et objets")),
    (0.3, c("HotPoint.Lobby.Onglet 8 0 PLANIFICATION")), (1.0, photo("planque : travaux")),
    (0.3, c("HotPoint.Lobby.Onglet 8 1")), (1.0, photo("blanchir")),
    (0.3, c("HotPoint.Lobby.Onglet 8 2")), (1.0, photo("logement et butin garde")),
    (0.3, c("HotPoint.Lobby.Demander camp 2")), (1.5, c("HotPoint.Lobby.Onglet 7 2")), (1.0, photo("policier : intervention")),
    (0.3, c("HotPoint.Lobby.Onglet 8")), (1.0, photo("commissariat")),
    # en ville : les bonus sur le personnage (ligne « T13 EN VILLE » du journal)
    (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.0, c("HotPoint.Lobby.Demander pret 1")),
    (26.0, c("HotPoint.Competences.Demander lire")), (0.5, photo("en ville")),
]

# avec -LigneEnPlus "-Lobby -T13Police" : seulement le policier en ville (niveau 18, ses competences et son commissariat)
if "-T13Police" in unreal.SystemLibrary.get_command_line():
    PLAN = [
        (6.0, c("HotPoint.Carriere.Exemple")), (1.0, c("HotPoint.Planque.Exemple")),
        (0.5, c("HotPoint.Lobby.Demander camp 2")), (2.0, c("HotPoint.Lobby.Demander pret 1")),
        (26.0, c("HotPoint.Competences.Demander lire")), (0.5, photo("policier en ville")),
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
