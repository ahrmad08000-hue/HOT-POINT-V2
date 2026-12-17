# Session Joueur (TJ1, 16/11) : SONDE d'un client de l'essai « serveur dedie + 2 clients », LA DISPERSION DU MODELE D'ARME.
#   .\Tools\joueur\essai_serveur_dedie.ps1 -Deroule dispersion -Retard 100 -Dossier dedie_dispersion
#   python -I -B Tools\joueur\bilan_dispersion.py dedie_dispersion
# Le serveur (HotPoint.JoueurPack.JournalReseau 3) pose a t+10 le client 1 sur une chaussee libre, le client 2 plus loin.
# Client 1 (le tireur, celui qui a le retard), fusil d'assaut, regard perpendiculaire a la chaussee (il tire vers les facades) :
#   phase 1 « hanche immobile »   : 30 tirs coup par coup, espaces de 0,8 s (la chaleur est retombee entre deux tirs) ;
#   phase 2 « visee immobile »    : clic droit tenu, 30 rafales de deux balles espacees de 1 s (1re balle : premier tir precis) ;
#   phase 3 « hanche en avancant »: pas de cote tenu (droite puis gauche), 40 tirs espaces de 0,8 s ;
#   phase 4 « en l air »          : 30 sauts, un tir 0,40 s apres l'appui ;
#   une recharge entre les series (le chargeur du serveur doit suivre).
# Le code du jeu ecrit chaque tir chez le joueur et chez le serveur (lignes « TIR MODELE », HotPoint.JoueurPack.JournalReseau).
# Client 2 : ne fait rien. Apres le depart, les attentes sont en temps vrai.
import os
import re
import time

import unreal

LIGNE = unreal.SystemLibrary.get_command_line()
ROLE = "client2" if "-TJ1Role=client2" in LIGNE else "client1"
_m = re.search(r"-TJ1Dossier=(\S+)", LIGNE)
JOURNAL_SERVEUR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude", "TJ1", _m.group(1) if _m else "dedie", "journal_dedie.log")
VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
PERSO = "/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter.BP_BaseCharacter_C"
etat = {"t0": None, "fait": set(), "erreurs": 0, "attente": 0.0, "duree": 0.0, "plan": None, "i": 0, "depuis": None, "cap": None}
TIR = "HotPoint.JoueurPack.Touche LeftMouseButton"


def log(t):
    unreal.log_warning("TJ1 RESEAU %s : %s" % (ROLE, t))


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def console(c):
    return lambda monde, pc: cmd(monde, c)


def touche(nom, mot=""):
    return console(("HotPoint.JoueurPack.Touche %s %s" % (nom, mot)).strip())


def etats(pion):
    actifs = set()
    if pion and pion.vise_fps():
        actifs.add("Weapons.Aim")
    if pion and pion.recharge_fps():
        actifs.add("Weapons.Reload")
    return actifs


def dire(texte):
    return lambda monde, pc: log(texte)


def dire_etats(texte):
    return lambda monde, pc: log("%s : etats du pack %s, champ de vision %.0f" % (texte, etats(pc.get_controlled_pawn()), pc.player_camera_manager.get_fov_angle()))


def joueurs(monde):
    classe = unreal.load_class(None, PERSO)
    return unreal.GameplayStatics.get_all_actors_of_class(monde, classe) if classe else []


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


def cap_du_serveur():
    try:
        with open(JOURNAL_SERVEUR, "rb") as f:
            texte = f.read().decode("utf-8", "ignore")
    except OSError:
        return None
    m = re.findall(r"voie libre sur 40 m, cap (-?[0-9.]+)\)", texte)
    return float(m[-1]) if m else None


def regarder_les_facades(monde, pc):
    cap = cap_du_serveur()
    etat["cap"] = ((cap if cap is not None else pc.get_control_rotation().yaw) + 90.0) % 360.0
    pc.set_control_rotation(unreal.Rotator(0.0, 0.0, etat["cap"]))
    log("regard perpendiculaire a la voie libre : cap %.0f (%s)" % (etat["cap"], "cap du serveur lu" if cap is not None else "cap du serveur INCONNU"))


