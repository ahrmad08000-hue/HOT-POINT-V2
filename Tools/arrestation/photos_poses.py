"""S5 blessés-menottes : photos de la pose « menotté à genoux » et des gestes IRAP clés, éditeur AVEC écran (contrôle à l'œil).

  python -I Tools/arrestation/unreal.py photos_poses --ecran

Carte d'essai /Game/Prison/Tests/L_Blesses_Essai (modèle « Default » du moteur : sol, ciel, lumière), créée ou réutilisée ; Manny et un
civil habillé côte à côte dans chaque pose (le civil montre si les vêtements tiennent). Photos : Saved/Claude/S5/photos/.
Méthode reprise de Tools/pnj/photos_civils.py (pnj-civils, 06/11) : rappel après chaque image d'interface, caméra de la vue de l'éditeur.
"""
import math
import os

import unreal

RACINE = unreal.Paths.project_dir()
DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S5", "photos")
CARTE = "/Game/Prison/Tests/L_Blesses_Essai"
MODELE = "/Engine/Maps/Templates/Template_Default"
IRAP = "/Game/Animations/Reciblees/IRAP"
# (nom, animation, moment en fraction de la durée)
POSES = [
    ("menotte_a_genoux", "/Game/Prison/Animations/AS_Menotte_AGenoux", 0.25),
    ("relever_allie", f"{IRAP}/Revive_Normal_RM", 0.5),
    ("dose_relevage", f"{IRAP}/Revive_Injection_RM", 0.75),
    ("soin_couche", f"{IRAP}/SelfHeal_RM", 0.5),
    ("ramper_dos", f"{IRAP}/Back_Crawl_Backward2_RM", 0.5),
    ("ramper_ventre", f"{IRAP}/Front_Crawl_Forward_RM", 0.5),
    ("a_terre_dos", f"{IRAP}/Back_Injured_Idle_RM", 0.3),
]
MODELES = ["/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple", "/Game/PNJ/Civils/Civil_04/SKM_Civil_04"]
etat = {"pas": "carte", "attente": 40.0, "i": 0, "v": 0, "acteurs": [], "faites": []}


def vues():
    # (nom, lacet des personnages, position et rotation de la caméra) : trois quarts avant, profil, trois quarts arrière
    cible = unreal.Vector(70.0, 0.0, 60.0)
    sortie = []
    for nom, ang in (("avant", 125.0), ("profil", 90.0), ("arriere", 35.0)):
        a = math.radians(ang)
        pos = unreal.Vector(cible.x + math.cos(a) * 380.0, cible.y + math.sin(a) * 380.0, 150.0)
        rot = unreal.Rotator(roll=0.0, pitch=-12.0, yaw=math.degrees(math.atan2(cible.y - pos.y, cible.x - pos.x)))
        sortie.append((nom, 0.0, (pos, rot)))
    return sortie


def poser(i):
    nom, chemin, moment = POSES[i]
    anim = unreal.load_asset(chemin)
    for a in etat["acteurs"]:
        comp = a.skeletal_mesh_component
        comp.set_update_animation_in_editor(True)
        comp.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        comp.set_animation(anim)
        t = moment * anim.get_play_length()
        comp.set_position(t, False)
        comp.override_animation_data(anim, False, False, t, 0.0)
    return nom


def tic(dt):
    try:
        _tic(dt)
    except Exception:
        import traceback
        unreal.log_error("S5 PHOTOS ERREUR : " + traceback.format_exc())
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
        for k, chemin in enumerate(MODELES):
            skm = unreal.load_asset(chemin)
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0.0, k * 150.0 - 75.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
            a.skeletal_mesh_component.set_skeletal_mesh_asset(skm)
            a.set_actor_label(chemin.rsplit("/", 1)[1])
            etat["acteurs"].append(a)
        if neuve:
            les.save_current_level()
        les.editor_set_game_view(True)
        etat["vues"] = vues()
        etat["pas"], etat["attente"] = "pose", 8.0
    elif etat["pas"] == "pose":
        if etat["i"] >= len(POSES):
            unreal.unregister_slate_post_tick_callback(etat["rappel"])
            with open(os.path.join(DOSSIER, "photos.txt"), "w", encoding="utf-8") as f:
                f.write("\n".join(etat["faites"]) + "\n")
            unreal.SystemLibrary.quit_editor()
            return
        etat["nom_pose"] = poser(etat["i"])
        etat["v"] = 0
        etat["pas"], etat["attente"] = "camera", 2.0
    elif etat["pas"] == "camera":
        # la pose menottée : trois vues ; les autres gestes : la vue de trois quarts avant seulement
        n = len(etat["vues"]) if etat["i"] == 0 else 1
        if etat["v"] >= n:
            etat["i"] += 1
            etat["pas"], etat["attente"] = "pose", 0.5
            return
        nom, lacet, (pos, rot) = etat["vues"][etat["v"]]
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(pos, rot)
        etat["pas"], etat["attente"] = "photo", 2.5
    elif etat["pas"] == "photo":
        nom = f"{etat['nom_pose']}_{etat['vues'][etat['v']][0]}"
        chemin = os.path.join(DOSSIER, nom + ".png").replace("\\", "/")
        unreal.SystemLibrary.execute_console_command(None, f'HighResShot 1600x900 filename="{chemin}"')
        etat["faites"].append(chemin)
        etat["v"] += 1
        etat["pas"], etat["attente"] = "camera", 2.0


os.makedirs(DOSSIER, exist_ok=True)
etat["rappel"] = unreal.register_slate_post_tick_callback(tic)
