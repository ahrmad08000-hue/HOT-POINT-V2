# Session Joueur (TJ1) : controle SANS FENETRE des 6 defauts de l'essai du createur du 14/11 (12/20) et de notre interface de jeu.
#   .\Tools\joueur\controle.ps1 -Script controle_essai2 -Dossier essai2
# Captures numerotees (interface comprise) et lignes « TJ1 ESSAI2 » au journal :
#   interface au repos ; touche 2 puis 1 (cases d'armes) ; 9 tirs (chargeur au quart) ; R (barre d'avancee, chargeur plein) ;
#   changement d'arme image par image ; course jusqu'a l'essoufflement (endurance tenue par le serveur) ; saut ;
#   champ de vision a 110 puis en visee ; etats d'essai du dessin (planche 2) ; page des reglages ; sons joues.
import unreal

IN = "/Game/RPG_Engine/Inputs/"
etat = {"attente": 40.0, "tenir": [], "t": 0.0, "file": [], "erreurs": 0, "n": 0, "tourne": 0.0}
actions = {}


def log(t):
    unreal.log_warning("TJ1 ESSAI2 : " + t)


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


def tirer_jusqu_au_quart(monde):
    """Ajoute en tete du programme autant de tirs qu'il faut pour laisser 3 balles (ou le quart) dans le chargeur."""
    try:
        chargeur = int(compteurs(monde).get("AmmoinClip", "0"))
    except Exception:
        chargeur = 0
    reste = 3 if chargeur <= 12 else chargeur // 4
    tirs = []
    for i in range(max(0, min(chargeur - reste, 30))):
        tirs += appui("IA_LeftMouseButton", 0.08) + [(0.3, lambda m: None)]
    log("TIRS : chargeur %d, %d tirs prevus" % (chargeur, len(tirs) // 3))
    etat["file"][0:0] = tirs


def programme():
    f = []
    f += [(6.0, lambda m: photo(m, "au repos")), (0.2, lambda m: arme(m, "au depart")), (0.1, lambda m: vue(m, "a la hanche, reglage 90"))]
    # la molette sort l'arme longue (case 1), puis passe a l'arme de poing (case 2) : le changement d'arme, image par image
    f += [(0.0, lambda m: cmd(m, "HotPoint.JoueurPack.Arme suivante"))] + [(2.5, lambda m: arme(m, "apres un cran de molette")), (0.1, lambda m: photo(m, "arme longue en main"))]
    f += [(0.0, lambda m: cmd(m, "HotPoint.JoueurPack.Arme suivante"))]
    for i, d in enumerate((0.15, 0.3, 0.3, 0.3, 0.4, 0.6)):
        f += [(d, lambda m, i=i: photo(m, "changement d'arme, image %d" % (i + 1))), (0.0, lambda m, i=i: arme(m, "changement, image %d" % (i + 1)))]
    f += [(1.5, lambda m: arme(m, "apres le changement"))]
    # tirer jusqu'au quart du chargeur (le nombre de tirs est calcule sur le chargeur lu), puis recharger
    f += [(0.3, tirer_jusqu_au_quart)]
    f += [(0.8, lambda m: arme(m, "apres les tirs")), (0.1, lambda m: photo(m, "chargeur au quart ou moins"))]
    f += appui("IA_R_Button", 0.15) + [(0.7, lambda m: photo(m, "pendant le rechargement")), (0.1, lambda m: arme(m, "pendant le rechargement"))]
    f += [(3.5, lambda m: arme(m, "4 s apres R"))]
    # ranger l'arme n'est pas necessaire pour courir : la course, en rond, jusqu'a l'essoufflement
    f += [(0.3, lambda m: endurance(m, "avant la course")), (0.0, poser("marche", True)), (0.0, poser("tourne", 35.0)), (0.0, lambda m: etat.__setitem__("tenir", etat["tenir"] + ["IA_LeftShiftButton"]))]
    for i in range(10):
        f += [(3.0, lambda m, i=i: endurance(m, "course %d s" % ((i + 1) * 3)))]
        if i == 2:
            f += [(0.0, lambda m: photo(m, "en course (endurance qui baisse)"))]
        if i == 8:
            f += [(0.0, lambda m: photo(m, "essouffle ?"))]
    f += [(0.0, lambda m: etat.__setitem__("tenir", [])), (0.0, poser("marche", False)), (0.0, poser("tourne", 0.0))]
    f += [(1.0, lambda m: endurance(m, "1 s apres l'arret")), (3.0, lambda m: endurance(m, "4 s apres l'arret"))]
    f += [(0.0, lambda m: endurance(m, "avant le saut"))] + appui("IA_SpaceButton", 0.15) + [(0.6, lambda m: endurance(m, "0,7 s apres le saut"))]
    # le champ de vision
    f += [(2.0, lambda m: cmd(m, "HotPoint.Reglages.ChampDeVision 110")), (0.8, lambda m: vue(m, "a la hanche, reglage 110")), (0.1, lambda m: photo(m, "champ de vision 110"))]
    f += appui("IA_RightMouseButton", 2.0)[:1] + [(2.0, lambda m: vue(m, "en visee, reglage 110")), (0.1, lambda m: etat.__setitem__("tenir", []))]
    f += [(0.5, lambda m: cmd(m, "HotPoint.Reglages.ChampDeVision 70")), (0.8, lambda m: vue(m, "a la hanche, reglage 70")), (0.1, lambda m: photo(m, "champ de vision 70"))]
    f += [(0.3, lambda m: cmd(m, "HotPoint.Reglages.ChampDeVision 90"))]
    # les etats du dessin (planche 2), valeurs d'essai du developpement
    f += [(0.5, lambda m: cmd(m, "HotPoint.Interface.Demo 1")), (0.8, lambda m: photo(m, "etats d'essai 1 (gilet entame, endurance et munitions au quart)"))]
    f += [(0.2, lambda m: cmd(m, "HotPoint.Interface.Demo 2")), (0.8, lambda m: photo(m, "etats d'essai 2 (vie basse, essouffle, chargeur vide, rechargement)"))]
    f += [(0.2, lambda m: cmd(m, "HotPoint.Interface.Demo 0"))]
    # la page des reglages
    f += [(0.5, lambda m: cmd(m, "HotPoint.Menu.Reglages")), (1.0, lambda m: photo(m, "reglages (champ de vision)")), (0.3, lambda m: cmd(m, "HotPoint.Menu"))]
    f += [(0.5, lambda m: sons(m, "a la fin")), (1.0, lambda m: fin(m))]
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
            unreal.log_error("TJ1 ESSAI2 : erreur : %s" % e)
        etat["attente"] = 1.0
        if etat["erreurs"] > 10:
            fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
