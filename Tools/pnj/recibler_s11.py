"""S11 animations-civils (11/11) : importe et recible sur Manny les animations des civils venues de trois packs du créateur, avec la
méthode des lots précédents (Tools/pnj/recibler_pack.py, TASKS/TM2-methode-civils.md §7 ; recibleur d'Epic, IK Rig du moteur) :

  - Motifect Daily Life (Fab, 40 FBX dans un zip, squelette « Hips, Spine1, Spine2, Chest… LeftLeg = cuisse, LeftShin = mollet ») :
    zip ouvert dans Saved/Claude/S11/sources, importé dans /Game/Fab_MotifectDailyLife (hors Git), 34 animations reciblées
    (6 écartées : boire, manger = rien de consommé, réponse A du créateur ; se brosser les dents, se peigner, se laver les mains,
    se lever du lit, s'allonger sur un lit = aucun lieu du jeu) ;
  - Run Like Hell (Fab, 1 FBX, squelette de type Mixamo) : importé dans /Game/Fab_RunLikeHell (hors Git), la course de panique ;
  - Game Animation Sample (D:\\Hot Point\\Assette\\Exemples, squelette UEFN) : les fichiers choisis sont copiés à leur place
    (/Game/Characters/UEFN_Mannequin, hors Git) puis reciblés (pauses debout et accroupies, marches et courses, bousculades,
    pas de côté) ; le banc du pack est écarté (s'asseoir vient de Motifect : même référence de position que ses poses assises).

Sorties : /Game/Animations/Reciblees/Motifect, /Game/Animations/Reciblees/RunLikeHell, /Game/Animations/Reciblees/GameAnimationSample.
IK Rig et recibleurs : /Game/PNJ/Animations/Reciblage (IK_Manny repris tel quel). Les copies ne gardent que le squelette de Manny :
notifications et réglages de compression des sources retirés (ils pointent vers des fichiers qui ne sont pas dans le projet).
Les animations qui avancent (marches, courses, pas de côté, banc, bousculades) ont « mouvement racine » activé : le jeu les joue en
« IgnoreRootMotion » (sur place, la capsule est déplacée par le serveur), comme les copies _RM d'IRAP (Prison/HotPointBlessure.h).

Contrôles (version 2 de la méthode §7 : angles des segments copie contre source, bassin, enfoncement) sur des témoins de chaque pack.
Sans écran :   python -I Tools/ville_neuve/lancer_unreal.py ../pnj/recibler_s11
Résultat : Saved/Claude/S11/reciblage.json et les lignes « S11 RECIBLAGE » du journal (Saved/Claude/pnj/recibler_s11.log).
"""
import json
import math
import os
import shutil
import zipfile

import unreal

PROJET = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SORTIE_S11 = os.path.join(PROJET, "Saved", "Claude", "S11")
RAPPORT = os.path.join(SORTIE_S11, "reciblage.json")
RIGS = "/Game/PNJ/Animations/Reciblage"
CIBLE_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
SOURCES_FAB = r"D:\Hot Point\Telechargements_Fab"
GAS_CONTENT = r"D:\Hot Point\Assette\Exemples\GameAnimationSample\Content"

# ---------------------------------------------------------------- les choix (raisons : fiche TASKS/TM2-circulation-pietons.md, S11)
MOTIFECT_ECARTEES = {"drink_from_cup", "eat_with_fork",             # rien de consommé (réponse A du créateur, règle des commerces)
                     "brush_teeth", "comb_hair", "wash_hands",       # salle de bains : aucun lieu du jeu
                     "get_up_from_bed", "lie_down_on_bed"}           # lit : aucun lieu du jeu
