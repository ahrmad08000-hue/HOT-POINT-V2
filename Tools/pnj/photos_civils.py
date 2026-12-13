"""PNJ civils, vérification 4 de la méthode (TASKS/TM2-methode-civils.md) : les civils habillés du squelette du mannequin
(Tools/pnj/poids_unreal.py) jouent le repos, la marche, la course et le saut du mannequin ; photos aux poses extrêmes (coudes,
genoux, aisselles, bas des tenues longues), à côté du mannequin pour comparer. Éditeur AVEC écran :

  PNJ_CIVILS=Civil_01,Civil_04,Civil_12 [PNJ_LOT=groupe_1] python -I Tools/ville_neuve/lancer_unreal.py ../pnj/photos_civils --ecran

Crée (ou remplace) la carte d'essai /Game/PNJ/Tests/L_PNJ_Essai (modèle « Default » du moteur : sol, ciel, lumière), y pose le
mannequin et les civils en rang, et l'enregistre (le créateur peut l'ouvrir pour les voir). Photos : Saved/Claude/PNJ/photos/.
"""
import math
import os

import unreal

RACINE = unreal.Paths.project_dir()
DOSSIER = os.path.join(RACINE, "Saved", "Claude", "PNJ", "photos", os.environ.get("PNJ_LOT", ""))   # PNJ_LOT : un dossier par groupe
CARTE = "/Game/PNJ/Tests/L_PNJ_Essai"
MODELE = "/Engine/Maps/Templates/Template_Default"
ANIMS = "/Game/Characters/Mannequins/Anims/Unarmed"
ECART_CM = 140.0
# (nom de la pose, animation, moment en fraction de la durée)
POSES = [
    ("repos", f"{ANIMS}/MM_Idle", 0.3),
    ("marche_appui", f"{ANIMS}/Walk/MF_Unarmed_Walk_Fwd", 0.0),
    ("marche_passage", f"{ANIMS}/Walk/MF_Unarmed_Walk_Fwd", 0.25),
    ("course_appui", f"{ANIMS}/Jog/MF_Unarmed_Jog_Fwd", 0.0),
    ("course_passage", f"{ANIMS}/Jog/MF_Unarmed_Jog_Fwd", 0.25),
    ("saut", f"{ANIMS}/Jump/MM_Jump", 0.5),
]
# PNJ_POSES=reactions : animations reciblées depuis Vendors_And_Customers (Tools/pnj/recibler.py, méthode TM2 §7)
REC = "/Game/Animations/Reciblees/Vendors_And_Customers/AnimationSequence_"
if os.environ.get("PNJ_POSES") == "reactions":
    POSES = [
        ("mains_levees", f"{REC}Cashier_Scared_HandsUp_Loop", 0.5),
        ("se_cacher", f"{REC}Cashier_Scared_Hide_Loop", 0.5),
        ("donner", f"{REC}Cashier_Handout_Loop", 0.5),
        ("montrer", f"{REC}Cashier_Show_LeftSide", 0.5),
        ("faire_la_queue", f"{REC}Customer_Standing_WaitingInLine01", 0.3),
        ("parler", f"{REC}Server_TalkGesture_FriendlyConvo", 0.4),
    ]
civils = [c.strip() for c in os.environ.get("PNJ_CIVILS", "Civil_01").split(",") if c.strip()]
etat = {"pas": "carte", "attente": 40.0,   # L_Ville (carte de démarrage) doit finir de se charger avant le changement de carte
         "i": 0, "v": 0, "acteurs": [], "faites": []}


def vues(n):
    """(nom, lacet des personnages, caméra) : de face (un peu de trois quarts), de profil (personnages tournés) et de dos, la caméra
    toujours du même côté du rang (+Y), assez loin pour le cadrer en entier."""
    largeur = (n - 1) * ECART_CM
    cx = largeur / 2
    d = max(430.0, largeur * 1.15)
    a = math.radians(100.0)
    pos = unreal.Vector(cx + math.cos(a) * d, math.sin(a) * d, 105.0)
    camera = (pos, unreal.Rotator(roll=0.0, pitch=-5.0, yaw=math.degrees(math.atan2(-math.sin(a), -math.cos(a)))))
    return [("face", 0.0, camera), ("profil", -90.0, camera), ("dos", 180.0, camera)]


