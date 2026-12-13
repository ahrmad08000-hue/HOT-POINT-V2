# Session Joueur (TJ1, 16/11) : SONDE d'un client de l'essai « serveur dedie + 2 clients », LES RAFALES TENUES ET LA CADENCE JUGEE PAR LE SERVEUR.
#   ./Tools/joueur/essai_serveur_dedie.ps1 -Deroule rafales -Retard 100 -Pertes 1 -Dossier dedie_rafales [-TirModele]
#   python -I -B Tools/joueur/bilan_rafales.py dedie_rafales
# Constat du 16/11 : en tir tenu au fusil d'assaut (9 balles par seconde) a 100 ms de retard, notre controle de cadence refuse
# 1 a 2 tirs sur 30. Cette sonde tire 5 chargeurs entiers en tir tenu (le sac du kit de depart contient 120 balles : 4 recharges),
# la recharge automatique du pack entre deux. Le serveur ecrit chaque tir juge (HotPoint.JoueurPack.JournalReseau) ; le bilan
# rejoue ces arrivees avec plusieurs tailles de seau pour choisir la plus petite qui ne refuse aucun tir honnete.
# Client 2 : ne fait rien.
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


def composant(pion):
    return pion.get_component_by_class(unreal.load_class(None, MAIN))


def etats(pion):
    try:
        texte = composant(pion).get_editor_property("GameplayTagsContainer").export_text()
    except Exception:
        return []
    return sorted(x.replace("CharacterStates.", "") for x in re.findall(r'TagName="([^"]+)"', texte) if "Effects." not in x and "SkillTree" not in x)


def munitions(pion):
    try:
        comp = composant(pion)
        i = comp.get_editor_property("WeaponInHandsIndex")
        armes = comp.get_editor_property("Weapons")
        if isinstance(i, int) and 0 <= i < len(armes):
            champs = re.findall(r"(\w*(?:ammo|quantity|clip)\w*?)_\d+_[0-9A-F]{32}=(-?[0-9.]+)", armes[i].export_text(), re.I)
            return ";".join("%s=%s" % (c, v) for c, v in champs)[:160] + " ; MaxNumberOfBullets=%s" % comp.get_editor_property("MaxNumberOfBullets")
    except Exception as e:
        return "illisible (%s)" % str(e)[:60]
    return "pas d'arme en main"


def dire(texte):
    return lambda monde, pc: log(texte)


def point(texte):
    return lambda monde, pc: log("%s : munitions du joueur %s ; etats %s" % (texte, munitions(pc.get_controlled_pawn()), etats(pc.get_controlled_pawn())))


def joueurs(monde):
    classe = unreal.load_class(None, PERSO)
    return unreal.GameplayStatics.get_all_actors_of_class(monde, classe) if classe else []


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


def regarder_les_facades(monde, pc):
    cap = lire_serveur(r"voie libre sur 40 m, cap (-?[0-9.]+)\)")
    etat["cap"] = ((cap if cap is not None else pc.get_control_rotation().yaw) + 90.0) % 360.0
    pc.set_control_rotation(unreal.Rotator(0.0, 0.0, etat["cap"]))


def redresser(monde, pc):
    pc.set_control_rotation(unreal.Rotator(0.0, 0.0, etat["cap"]))


def vrai(monde, pc):
    etat["depuis"] = time.monotonic()


def trois_tirs(nom):
    return [(0.3, redresser), (0.3, point("[%s] avant les 3 tirs de controle" % nom)), (0.4, console(TIR)), (0.8, console(TIR)), (0.8, console(TIR)), (0.8, point("[%s] apres les 3 tirs de controle" % nom))]


def remise_a_neuf():
    # une recharge voulue, simple, pour repartir d'un chargeur plein des deux cotes
    return [(0.5, touche("R")), (3.8, redresser), (0.2, point("chargeur remis a neuf"))]


PLAN = [(13.0, regarder_les_facades), (0.0, vrai), (0.3, console("HotPoint.JoueurPack.JournalReseau 3")), (0.3, console("HotPoint.JoueurPack.Arme 0")), (3.0, redresser)]
for _n in range(1, 6):
    PLAN += [(0.5, dire("[rafale] %d : chargeur entier en tir tenu" % _n)), (0.2, touche("LeftMouseButton", "tenir")), (4.6, touche("LeftMouseButton", "lacher")),
             (0.2, point("[rafale %d] tir lache" % _n)), (4.6, point("[rafale %d] apres la recharge automatique" % _n)), (0.2, redresser)]
PLAN += [(1.0, dire("fin des mesures"))]
# dossier « ...pistolet... » (08/12) : le pistolet (emplacement 1) clique a sa cadence, un coup toutes les 0,31 s, deux chargeurs entiers
if "pistolet" in (_m.group(1) if _m else ""):
    PLAN = [(13.0, regarder_les_facades), (0.0, vrai), (0.3, console("HotPoint.JoueurPack.JournalReseau 3")), (0.3, console("HotPoint.JoueurPack.Arme 1")), (3.0, redresser)]
    for _n in range(1, 3):
        PLAN += [(0.5, point("[pistolet %d] avant" % _n))] + [(0.31, console(TIR))] * 12 + [(0.8, point("[pistolet %d] apres 12 clics" % _n))] + remise_a_neuf()
    PLAN += [(1.0, dire("fin des mesures"))]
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
        d, h = lire_serveur(r"t\+0 a l'heure du serveur ([0-9.]+)"), heure_serveur(monde)
        if d is None or h is None:
            return
        etat["t0"] = d
        etat["plan"] = list(PLAN if ROLE == "client1" else PLAN_CLIENT2)
        etat["cumul"] = etat["plan"][0][0]
        etat["restant"] = etat["cumul"] - (h - d)
        log("DEPART : mon pion = %s ; %d etapes, %.0f s" % (p.get_name(), len(etat["plan"]), sum(a for a, _ in etat["plan"])))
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
