# 02.5 (30/11, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », PRISE DU GILET DE POLICE.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule gilet -Retard 100 -Pertes 1 -Dossier dedie_gilet -ExtraServeur "HotPoint.Sante.AgonieS 60"
#   python -I -B Tools\joueur\bilan_gilet.py dedie_gilet
# Le serveur (JournalReseau 4) fait du 2e joueur un policier (gilet de service), met le voleur a terre a t+14 et le releve a t+24.
# Chaque client lit son camp et joue son role :
#   POLICIER : voleur a terre -> aucune invite chez lui ; il tient E 3 s (rien ne part) ; puis il envoie lui-meme la demande (tricheur) :
#              le serveur doit la refuser (« pas un voleur »).
#   VOLEUR   : apres sa releve, il envoie lui-meme la demande sur le policier debout (tricheur : refus « pas a terre ») ; il l'abat au fusil ;
#              tricheur de 6 m (refus « trop loin ») ; il s'approche, voit l'invite, tient E 2 s et lache (coupee) ; puis tient E (reussie).
# Les deux ecrivent chaque seconde ce qu'ils voient : camp, sante, etat (0 debout, 1 a terre, 2 mort), gilet et bouclier des deux joueurs.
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
FIN_MAX = 120.0
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "releve": 0.0, "tirs": 0, "prochain": 0.0,
        "flic_a_terre": None, "etape": None, "etape_t": 0.0, "fin": None}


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


def appel(nom, *args):
    try:
        return getattr(unreal.HotPointPriseGilet if nom in ("nom_gilet_de", "camp_de", "invite_de") else unreal.HotPointPackJoueur, nom)(*args)
    except Exception:
        return None


def bouclier(p):
    try:
        return unreal.HotPointPackJoueur.gilet_de(p)
    except Exception:
        return None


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
    return ((p.x - q.x) ** 2 + (p.y - q.y) ** 2 + (p.z - q.z) ** 2) ** 0.5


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
    if h is not None and h - etat["t0"] >= FIN_MAX and (moi is None or autre is None):
        log("ABANDON : un joueur hors du champ en fin de mesure")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        return
    if h is None or moi is None or autre is None:
        return
    t = h - etat["t0"]
    if t < 0:
        return
    if une_fois("arme"):
        cmd(monde, "HotPoint.JoueurPack.Arme 0")
    camp = appel("camp_de", moi)
    if t >= 3.0 and t >= etat["releve"]:
        etat["releve"] = t + 1.0
        for nom, p in (("MOI", moi), ("L'AUTRE", autre)):
            log("t+%.1f RELEVE %s %s : camp %s ; sante %s ; etat %s ; gilet '%s' ; bouclier %s ; distance %.0f" % (
                t, nom, p.get_name(), appel("camp_de", p), appel("sante_de", p), appel("etat_sante_de", p), appel("nom_gilet_de", p), bouclier(p), distance(moi, autre)))
    if t < 8.0:
        return
    if une_fois("role"):
        log("t+%.1f MON ROLE : %s" % (t, "POLICIER" if camp == 1 else ("VOLEUR" if camp == 2 else "camp %s" % camp)))
    if camp == 1:
        # le policier : le voleur est a terre de t+14 a t+24
        if 16.0 <= t < 19.0:
            regarder(pc, moi, autre, -40.0)
            if une_fois("flic_e"):
                cmd(monde, "HotPoint.Gilet.ToucheE 1")
                log("t+%.1f POLICIER : je tiens E vers le voleur a terre (etat %s, a %.0f cm)" % (t, appel("etat_sante_de", autre), distance(moi, autre)))
        if t >= 17.5 and une_fois("flic_invite"):
            log("t+%.1f POLICIER : invite chez moi : %s" % (t, "AUCUNE" if not prise_invite(moi) else prise_invite(moi)))
        if t >= 19.0 and une_fois("flic_e_fin"):
            cmd(monde, "HotPoint.Gilet.ToucheE 0")
            cmd(monde, "HotPoint.Gilet.Triche")
            log("t+%.1f POLICIER TRICHEUR : demande envoyee moi-meme sur le voleur a terre" % t)
    elif camp == 2:
        voleur(monde, pc, moi, autre, t)
    flic = autre if camp == 2 else moi
    if etat["fin"] is None and t >= 30.0 and appel("nom_gilet_de", moi if camp == 2 else autre) == "GILET_POLICE_RECUP":
        etat["fin"] = t + 5.0
        log("t+%.1f GILET PRIS VU : voleur '%s', policier '%s'" % (t, appel("nom_gilet_de", moi if camp == 2 else autre), appel("nom_gilet_de", flic)))
    if (etat["fin"] is not None and t >= etat["fin"]) or t >= FIN_MAX:
        if une_fois("fin"):
            cmd(monde, "HotPoint.Gilet.ToucheE 0")
            log("t+%.1f fin des mesures (%s)" % (t, "gilet pris vu" if etat["fin"] is not None else "SANS gilet pris"))
            log("FINI")
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


