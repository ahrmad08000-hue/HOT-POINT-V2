# 02.17 (30/11, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », TIRS A LA TETE.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule tete -Retard 100 -Pertes 1 -Dossier dedie_tete
#   python -I -B Tools\joueur\bilan_tete.py dedie_tete
# Le serveur (JournalReseau 6) pose les deux joueurs sur une chaussee a 5 m l'un de l'autre. Le client 1 (100 ms, 1 % de pertes) tire au
# fusil, en visee, coup par coup, 8 balles visees a la tete (centre de la sphere de tete) puis 8 au torse ; le client 2 ne bouge pas
# (le serveur donne un gilet de service aux deux : 200 points, la cible reste debout).
# Le serveur juge seul « TETE » ou non et ecrit les degats de chaque balle.
import os
import re

import unreal

LIGNE = unreal.SystemLibrary.get_command_line()
ROLE = "client2" if "-TJ1Role=client2" in LIGNE else "client1"
_m = re.search(r"-TJ1Dossier=(\S+)", LIGNE)
JOURNAL_SERVEUR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude", "TJ1", _m.group(1) if _m else "dedie", "journal_dedie.log")
VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
PERSO = "/Game/RPG_Engine/Character/Blueprints/BP_RPG_Character.BP_RPG_Character_C"
TIR = "HotPoint.JoueurPack.Touche LeftMouseButton"
# hauteur visee au-dessus du centre de la capsule (demi-hauteur 90) : tete = 90 - 13 = 77 ; torse = 25
HAUTEURS = [("TETE", 77.0)] * 8 + [("TORSE", 25.0)] * 8   # en visee (clic droit tenu : dispersion 0,31 deg, 2,7 cm a 5 m)
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "n": 0, "prochain": 13.0}


def log(t):
    unreal.log_warning("TJ1 RESEAU %s : %s" % (ROLE, t))


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def joueurs(monde):
    classe = unreal.load_class(None, PERSO)
    return sorted(unreal.GameplayStatics.get_all_actors_of_class(monde, classe), key=lambda a: a.get_name()) if classe else []


def moi_et_autre(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    moi = pc.get_controlled_pawn() if pc else None
    autres = [j for j in joueurs(monde) if j != moi]
    return pc, moi, (autres[0] if autres else None)


def heure_serveur(monde):
    gs = unreal.GameplayStatics.get_game_state(monde)
    return gs.get_server_world_time_seconds() if gs else None


def lire_serveur(motif):
    try:
        with open(JOURNAL_SERVEUR, "rb") as f:
            f.seek(0, 2)
            f.seek(max(0, f.tell() - 400000))
            texte = f.read().decode("utf-8", "ignore")
    except OSError:
        return None
    m = re.findall(motif, texte)
    return float(m[-1]) if m else None


def regarder(pc, moi, autre, dz):
    cible = autre.get_actor_location()
    try:
        depart = pc.get_editor_property("player_camera_manager").get_camera_location()
    except Exception:
        depart = moi.get_actor_location()
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(depart, unreal.Vector(cible.x, cible.y, cible.z + dz)))


def une_fois(cle):
    if cle in etat["fait"]:
        return False
    etat["fait"].add(cle)
    return True


def pas(monde, dt):
    etat["duree"] += dt
    pc, moi, autre = moi_et_autre(monde)
    if etat["t0"] is None:
        etat["attente"] -= dt
        if etat["attente"] <= 0:
            etat["attente"] = 5.0
            log("attente : %d joueur(s) du pack, apres %.0f s" % (len(joueurs(monde)), etat["duree"]))
        if etat["duree"] > 600.0:
            log("ABANDON : jamais deux joueurs en 10 minutes")
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")
            return
        if moi is None or autre is None:
            return
        d, h = lire_serveur(r"t\+0 a l'heure du serveur ([0-9.]+)"), heure_serveur(monde)
        if d is None or h is None:
            return
        etat["t0"] = d
        log("DEPART : mon pion = %s, l'autre = %s" % (moi.get_name(), autre.get_name()))
        return
    h = heure_serveur(monde)
    if h is None or moi is None or autre is None:
        return
    t = h - etat["t0"]
    if t < 0:
        return
    if une_fois("arme"):
        cmd(monde, "HotPoint.JoueurPack.Arme 0")
    if ROLE == "client1" and t >= 11.0 and une_fois("viser"):
        cmd(monde, "HotPoint.JoueurPack.Touche RightMouseButton tenir")
        log("t+%.1f je vise (clic droit tenu)" % t)
    if ROLE == "client1" and t >= 12.0 and etat["n"] < len(HAUTEURS):
        zone, dz = HAUTEURS[etat["n"]]
        regarder(pc, moi, autre, dz)
        if t >= etat["prochain"]:
            p, q = moi.get_actor_location(), autre.get_actor_location()
            log("t+%.1f BALLE %d visee %s (%.0f cm au-dessus du centre), a %.0f cm" % (t, etat["n"] + 1, zone, dz, ((p.x - q.x) ** 2 + (p.y - q.y) ** 2) ** 0.5))
            cmd(monde, TIR)
            etat["n"] += 1
            etat["prochain"] = t + 0.8
            if etat["n"] in (2, 3, 10):
                etat["photo"] = t + (0.3 if etat["n"] != 3 else 0.5)
    if ROLE == "client1" and etat.get("photo") and t >= etat["photo"]:
        log("t+%.1f CAPTURE tete apres la balle %d" % (t, etat["n"]))
        etat["photo"] = None
        cmd(monde, "shot showui")
    if t >= 28.0 and une_fois("fin"):
        cmd(monde, "HotPoint.JoueurPack.Touche RightMouseButton lacher")
        log("t+%.1f fin des mesures" % t)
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
