# TL3 (19/12) : sonde d'un client pour le LOBBY (fiche TASKS/TL3-lobby.md), lancee par essai_lobby.ps1 (serveur dedie + 2 clients).
# Le client 1 prepare une equipe et invite ; le client 2 accepte. Chacun s'equipe par la meme porte que l'ecran (demande au serveur :
# HotPoint.Lobby.Demander), lance, entre en ville, puis revient au lobby. Le serveur (HotPoint.Lobby.Essai 1) fait sortir le premier
# voleur 25 s apres le depart et finit la partie a 45 s. Les captures montrent ce que CE joueur voit.
import os
import unreal

LIGNE = unreal.SystemLibrary.get_command_line()
UN = "-TJ1Role=client2" not in LIGNE
NOM = "client1" if UN else "client2"
POLICE = "-TL3Police" in LIGNE  # le client 1 est policier, le client 2 voleur, chacun seul
DECALE = 0.0 if UN else 1.0      # deux captures a la meme seconde s'ecrasent
etat = {"t": None, "h": None, "fini": False, "fait": set(), "ville": None, "retour": None, "total": 0.0, "pion": None, "nouvelle": None}


def log(t):
    unreal.log_warning("TL3 %s : %s" % (NOM, t))


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def photo(monde, nom):
    log("CAPTURE " + nom)
    cmd(monde, "shot showui")


# (secondes apres l'arrivee au lobby, qui, commande) ; qui : 1, 2 ou 0 (les deux)
SUITE = [
    (4, 1, "PHOTO accueil"),
    (6, 1, "HotPoint.Lobby.Demander taille 2"),
    (6, 2, "HotPoint.Lobby.Demander acheter SOIN_TROUSSE"),
    (7, 2, "HotPoint.Lobby.Demander acheter ARME_MITRAILLETTE_V"),   # T11 : se vend et se tient
    (7, 2, "HotPoint.Lobby.Onglet perso CAGOULE 6 - - 0"),            # T11 : l'autre doit le voir ainsi
    (7, 1, "HotPoint.Lobby.Onglet perso PULL_SOMBRE 3 CHEVEUX_LONGS BARBE_LONGUE 5"),
    (9, 2, "HotPoint.Lobby.Onglet perso UNIFORME 6 - - 0"),           # refuse : tenue de police
    (8, 1, "HotPoint.Lobby.Demander inviter"),
    (9, 1, "HotPoint.Lobby.Demander acheter GILET_CIVIL_2"),
    (9, 1, "HotPoint.Lobby.Demander acheter PLAQUE_RENFORCEE"),
    (10, 1, "HotPoint.Lobby.Demander acheter MUN_LOURD_V"),
    (10, 1, "HotPoint.Lobby.Demander acheter SOIN_PANSEMENT"),
    (11, 1, "HotPoint.Lobby.Demander acheter OUTIL_PIED_DE_BICHE"),
    (11, 1, "HotPoint.Lobby.Demander acheter SOIN_TROUSSE"),
    (11, 1, "HotPoint.Lobby.Demander acheter VOITURE_car_047"),
    (11, 2, "PHOTO invitation"),
    (13, 2, "HotPoint.Lobby.Demander repondre 1"),
    (14, 1, "HotPoint.Lobby.Demander prendre GILET_CIVIL_2"),
    (14, 1, "HotPoint.Lobby.Demander prendre PLAQUE_RENFORCEE"),
    (14, 1, "HotPoint.Lobby.Demander prendre MUN_LOURD_V"),
    (14, 1, "HotPoint.Lobby.Demander prendre SOIN_PANSEMENT"),
    (14, 1, "HotPoint.Lobby.Demander prendre OUTIL_PIED_DE_BICHE"),
    (14, 1, "HotPoint.Lobby.Demander poche SOIN_TROUSSE"),
    (14, 1, "HotPoint.Lobby.Demander prendre VOITURE_car_047"),
    (15, 2, "HotPoint.Lobby.Demander prendre ARME_MITRAILLETTE_V"),  # T11 : le 2e part avec sa mitraillette
    (15, 2, "HotPoint.Lobby.Demander poche SOIN_TROUSSE"),
    (16, 2, "HotPoint.Lobby.Demander camp 2"),                       # refuse : le chef choisit
    (17, 2, "PHOTO equipe de deux"),
    (18, 1, "HotPoint.Lobby.Onglet 1 1"),
    (20, 1, "PHOTO equipement protection"),
    (21, 1, "HotPoint.Lobby.Onglet 1 2"),
    (23, 1, "PHOTO equipement soins"),
    (18, 2, "HotPoint.Lobby.Onglet 2"),
    (20, 2, "PHOTO reserve"),
    (21, 2, "HotPoint.Lobby.Onglet 3"),
    (23, 2, "PHOTO marche"),
    (24, 1, "HotPoint.Lobby.Onglet 4"),
    (26, 1, "PHOTO garage"),
    (24, 2, "HotPoint.Lobby.Onglet 5"),
    (26, 2, "PHOTO carriere"),
    (28, 0, "HotPoint.Lobby.Onglet 0"),
    (29, 1, "HotPoint.Lobby.Demander pret 1"),
    (31, 1, "PHOTO un seul pret"),
    (33, 2, "HotPoint.Lobby.Demander pret 1"),
    (36, 2, "PHOTO compte a rebours"),
]


