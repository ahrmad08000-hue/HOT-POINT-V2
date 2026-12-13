# TJ1 (14/11) : controle du pack RPG_Engine lance SANS FENETRE (Saved/Claude/TJ1/photos_jouer.ps1 -Nom photos_pack -Lanceur <lanceur>).
# Dans le jeu : attend l'apparition, ecrit les classes et les touches du pack, capture ; marche 3 s (AddMovementInput) ; puis appuie sur
# les VRAIES actions d'entree du pack (Enhanced Input, injection) : clic droit (viser), clic gauche (tirer), capture a chaque etape ;
# sonde d'etat ; ferme. Lignes du journal : « TJ1 PACK ». Captures avec l'interface : commande « shot showui ».
import unreal

IN = "/Game/RPG_Engine/Inputs/"
etat = {"pas": "attendre", "attente": 40.0, "erreurs": 0, "depart": None, "tenir": [], "n": 0, "t": 0.0}
actions = {}


def log(t):
    unreal.log_warning("TJ1 PACK : " + t)


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def dossier():
    ligne = unreal.SystemLibrary.get_command_line()
    nom = "photos"
    for mot in ligne.split():
        if mot.startswith("-TJ1Dossier="):
            nom = mot.split("=", 1)[1]
    return unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/" + nom


def photo(monde, nom):
    etat["n"] += 1
    log("CAPTURE %d = %s" % (etat["n"], nom))
    cmd(monde, "shot showui")
    # deuxieme chemin (sans l'interface) : sur la carte du pack la commande de console n'arrive pas au jeu (constat du 14/11, 16 h 25)
    try:
        unreal.AutomationLibrary.take_high_res_screenshot(1600, 900, "%s/vue_%d.png" % (dossier(), etat["n"]))
    except Exception as ex:
        if etat["n"] == 1:
            log("capture haute resolution refusee : %s" % str(ex)[:120])


def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    log("FINI")
    cmd(monde, "quit")
    try:
        unreal.SystemLibrary.quit_game(monde, unreal.GameplayStatics.get_player_controller(monde, 0), unreal.QuitPreference.QUIT, False)
    except Exception as ex:
        log("fermeture par quit_game refusee : %s" % str(ex)[:120])


def son_debut(monde):
    """Enregistre la sortie du son du jeu (fichier WAV) : la preuve sans oreille que les tirs s'entendent (mesurer_son.py)."""
    try:
        # la bibliotheque du son n'a pas de nom Python en jeu : on l'appelle par son nom de fonction
        etat["mixeur"] = unreal.get_default_object(unreal.load_class(None, "/Script/AudioMixer.AudioMixerBlueprintLibrary"))
        etat["mixeur"].call_method("StartRecordingOutput", (monde, 30.0, None))
        etat["son"] = etat["t"]
        log("SON : enregistrement commence")
    except Exception as ex:
        log("SON : enregistrement refuse (%s)" % str(ex)[:150])


def son_fin(monde):
    if "son" not in etat:
        return
    try:
        etat["mixeur"].call_method("StopRecordingOutput", (monde, unreal.AudioRecordingExportType.WAV_FILE, "son_tirs", dossier(), None, None))
        log("SON : enregistrement ecrit dans %s/son_tirs.wav, duree %.1f s" % (dossier(), etat["t"] - etat["son"]))
    except Exception as ex:
        log("SON : ecriture refusee (%s)" % str(ex)[:150])


def suite(nom, attente):
    etat["pas"], etat["attente"] = nom, attente


def touches():
    imc = unreal.load_asset(IN + "IMC_RPG_Engine")
    if not imc:
        log("contexte d'entrees IMC_RPG_Engine introuvable")
        return
    liste = []
    try:
        liste = list(imc.get_editor_property("default_key_mappings").get_editor_property("mappings"))
    except Exception as e:
        log("touches : default_key_mappings illisible (%s)" % str(e)[:80])
    par_action = {}
    for m in liste:
        a = m.get_editor_property("action")
        k = m.get_editor_property("key")
        nom = a.get_name() if a else "?"
        if a:
            actions[nom] = a
        try:
            touche = k.export_text().replace("(KeyName=", "").replace(")", "").replace('"', "")
        except Exception:
            touche = str(k)
        par_action.setdefault(nom, []).append(touche)
    log("touches : %d liaisons, %d actions" % (len(liste), len(par_action)))
    for nom in sorted(par_action):
        log("TOUCHE %s = %s" % (nom, ", ".join(par_action[nom])))