def redresser(monde, pc):
    # le recul a monte la visee : on la remet a l'horizontale entre deux series (les tirs suivants partent du meme regard)
    pc.set_control_rotation(unreal.Rotator(0.0, 0.0, etat["cap"]))


def vrai(monde, pc):
    etat["depuis"] = time.monotonic()


def recharger():
    return [(0.5, touche("R")), (3.6, redresser)]


def phase(nom):
    return [(0.6, dire("[phase] " + nom)), (0.1, dire_etats("debut de phase"))]


PLAN = [(13.0, regarder_les_facades), (0.0, vrai), (0.3, console("HotPoint.JoueurPack.JournalReseau 3")), (0.1, console("HotPoint.JoueurPack.TirModele 1")), (0.3, console("HotPoint.JoueurPack.Arme 0")), (3.0, redresser)]
preparation = list(PLAN)
# Le chargeur n'est JAMAIS vide (recharge voulue toutes les 20 balles au plus) : le chargeur vide et sa recharge automatique
# sont mesures a part (controle_dedie_chargeur.py).
# phase 1 : hanche immobile, 30 tirs coup par coup
PLAN += phase("hanche immobile")
PLAN += [(0.8, console(TIR)) for _ in range(15)] + recharger() + [(0.8, console(TIR)) for _ in range(15)] + recharger()
# phase 2 : visee immobile, 30 rafales de deux balles (10, recharge, 10, recharge, 10)
PLAN += phase("visee immobile")
for _bloc in range(3):
    PLAN += [(0.2, touche("RightMouseButton", "tenir")), (1.2, dire_etats("en visee"))]
    for _ in range(10):
        PLAN += [(0.82, touche("LeftMouseButton", "tenir")), (0.18, touche("LeftMouseButton", "lacher"))]
    PLAN += [(0.8, touche("RightMouseButton", "lacher")), (1.0, redresser)] + recharger()
# phase 3 : hanche en avançant, 40 tirs. Le regard est à +90° du cap de la
# route. Partir à gauche vers la voie libre. 3,95 s à 410 cm/s font 16,20 m,
# avant le témoin à 18 m. L'ancien trajet de 9,5 s heurtait les obstacles.
PLAN += phase("hanche en avancant")
for _serie in range(10):
    _sens = "A" if _serie % 2 == 0 else "D"
    PLAN += [(0.3, touche(_sens, "tenir")), (0.6, dire_etats("en avancant"))]
    PLAN += [(0.8, console(TIR)) for _ in range(4)]
    PLAN += [(0.15, touche(_sens, "lacher")), (0.6, redresser)]
    if _serie % 5 == 4:
        PLAN += recharger()
# Les quatre phases demandent 160 coups, le kit en contient 150. Utiliser
# deux dossiers finissant par _sol puis _air sur deux serveurs successifs.
# Saut FPSMULTI d'environ 0,55 s au même niveau. Conserver la mesure en vol à 0,40 s.
dossier = _m.group(1) if _m else ""
if dossier.endswith("_air"):
    PLAN = preparation
if not dossier.endswith("_sol"):
    PLAN += phase("en l air")
    for _bloc in range(2):
        for _ in range(15):
            PLAN += [(1.5, touche("SpaceBar")), (0.40, console(TIR))]
        PLAN += [(1.5, redresser)] + recharger()
PLAN += [(1.0, redresser), (0.5, dire("fin des mesures"))]
PLAN_CLIENT2 = [(13.0, dire("je ne fais rien")), (0.0, vrai), (sum(a for a, _ in PLAN[2:]) + 3.0, dire("fin"))]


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
        etat["plan"] = list(PLAN if ROLE == "client1" else PLAN_CLIENT2)
        etat["cumul"] = etat["plan"][0][0]
        etat["restant"] = etat["cumul"] - (h - d)
        log("DEPART : mon pion = %s ; heure du serveur %.1f, t+0 a %.1f (dans %.1f s) ; %d etapes, %.0f s" % (p.get_name(), h, d, d - h, len(etat["plan"]), sum(a for a, _ in etat["plan"])))
        return
    if etat["depuis"] is None:
        etat["restant"] = etat["cumul"] - (heure_serveur(monde) - etat["t0"])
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
                etat["cumul"] += suivante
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
