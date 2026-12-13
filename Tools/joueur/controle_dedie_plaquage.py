# 02.11 (04/12, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », PLAQUAGE.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule plaquage -Retard 100 -Pertes 1 -Dossier dedie_plaquage
#   python -I -B Tools\joueur\bilan_plaquage.py dedie_plaquage
# Le serveur (JournalReseau 11) : t+5 le 1er VOLEUR RECHERCHE, le 2e POLICIER ; t+10 poses a 6 m. Chaque client lit son camp a t+8 :
#   POLICIER : t+12 tricheur : plaquage a 6 m (refuse : trop loin) ; il s'approche et appuie E (court) : plaque ; plaque + 3 s tricheur :
#              2e plaquage (refuse : deja plaque) ; releve + 2 s tricheur : plaquage (refuse : protege) ; releve + 6 s : E court (plaque de
#              nouveau), puis E tenu 8,8 s : menotte depuis le plaquage.
#   VOLEUR   : t+12,5 tricheur : plaquage du policier (refuse : pas un policier) ; plaque : il essaie de fuir (le serveur le tient a 0).
# Les deux ecrivent chaque demi-seconde ce qu'ils voient de la victime ; captures « shot showui ».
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
FIN = 62.0
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "releve": 0.0, "role": None, "arr_avant": 0, "n_plaque": 0, "plaque_t": None, "releve_t": None, "e_t": None}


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


def sonde(nom, *args):
    try:
        if nom in ("invite_de", "geste_de", "corps_visible_de", "borne_de", "cache_de", "pas_bornes_de", "arrestation_de"):
            return getattr(unreal.HotPointATerrePack, nom)(*args)
        if nom == "camp_de":
            return unreal.HotPointPriseGilet.camp_de(*args)
        return getattr(unreal.HotPointPackJoueur, nom)(*args)
    except Exception as e:
        return "?%s" % e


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


def distance(a, b):
    p, q = a.get_actor_location(), b.get_actor_location()
    return ((p.x - q.x) ** 2 + (p.y - q.y) ** 2) ** 0.5


def photo(monde, t, nom):
    log("t+%.1f CAPTURE %s" % (t, nom))
    cmd(monde, "shot showui")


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
    if t >= 8.0 and etat["role"] is None:
        camp = sonde("camp_de", moi)
        etat["role"] = "POLICIER" if camp == 1 else ("VOLEUR" if camp == 2 else None)
        if etat["role"]:
            log("t+%.1f MON ROLE : %s (camp %s)" % (t, etat["role"], camp))
    if etat["role"] is None:
        return
    victime = moi if etat["role"] == "VOLEUR" else autre
    a = sonde("arrestation_de", victime)
    if a == 1 and etat["arr_avant"] != 1:
        etat["n_plaque"] += 1
        etat["plaque_t"] = t
        log("t+%.1f %s : la victime est PLAQUEE (%de fois)" % (t, etat["role"], etat["n_plaque"]))
    if a == 0 and etat["arr_avant"] == 1:
        etat["releve_t"] = t
        log("t+%.1f %s : la victime s'est RELEVEE apres %.1f s" % (t, etat["role"], t - etat["plaque_t"]))
    etat["arr_avant"] = a
    if t >= 12.0 and t >= etat["releve"]:
        etat["releve"] = t + 0.5
        v = victime.get_velocity()
        log("t+%.1f VU victime %s : arrestation %s ; vitesse %.0f ; invite chez moi '%s' ; distance %.0f" % (
            t, victime.get_name(), a, (v.x ** 2 + v.y ** 2) ** 0.5, sonde("invite_de", moi), distance(moi, autre)))
    if etat["role"] == "VOLEUR":
        voleur_pas(monde, t, pc, moi, autre, a)
    else:
        policier_pas(monde, t, pc, moi, autre, a)
    if t >= FIN and une_fois("fin"):
        log("t+%.1f fin des mesures" % t)
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(monde, "quit")