# Motifect : chaînes fixées à la main (le squelette n'est pas un modèle connu d'Epic ; LeftLeg y est la cuisse, LeftShin le mollet)
MOTIFECT_CHAINES = {"Spine": ("Spine1", "Chest"), "Neck": ("Neck1", "Neck2"), "Head": ("Head", "Head"),
                    "LeftLeg": ("LeftLeg", "LeftFoot"), "RightLeg": ("RightLeg", "RightFoot"),
                    "LeftFoot": ("LeftToeBase", "LeftToeBase"), "RightFoot": ("RightToeBase", "RightToeBase"),
                    "LeftClavicle": ("LeftShoulder", "LeftShoulder"), "RightClavicle": ("RightShoulder", "RightShoulder"),
                    "LeftArm": ("LeftArm", "LeftHand"), "RightArm": ("RightArm", "RightHand"),
                    "LeftThumb": ("LeftHandThumb1", "LeftHandThumb3"), "RightThumb": ("RightHandThumb1", "RightHandThumb3"),
                    "LeftIndex": ("LeftHandIndex2", "LeftHandIndex4"), "RightIndex": ("RightHandIndex2", "RightHandIndex4"),
                    "LeftMiddle": ("LeftHandMiddle2", "LeftHandMiddle4"), "RightMiddle": ("RightHandMiddle2", "RightHandMiddle4"),
                    "LeftRing": ("LeftHandRing2", "LeftHandRing4"), "RightRing": ("RightHandRing2", "RightHandRing4"),
                    "LeftPinky": ("LeftHandPinky2", "LeftHandPinky4"), "RightPinky": ("RightHandPinky2", "RightHandPinky4")}
MOTIFECT_RACINE = "Hips"
# Run Like Hell : modèle « Mixamo » reconnu par Epic ; deux chaînes allongées (le squelette a Spine3 et Neck1 en plus)
RLH_CHAINES = {"Spine": ("Spine", "Spine3"), "Neck": ("Neck", "Neck1")}
RLH_RACINE = "Hips"
# Game Animation Sample : dossier des animations du mannequin UEFN, fichiers choisis (sans « .uasset »)
GAS_ANIMS = "Characters/UEFN_Mannequin/Animations"
GAS_CHOISIES = (
    [f"Idle/M_Neutral_Stand_Idle_Break_v0{i}" for i in range(1, 7)]
    + [f"Idle/M_Relaxed_Stand_Idle_Break_v{i:02d}" for i in range(1, 13)]
    + ["Idle/M_Neutral_Stand_Idle_Loop", "Idle/M_Relaxed_Stand_Idle_Loop", "Idle/M_Neutral_Crouch_Idle_Loop"]
    + [f"Idle/M_Neutral_Crouch_Idle_Break_v0{i}" for i in range(1, 6)]
    + ["Walk/M_Neutral_Walk_Loop_F", "Walk/M_Relaxed_Walk_Loop_F", "Run/M_Neutral_Run_Loop_F", "Run/M_Relaxed_Run_Loop_F",
       "Sprint/M_Neutral_Sprint_Loop_F", "Sprint/M_Relaxed_Sprint_Loop_F", "Crouch/M_Neutral_Crouch_Loop_F"]
    + [f"Interactions/Shoves/M_relaxed_ragdoll_shove_stand_{c}_V" for c in "FBLR"]
    + ["Avoidance/M_Neutral_avoid_idle_move_0_6m_" + s for s in ("B_Lfoot", "LL_Lfoot", "RR_Rfoot")]
    + ["Avoidance/M_Neutral_avoid_idle_move_1_0m_" + s for s in ("LL_Lfoot", "RR_Rfoot")])
# Ce qu'il faut à côté des animations pour les charger : squelette, maillage (aperçu du recibleur), corps physique, réglages de LOD
GAS_SUPPORTS = ["Characters/UEFN_Mannequin/Meshes/SK_UEFN_Mannequin", "Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin",
                "Characters/UEFN_Mannequin/Meshes/Character_LodSettings", "Characters/UEFN_Mannequin/Rigs/PA_UEFN_Mannequin",
                "Characters/UEFN_Mannequin/Rigs/IK_UEFN_Mannequin"]
# Animations qui avancent : mouvement racine activé sur la copie (jouées sur place par le jeu)
QUI_AVANCENT = ("Walk_Loop", "Run_Loop", "Sprint_Loop", "Crouch_Loop", "avoid_idle_move", "bench_into", "bench_out",
                "shove_stand", "run_like_hell", "push_shopping_cart", "carry_", "climb_stairs")

