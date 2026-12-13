# Session Joueur (TJ1) : LE REGARD A LA SOURIS, mesure en jeu sans fenetre (reprise du 15/11, regles du paquet « fps-shooter ») :
#   - la sensibilite reglee agit-elle vraiment sur le joueur du pack ? (meme mouvement de souris, sensibilite 1 puis 2 : angle double)
#   - l'inversion verticale agit-elle ? (meme mouvement vers le haut : signe contraire)
#   - le mouvement de souris n'est PAS multiplie par le temps d'image (meme mouvement a 30 et a 120 images/s : meme angle)
#   - en visee, la sensibilite suit le champ de vision : angle vise / angle hanche = tan(champ vise / 2) / tan(champ hanche / 2)
#   .\Tools\joueur\controle.ps1 -Script controle_regard -Dossier regard
# Chaque mesure : l'action de regard du pack (IA_Look) est injectee pendant 20 images avec la meme valeur, on lit l'angle tourne.
import math

import unreal

IN = "/Game/RPG_Engine/Inputs/"
IMAGES = 20
etat = {"attente": 40.0, "file": [], "erreurs": 0, "injecter": None, "reste": 0, "tenir": []}
actions = {}
mesures = {}


def log(t):
    unreal.log_warning("TJ1 REGARD : " + t)


def joueur(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    return pc, (pc.get_controlled_pawn() if pc else None)


def commande(texte):
    return (0.0, lambda m: unreal.SystemLibrary.execute_console_command(m, texte))


def mesurer(nom, vecteur, axe):
    """Injecte « vecteur » dans IA_Look pendant IMAGES images et note l'angle tourne sur « axe » (yaw ou pitch)."""
    def debut(m):
        pc, _ = joueur(m)
        r = pc.get_control_rotation()
        etat["avant"] = (r.yaw, r.pitch)
        etat["injecter"] = vecteur
        etat["reste"] = IMAGES

    def fin(m):
        pc, _ = joueur(m)
        r = pc.get_control_rotation()
        d = (r.yaw - etat["avant"][0], r.pitch - etat["avant"][1])
        v = d[0] if axe == "yaw" else d[1]
        v = (v + 180.0) % 360.0 - 180.0
        cam = pc.get_editor_property("player_camera_manager")
        mesures[nom] = v
        log("%s : %.3f degres en %d images (champ %.1f)" % (nom, v, IMAGES, cam.get_fov_angle()))
    return [(0.3, debut), (1.2, fin)]


def rapport(m):
    def r(a, b):
        return mesures[a] / mesures[b] if abs(mesures.get(b, 0.0)) > 1e-6 and a in mesures else float("nan")
    log("BILAN sensibilite 2 / sensibilite 1 = %.3f (attendu 2,000)" % r("sens 2", "sens 1"))
    log("BILAN inversion : vers le haut sans inversion %.3f, avec inversion %.3f (attendu : signes contraires)" % (mesures.get("haut normal", 0.0), mesures.get("haut inverse", 0.0)))
    log("BILAN 120 images/s / 30 images/s = %.3f (attendu 1,000 : la souris n'est pas multipliee par le temps d'image)" % r("a 120 images/s", "a 30 images/s"))
    attendu = math.tan(math.radians(etat.get("champ_vise", 70.0)) / 2) / math.tan(math.radians(etat.get("champ_hanche", 90.0)) / 2)
    log("BILAN visee / hanche = %.3f (regle : tan(champ vise / 2) / tan(champ hanche / 2) = %.3f)" % (r("en visee", "sens 1"), attendu))


def noter_champ(cle):
    def f(m):
        pc, _ = joueur(m)
        etat[cle] = pc.get_editor_property("player_camera_manager").get_fov_angle()
    return (0.0, f)


def programme():
    f = [(5.0, lambda m: None), commande("HotPoint.MenusPack.Reglage Sensibilite 1"), commande("HotPoint.MenusPack.Reglage Inverser 0"), commande("t.MaxFPS 60"), (1.0, lambda m: None)]
    f += [noter_champ("champ_hanche")] + mesurer("sens 1", unreal.Vector(1.0, 0.0, 0.0), "yaw")
    f += [commande("HotPoint.MenusPack.Reglage Sensibilite 2"), (0.5, lambda m: None)] + mesurer("sens 2", unreal.Vector(1.0, 0.0, 0.0), "yaw")
    f += [commande("HotPoint.MenusPack.Reglage Sensibilite 1"), (0.5, lambda m: None)] + mesurer("haut normal", unreal.Vector(0.0, 1.0, 0.0), "pitch")
    f += [commande("HotPoint.MenusPack.Reglage Inverser 1"), (0.5, lambda m: None)] + mesurer("haut inverse", unreal.Vector(0.0, 1.0, 0.0), "pitch")
    f += [commande("HotPoint.MenusPack.Reglage Inverser 0"), commande("t.MaxFPS 30"), (1.5, lambda m: None)] + mesurer("a 30 images/s", unreal.Vector(1.0, 0.0, 0.0), "yaw")
    f += [commande("t.MaxFPS 120"), (1.5, lambda m: None)] + mesurer("a 120 images/s", unreal.Vector(1.0, 0.0, 0.0), "yaw")
    # en visee (fusil en main) : clic droit tenu
    f += [commande("t.MaxFPS 60"), commande("HotPoint.JoueurPack.Arme 0"), (2.0, lambda m: etat.__setitem__("tenir", ["IA_RightMouseButton"])), (1.5, lambda m: None), noter_champ("champ_vise")]
    f += mesurer("en visee", unreal.Vector(1.0, 0.0, 0.0), "yaw")
    f += [(0.2, lambda m: etat.__setitem__("tenir", [])), (0.5, rapport), (0.3, fin)]
    return f


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    unreal.SystemLibrary.execute_console_command(monde, "quit")


def tic(dt):
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None:
        return
    try:
        pc, pion = joueur(monde)
        sous = etat.get("sous") or unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
        etat["sous"] = sous
        if sous:
            for nom in etat["tenir"]:
                if nom in actions:
                    sous.inject_input_vector_for_action(actions[nom], unreal.Vector(1.0, 0.0, 0.0), [], [])
            if etat["reste"] > 0 and "IA_Look" in actions:
                sous.inject_input_vector_for_action(actions["IA_Look"], etat["injecter"], [], [])
                etat["reste"] -= 1
        etat["attente"] -= dt
        if etat["attente"] > 0:
            return
        if not etat.get("pret"):
            if pion is None:
                etat["attente"] = 5.0
                return
            imc = unreal.load_asset(IN + "IMC_RPG_Engine")
            for m in list(imc.get_editor_property("default_key_mappings").get_editor_property("mappings")):
                a = m.get_editor_property("action")
                if a:
                    actions[a.get_name()] = a
            etat["pret"] = True
            etat["file"] = programme()
        if not etat["file"]:
            return
        _, action = etat["file"].pop(0)
        action(monde)
        etat["attente"] = etat["file"][0][0] if etat["file"] else 0.0
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 5:
            unreal.log_error("TJ1 REGARD : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 8:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
