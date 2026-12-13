# Session Joueur (TJ1, 16/11) : LA DISPERSION DU MODELE D'ARME en jeu seul, sans fenetre (controle rapide avant l'essai en reseau).
#   .\Tools\joueur\controle.ps1 -Script controle_dispersion_seul -Dossier dispersion_seul -Images 60
#   python -I -B Tools\joueur\bilan_dispersion.py dispersion_seul journal_seul.log journal_seul.log
# En jeu seul le joueur est aussi le serveur : chaque tir est ecrit deux fois (« joueur : TIR MODELE » et « serveur : TIR MODELE »).
# Le joueur est pose sur une chaussee libre, regard perpendiculaire (vers les facades), fusil d'assaut, interrupteur
# HotPoint.JoueurPack.TirModele a 1. Quatre phases de 12 tirs : hanche immobile ; visee immobile (rafales de deux) ; hanche en
# avancant (pas de cote) ; en l'air (un tir au sommet du saut). Puis 6 tirs avec l'interrupteur a 0 (l'ancien chemin doit revenir).
import re

import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
MAIN = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"
TIR = "HotPoint.JoueurPack.Touche LeftMouseButton"
etat = {"t": None, "i": 0, "erreurs": 0, "fait": set(), "moi": None, "place": None, "cap": 0.0}


def log(t):
    unreal.log_warning("TJ1 RESEAU seul : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def console(c):
    return lambda monde, pc: cmd(monde, c)


def touche(nom, mot=""):
    return console(("HotPoint.JoueurPack.Touche %s %s" % (nom, mot)).strip())


def etats(pion):
    try:
        texte = pion.get_component_by_class(unreal.load_class(None, MAIN)).get_editor_property("GameplayTagsContainer").export_text()
    except Exception:
        return []
    return sorted(x.replace("CharacterStates.", "") for x in re.findall(r'TagName="([^"]+)"', texte) if "Effects." not in x and "SkillTree" not in x)


def munitions(pion):
    try:
        comp = pion.get_component_by_class(unreal.load_class(None, MAIN))
        i = comp.get_editor_property("WeaponInHandsIndex")
        armes = comp.get_editor_property("Weapons")
        if isinstance(i, int) and 0 <= i < len(armes):
            champs = re.findall(r"(\w*(?:ammo|quantity|clip)\w*?)_\d+_[0-9A-F]{32}=(-?[0-9.]+)", armes[i].export_text(), re.I)
            return ";".join("%s=%s" % (c, v) for c, v in champs)[:160]
    except Exception as e:
        return "illisible (%s)" % str(e)[:60]
    return "pas d'arme en main"


def dire(texte):
    return lambda monde, pc: log(texte)


def dire_etats(texte):
    return lambda monde, pc: log("%s : etats du pack %s, champ de vision %.0f, munitions %s, vitesse %.0f cm/s" % (
        texte, etats(etat["moi"]), pc.player_camera_manager.get_fov_angle(), munitions(etat["moi"]), etat["moi"].get_velocity().length()))


def photo(nom):
    """Une capture du reticule (avec l interface), annoncee au journal : les captures sont numerotees dans l ordre."""
    def f(monde, pc):
        etat["n"] = etat.get("n", 0) + 1
        log("capture %d : %s (champ de vision %.0f)" % (etat["n"], nom, pc.player_camera_manager.get_fov_angle()))
        cmd(monde, "shot showui")
    return f


def choisir_la_place(monde, pc):
    moi = pc.get_controlled_pawn()
    etat["moi"] = moi
    ici = moi.get_actor_location()
    types = [getattr(unreal.ObjectTypeQuery, "OBJECT_TYPE_QUERY%d" % i) for i in range(1, 7)]
    garees = [a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Pawn)
              if a.get_class().get_name() == "HotPointVoiture" and a.get_controller() is None and a.get_velocity().length() < 5.0]
    garees.sort(key=lambda a: (a.get_actor_location() - ici).length())

    def degagee(a):
        l, avant = a.get_actor_location(), a.get_actor_forward_vector()
        for d in range(400, 4001, 200):
            if unreal.SystemLibrary.sphere_overlap_actors(monde, l + avant * float(d) + unreal.Vector(0.0, 0.0, 130.0), 110.0, types, None, [a]):
                return False
        return True
    libres = [a for a in garees if degagee(a)]
    v = (libres or garees)[0]
    etat["place"] = v.get_actor_location() + v.get_actor_forward_vector() * 1500.0 + unreal.Vector(0.0, 0.0, 60.0)
    etat["cap"] = (v.get_actor_rotation().yaw + 90.0) % 360.0
    log("place choisie : 15 m devant %s, regard perpendiculaire a la chaussee (cap %.0f)" % (v.get_name(), etat["cap"]))
    reposer(monde, pc)


