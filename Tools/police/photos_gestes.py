"""S10 police-swat (13/11) : photos des gestes des policiers à pied (reciblés et adaptés), éditeur AVEC écran (contrôle à l'œil).

  python -I Tools/police/lancer.py photos_gestes --ecran

Carte d'essai /Game/Police/Tests/L_Gestes_Essai (modèle « Default » du moteur : sol, ciel, lumière), créée ou réutilisée. Chaque scène
pose un ou deux personnages (Manny pour le policier, le civil n° 4 pour le voleur) dans une animation, à un instant donné ; les prises
à deux (plaquage, prise par-derrière) partent du même point, comme dans Game Animation Sample. Photos : Saved/Claude/S10/gestes/.
Méthode reprise de Tools/arrestation/photos_poses.py (S5, 11/11).
"""
import math
import os

import unreal

RACINE = unreal.Paths.project_dir()
DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S10", "gestes")
CARTE = "/Game/Police/Tests/L_Gestes_Essai"
MODELE = "/Engine/Maps/Templates/Template_Default"
MANNY = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
CIVIL = "/Game/PNJ/Civils/Civil_04/SKM_Civil_04"
GAS = "/Game/Animations/Reciblees/GameAnimationSample_Police"
GESTES = "/Game/Police/Animations"
# (scène, [(maillage, animation, position, lacet)], instant en fraction de la durée, centre visé, distance de la caméra, angle de vue)
SCENES = [
    ("plaquage", [(MANNY, f"{GAS}/M_relaxed_ragdoll_tackle_run_B_Lfoot_A", (0, 0, 0), 0, "racine"), (CIVIL, f"{GAS}/M_relaxed_ragdoll_tackle_run_B_Lfoot_V", (0, 0, 0), 0, "racine")], 0.45, None, 520, 20),
    ("plaque_au_sol", [(MANNY, f"{GAS}/M_relaxed_ragdoll_tackle_run_B_Lfoot_A", (0, 0, 0), 0, "racine"), (CIVIL, f"{GAS}/M_relaxed_ragdoll_tackle_run_B_Lfoot_V", (0, 0, 0), 0, "racine")], 0.9, None, 520, 20),
    ("prise_par_derriere", [(MANNY, f"{GAS}/M_relaxed_takedown_stand_B_A_", (0, 0, 0), 0, "racine"), (CIVIL, f"{GAS}/M_relaxed_takedown_stand_B_V_", (0, 0, 0), 0, "racine")], 0.6, None, 450, 20),
    ("menotter_au_sol", [(MANNY, f"{GESTES}/AS_Police_Menotter_AuSol", (0, 0, 0), 0), (CIVIL, "/Game/Animations/Reciblees/IRAP/Front_Injured_Idle", (0, 38, 0), -90, True)], 0.8, (0, 40, 40), 380, 35),
    ("menotter_au_sol_debut", [(MANNY, f"{GESTES}/AS_Police_Menotter_AuSol", (0, 0, 0), 0), (CIVIL, "/Game/Animations/Reciblees/IRAP/Front_Injured_Idle", (0, 38, 0), -90, True)], 0.1, (0, 40, 40), 380, 35),
    ("pencher_gauche", [(MANNY, f"{GESTES}/AS_Police_Couverture_Pencher_G_Tenue", (0, 0, 0), 0)], 0.5, (0, 0, 110), 330, 0),
    ("pencher_droite", [(MANNY, f"{GESTES}/AS_Police_Couverture_Pencher_D_Tenue", (0, 0, 0), 0)], 0.5, (0, 0, 110), 330, 0),
    ("se_rendre", [(CIVIL, f"{GESTES}/AS_SeRendre_AGenoux", (0, 0, 0), 0)], 0.25, (0, 0, 70), 300, 30),
    ("touche_devant", [(MANNY, "/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Hvy_01", (0, 0, 0), 0)], 0.3, (0, 0, 90), 330, 30),
    ("mort_devant", [(MANNY, "/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01", (0, 0, 0), 0)], 0.95, (0, -60, 40), 380, 30),
]
etat = {"pas": "carte", "attente": 40.0, "i": 0, "acteurs": [], "faites": []}


def journal(texte):
    unreal.log_warning(f"S10 PHOTOS : {texte}")


def camera(centre, distance, angle):
    # vue de trois quarts avant : les personnages regardent +Y ; la caméra est devant (+Y), décalée de `angle` degrés vers +X
    a = math.radians(90.0 - angle)
    c = unreal.Vector(*centre)
    pos = unreal.Vector(c.x + math.cos(a) * distance, c.y + math.sin(a) * distance, c.z + distance * 0.25)
    rot = unreal.Rotator(roll=0.0, pitch=-math.degrees(math.atan2(pos.z - c.z, distance)), yaw=math.degrees(math.atan2(c.y - pos.y, c.x - pos.x)))
    return pos, rot


