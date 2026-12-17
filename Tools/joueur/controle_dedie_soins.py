# 02.16 (30/11, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », SOINS DU JOUEUR DU PACK.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule soins -Retard 100 -Pertes 1 -Dossier dedie_soins
#   python -I -B Tools\joueur\bilan_soins.py dedie_soins
# Le serveur (JournalReseau 5) pose les deux joueurs sur une chaussee (13 m), retire 50 de sante aux deux a t+12 et 30 a t+26.
# Client 1 (100 ms, 1 % de pertes) se soigne : H sante pleine (refus) ; t+14 H (auto-injecteur, en marchant : allure mesuree) ;
# t+20 H (pansement) ; t+28 H puis le client 2 lui tire dessus (coupe) ; t+33 H (pansement jusqu'au bout) ; t+38 H reserve vide (refus).
# Client 2 : tire une balle sur le client 1 a t+29,5.
# Les deux ecrivent chaque seconde la sante et l'etat des soins des deux joueurs.
import os
import re

import unreal

LIGNE = unreal.SystemLibrary.get_command_line()
ROLE = "client2" if "-TJ1Role=client2" in LIGNE else "client1"
_m = re.search(r"-TJ1Dossier=(\S+)", LIGNE)
JOURNAL_SERVEUR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude", "TJ1", _m.group(1) if _m else "dedie", "journal_dedie.log")
VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
PERSO = "/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter.BP_BaseCharacter_C"
TIR = "HotPoint.JoueurPack.Touche LeftMouseButton"
FIN = 44.0
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "releve": 0.0, "pos": None, "pos_t": None}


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


def sante(p):
    try:
        return unreal.HotPointPackJoueur.sante_de(p)
    except Exception:
        return None


def soins(p):
    try:
        return unreal.HotPointSoins.etat_soins_de(p)
    except Exception as e:
        return "? (%s)" % e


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


def regarder(pc, moi, autre, dz=15.0):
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


def allure(moi, t, nom):
    """vitesse a plat mesuree sur la derniere seconde (cm/s)"""
    p = moi.get_actor_location()
    if etat["pos"] is not None and t - etat["pos_t"] >= 1.0:
        d = ((p.x - etat["pos"].x) ** 2 + (p.y - etat["pos"].y) ** 2) ** 0.5
        log("t+%.1f ALLURE %s : %.0f cm/s" % (t, nom, d / (t - etat["pos_t"])))
        etat["pos"], etat["pos_t"] = p, t
    elif etat["pos"] is None:
        etat["pos"], etat["pos_t"] = p, t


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
    if t >= 3.0 and t >= etat["releve"]:
        etat["releve"] = t + 1.0
        for nom, p in (("MOI", moi), ("L'AUTRE", autre)):
            log("t+%.1f RELEVE %s %s : sante %s ; %s" % (t, nom, p.get_name(), sante(p), soins(p)))
    if ROLE == "client1":
        if t >= 11.0 and une_fois("h_plein"):
            cmd(monde, "HotPoint.Soins.H")
            log("t+%.1f TRICHEUR : H sante pleine (sante %s)" % (t, sante(moi)))
        # allure sans soin (t+12 a t+14), puis pendant l'auto-injecteur (t+14,5 a t+16,5) : marche avant tenue
        if 12.0 <= t < 14.0 or 14.5 <= t < 16.8:
            moi.add_movement_input(moi.get_actor_forward_vector(), 1.0, False)
            allure(moi, t, "SANS SOIN" if t < 14.0 else "PENDANT LE SOIN")
        else:
            etat["pos"] = None
        if t >= 13.5 and une_fois("photo_invite"):
            log("t+%.1f CAPTURE soins invite (sante %s)" % (t, sante(moi)))
            cmd(monde, "shot showui")
        if t >= 15.5 and une_fois("photo_barre"):
            log("t+%.1f CAPTURE soins barre (sante %s)" % (t, sante(moi)))
            cmd(monde, "shot showui")
        for (cle, quand, texte) in (("h1", 14.0, "H (sante %s)"), ("h2", 20.0, "H (sante %s)"), ("h3", 28.0, "H avant la balle (sante %s)"),
                                    ("h4", 33.0, "H (sante %s)"), ("h5", 38.0, "TRICHEUR : H reserve vide (sante %s)")):
            if t >= quand and une_fois(cle):
                cmd(monde, "HotPoint.Soins.H")
                log("t+%.1f %s ; %s" % (t, texte % sante(moi), soins(moi)))
    else:
        # Isoler la coupure du soin. Une balle à la hanche peut manquer à 13 m.
        if t >= 28.1 and une_fois("visee"):
            cmd(monde, "HotPoint.JoueurPack.Touche RightMouseButton tenir")
        if 28.1 <= t < 29.6:
            regarder(pc, moi, autre)
        if t >= 30.0 and une_fois("fin_visee"):
            cmd(monde, "HotPoint.JoueurPack.Touche RightMouseButton lacher")
        if t >= 29.5 and une_fois("tir"):
            regarder(pc, moi, autre)
            cmd(monde, TIR)
            log("t+%.1f je tire une balle sur l'autre (sante %s ; %s)" % (t, sante(autre), soins(autre)))
    if t >= FIN and une_fois("fin"):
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
