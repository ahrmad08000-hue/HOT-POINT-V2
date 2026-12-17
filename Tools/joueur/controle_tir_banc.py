"""Banc de tir sur le vrai lanceur (joueur FPS), avant et après le passage « tir comme Call of Duty » (fiche 02, (m)).
Exécuter : Tools\\joueur\\controle.ps1 -Script controle_tir_banc -Dossier <dossier>
Mesure, sans rien décider : durée de la visée (champ de vision), courbe du recul pendant une rafale visée puis son retour,
marques de touche reçues du serveur, et prend des images (hanche, visée, milieu de rafale, impacts sur un mur).
Les lignes « TIRBANC » du journal sont lues par Tools/joueur/bilan_tir_banc.py.
"""
import unreal as u

etat = {"t": 0.0, "etape": 0, "debut": None}


def noter(message):
    u.log_warning("TIRBANC " + message)


def tic(dt):
    w = u.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if not w:
        return
    pc = u.GameplayStatics.get_player_controller(w, 0)
    p = pc.get_controlled_pawn() if pc else None
    if not p or not p.get_name().startswith("BP_BaseCharacter"):
        return
    etat["t"] += dt
    t = etat["t"]

    def cmd(c):
        u.SystemLibrary.execute_console_command(w, c, pc)

    def presser(n):
        etat["entrees"].inject_input_vector_for_action(etat["actions"][n], u.Vector(1, 0, 0), [], [])

    def mesure(nom):
        r = pc.get_control_rotation()
        cam = pc.player_camera_manager
        vue = cam.get_camera_rotation()
        noter("%s t=%.3f pitch=%.3f yaw=%.3f fov=%.2f balles=%s visee=%s image=%.3f roulis=%.3f" % (
            nom, t, r.pitch, r.yaw, cam.get_fov_angle(), p.lire_balles_fps()[0], p.vise_fps(), vue.pitch, vue.roll))

    try:
        i = etat["etape"]
        if i == 0 and t > 6:
            cmd("HotPoint.MenusPack.Memoriser")
            etat["actions"] = {n: u.load_asset("/Game/MultiplayerFPSKIT/Input/Actions/IA_" + n) for n in ("Shoot", "Reload")}
            etat["entrees"] = u.find_object(None, "/Engine/Transient.GameEngine_0:LocalPlayer_0.EnhancedInputLocalPlayerSubsystem_0")
            etat["etape"] = 1
        elif i == 1 and t > 24:
            # une cible : le civil le plus proche, posé à 10 m devant le joueur, immobile ; le joueur le regarde
            civils = [a for a in u.GameplayStatics.get_all_actors_of_class(w, u.Pawn) if a.get_name().startswith("HotPointCivil")]
            ici = p.get_actor_location()
            if civils:
                c = min(civils, key=lambda a: (a.get_actor_location() - ici).length())
                c.set_actor_location(ici + p.get_actor_forward_vector() * 1000 + u.Vector(0, 0, 0), False, True)
                etat["cible"] = c
                noter("CIBLE %s a %.1f m" % (c.get_name(), (c.get_actor_location() - ici).length() / 100))
            else:
                noter("CIBLE aucune")
            etat["etape"] = 2
        elif i == 2 and t > 25:
            c = etat.get("cible")
            if c:
                vise = c.get_actor_location() + u.Vector(0, 0, 30)
                pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(pc.player_camera_manager.get_camera_location(), vise))
            mesure("HANCHE")
            cmd("shot showui")
            etat["etape"] = 3
        elif i == 3 and t > 26:
            cmd("HotPoint.JoueurPack.Touche RightMouseButton tenir")
            etat["visee_debut"] = t
            etat["etape"] = 4
        elif i == 4:
            mesure("VISEE")
            if t > etat["visee_debut"] + 0.6:
                cmd("shot showui")
                etat["etape"] = 5
                etat["rafale_debut"] = t + 0.3
        elif i == 5 and t > etat["rafale_debut"]:
            # rafale visée de 1,5 s, tenue (tir automatique du fusil)
            presser("Shoot")
            mesure("RAFALE")
            if t > etat["rafale_debut"] + 0.5 and "img" not in etat:
                etat["img"] = 1
                cmd("shot showui")
            if t > etat["rafale_debut"] + 1.5:
                etat["etape"] = 6
                etat["retour_debut"] = t
        elif i == 6:
            mesure("RETOUR")
            if t > etat["retour_debut"] + 1.0:
                cmd("HotPoint.JoueurPack.Touche RightMouseButton lacher")
                etat["etape"] = 7
        elif i == 7 and t > etat["retour_debut"] + 1.4:
            # un mur : la façade à droite ; on tire au coup par coup à la hanche et on regarde les impacts
            r = pc.get_control_rotation()
            pc.set_control_rotation(u.Rotator(-5, r.yaw + 90, 0))
            etat["etape"] = 8
            etat["mur_debut"] = t + 0.3
        elif i == 8 and t > etat["mur_debut"]:
            presser("Shoot")
            if t > etat["mur_debut"] + 0.6:
                etat["etape"] = 9
        elif i == 9 and t > etat["mur_debut"] + 0.75:
            cmd("shot showui")
            etat["etape"] = 10
        elif i == 10 and t > etat["mur_debut"] + 2:
            noter("FIN")
            u.unregister_slate_post_tick_callback(etat["h"])
            cmd("HotPoint.MenusPack.Remettre")
            cmd("quit")
    except Exception as exc:
        u.log_error("TIRBANC erreur %s" % exc)
        u.unregister_slate_post_tick_callback(etat["h"])
        u.SystemLibrary.execute_console_command(w, "HotPoint.MenusPack.Remettre", pc)
        u.SystemLibrary.execute_console_command(w, "quit", pc)


etat["h"] = u.register_slate_post_tick_callback(tic)
noter("sonde chargee")
