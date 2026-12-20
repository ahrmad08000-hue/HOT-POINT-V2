# T26b (20/12) : la touche E du joueur actuel dans la ville neuve : caisse, distributeur, banque, civil ; image et invite pour chacun.
#   .\Tools\joueur\controle.ps1 -Script controle_mains -Dossier t26b -Lanceur Saved\Claude\T11\Jouer_essai.bat
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None, "cible": None}
GS = unreal.GameplayStatics


def log(t):
    unreal.log_warning("T26b MAINS : " + t)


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
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


def essayer(monde):
    """Passe d'un point à voler au suivant jusqu'à ce que l'invite apparaisse"""
    invite = str(mains(monde).get_editor_property("invite"))
    if etat.get("bon") or invite:
        etat["bon"] = True
        return
    n = etat["n"] = etat.get("n", 0) + 1
    aller("HotPointObjectif", "Objectif_%d" % (n * 3))(monde)


def dire(monde):
    log("INVITE " + str(mains(monde).get_editor_property("invite")).replace("\n", " / "))


PLAN = [(2.0, lambda m: unreal.SystemLibrary.execute_console_command(m, "HotPoint.Partie.AllerA 300")), (2.0, aller("HotPointObjectif"))]
for _ in range(16):
    PLAN += [(0.25, regarder), (0.35, essayer)]
PLAN += [(0.5, dire), (0.5, photo("un point a voler")), (0.4, lambda m: mains(m).appuyer(True)), (1.0, photo("il force : la barre")), (0.5, lambda m: mains(m).lacher())]
for nom in ("HotPointDistributeur", "HotPointEmploye"):
    PLAN += [(0.3, aller(nom)), (0.6, regarder), (0.6, dire), (0.6, photo(nom))]
    if nom == "HotPointDistributeur":
        PLAN += [(0.3, lambda m: mains(m).appuyer(True)), (2.0, photo("il le force")), (4.5, dire)]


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
        action(monde)
    if etat["i"] >= len(PLAN) and etat["t"] > 2.0:
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
