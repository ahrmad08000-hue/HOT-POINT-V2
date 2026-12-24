# T49 (24/12) : la clé de chaque lieu de la vraie ville, devant ses serrures, puis l'anneau ouvert.
#   .\Tools\joueur\controle.ps1 -Script controle_cles -Dossier t49 -LigneEnPlus "-Lobby"
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None, "cible": None}
GS = unreal.GameplayStatics


def log(t):
    unreal.log_warning("T49 CLES : " + t)


def classe(nom):
    return getattr(unreal, nom)


def aller(nom, filtre=""):
    """Devant la première chose de cette classe qui laisse la place à un corps, regard dessus"""
    def f(monde):
        pion = GS.get_player_pawn(monde, 0)
        pc = GS.get_player_controller(monde, 0)
        for a in GS.get_all_actors_of_class(monde, classe(nom)):
            if filtre and filtre not in a.get_name() and filtre not in str(a.get_actor_label()):
                continue
            centre, taille = a.get_actor_bounds(True)
            if taille.length() < 1:
                centre, taille = a.get_actor_bounds(False)
            for angle in range(0, 360, 45):
                d = unreal.MathLibrary.get_forward_vector(unreal.Rotator(0, 0, angle))
                loin = max(taille.x, taille.y) + 90.0
                ou = unreal.Vector(centre.x + d.x * loin, centre.y + d.y * loin, centre.z - taille.z + 110.0)
                if pion.set_actor_location(ou, False, True) is False:
                    continue
                vue = pion.get_actor_location() + unreal.Vector(0, 0, 64)
                choc = unreal.SystemLibrary.line_trace_single(monde, vue, centre, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [pion, a], unreal.DrawDebugTrace.NONE, True)
                if choc is not None and choc.to_tuple()[0]:
                    continue
                etat["cible"] = a
                pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(vue, centre))
                log("DEVANT %s a %s" % (a.get_name(), ou))
                return
        log("RIEN pour " + nom)
    return f


def regarder(monde):
    a = etat["cible"]
    pion = GS.get_player_pawn(monde, 0)
    if a:
        centre, _ = a.get_actor_bounds(True)
        GS.get_player_controller(monde, 0).set_control_rotation(unreal.MathLibrary.find_look_at_rotation(pion.get_actor_location() + unreal.Vector(0, 0, 64), centre))


def mains(monde):
    return GS.get_player_pawn(monde, 0).get_component_by_class(unreal.HotPointMains)


def photo(nom):
    log("CAPTURE " + nom)
    unreal.SystemLibrary.execute_console_command(etat["monde"], "shot showui")


VUS, ESSAYES = set(), set()


def point(k):
    def f(monde):
        etat["monde"], etat["cible"] = monde, None
        tous = GS.get_all_actors_of_class(monde, unreal.HotPointObjectif)
        if k < len(tous):
            aller("HotPointObjectif", tous[k].get_name())(monde)
            # une clé tous les 12 points : trois lieux différents, l'anneau n'est jamais plein
            if etat["cible"] and k // 12 not in ESSAYES and len(ESSAYES) < 3:
                ESSAYES.add(k // 12)
                c("HotPoint.Cles.Donner CLE_PORTE ICI")(monde)
                c("HotPoint.Cles.Donner CLE_COFFRE ICI")(monde) if len(ESSAYES) == 1 else None
    return f


def lire(monde):
    invite = str(mains(monde).get_editor_property("invite")).replace("\n", " / ")
    if invite and etat["cible"]:
        log("INVITE %s : %s" % (etat["cible"].get_name(), invite))
    if "Clé (" in invite and len(VUS) < 3 and invite not in VUS:
        VUS.add(invite)
        photo(invite)


def c(texte):
    return lambda m: unreal.SystemLibrary.execute_console_command(m, texte)


# par le salon (voleur, prêt), puis en ville
PLAN = [(6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Demander pret 1")), (27.0, lambda m: None)]
for k in range(80):
    PLAN += [(0.12, point(k)), (0.08, regarder), (0.3, lire), (0.25, lambda m: None)]
PLAN += [(0.5, c("HotPoint.Cles.Donner CLE_MENOTTES")), (0.3, c("HotPoint.UI.Trousseau 1")), (1.0, lambda m: photo("TROUSSEAU")), (1.0, lambda m: None)]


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
