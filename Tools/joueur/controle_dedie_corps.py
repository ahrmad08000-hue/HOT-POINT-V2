# Session Joueur (TJ1, 16/11) : SONDE d'un client de l'essai « serveur dedie + 2 clients », BANC D'ESSAI DU SAUT (partie A, le pack).
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule corps -Retard 100 -Dossier dedie_corps      (bilan : bilan_corps.ps1 -Dossier dedie_corps)
# Le serveur (HotPoint.JoueurPack.JournalReseau 3) pose a t+10 le client 1 sur une chaussee libre, le client 2 derriere lui.
# Client 1 (le sauteur, celui qui a le retard) : pour chaque reglage de Data/Corps.csv : 3 sauts sur place, 1 saut en courant, demi-tour.
# Client 2 : regarde. Le code du jeu ecrit chaque saut sur chaque machine (lignes « TJ1 CORPS (serveur | son joueur | un autre joueur) : SAUT »)
# et le moteur ecrit chaque correction du serveur (« LogNetPlayerMovement », p.NetShowCorrections 1).
# Apres le depart, les attentes sont en temps vrai (l'heure du serveur vue par un client avance par bonds).
# Depuis la cadence de l'animation en l'air (16/11) : le client 2 vise le sauteur (champ de vision serre) et le photographie pendant
# certains sauts (le 1er de chaque reglage, et le saut en courant de « cible ») : « TJ1 IMAGES : image N | saut ... vu par l'autre joueur ».
# Planche : planche_saut.ps1 -Dossier dedie_corps -Journal journal_client2.log -Large 520 -Haut 860 -Pas 1 -Colonnes 8
import os
import re
import time

import unreal

LIGNE = unreal.SystemLibrary.get_command_line()
ROLE = "client2" if "-TJ1Role=client2" in LIGNE else "client1"
_m = re.search(r"-TJ1Dossier=(\S+)", LIGNE)
JOURNAL_SERVEUR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude", "TJ1", _m.group(1) if _m else "dedie", "journal_dedie.log")
VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
PERSO = "/Game/RPG_Engine/Character/Blueprints/BP_RPG_Character.BP_RPG_Character_C"
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "plan": None, "i": 0, "depuis": None, "cap": None,
        "saut": 0, "en_l_air": False, "sol": None, "serie": None, "n": 0}
# les sauts du client 1, dans l'ordre de son plan : 3 sur place puis 1 en courant, pour chaque reglage
# (le tout premier saut est fait avec le reglage du depart, avant tout choix)
SAUTS = {1: "saut sur place, reglage du depart", 2: "saut sur place, d origine", 5: "saut en courant, d origine", 10: "saut sur place, cible",
         13: "saut en courant, cible"}
PAS_IMAGE = 0.07


def log(t):
    unreal.log_warning("TJ1 RESEAU %s : %s" % (ROLE, t))


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def console(c):
    return lambda monde, pc: cmd(monde, c)


def touche(nom, mot=""):
    return console(("HotPoint.JoueurPack.Touche %s %s" % (nom, mot)).strip())


def dire(texte):
    return lambda monde, pc: log(texte)


def joueurs(monde):
    classe = unreal.load_class(None, PERSO)
    return unreal.GameplayStatics.get_all_actors_of_class(monde, classe) if classe else []


def heure_serveur(monde):
    gs = unreal.GameplayStatics.get_game_state(monde)
    return gs.get_server_world_time_seconds() if gs else None


def depart_du_serveur():
    try:
        with open(JOURNAL_SERVEUR, "rb") as f:
            f.seek(0, 2)
            f.seek(max(0, f.tell() - 400000))
            texte = f.read().decode("utf-8", "ignore")
    except OSError:
        return None
    m = re.findall(r"t\+0 a l'heure du serveur ([0-9.]+)", texte)
    return float(m[-1]) if m else None


def cap_du_serveur():
    """Le cap de la chaussee libre, ecrit par le serveur quand il pose le sauteur."""
    try:
        with open(JOURNAL_SERVEUR, "rb") as f:
            texte = f.read().decode("utf-8", "ignore")
    except OSError:
        return None
    m = re.findall(r"voie libre sur 40 m, cap (-?[0-9.]+)\)", texte)
    return float(m[-1]) if m else None


def regarder_la_voie(monde, pc):
    cap = cap_du_serveur()
    etat["cap"] = cap if cap is not None else pc.get_control_rotation().yaw
    pc.set_control_rotation(unreal.Rotator(0.0, 0.0, etat["cap"]))
    log("cap de la voie libre : %s" % ("%.0f" % cap if cap is not None else "INCONNU (le serveur ne l'a pas ecrit)"))


def demi_tour(monde, pc):
    etat["cap"] = (etat["cap"] + 180.0) % 360.0
    pc.set_control_rotation(unreal.Rotator(0.0, 0.0, etat["cap"]))


def vrai(monde, pc):
    etat["depuis"] = time.monotonic()


