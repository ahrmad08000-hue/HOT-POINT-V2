"""PNJ civils : sort d'Unreal, sans écran, ce qui est vraiment enregistré dans les Skeletal Mesh des civils (points, triangles, poids
de peau, os) et la même chose pour le mannequin, pour le contrôle chiffré dans Blender (Tools/pnj/etirement.py). L'export FBX d'un
Skeletal Mesh n'est pas possible sans écran (FbxSkeletalMeshExport.cpp prépare toujours la cuisson des matières, qui demande un rendu).

  PNJ_CIVILS=civil_1_poseA,civil_04_homme_affaires python -I Tools/ville_neuve/lancer_unreal.py ../pnj/sortir_poids

Pour chaque animation d'ANIMS et 12 instants de chacune, les matrices de peau de chaque os (pose de référence inverse puis pose de
l'animation, en espace du personnage), calculées par Unreal (AnimPose.h : GetAnimPoseAtTime, GetBonePose, GetRefBonePose ; le
personnage est donné à l'évaluation, comme en jeu). Écrit Saved/Claude/PNJ/civils/<dossier>/unreal/maillage.json et
Saved/Claude/PNJ/mannequin/maillage.json ; ne modifie rien.
"""
import json
import os
import re

import unreal

RACINE = os.path.join(unreal.Paths.project_dir(), "Saved", "Claude", "PNJ")
GS = unreal.GeometryScript_BoneWeights
ANIMS = "/Game/Characters/Mannequins/Anims/Unarmed"
ANIMATIONS = {"repos": f"{ANIMS}/MM_Idle", "marche": f"{ANIMS}/Walk/MF_Unarmed_Walk_Fwd",
              "course": f"{ANIMS}/Jog/MF_Unarmed_Jog_Fwd", "saut": f"{ANIMS}/Jump/MM_Jump"}
INSTANTS = 12
APE = unreal.AnimPoseExtensions


def premier(r, type_):
    return next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, type_))


def sortir(chemin_asset, fichier):
    skm = unreal.load_asset(chemin_asset)
    if skm is None:
        unreal.log_warning(f"PNJ SORTIE : {chemin_asset} absent, passé")
        return
    m = unreal.DynamicMesh()
    r = unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        skm, m, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    m = premier(r, unreal.DynamicMesh)
    pos = list(unreal.GeometryScript_List.convert_vector_list_to_array(
        premier(unreal.GeometryScript_MeshQueries.get_all_vertex_positions(m, False), unreal.GeometryScriptVectorList)))
    tris = list(unreal.GeometryScript_List.convert_triangle_list_to_array(
        premier(unreal.GeometryScript_MeshQueries.get_all_triangle_indices(m, False), unreal.GeometryScriptTriangleList)))
    infos = premier(GS.get_all_bones_info(m), unreal.Array)
    os_ = [{"nom": str(b.name), "parent": b.parent_index,
            "pos": [b.world_transform.translation.x, b.world_transform.translation.y, b.world_transform.translation.z]}
           for b in infos]
    poids, max_os = [], 0
    for vid in range(len(pos)):
        w = premier(GS.get_vertex_bone_weights(m, vid), unreal.Array)
        w = [[x.bone_index, round(x.weight, 5)] for x in w if x.weight > 0]
        max_os = max(max_os, len(w))
        poids.append(w)
    noms = [b["nom"] for b in os_]
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("optional_skeletal_mesh", skm)
    poses = {}
    for cle, chemin_anim in ANIMATIONS.items():
        anim = unreal.load_asset(chemin_anim)
        duree = anim.get_play_length()
        poses[cle] = []
        for k in range(INSTANTS):
            instant = duree * k / INSTANTS
            pose = premier(APE.get_anim_pose_at_time(anim, instant, opts), unreal.AnimPose)
            matrices = []
            for n in noms:
                ref = APE.get_ref_bone_pose(pose, n, unreal.AnimPoseSpaces.WORLD)
                cour = APE.get_bone_pose(pose, n, unreal.AnimPoseSpaces.WORLD)
                m = unreal.MathLibrary.compose_transforms(unreal.MathLibrary.invert_transform(ref), cour).to_matrix()
                matrices.append([[round(getattr(getattr(m, pl), c), 6) for c in "xyzw"]
                                 for pl in ("x_plane", "y_plane", "z_plane", "w_plane")])
            poses[cle].append({"instant": round(instant, 4), "matrices": matrices})
    donnees = {"asset": chemin_asset, "poses": poses, "points": [[round(p.x, 3), round(p.y, 3), round(p.z, 3)] for p in pos],
               "triangles": [[t.x, t.y, t.z] for t in tris], "os": os_, "poids": poids, "max_os_par_point": max_os}
    os.makedirs(os.path.dirname(fichier), exist_ok=True)
    with open(fichier, "w", encoding="utf-8") as f:
        json.dump(donnees, f)
    unreal.log_warning(f"PNJ SORTIE : {chemin_asset} -> {fichier} : {len(pos)} points, {len(tris)} triangles, "
                       f"{len(os_)} os, {max_os} os au plus par point")


try:
    sortir("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple", os.path.join(RACINE, "mannequin", "maillage.json"))
    for dossier in [d.strip() for d in os.environ.get("PNJ_CIVILS", "civil_1_poseA").split(",") if d.strip()]:
        nom = "Civil_%02d" % int(re.search(r"civil_(\d+)", dossier).group(1))
        sortir(f"/Game/PNJ/Civils/{nom}/SKM_{nom}", os.path.join(RACINE, "civils", dossier, "unreal", "maillage.json"))
finally:
    unreal.SystemLibrary.quit_editor()
