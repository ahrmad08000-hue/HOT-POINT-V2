"""TP1, tâche 6 (1/3) : sort d'Unreal, sans écran, les maillages du corps entier du pack police et de chaque pièce de
Data/Personnages/Pieces.csv (points, triangles, poids de peau et noms des os), pour le calcul des formes de corpulence dans Blender
(Tools/personnages/corpulence.py). Même méthode que Tools/pnj/sortir_poids.py (session civils) : l'export FBX d'un Skeletal Mesh
est impossible sans écran ; on lit ce qui est vraiment enregistré, par Geometry Script.

  python -I Tools/personnages/lancer.py sortir_maillages

Écrit Saved/Claude/TP1/corpulence/maillages/<PIECE>.json et CORPS_ENTIER.json ; ne modifie rien.
Les numéros des points sont ceux du maillage dynamique d'Unreal : la 3e étape (morphs.py) les relit dans le même ordre.
"""
import csv
import json
import os

import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TP1", "corpulence", "maillages")
CORPS_ENTIER = "/Game/Modular_Police/Mesh/Male/Body_Modules/European/SKM_Body_Full"
GS = unreal.GeometryScript_BoneWeights


def premier(r, type_):
    return next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, type_))


def sortir(chemin_asset, fichier, avec_poids):
    skm = unreal.load_asset(chemin_asset.split(".")[0])
    if not skm:
        raise RuntimeError(f"ERREUR TP1 maillage introuvable : {chemin_asset}")
    m = premier(unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        skm, unreal.DynamicMesh(), unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD()),
        unreal.DynamicMesh)
    pos = list(unreal.GeometryScript_List.convert_vector_list_to_array(
        premier(unreal.GeometryScript_MeshQueries.get_all_vertex_positions(m, False), unreal.GeometryScriptVectorList)))
    tris = list(unreal.GeometryScript_List.convert_triangle_list_to_array(
        premier(unreal.GeometryScript_MeshQueries.get_all_triangle_indices(m, False), unreal.GeometryScriptTriangleList)))
    donnees = {"asset": chemin_asset, "points": [[round(p.x, 4), round(p.y, 4), round(p.z, 4)] for p in pos],
               "triangles": [[t.x, t.y, t.z] for t in tris]}
    if avec_poids:
        infos = premier(GS.get_all_bones_info(m), unreal.Array)
        donnees["os"] = [str(b.name) for b in infos]
        poids = []
        for vid in range(len(pos)):
            w = premier(GS.get_vertex_bone_weights(m, vid), unreal.Array)
            poids.append([[x.bone_index, round(x.weight, 5)] for x in w if x.weight > 0])
        donnees["poids"] = poids
    with open(fichier, "w", encoding="utf-8") as f:
        json.dump(donnees, f)
    unreal.log(f"TP1 sortie : {chemin_asset} -> {os.path.basename(fichier)} : {len(pos)} points, {len(tris)} triangles")


try:
    os.makedirs(SORTIE, exist_ok=True)
    sortir(CORPS_ENTIER, os.path.join(SORTIE, "CORPS_ENTIER.json"), True)
    with open(os.path.join(RACINE, "Data", "Personnages", "Pieces.csv"), encoding="utf-8") as f:
        for ligne in csv.DictReader(f):
            # une copie déjà munie de morphs (tâche 6) a la même forme de base que la pièce du pack : on peut relancer
            sortir(ligne["maillage"], os.path.join(SORTIE, ligne["Name"] + ".json"), False)
except Exception:
    import traceback
    unreal.log_error("TP1 SORTIE ERREUR : " + traceback.format_exc())
finally:
    unreal.SystemLibrary.quit_editor()