PACKS = {
    "Motifect": {"dossier": "/Game/Fab_MotifectDailyLife", "maillage": "SKM_Motifect", "sortie": "/Game/Animations/Reciblees/Motifect",
                 "temoins": ["check_phone_standing", "wave_hello", "shake_hands", "sweep_floor"]},
    "RunLikeHell": {"dossier": "/Game/Fab_RunLikeHell", "maillage": "SKM_RunLikeHell",
                    "sortie": "/Game/Animations/Reciblees/RunLikeHell", "temoins": ["run_like_hell"]},
    "GameAnimationSample": {"dossier": "/Game/" + GAS_ANIMS, "maillage": None,
                            "sortie": "/Game/Animations/Reciblees/GameAnimationSample",
                            "temoins": ["M_Relaxed_Walk_Loop_F", "M_Relaxed_Stand_Idle_Break_v01", "M_relaxed_ragdoll_shove_stand_F_V",
                                        "M_Neutral_Crouch_Idle_Loop"]},
}

EAL = unreal.EditorAssetLibrary
APE = unreal.AnimPoseExtensions
SOURCE = unreal.RetargetSourceOrTarget.SOURCE
CIBLE = unreal.RetargetSourceOrTarget.TARGET
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
RAPPORT_DONNEES = {"packs": {}}


def journal(texte):
    unreal.log_warning(f"S11 RECIBLAGE : {texte}")


def charger(chemin):
    a = unreal.load_asset(chemin)
    if a is None:
        raise RuntimeError(f"absent : {chemin}")
    return a


def premier(r, type_):
    return next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, type_))


def garder_hors_git(dossier_disque):
    """Un pack du créateur copié dans Content/ reste hors Git, comme les autres packs (.gitignore local au dossier)."""
    os.makedirs(dossier_disque, exist_ok=True)
    with open(os.path.join(dossier_disque, ".gitignore"), "w", encoding="utf-8") as f:
        f.write("# S11 (11/11) : pack fourni par le créateur, hors Git comme les autres packs\n*\n")


# ---------------------------------------------------------------- 1. les sources
def ui_fbx(squelette, maillage):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", maillage)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("import_animations", not maillage)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("create_physics_asset", False)
    ui.set_editor_property("mesh_type_to_import",
                           unreal.FBXImportType.FBXIT_SKELETAL_MESH if maillage else unreal.FBXImportType.FBXIT_ANIMATION)
    if squelette is not None:
        ui.set_editor_property("skeleton", squelette)
    a = ui.get_editor_property("anim_sequence_import_data")
    a.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    a.set_editor_property("import_bone_tracks", True)
    return ui


def importer_fbx(fbx, dossier, nom, squelette, maillage):
    t = unreal.AssetImportTask()
    t.filename = fbx
    t.destination_path = dossier
    t.destination_name = nom
    t.replace_existing = True
    t.automated = True
    t.save = True
    t.options = ui_fbx(squelette, maillage)
    t.factory = unreal.FbxFactory()
    OUTILS.import_asset_tasks([t])
    return [str(p) for p in t.imported_object_paths]


def maillage_et_squelette(dossier, nom):
    sk = charger(f"{dossier}/{nom}")
    if not isinstance(sk, unreal.SkeletalMesh):
        raise RuntimeError(f"{dossier}/{nom} n'est pas un maillage squelettique")
    return sk, sk.get_editor_property("skeleton")


def importer_pack_fbx(nom_pack, fichiers):
    """fichiers : [(nom, chemin du FBX)] ; le premier donne le maillage et le squelette, chacun donne son animation."""
    p = PACKS[nom_pack]
    dossier = p["dossier"]
    garder_hors_git(os.path.join(PROJET, "Content", dossier[len("/Game/"):]))
    nom_mesh = p["maillage"]
    if not EAL.does_asset_exist(f"{dossier}/{nom_mesh}"):
        importer_fbx(fichiers[0][1], dossier, nom_mesh, None, True)
    sk, squelette = maillage_et_squelette(dossier, nom_mesh)
    faites = 0
    for nom, fbx in fichiers:
        if EAL.does_asset_exist(f"{dossier}/{nom}"):
            faites += 1
            continue
        importer_fbx(fbx, dossier, nom, squelette, False)
        a = unreal.load_asset(f"{dossier}/{nom}")
        if isinstance(a, unreal.AnimSequence):
            faites += 1
        else:
            journal(f"{nom_pack} : {nom} non importée")
    journal(f"{nom_pack} : maillage {nom_mesh}, {faites}/{len(fichiers)} animations dans {dossier}")
    return sk


