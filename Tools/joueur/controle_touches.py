# Session Joueur (TJ1) : controle SANS FENETRE des touches d'armes (2e essai du createur, 14/11 : 13/20, « les touches ne sont pas assez
# reactives », touches 1 et 2 d'un clavier AZERTY sans effet). Les touches sont pressees au niveau du controleur du joueur
# (HotPoint.JoueurPack.Touche <nom Unreal>), pas par une commande de changement d'arme : c'est le chemin de notre lecture du clavier.
# Ce n'est PAS le clavier physique (un jeu sans fenetre ne recoit pas de vraies touches). Lignes « TJ1 TOUCHES » du journal.
import unreal

IN = "/Game/RPG_Engine/Inputs/"
etat = {"attente": 40.0, "tenir": [], "t": 0.0, "file": [], "erreurs": 0, "n": 0, "tourne": 0.0}
actions = {}


def log(t):
    unreal.log_warning("TJ1 TOUCHES : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def monde_en_cours():
    return unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")


def joueur(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    return pc, (pc.get_controlled_pawn() if pc else None)


def composant(pion):
    classe = unreal.load_class(None, "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C")
    return pion.get_component_by_class(classe) if pion and classe else None


def compteurs(monde):
    r = {}
    for w in unreal.WidgetLibrary.get_all_widgets_of_class(monde, unreal.UserWidget, False):
        if w.get_class().get_name() == "WB_Ammo_Counter_C":
            try:
                r[w.get_name()] = str(w.get_editor_property("Counter").get_text())
            except Exception:
                r[w.get_name()] = "?"
    return r


def arme(monde, quand):
    pc, pion = joueur(monde)
    comp = composant(pion)
    try:
        montage = pion.get_current_montage()
        log("ARME %s : indice en main %s ; compteurs %s ; montage %s" % (quand, comp.get_editor_property("WeaponInHandsIndex"), compteurs(monde), montage.get_name() if montage else None))
    except Exception as ex:
        log("ARME %s : illisible (%s)" % (quand, str(ex)[:150]))


def endurance(monde, quand):
    pc, pion = joueur(monde)
    try:
        e = pion.get_component_by_class(unreal.HotPointEnduranceJoueur)
        log("ENDURANCE %s : %.1f / %.0f ; essouffle %s ; vitesse %.0f cm/s ; allure %s" % (
            quand, e.get_editor_property("endurance"), e.get_editor_property("reserve"), e.get_editor_property("epuise"),
            pion.get_velocity().length(), pion.get_editor_property("Gait")))
    except Exception as ex:
        log("ENDURANCE %s : illisible (%s)" % (quand, str(ex)[:200]))


def vue(monde, quand):
    pc, pion = joueur(monde)
    cam = pc.get_editor_property("player_camera_manager") if pc else None
    if cam:
        log("VUE %s : champ de vision %.1f" % (quand, cam.get_fov_angle()))


def sons(monde, quand):
    log("SONS %s : liste demandee au moteur (lignes LogAudio qui suivent)" % quand)
    cmd(monde, "au.DumpActiveSounds")


def photo(monde, nom):
    etat["n"] += 1
    log("CAPTURE %d = %s" % (etat["n"], nom))
    cmd(monde, "shot showui")


def poser(cle, valeur):
    return lambda m: etat.__setitem__(cle, valeur)


def appui(nom, duree):
    return [(0.0, lambda m: etat.__setitem__("tenir", etat["tenir"] + [nom])), (duree, lambda m: etat.__setitem__("tenir", [x for x in etat["tenir"] if x != nom]))]


def touche(nom):
    """Presse une touche du clavier au niveau du controleur du joueur (commande HotPoint.JoueurPack.Touche), et note l'instant."""
    def f(monde):
        etat["demande"] = (nom, etat["t"])
        log("TOUCHE %s pressee" % nom)
        cmd(monde, "HotPoint.JoueurPack.Touche " + nom)
    return f


def bilan(monde, attendu):
    pc, pion = joueur(monde)
    i = int(composant(pion).get_editor_property("WeaponInHandsIndex"))
    log("BILAN : arme en main %d, attendue %d : %s ; compteurs %s" % (i, attendu, "OUI" if i == attendu else "NON", compteurs(monde)))


def programme():
    f = [(5.0, lambda m: bilan(m, -1))]
    # clavier AZERTY : la touche 2 de la rangee du haut arrive sous le nom E_AccentAigu, la touche 1 sous le nom Ampersand
    f += [(0.5, touche("E_AccentAigu")), (2.0, lambda m: bilan(m, 1))]
    f += [(0.5, touche("Ampersand")), (2.5, lambda m: bilan(m, 0))]
    # clavier QWERTY : Two, One
    f += [(0.5, touche("Two")), (2.0, lambda m: bilan(m, 1))]
    f += [(0.5, touche("One")), (2.5, lambda m: bilan(m, 0))]
    # molette : un cran = un changement ; deux crans rapproches = deux changements
    f += [(0.5, touche("MouseScrollUp")), (2.0, lambda m: bilan(m, 1))]
    f += [(0.5, touche("MouseScrollDown")), (2.5, lambda m: bilan(m, 0))]
    f += [(0.5, touche("MouseScrollUp")), (0.12, touche("MouseScrollUp")), (2.5, lambda m: bilan(m, -1))]
    # une demande pendant un changement n'est pas perdue : 1 puis 2 a 0,15 s d'ecart
    f += [(0.5, touche("Ampersand")), (0.15, touche("E_AccentAigu")), (2.5, lambda m: bilan(m, 1))]
    # tir possible des la fin du geste : touche 1, puis un tir 0,75 s plus tard
    f += [(0.5, touche("Ampersand")), (0.75, lambda m: etat.__setitem__("avant_tir", compteurs(m)))]
    f += appui("IA_LeftMouseButton", 0.15) + [(0.4, lambda m: log("TIR 0,75 s apres la touche 1 : chargeur %s -> %s" % (etat["avant_tir"].get("AmmoinClip"), compteurs(m).get("AmmoinClip"))))]
    f += [(0.5, lambda m: fin(m))]
    return f


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    cmd(monde, "quit")


def lire_actions():
    imc = unreal.load_asset(IN + "IMC_RPG_Engine")
    for m in list(imc.get_editor_property("default_key_mappings").get_editor_property("mappings")):
        a = m.get_editor_property("action")
        if a:
            actions[a.get_name()] = a


def tic(dt):
    monde = monde_en_cours()
    etat["t"] += dt
    if monde is None:
        return
    try:
        pc, pion = joueur(monde)
        if pc and etat["tourne"]:
            r = pc.get_control_rotation()
            pc.set_control_rotation(unreal.Rotator(r.roll, r.pitch, r.yaw + etat["tourne"] * dt))
        if etat.get("marche") and pion:
            pion.add_movement_input(pion.get_actor_forward_vector(), 1.0, False)
        if etat["tenir"]:
            sous = etat.get("sous") or unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
            etat["sous"] = sous
            for nom in etat["tenir"]:
                if nom in actions and sous:
                    sous.inject_input_vector_for_action(actions[nom], unreal.Vector(1.0, 0.0, 0.0), [], [])
        if pion and etat.get("pret"):
            i = int(composant(pion).get_editor_property("WeaponInHandsIndex"))
            if i != etat.get("indice", -1):
                etat["indice"] = i
                d = etat.get("demande")
                log("SUIVI : arme en main %d, %.2f s apres la touche %s" % (i, etat["t"] - d[1], d[0]) if d else "SUIVI : arme en main %d" % i)
        etat["attente"] -= dt
        if etat["attente"] > 0:
            return
        if not etat.get("pret"):
            if pion is None:
                etat["attente"] = 5.0
                return
            lire_actions()
            etat["pret"] = True
            etat["file"] = programme()
            log("joueur apparu ; %d etapes" % len(etat["file"]))
        if not etat["file"]:
            return
        _, action = etat["file"].pop(0)
        action(monde)
        etat["attente"] = etat["file"][0][0] if etat["file"] else 0.0
    except Exception as e:
        etat["erreurs"] += 1
        if etat["erreurs"] <= 6:
            unreal.log_error("TJ1 TOUCHES : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 10:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
