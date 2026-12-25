# Porte 1 (24/12) : une machine joue un voleur, du salon au bilan, avec les vraies touches : marche, voiture, braquages, tirs, sortie.
# Elle cherche les pannes (plantage, blocage, images par seconde, memoire) avant la partie du createur. Elle ne juge pas le plaisir.
#   .\Tools\joueur\controle.ps1 -Script controle_porte1 -Dossier porte1 -Images 60 -LimiteMin 60 -LigneEnPlus "-Lobby -P1Vitesse=10 -P1Sortie=640"
#   P1Vitesse : l'horloge de la partie va N fois plus vite (1 : 45 vraies minutes) ; P1Sortie : a cette seconde de partie, il va s'extraire (0 : jamais)
import csv
import ctypes
import random
import re
import unreal

LIGNE = unreal.SystemLibrary.get_command_line()


def option(nom, defaut):
    m = re.search(r"-%s=([\d.]+)" % nom, LIGNE)
    return float(m.group(1)) if m else defaut


VITESSE, SORTIE = option("P1Vitesse", 10.0), option("P1Sortie", 0.0)
VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
with open(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Data/VilleNeuve/Lieux_VilleNeuve.csv", newline="", encoding="utf-8-sig") as _f:
    SORTIES = [(float(r["x_m"]) * 100, float(r["y_m"]) * 100) for r in csv.DictReader(_f) if r["type"] == "EXTRACTION"]
GS = unreal.GameplayStatics
hasard = random.Random(24)
e = {"reel": 0.0, "partie": None, "file": [], "attente": 0.0, "h": None, "images": [], "releve": 0.0, "photos": set(), "tenues": set(), "scene": 0, "erreurs": 0, "sorti": 0.0}


def log(t):
    unreal.log_warning("PORTE1 : " + t)


class Memoire(ctypes.Structure):
    _fields_ = [("cb", ctypes.c_ulong), ("f", ctypes.c_ulong)] + [(n, ctypes.c_size_t) for n in ("pic", "ws", "a", "b", "c", "d", "page", "picpage", "prive")]


def memoire_mo():
    m = Memoire()
    m.cb = ctypes.sizeof(m)
    ctypes.windll.kernel32.GetCurrentProcess.restype = ctypes.c_void_p
    ctypes.windll.kernel32.K32GetProcessMemoryInfo(ctypes.c_void_p(ctypes.windll.kernel32.GetCurrentProcess()), ctypes.byref(m), m.cb)
    return m.prive / 1048576.0


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def touche(nom, mot=""):
    def f(monde):
        if mot == "tenir":
            e["tenues"].add(nom)
        elif mot == "lacher":
            e["tenues"].discard(nom)
        cmd(monde, "HotPoint.JoueurPack.Touche %s %s" % (nom, mot))
    return f


def lacher_tout(monde):
    for t in list(e["tenues"]):
        touche(t, "lacher")(monde)


def photo(nom):
    def f(monde):
        if nom not in e["photos"] and len(e["photos"]) < 26:
            e["photos"].add(nom)
            log("CAPTURE %d %s" % (len(e["photos"]), nom))
            cmd(monde, "shot showui")
    return f


def viser(monde, ou):
    pc, pion = GS.get_player_controller(monde, 0), GS.get_player_pawn(monde, 0)
    if pion:
        pc.set_control_rotation(unreal.MathLibrary.find_look_at_rotation(pion.get_actor_location() + unreal.Vector(0, 0, 64), ou))


def aller(classe, recul, garder=None):
    """Devant une chose de cette classe, tiree au sort ; la vue la suit ensuite"""
    def f(monde):
        e["cible"] = None
        pion = GS.get_player_pawn(monde, 0)
        tous = [a for a in GS.get_all_actors_of_class(monde, getattr(unreal, classe)) if garder is None or garder(a)]
        hasard.shuffle(tous)
        for a in tous[:12]:
            centre, taille = a.get_actor_bounds(True)
            for cote in ((a.get_actor_forward_vector(), 1.0), (a.get_actor_right_vector(), 1.0), (a.get_actor_right_vector(), -1.0)):
                d = cote[0] * cote[1]
                ou = centre + d * recul
                ou.z = centre.z - taille.z + 110.0
                if pion.set_actor_location(ou, False, True) is not False:
                    e["cible"] = a
                    viser(monde, centre)
                    return
        log("RIEN pour %s (%d)" % (classe, len(tous)))
    return f


def suivre(monde):
    a = e.get("cible")
    if a and unreal.SystemLibrary.is_valid(a):
        viser(monde, a.get_actor_bounds(True)[0])


def tourner(monde):
    GS.get_player_controller(monde, 0).set_control_rotation(unreal.Rotator(0, 0, hasard.uniform(0, 360)))


def course():
    return [(0, tourner), (0.1, touche("LeftShift", "tenir")), (0, touche("W", "tenir")), (2.0, touche("SpaceBar")), (2.0, tourner), (3.0, lacher_tout)]


def braquer_passant():
    return [(0, aller("HotPointCivil", 350.0, lambda a: not a.hidden if hasattr(a, "hidden") else True)), (0.3, touche("Two")), (0.8, touche("RightMouseButton", "tenir"))] \
        + [(0.4, suivre)] * 18 + [(0, photo("PASSANT BRAQUE")), (0.2, lacher_tout), (0.5, touche("E")), (0.5, touche("MouseScrollUp"))]


def braquer_commerce():
    return [(0, aller("HotPointEmploye", 260.0)), (0.3, touche("One")), (0.8, touche("RightMouseButton", "tenir"))] \
        + [(0.4, suivre)] * 20 + [(0, photo("COMMERCE BRAQUE")), (0.2, lacher_tout), (0.4, touche("E", "tenir")), (3.0, touche("E", "lacher"))]


def conduire():
    f = [(0, aller("HotPointVoiture", 190.0)), (0.6, touche("E", "tenir")), (5.0, touche("E", "lacher")), (2.5, touche("W", "tenir")), (2.5, photo("AU VOLANT"))]
    for _ in range(4):
        cote = hasard.choice("AD")
        f += [(1.2, touche(cote, "tenir")), (0.5, touche(cote, "lacher"))]
    return f + [(0.5, touche("W", "lacher")), (0, touche("S", "tenir")), (2.5, touche("S", "lacher")), (0.5, touche("E")), (2.0, photo("DESCENDU"))]


def tirer():
    return [(0, touche("One")), (1.0, tourner), (0.2, touche("LeftMouseButton", "tenir")), (0.8, touche("LeftMouseButton", "lacher")), (0.5, touche("R")), (2.5, photo("APRES LE TIR"))]


def carte():
    return [(0, touche("M")), (1.5, photo("CARTE")), (0.5, touche("M"))]


def sortir():
    def pres(monde):
        n = e["scene"] % 3
        ou = unreal.Vector(SORTIES[n][0], SORTIES[n][1], 150.0)
        GS.get_player_pawn(monde, 0).set_actor_location(ou, False, True)
        log("SORTIE essayee : point %d" % n)
    return [(0, lacher_tout), (0.2, touche("MouseScrollUp")), (0.3, pres), (6.0, photo("SORTIE A")), (12.0, photo("SORTIE B")), (16.0, photo("SORTIE C"))]


SCENES = [course, braquer_passant, carte, conduire, braquer_commerce, tirer, course, conduire]
PHASES = {0: "DEPART", 1205: "SWAT", 1805: "ARMEE", 2105: "SORTIES CONTINUES", 2645: "BOUCLAGE", 2702: "BILAN"}


def fin(monde, pourquoi):
    log("FINI (%s) apres %.0f s, %d scenes, %d erreurs" % (pourquoi, e["reel"], e["scene"], e["erreurs"]))
    unreal.unregister_slate_post_tick_callback(e["h"])
    cmd(monde, "quit")


def releve(monde):
    im = sorted(e["images"])
    if im:
        n = len(im)
        pion = GS.get_player_pawn(monde, 0)
        log("RELEVE reel %.0f s | partie %s | %.0f images/s | 1 %% les pires %.0f | pire image %.0f ms | memoire %.0f Mo | %s" % (
            e["reel"], "%d:%02d" % divmod(int(e["partie"] or 0), 60), n / sum(im), 1.0 / max(1e-4, sum(im[-max(1, n // 100):]) / max(1, n // 100)), im[-1] * 1000, memoire_mo(),
            pion.get_class().get_name() if pion else "sans corps"))
    e["images"] = []


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None or GS.get_player_controller(monde, 0) is None:
        return
    e["reel"] += dt
    e["images"].append(dt)
    if e["reel"] - e["releve"] >= 10.0:
        e["releve"] = e["reel"]
        releve(monde)
        cmd(monde, "HotPoint.Partie.Etat")
    if e["partie"] is None:
        pas = e.setdefault("salon", 0)
        ordre = [(8.0, "HotPoint.Lobby.ArmesOuvertes 0"), (8.5, "HotPoint.Lobby.Demander camp 1"), (10.0, "HotPoint.Lobby.Demander pret 1")]
        if pas < len(ordre):
            if e["reel"] >= ordre[pas][0]:
                cmd(monde, ordre[pas][1])
                e["salon"] += 1
            return
        pion = GS.get_player_pawn(monde, 0)
        if pion and pion.get_class().get_name().startswith("BP_BaseCharacter"):
            e["partie"], e["mise"] = 0.0, 21.0
            log("EN VILLE a %.0f s" % e["reel"])
        return
    if e["mise"] > 0:
        e["mise"] -= dt
        if e["mise"] <= 0:
            cmd(monde, "HotPoint.Partie.Vitesse %g" % VITESSE)
        return
    e["partie"] += dt * VITESSE
    for s, nom in PHASES.items():
        if e["partie"] >= s and nom not in e["photos"]:
            photo(nom)(monde)
    if e["partie"] > 2700 + 25 * VITESSE:
        photo("FIN")(monde)
        if e["partie"] > 2700 + 32 * VITESSE:
            fin(monde, "bilan passe")
        return
    e["attente"] -= dt
    if e["attente"] > 0:
        return
    pion = GS.get_player_pawn(monde, 0)
    if not e["file"]:
        if not pion or not (pion.get_class().get_name().startswith("BP_BaseCharacter") or isinstance(pion, unreal.HotPointVoiture)):
            e["attente"] = 1.0  # mort, en prison, spectateur : il attend comme un joueur
            photo("SANS CORPS")(monde)
            return
        e["scene"] += 1
        if SORTIE and e["partie"] >= SORTIE:
            e["file"] = sortir()
        else:
            e["file"] = SCENES[e["scene"] % len(SCENES)]()
            log("SCENE %d %s a %d:%02d" % ((e["scene"], e["file"] and SCENES[e["scene"] % len(SCENES)].__name__) + divmod(int(e["partie"]), 60)))
    attente, action = e["file"].pop(0)
    try:
        if pion:
            action(monde)
    except Exception as x:
        e["erreurs"] += 1
        log("RATE %s : %s" % (getattr(action, "__name__", "?"), x))
        e["file"] = [(0, lacher_tout)]
    e["attente"] = e["file"][0][0] if e["file"] else 0.5


e["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge, vitesse %g, sortie a %g s" % (VITESSE, SORTIE))