def reposer(monde, pc):
    etat["moi"].set_actor_location(etat["place"], False, True)
    pc.set_control_rotation(unreal.Rotator(0.0, 0.0, etat["cap"]))


def redresser(monde, pc):
    pc.set_control_rotation(unreal.Rotator(0.0, 0.0, etat["cap"]))


def recharger():
    return [(0.5, touche("R")), (3.6, redresser)]


def phase(nom):
    return [(0.6, reposer), (0.8, dire("[phase] " + nom)), (0.1, dire_etats("debut de phase"))]


PLAN = [(6.0, console("HotPoint.MenusPack.Memoriser")), (0.5, choisir_la_place), (0.3, console("HotPoint.JoueurPack.JournalReseau 3")), (0.1, console("HotPoint.JoueurPack.TirModele 1")),
        (0.3, console("HotPoint.JoueurPack.Arme 0")), (3.0, redresser)]
PLAN += phase("hanche immobile") + [(0.6, photo("reticule, hanche immobile"))] + [(0.8, console(TIR)) for _ in range(12)] + recharger()
PLAN += phase("visee immobile") + [(0.2, touche("RightMouseButton", "tenir")), (1.2, dire_etats("en visee")), (0.1, photo("reticule, visee immobile"))]
for _ in range(6):
    PLAN += [(0.82, touche("LeftMouseButton", "tenir")), (0.18, touche("LeftMouseButton", "lacher"))]
PLAN += [(0.6, touche("RightMouseButton", "lacher"))] + recharger()
PLAN += phase("hanche en avancant")
for _serie in range(2):
    PLAN += [(0.3, touche("D" if _serie % 2 == 0 else "A", "tenir")), (0.9, dire_etats("en avancant"))] + ([(0.1, photo("reticule, hanche en courant"))] if _serie == 0 else [])
    PLAN += [(0.8, console(TIR)) for _ in range(6)]
    PLAN += [(0.3, touche("D" if _serie % 2 == 0 else "A", "lacher"))]
PLAN += recharger()
PLAN += phase("en l air") + [(1.0, touche("SpaceBar")), (0.35, photo("reticule, en l air")), (1.2, redresser)]
for _ in range(12):
    PLAN += [(1.3, touche("SpaceBar")), (0.35, console(TIR))]
PLAN += recharger()
# en sprint (touche de course rapide tenue) : le pack laisse-t-il tirer, et que voit le modele ?
PLAN += phase("en sprint") + [(0.3, touche("LeftShift", "tenir")), (0.1, touche("D", "tenir")), (1.5, dire_etats("en sprint"))] + [(0.8, console(TIR)) for _ in range(6)]
PLAN += [(0.2, dire_etats("fin du sprint")), (0.1, touche("D", "lacher")), (0.1, touche("LeftShift", "lacher"))] + recharger()
# l'interrupteur coupe : l'ancien chemin revient (aucune ligne « TIR MODELE », des lignes « TIR de ... ACCEPTE »)
PLAN += phase("interrupteur a 0") + [(0.2, console("HotPoint.JoueurPack.TirModele 0")), (0.6, photo("reticule, interrupteur a 0 (ancien tir)"))] + [(0.8, console(TIR)) for _ in range(6)]
# la touche F7 (comme le joueur) : elle doit rallumer le modele (texte en haut a gauche), puis le recouper
PLAN += [(0.8, touche("F7")), (0.6, photo("apres F7 : le texte doit dire NOUVEAU")), (0.4, console(TIR)), (0.8, console(TIR)), (0.6, touche("F7")), (0.6, photo("apres F7 de nouveau : le texte doit dire ANCIEN"))]
PLAN += [(1.0, dire_etats("fin")), (0.3, console("HotPoint.JoueurPack.JournalReseau 0")), (0.3, console("HotPoint.MenusPack.Remettre")), (0.5, console("quit"))]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None:
        return
    try:
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        if pc is None or pc.get_controlled_pawn() is None:
            return
        if etat["t"] is None:
            etat["t"] = 0.0
            log("DEPART : %d etapes, %.0f s" % (len(PLAN), sum(a for a, _ in PLAN)))
            return
        etat["t"] += dt
        while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
            attente, action = PLAN[etat["i"]]
            etat["t"] -= attente
            etat["i"] += 1
            action(monde, pc)
        if etat["i"] >= len(PLAN) and "fin" not in etat["fait"]:
            etat["fait"].add("fin")
            log("FINI")
            unreal.unregister_slate_post_tick_callback(etat["h"])
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 5:
            unreal.log_error("TJ1 RESEAU seul : erreur : %s" % e)
        if etat["erreurs"] > 30:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
