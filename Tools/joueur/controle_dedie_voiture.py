# Session Joueur (TJ1, 15/11, point e2) : SONDE d'un client de l'essai « serveur dedie + 2 clients », deroule de la VOITURE.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule voiture -Dossier dedie_voiture      (bilan : bilan_voiture.ps1)
# Le serveur (HotPoint.JoueurPack.JournalReseau 2) pose a t+10 le client 1 a 1,2 m d'une voiture garee a la voie libre, le client 2 a 5 m.
# Client 1 : t+13 regarde la voiture ; t+14 tient E 2,6 s (vol) ; puis, en temps VRAI depuis sa montee : 3 s de gaz, 2 s de frein,
#            2 s de frein a main, E (descend), fusil, releve ; remonte (un appui), 4 s de gaz, E en roulant (saut), releve ; fin.
# Client 2 : regarde : deux fois par seconde, ce qu'il voit du joueur 1 (cache ? ou ?) et de la voiture (ou, vitesse, conduite par qui).
# L'heure du serveur vue par un client avance par bonds quand le PC est charge : apres le depart, les attentes sont en temps vrai.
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
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "plan": None, "i": 0, "depuis": None, "voiture": None, "moi": None, "vu": 0.0, "lignes": 0}


def log(t):
    unreal.log_warning("TJ1 RESEAU %s : %s" % (ROLE, t))


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def joueurs(monde):
    classe = unreal.load_class(None, PERSO)
    return sorted(unreal.GameplayStatics.get_all_actors_of_class(monde, classe), key=lambda a: a.get_name()) if classe else []


def voitures(monde):
    return [a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Pawn) if a.get_class().get_name() == "HotPointVoiture"]


def cache(a):
    """« cache » ou « visible », tel que CETTE machine le voit (propriete repliquee de l acteur)."""
    try:
        return "cache" if a.get_editor_property("hidden") else "visible"
    except Exception:
        return "inconnu"


def heure_serveur(monde):
    gs = unreal.GameplayStatics.get_game_state(monde)
    return gs.get_server_world_time_seconds() if gs else None


def depart_du_serveur():
    try:
        with open(JOURNAL_SERVEUR, "rb") as f:
            f.seek(0, 2)
            f.seek(max(0, f.tell() - 400000))
            texte = f.read().decode("utf-8", "ignore")
    except OSError:
        return None
    m = re.findall(r"t\+0 a l'heure du serveur ([0-9.]+)", texte)
    return float(m[-1]) if m else None


def decrire(nom):
    def f(monde, pc):
        p = pc.get_controlled_pawn()
        moi, v = etat["moi"], etat["voiture"]
        conduite = unreal.HotPointPackJoueur.voiture_de(moi) if moi else None
        log("%s | pion de mon controleur %s | je conduis %s | mon personnage %s, a %.1f m de la voiture | voiture a %.0f km/h en (%.0f ; %.0f) | notre sante %s | vue sur %s" % (
            nom, p.get_class().get_name() if p else None, conduite.get_name() if conduite else "rien", cache(moi),
            (moi.get_actor_location() - v.get_actor_location()).length() / 100.0 if (moi and v) else -1.0, v.get_velocity().length() * 0.036 if v else -1.0,
            v.get_actor_location().x if v else 0.0, v.get_actor_location().y if v else 0.0, unreal.HotPointPackJoueur.sante_de(moi) if moi else None,
            pc.get_view_target().get_name() if pc.get_view_target() else None))
        cmd(monde, "shot showui")
    return f


def console(c):
    return lambda monde, pc: cmd(monde, c)


def regarder_voiture(monde, pc):
    moi = etat["moi"]
    proches = sorted(voitures(monde), key=lambda a: (a.get_actor_location() - moi.get_actor_location()).length())
    if not proches:
        log("AUCUNE voiture chez moi")
        return
    etat["voiture"] = proches[0]
    oeil = moi.get_actor_location() + unreal.Vector(0.0, 0.0, 60.0)
    pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(oeil, proches[0].get_actor_location()))
    log("je regarde %s, a %.1f m" % (proches[0].get_name(), (proches[0].get_actor_location() - moi.get_actor_location()).length() / 100.0))


def vrai(monde, pc):
    """A partir d'ici le plan avance en temps vrai."""
    etat["depuis"] = time.monotonic()


