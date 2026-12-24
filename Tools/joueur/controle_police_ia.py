# T37 (24/12) : la police IA en ville, vue par le voleur : un civil blessé secouru, puis la sommation avant le tir. Joueur d'essai seulement :
#   .\Tools\joueur\controle.ps1 -Script controle_police_ia -Dossier t37 -LigneEnPlus "-Lobby"
import json
import time

import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None}


def log(t):
    unreal.log_warning("T37 POLICE : " + t)


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


def rues(monde):
    """Toutes les rues du plan (Saved/Claude/TM3/rues.json, Tools/ville_neuve/navigation.py) sont-elles joignables à pied depuis le départ ?"""
    N = unreal.NavigationSystemV1
    demi = unreal.Vector(300, 300, 400)
    depart = N.project_point_to_navigation(monde, unreal.GameplayStatics.get_player_pawn(monde, 0).get_actor_location(), None, None, demi)
    if depart is None:
        log("RUES : le départ n'est pas sur les chemins")
        return
    hors, coupes, bons, pire = [], [], 0, 0.0
    for nom, x, y, z in json.load(open(unreal.Paths.project_saved_dir() + "Claude/TM3/rues.json", encoding="utf-8")):
        p = N.project_point_to_navigation(monde, unreal.Vector(x, y, z), None, None, demi)
        if p is None:
            hors.append(nom)
            continue
        t = time.perf_counter()
        ch = N.find_path_to_location_synchronously(monde, depart, p)
        pire = max(pire, time.perf_counter() - t)
        if ch is not None and ch.is_valid() and not ch.is_partial():
            bons += 1
        else:
            coupes.append(nom)
    log("RUES : %d joignables, %d hors des chemins %s, %d coupées %s ; recherche la plus longue %.1f ms" % (bons, len(hors), sorted(set(hors)), len(coupes), sorted(set(coupes)), pire * 1000))


def rue(monde):
    """Sur le trottoir de la rue la plus proche, regard dans son axe : rien ne cache la scène"""
    pion = unreal.GameplayStatics.get_player_pawn(monde, 0)
    ici = pion.get_actor_location()
    P = json.load(open(unreal.Paths.project_saved_dir() + "Claude/TM3/rues.json", encoding="utf-8"))
    i = min(range(len(P) - 1), key=lambda k: (P[k][1] - ici.x) ** 2 + (P[k][2] - ici.y) ** 2 if P[k][0] == P[k + 1][0] else 1e18)
    a, b = unreal.Vector(P[i][1], P[i][2], P[i][3]), unreal.Vector(P[i + 1][1], P[i + 1][2], P[i + 1][3])
    pion.set_actor_location(a + unreal.Vector(0, 0, 120), False, True)
    vers = unreal.MathLibrary.find_look_at_rotation(a, b)
    vers.pitch = -4.0
    pion.set_actor_rotation(unreal.Rotator(0, 0, vers.yaw), True)
    unreal.GameplayStatics.get_player_controller(monde, 0).set_control_rotation(vers)
    log("joueur en %s, rue %s, cap %.0f" % (pion.get_actor_location(), P[i][0], vers.yaw))


PLAN = [
    (6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Demander pret 1")),
    (27.0, rues), (0.3, rue), (1.0, c("HotPoint.Police.EssaiIA secours")), (0.8, photo("civil à terre")), (1.5, photo("il y va")), (1.5, photo("le geste")), (1.5, photo("le geste 2")), (2.0, photo("après")), (3.0, photo("après 2")),
    (6.0, c("HotPoint.Police.EssaiIA sommation")), (1.8, photo("le cri")), (0.7, photo("le cri 2")), (0.8, photo("il tire")), (1.5, photo("il tire 2")),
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
