# 08.10 et 08.35 (04/12, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », VOL d'une voiture garee.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule vol -Retard 100 -Pertes 1 -Dossier dedie_vol
# Le serveur (JournalReseau 13) : t+5 le 1er POLICIER, le 2e VOLEUR ; t+10 le policier a 1,2 m d'une voiture garee, le voleur a 5 m.
#   POLICIER : regarde la voiture : aucune invite ; t+13 tient E 4 s (rien) ; t+18 tricheur : monter sans verifier (refuse : camp).
#   VOLEUR   : s'approche ; t+22 tricheur : monter sans tenir (refuse : maintien) ; t+24 tient E jusqu'au vol (volee).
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
FIN = 44.0
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "releve": 0.0, "role": None}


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
    v = voiture(monde, moi)
    if v is None:
        return
    if t >= 10.0 and t >= etat["releve"]:
        etat["releve"] = t + 0.5
        log("t+%.1f VU moi %s : invite voiture '%s' ; distance a la voiture %.0f ; voiture de moi %s" % (t, moi.get_name(), sonde("invite_voiture_de", moi),
            distance(moi, v), sonde("voiture_de", moi)))
        r = v.get_actor_rotation()
        log("t+%.1f VOITURE vue par moi : %s assiette %.1f roulis %.1f deg, vitesse %.0f km/h, z %.0f" % (t, v.get_name(), r.pitch, r.roll,
            v.get_velocity().length() * 0.036, v.get_actor_location().z))
    if etat["role"] == "POLICIER":
        regarder(pc, moi, v, -40.0)
        if t >= 12.5 and une_fois("p_pol"):
            photo(monde, t, "policier : face a la voiture garee, aucune invite")
        if t >= 13.0 and une_fois("e_pol"):
            cmd(monde, "HotPoint.JoueurPack.Touche E tenir")
            log("t+%.1f POLICIER : je tiens E sur la voiture garee" % t)
        if t >= 17.0 and une_fois("e_pol0"):
            cmd(monde, "HotPoint.JoueurPack.Touche E lacher")
            log("t+%.1f POLICIER : je lache E ; voiture de moi %s" % (t, sonde("voiture_de", moi)))
        if t >= 18.0 and une_fois("triche_pol"):
            cmd(monde, "HotPoint.Voiture.TricheMonter")
            log("t+%.1f POLICIER TRICHEUR : monter sans verifier (le serveur doit refuser : camp)" % t)
    elif etat["role"] == "VOLEUR":
        if t >= 12.0 and distance(moi, v) > 250.0 and t < 24.0:
            p = v.get_actor_location() - moi.get_actor_location()
            moi.add_movement_input(unreal.Vector(p.x, p.y, 0.0), 1.0, False)
            return
        regarder(pc, moi, v, -40.0)
        if t >= 22.0 and une_fois("triche_vol"):
            cmd(monde, "HotPoint.Voiture.TricheMonter")
            log("t+%.1f VOLEUR TRICHEUR : monter dans la garee sans tenir E (le serveur doit refuser : maintien)" % t)
        if t >= 23.5 and une_fois("p_vol"):
            photo(monde, t, "voleur : invite voler")
        if t >= 24.0 and une_fois("e_vol"):
            cmd(monde, "HotPoint.JoueurPack.Touche E tenir")
            log("t+%.1f VOLEUR : je tiens E (invite '%s')" % (t, sonde("invite_voiture_de", moi)))
        if t >= 25.0 and une_fois("p_barre"):
            photo(monde, t, "voleur : barre du vol")
        # au volant, le pion tenu par le joueur est la voiture elle-meme (le corps est range) : les deux cas comptent
        if (sonde("voiture_de", moi) or "Voiture" in moi.get_class().get_name()) and une_fois("au_volant"):
            log("t+%.1f VOLEUR : AU VOLANT apres %.2f s de maintien" % (t, t - 24.0))
            cmd(monde, "HotPoint.JoueurPack.Touche E lacher")
        # 06/12 : le voleur repart avec la voiture volee (gaz 3 s), puis un envoi de touches hors bornes (08.21)
        if t >= 33.0 and une_fois("gaz"):
            cmd(monde, "HotPoint.JoueurPack.Touche W tenir")
            log("t+%.1f VOLEUR : gaz tenu" % t)
        if t >= 36.0 and une_fois("gaz_fin"):
            cmd(monde, "HotPoint.JoueurPack.Touche W lacher")
            cmd(monde, "HotPoint.Voiture.TricheEntrees")
            log("t+%.1f VOLEUR : gaz lache, touches hors bornes envoyees" % t)
        if t >= 32.0 and une_fois("p_volant"):
            photo(monde, t, "voleur : au volant de la voiture volee")
    if t >= FIN and une_fois("fin"):
        log("t+%.1f fin des mesures" % t)
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(monde, "quit")


def voiture(monde, moi):
    classe = unreal.load_class(None, "/Script/HotPoint.HotPointVoiture")
    if classe is None:
        return None
    vs = unreal.GameplayStatics.get_all_actors_of_class(monde, classe)
    return min(vs, key=lambda x: distance(moi, x)) if vs else None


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