# (attente en secondes depuis l'etape d'avant, action) ; les trois premieres attentes sont comptees a l'heure du serveur (t+13, t+14...)
PLAN_CLIENT1 = [
    (13.0, regarder_voiture), (0.8, decrire("a pied, devant la voiture garee")),
    (0.2, console("HotPoint.JoueurPack.Touche E tenir")), (0.0, vrai),
    (2.6, console("HotPoint.JoueurPack.Touche E lacher")),
    (1.4, decrire("4 s apres le debut de E : au volant ?")),
    (0.2, console("HotPoint.JoueurPack.Touche W tenir")), (1.2, decrire("apres 1,2 s de gaz")),
    (0.1, console("HotPoint.JoueurPack.Touche W lacher")), (0.1, console("HotPoint.JoueurPack.Chaleur client1 apres le vol de la voiture")),
    (0.1, console("HotPoint.JoueurPack.Touche S tenir")), (2.0, console("HotPoint.JoueurPack.Touche S lacher")),
    (0.1, console("HotPoint.JoueurPack.Touche SpaceBar tenir")), (2.0, console("HotPoint.JoueurPack.Touche SpaceBar lacher")),
    (0.5, decrire("voiture freinee")),
    (0.3, console("HotPoint.JoueurPack.Touche E")),
    (2.5, decrire("2,5 s apres E au volant : descendu ?")),
    (0.2, console("HotPoint.JoueurPack.Arme 0")), (2.5, decrire("2,5 s apres avoir demande le fusil")),
    (0.2, regarder_voiture), (0.8, console("HotPoint.JoueurPack.Touche E")),
    (2.5, decrire("2,5 s apres un appui sur E : au volant ?")),
    (0.2, console("HotPoint.JoueurPack.Touche W tenir")), (2.0, decrire("en roulant")),
    (0.1, console("HotPoint.JoueurPack.Touche E")), (0.1, console("HotPoint.JoueurPack.Touche W lacher")),
    (3.0, decrire("3 s apres E en roulant : saute ?")),
    (2.0, decrire("5 s apres le saut")),
]
PLAN_CLIENT2 = [(13.0, lambda monde, pc: log("je regarde")), (0.0, vrai), (44.0, decrire("fin, vu par celui qui regarde"))]


def observer(monde, pc, dt):
    """Deux fois par seconde : ce que CETTE machine voit du joueur 1 et de la voiture qu'il conduit (ou de la plus proche de lui)."""
    etat["vu"] -= dt
    if etat["vu"] > 0.0 or etat["lignes"] > 120:
        return
    etat["vu"] = 0.5
    # l'AUTRE joueur (les noms ne sont pas les memes d'une machine a l'autre : chez chacun, son propre joueur s'appelle « _0 »)
    js = [j for j in joueurs(monde) if j != etat["moi"]]
    if not js:
        return
    j1 = js[0]
    v = unreal.HotPointPackJoueur.voiture_de(j1)
    quoi = "CONDUIT"
    if v is None:
        proches = sorted(voitures(monde), key=lambda a: (a.get_actor_location() - j1.get_actor_location()).length())
        v = proches[0] if proches else None
        quoi = "a pied, voiture la plus proche"
    etat["lignes"] += 1
    log("VU : %s %s, personnage %s en (%.0f ; %.0f ; %.0f) ; %s %s en (%.0f ; %.0f), %.0f km/h" % (
        j1.get_name(), quoi, cache(j1), j1.get_actor_location().x, j1.get_actor_location().y, j1.get_actor_location().z,
        "voiture", v.get_name() if v else None, v.get_actor_location().x if v else 0.0, v.get_actor_location().y if v else 0.0, v.get_velocity().length() * 0.036 if v else -1.0))


def pas(monde, dt):
    etat["duree"] += dt
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    p = pc.get_controlled_pawn() if pc else None
    if etat["t0"] is None:
        etat["attente"] -= dt
        if etat["attente"] <= 0:
            etat["attente"] = 5.0
            log("attente : %d joueur(s) du pack dans le monde, mon pion = %s, apres %.0f s" % (len(joueurs(monde)), p.get_name() if p else None, etat["duree"]))
        if etat["duree"] > 600.0:
            log("ABANDON : jamais deux joueurs en 10 minutes")
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")
            return
        if p is None or len(joueurs(monde)) < 2:
            return
        d, h = depart_du_serveur(), heure_serveur(monde)
        if d is None or h is None:
            return
        etat["t0"] = d
        etat["moi"] = p
        etat["plan"] = list(PLAN_CLIENT1 if ROLE == "client1" else PLAN_CLIENT2)
        etat["restant"] = etat["plan"][0][0]
        log("DEPART : mon pion = %s ; heure du serveur %.1f, t+0 a %.1f (dans %.1f s)" % (p.get_name(), h, d, d - h))
        return
    if ROLE == "client2":
        observer(monde, pc, dt)
    # l'horloge du plan : l'heure du serveur jusqu'a l'etape « vrai », le temps vrai ensuite
    if etat["depuis"] is None:
        t = heure_serveur(monde) - etat["t0"]
        etat["restant"] = etat["cumul"] - t if "cumul" in etat else etat["plan"][0][0] - t
    else:
        maintenant = time.monotonic()
        etat["restant"] -= maintenant - etat["depuis"]
        etat["depuis"] = maintenant
    while etat["i"] < len(etat["plan"]) and etat["restant"] <= 0.0:
        attente, action = etat["plan"][etat["i"]]
        etat["i"] += 1
        action(monde, pc)
        if etat["i"] < len(etat["plan"]):
            suivante = etat["plan"][etat["i"]][0]
            if etat["depuis"] is None:
                etat["cumul"] = etat.get("cumul", etat["plan"][0][0]) + suivante
                etat["restant"] = etat["cumul"] - (heure_serveur(monde) - etat["t0"])
            else:
                etat["restant"] += suivante
    if etat["i"] >= len(etat["plan"]) and "fin" not in etat["fait"]:
        etat["fait"].add("fin")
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
