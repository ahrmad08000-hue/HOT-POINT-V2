# 02.12 a 02.14 (03/12, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », MENOTTES.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule menottes -Retard 100 -Pertes 1 -Dossier dedie_menottes
#   python -I -B Tools\joueur\bilan_menottes.py dedie_menottes
# Le serveur (JournalReseau 8) : t+5 le 1er VOLEUR RECHERCHE, le 2e POLICIER ; t+10 poses a 6 m ; t+14 le voleur A TERRE ; t+38 le policier
# devient voleur ; t+50 il redevient policier et le voleur est de nouveau a terre. Chaque client trouve son role a t+15 (a terre = VICTIME) :
#   POLICIER : t+12,5 tricheur : menottes sur le voleur debout (refusees) ; il s'approche, tient E 2 s puis lache (coupees), puis tient E
#              (menotte a 8 s) ; voleur a t+38 : il delivre (E, 5 s) ; t+46 tricheur (voleur) : menottes (refusees) ; policier a t+50 :
#              menotte de nouveau ; t+64 tricheur : delivrance par un policier (refusee).
#   VICTIME  : t+13 tricheur : menottes sur le policier (refusees) ; menotte : tricheur « se rendre » trop tot (refuse) ; 2e fois menotte,
#              apres 31 s il tient X 3,5 s : arrestation confirmee, vie perdue, retour.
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
FIN = 128.0
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "releve": 0.0, "role": None, "etape": None, "etape_t": 0.0, "menotte_t": None, "n_menotte": 0, "arr_avant": 0}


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
    # 10/12 : en partie, l'arrete revient au point des regles (souvent a plus de 150 m) : l'autre sort du champ reseau
    # (distance de coupure du moteur), c'est normal ; la sonde continue sans lui au lieu de se figer.
    if h is None or moi is None:
        return
    t = h - etat["t0"]
    if autre is None:
        if t >= etat["releve"]:
            etat["releve"] = t + 0.5
            log("t+%.1f VU l'autre hors du champ reseau ; moi : arrestation %s ; sante %s" % (t, sonde("arrestation_de", moi), sonde("sante_de", moi)))
        if etat["role"] == "VICTIME":
            victime_pas(monde, t, pc, moi, autre)
        if t >= FIN and une_fois("fin"):
            log("t+%.1f fin des mesures" % t)
            log("FINI")
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")
        return
    if t < 0:
        return
    if une_fois("arme"):
        cmd(monde, "HotPoint.JoueurPack.Arme 0")
    if t >= 15.0 and etat["role"] is None:
        etat["role"] = "VICTIME" if sonde("etat_sante_de", moi) == 1 else ("POLICIER" if sonde("etat_sante_de", autre) == 1 else None)
        if etat["role"]:
            log("t+%.1f MON ROLE : %s" % (t, etat["role"]))
    victime = moi if etat["role"] == "VICTIME" else autre
    if t >= 12.0 and t >= etat["releve"]:
        etat["releve"] = t + 0.5
        log("t+%.1f VU victime %s : arrestation %s ; etat %s ; sante %s ; geste '%s' ; cachee %s ; camp moi %s ; invite chez moi '%s' ; distance %.0f" % (
            t, victime.get_name(), sonde("arrestation_de", victime), sonde("etat_sante_de", victime), sonde("sante_de", victime), sonde("geste_de", victime),
            sonde("cache_de", victime), sonde("camp_de", moi), sonde("invite_de", moi), distance(moi, autre)))
    if etat["role"] is None and t >= 12.5 and une_fois("triche0"):
        # avant les roles : le 1er joueur du serveur est le voleur, mais l'ordre d'arrivee varie : chacun envoie une demande interdite
        cmd(monde, "HotPoint.ATerre.Triche menottes")
        log("t+%.1f TRICHEUR : menottes sur l'autre, debout (camp moi %s ; le serveur doit refuser)" % (t, sonde("camp_de", moi)))
    if etat["role"] == "VICTIME":
        victime_pas(monde, t, pc, moi, autre)
    elif etat["role"] == "POLICIER":
        policier_pas(monde, t, pc, moi, autre)
    if t >= FIN and une_fois("fin"):
        log("t+%.1f fin des mesures" % t)
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(monde, "quit")


