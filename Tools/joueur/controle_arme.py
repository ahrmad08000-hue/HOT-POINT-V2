# T60 (24/12) : depart les mains vides, arme sortie dans la rue devant les passants, puis devant les vigiles de la banque.
#   .\Tools\joueur\controle.ps1 -Script controle_arme -Dossier t60 -LigneEnPlus "-Lobby"
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None, "cible": None}
GS = unreal.GameplayStatics


def log(t):
    unreal.log_warning("T60 ARME : " + t)


def photo(nom):
    log("CAPTURE " + nom)
    unreal.SystemLibrary.execute_console_command(etat["monde"], "shot showui")


def poser(ou, vers):
    pion = GS.get_player_pawn(etat["monde"], 0)
    ok = pion.set_actor_location(ou, False, True)
    etat["vise"] = vers
    GS.get_player_controller(etat["monde"], 0).set_control_rotation(unreal.MathLibrary.find_look_at_rotation(ou + unreal.Vector(0, 0, 64), vers))
    return ok is not False


def passants(monde):
    """A 6 m devant le passant le plus entoure, face a lui"""
    etat["monde"] = monde
    tous = [a for a in GS.get_all_actors_of_class(monde, unreal.HotPointCivil)]
    if not tous:
        log("AUCUN PASSANT")
        return
    lieux = [a.get_actor_location() for a in tous]
    n, i = max((sum((l - m).length() < 1200 for m in lieux), i) for i, l in enumerate(lieux))
    a = tous[i]
    ou = lieux[i] + a.get_actor_forward_vector() * 600.0 + unreal.Vector(0, 0, 30)
    log("PASSANTS : %d en ville, %d autour, place %s" % (len(tous), n, poser(ou, lieux[i])))


def vigiles(monde):
    """Les employes pres de la banque, l'un apres l'autre"""
    etat["monde"] = monde
    b = GS.get_all_actors_of_class(monde, unreal.HotPointBanque)
    ici = b[0].get_actor_location()
    etat["employes"] = [e for e in GS.get_all_actors_of_class(monde, unreal.HotPointEmploye) if (e.get_actor_location() - ici).length() < 4000]
    log("BANQUE : %d employes" % len(etat["employes"]))


def devant(k):
    def f(monde):
        if k < len(etat.get("employes", [])):
            e = etat["employes"][k]
            l = e.get_actor_location()
            log("EMPLOYE %d %s %s : %s" % (k, e.get_name(), e.get_actor_location(), poser(l + e.get_actor_forward_vector() * 350.0 + unreal.Vector(0, 0, 20), l + unreal.Vector(0, 0, 40))))
    return f


def c(texte):
    return lambda m: unreal.SystemLibrary.execute_console_command(m, texte)


# par le salon (voleur, prêt), puis en ville
PLAN = [(6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Demander pret 1")), (27.0, lambda m: None)]
PLAN += [(0.0, lambda m: (etat.update(monde=m), photo("DEPART MAINS VIDES"))), (1.0, c("HotPoint.ArmesMains.Case 1")), (1.6, lambda m: photo("ARME SORTIE")),
         (0.5, passants), (1.5, lambda m: photo("PASSANTS AVANT 3 S")), (4.0, lambda m: photo("PASSANTS APRES")), (1.0, c("HotPoint.Heure 12")), (3.0, vigiles)]
for k in range(6):
    PLAN += [(0.3, devant(k)), (1.8, lambda m, k=k: photo("EMPLOYE %d" % k))]
PLAN += [(6.0, lambda m: photo("APRES LA SOMMATION")), (1.0, c("HotPoint.ArmesMains.Case -1")), (1.5, lambda m: photo("ARME RANGEE")), (1.0, lambda m: None)]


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