def duree_de(anim):
    try:
        return anim.get_play_length()
    except Exception:
        return unreal.AnimationLibrary.get_sequence_length(anim)


def poser(i):
    nom, chemin, moment = POSES[i]
    anim = unreal.load_asset(chemin)
    for a in etat["acteurs"]:
        comp = a.skeletal_mesh_component
        comp.set_update_animation_in_editor(True)        # SkeletalMeshComponent.h : SetUpdateAnimationInEditor (pas de set_editor_property)
        # OverrideAnimationData ne change pas l'animation d'un nœud déjà créé (SkeletalMeshComponent.cpp, 4433) : on la fixe
        # (SetAnimation, SetPosition), puis OverrideAnimationData pour forcer le calcul de la pose (TickAnimation, RefreshBoneTransforms)
        comp.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        comp.set_animation(anim)
        comp.set_position(moment * duree_de(anim), False)
        comp.override_animation_data(anim, False, False, moment * duree_de(anim), 0.0)
    return nom


def tic(dt):
    try:
        _tic(dt)
    except Exception:
        import traceback
        unreal.log_error("PNJ PHOTOS ERREUR : " + traceback.format_exc())
        unreal.unregister_slate_post_tick_callback(etat["rappel"])
        unreal.SystemLibrary.quit_editor()


def _tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if etat["pas"] == "carte":
        # la carte d'essai est réutilisée si elle existe (sa suppression échoue quand elle est connue de l'éditeur) ; on n'enregistre
        # jamais une autre carte : le 06/11, un échec de création a laissé l'éditeur sur L_Ville (rien n'a été enregistré)
        # le chargement d'une carte fait tourner l'interface, qui rappelle ce même tic : on le neutralise d'abord (comme
        # Tools/ville_neuve/apercu_style.py), sinon la création de carte est relancée en boucle et l'éditeur plante
        etat["pas"], etat["attente"] = "en_chargement", 1e9
        neuve = not unreal.EditorAssetLibrary.does_asset_exist(CARTE)
        if neuve:
            les.new_level_from_template(CARTE, MODELE)
        else:
            les.load_level(CARTE)
        monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if not monde.get_path_name().startswith(CARTE):
            raise RuntimeError(f"carte ouverte {monde.get_path_name()} au lieu de {CARTE} : arrêt sans rien poser ni enregistrer")
        for vieux in eas.get_all_level_actors():
            if isinstance(vieux, unreal.SkeletalMeshActor):
                eas.destroy_actor(vieux)
        modeles = ["/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"] + [
            f"/Game/PNJ/Civils/{c}/SKM_{c}" for c in civils]
        for k, chemin in enumerate(modeles):
            skm = unreal.load_asset(chemin)
            if skm is None:
                unreal.log_error(f"PNJ PHOTOS : {chemin} introuvable")
                continue
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(k * ECART_CM, 0.0, 0.0),
                                           unreal.Rotator(0.0, 0.0, 0.0))
            a.skeletal_mesh_component.set_skeletal_mesh_asset(skm)
            a.set_actor_label(chemin.rsplit("/", 1)[1])
            etat["acteurs"].append(a)
        if neuve:                      # enregistrer juste après destroy_actor fait planter l'éditeur (ULevel::SortActorList)
            les.save_current_level()
        les.editor_set_game_view(True)
        etat["vues"] = vues(len(etat["acteurs"]))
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
        if etat["v"] >= len(etat["vues"]):
            etat["i"] += 1
            etat["pas"], etat["attente"] = "pose", 0.5
            return
        nom, lacet, (pos, rot) = etat["vues"][etat["v"]]
        for a in etat["acteurs"]:
            a.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=lacet), False)
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(pos, rot)
        etat["pas"], etat["attente"] = "photo", 2.5
    elif etat["pas"] == "photo":
        nom = f"{etat['nom_pose']}_{etat['vues'][etat['v']][0]}"
        chemin = os.path.join(DOSSIER, nom + ".png").replace("\\", "/")
        unreal.SystemLibrary.execute_console_command(None, f'HighResShot 1800x900 filename="{chemin}"')
        etat["faites"].append(chemin)
        etat["v"] += 1
        etat["pas"], etat["attente"] = "camera", 2.0


os.makedirs(DOSSIER, exist_ok=True)
etat["rappel"] = unreal.register_slate_post_tick_callback(tic)