def sources_motifect():
    zips = [f for f in os.listdir(os.path.join(SOURCES_FAB, "motifect_daily_life")) if f.lower().endswith(".zip")]
    ouvert = os.path.join(SORTIE_S11, "sources", "motifect")
    with zipfile.ZipFile(os.path.join(SOURCES_FAB, "motifect_daily_life", zips[0])) as z:
        for n in z.namelist():
            if n.lower().endswith(".fbx"):
                z.extract(n, ouvert)
    fbx = sorted(os.path.join(ouvert, "Animations", f) for f in os.listdir(os.path.join(ouvert, "Animations"))
                 if f.lower().endswith(".fbx"))
    gardees = [(os.path.splitext(os.path.basename(f))[0], f) for f in fbx
               if os.path.splitext(os.path.basename(f))[0] not in MOTIFECT_ECARTEES]
    journal(f"Motifect : {len(fbx)} FBX, {len(gardees)} gardés, écartés {sorted(MOTIFECT_ECARTEES)}")
    return importer_pack_fbx("Motifect", gardees)


def sources_rlh():
    fbx = os.path.join(SOURCES_FAB, "run_like_hell", "run_like_hell_v1.fbx")
    return importer_pack_fbx("RunLikeHell", [("run_like_hell", fbx)])


def sources_gas():
    """Copie des fichiers choisis à la même place (les références internes restent justes), puis lecture par le registre."""
    garder_hors_git(os.path.join(PROJET, "Content", "Characters", "UEFN_Mannequin"))
    copies = 0
    for rel in GAS_SUPPORTS + [f"{GAS_ANIMS}/{a}" for a in GAS_CHOISIES]:
        src = os.path.join(GAS_CONTENT, *rel.split("/")) + ".uasset"
        dst = os.path.join(PROJET, "Content", *rel.split("/")) + ".uasset"
        if not os.path.exists(src):
            journal(f"GAS : absent {rel}")
            continue
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        if not os.path.exists(dst):
            shutil.copy2(src, dst)
        copies += 1
    registre = unreal.AssetRegistryHelpers.get_asset_registry()
    registre.scan_paths_synchronous(["/Game/Characters/UEFN_Mannequin"], True)
    journal(f"GAS : {copies} fichiers à leur place dans /Game/Characters/UEFN_Mannequin")
    return charger("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin")


# ---------------------------------------------------------------- 2. IK Rig et recibleur
def chaines(rig):
    c = unreal.IKRigController.get_controller(rig)
    return {str(ch.get_editor_property("chain_name")): ch for ch in c.get_retarget_chains()}


def ik_rig(nom, maillage, racine=None, imposees=None, garder=False):
    chemin = f"{RIGS}/{nom}"
    if EAL.does_asset_exist(chemin):
        if garder:
            return charger(chemin)
        EAL.delete_asset(chemin)
    rig = unreal.IKRigDefinitionFactory.create_new_ik_rig_asset(RIGS, nom)
    c = unreal.IKRigController.get_controller(rig)
    if not c.set_skeletal_mesh(maillage):
        raise RuntimeError(f"{nom} : maillage refusé")
    auto = c.apply_auto_generated_retarget_definition()
    journal(f"{nom} : définition automatique d'Epic {'appliquée' if auto else 'refusée'}")
    if imposees:
        # les chaînes d'Epic gardent leurs objectifs IK ; seuls les os de début et de fin sont remis aux nôtres
        deja = chaines(rig)
        for ch, (debut, fin) in imposees.items():
            if ch in deja:
                c.set_retarget_chain_start_bone(ch, debut)
                c.set_retarget_chain_end_bone(ch, fin)
            else:
                c.add_retarget_chain(ch, debut, fin, "")
    if racine:
        c.set_retarget_root(racine)
    noms = sorted(chaines(rig))
    if len(noms) < 9:
        raise RuntimeError(f"{nom} : trop peu de chaînes ({noms})")
    EAL.save_loaded_asset(rig, False)
    journal(f"{nom} : racine {c.get_retarget_root()}, {len(noms)} chaînes {noms}")
    return rig


