# Session Joueur (TJ1) : INVENTAIRE des mouvements que le personnage du pack sait deja faire (demande du createur, 14/11, 21 h 05 :
# « etudier les mouvements disponibles du personnage deja existant »), SANS FENETRE. Pour chaque mouvement : il est declenche par son
# action d'entree, le clic gauche est tenu pendant, et l'on releve a chaque image les etats du pack (sa fonction « Does State Exist »),
# le montage joue, la vitesse, le temps en l'air, le chargeur (tir permis ou non), l'energie du pack et notre endurance.
# Lignes « TJ1 MOUVEMENTS » du journal.
import unreal

IN = "/Game/RPG_Engine/Inputs/"
etat = {"attente": 40.0, "tenir": [], "t": 0.0, "file": [], "erreurs": 0, "n": 0, "tourne": 0.0}
actions = {}


def log(t):
    unreal.log_warning("TJ1 MOUVEMENTS : " + t)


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


ETATS = ["Movement.Crouch", "Movement.Falling", "Movement.Jump", "Movement.Parkour", "Movement.Run", "Movement.Swim", "UnusualSkills.DoubleJump", "UnusualSkills.JumpDash",
         "UnusualSkills.SimpleDash", "UnusualSkills.StepDodge", "UnusualSkills.StealthMode", "UnusualSkills.Leaning", "UnusualSkills.OnLadder",
         "Weapons.Aim", "Weapons.Reload", "Weapons.Shoot", "Effects.StaminaConsumption"]


def etats_actifs(comp):
    actifs = []
    for nom in ETATS:
        t = etat.setdefault("tags", {}).get(nom)
        if t is None:
            t = unreal.GameplayTag()
            t.import_text('(TagName="CharacterStates.%s")' % nom)
            etat["tags"][nom] = t
        try:
            r = comp.call_method("Does State Exist", (t,))
            if (r[0] if isinstance(r, tuple) else r):
                actifs.append(nom.split(".")[-1])
        except Exception as ex:
            if not etat.get("erreur_etat"):
                etat["erreur_etat"] = True
                log("etats illisibles : %s" % str(ex)[:200])
    return actifs


def observer(nom, duree):
    """Pendant `duree` secondes, a chaque image : etats du pack, montage, vitesse, chargeur. Bilan a la fin."""
    def debut(monde):
        pc, pion = joueur(monde)
        comp = composant(pion)
        etat["obs"] = {"nom": nom, "fin": etat["t"] + duree, "etats": {}, "montages": {}, "vmax": 0.0, "air": 0.0,
                       "chargeur": compteurs(monde).get("AmmoinClip"), "energie": comp.get_editor_property("Energy"),
                       "endurance": pion.get_component_by_class(unreal.HotPointEnduranceJoueur).get_editor_property("endurance")}
    return debut


def suivre(monde, dt):
    o = etat.get("obs")
    if not o:
        return
    pc, pion = joueur(monde)
    comp = composant(pion)
    for e in etats_actifs(comp):
        o["etats"][e] = o["etats"].get(e, 0.0) + dt
    m = pion.get_current_montage()
    if m:
        o["montages"][m.get_name()] = o["montages"].get(m.get_name(), 0.0) + dt
    o["vmax"] = max(o["vmax"], pion.get_velocity().length())
    if pion.get_movement_component().is_falling():
        o["air"] += dt
    if etat["t"] >= o["fin"]:
        etat["obs"] = None
        log("MOUVEMENT %s : etats %s ; montages %s ; vitesse max %.0f cm/s ; en l'air %.2f s ; accroupi %s ; chargeur %s -> %s ; energie du pack %.0f -> %.0f ; notre endurance %.1f -> %.1f" % (
            o["nom"], {k: round(v, 2) for k, v in o["etats"].items()}, {k: round(v, 2) for k, v in o["montages"].items()}, o["vmax"], o["air"],
            pion.get_movement_component().is_crouching(), o["chargeur"], compteurs(monde).get("AmmoinClip"), o["energie"], comp.get_editor_property("Energy"),
            o["endurance"], pion.get_component_by_class(unreal.HotPointEnduranceJoueur).get_editor_property("endurance")))