def voleur_pas(monde, t, pc, moi, autre, a):
    if t >= 12.5 and une_fois("triche_voleur"):
        cmd(monde, "HotPoint.ATerre.Triche plaquage")
        log("t+%.1f VOLEUR TRICHEUR : plaquage du policier (le serveur doit refuser : pas un policier)" % t)
    if a == 1:
        # plaque : il essaie de fuir (le serveur le tient immobile)
        v = moi.get_actor_location() - autre.get_actor_location()
        moi.add_movement_input(unreal.Vector(v.x, v.y, 0.0), 1.0, False)
        if etat["n_plaque"] == 1 and t >= etat["plaque_t"] + 2.0 and une_fois("p_plaque"):
            photo(monde, t, "voleur : plaque, bandeau")


def appui_e(monde, t, cle):
    """E court : 0,3 s (un appui par fenetre de 1,5 s, commence dans sa 1re seconde)"""
    if ("e_" + cle) not in etat and t % 1.5 > 1.0:
        return False
    debut = etat.setdefault("e_" + cle, t)
    if t == debut:
        cmd(monde, "HotPoint.ATerre.ToucheE 1")
        log("t+%.1f POLICIER : E (%s) a %.0f cm" % (t, cle, etat.get("dist", -1)))
    if t >= debut + 0.3 and une_fois("lache_" + cle):
        cmd(monde, "HotPoint.ATerre.ToucheE 0")
    return t >= debut + 0.3


def approcher(moi, autre):
    etat["dist"] = distance(moi, autre)
    if etat["dist"] > 110.0:
        v = autre.get_actor_location() - moi.get_actor_location()
        moi.add_movement_input(unreal.Vector(v.x, v.y, 0.0), 1.0, False)
        return False
    return True


def policier_pas(monde, t, pc, moi, autre, a):
    regarder(pc, moi, autre, -20.0)
    if t >= 12.0 and une_fois("triche_loin"):
        cmd(monde, "HotPoint.ATerre.Triche plaquage")
        log("t+%.1f POLICIER TRICHEUR : plaquage a %.0f cm (le serveur doit refuser : trop loin)" % (t, distance(moi, autre)))
        return
    if t < 13.0:
        return
    if etat["n_plaque"] == 0:
        if approcher(moi, autre):
            if une_fois("p_invite"):
                photo(monde, t, "policier : invite plaquer")
                log("t+%.1f POLICIER : a %.0f cm ; invite '%s'" % (t, distance(moi, autre), sonde("invite_de", moi)))
            appui_e(monde, t, "plaquage1_%d" % int(t // 1.5))  # nouvel essai toutes les 1,5 s tant qu'il n'est pas plaque
        return
    if etat["n_plaque"] == 1:
        if a == 1:
            if t >= etat["plaque_t"] + 1.0 and une_fois("p_plaque_vu"):
                photo(monde, t, "policier : le voleur plaque")
            if t >= etat["plaque_t"] + 3.0 and une_fois("triche_deux"):
                cmd(monde, "HotPoint.ATerre.Triche plaquage")
                log("t+%.1f POLICIER TRICHEUR : 2e plaquage pendant le plaquage (le serveur doit refuser)" % t)
            return
        if etat["releve_t"] is None:
            return
        if t >= etat["releve_t"] + 2.0 and une_fois("triche_protege"):
            cmd(monde, "HotPoint.ATerre.Triche plaquage")
            log("t+%.1f POLICIER TRICHEUR : plaquage du protege, releve depuis %.1f s (le serveur doit refuser)" % (t, t - etat["releve_t"]))
        if t >= etat["releve_t"] + 6.0 and approcher(moi, autre):
            appui_e(monde, t, "plaquage2_%d" % int(t // 1.5))
        return
    # 2e plaquage : E tenu 8,8 s pour les menottes (d'abord relacher l'E court du plaquage, sinon la demande ne repart pas)
    if une_fois("lache_avant_menottes"):
        cmd(monde, "HotPoint.ATerre.ToucheE 0")
        return
    if a in (1, 2) and t >= etat["plaque_t"] + 0.6:
        debut = etat.setdefault("e_menottes", t)
        if t == debut:
            cmd(monde, "HotPoint.ATerre.ToucheE 1")
            log("t+%.1f POLICIER : je tiens E (menottes sur le plaque)" % t)
        if t >= debut + 3.0 and une_fois("p_menottes"):
            photo(monde, t, "policier : menottes sur le plaque")
        if t >= debut + 8.8 and une_fois("lache_menottes"):
            cmd(monde, "HotPoint.ATerre.ToucheE 0")
            log("t+%.1f POLICIER : je lache E ; arrestation %s" % (t, a))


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