def regler_mouvement_racine(rtg, depuis_bassin):
    c = unreal.IKRetargeterController.get_controller(rtg)
    for i in range(c.get_num_retarget_ops()):
        op = c.get_op_controller(i)
        if isinstance(op, unreal.IKRetargetRootMotionController):
            s = op.get_settings()
            if depuis_bassin:   # source sans os racine (Hips en tête) : la racine de Manny suit le bassin, posée au sol
                s.set_editor_property("root_motion_source", unreal.RootMotionSource.GENERATE_FROM_TARGET_PELVIS)
                s.set_editor_property("root_height_source", unreal.RootMotionHeightSource.SNAP_TO_GROUND)
            op.set_settings(s)
            journal(f"{rtg.get_name()} : mouvement racine {'depuis le bassin' if depuis_bassin else 'copié de la racine'}")
            return True
    journal(f"{rtg.get_name()} : opération de mouvement racine absente")
    return False


def recibleur(nom, rig_s, rig_c, m_s, m_c, depuis_bassin):
    chemin = f"{RIGS}/{nom}"
    if EAL.does_asset_exist(chemin):
        EAL.delete_asset(chemin)
    if EAL.does_asset_exist(chemin):
        rtg = charger(chemin)
    else:
        fabrique = unreal.IKRetargetFactory() if hasattr(unreal, "IKRetargetFactory") else None
        rtg = OUTILS.create_asset(nom, RIGS, unreal.IKRetargeter, fabrique)
    if rtg is None:
        raise RuntimeError(f"{nom} : création refusée")
    c = unreal.IKRetargeterController.get_controller(rtg)
    c.set_ik_rig(SOURCE, rig_s)
    c.set_ik_rig(CIBLE, rig_c)
    c.set_preview_mesh(SOURCE, m_s)
    c.set_preview_mesh(CIBLE, m_c)
    c.add_default_ops()
    c.assign_ik_rig_to_all_ops(SOURCE, rig_s)
    c.assign_ik_rig_to_all_ops(CIBLE, rig_c)
    c.auto_map_chains(unreal.AutoMapChainType.FUZZY, True)
    c.auto_align_all_bones(CIBLE)
    regler_mouvement_racine(rtg, depuis_bassin)
    EAL.save_loaded_asset(rtg, False)
    journal(f"{nom} fait")
    return rtg


# ---------------------------------------------------------------- 3. le lot
def animations(dossier, noms=None):
    registre = unreal.AssetRegistryHelpers.get_asset_registry()
    toutes = [d for d in registre.get_assets_by_path(dossier, recursive=True)
              if str(d.asset_class_path.asset_name) == "AnimSequence"]
    if noms is not None:
        voulues = {n.rsplit("/", 1)[-1] for n in noms}
        toutes = [d for d in toutes if str(d.asset_name) in voulues]
    return toutes


def nettoyer_copie(anim):
    """La copie ne garde que le squelette de Manny : sans notifications ni réglages de compression des sources."""
    try:
        unreal.AnimationLibrary.remove_all_animation_notify_tracks(anim)
    except Exception as e:   # pas de piste : rien à retirer
        journal(f"{anim.get_name()} : notifications non retirées ({e})")
    # réglages de compression du moteur (Engine/Content/Animation) à la place de ceux du projet d'exemple, absents ici
    for prop, defaut in (("curve_compression_settings", "/Engine/Animation/DefaultAnimCurveCompressionSettings"),
                         ("bone_compression_settings", "/Engine/Animation/DefaultAnimBoneCompressionSettings")):
        try:
            anim.set_editor_property(prop, unreal.load_asset(defaut))
        except Exception as e:
            journal(f"{anim.get_name()} : {prop} non remis ({e})")
    avance = any(m in anim.get_name() for m in QUI_AVANCENT)
    anim.set_editor_property("enable_root_motion", avance)
    if avance:
        anim.set_editor_property("root_motion_root_lock", unreal.RootMotionRootLock.REF_POSE)
    return avance