def prise_invite(moi):
    return appel("invite_de", moi)


def voleur(monde, pc, moi, autre, t):
    e_flic = appel("etat_sante_de", autre)
    if t >= 26.0 and une_fois("triche_debout"):
        cmd(monde, "HotPoint.Gilet.Triche")
        log("t+%.1f VOLEUR TRICHEUR : demande sur le policier DEBOUT (etat %s) a %.0f cm" % (t, e_flic, distance(moi, autre)))
    # abattre le policier : coup par coup, recharge tous les 28 tirs
    if t >= 27.0 and etat["flic_a_terre"] is None:
        if e_flic == 1:
            etat["flic_a_terre"] = t
            log("t+%.1f JE VOIS LE POLICIER A TERRE apres %d tirs, a %.0f cm" % (t, etat["tirs"], distance(moi, autre)))
        elif etat["tirs"] < 120:
            regarder(pc, moi, autre)
            if t >= etat["prochain"]:
                etat["tirs"] += 1
                cmd(monde, TIR)
                etat["prochain"] = t + (3.8 if etat["tirs"] % 28 == 0 else 0.3)
                if etat["tirs"] % 28 == 0:
                    cmd(monde, "HotPoint.JoueurPack.Touche R")
        return
    if etat["flic_a_terre"] is None:
        return
    a = etat["flic_a_terre"]
    if t >= a + 1.0 and une_fois("triche_loin"):
        cmd(monde, "HotPoint.Gilet.Triche")
        log("t+%.1f VOLEUR TRICHEUR : demande de loin (%.0f cm)" % (t, distance(moi, autre)))
    if t < a + 2.0:
        return
    # s'approcher a moins de 1,3 m, en regardant le corps
    regarder(pc, moi, autre, -40.0)
    if distance(moi, autre) > 130.0 and etat["etape"] is None:
        v = autre.get_actor_location() - moi.get_actor_location()
        moi.add_movement_input(unreal.Vector(v.x, v.y, 0.0), 1.0, False)
        return
    if etat["etape"] == "long" and t >= etat["etape_t"] + 2.0 and une_fois("photo_barre"):
        log("t+%.1f CAPTURE gilet barre a mi-chemin ; invite : %s" % (t, prise_invite(moi)))
        cmd(monde, "shot showui")
    if etat["etape"] is None:
        etat["etape"], etat["etape_t"] = "court", t
        log("t+%.1f VOLEUR : a %.0f cm du policier a terre ; invite : %s" % (t, distance(moi, autre), prise_invite(moi)))
        log("t+%.1f CAPTURE gilet invite" % t)
        cmd(monde, "shot showui")
        cmd(monde, "HotPoint.Gilet.ToucheE 1")
        log("t+%.1f VOLEUR : je tiens E (2 s, puis je lache)" % t)
    elif etat["etape"] == "court" and t >= etat["etape_t"] + 2.0:
        cmd(monde, "HotPoint.Gilet.ToucheE 0")
        etat["etape"], etat["etape_t"] = "pause", t
        log("t+%.1f VOLEUR : je lache E ; gilet chez moi '%s'" % (t, appel("nom_gilet_de", moi)))
    elif etat["etape"] == "pause" and t >= etat["etape_t"] + 1.0:
        cmd(monde, "HotPoint.Gilet.ToucheE 1")
        etat["etape"], etat["etape_t"] = "long", t
        log("t+%.1f VOLEUR : je tiens E jusqu'au bout ; invite : %s" % (t, prise_invite(moi)))
    elif etat["etape"] == "long" and t >= etat["etape_t"] + 6.0 and une_fois("lache_long"):
        cmd(monde, "HotPoint.Gilet.ToucheE 0")
        log("t+%.1f VOLEUR : je lache E ; gilet chez moi '%s', chez le policier '%s'" % (t, appel("nom_gilet_de", moi), appel("nom_gilet_de", autre)))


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
