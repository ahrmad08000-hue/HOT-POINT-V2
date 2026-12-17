# 02.6 a 02.9 (30/11 soir, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », A TERRE.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule aterre -Retard 100 -Pertes 1 -Dossier dedie_aterre -ExtraServeur "HotPoint.Sante.AgonieS 90"
#   python -I -B Tools\joueur\bilan_aterre.py dedie_aterre
# Le serveur (JournalReseau 7) : t+5 deux voleurs ; t+10 poses a 6 m ; t+14 le 1er A TERRE ; t+40 le 2e POLICIER et le 1er de nouveau
# a terre ; t+66 le policier pose a 20 m. Chaque client trouve son role (a terre a t+15 = la VICTIME, sinon le SAUVETEUR) :
#   VICTIME   : t+16 a t+22 il tient l'avance (il rampe) ; t+17 il tire (refuse : a terre) ; t+18 tricheur : abandon trop tot (refuse) ;
#               t+62 tricheur : abandon pres du policier (refuse) ; t+68 il tient X (honnete) : mort ; retour 5 s plus tard.
#   SAUVETEUR : il regarde ; t+23 il s'approche (< 1,3 m), voit l'invite, tient E 2 s puis lache (coupee), puis tient E (relevee a 5 s) ;
#               t+44 POLICIER : tricheur, il envoie une releve sur la victime (refusee : pas du meme camp).
# Les deux ecrivent chaque demi-seconde ce qu'ils voient de la victime (place, etat, geste, borne, corps) ; captures « shot showui ».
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
FIN = 105.0  # Mort vers 71 s, écran de retour puis arrivée du témoin.
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "releve": 0.0, "role": None, "etape": None, "etape_t": 0.0}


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
        if nom in ("invite_de", "geste_de", "corps_visible_de", "borne_de", "cache_de", "pas_bornes_de"):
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
    if h is not None and h - etat["t0"] >= FIN and (moi is None or autre is None):
        log("ABANDON : les deux personnages ne sont pas revenus en fin de mesure")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        return
    if h is None or moi is None or autre is None:
        return
    t = h - etat["t0"]
    if t < 0:
        return
    if une_fois("arme"):
        cmd(monde, "HotPoint.JoueurPack.Arme 0")
    if t >= 15.0 and etat["role"] is None:
        etat["role"] = "VICTIME" if sonde("etat_sante_de", moi) == 1 else ("SAUVETEUR" if sonde("etat_sante_de", autre) == 1 else None)
        if etat["role"]:
            log("t+%.1f MON ROLE : %s" % (t, etat["role"]))
    victime = moi if etat["role"] == "VICTIME" else autre
    if t >= 12.0 and t >= etat["releve"]:
        etat["releve"] = t + 0.5
        p = victime.get_actor_location()
        log("t+%.1f VU victime %s : place (%.0f ; %.0f) ; etat %s ; sante %s ; geste '%s' ; borne %s ; pas bornes %s ; corps %s ; cachee %s ; camp moi %s ; invite chez moi '%s' ; distance %.0f" % (
            t, victime.get_name(), p.x, p.y, sonde("etat_sante_de", victime), sonde("sante_de", victime), sonde("geste_de", victime), sonde("borne_de", victime), sonde("pas_bornes_de", victime),
            sonde("corps_visible_de", victime), sonde("cache_de", victime), sonde("camp_de", moi), sonde("invite_de", moi), distance(moi, autre)))
    if etat["role"] == "VICTIME":
        victime_pas(monde, t, pc, moi, autre)
    elif etat["role"] == "SAUVETEUR":
        sauveteur_pas(monde, t, pc, moi, autre)
    if t >= FIN and une_fois("fin"):
        log("t+%.1f fin des mesures" % t)
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        # Le lanceur attend les deux fins. Une sortie immédiate enlèverait
        # le témoin chez l'autre joueur avant sa dernière mesure.