def poser_scene(i):
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for a in etat["acteurs"]:
        eas.destroy_actor(a)
    etat["acteurs"] = []
    nom, roles, moment, centre, distance, angle = SCENES[i]
    for role in roles:
        maillage, chemin, pos, lacet = role[:4]
        anim = unreal.load_asset(chemin)
        if anim is None:
            journal(f"{nom} : animation absente {chemin}")
            continue
        if len(role) > 4 and role[4] == "racine":
            # prise à deux : l'aperçu verrouille la racine (mouvement racine activé) ; le personnage est posé là où sa racine est à
            # cet instant (AnimPoseEvaluationOptions : la racine reste dans la pose par défaut, AnimPose.h l.66-70)
            opts = unreal.AnimPoseEvaluationOptions()
            opts.set_editor_property("optional_skeletal_mesh", unreal.load_asset(maillage))
            r = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, moment * anim.get_play_length(), opts)
            p = r[0] if isinstance(r, tuple) else r
            rt = unreal.AnimPoseExtensions.get_bone_pose(p, "root", unreal.AnimPoseSpaces.WORLD)
            b = rt.translation
            c, s_ = math.cos(math.radians(lacet)), math.sin(math.radians(lacet))
            pos = (pos[0] + b.x * c - b.y * s_, pos[1] + b.x * s_ + b.y * c, pos[2])
            lacet = lacet + rt.rotation.rotator().yaw
            journal(f"{nom} : racine de {chemin.rsplit('/', 1)[1]} à ({b.x:.0f}, {b.y:.0f}), lacet {rt.rotation.rotator().yaw:.0f}")
        elif len(role) > 4 and role[4]:
            # le bassin de ce personnage posé sur `pos` (x, y) : sa place dans l'animation, tournée du lacet, est retirée
            opts = unreal.AnimPoseEvaluationOptions()
            opts.set_editor_property("optional_skeletal_mesh", unreal.load_asset(maillage))
            r = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, moment * anim.get_play_length(), opts)
            p = r[0] if isinstance(r, tuple) else r
            b = unreal.AnimPoseExtensions.get_bone_pose(p, "pelvis", unreal.AnimPoseSpaces.WORLD).translation
            c, s_ = math.cos(math.radians(lacet)), math.sin(math.radians(lacet))
            pos = (pos[0] - (b.x * c - b.y * s_), pos[1] - (b.x * s_ + b.y * c), pos[2])
            journal(f"{nom} : bassin de {chemin.rsplit('/', 1)[1]} à ({b.x:.0f}, {b.y:.0f}, {b.z:.0f}) dans l'animation")
        a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(*pos), unreal.Rotator(0.0, 0.0, lacet))
        comp = a.skeletal_mesh_component
        comp.set_skeletal_mesh_asset(unreal.load_asset(maillage))
        comp.set_update_animation_in_editor(True)
        comp.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        comp.set_animation(anim)
        t = moment * anim.get_play_length()
        comp.set_position(t, False)
        comp.override_animation_data(anim, False, False, t, 0.0)
        etat["acteurs"].append(a)
    if centre is None and etat["acteurs"]:
        ps = [a.get_actor_location() for a in etat["acteurs"]]
        centre = (sum(q.x for q in ps) / len(ps), sum(q.y for q in ps) / len(ps), 70.0)
    return nom, camera(centre or (0, 0, 70), distance, angle)


def tic(dt):
    try:
        _tic(dt)
    except Exception:
        import traceback
        unreal.log_error("S10 PHOTOS ERREUR : " + traceback.format_exc())
        unreal.unregister_slate_post_tick_callback(etat["rappel"])
        unreal.SystemLibrary.quit_editor()


def _tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if etat["pas"] == "carte":
        etat["pas"], etat["attente"] = "en_chargement", 1e9
        neuve = not unreal.EditorAssetLibrary.does_asset_exist(CARTE)
        if neuve:
            les.new_level_from_template(CARTE, MODELE)
        else:
            les.load_level(CARTE)
        monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if not monde.get_path_name().startswith(CARTE):
            raise RuntimeError(f"carte ouverte {monde.get_path_name()} au lieu de {CARTE}")
        for vieux in eas.get_all_level_actors():
            if isinstance(vieux, unreal.SkeletalMeshActor):
                eas.destroy_actor(vieux)
        if neuve:
            les.save_current_level()
        les.editor_set_game_view(True)
        etat["pas"], etat["attente"] = "pose", 8.0
    elif etat["pas"] == "pose":
        if etat["i"] >= len(SCENES):
            unreal.unregister_slate_post_tick_callback(etat["rappel"])
            with open(os.path.join(DOSSIER, "photos.txt"), "w", encoding="utf-8") as f:
                f.write("\n".join(etat["faites"]) + "\n")
            journal(f"{len(etat['faites'])} photos dans {DOSSIER}")
            unreal.SystemLibrary.quit_editor()
            return
        etat["nom"], (pos, rot) = poser_scene(etat["i"])
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(pos, rot)
        etat["pas"], etat["attente"] = "photo", 3.0
    elif etat["pas"] == "photo":
        chemin = os.path.join(DOSSIER, etat["nom"] + ".png").replace("\\", "/")
        unreal.SystemLibrary.execute_console_command(None, f'HighResShot 1600x900 filename="{chemin}"')
        etat["faites"].append(chemin)
        etat["i"] += 1
        etat["pas"], etat["attente"] = "pose", 2.5


os.makedirs(DOSSIER, exist_ok=True)
etat["rappel"] = unreal.register_slate_post_tick_callback(tic)
