# T11 (19/12) : le lobby avec ses personnages en 3D, l'onglet PERSONNAGE et les armes pretees ; puis l'entree en ville avec la tenue
# et l'arme choisies. A lancer avec une copie du lanceur sans -StableNullID (un joueur neuf : jamais le profil du createur) :
#   .\Tools\joueur\controle.ps1 -Script controle_lobby_t11 -Dossier t11_lobby -Lanceur Saved\Claude\T11\Jouer_essai.bat -LigneEnPlus "-Lobby" -Extra "HotPoint.Lobby.Essai 1, HotPoint.Lobby.ArmesOuvertes 1"
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None, "ville": None, "total": 0.0}


def log(t):
    unreal.log_warning("T11 LOBBY : " + t)


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


PLAN = [
    (6.0, photo("accueil voleur")),
    (0.6, c("HotPoint.Lobby.Onglet 6")), (2.5, photo("personnage voleur")),
    (0.5, c("HotPoint.Lobby.Onglet perso CAGOULE 6 - - 0")), (2.0, photo("cagoule, autre peau")),
    (0.5, c("HotPoint.Lobby.Demander camp 2")), (2.5, photo("personnage policier")),
    (0.5, c("HotPoint.Lobby.Onglet perso UNIFORME_KEPI 2 - - 0")), (1.5, c("HotPoint.Lobby.Onglet 0")), (1.5, photo("accueil policier")),
    (0.5, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Onglet 1 0")), (1.5, photo("equipement : armes pretees")),
    (0.5, c("HotPoint.Lobby.Demander prendre ARME_FUSIL_POMPE_V")), (0.5, c("HotPoint.Lobby.Onglet 3 0")), (1.5, photo("marche des armes")),
    (0.5, c("HotPoint.Lobby.Onglet 0")), (2.0, photo("accueil, arme dans le dos, de nouveau en cagoule")),
    (0.5, c("HotPoint.Lobby.Demander pret 1")),
]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None:
        return
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    if pc is None:
        return
    etat["total"] += dt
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
    if etat["i"] >= len(PLAN):
        pion = pc.get_controlled_pawn()
        if pion and etat["ville"] is None:
            etat["ville"] = 0.0
            log("EN VILLE : %s" % pion.get_name())
        if etat["ville"] is not None:
            avant = etat["ville"]
            etat["ville"] += dt
            for quand, nom in ((6.0, "en ville"), (9.0, "en ville, de face")):
                if avant < quand <= etat["ville"]:
                    log("arme en main : %s, case %d" % (pion.arme_principale(), pion.case_fps()))
                    photo(nom)(monde)
    if (etat["ville"] or 0.0) > 11.0 or etat["total"] > 150.0:
        log("FINI" if etat["ville"] else "ABANDON : jamais en ville")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
