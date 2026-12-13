# 02.2 (30/11, session Developpement) : SONDE d'un client de l'essai « serveur dedie + 2 clients », UNE SEULE VIE.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule unevie -Retard 100 -Pertes 1 -Dossier dedie_unevie -ExtraServeur "HotPoint.Sante.AgonieS 8"
#   python -I -B Tools\joueur\bilan_unevie.py dedie_unevie
# Client 1 (le tireur, 100 ms et 1 % de pertes) vise l'autre joueur et tire au coup par coup jusqu'a le voir A TERRE, puis tire encore
# 3 balles (un corps a terre ne prend plus rien). Client 2 (la cible) : a terre, il essaie de partir (marche avant tenue) et de tirer.
# Les deux ecrivent chaque seconde ce qu'ils voient des deux joueurs : notre sante, son etat (0 debout, 1 a terre, 2 mort), la vie de
# la base, ses etats (jamais « Global.Dead »), la place et le mode de deplacement.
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
MAIN = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"
TIR = "HotPoint.JoueurPack.Touche LeftMouseButton"
FIN_MAX = 95.0
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "tirs": 0, "prochain": 12.0, "a_terre": None, "mort": None,
        "revenu": None, "apres": 0, "releve": 0.0, "fin": None}


def log(t):
    unreal.log_warning("TJ1 RESEAU %s : %s" % (ROLE, t))


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def composant(pion):
    classe = unreal.load_class(None, MAIN)
    return pion.get_component_by_class(classe) if pion and classe else None


def etats(pion):
    try:
        texte = composant(pion).get_editor_property("GameplayTagsContainer").export_text()
    except Exception:
        return []
    return sorted(x.replace("CharacterStates.", "") for x in re.findall(r'TagName="([^"]+)"', texte) if "Effects." not in x and "SkillTree" not in x)


def lire(o, nom):
    try:
        return o.get_editor_property(nom)
    except Exception:
        return None


def joueurs(monde):
    classe = unreal.load_class(None, PERSO)
    return sorted(unreal.GameplayStatics.get_all_actors_of_class(monde, classe), key=lambda a: a.get_name()) if classe else []


