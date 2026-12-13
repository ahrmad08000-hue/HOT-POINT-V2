# 07.29 (07/12, session Developpement) : CAPTURES du vrai lanceur avec son ecran titre, jeu seul sans fenetre.
#   .\Tools\joueur\controle.ps1 -Script controle_lanceur -Dossier lanceur -LigneEnPlus "-Titre"
# Ecran titre (apres le chargement), menu (JOUER puis REGLAGES tenu), page des reglages, puis JOUER : la ville.
# L'etat du lanceur est ecrit au journal a chaque etape (ligne « LANCEUR : etape … titre montre a … s du debut du processus »).
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None}


def log(t):
    unreal.log_warning("TJ1 LANCEUR : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def c(texte):
    return lambda monde: cmd(monde, texte)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        cmd(monde, "HotPoint.Lanceur.Etat")
        cmd(monde, "shot showui")
    return f


# (attente en s avant l'action, action)
PLAN = [
    # 07.24 : logos et image du titre passent PENDANT le chargement (avant ce script) : captures d'ecran du PC, capture_chargement.ps1
    (0.5, photo("ecran titre juste apres le chargement")),
    (3.0, photo("ecran titre, travelling 3 s plus tard")),
    (0.5, c("HotPoint.Lanceur.Touche")),
    (1.0, photo("menu, JOUER tenu")),
    (0.3, c("HotPoint.Lanceur.Touche bas")),
    (0.7, photo("menu, REGLAGES tenu")),
    (0.3, c("HotPoint.Lanceur.Touche entree")),
    (2.0, photo("menu du pack ouvert depuis le titre (Reprendre, Reglages, Quitter)")),
    (0.3, c("HotPoint.MenusPack.ClicSur Continue")),
    (2.0, photo("menu du pack ferme : le titre revient")),
    (0.5, c("HotPoint.Lanceur.Ouvrir 0")),
    (1.0, c("HotPoint.Lanceur.Touche")),
    (0.5, c("HotPoint.Lanceur.Touche entree")),
    (3.0, photo("apres JOUER : la ville")),
    (1.0, c("quit")),
]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None:
        return
    try:
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        if pc is None:
            return
        if etat["t"] is None:
            etat["t"] = 0.0
            log("DEPART : %d etapes" % len(PLAN))
            return
        etat["t"] += dt
        while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
            attente, action = PLAN[etat["i"]]
            etat["t"] -= attente
            etat["i"] += 1
            action(monde)
        if etat["i"] >= len(PLAN):
            unreal.unregister_slate_post_tick_callback(etat["h"])
    except Exception as e:
        unreal.log_error("TJ1 LANCEUR : erreur : %s" % e)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