def tenir(noms):
    return lambda m: etat.__setitem__("tenir", list(noms))


def programme():
    # fusil en main ; pendant chaque mouvement le clic gauche est tenu : le chargeur dit si le pack laisse tirer
    f = [(5.0, touche("Ampersand")), (2.5, lambda m: None)]
    def essai(nom, actions, duree=1.6, repos=2.0):
        r = [(0.0, observer(nom, duree))] + actions + [(duree + 0.1, tenir([])), (0.0, lambda m: etat.__setitem__("marche", False)), (0.0, lambda m: etat.__setitem__("cote", False)), (repos, lambda m: None)]
        return r
    f += essai("marche (course normale) + tir", [(0.0, lambda m: etat.__setitem__("marche", True)), (0.2, tenir(["IA_LeftMouseButton"]))])
    f += essai("course rapide (MAJ) + tir", [(0.0, lambda m: etat.__setitem__("marche", True)), (0.0, tenir(["IA_LeftShiftButton"])), (0.8, tenir(["IA_LeftShiftButton", "IA_LeftMouseButton"]))])
    f += essai("saut simple (ESPACE) + tir", [(0.0, tenir(["IA_SpaceButton"])), (0.12, tenir(["IA_LeftMouseButton"]))])
    f += essai("double saut (ESPACE deux fois) + tir", [(0.0, tenir(["IA_SpaceButton"])), (0.12, tenir([])), (0.25, tenir(["IA_SpaceButton"])), (0.12, tenir(["IA_LeftMouseButton"]))], duree=2.0)
    f += essai("ecart (ALT) vers le cote + tir", [(0.0, lambda m: etat.__setitem__("cote", True)), (0.15, tenir(["IA_StepDodge"])), (0.12, tenir(["IA_LeftMouseButton"]))])
    f += essai("elan (action IA_SimpleDash) + tir", [(0.0, lambda m: etat.__setitem__("marche", True)), (0.15, tenir(["IA_SimpleDash"])), (0.12, tenir(["IA_LeftMouseButton"]))])
    f += essai("saut puis elan en l'air (IA_JumpDash) + tir", [(0.0, tenir(["IA_SpaceButton"])), (0.12, tenir([])), (0.25, tenir(["IA_JumpDash"])), (0.12, tenir(["IA_LeftMouseButton"]))], duree=2.0)
    f += essai("CTRL gauche (accroupi ?) + tir", [(0.0, tenir(["IA_LeftCtrlButton"])), (0.3, tenir(["IA_LeftMouseButton"]))], repos=0.5)
    f += essai("CTRL gauche une 2e fois", [(0.0, tenir(["IA_LeftCtrlButton"])), (0.3, tenir([]))], duree=1.0, repos=0.5)
    f += essai("discretion (W, action IA_StealthMode) + tir", [(0.0, tenir(["IA_StealthMode"])), (0.3, tenir(["IA_LeftMouseButton"]))], repos=0.5)
    f += essai("discretion une 2e fois", [(0.0, tenir(["IA_StealthMode"])), (0.3, tenir([]))], duree=1.0, repos=0.5)
    f += essai("rechargement (R) puis tir pendant", [(0.0, tenir(["IA_R_Button"])), (0.15, tenir([])), (0.5, tenir(["IA_LeftMouseButton"]))], duree=2.5)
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
        if etat.get("cote") and pion:
            pion.add_movement_input(pion.get_actor_right_vector(), 1.0, False)
        if etat.get("pret"):
            suivre(monde, dt)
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
            unreal.log_error("TJ1 MOUVEMENTS : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 10:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