def lot(nom_pack, rtg, m_s, m_c, choisies):
    sortie = PACKS[nom_pack]["sortie"]
    journal(f"{nom_pack} : {len(choisies)} animations à recibler vers {sortie}")
    # dossier vidé avant, « écraser » coupé : leçon du 08/11 (plantage du lot qui écrase, recibler_pack.py)
    if EAL.does_directory_exist(sortie):
        EAL.delete_directory(sortie)
    e = unreal.IKRetargetBatchOperationInputs()
    e.set_editor_property("assets_to_retarget", choisies)
    e.set_editor_property("source_mesh", m_s)
    e.set_editor_property("target_mesh", m_c)
    e.set_editor_property("ik_retarget_asset", rtg)
    e.set_editor_property("target_path", sortie)
    e.set_editor_property("use_source_path", False)
    e.set_editor_property("include_referenced_assets", False)
    e.set_editor_property("overwrite_existing_files", False)
    faites = unreal.IKRetargetBatchOperation.run_batch_retarget(e)
    avancent = 0
    for d in faites:
        a = unreal.load_asset(f"{sortie}/{d.asset_name}")
        if isinstance(a, unreal.AnimSequence):
            avancent += nettoyer_copie(a)
    EAL.save_directory(sortie, only_if_is_dirty=False, recursive=True)
    noms = sorted(str(d.asset_name) for d in faites)
    journal(f"{nom_pack} : {len(faites)} copies enregistrées, {avancent} avec mouvement racine")
    return noms


# ---------------------------------------------------------------- 4. contrôles v2 (méthode §7)
SEGMENTS = {"bras_g": ("upperarm_l", "lowerarm_l"), "avant_bras_g": ("lowerarm_l", "hand_l"),
            "bras_d": ("upperarm_r", "lowerarm_r"), "avant_bras_d": ("lowerarm_r", "hand_r"),
            "cuisse_g": ("thigh_l", "calf_l"), "jambe_g": ("calf_l", "foot_l"),
            "cuisse_d": ("thigh_r", "calf_r"), "jambe_d": ("calf_r", "foot_r"), "dos": ("pelvis", "neck_01")}
INSTANTS = 24


def correspondances(nom_pack):
    """Os de la source qui jouent le rôle des os de Manny des segments (la source n'a pas les mêmes noms)."""
    if nom_pack == "GameAnimationSample":
        return {o: o for s in SEGMENTS.values() for o in s}
    if nom_pack == "Motifect":
        return {"upperarm_l": "LeftArm", "lowerarm_l": "LeftForeArm", "hand_l": "LeftHand", "upperarm_r": "RightArm",
                "lowerarm_r": "RightForeArm", "hand_r": "RightHand", "thigh_l": "LeftLeg", "calf_l": "LeftShin",
                "foot_l": "LeftFoot", "thigh_r": "RightLeg", "calf_r": "RightShin", "foot_r": "RightFoot", "pelvis": "Hips",
                "neck_01": "Neck1"}
    return {"upperarm_l": "LeftArm", "lowerarm_l": "LeftForeArm", "hand_l": "LeftHand", "upperarm_r": "RightArm",
            "lowerarm_r": "RightForeArm", "hand_r": "RightHand", "thigh_l": "LeftUpLeg", "calf_l": "LeftLeg",
            "foot_l": "LeftFoot", "thigh_r": "RightUpLeg", "calf_r": "RightLeg", "foot_r": "RightFoot", "pelvis": "Hips",
            "neck_01": "Neck"}


def poses(anim, maillage, os_voulus):
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("optional_skeletal_mesh", maillage)
    d = anim.get_play_length()
    sortie = []
    for k in range(INSTANTS):
        p = premier(APE.get_anim_pose_at_time(anim, d * k / INSTANTS, opts), unreal.AnimPose)
        sortie.append({o: tuple(getattr(APE.get_bone_pose(p, o, unreal.AnimPoseSpaces.WORLD).translation, c) for c in "xyz")
                       for o in os_voulus})
    return sortie


def angle(u, v):
    nu, nv = math.sqrt(sum(x * x for x in u)), math.sqrt(sum(x * x for x in v))
    c = sum(x * y for x, y in zip(u, v)) / max(nu * nv, 1e-9)
    return math.degrees(math.acos(max(-1.0, min(1.0, c))))


