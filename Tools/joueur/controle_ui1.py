# UI1 (26/12) : photos du titre et de toutes les pages du QG, joueur d'essai seulement (jamais le profil du createur) :
#   .\Tools\joueur\controle.ps1 -Script controle_ui1 -Dossier ui1 -Lanceur Saved\Claude\UI1\Jouer_essai.bat -LigneEnPlus "-Titre"
# avec "-Titre -UI1Icones" : photographie seulement les armes et les voitures (Data/Lobby/Objets/<objet>.png)
# (Jouer_essai.bat : Tools\Jouer.bat sans -StableNullID)
import csv
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None}


def log(t):
    unreal.log_warning("UI1 : " + t)


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


PLAN = [
    (2.0, photo("titre")), (0.5, c("HotPoint.Lanceur.Touche")), (1.5, photo("menu du titre")),
    (0.5, c("HotPoint.Lanceur.Touche entree")), (4.0, c("HotPoint.Carriere.Exemple")), (1.0, c("HotPoint.Planque.Exemple")),
]
if "-UI1Icones" in unreal.SystemLibrary.get_command_line():
    vus = set()
    for l in csv.DictReader(open(unreal.Paths.project_dir() + "Data/Boutique.csv", encoding="utf-8-sig")):
        if l["categorie"] in ("ARME", "VOITURE") and l["pret"] == "1" and l["objet"] not in vus:
            vus.add(l["objet"])
            PLAN += [(0.2, c("HotPoint.Presentoir.Photo " + l["Name"])), (4.0 if l["categorie"] == "VOITURE" else 2.5, c("HotPoint.Presentoir.Photo enregistrer"))]
    PLAN += [(0.2, c("HotPoint.Presentoir.Photo"))]
else:
  PLAN += [
    (0.5, c("HotPoint.Lobby.Onglet 0")), (2.0, photo("jouer")), (7.0, photo("jouer, 7 s plus tard")),
    (0.3, c("HotPoint.Lobby.Onglet 3 0 ARME_FUSIL_ASSAUT_V")), (3.0, photo("marche : fusil")),
    (0.3, c("HotPoint.Lobby.Demander acheter ARME_FUSIL_ASSAUT_V")), (0.9, photo("marche : achat")),
    (0.3, c("HotPoint.Lobby.Onglet 3 0 ARME_MITRAILLEUSE_V")), (3.0, photo("marche : mitrailleuse")),
    (0.3, c("HotPoint.Lobby.Onglet 3 2")), (1.5, photo("marche : soins")),
    (0.3, c("HotPoint.Lobby.Onglet 1 0")), (1.2, photo("equipement")),
    (0.3, c("HotPoint.Lobby.Onglet 2")), (1.2, photo("reserve")),
    (0.3, c("HotPoint.Lobby.Onglet 4 0 VOITURE_RoebuckStriker")), (4.0, photo("garage")),
    (0.3, c("HotPoint.Lobby.Onglet 7")), (1.2, photo("competences")),
    (0.3, c("HotPoint.Lobby.Onglet 8")), (1.2, photo("planque")),
    (0.3, c("HotPoint.Lobby.Onglet 5")), (1.2, photo("carriere")),
    (0.3, c("HotPoint.Lobby.Onglet 6")), (1.5, photo("personnage")),
    (0.3, c("HotPoint.Lobby.Demander camp 2")), (1.5, c("HotPoint.Lobby.Onglet 0")), (2.0, photo("police : jouer")),
    (0.3, c("HotPoint.Lobby.Onglet 3 0")), (3.0, photo("police : armurerie")),
    (0.3, c("HotPoint.Lobby.Onglet 4 0 VOITURE_car_048")), (4.0, photo("police : garage")),
    (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.0, c("HotPoint.Lobby.Onglet 0")), (0.5, c("HotPoint.Lobby.Demander pret 1")),
    (1.5, photo("depart : compte a rebours")), (5.0, photo("entree en ville")),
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
        attente, action = PLAN[etat["i"]]
        etat["t"] = 0.0
        etat["i"] += 1
        action(monde)
    if etat["i"] >= len(PLAN) and etat["t"] > 2.0:
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