def victime_pas(monde, t, pc, moi, autre):
    if t >= 15.3 and une_fois("p_chute"):
        photo(monde, t, "victime : chute (sa vue)")
    if 16.0 <= t < 22.0:
        moi.add_movement_input(moi.get_actor_forward_vector(), 1.0, False)
    if t >= 17.0 and une_fois("tir"):
        cmd(monde, TIR)
        log("t+%.1f VICTIME : je tire a terre (le serveur doit refuser)" % t)
    if t >= 18.0 and une_fois("triche1"):
        cmd(monde, "HotPoint.ATerre.Triche abandon")
        log("t+%.1f VICTIME TRICHEUR : abandon a 4 s (le serveur doit refuser : trop tot)" % t)
    if t >= 19.5 and une_fois("p_rampe"):
        photo(monde, t, "victime : rampe, bandeau a terre")
    if t >= 29.0 and une_fois("p_releve"):
        photo(monde, t, "victime : un allie me releve")
    if t >= 62.0 and une_fois("triche2"):
        cmd(monde, "HotPoint.ATerre.Triche abandon")
        log("t+%.1f VICTIME TRICHEUR : abandon pres du policier (%.0f cm ; le serveur doit refuser)" % (t, distance(moi, autre)))
    if t >= 67.5 and une_fois("p_x"):
        photo(monde, t, "victime : invite X abandonner")
    if t >= 68.0 and une_fois("x"):
        cmd(monde, "HotPoint.ATerre.ToucheX 1")
        log("t+%.1f VICTIME : je tiens X (policier a %.0f cm) ; invite '%s'" % (t, distance(moi, autre), sonde("invite_de", moi)))
    if t >= 69.5 and une_fois("p_xbarre"):
        photo(monde, t, "victime : abandon en cours")
    if t >= 72.0 and une_fois("x0"):
        cmd(monde, "HotPoint.ATerre.ToucheX 0")
    if t >= 73.0 and une_fois("p_mort"):
        photo(monde, t, "victime : hors de combat")
    if t >= 80.0 and une_fois("p_reserve"):
        photo(monde, t, "victime : ecran Retour en jeu")
    if t >= 96.0 and une_fois("p_retour"):
        photo(monde, t, "victime : revenu")


def sauveteur_pas(monde, t, pc, moi, autre):
    if t < 23.0:
        regarder(pc, moi, autre, -60.0)
        if t >= 15.0 and une_fois("p_chute"):
            photo(monde, t, "sauveteur : la victime tombe")
        if t >= 20.0 and une_fois("p_rampe"):
            photo(monde, t, "sauveteur : la victime rampe")
        return
    if t < 40.0:
        regarder(pc, moi, autre, -60.0)
        if distance(moi, autre) > 130.0 and etat["etape"] is None:
            v = autre.get_actor_location() - moi.get_actor_location()
            moi.add_movement_input(unreal.Vector(v.x, v.y, 0.0), 1.0, False)
            return
        if etat["etape"] is None:
            etat["etape"], etat["etape_t"] = "invite", t
            photo(monde, t, "sauveteur : invite relever")
        elif etat["etape"] == "invite" and t >= etat["etape_t"] + 1.0:
            # Laisser la capture finir avant de chronométrer la touche.
            etat["etape"], etat["etape_t"] = "court", t
            log("t+%.1f SAUVETEUR : a %.0f cm ; invite '%s' ; je tiens E 2 s" % (t, distance(moi, autre), sonde("invite_de", moi)))
            cmd(monde, "HotPoint.ATerre.ToucheE 1")
        elif etat["etape"] == "court" and t >= etat["etape_t"] + 2.0:
            cmd(monde, "HotPoint.ATerre.ToucheE 0")
            etat["etape"], etat["etape_t"] = "pause", t
            log("t+%.1f SAUVETEUR : je lache E (la releve doit etre coupee)" % t)
        elif etat["etape"] == "pause" and t >= etat["etape_t"] + 1.0:
            cmd(monde, "HotPoint.ATerre.ToucheE 1")
            etat["etape"], etat["etape_t"] = "long", t
            log("t+%.1f SAUVETEUR : je tiens E jusqu'au bout" % t)
        elif etat["etape"] == "long" and t >= etat["etape_t"] + 2.5 and une_fois("p_barre"):
            photo(monde, t, "sauveteur : barre de releve")
        elif etat["etape"] == "long" and t >= etat["etape_t"] + 7.0 and une_fois("lache"):
            cmd(monde, "HotPoint.ATerre.ToucheE 0")
            log("t+%.1f SAUVETEUR : je lache E ; victime etat %s sante %s" % (t, sonde("etat_sante_de", autre), sonde("sante_de", autre)))
        return
    regarder(pc, moi, autre, -60.0)
    if t >= 44.0 and une_fois("triche"):
        cmd(monde, "HotPoint.ATerre.Triche releve")
        log("t+%.1f POLICIER TRICHEUR : releve de la victime (camp moi %s ; le serveur doit refuser)" % (t, sonde("camp_de", moi)))
    if t >= 74.0 and une_fois("p_corps"):
        photo(monde, t, "policier : le corps de la victime")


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
