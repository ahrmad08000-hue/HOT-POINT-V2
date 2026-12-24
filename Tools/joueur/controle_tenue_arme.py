# Revue du 24/12 : la tenue du fusil sur le corps entier (vue de dos, des yeux, puis de côté par une caméra), avec les angles mesurés :
#   .\Tools\joueur\controle.ps1 -Script controle_tenue_arme -Dossier tenue -LigneEnPlus "-Lobby"
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None}


def log(t):
    unreal.log_warning("TENUE : " + t)


def c(texte):
    return lambda monde: unreal.SystemLibrary.execute_console_command(monde, texte)


def photo(nom):
    def f(monde):
        log("CAPTURE " + nom)
        unreal.SystemLibrary.execute_console_command(monde, "shot showui")
    return f


def autour(recul, cap):
    """Une caméra à hauteur d'épaule, derrière le joueur (cap 0) ou sur son côté"""
    def f(monde):
        pion = unreal.GameplayStatics.get_player_pawn(monde, 0)
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        r = pion.get_actor_rotation()
        d = unreal.MathLibrary.get_forward_vector(unreal.Rotator(0.0, 0.0, r.yaw + cap))
        ou = pion.get_actor_location() - d * recul + unreal.Vector(0, 0, 95)
        cam = unreal.GameplayStatics.get_actor_of_class(monde, unreal.CameraActor)
        if not cam:
            unreal.SystemLibrary.execute_console_command(monde, "summon /Script/Engine.CameraActor")
            cam = unreal.GameplayStatics.get_actor_of_class(monde, unreal.CameraActor)
        if not cam:
            log("pas de caméra")
            return
        cam.set_actor_location(ou, False, True)
        cam.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(ou, pion.get_actor_location() + unreal.Vector(0, 0, 50)), True)
        pc.set_view_target_with_blend(cam)
    return f


def mesure(nom):
    """Dans le repère du joueur (X devant, Y droite, Z haut) : os et arme"""
    def f(monde):
        pion = unreal.GameplayStatics.get_player_pawn(monde, 0)
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        T = pion.get_actor_transform()
        log("%s : corps %.0f, regard %.0f" % (nom, pion.get_actor_rotation().yaw, pc.get_control_rotation().yaw))
        for m in pion.get_components_by_class(unreal.SkeletalMeshComponent):
            a = m.get_skeletal_mesh_asset()
            log("  maillage %s = %s, visible %s, tourné %s, anim %s" % (m.get_name(), a.get_name() if a else None, m.is_visible(), m.get_editor_property("relative_rotation"), m.get_anim_instance().get_class().get_name() if m.get_anim_instance() else None))
            if m.get_name() not in ("CharacterMesh0",):
                continue
            for os_ in ("pelvis", "spine_05", "neck_01", "head", "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r", "upperarm_l", "lowerarm_l", "hand_l", "ik_hand_gun"):
                p = unreal.MathLibrary.inverse_transform_location(T, m.get_socket_location(os_))
                log("    %s %.0f %.0f %.0f" % (os_, p.x, p.y, p.z))
        for o in pion.get_attached_actors():
            r = unreal.MathLibrary.inverse_transform_rotation(T, o.get_actor_rotation())
            p = unreal.MathLibrary.inverse_transform_location(T, o.get_actor_location())
            log("  objet %s caché %s en %.0f %.0f %.0f, tourné p%.0f y%.0f r%.0f, sur %s" % (o.get_class().get_name(), o.get_editor_property("hidden"), p.x, p.y, p.z, r.pitch, r.yaw, r.roll, o.get_attach_parent_socket_name()))
        for k in pion.get_components_by_class(unreal.CameraComponent):
            p = unreal.MathLibrary.inverse_transform_location(T, k.get_world_location())
            r = unreal.MathLibrary.inverse_transform_rotation(T, k.get_world_rotation())
            log("  caméra %s en %.0f %.0f %.0f y%.0f" % (k.get_name(), p.x, p.y, p.z, r.yaw))
    return f


NOMS = ("BasePoseLoc", "BasePoseRot", "ItemPoseLoc", "ItemPoseRot", "AimLocRep", "AimRotRep", "BaseAimRepLoc", "Base Aim Rep Loc", "BaseAimRepRot", "AimOffset", "Hand_R_SocketOffset", "Hand_L_SocketOffset",
        "HandLocation", "HandRotation", "FreeAimTransform", "CamRotOffset", "CamRotOffsets", "HandTransforms", "IkHandGunSocketOffset", "Ik Hand Gun Socket Offset", "AimTransform", "HandIK", "LeftHandIK", "WeaponLoc", "PoseLoc", "BaseLocRep", "BaseRotRep", "WeaponAlpha", "RepBasePoseAlpha", "HandTargetLocation", "HandTargetRotation", "AimLoc", "AimRot", "SelectedPose", "IsAim", "IsAiming", "WeaponValues", "WeaponActorRef", "SpawnedItem", "ProceduralValues", "PlayerRef", "IsAkimbo", "MeleeAlpha", "BP AC Procedural Animation")


