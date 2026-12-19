# TL3 (19/12) : le vrai chemin du createur, joueur seul, jeu sans fenetre : ecran titre -> lobby -> partie, avec de vraies touches.
#   .\Tools\joueur\controle.ps1 -Script controle_lobby_seul -Dossier lobby_seul -LigneEnPlus "-Titre"
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None, "ville": None, "total": 0.0}


def log(t):
    unreal.log_warning("TL3 SEUL : " + t)


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


def touche(k):
    return c("HotPoint.MenusPack.Touche " + k)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


PLAN = [
    (1.0, photo("ecran titre")),
    (0.5, c("HotPoint.Lanceur.Touche")), (1.0, c("HotPoint.Lanceur.Touche entree")),
    (3.0, photo("le lobby apres JOUER")),
    (0.5, touche("E")), (1.5, photo("touche E : equipement")),
    (0.5, touche("E")), (0.5, touche("E")), (0.5, touche("Right")), (1.0, photo("marche au clavier")),
    (0.5, touche("Escape")), (1.5, photo("Echap : menu du lobby")),
    (0.5, touche("Escape")), (1.0, touche("A")), (0.3, touche("A")), (0.3, touche("A")),
    (1.0, touche("Down")), (0.5, photo("retour sur JOUER, LANCER tenu")),
    (0.5, touche("Enter")), (1.5, photo("Entree : depart")),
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
        log("DEPART, personnage : %s" % pc.get_controlled_pawn())
        return
    etat["t"] += dt
    while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
        attente, action = PLAN[etat["i"]]
        etat["t"] -= attente
        etat["i"] += 1
        action(monde)
    if etat["i"] >= len(PLAN):
        if pc.get_controlled_pawn() and etat["ville"] is None:
            etat["ville"] = 0.0
            log("EN VILLE : %s" % pc.get_controlled_pawn().get_name())
        if etat["ville"] is not None:
            avant = etat["ville"]
            etat["ville"] += dt
            for quand, nom in ((2.0, "mise en place"), (12.0, "voiture et arme"), (30.0, "partie commencee")):
                if avant < quand <= etat["ville"]:
                    photo(nom)(monde)
        if (etat["ville"] or 0.0) > 34.0 or etat["total"] > 180.0:
            log("FINI" if etat["ville"] else "ABANDON : jamais en ville")
            unreal.unregister_slate_post_tick_callback(etat["h"])
            unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