def moi_et_autre(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    moi = pc.get_controlled_pawn() if pc else None
    autres = [j for j in joueurs(monde) if j != moi]
    return pc, moi, (autres[0] if autres else None)


def etat_sante(pion):
    try:
        return unreal.HotPointPackJoueur.etat_sante_de(pion)
    except Exception:
        return None


def sante(pion):
    try:
        v = unreal.HotPointPackJoueur.sante_de(pion)
    except Exception:
        return None
    return v if v >= 0 else None


def mode(pion):
    cm = lire(pion, "character_movement")
    m = lire(cm, "movement_mode") if cm else None
    return str(m).replace("MovementMode.", "") if m is not None else "?"


def releve(pion):
    p = pion.get_actor_location()
    return "sante %s ; etat %s ; vie de la base %s ; etats %s ; place (%.0f %.0f %.0f) ; deplacement %s" % (
        sante(pion), etat_sante(pion), lire(composant(pion), "Health"), etats(pion), p.x, p.y, p.z, mode(pion))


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


def regarder(pc, moi, autre):
    cible = autre.get_actor_location()
    try:
        depart = pc.get_editor_property("player_camera_manager").get_camera_location()
    except Exception:
        depart = moi.get_actor_location()
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(depart, unreal.Vector(cible.x, cible.y, cible.z + 15.0)))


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
            log("attente : %d joueur(s) du pack, mon pion = %s, apres %.0f s" % (len(joueurs(monde)), moi.get_name() if moi else None, etat["duree"]))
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
    if h is None or moi is None:
        return
    t = h - etat["t0"]
    if t < 0:
        return
    if autre is None:
        # 10/12 : en partie, le mort revient au point des regles (souvent a plus de 150 m) : il sort du champ reseau du tireur
        # (distance de coupure du moteur), c'est normal ; le tireur le note et finit au lieu de se figer.
        if ROLE == "client1" and etat["a_terre"] is not None and etat["revenu"] is None and une_fois("hors_champ"):
            log("t+%.1f L'AUTRE SORT DU CHAMP RESEAU (%.1f s apres la mise a terre, mort %s)" % (t, t - etat["a_terre"], "vue" if etat["mort"] is not None else "pas vue"))
            etat["fin"] = t + 4.0
        if ROLE != "client1":
            # la cible : son propre retour se voit d'ici, meme loin du tireur
            if t >= etat["releve"]:
                etat["releve"] = t + 1.0
                log("t+%.1f RELEVE MOI %s : %s" % (t, moi.get_name(), releve(moi)))
            if etat["a_terre"] is not None and etat_sante(moi) == 0 and etat["revenu"] is None and (sante(moi) or 0) > 50:
                etat["revenu"] = t
                etat["fin"] = t + 4.0
                log("t+%.1f RETOUR VU (%.1f s apres la mise a terre) : %s" % (t, t - etat["a_terre"], releve(moi)))
        if (etat["fin"] is not None and t >= etat["fin"]) or t >= FIN_MAX:
            if une_fois("fin"):
                log("t+%.1f fin des mesures (%s)" % (t, "retour vu" if etat["revenu"] is not None else "SANS retour vu"))
                log("FINI")
                unreal.unregister_slate_post_tick_callback(etat["h"])
                cmd(monde, "quit")
        return
    if une_fois("arme"):
        cmd(monde, "HotPoint.JoueurPack.JournalReseau 3")
        cmd(monde, "HotPoint.JoueurPack.Arme 0")
    # releve chaque seconde, des deux joueurs, vu d'ici
    if t >= 3.0 and t >= etat["releve"]:
        etat["releve"] = t + 1.0
        for nom, p in (("MOI", moi), ("L'AUTRE", autre)):
            log("t+%.1f RELEVE %s %s : %s" % (t, nom, p.get_name(), releve(p)))
    e_autre, e_moi = etat_sante(autre), etat_sante(moi)
    if ROLE == "client1":
        if e_autre == 1 and etat["a_terre"] is None:
            etat["a_terre"] = t
            log("t+%.1f JE VOIS L'AUTRE A TERRE apres %d tirs : %s" % (t, etat["tirs"], releve(autre)))
        # la phase de tir (apres la pose des deux joueurs sur la chaussee par le serveur, a t+10) : coup par coup, en visant le torse, jusqu'a le voir a terre ; recharge tous les 28 tirs
        if etat["a_terre"] is None and t >= 12.0 and etat["tirs"] < 90:
            regarder(pc, moi, autre)
            if t >= etat["prochain"]:
                etat["tirs"] += 1
                cmd(monde, TIR)
                etat["prochain"] = t + (3.8 if etat["tirs"] % 28 == 0 else 0.3)
                if etat["tirs"] % 28 == 0:
                    cmd(monde, "HotPoint.JoueurPack.Touche R")
        # 3 balles sur le corps a terre
        if etat["a_terre"] is not None and etat["apres"] < 3 and t >= etat["a_terre"] + 0.8 + 0.4 * etat["apres"] and e_autre == 1:
            regarder(pc, moi, autre)
            etat["apres"] += 1
            cmd(monde, TIR)
            log("t+%.1f balle %d sur le corps a terre" % (t, etat["apres"]))
    else:
        if e_moi == 1:
            if etat["a_terre"] is None:
                etat["a_terre"] = t
                log("t+%.1f JE SUIS A TERRE : %s" % (t, releve(moi)))
            # il essaie de partir (marche avant tenue) et, une fois, de tirer
            moi.add_movement_input(moi.get_actor_forward_vector(), 1.0, False)
            if t >= etat["a_terre"] + 1.5 and une_fois("tir_a_terre"):
                cmd(monde, TIR)
                log("t+%.1f j'essaie de tirer a terre" % t)
            if t >= etat["a_terre"] + 3.0 and une_fois("place_3s"):
                log("t+%.1f A TERRE depuis 3 s, j'essaie de partir depuis le debut : %s" % (t, releve(moi)))
    # la suite, vue des deux cotes : mort, puis retour
    cible = autre if ROLE == "client1" else moi
    ec = etat_sante(cible)
    if etat["a_terre"] is not None and ec == 2 and etat["mort"] is None:
        etat["mort"] = t
        log("t+%.1f MORT VUE (%.1f s apres la mise a terre) : %s" % (t, t - etat["a_terre"], releve(cible)))
    if etat["a_terre"] is not None and ec == 0 and etat["revenu"] is None and (sante(cible) or 0) > 50:
        etat["revenu"] = t
        etat["fin"] = t + 4.0
        log("t+%.1f RETOUR VU (%.1f s apres la mise a terre) : %s" % (t, t - etat["a_terre"], releve(cible)))
    if (etat["fin"] is not None and t >= etat["fin"]) or t >= FIN_MAX:
        if une_fois("fin"):
            log("t+%.1f fin des mesures (%s)" % (t, "retour vu" if etat["revenu"] is not None else "SANS retour vu"))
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
