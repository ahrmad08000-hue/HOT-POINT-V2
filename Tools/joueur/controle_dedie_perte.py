# 02.22 (04/12, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », PERTE de ce qu'on porte.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule perte -Retard 100 -Pertes 1 -Dossier dedie_perte
#   python -I -B Tools\joueur\bilan_perte.py dedie_perte
# Le serveur (JournalReseau 12) charge le voleur, le tue (t+15), le recharge, l'arrete (t+32), puis tue le policier (t+44). Chaque client
# ecrit chaque seconde ce qu'il voit de son sac et de celui de l'autre (contenu : proprietaire seul) ; captures « shot showui ».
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
FIN = 86.5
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
    # 10/12 : en partie, le retour se fait au point des regles (souvent a plus de 150 m) : l'autre sort du champ reseau
    # (distance de coupure du moteur), c'est normal ; la sonde continue sans lui au lieu de se figer.
    if h is None or moi is None:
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
    if t >= 7.0 and t >= etat["releve"]:
        etat["releve"] = t + 1.0
        if autre is None:
            log("t+%.1f VU moi %s : %s ; l'autre hors du champ reseau" % (t, moi.get_name(), sonde("sac_vu_de", moi)))
        else:
            log("t+%.1f VU moi %s : %s ; l'autre %s : %s" % (t, moi.get_name(), sonde("sac_vu_de", moi), autre.get_name(), sonde("sac_vu_de", autre)))
    if etat["role"] == "VOLEUR":
        if autre is not None:
            regarder(pc, moi, autre)
        for quand, nom in ((10.0, "voleur : charge, gilet"), (38.0, "voleur : revenu apres la mort"), (68.0, "voleur : revenu apres l'arrestation")):
            if t >= quand and une_fois("p%d" % quand):
                photo(monde, t, nom)
    elif etat["role"] == "POLICIER":
        for quand, nom in ((18.0, "policier : le corps et le sac tombe"), (85.0, "policier : revenu, armoire")):
            if t >= quand and une_fois("p%d" % quand):
                photo(monde, t, nom)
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
