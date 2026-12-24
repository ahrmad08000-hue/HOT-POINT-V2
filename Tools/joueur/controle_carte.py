# T89 (24/12) : la carte de la ville (touche M) avec les noms des lieux ; aucun nom de lieu sur l'ecran de jeu.
#   .\Tools\joueur\controle.ps1 -Script controle_carte -Dossier t89 -LigneEnPlus "-Lobby"
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None, "cible": None}
GS = unreal.GameplayStatics


def log(t):
    unreal.log_warning("T89 CARTE : " + t)


def photo(nom):
    log("CAPTURE " + nom)
    unreal.SystemLibrary.execute_console_command(etat["monde"], "shot showui")


def poser(ou, vers):
    pion = GS.get_player_pawn(etat["monde"], 0)
    ok = pion.set_actor_location(ou, False, True)
    etat["vise"] = vers
    GS.get_player_controller(etat["monde"], 0).set_control_rotation(unreal.MathLibrary.find_look_at_rotation(ou + unreal.Vector(0, 0, 64), vers))
    return ok is not False


def c(texte):
    return lambda m: unreal.SystemLibrary.execute_console_command(m, texte)


def touche(nom, mot=""):
    return c("HotPoint.JoueurPack.Touche %s %s" % (nom, mot))


def ph(nom):
    return lambda m: (etat.update(monde=m), photo(nom))


def voiture(monde):
    """A cote d'une voiture garee, face a elle"""
    etat["monde"] = monde
    for a in GS.get_all_actors_of_class(monde, unreal.HotPointVoiture):
        centre, _ = a.get_actor_bounds(True)
        if poser(centre + a.get_actor_right_vector() * -190.0 + unreal.Vector(0, 0, 60), centre):
            log("VOITURE " + a.get_name())
            return


# par le salon (voleur, pret), puis en ville
PLAN = [(6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Demander pret 1")), (27.0, lambda m: None)]
PLAN += [(0.0, touche("M")), (1.0, ph("CARTE OUVERTE PAR M")), (0.5, touche("M")), (0.7, ph("CARTE RANGEE PAR M")),
         (0.5, c("HotPoint.Partie.AllerA 9:59")), (3.0, ph("SORTIES OUVERTES A L ECRAN")), (0.5, touche("M")), (0.8, ph("CARTE AVEC SORTIES")),
         (0.3, touche("RightMouseButton", "tenir")), (0.8, ph("VISER RANGE LA CARTE")), (0.2, touche("RightMouseButton", "lacher")),
         (0.5, voiture), (0.8, touche("E", "tenir")), (5.0, touche("E", "lacher")), (2.5, touche("W", "tenir")), (1.5, touche("M")), (0.8, ph("CARTE AU VOLANT")), (0.2, touche("M")), (0.8, ph("VOLANT SANS CARTE")), (0.1, touche("W", "lacher")),
         (0.3, touche("Tab", "tenir")), (1.0, ph("TAB")), (0.2, touche("Tab", "lacher")), (0.5, lambda m: None)]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None or GS.get_player_pawn(monde, 0) is None:
        return
    if etat["t"] is None:
        etat["t"] = 0.0
        log("DEPART " + GS.get_player_pawn(monde, 0).get_name())
        return
    etat["t"] += dt
    while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
        attente, action = PLAN[etat["i"]]
        etat["t"] -= attente
        etat["i"] += 1
        try:
            action(monde)
        except Exception as e:
            log("RATE %s" % e)
    if etat["i"] >= len(PLAN) and etat["t"] > 2.0:
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
