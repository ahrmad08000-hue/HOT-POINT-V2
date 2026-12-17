"""Vérification en partie du joueur FPS. Utiliser avec -Deroule fps."""
import unreal

role = "client2" if "-TJ1Role=client2" in unreal.SystemLibrary.get_command_line() else "client1"
etat = {"temps": 0.0, "pas": -1, "deja": set()}


def noter(message):
    unreal.log_warning("TJ1 RESEAU %s : %s" % (role, message))


def fois(n):
    if n in etat["deja"]:
        return False
    etat["deja"].add(n)
    return True


def finir(monde, ok):
    noter("FINI" if ok else "ABANDON")
    unreal.unregister_slate_post_tick_callback(etat["h"])
    # Le lanceur attend les deux fins avant de fermer les clients.


def tic(dt):
    m = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if not m:
        return
    try:
        etat["temps"] += dt
        if etat["temps"] > 110:
            finir(m, False)
            return
        pc = unreal.GameplayStatics.get_player_controller(m, 0)
        pawn = pc.get_controlled_pawn() if pc else None
        if not pawn or not pawn.get_name().startswith("BP_BaseCharacter"):
            return
        joueurs = unreal.GameplayStatics.get_all_actors_of_class(m, pawn.get_class())
        if len(joueurs) < 2:
            return
        if "debut" not in etat:
            etat["debut"] = etat["temps"]
            etat["actions"] = {n: unreal.load_asset("/Game/MultiplayerFPSKIT/Input/Actions/IA_" + n)
                               for n in ("Move", "Jump", "Shoot", "Reload")}
            etat["entrees"] = unreal.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
            noter("DEPART FPS " + pawn.get_name())
        t = etat["temps"] - etat["debut"]
        if 1 <= t < 10:
            etat["image"] = etat.get("image", 0) + 1
            for j in joueurs:
                z = j.get_actor_location().z
                pose = [j.mesh.get_socket_location(n).z - z for n in ("head", "foot_l", "foot_r")]
                unreal.log_warning("TJ1 IMAGES : image %d | %s | %.2f s | hauteur %.1f cm | vitesse verticale %.1f cm/s"
                                   " | tete %.1f cm | pied gauche %.1f cm | pied droit %.1f cm" %
                                   (etat["image"], j.get_name(), t, z, j.get_velocity().z, *pose))
        if etat["pas"] != int(t):
            etat["pas"] = int(t)
            noter("FPS compte t=%d chargeur=%d max=%d reserve=%d recharge=%.2f" % (int(t), *pawn.lire_balles_fps()))
            for j in joueurs:
                pos = j.get_actor_location()
                noter("FPS t=%d %s pos=%.1f,%.1f,%.1f vitesse=%.1f vie=%.1f" %
                      (t, j.get_name(), pos.x, pos.y, pos.z, j.get_velocity().length(), unreal.HotPointPackJoueur.sante_de(j)))

        def commander(c):
            unreal.SystemLibrary.execute_console_command(m, c)

        def presser(n, x=1., y=0.):
            etat["entrees"].inject_input_vector_for_action(etat["actions"][n], unreal.Vector(x, y, 0.), [], [])

        if role == "client2":
            if 2 <= t < 4:
                presser("Move", 0., 1.)
            if 2.68 <= t < 3.08:
                presser("Jump")
            if t > 5 and fois("refus"):
                for action in ("ROS_ApplyDamage", "ROS_SetWalkSpeed", "ROS_ActorOffset", "Load_Transform"):
                    commander("HotPoint.Tricheur.Appel " + action + "|900")
            if 7 <= t < 7.5:
                presser("Shoot")
            if 9 <= t < 9.18:
                presser("Reload")
            if t > 11.6 and fois("viserFusil"):
                commander("HotPoint.JoueurPack.Touche RightMouseButton tenir")
            if t > 12.6 and fois("viseurFusil"):
                commander("HotPoint.JoueurPack.MesureViseur fusil")
                commander("shot showui")
            if t > 12.8 and fois("finViseeFusil"):
                commander("HotPoint.JoueurPack.Touche RightMouseButton lacher")
            if t >= 13 and fois("case"):
                commander("HotPoint.JoueurPack.Arme 1")
            if 15 <= t < 15.18:
                presser("Shoot")
            if t > 15.5 and fois("viser"):
                commander("HotPoint.JoueurPack.Touche RightMouseButton tenir")
            if t > 16.8 and fois("viseur"):
                commander("HotPoint.JoueurPack.MesureViseur pistolet")
                vue = pc.player_camera_manager.get_camera_location()
                noter("FPS visee=%s case=%s camera=%s" % (pawn.vise_fps(), pawn.case_fps(), vue))
                for objet in pawn.get_attached_actors():
                    noter("FPS attache %s position=%s" % (objet.get_name(), objet.get_actor_location()))
                    for mesh in objet.get_components_by_class(unreal.SkeletalMeshComponent):
                        noter("FPS maillage %s centre=%s" % (mesh.get_name(), unreal.SystemLibrary.get_component_bounds(mesh)[0]))
                commander("shot showui")
            if t > 17.5 and fois("finVisee"):
                commander("HotPoint.JoueurPack.Touche RightMouseButton lacher")
        if t > 8 and fois("image"):
            commander("shot showui")
        if t > 18:
            finir(m, True)
    except Exception as exc:
        unreal.log_error("FPS sonde %s %s" % (role, exc))
        finir(m, False)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
noter("sonde FPS chargee")