def regarder_le_sauteur(monde, pc, dt):
    """Client 2 : vise l'autre joueur (a hauteur fixe au-dessus du sol : le saut se voit) et le photographie pendant les sauts choisis."""
    moi = pc.get_controlled_pawn()
    autres = [j for j in joueurs(monde) if j != moi]
    if not autres:
        return
    lui = autres[0]
    place = lui.get_actor_location()
    en_l_air = lui.get_movement_component().is_falling()
    if not en_l_air or etat["sol"] is None:
        etat["sol"] = place.z
    cam = pc.player_camera_manager.get_camera_location()
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(cam, unreal.Vector(place.x, place.y, etat["sol"] + 50.0)))
    if "zoom" not in etat["fait"]:
        etat["fait"].add("zoom")
        cmd(monde, "fov 20")
        log("je vise le sauteur %s a %.0f m" % (lui.get_name(), (place - cam).length() / 100.0))
    if en_l_air and not etat["en_l_air"]:
        etat["saut"] += 1
        nom = SAUTS.get(etat["saut"])
        log("saut n %d vu (%s), champ de vision %.0f" % (etat["saut"], nom or "pas photographie", pc.player_camera_manager.get_fov_angle()))
        if nom:
            etat["serie"] = {"nom": nom + ", vu par l autre joueur", "reste": 20, "attente": 0.0, "t": 0.0}
    etat["en_l_air"] = en_l_air
    s = etat["serie"]
    if s is not None:
        s["attente"] -= dt
        if s["attente"] <= 0.0:
            s["attente"] += PAS_IMAGE
            etat["n"] += 1
            unreal.log_warning("TJ1 IMAGES : image %d | %s | %.2f s | hauteur %.0f cm | vitesse verticale %.0f cm/s" % (
                etat["n"], s["nom"], s["t"], place.z - etat["sol"], lui.get_velocity().z))
            cmd(monde, "shot showui")
            s["reste"] -= 1
            if s["reste"] <= 0:
                etat["serie"] = None
        s["t"] += dt


def mesures(n, nom):
    return [
        (0.5, console("HotPoint.JoueurPack.Corps %d %s" % (n, nom))), (1.5, dire("[%s] trois sauts sur place" % nom)),
        (0.1, touche("SpaceBar")), (2.2, touche("SpaceBar")), (2.2, touche("SpaceBar")),
        (2.2, dire("[%s] saut en courant" % nom)), (0.1, touche("W", "tenir")), (1.0, touche("SpaceBar")), (1.6, touche("W", "lacher")),
        (1.0, demi_tour), (0.5, dire("[%s] fini" % nom)),
    ]


PLAN_CLIENT1 = [(13.0, regarder_la_voie), (0.0, vrai), (0.5, dire("[par defaut] un saut avec le reglage du depart")), (0.1, touche("SpaceBar")), (2.4, dire("[par defaut] fini"))] + mesures(0, "d origine") + mesures(1, "entre-deux") + mesures(2, "cible") + [
    (0.5, console("HotPoint.JoueurPack.Corps 0 retour")), (1.5, dire("fin des mesures")),
]
PLAN_CLIENT2 = [(13.0, dire("je regarde")), (0.0, vrai), (49.5, dire("fin, vu par celui qui regarde"))]


def pas(monde, dt):
    etat["duree"] += dt
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    p = pc.get_controlled_pawn() if pc else None
    if etat["t0"] is None:
        etat["attente"] -= dt
        if etat["attente"] <= 0:
            etat["attente"] = 5.0
            log("attente : %d joueur(s) du pack dans le monde, mon pion = %s, apres %.0f s" % (len(joueurs(monde)), p.get_name() if p else None, etat["duree"]))
        if etat["duree"] > 600.0:
            log("ABANDON : jamais deux joueurs en 10 minutes")
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")
            return
        if p is None or len(joueurs(monde)) < 2:
            return
        d, h = depart_du_serveur(), heure_serveur(monde)
        if d is None or h is None:
            return
        etat["t0"] = d
        etat["plan"] = list(PLAN_CLIENT1 if ROLE == "client1" else PLAN_CLIENT2)
        etat["cumul"] = etat["plan"][0][0]
        etat["restant"] = etat["cumul"] - (h - d)
        log("DEPART : mon pion = %s ; heure du serveur %.1f, t+0 a %.1f (dans %.1f s)" % (p.get_name(), h, d, d - h))
        return
    if ROLE == "client2" and etat["depuis"] is not None and pc is not None and p is not None:
        regarder_le_sauteur(monde, pc, dt)
    if etat["depuis"] is None:
        etat["restant"] = etat["cumul"] - (heure_serveur(monde) - etat["t0"])
    else:
        maintenant = time.monotonic()
        etat["restant"] -= maintenant - etat["depuis"]
        etat["depuis"] = maintenant
    while etat["i"] < len(etat["plan"]) and etat["restant"] <= 0.0:
        attente, action = etat["plan"][etat["i"]]
        etat["i"] += 1
        action(monde, pc)
        if etat["i"] < len(etat["plan"]):
            suivante = etat["plan"][etat["i"]][0]
            if etat["depuis"] is None:
                etat["cumul"] += suivante
                etat["restant"] = etat["cumul"] - (heure_serveur(monde) - etat["t0"])
            else:
                etat["restant"] += suivante
    if etat["i"] >= len(etat["plan"]) and "fin" not in etat["fait"]:
        etat["fait"].add("fin")
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(monde, "quit")


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None:
        return
    try:
        pas(monde, dt)
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 4:
            unreal.log_error("TJ1 RESEAU %s : erreur : %s" % (ROLE, e))
        if etat["erreurs"] > 40:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