def lire(o, nom):
    try:
        v = o.get_editor_property(nom)
    except Exception:
        return "illisible"
    if isinstance(v, unreal.Object):
        return v.get_name()
    return str(v)[:160]


def sonde(monde, pc, pion, quand):
    classe = unreal.load_class(None, "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C")
    comp = pion.get_component_by_class(classe) if pion and classe else None
    if comp:
        log("SONDE %s : arme en main = %s (indice %s) ; armes = %s ; donnees de l'arme = %s" % (
            quand, lire(comp, "WeaponInHandsActor_Ref"), lire(comp, "WeaponInHandsIndex"), lire(comp, "Weapons")[:200], lire(comp, "CurrentWeaponClarData")))
        log("SONDE %s : apparence = %s ; cadence de l'arme = %s" % (quand, lire(comp, "Actual Character Skin"), lire(comp, "CurrentWeaponRateOfFire")))
    if comp:
        try:
            objets = comp.get_editor_property("InventoryItems")
            log("SONDE %s : sac = %d objets" % (quand, len(objets)))
        except Exception as ex:
            log("SONDE %s : sac illisible (%s)" % (quand, str(ex)[:100]))
        log("SONDE %s : munition en cours = %s" % (quand, lire(comp, "Current Ammo Clar Data")))
        try:
            import re
            for i, arme in enumerate(comp.get_editor_property("Weapons")):
                champs = re.findall(r"(\w*[Aa]mmo\w*?)_\d+_[0-9A-F]{32}=([^,()]*)", arme.export_text())
                log("SONDE %s : arme %d : %s" % (quand, i, " ; ".join("%s=%s" % (c, v.split(".")[-1][:40]) for c, v in champs)[:300]))
        except Exception as ex:
            log("SONDE %s : armes illisibles (%s)" % (quand, str(ex)[:100]))
    if pc:
        log("SONDE %s : ecran de chargement = %s ; interface = %s" % (quand, lire(pc, "LoadingScreen"), lire(pc, "WB_GameplayContainer")))
    if pion:
        mailles = []
        for c in pion.get_components_by_class(unreal.SkeletalMeshComponent):
            m = c.get_editor_property("skeletal_mesh_asset")
            mailles.append("%s=%s" % (c.get_name(), m.get_name() if m else None))
        log("SONDE %s : maillages du joueur : %s" % (quand, " ; ".join(mailles)[:700]))
        for c in pion.get_components_by_class(unreal.SkeletalMeshComponent):
            inst = c.get_anim_instance()
            meneur = lire(c, "leader_pose_component")
            log("SONDE %s : animation de %s = %s ; classe reglee = %s ; mode = %s ; meneur = %s ; visible = %s" % (
                quand, c.get_name(), inst.get_class().get_name() if inst else None, lire(c, "anim_class"), lire(c, "animation_mode"), meneur, c.is_visible()))
            if inst and c.get_name() == "Body":
                for n in ("RetargeterTag", "Retargeter Tag", "RetargetAsset", "Retarget Asset", "IKRetargeter", "Retargeter", "SourceMesh", "Source Mesh", "SourceMeshComponent"):
                    v = lire(inst, n)
                    if v != "illisible":
                        log("SONDE %s : instance d'animation du corps : %s = %s" % (quand, n, v))
        log("SONDE %s : vitesse %.0f cm/s" % (quand, pion.get_velocity().length()))
    ecrans = unreal.WidgetLibrary.get_all_widgets_of_class(monde, unreal.UserWidget, True)
    log("SONDE %s : ecrans affiches : %s" % (quand, ", ".join(sorted(set(w.get_class().get_name() for w in ecrans)))[:500]))
    tirs = unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.Actor)
    noms = sorted(set(a.get_class().get_name() for a in tirs if any(m in a.get_class().get_name().lower() for m in ("bullet", "projectile", "shell", "weapon", "pistol", "rifle", "decal", "impact"))))
    log("SONDE %s : acteurs d'armes et de tirs presents : %s" % (quand, ", ".join(noms)[:500]))