def victime_pas(monde, t, pc, moi, autre):
    a = sonde("arrestation_de", moi)
    if a == 2 and etat["arr_avant"] != 2:
        etat["n_menotte"] += 1
        etat["menotte_t"] = t
        log("t+%.1f VICTIME : je suis MENOTTE (%de fois)" % (t, etat["n_menotte"]))
    etat["arr_avant"] = a
    inv = sonde("invite_de", moi)
    if "On te menotte" in inv and une_fois("p_onmenotte"):
        photo(monde, t, "victime : on me menotte")
    if "te délivre" in inv and "peut" not in inv and une_fois("p_delivre"):
        photo(monde, t, "victime : un allie me delivre")
    if etat["n_menotte"] == 1 and a == 2:
        if t >= etat["menotte_t"] + 2.0 and une_fois("p_menotte"):
            photo(monde, t, "victime : menotte, bandeau")
        if t >= etat["menotte_t"] + 3.0 and une_fois("triche_rendre"):
            cmd(monde, "HotPoint.ATerre.Triche serendre")
            log("t+%.1f VICTIME TRICHEUR : se rendre apres 3 s (le serveur doit refuser : trop tot)" % t)
    if etat["n_menotte"] == 2 and etat["menotte_t"] is not None:
        if t >= etat["menotte_t"] + 31.0 and une_fois("p_x"):
            photo(monde, t, "victime : invite X se rendre")
            log("t+%.1f VICTIME : menotte depuis %.1f s ; invite '%s'" % (t, t - etat["menotte_t"], inv))
        if t >= etat["menotte_t"] + 31.5 and une_fois("x"):
            cmd(monde, "HotPoint.ATerre.ToucheX 1")
            log("t+%.1f VICTIME : je tiens X (se rendre)" % t)
        if t >= etat["menotte_t"] + 33.0 and une_fois("p_xbarre"):
            photo(monde, t, "victime : se rendre en cours")
        if t >= etat["menotte_t"] + 35.5 and une_fois("x0"):
            cmd(monde, "HotPoint.ATerre.ToucheX 0")
            log("t+%.1f VICTIME : je lache X ; arrestation %s" % (t, sonde("arrestation_de", moi)))
        if t >= etat["menotte_t"] + 36.5 and une_fois("p_arrete"):
            photo(monde, t, "victime : arrete")
        if t >= etat["menotte_t"] + 60.0 and une_fois("p_retour"):
            photo(monde, t, "victime : revenu")
            log("t+%.1f VICTIME : revenu ? arrestation %s, sante %s, cache %s" % (t, a, sonde("sante_de", moi), sonde("cache_de", moi)))


def tenir_e(monde, t, cle, duree, photo_a, nom_photo):
    """Tient E pendant `duree` s a partir de la 1re image ou ce pas est appele avec cette cle (photo a +photo_a s)"""
    debut = etat.setdefault("e_" + cle, t)
    if t == debut:
        cmd(monde, "HotPoint.ATerre.ToucheE 1")
        log("t+%.1f %s : je tiens E (%s)" % (t, etat["role"], cle))
    if photo_a is not None and t >= debut + photo_a and une_fois("p_" + cle):
        photo(monde, t, nom_photo)
    if t >= debut + duree and une_fois("lache_" + cle):
        cmd(monde, "HotPoint.ATerre.ToucheE 0")
        log("t+%.1f %s : je lache E (%s)" % (t, etat["role"], cle))
        return True
    return t >= debut + duree


def policier_pas(monde, t, pc, moi, autre):
    regarder(pc, moi, autre, -60.0)
    if distance(moi, autre) > 130.0 and t < 38.0:
        v = autre.get_actor_location() - moi.get_actor_location()
        moi.add_movement_input(unreal.Vector(v.x, v.y, 0.0), 1.0, False)
        return
    if t < 38.0:
        if une_fois("p_invite"):
            photo(monde, t, "policier : invite menotter")
            log("t+%.1f POLICIER : a %.0f cm ; invite '%s'" % (t, distance(moi, autre), sonde("invite_de", moi)))
        if not tenir_e(monde, t, "menottes_courtes", 2.0, None, ""):
            return
        if t < etat["e_menottes_courtes"] + 3.0:
            return
        tenir_e(monde, t, "menottes", 8.8, 3.0, "policier : barre des menottes")
        return
    if 39.5 <= t < 46.0:
        if une_fois("log_voleur"):
            log("t+%.1f DELIVREUR (camp moi %s) : invite '%s'" % (t, sonde("camp_de", moi), sonde("invite_de", moi)))
        tenir_e(monde, t, "delivrance", 5.8, 2.5, "delivreur : barre de delivrance")
        return
    if t >= 46.5 and t < 50.0 and une_fois("triche_voleur"):
        cmd(monde, "HotPoint.ATerre.Triche menottes")
        log("t+%.1f TRICHEUR (voleur, camp %s) : menottes sur la victime (le serveur doit refuser)" % (t, sonde("camp_de", moi)))
    if 51.5 <= t < 62.0:
        tenir_e(monde, t, "menottes2", 8.8, None, "")
    if t >= 64.0 and une_fois("triche_police"):
        cmd(monde, "HotPoint.ATerre.Triche delivrance")
        log("t+%.1f POLICIER TRICHEUR : delivrance de la victime (le serveur doit refuser)" % t)
    if t >= 70.0 and une_fois("p_menotte_vu"):
        photo(monde, t, "policier : la victime menottee")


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