def controler(nom_pack, nom, m_s, m_c):
    p = PACKS[nom_pack]
    src = unreal.load_asset(f"{p['dossier']}/{nom}") if nom_pack != "GameAnimationSample" else next(
        (d.get_asset() for d in animations(p["dossier"], [nom])), None)
    cop = unreal.load_asset(f"{p['sortie']}/{nom}")
    if src is None or cop is None:
        return {"animation": nom, "vert": False, "raison": "absente"}
    corr = correspondances(nom_pack)
    ps = poses(src, m_s, set(corr.values()))
    pc = poses(cop, m_c, set(corr))
    angles = {}
    for seg, (a, b) in SEGMENTS.items():
        tot = 0.0
        for s, c in zip(ps, pc):
            us = tuple(x - y for x, y in zip(s[corr[b]], s[corr[a]]))
            uc = tuple(x - y for x, y in zip(c[b], c[a]))
            tot += angle(us, uc)
        angles[seg] = round(tot / INSTANTS, 1)
    pire = max((a for a in angles if not a.startswith("avant_bras")), key=lambda a: angles[a])
    # seuils de la méthode §7 (v2) : 5° par segment (le dos de sources très différentes : 10°), avant-bras 12°
    seuil = 10.0 if pire == "dos" else 5.0
    ok = angles[pire] <= seuil and max(angles["avant_bras_g"], angles["avant_bras_d"]) <= 12.0
    journal(f"{nom_pack}/{nom} : pire segment {pire} {angles[pire]} °, avant-bras {angles['avant_bras_g']}/"
            f"{angles['avant_bras_d']} ° -> {'VERT' if ok else 'ROUGE'}")
    return {"animation": nom, "angles_moyens_deg": angles, "vert": ok}


# ---------------------------------------------------------------- en avant
def faire(nom_pack, m_s, rig_s, depuis_bassin, choisies, m_c, rig_c):
    rtg = recibleur(f"RTG_{nom_pack}_vers_Manny", rig_s, rig_c, m_s, m_c, depuis_bassin)
    noms = lot(nom_pack, rtg, m_s, m_c, choisies)
    controles = [controler(nom_pack, t, m_s, m_c) for t in PACKS[nom_pack]["temoins"]]
    RAPPORT_DONNEES["packs"][nom_pack] = {"copies": len(noms), "noms": noms, "controles": controles,
                                          "verts": sum(1 for c in controles if c["vert"]), "temoins": len(controles)}


def main():
    os.makedirs(SORTIE_S11, exist_ok=True)
    m_c = charger(CIBLE_MESH)
    rig_c = ik_rig("IK_Manny", m_c, garder=True)
    etapes = []
    for nom_pack, prep in (("Motifect", sources_motifect), ("RunLikeHell", sources_rlh), ("GameAnimationSample", sources_gas)):
        try:
            m_s = prep()
            if nom_pack == "Motifect":
                rig_s = ik_rig("IK_Motifect", m_s, MOTIFECT_RACINE, MOTIFECT_CHAINES)
                choisies = animations(PACKS[nom_pack]["dossier"])
            elif nom_pack == "RunLikeHell":
                rig_s = ik_rig("IK_RunLikeHell", m_s, RLH_RACINE, RLH_CHAINES)
                choisies = animations(PACKS[nom_pack]["dossier"])
            else:
                rig_s = ik_rig("IK_UEFN_S11", m_s)
                choisies = animations(PACKS[nom_pack]["dossier"], GAS_CHOISIES)
            faire(nom_pack, m_s, rig_s, nom_pack != "GameAnimationSample", choisies, m_c, rig_c)
            etapes.append(f"{nom_pack} fait")
        except Exception as e:   # un pack en échec n'empêche pas les autres ; l'erreur est écrite au rapport
            journal(f"ERREUR {nom_pack} : {e}")
            RAPPORT_DONNEES["packs"][nom_pack] = {"erreur": str(e)}
            etapes.append(f"{nom_pack} en échec")
    with open(RAPPORT, "w", encoding="utf-8") as f:
        json.dump(RAPPORT_DONNEES, f, ensure_ascii=False, indent=1)
    journal(f"fini : {', '.join(etapes)} ; rapport {RAPPORT}")


if __name__ == "__main__":
    main()