def injecter(monde):
    """Chaque image : les actions du pack tenues enfoncees (clic droit, clic gauche...)."""
    if not etat["tenir"]:
        return
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    sous = etat.get("sous")
    if sous is None and pc and not etat.get("sous_cherche"):
        etat["sous_cherche"] = True
        essais = [("fonction (classe, controleur)", lambda: unreal.get_local_player_subsystem(unreal.EnhancedInputLocalPlayerSubsystem, pc)),
                  ("fonction (controleur, classe)", lambda: unreal.get_local_player_subsystem(pc, unreal.EnhancedInputLocalPlayerSubsystem))]
        for chemin in ("/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0",
                       "/Engine/Transient.GameEngine_0:BP_GameInstance_RPG_C_0.LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0"):
            essais.append(("objet " + chemin[-60:], lambda c=chemin: unreal.find_object(None, c)))
        for nom, essai in essais:
            try:
                sous = essai()
                log("entrees : %s -> %s" % (nom, sous.get_class().get_name() if sous else None))
            except Exception as ex:
                log("entrees : %s -> erreur %s" % (nom, str(ex)[:150]))
                sous = None
            if sous:
                break
        etat["sous"] = sous
    if not sous:
        return
    for nom in etat["tenir"]:
        a = actions.get(nom)
        if a:
            sous.inject_input_vector_for_action(a, unreal.Vector(1.0, 0.0, 0.0), [], [])


CARTES = ("/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve", "/Game/RPG_Engine/Map/L_FeaturesOverview_WP.L_FeaturesOverview_WP")


def monde_en_cours():
    for c in CARTES:
        m = unreal.find_object(None, c)
        if m is not None:
            return m
    return None


def tic(dt):
    monde = monde_en_cours()
    if monde is not None:
        try:
            if etat["pas"] in ("marcher", "marcher2"):
                pc = unreal.GameplayStatics.get_player_controller(monde, 0)
                pion = pc.get_controlled_pawn() if pc else None
                if pion:
                    pion.add_movement_input(pion.get_actor_forward_vector(), 1.0, False)
            injecter(monde)
        except Exception as e:
            if etat["erreurs"] < 3:
                unreal.log_error("TJ1 PACK : erreur d'injection : %s" % e)
            etat["erreurs"] += 1
            etat["tenir"] = []
    etat["t"] += dt
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    if monde is None:
        etat["attente"] = 2.0
        return
    try:
        pas(monde)
    except Exception as e:
        unreal.log_error("TJ1 PACK : erreur a l'etape %s : %s" % (etat["pas"], e))
        etat["erreurs"] += 1
        etat["attente"] = 2.0
        if etat["erreurs"] > 4:
            fin(monde)


