"""S5 blessés-menottes (fiche TASKS/T08a-arrestation.md, partie « Blessés ») : relevé des 39 gestes IRAP reciblés sur Manny, sans écran.

  python -I Tools/arrestation/unreal.py irap_releve

Pour chaque animation de /Game/Animations/Reciblees/IRAP : durée, images, et à 9 instants la place (monde, cm) de la racine, du bassin,
de la tête, des mains et des pieds, évaluée sur SKM_Manny_Simple (AnimPoseExtensions, Engine/Source/Editor/AnimationBlueprintLibrary/
Public/AnimPose.h l.57-82 : sans extraction du mouvement racine, la pose garde le déplacement de la racine). On en tire :
  - la posture (couché, à genoux, debout) au début, au milieu et à la fin : qui est relevé et qui relève ;
  - pour les versions _RM, le déplacement de la racine (vitesse propre d'un ramper : la cadence de lecture suivra la vitesse décidée par
    le serveur, sans pied qui glisse) ; pour les versions sans _RM, si le corps dérive loin de la racine (geste « sur place » ou non).
Aussi : la matière physique (poupée de chiffon) de Manny, Quinn et des civils. Sortie : Saved/Claude/S5/irap_releve.json.
"""
import json
import os

import unreal

RACINE = unreal.Paths.project_dir()
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S5")
DOSSIER = "/Game/Animations/Reciblees/IRAP"
OS = ["root", "pelvis", "spine_03", "head", "hand_l", "hand_r", "foot_l", "foot_r", "calf_l", "calf_r", "lowerarm_l", "lowerarm_r"]
INSTANTS = 8
APE = unreal.AnimPoseExtensions


def premier(r, type_):
    return next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, type_))


def vec(t):
    return [round(t.x, 1), round(t.y, 1), round(t.z, 1)]


def main():
    os.makedirs(SORTIE, exist_ok=True)
    manny = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
    resultat = {"animations": {}, "physique": {}}
    for chemin in sorted(unreal.EditorAssetLibrary.list_assets(DOSSIER, recursive=False, include_folder=False)):
        anim = unreal.load_asset(chemin)
        if not isinstance(anim, unreal.AnimSequence):
            continue
        duree = anim.get_play_length()
        opts = unreal.AnimPoseEvaluationOptions()
        opts.set_editor_property("optional_skeletal_mesh", manny)
        instants = []
        for k in range(INSTANTS + 1):
            t = duree * k / INSTANTS
            p = premier(APE.get_anim_pose_at_time(anim, t, opts), unreal.AnimPose)
            instants.append({"t": round(t, 3), **{o: vec(APE.get_bone_pose(p, o, unreal.AnimPoseSpaces.WORLD).translation) for o in OS}})
        nom = chemin.rsplit("/", 1)[1].split(".")[0]
        info = {"duree_s": round(duree, 3), "images": unreal.AnimationLibrary.get_num_frames(anim),
                "racine_mouvement": bool(anim.get_editor_property("enable_root_motion")),
                "verrou_racine": bool(anim.get_editor_property("force_root_lock")),
                "instants": instants}
        # déplacement de la racine et du bassin entre le début et la fin (cm), et vitesse moyenne (cm/s)
        a, b = instants[0], instants[-1]
        for o in ("root", "pelvis"):
            d = [b[o][i] - a[o][i] for i in range(3)]
            info[f"deplacement_{o}"] = [round(x, 1) for x in d]
            info[f"vitesse_{o}_cm_s"] = round((d[0] ** 2 + d[1] ** 2) ** 0.5 / max(duree, 1e-3), 1)
        info["bassin_z"] = [i["pelvis"][2] for i in instants]
        info["tete_z"] = [i["head"][2] for i in instants]
        resultat["animations"][nom] = info
        unreal.log(f"S5 IRAP {nom} : {duree:.2f} s, bassin {info['bassin_z'][0]:.0f} -> {info['bassin_z'][4]:.0f} -> {info['bassin_z'][-1]:.0f} cm, "
                   f"racine {info['deplacement_root']}, bassin {info['deplacement_pelvis']}")
    for chemin in ["/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple", "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"] + \
            [f"/Game/PNJ/Civils/Civil_{n:02d}/SKM_Civil_{n:02d}" for n in range(1, 18)]:
        skm = unreal.load_asset(chemin)
        pa = skm.get_editor_property("physics_asset") if skm else None
        resultat["physique"][chemin] = pa.get_path_name() if pa else None
    abp = unreal.load_asset("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed")
    resultat["abp_unarmed"] = abp.get_path_name() if abp else None
    with open(os.path.join(SORTIE, "irap_releve.json"), "w", encoding="utf-8") as f:
        json.dump(resultat, f, ensure_ascii=False, indent=1)
    unreal.log(f"S5 IRAP : {len(resultat['animations'])} animations relevées")


try:
    main()
except Exception:
    import traceback
    unreal.log_error("S5 IRAP ERREUR : " + traceback.format_exc())
