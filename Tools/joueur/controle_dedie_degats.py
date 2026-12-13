# 08.5 a 08.8 (03/12, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », DEGATS DES VOITURES.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule degats -Retard 100 -Pertes 1 -Dossier dedie_degats
#   python -I -B Tools\joueur\bilan_degats.py dedie_degats
# Le serveur (JournalReseau 9) : t+5 le 1er VOLEUR RECHERCHE, le 2e POLICIER ; t+10 le voleur a cote d'une voiture garee ; t+22 a t+24
# trois chocs (40, 70, 110 km/h) ; t+38 un choc a 110 : moteur casse.
#   VOLEUR   : t+12,5 il vole la voiture (E tenue 2,7 s) ; t+31 un peu de gaz (0,6 s) puis frein ; t+40 gaz tenu 3 s (la voiture doit rester
#              arretee) ; t+45 il descend (E).
#   POLICIER : t+26 il tire 10 balles sur la voiture du recherche ; t+48 tricheur : il demande au serveur de monter dans l'epave (refuse).
# Les deux ecrivent chaque demi-seconde les degats visibles de la voiture vus chez eux.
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
FIN = 52.0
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
        if nom == "visibles_de":
            return unreal.HotPointDegatsVoiture.visibles_de(*args)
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


def la_voiture(monde, moi):
    classe = unreal.HotPointVoiture.static_class()
    vs = unreal.GameplayStatics.get_all_actors_of_class(monde, classe)
    return min(vs, key=lambda v: distance(v, moi)) if vs else None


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
    if t >= 11.0 and etat["role"] is None:
        camp = sonde("camp_de", moi)
        etat["role"] = "VOLEUR" if camp == 2 else ("POLICIER" if camp == 1 else None)
        if etat["role"]:
            log("t+%.1f MON ROLE : %s (camp %s)" % (t, etat["role"], camp))
    if etat["role"] is None:
        return
    voleur = moi if etat["role"] == "VOLEUR" else autre
    if etat.get("voiture") is None and t >= 11.5:
        etat["voiture"] = la_voiture(monde, voleur)
        log("t+%.1f la voiture : %s" % (t, etat["voiture"].get_name() if etat["voiture"] else "aucune"))
    v = etat.get("voiture")
    if v is not None and t >= 12.0 and t >= etat["releve"]:
        etat["releve"] = t + 0.5
        log("t+%.1f VU voiture %s : visibles '%s' ; vitesse %.1f km/h ; distance %.0f" % (t, v.get_name(), sonde("visibles_de", v), v.get_velocity().length() * 0.036, distance(moi, v)))
    if etat["role"] == "VOLEUR":
        voleur_pas(monde, t, pc, moi, v)
    else:
        policier_pas(monde, t, pc, moi, v)
    if t >= FIN and une_fois("fin"):
        log("t+%.1f fin des mesures" % t)
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(monde, "quit")


def voleur_pas(monde, t, pc, moi, v):
    # avant de monter : il regarde la voiture et s'en approche (comme la sonde de la voiture)
    if v is not None and t < 14.6:
        regarder(pc, moi, v, -20.0)
        if distance(moi, v) > 250.0:
            d = v.get_actor_location() - moi.get_actor_location()
            moi.add_movement_input(unreal.Vector(d.x, d.y, 0.0), 1.0, False)
    if t >= 15.0 and une_fois("monte"):
        log("t+%.1f VOLEUR : au volant ? voiture conduite par mon controleur : %s" % (t, v.get_owner().get_name() if v and v.get_owner() else "?"))
    for (cle, quand, c) in (("e1", 12.5, "HotPoint.JoueurPack.Touche E tenir"), ("e0", 15.2, "HotPoint.JoueurPack.Touche E lacher"),
                            ("w1", 31.0, "HotPoint.JoueurPack.Touche W tenir"), ("w0", 31.6, "HotPoint.JoueurPack.Touche W lacher"),
                            ("s1", 31.7, "HotPoint.JoueurPack.Touche SpaceBar tenir"), ("s0", 34.5, "HotPoint.JoueurPack.Touche SpaceBar lacher"),
                            ("W1", 40.0, "HotPoint.JoueurPack.Touche W tenir"), ("W0", 43.0, "HotPoint.JoueurPack.Touche W lacher"),
                            ("sortie", 45.0, "HotPoint.JoueurPack.Touche E")):
        if t >= quand and une_fois(cle):
            cmd(monde, c)
            log("t+%.1f VOLEUR : %s" % (t, c))
    if t >= 41.5 and une_fois("p_panne"):
        photo(monde, t, "voleur : gaz tenu, moteur casse")
    # Le policier sera refusé dès le contrôle du camp. L'ancien conducteur
    # remplit cette condition et permet de vérifier séparément la panne.
    if t >= 47.0 and une_fois("retour_epave"):
        cmd(monde, "HotPoint.Voiture.TricheMonter")
        log("t+%.1f VOLEUR : demande de retour dans l'epave" % t)


def policier_pas(monde, t, pc, moi, v):
    if v is None:
        return
    if t >= 25.0 and t < 31.0:
        regarder(pc, moi, v, 0.0)
    if t >= 25.0 and une_fois("visee"):
        cmd(monde, "HotPoint.JoueurPack.Touche RightMouseButton tenir")
    if t >= 31.0 and une_fois("visee0"):
        cmd(monde, "HotPoint.JoueurPack.Touche RightMouseButton lacher")
    n = etat.setdefault("balles", 0)
    if t >= 26.0 and n < 10 and t >= etat.get("prochain", 0.0):
        cmd(monde, TIR)
        etat["balles"] = n + 1
        etat["prochain"] = t + 0.35
        log("t+%.1f POLICIER : balle %d sur la voiture (%.0f cm)" % (t, n + 1, distance(moi, v)))
    if t >= 46.0 and une_fois("p_epave"):
        photo(monde, t, "policier : l'epave")
    if t >= 48.0 and une_fois("triche"):
        cmd(monde, "HotPoint.Voiture.TricheMonter")
        log("t+%.1f POLICIER TRICHEUR : demande de monter dans l'epave (le serveur doit refuser)" % t)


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
