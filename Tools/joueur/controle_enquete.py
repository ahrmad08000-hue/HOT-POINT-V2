# Session Joueur (TJ1) : enquete en jeu, SANS FENETRE (controle.ps1 -Script controle_enquete), sur l'essai du createur du 14/11 (12/20) :
#   - SONS : la liste des sons que le moteur joue vraiment (au.DumpActiveSounds), au repos puis a la fin ;
#   - VUE  : la classe de la camera, le champ de vision a la hanche et en visee ;
#   - R    : trois tirs, puis la touche R (action IA_R_Button) : le chargeur remonte-t-il ?
#   - COURSE : l'energie du pack pendant 6 s de course.
# Les chiffres de munitions sont lus sur l'interface du pack (ses compteurs), meme cachee. Lignes du journal : « TJ1 ENQUETE ».
import unreal

IN = "/Game/RPG_Engine/Inputs/"
etat = {"attente": 40.0, "tenir": [], "t": 0.0, "file": [], "erreurs": 0, "n": 0}
actions = {}


def log(t):
    unreal.log_warning("TJ1 ENQUETE : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def monde_en_cours():
    for c in ("/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve", "/Game/RPG_Engine/Map/L_FeaturesOverview_WP.L_FeaturesOverview_WP"):
        m = unreal.find_object(None, c)
        if m is not None:
            return m
    return None


def joueur(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    return pc, (pc.get_controlled_pawn() if pc else None)


def composant(pion):
    classe = unreal.load_class(None, "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C")
    return pion.get_component_by_class(classe) if pion and classe else None


def compteurs(monde):
    """Les chiffres affiches par l'interface du pack : {nom du compteur: texte}."""
    r = {}
    for w in unreal.WidgetLibrary.get_all_widgets_of_class(monde, unreal.UserWidget, False):
        if w.get_class().get_name() == "WB_Ammo_Counter_C":
            try:
                r[w.get_name()] = str(w.get_editor_property("Counter").get_text())
            except Exception as ex:
                r[w.get_name()] = "illisible (%s)" % str(ex)[:60]
    return r


def sons(monde, quand):
    log("SONS %s : liste demandee au moteur (lignes LogAudio qui suivent)" % quand)
    cmd(monde, "au.DumpActiveSounds")
    # les sons calcules (SynthSound) : quel acteur les porte, et a quelle distance du joueur
    pc, pion = joueur(monde)
    ici = pion.get_actor_location() if pion else unreal.Vector(0, 0, 0)
    trouves = []
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Actor):
        for c in a.get_components_by_class(unreal.SynthComponent):
            if c.is_playing():
                trouves.append(((a.get_actor_location() - ici).length() / 100.0, a.get_class().get_name(), c.get_class().get_name()))
    trouves.sort()
    log("SONS %s : %d sons calcules en cours ; les plus proches : %s" % (quand, len(trouves), " ; ".join("%s (%s) a %.0f m" % (b, c, d) for d, b, c in trouves[:8])))


def vue(monde, quand):
    pc, pion = joueur(monde)
    cam = pc.get_editor_property("player_camera_manager") if pc else None
    if cam:
        cible = cam.get_view_target() if hasattr(cam, "get_view_target") else None
        log("VUE %s : champ de vision %.1f ; camera %s ; cible %s" % (quand, cam.get_fov_angle(), cam.get_class().get_name(), cible.get_class().get_name() if cible else "?"))
    if pion and quand == "a la hanche":
        for c in pion.get_components_by_class(unreal.CameraComponent):
            log("VUE composant camera %s : champ %.1f, actif %s" % (c.get_name(), c.get_editor_property("field_of_view"), c.is_active()))


def etat_course(monde, quand):
    pc, pion = joueur(monde)
    comp = composant(pion)
    try:
        log("COURSE %s : vitesse %.0f cm/s ; energie du pack %.1f / %.1f ; allure %s" % (
            quand, pion.get_velocity().length(), comp.get_editor_property("Energy"), comp.get_editor_property("Energy Maximal"), pion.get_editor_property("Gait")))
    except Exception as ex:
        log("COURSE %s : illisible (%s)" % (quand, str(ex)[:120]))


def appeler(monde, nom, *args):
    pc, pion = joueur(monde)
    comp = composant(pion)
    try:
        r = comp.call_method(nom, args) if args else comp.call_method(nom)
        log("R : fonction du pack « %s » -> %s" % (nom, str(r)[:160]))
        return r
    except Exception as ex:
        log("R : fonction du pack « %s » : erreur %s" % (nom, str(ex)[:200]))


def conditions(monde):
    """Les conditions que le pack verifie avant de recharger (fonction « AC Reload »), une par une."""
    pc, pion = joueur(monde)
    comp = composant(pion)
    for nom in ("AC Reload", "AC Has Fire Weapon in Hands", "AC Find All AMMO Of Active Weapon In Inventory", "AC Current AMMO Less Then Max",
                "If Current AMMO Loaded In Weapon Is NULL", "IsOwnerAlive"):
        appeler(monde, nom)
    try:
        info = comp.call_method("Get Active Weapon Info", (True,))
        log("R : arme en main (donnees du pack) : %s" % str(info[0].export_text() if hasattr(info[0], "export_text") else info)[:1400])
        log("R : maximum du chargeur avec accessoires -> %s" % str(comp.call_method("Get Max Quantity of AMMO With Modifications", (info[0],))))
    except Exception as ex:
        log("R : donnees de l'arme illisibles (%s)" % str(ex)[:300])
    for var in ("CheckWallFindWallStateCache",):
        try:
            log("R : variable « %s » = %s" % (var, str(comp.get_editor_property(var))[:300]))
        except Exception:
            pass
    try:
        for c in pion.get_components_by_class(unreal.SkeletalMeshComponent):
            inst = c.get_anim_instance()
            if inst:
                log("R : courbe ProhibitReloading sur %s = %s" % (c.get_name(), inst.get_curve_value("ProhibitReloading")))
    except Exception as ex:
        log("R : courbe illisible (%s)" % str(ex)[:120])


def photo(monde, nom):
    etat["n"] += 1
    log("CAPTURE %d = %s" % (etat["n"], nom))
    cmd(monde, "shot showui")


def appui(nom, duree):
    """Deux etapes : enfoncer l'action, puis la relacher."""
    return [(0.0, lambda m: etat.__setitem__("tenir", etat["tenir"] + [nom])), (duree, lambda m: etat.__setitem__("tenir", [x for x in etat["tenir"] if x != nom]))]


def programme():
    f = []
    f += [(6.0, lambda m: sons(m, "au repos")), (0.5, lambda m: vue(m, "a la hanche")), (0.2, lambda m: photo(m, "au repos"))]
    f += appui("IA_Round_MouseWheel", 0.12)
    f += [(3.0, lambda m: log("R : compteurs arme en main : %s" % compteurs(m)))]
    f += appui("IA_RightMouseButton", 2.0)[:1] + [(2.0, lambda m: vue(m, "en visee"))] + [(0.1, lambda m: etat.__setitem__("tenir", []))]
    for i in range(3):
        f += [(0.7, lambda m: None)] + appui("IA_LeftMouseButton", 0.12)
    f += [(1.0, lambda m: log("R : compteurs apres 3 tirs : %s" % compteurs(m)))]
    f += [(0.2, lambda m: log("R : appui court sur R (0,15 s)"))] + appui("IA_R_Button", 0.15)
    f += [(0.6, lambda m: photo(m, "0,6 s apres R")), (3.4, lambda m: log("R : compteurs 4 s apres R court : %s" % compteurs(m)))]
    f += [(0.2, lambda m: conditions(m))]
    f += [(0.2, lambda m: appeler(m, "Start Reloading")), (4.0, lambda m: log("R : compteurs 4 s apres l'appel direct de « Start Reloading » : %s" % compteurs(m)))]
    f += [(0.5, lambda m: etat_course(m, "avant"))]
    f += [(0.0, lambda m: etat.__setitem__("marche", True))] + appui("IA_LeftShiftButton", 0.2)
    for i in range(6):
        f += [(1.0, lambda m, i=i: etat_course(m, "%d s" % (i + 1)))]
    f += [(0.0, lambda m: etat.__setitem__("marche", False)), (3.0, lambda m: etat_course(m, "3 s apres l'arret"))]
    f += [(0.5, lambda m: sons(m, "a la fin")), (0.5, lambda m: photo(m, "a la fin")), (1.5, lambda m: fin(m))]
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
        if etat.get("marche") and pion:
            pion.add_movement_input(pion.get_actor_forward_vector(), 1.0, False)
        if etat["tenir"]:
            sous = etat.get("sous") or unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
            etat["sous"] = sous
            for nom in etat["tenir"]:
                if nom in actions and sous:
                    sous.inject_input_vector_for_action(actions[nom], unreal.Vector(1.0, 0.0, 0.0), [], [])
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
        if etat["erreurs"] <= 5:
            unreal.log_error("TJ1 ENQUETE : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 8:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
