# Session Joueur (TJ1) : controle SANS FENETRE des corrections 2, 3 et 4 du 2e essai du createur (14/11, 13/20) :
#   recul (la visee monte pendant le tir, moins en visee, revient apres), reticule (captures au repos, en tir, en marche, en visee),
#   endurance stricte (course jusqu'a l'essoufflement, puis allure, saut et ecart essayes). Lignes « TJ1 ESSAI3 » du journal.
import unreal

IN = "/Game/RPG_Engine/Inputs/"
etat = {"attente": 40.0, "tenir": [], "t": 0.0, "file": [], "erreurs": 0, "n": 0, "tourne": 0.0}
actions = {}


def log(t):
    unreal.log_warning("TJ1 ESSAI3 : " + t)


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


def visee(monde, quand):
    pc, pion = joueur(monde)
    p = pc.get_control_rotation().pitch
    p = p - 360.0 if p > 180.0 else p
    etat.setdefault("visees", {})[quand] = p
    log("RECUL %s : hauteur de visee %.2f degres ; compteurs %s" % (quand, p, compteurs(monde)))


def ecart_visee(monde, de, a, quoi):
    v = etat.get("visees", {})
    log("RECUL %s : la visee a bouge de %.2f degres" % (quoi, v.get(a, 0.0) - v.get(de, 0.0)))


def endurance(monde, quand):
    pc, pion = joueur(monde)
    e = pion.get_component_by_class(unreal.HotPointEnduranceJoueur)
    m = pion.get_current_montage()
    log("ENDURANCE %s : %.1f / %.0f ; essouffle %s ; vitesse %.0f cm/s ; allure %s ; en l'air %s ; montage %s" % (
        quand, e.get_editor_property("endurance"), e.get_editor_property("reserve"), e.get_editor_property("epuise"), pion.get_velocity().length(),
        pion.get_editor_property("Gait"), pion.get_movement_component().is_falling(), m.get_name() if m else None))
    return e.get_editor_property("epuise")


def courir_jusqu_a_essouffle(monde):
    """Se remet lui-meme en tete du programme toutes les 0,5 s jusqu'a l'essoufflement (ou 60 s), puis lance les essais d'effort."""
    etat["course"] = etat.get("course", 0) + 1
    vide = endurance(monde, "course %.1f s" % (etat["course"] * 0.5)) if etat["course"] % 6 == 0 else joueur(monde)[1].get_component_by_class(unreal.HotPointEnduranceJoueur).get_editor_property("epuise")
    if not vide and etat["course"] < 120:
        etat["file"][0:0] = [(0.5, courir_jusqu_a_essouffle)]
        return
    suite = [(0.0, lambda m: endurance(m, "ESSOUFFLE, MAJ toujours tenue"))]
    suite += appui("IA_SimpleDash", 0.12) + [(0.2, lambda m: endurance(m, "essouffle, 0,32 s apres l'elan (attendu : refuse, aucun montage AM_Dash)"))]
    suite += appui("IA_SpaceButton", 0.12) + [(0.2, lambda m: None)] + appui("IA_SpaceButton", 0.12) + [(0.2, lambda m: endurance(m, "essouffle, apres ESPACE deux fois (attendu : saut simple permis, PAS de double saut)"))]
    suite += [(0.3, lambda m: endurance(m, "essouffle + 1 s (allure attendue : marche)")), (0.05, lambda m: photo(m, "essouffle"))]
    suite += [(0.0, lambda m: etat.__setitem__("tenir", [])), (0.0, lambda m: etat.__setitem__("marche", False)), (0.0, lambda m: etat.__setitem__("tourne", 0.0))]
    suite += [(2.5, lambda m: endurance(m, "2,5 s de repos")), (0.0, lambda m: etat.__setitem__("marche", True))]
    suite += appui("IA_SpaceButton", 0.15) + [(0.3, lambda m: endurance(m, "repose, 0,45 s apres ESPACE (saut attendu : oui)")), (0.5, lambda m: etat.__setitem__("marche", False))]
    suite += [(1.5, lambda m: etat.__setitem__("marche", True))] + appui("IA_StepDodge", 0.12) + [(0.25, lambda m: endurance(m, "repose, 0,37 s apres ALT (ecart attendu : oui)")), (0.5, lambda m: etat.__setitem__("marche", False))]
    etat["file"][0:0] = suite


def ecrans(monde):
    noms = sorted(set(w.get_class().get_name() for w in unreal.WidgetLibrary.get_all_widgets_of_class(monde, unreal.UserWidget, False) if w.is_visible()))
    log("ECRANS visibles de la base : " + ", ".join(noms)[:900])


def programme():
    # ---- le recul et le reticule, au fusil puis au pistolet
    f = [(5.0, touche("Ampersand")), (2.0, lambda m: visee(m, "fusil, avant")), (0.0, ecrans), (0.0, lambda m: cmd(m, "log LogHotPoint Verbose"))]
    f += [(0.1, lambda m: photo(m, "fusil, reticule au repos"))]
    f += [(0.2, lambda m: etat.__setitem__("tenir", ["IA_LeftMouseButton"])), (0.6, lambda m: photo(m, "fusil, en tir a la hanche")), (0.5, lambda m: visee(m, "fusil, fin de rafale"))]
    f += [(0.0, lambda m: etat.__setitem__("tenir", [])), (0.0, lambda m: ecart_visee(m, "fusil, avant", "fusil, fin de rafale", "fusil, rafale de 1,1 s a la hanche")),
          (1.5, lambda m: visee(m, "fusil, 1,5 s apres")), (0.0, lambda m: ecart_visee(m, "fusil, avant", "fusil, 1,5 s apres", "fusil, apres le retour"))]
    f += [(0.3, lambda m: etat.__setitem__("tenir", ["IA_RightMouseButton"])), (1.2, lambda m: visee(m, "fusil vise, avant")), (0.1, lambda m: photo(m, "fusil, en visee"))]
    f += [(0.1, lambda m: etat.__setitem__("tenir", ["IA_RightMouseButton", "IA_LeftMouseButton"])), (1.1, lambda m: visee(m, "fusil vise, fin de rafale")),
          (0.0, lambda m: etat.__setitem__("tenir", [])), (0.0, lambda m: ecart_visee(m, "fusil vise, avant", "fusil vise, fin de rafale", "fusil, rafale de 1,1 s en visee"))]
    f += [(1.5, touche("E_AccentAigu")), (1.5, lambda m: visee(m, "pistolet, avant")), (0.1, lambda m: photo(m, "pistolet, reticule au repos"))]
    for i in range(3):
        f += appui("IA_LeftMouseButton", 0.08) + [(0.25, lambda m: None)]
    f += [(0.0, lambda m: visee(m, "pistolet, apres 3 tirs")), (0.0, lambda m: ecart_visee(m, "pistolet, avant", "pistolet, apres 3 tirs", "pistolet, 3 tirs")), (0.05, lambda m: photo(m, "pistolet, apres 3 tirs"))]
    # ---- le reticule en mouvement, puis l'endurance stricte : course en rond jusqu'a l'essoufflement
    f += [(1.0, lambda m: etat.__setitem__("marche", True)), (0.0, lambda m: etat.__setitem__("tourne", 35.0)), (1.2, lambda m: photo(m, "pistolet, en marche (reticule ouvert)"))]
    f += [(0.0, lambda m: etat.__setitem__("tenir", ["IA_LeftShiftButton"])), (0.5, courir_jusqu_a_essouffle)]
    f += [(1.0, lambda m: fin(m))]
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
            unreal.log_error("TJ1 ESSAI3 : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 10:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