def pas(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    pion = pc.get_controlled_pawn() if pc else None
    e = etat["pas"]
    if e == "attendre":
        mode = unreal.GameplayStatics.get_game_mode(monde)
        inst = unreal.GameplayStatics.get_game_instance(monde)
        log("mode de jeu = %s ; instance de jeu = %s ; controleur = %s ; pion = %s" % (
            mode.get_class().get_name() if mode else "aucun", inst.get_class().get_name() if inst else "aucune",
            pc.get_class().get_name() if pc else "aucun", pion.get_class().get_name() if pion else "AUCUN"))
        if not etat.get("touches_lues"):
            etat["touches_lues"] = True
            try:
                touches()
            except Exception as ex:
                log("touches : erreur (%s)" % str(ex)[:120])
        if pion is None:
            etat["essais"] = etat.get("essais", 0) + 1
            if etat["essais"] >= 3:
                log("toujours aucun pion apres 3 attentes")
                suite("fin", 3.0)
            else:
                etat["attente"] = 20.0
            return
        p = pion.get_actor_location()
        etat["depart"] = p
        log("joueur apparu en (%.0f ; %.0f ; %.0f) cm" % (p.x, p.y, p.z))
        sonde(monde, pc, pion, "au depart")
        photo(monde, "au depart, arme en main")
        suite("marcher", 3.0)
    elif e == "marcher":
        p = pion.get_actor_location()
        log("apres 3 s de marche : %.1f m parcourus, vitesse %.0f cm/s" % ((p - etat["depart"]).length() / 100.0, pion.get_velocity().length()))
        photo(monde, "en marche")
        etat["tenir"] = ["IA_LeftShiftButton"]
        log("MAJ tenue en marchant (action IA_LeftShiftButton)")
        suite("marcher2", 2.5)
    elif e == "marcher2":
        log("apres 2,5 s de course : vitesse %.0f cm/s" % pion.get_velocity().length())
        etat["tenir"] = []
        suite("prendre", 2.5)
    elif e == "prendre":
        etat["tenir"] = ["IA_Round_MouseWheel"]
        log("molette : un cran (action IA_Round_MouseWheel)")
        suite("prendre_fin", 0.12)
    elif e == "prendre_fin":
        etat["tenir"] = []
        suite("photo_arme", 3.0)
    elif e == "photo_arme":
        sonde(monde, pc, pion, "apres la molette")
        photo(monde, "apres la molette (arme en main ?)")
        suite("munition", 1.0)
    elif e == "munition":
        etat["tenir"] = ["IA_SwitchAmmoType"]
        log("touche V tenue 0,15 s (action IA_SwitchAmmoType)")
        suite("munition_fin", 0.15)
    elif e == "munition_fin":
        etat["tenir"] = []
        suite("munition_sonde", 1.5)
    elif e == "munition_sonde":
        classe = unreal.load_class(None, "/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C")
        comp = pion.get_component_by_class(classe)
        log("apres V : munition en cours = %s" % lire(comp, "Current Ammo Clar Data"))
        suite("recharger", 0.2)
    elif e == "recharger":
        etat["tenir"] = ["IA_R_Button"]
        log("touche R tenue 0,2 s (action IA_R_Button)")
        suite("recharger_fin", 0.2)
    elif e == "recharger_fin":
        etat["tenir"] = []
        suite("photo_recharge", 3.5)
    elif e == "photo_recharge":
        sonde(monde, pc, pion, "apres R")
        photo(monde, "apres R (recharge)")
        son_debut(monde)
        suite("viser", 2.0)
    elif e == "viser":
        etat["tenir"] = ["IA_RightMouseButton"]
        log("clic droit tenu (action IA_RightMouseButton)")
        suite("photo_visee", 2.5)
    elif e == "photo_visee":
        photo(monde, "visee (clic droit tenu)")
        suite("tirer", 1.0)
    elif e == "tirer":
        etat["tenir"] = ["IA_RightMouseButton", "IA_LeftMouseButton"]
        log("clic gauche tenu en plus (action IA_LeftMouseButton)")
        log("SON : silence de reference de 0 a %.1f s, tirs a partir de %.1f s" % (etat["t"] - etat.get("son", etat["t"]) - 0.3, etat["t"] - etat.get("son", etat["t"])))
        suite("photo_tir", 0.6)
    elif e == "photo_tir":
        photo(monde, "tir en visee (clics droit et gauche tenus)")
        log("SON : liste des sons en cours demandee au moteur (lignes LogAudio qui suivent)")
        cmd(monde, "au.Debug.ListWaves")
        suite("sonde_tir", 1.2)
    elif e == "sonde_tir":
        sonde(monde, pc, pion, "pendant le tir")
        etat["tenir"] = []
        suite("tir_hanche", 2.0)
    elif e == "tir_hanche":
        etat["tenir"] = ["IA_LeftMouseButton"]
        log("clic gauche seul tenu")
        suite("photo_hanche", 0.8)
    elif e == "photo_hanche":
        photo(monde, "tir sans viser (clic gauche seul)")
        suite("relache", 1.0)
    elif e == "relache":
        etat["tenir"] = []
        suite("photo_fin", 2.0)
    elif e == "photo_fin":
        sonde(monde, pc, pion, "a la fin")
        son_fin(monde)
        photo(monde, "a la fin")
        suite("fin", 2.0)
    else:
        fin(monde)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