if POLICE:
    SUITE = [
        (4, 1, "HotPoint.Lobby.Demander camp 2"),
        (5, 1, "HotPoint.Lobby.Demander acheter PLAQUE_RENFORCEE"),
        (5, 1, "HotPoint.Lobby.Demander acheter MUN_LOURD_P"),
        (5, 1, "HotPoint.Lobby.Demander acheter ARME_FUSIL_ASSAUT_P"),
        (7, 1, "HotPoint.Lobby.Demander prendre MUN_LOURD_P"),
        (7, 1, "HotPoint.Lobby.Demander acheter VOITURE_car_015"),
        (9, 1, "HotPoint.Lobby.Demander prendre VOITURE_car_015"),
        (8, 1, "PHOTO commissariat"),
        (9, 1, "HotPoint.Lobby.Onglet 1"),
        (11, 1, "PHOTO armoire"),
        (12, 1, "HotPoint.Lobby.Onglet 4"),
        (14, 1, "PHOTO garage police"),
        (5, 2, "HotPoint.Lobby.Onglet 3"),
        (6, 2, "PHOTO marche page 1"),
        (8, 2, "HotPoint.Lobby.Onglet menu"),
        (10, 2, "PHOTO menu"),
        (12, 2, "HotPoint.Lobby.Onglet menu"),
        (16, 0, "HotPoint.Lobby.Onglet 0"),
        (17, 0, "HotPoint.Lobby.Demander pret 1"),
    ]


def finir(monde, pourquoi):
    etat["fini"] = True
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log(pourquoi)
    cmd(monde, "quit")


def une_fois(cle):
    if cle in etat["fait"]:
        return False
    etat["fait"].add(cle)
    return True


def tic(dt):
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None or etat["fini"]:
        return
    etat["total"] += dt
    try:
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        if not pc or not pc.get_editor_property("player_state"):
            return
        pion = pc.get_controlled_pawn()
        if etat["t"] is None:
            etat["t"] = 0.0
            log("au lobby, personnage : %s" % (pion.get_name() if pion else "aucun"))
        etat["t"] += dt
        t = etat["t"]
        if etat["ville"] is None:
            for i, (quand, qui, quoi) in enumerate(SUITE):
                if t >= quand and (qui == 0 or (qui == 1) == UN) and une_fois(i):
                    if quoi.startswith("PHOTO "):
                        photo(monde, quoi[6:])
                    else:
                        cmd(monde, quoi)
            if pion:
                etat["ville"] = 0.0
                log("EN VILLE, %.1f s apres l'arrivee : %s" % (t, pion.get_name()))
            elif t > 200.0:
                finir(monde, "ABANDON : jamais entre en ville")
            return
        if etat["retour"] is None:
            etat["ville"] += dt
            v = etat["ville"]
            if v >= 1.0 + 0.6 * DECALE and une_fois("entree"):
                photo(monde, "entree en ville")
            if v >= 22.0 + DECALE and une_fois("ville"):
                photo(monde, "en ville equipe")
            if v >= 40.0 + DECALE and une_fois("parti"):
                photo(monde, "apres la sortie du premier")
            if not pion and v > 15.0:
                etat["retour"] = 0.0
                log("REVENU AU LOBBY, %.1f s apres l'entree en ville" % v)
            elif v > 200.0:
                finir(monde, "ABANDON : jamais revenu au lobby")
            elif v > 70.0 and une_fois("demande"):
                cmd(monde, "HotPoint.Lobby.Demander retour")
            return
        etat["retour"] += dt
        r = etat["retour"]
        if r >= 3.0 + DECALE and une_fois("lobby retour"):
            photo(monde, "lobby au retour")
        if r >= 28.0 + DECALE and une_fois("bilan"):
            photo(monde, "bilan")
        if r >= 30.0 and une_fois("vu"):
            cmd(monde, "HotPoint.Lobby.Onglet vu")
        if r >= 32.0 and une_fois("apres bilan"):
            photo(monde, "lobby apres le bilan")
        if r >= 36.0:
            finir(monde, "FINI")
    except Exception as e:
        unreal.log_error("TL3 %s : erreur : %s" % (NOM, e))


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