def cibles(monde):
    pion = unreal.GameplayStatics.get_player_pawn(monde, 0)
    m = [x for x in pion.get_components_by_class(unreal.SkeletalMeshComponent) if x.get_name() == "CharacterMesh0"][0]
    L = [("joueur", pion), ("anim", m.get_anim_instance())]
    L += [("composant " + k.get_name(), k) for k in pion.get_components_by_class(unreal.ActorComponent) if "Procedural" in k.get_name()]
    L += [("lié " + str(i), x) for i, x in enumerate(unreal.HotPointEssaiAnim.instances_liees(m))] if hasattr(unreal, "HotPointEssaiAnim") else []
    return m, pion, L


def lire(monde):
    m, pion, L = cibles(monde)
    for nom, o in L:
        for p in NOMS:
            try:
                log("LU %s.%s = %s" % (nom, p, str(o.get_editor_property(p))[:200]))
            except Exception:
                pass


def pousser(cible, prop, v):
    def f(monde):
        m, pion, L = cibles(monde)
        o = dict(L).get(cible)
        try:
            o.set_editor_property(prop, v)
            log("POUSSE %s.%s = %s" % (cible, prop, v))
        except Exception as x:
            log("REFUS %s.%s : %s" % (cible, prop, str(x)[:120]))
    return f


def mains(monde):
    m, pion, L = cibles(monde)
    T = pion.get_actor_transform()
    log("   " + " ; ".join("%s %.0f %.0f %.0f" % ((k,) + unreal.MathLibrary.inverse_transform_location(T, m.get_socket_location(k)).to_tuple()) for k in ("ik_hand_gun", "hand_r", "hand_l")))


def essais(*reglages):
    """Chaque réglage : les os, puis une photo de côté et une de trois quarts"""
    L = []
    for r in reglages:
        L += [(0.1, c("HotPoint.FPS.TenueArme " + r)), (0.8, mains), (0.0, autour(200.0, 90.0)), (0.4, photo(r + " côté")), (0.2, autour(200.0, 215.0)), (0.4, photo(r + " trois quarts"))]
    return L


def armes():
    """Chaque arme : de côté, de trois quarts, puis la vue par les yeux (la vue choisie par le joueur est remise à la fin)"""
    L = []
    for a in ("", "PISTOLET_LOURD", "MITRAILLETTE", "FUSIL_POMPE", "FUSIL_PRECISION", "MITRAILLEUSE", "PISTOLET"):
        if a == "PISTOLET":
            L += [(0.0, c("HotPoint.JoueurPack.Arme 1"))]
        elif a:
            L += [(0.0, c("HotPoint.ArmesMains.Donner " + a)), (0.4, c("HotPoint.JoueurPack.Arme 0"))]
        n = a or "FUSIL_ASSAUT"
        L += [(1.6, mains), (0.0, autour(200.0, 90.0)), (0.3, photo(n + " côté")), (0.2, autour(200.0, 215.0)), (0.3, photo(n + " trois quarts")), (0.2, yeux(1)), (1.0, photo(n + " yeux")), (0.2, yeux(3))]
    return L


def yeux(vue):
    def f(monde):
        unreal.SystemLibrary.execute_console_command(monde, "HotPoint.JoueurPack.Vue %d" % vue)
        pc = unreal.GameplayStatics.get_player_controller(monde, 0)
        pc.set_view_target_with_blend(unreal.GameplayStatics.get_player_pawn(monde, 0))
    return f


PLAN = [
    (6.0, c("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, c("HotPoint.Lobby.Demander camp 1")), (1.5, c("HotPoint.Lobby.Demander pret 1")),
    (27.0, mesure("dos")),
] + armes()


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    pc = unreal.GameplayStatics.get_player_controller(monde, 0) if monde else None
    if pc is None:
        return
    if etat["t"] is None:
        etat["t"] = 0.0
        log("DEPART")
        return
    etat["t"] += dt
    while etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
        attente, action = PLAN[etat["i"]]
        etat["t"] -= attente
        etat["i"] += 1
        action(monde)
    if etat["i"] >= len(PLAN) and etat["t"] > 2.0:
        log("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        unreal.SystemLibrary.execute_console_command(monde, "quit")


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
