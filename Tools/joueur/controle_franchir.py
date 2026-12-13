# Session Joueur (TJ1, 16/11) : BANC D'ESSAI, le FRANCHISSEMENT rendu volontaire ou non, en jeu seul, sans fenetre.
#   .\Tools\joueur\controle.ps1 -Script controle_franchir -Dossier franchir -Images 60
# Le joueur est pose sur la chaussee, 7 m devant une voiture garee, et court VERS elle (l'obstacle). Trois cas :
#   1. HotPoint.JoueurPack.FranchirVolontaire 0, ESPACE breve devant la voiture   : la base franchit toute seule (comportement d'origine) ;
#   2. FranchirVolontaire 1, ESPACE breve                                         : attendu : un saut simple, pas de franchissement ;
#   3. FranchirVolontaire 1, ESPACE tenue 0,6 s                                   : attendu : saut, puis franchissement demande apres 0,2 s.
# Lignes « TJ1 FRANCHIR » : les etats de la base (Movement.Parkour = il franchit) releves pendant 2,5 s apres l'appui.
import re

import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
MAIN = "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"
etat = {"t": None, "i": 0, "erreurs": 0, "fait": set(), "moi": None, "place": None, "cap": 0.0, "suivi": None}


def log(t):
    unreal.log_warning("TJ1 FRANCHIR : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def console(c):
    return lambda monde, pc: cmd(monde, c)


def touche(nom, mot=""):
    return console(("HotPoint.JoueurPack.Touche %s %s" % (nom, mot)).strip())


def etats(pion):
    try:
        comp = pion.get_component_by_class(unreal.load_class(None, MAIN))
        texte = comp.get_editor_property("GameplayTagsContainer").export_text()
    except Exception:
        return set()
    return set(x.replace("CharacterStates.", "") for x in re.findall(r'TagName="([^"]+)"', texte) if "Effects." not in x and "SkillTree" not in x)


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
        for d in range(400, 2001, 200):
            if unreal.SystemLibrary.sphere_overlap_actors(monde, l + avant * float(d) + unreal.Vector(0.0, 0.0, 130.0), 110.0, types, None, [a]):
                return False
        return True
    libres = [a for a in garees if degagee(a)]
    v = (libres or garees)[0]
    etat["place"] = v.get_actor_location() + v.get_actor_forward_vector() * 700.0 + unreal.Vector(0.0, 0.0, 60.0)
    etat["cap"] = v.get_actor_rotation().yaw + 180.0      # face a la voiture
    log("place choisie : 7 m devant %s, face a elle" % v.get_name())
    reposer(monde, pc)


def reposer(monde, pc):
    etat["moi"].set_actor_location(etat["place"], False, True)
    pc.set_control_rotation(unreal.Rotator(0.0, -10.0, etat["cap"]))


def suivre(nom):
    def f(monde, pc):
        etat["suivi"] = {"nom": nom, "t": 0.0, "vus": [], "zmax": -1e9, "z0": etat["moi"].get_actor_location().z}
    return f


def fin_suivi(monde, pc):
    s = etat["suivi"]
    etat["suivi"] = None
    if not s:
        return
    franchi = [t for t, e in s["vus"] if "Movement.Parkour" in e]
    saute = [t for t, e in s["vus"] if "Movement.Jump" in e]
    log("%s | franchissement : %s | saut : %s | monte de %.0f cm | etats vus : %s" % (
        s["nom"], ("OUI de %.2f a %.2f s" % (franchi[0], franchi[-1])) if franchi else "NON", ("oui de %.2f a %.2f s" % (saute[0], saute[-1])) if saute else "non",
        s["zmax"] - s["z0"], sorted(set(x for _, e in s["vus"] for x in e))))


def cas(numero, texte, volontaire, tenue_s):
    return [
        (0.8, console("HotPoint.JoueurPack.FranchirVolontaire %d" % volontaire)), (0.4, reposer), (1.2, touche("W", "tenir")),
        (1.05, suivre("cas %d : %s" % (numero, texte))), (0.01, touche("SpaceBar", "tenir")), (tenue_s, touche("SpaceBar", "lacher")),
        (0.3, touche("W", "lacher")), (max(0.5, 3.0 - tenue_s), fin_suivi),
    ]


PLAN = [(6.0, console("HotPoint.MenusPack.Memoriser")), (0.5, choisir_la_place)]
PLAN += cas(1, "reglage a 0, appui bref", 0, 0.05) + cas(2, "reglage a 1, appui bref", 1, 0.05) + cas(3, "reglage a 1, touche tenue 0,6 s", 1, 0.6)
PLAN += cas(4, "reglage a 0, de nouveau (retour au comportement d'origine)", 0, 0.05)
PLAN += [(0.5, console("HotPoint.JoueurPack.FranchirVolontaire 0")), (0.3, console("HotPoint.MenusPack.Remettre")), (0.5, console("quit"))]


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
            log("DEPART : %d etapes" % len(PLAN))
            return
        etat["t"] += dt
        s = etat["suivi"]
        if s is not None:
            s["t"] += dt
            s["vus"].append((s["t"], etats(etat["moi"])))
            s["zmax"] = max(s["zmax"], etat["moi"].get_actor_location().z)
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
            unreal.log_error("TJ1 FRANCHIR : erreur : %s" % e)
        if etat["erreurs"] > 30:
            unreal.unregister_slate_post_tick_callback(etat["h"])
            cmd(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
