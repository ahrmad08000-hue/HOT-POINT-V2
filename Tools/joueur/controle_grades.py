# T36 (24/12) : les grades de police au lobby, au marché, au garage, puis l'armoire du commissariat en ville. Joueur d'essai seulement :
#   .\Tools\joueur\controle.ps1 -Script controle_grades -Dossier t36 -LigneEnPlus "-Lobby"
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None}


def log(t):
    unreal.log_warning("T36 GRADES : " + t)


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


def armoire(monde):
    pion = unreal.GameplayStatics.get_player_pawn(monde, 0)
    a = unreal.GameplayStatics.get_actor_of_class(monde, unreal.HotPointArmoirePolice)
    if not pion or not a:
        log("pion %s, armoire %s" % (pion, a))
        return
    ici = a.get_actor_location()
    # du côté où l'on s'en sert : la façade regarde vers l'avant de l'armoire
    la = ici + a.get_actor_forward_vector() * 110.0 + unreal.Vector(0, 0, 100)
    pion.set_actor_location(la, False, True)
    vers = unreal.MathLibrary.find_look_at_rotation(la + unreal.Vector(0, 0, 60), ici + unreal.Vector(0, 0, 90))
    unreal.GameplayStatics.get_player_controller(monde, 0).set_control_rotation(vers)
    log("armoire en %s, joueur en %s" % (ici, la))


def autour(recul, cap):
    """Une caméra à hauteur d'épaule, derrière le joueur (cap 0) ou sur son côté"""
    def f(monde):
        pion = unreal.GameplayStatics.get_player_pawn(monde, 0)
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        r = pion.get_actor_rotation()
        d = unreal.MathLibrary.get_forward_vector(unreal.Rotator(0.0, 0.0, r.yaw + cap))
        ou = pion.get_actor_location() - d * recul + unreal.Vector(0, 0, 95)
        cam = unreal.GameplayStatics.get_actor_of_class(monde, unreal.CameraActor)
        if not cam:
            unreal.SystemLibrary.execute_console_command(monde, "summon /Script/Engine.CameraActor")
            cam = unreal.GameplayStatics.get_actor_of_class(monde, unreal.CameraActor)
        if not cam:
            log("pas de caméra")
            return
        cam.set_actor_location(ou, False, True)
        cam.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(ou, pion.get_actor_location() + unreal.Vector(0, 0, 50)), True)
        pc.set_view_target_with_blend(cam)
    return f


PLAN = [
    (6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 2")), (1.5, c("HotPoint.Lobby.Onglet 0")), (1.0, photo("jouer (profil d'essai, tel que laissé)")),
    (0.3, c("HotPoint.Lobby.Onglet 3")), (1.0, photo("marché (profil d'essai)")),
    (0.3, c("HotPoint.Lobby.Onglet 4")), (1.0, photo("garage (profil d'essai)")),
    (0.3, c("HotPoint.Carriere.Exemple")), (1.0, c("HotPoint.Lobby.Onglet 5 0")), (1.0, photo("carrière : Lieutenant")), (0.3, c("HotPoint.Lobby.Onglet 5 5")), (1.0, photo("prochains articles : Lieutenant")),
    (0.3, c("HotPoint.Lobby.Onglet 0")), (0.5, c("HotPoint.Lobby.Demander pret 1")),
    (25.0, armoire), (2.0, armoire), (1.5, photo("en ville : devant l'armoire")),
    (0.5, autour(150.0, 0.0)), (0.6, photo("barrettes de dos")), (0.4, autour(110.0, 60.0)), (0.6, photo("barrettes de côté")), (0.4, autour(110.0, -60.0)), (0.6, photo("barrettes, autre côté")),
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
