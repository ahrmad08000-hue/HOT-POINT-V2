"""PNJ civils, étape 4 de la méthode (TASKS/TM2-methode-civils.md) : poser le squelette du mannequin d'Unreal (SK_Mannequin) sur un
civil nettoyé (Tools/pnj/nettoyer.py), par Geometry Script, comme l'« Action Utility » d'Epic pour transférer les poids de peau :

  PNJ_CIVILS=civil_1_poseA,civil_04_homme_affaires python -I Tools/ville_neuve/lancer_unreal.py ../pnj/poids_unreal

Pour chaque dossier de Saved/Claude/PNJ/civils/ :
  1. importe <dossier>/nettoye/SM_Civil.fbx en Static Mesh sans Nanite : /Game/PNJ/Civils/Civil_NN/SM_Civil_NN (+ matière, texture) ;
  2. copie le mannequin (SKM_Manny_Simple) et le civil dans deux Dynamic Mesh, contrôle qu'ils se superposent (même repère) ;
  3. copie les os du mannequin (CopyBonesFromMesh) puis transfère ses poids (TransferBoneWeightsFromMesh, méthode Inpaint Weights,
     rayon 0,05 de la diagonale, angle 30°, couches superposées acceptées) ; pour les dossiers de PNJ_TENUE_LONGUE (qamis, robe),
     le tissu qui ne colle pas aux jambes est recalculé au lieu d'être copié (masque d'Inpaint, voir masque_tenue_longue) ;
  4. contrôles de la méthode (§4, vérification 4) : aucun poids sur les os ik_*, 4 os au plus par point (les plus forts gardés,
     renormalisés), os dominants attendus par zone (tête, mains, pieds) ;
  5. crée /Game/PNJ/Civils/Civil_NN/SKM_Civil_NN sur /Game/Characters/Mannequins/Meshes/SK_Mannequin (os et pose du mannequin :
     toutes ses animations marchent sans reciblage) et enregistre.
Bilan : Saved/Claude/PNJ/civils/<dossier>/unreal/poids.json. Ne touche ni aux os ni aux réglages de SK_Mannequin. Noms vérifiés dans
Engine/Plugins/Runtime/GeometryScripting/Source/GeometryScriptingCore/Public/GeometryScript/MeshBoneWeightFunctions.h (449, 464),
MeshAssetFunctions.h (267, 410), MeshQueryFunctions.h, MeshSpatialFunctions.h et GeometryScriptingEditor/.../CreateNewAssetUtilityFunctions.h (203).
"""
import json
import os
import re
import statistics
import traceback

import unreal

RACINE = unreal.Paths.project_dir()
CIVILS = os.path.join(RACINE, "Saved", "Claude", "PNJ", "civils")
MANNY = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
SQUELETTE = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
DESTINATION = "/Game/PNJ/Civils"
MATIERE = "/Game/PNJ/Materiaux/M_PNJ_Civil"
MAX_OS = 4
MASQUE = "PNJ_Inpaint"
MASQUE_Z_CM = tuple(float(x) for x in os.environ.get("PNJ_MASQUE_Z", "12,76").split(","))   # hauteurs du tissu recalculé (cm)
MASQUE_ECART_CM = 3.0
TENUES_LONGUES = {d.strip() for d in os.environ.get("PNJ_TENUE_LONGUE", "").split(",") if d.strip()}
GS = unreal.GeometryScript_BoneWeights
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary


def log(msg):
    unreal.log_warning("PNJ POIDS : " + msg)


def maillage(r):
    """Les fonctions de Geometry Script rendent (maillage, sorties...) : garde le maillage, vérifie l'issue s'il y en a une."""
    if isinstance(r, tuple):
        for x in r[1:]:
            if isinstance(x, unreal.GeometryScriptOutcomePins) and x != unreal.GeometryScriptOutcomePins.SUCCESS:
                raise RuntimeError(f"issue {x}")
        return r[0]
    return r


def positions(m):
    r = unreal.GeometryScript_MeshQueries.get_all_vertex_positions(m, False)
    liste = next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, unreal.GeometryScriptVectorList))
    return list(unreal.GeometryScript_List.convert_vector_list_to_array(liste))


def boite(m):
    b = unreal.GeometryScript_MeshQueries.get_mesh_bounding_box(m)
    return [round(b.min.x, 1), round(b.min.y, 1), round(b.min.z, 1), round(b.max.x, 1), round(b.max.y, 1), round(b.max.z, 1)]


def importer(fbx, dossier, nom):
    t = unreal.AssetImportTask()
    t.filename = fbx
    t.destination_path = dossier
    t.destination_name = nom
    t.replace_existing = True
    t.automated = True
    t.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    sm = None
    for chemin in EAL.list_assets(dossier, recursive=False):
        a = EAL.load_asset(chemin.split(".")[0])
        if isinstance(a, unreal.StaticMesh):
            sm = a
    if sm is None:
        raise RuntimeError(f"import sans Static Mesh : {fbx} ({list(t.imported_object_paths)})")
    ns = sm.get_editor_property("nanite_settings")
    if ns.get_editor_property("enabled"):
        ns.set_editor_property("enabled", False)
        sm.set_editor_property("nanite_settings", ns)
    return sm


def matiere_commune():
    """M_PNJ_Civil : une seule matière pour tous les civils (méthode, étape 6) ; la texture de chacun est un paramètre (« Couleur »)."""
    m = EAL.load_asset(MATIERE) if EAL.does_asset_exist(MATIERE) else None
    if m is not None:
        return m
    outils = unreal.AssetToolsHelpers.get_asset_tools()
    dossier, nom = MATIERE.rsplit("/", 1)
    m = outils.create_asset(nom, dossier, unreal.Material, unreal.MaterialFactoryNew())
    tex = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -500, 0)
    tex.set_editor_property("parameter_name", "Couleur")
    MEL.connect_material_property(tex, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    rug = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 300)
    rug.set_editor_property("parameter_name", "Rugosite")
    rug.set_editor_property("default_value", 0.75)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    m.set_editor_property("used_with_skeletal_mesh", True)
    MEL.recompile_material(m)
    EAL.save_asset(MATIERE, only_if_is_dirty=False)
    return m


def matiere_du_civil(png, chemin, nom):
    """Texture du civil (sortie de nettoyer.py) et son instance de M_PNJ_Civil."""
    t = unreal.AssetImportTask()
    t.filename = png
    t.destination_path = chemin
    t.destination_name = f"T_{nom}"
    t.replace_existing = True
    t.automated = True
    t.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    tex = EAL.load_asset(f"{chemin}/T_{nom}")
    if tex is None:
        raise RuntimeError(f"texture non importée : {png}")
    if EAL.does_asset_exist(f"{chemin}/MI_{nom}"):
        EAL.delete_asset(f"{chemin}/MI_{nom}")
    mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        f"MI_{nom}", chemin, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, matiere_commune())
    MEL.set_material_instance_texture_parameter_value(mi, "Couleur", tex)
    return mi


def superposition(source, cible):
    """Distance (cm) d'un point sur 10 du civil à la surface du mannequin : vérifie le repère commun avant le transfert."""
    bvh = unreal.GeometryScript_MeshSpatial.build_bvh_for_mesh(source)
    bvh = next(x for x in (bvh if isinstance(bvh, tuple) else (bvh,)) if isinstance(x, unreal.GeometryScriptDynamicMeshBVH))
    opts = unreal.GeometryScriptSpatialQueryOptions()
    d = []
    for p in positions(cible)[::10]:
        r = unreal.GeometryScript_MeshSpatial.find_nearest_point_on_mesh(source, bvh, p, opts)
        point = next(x for x in r if isinstance(x, unreal.GeometryScriptTrianglePoint))
        if point.valid:
            q = point.position
            d.append(((p.x - q.x) ** 2 + (p.y - q.y) ** 2 + (p.z - q.z) ** 2) ** 0.5)
    d.sort()
    return {"mediane_cm": round(statistics.median(d), 2), "p90_cm": round(d[int(len(d) * 0.9)], 2), "max_cm": round(d[-1], 2)}


def masque_tenue_longue(source, cible):
    """Parade de la méthode (étape 4, tenues longues : qamis, robe, abaya) : les points du tissu sous l'entrejambe du mannequin
    (76 cm) et au-dessus des pieds, à plus de 3 cm de sa peau (tissu qui ne colle pas aux jambes), sont recalculés par l'Inpaint au
    lieu d'être copiés d'une jambe (option InpaintMask, carte de poids lue par TransferBoneWeights.cpp, ForceInpaintWeightMapName)."""
    bvh = unreal.GeometryScript_MeshSpatial.build_bvh_for_mesh(source)
    bvh = next(x for x in (bvh if isinstance(bvh, tuple) else (bvh,)) if isinstance(x, unreal.GeometryScriptDynamicMeshBVH))
    opts = unreal.GeometryScriptSpatialQueryOptions()
    valeurs = []
    for p in positions(cible):
        v = 0.0
        if MASQUE_Z_CM[0] < p.z < MASQUE_Z_CM[1]:
            r = unreal.GeometryScript_MeshSpatial.find_nearest_point_on_mesh(source, bvh, p, opts)
            q = next(x for x in r if isinstance(x, unreal.GeometryScriptTrianglePoint)).position
            v = 1.0 if ((p.x - q.x) ** 2 + (p.y - q.y) ** 2 + (p.z - q.z) ** 2) ** 0.5 > MASQUE_ECART_CM else 0.0
        valeurs.append(v)
    r = unreal.GeometryScript_WeightMaps.find_or_add_mesh_weight_map(cible, MASQUE)
    poignee = next(x for x in r if isinstance(x, unreal.GeometryScriptWeightMapHandle))
    liste = unreal.GeometryScript_List.convert_array_to_scalar_list(valeurs)
    liste = next(x for x in (liste if isinstance(liste, tuple) else (liste,)) if isinstance(x, unreal.GeometryScriptScalarList))
    unreal.GeometryScript_WeightMaps.set_mesh_weight_map_values(cible, liste, poignee, False)
    return int(sum(valeurs))


def retirer_morceaux_sans_appui(source, cible):
    """Le critère d'appariement d'Epic, refait ici morceau par morceau sur le maillage tel qu'Unreal le voit (TransferBoneWeights.cpp,
    l. 655-700 ; rayon = 0,05 x la diagonale du civil, MeshBoneWeightFunctions.cpp:738) : un morceau dont aucun point n'est à moins
    du rayon de la peau du mannequin avec des normales à moins de 30° (ou retournées) rend l'Inpaint impossible ; il est retiré.
    Marge : 3 points au moins, à 0,8 x le rayon et 25° (normale de face du mannequin au lieu de la normale interpolée). Renvoie [morceaux, triangles]."""
    pos = positions(cible)
    r = unreal.GeometryScript_MeshQueries.get_all_triangle_indices(cible, False)
    tris = list(unreal.GeometryScript_List.convert_triangle_list_to_array(
        next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, unreal.GeometryScriptTriangleList))))
    parent = list(range(len(pos)))

    def racine(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a

    normales = [[0.0, 0.0, 0.0] for _ in pos]
    for t in tris:
        for a, b in ((t.x, t.y), (t.y, t.z)):
            ra, rb = racine(a), racine(b)
            if ra != rb:
                parent[ra] = rb
        p0, p1, p2 = pos[t.x], pos[t.y], pos[t.z]
        ux, uy, uz = p1.x - p0.x, p1.y - p0.y, p1.z - p0.z
        vx, vy, vz = p2.x - p0.x, p2.y - p0.y, p2.z - p0.z
        n = (uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx)
        for v in (t.x, t.y, t.z):
            normales[v][0] += n[0]
            normales[v][1] += n[1]
            normales[v][2] += n[2]
    b = unreal.GeometryScript_MeshQueries.get_mesh_bounding_box(cible)
    rayon = 0.8 * 0.05 * ((b.max.x - b.min.x) ** 2 + (b.max.y - b.min.y) ** 2 + (b.max.z - b.min.z) ** 2) ** 0.5
    cos_max = 0.906          # cos 25°
    bvh = unreal.GeometryScript_MeshSpatial.build_bvh_for_mesh(source)
    bvh = next(x for x in (bvh if isinstance(bvh, tuple) else (bvh,)) if isinstance(x, unreal.GeometryScriptDynamicMeshBVH))
    opts = unreal.GeometryScriptSpatialQueryOptions()
    appuyes, compte = set(), {}
    for vid, p in enumerate(pos):
        rc = racine(vid)
        if rc in appuyes:
            continue
        q = next(x for x in unreal.GeometryScript_MeshSpatial.find_nearest_point_on_mesh(source, bvh, p, opts)
                 if isinstance(x, unreal.GeometryScriptTrianglePoint))
        if not q.valid:
            continue
        d = ((p.x - q.position.x) ** 2 + (p.y - q.position.y) ** 2 + (p.z - q.position.z) ** 2) ** 0.5
        if d > rayon:
            continue
        fn = unreal.GeometryScript_MeshQueries.get_triangle_face_normal(source, q.triangle_id)
        fn = fn[0] if isinstance(fn, tuple) else fn
        n = normales[vid]
        ln = (n[0] ** 2 + n[1] ** 2 + n[2] ** 2) ** 0.5
        if ln > 0 and abs(n[0] * fn.x + n[1] * fn.y + n[2] * fn.z) / ln >= cos_max:
            compte[rc] = compte.get(rc, 0) + 1
            if compte[rc] >= 3:
                appuyes.add(rc)
    a_retirer = [tid for tid, t in enumerate(tris) if racine(t.x) not in appuyes]
    morceaux = len({racine(t.x) for t in tris if racine(t.x) not in appuyes})
    if a_retirer:
        liste = unreal.GeometryScript_List.convert_array_to_index_list(a_retirer)
        liste = next(x for x in (liste if isinstance(liste, tuple) else (liste,)) if isinstance(x, unreal.GeometryScriptIndexList))
        unreal.GeometryScript_MeshEdits.delete_triangles_from_mesh(cible, liste)
    return [morceaux, len(a_retirer)]


def controler_et_limiter(m, noms):
    """Vérification 4 de la méthode : os ik_*, nombre d'os par point (au plus MAX_OS : les plus forts, renormalisés)."""
    pos = positions(m)
    plus_de_max, sur_ik, sans = 0, 0, []
    nb_os, zones = {}, {"tete": {}, "mains": {}, "pieds": {}}
    for vid, p in enumerate(pos):
        r = GS.get_vertex_bone_weights(m, vid)
        poids = next((x for x in r if isinstance(x, unreal.Array)), [])
        poids = [(w.bone_index, w.weight) for w in poids if w.weight > 0]
        if not poids:
            sans.append(vid)
            continue
        poids.sort(key=lambda bw: -bw[1])
        nb_os[len(poids)] = nb_os.get(len(poids), 0) + 1
        ik = any(noms[i].startswith("ik_") for i, _ in poids)
        sur_ik += ik
        if len(poids) > MAX_OS or ik:
            plus_de_max += len(poids) > MAX_OS
            garde = [(i, w) for i, w in poids if not noms[i].startswith("ik_")][:MAX_OS]
            total = sum(w for _, w in garde)
            nouveaux = [unreal.GeometryScriptBoneWeight(bone_index=i, weight=w / total) for i, w in garde]
            GS.set_vertex_bone_weights(m, vid, nouveaux)
        dominant = noms[poids[0][0]]
        zone = "tete" if p.z > 165 else "mains" if abs(p.x) > 52 else "pieds" if p.z < 8 else None
        if zone:
            zones[zone][dominant] = zones[zone].get(dominant, 0) + 1
    resume = {z: dict(sorted(d.items(), key=lambda kv: -kv[1])[:5]) for z, d in zones.items()}
    # points restés sans poids (quelques-uns : faces minuscules) : poids du point pesé le plus proche ; au-delà de 0,5 %, le transfert
    # a échoué et le civil est refusé (traiter)
    corriges = []
    if 0 < len(sans) <= 0.005 * len(pos):
        sans_set = set(sans)
        peses = [(vid, p) for vid, p in enumerate(pos) if vid not in sans_set]
        for vid in sans:
            p = pos[vid]
            proche = min(peses, key=lambda vp: (vp[1].x - p.x) ** 2 + (vp[1].y - p.y) ** 2 + (vp[1].z - p.z) ** 2)[0]
            r = GS.get_vertex_bone_weights(m, proche)
            poids = next((x for x in r if isinstance(x, unreal.Array)), [])
            GS.set_vertex_bone_weights(m, vid, list(poids))
            corriges.append([round(p.x, 1), round(p.y, 1), round(p.z, 1)])
        sans = []
    return {"points": len(pos), "points_sans_poids": len(sans), "points_sans_poids_corriges": corriges, "points_plus_de_4_os_avant": plus_de_max, "points_sur_ik": sur_ik,
            "os_par_point_avant": dict(sorted(nb_os.items())), "os_dominants_par_zone": resume}


def traiter(dossier, manny, squelette, source):
    num = int(re.search(r"civil_(\d+)", dossier).group(1))
    nom = f"Civil_{num:02d}"
    chemin = f"{DESTINATION}/{nom}"
    sortie = os.path.join(CIVILS, dossier, "unreal")
    os.makedirs(sortie, exist_ok=True)
    bilan = {"civil": dossier, "asset": f"{chemin}/SKM_{nom}"}
    fbx = os.path.join(CIVILS, dossier, "nettoye", "SM_Civil.fbx")
    # rien n'est touché dans le dossier du civil avant la réussite : le Static Mesh de transfert va dans un dossier à part, retiré
    # à la fin (un échec laisse le civil précédent intact, avec sa matière)
    transfert = f"{DESTINATION}/_Transfert/{nom}"
    if EAL.does_directory_exist(transfert):
        EAL.delete_directory(transfert)
    sm = importer(fbx, transfert, f"SM_{nom}")
    cible = unreal.DynamicMesh()
    cible = maillage(unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(
        sm, cible, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD(), True))
    bilan["boite_civil_cm"] = boite(cible)
    bilan["boite_mannequin_cm"] = boite(source)
    bilan["superposition"] = superposition(source, cible)
    log(f"{nom} : boîte {bilan['boite_civil_cm']} (mannequin {bilan['boite_mannequin_cm']}), superposition {bilan['superposition']}")
    if bilan["superposition"]["mediane_cm"] > 14.0:   # erreur de repère : 20 cm et plus ; civil rond en robe longue : ~10 cm
        raise RuntimeError(f"{nom} : civil mal superposé au mannequin ({bilan['superposition']}) : repère ou échelle faux")

    # réparation avant le transfert (série du 06/11 : l'Inpaint échouait sur les 14 civils de l'après-midi) : sommets « nœud
    # papillon » séparés, triangles dégénérés réparés ou retirés, numérotation compactée (MeshRepairFunctions.h)
    MR = unreal.GeometryScript_MeshRepair
    bilan["morceaux_avant_reparation"] = unreal.GeometryScript_MeshQueries.get_num_connected_components(cible)
    # l'import coupe le maillage à certaines arêtes (civil 02 : 19 morceaux dans Blender, 217 ici) ; un seul morceau sans point
    # apparié au mannequin fait échouer tout l'Inpaint : on ressoude les arêtes confondues
    souder = unreal.GeometryScriptWeldEdgesOptions()
    souder.set_editor_property("tolerance", 0.001)
    souder.set_editor_property("only_unique_pairs", False)
    cible = maillage(MR.weld_mesh_edges(cible, souder))
    bilan["morceaux_apres_soudure"] = unreal.GeometryScript_MeshQueries.get_num_connected_components(cible)
    cible = maillage(MR.split_mesh_bowties(cible, True, False))
    cible = maillage(MR.repair_mesh_degenerate_geometry(cible, unreal.GeometryScriptDegenerateTriangleOptions()))
    cible = maillage(MR.compact_mesh(cible))
    bilan["morceaux_apres_reparation"] = unreal.GeometryScript_MeshQueries.get_num_connected_components(cible)
    bilan["morceaux_sans_appui_retires"] = retirer_morceaux_sans_appui(source, cible)
    cible = maillage(MR.compact_mesh(cible))
    log(f"{nom} : morceaux {bilan['morceaux_avant_reparation']} -> soudure {bilan['morceaux_apres_soudure']} -> "
        f"{bilan['morceaux_apres_reparation']} ; sans appui retirés {bilan['morceaux_sans_appui_retires']}")
    cible = maillage(GS.copy_bones_from_mesh(source, cible, unreal.GeometryScriptCopyBonesFromMeshOptions()))
    o = unreal.GeometryScriptTransferBoneWeightsOptions()
    o.set_editor_property("transfer_method", unreal.TransferBoneWeightsMethod.INPAINT_WEIGHTS)
    o.set_editor_property("radius_percentage", 0.05)
    o.set_editor_property("normal_threshold", 30.0)
    o.set_editor_property("layered_mesh_support", True)
    if dossier in TENUES_LONGUES:
        bilan["tenue_longue_points_recalcules"] = masque_tenue_longue(source, cible)
        o.set_editor_property("inpaint_mask", MASQUE)
        log(f"{nom} : tenue longue, {bilan['tenue_longue_points_recalcules']} points recalculés par l'Inpaint")
    cible = maillage(GS.transfer_bone_weights_from_mesh(source, cible, o, unreal.GeometryScriptMeshSelection()))
    r = GS.get_all_bones_info(cible)
    infos = next(x for x in r if isinstance(x, unreal.Array))
    noms = {b.index: str(b.name) for b in infos}
    bilan["os"] = len(noms)
    bilan["controle"] = controler_et_limiter(cible, noms)
    log(f"{nom} : {json.dumps(bilan['controle'], ensure_ascii=False)}")
    if bilan["controle"]["points_sans_poids"]:
        with open(os.path.join(sortie, "poids_echec.json"), "w", encoding="utf-8") as f:
            json.dump(bilan, f, indent=1, ensure_ascii=False)
        EAL.delete_directory(transfert)
        raise RuntimeError(f"{nom} : transfert incomplet ({bilan['controle']['points_sans_poids']} points sans poids) : "
                           "pas de Skeletal Mesh, civil précédent gardé")

    # réussite : matière, remplacement du Skeletal Mesh précédent
    mi = matiere_du_civil(os.path.join(CIVILS, dossier, "nettoye", "T_Civil_couleur.png"), chemin, nom)
    if EAL.does_asset_exist(f"{chemin}/SKM_{nom}"):
        log(f"{nom} : ancien Skeletal Mesh supprimé : {EAL.delete_asset(f'{chemin}/SKM_{nom}')}")
    opts = unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions()
    matieres = {m.get_editor_property("material_slot_name"): mi for m in sm.get_editor_property("static_materials")}
    opts.set_editor_property("materials", matieres)
    opts.set_editor_property("use_mesh_bone_proportions", True)   # pose de repos = celle de SKM_Manny_Simple (os copiés)
    r = unreal.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh(cible, squelette, f"{chemin}/SKM_{nom}", opts)
    skm = r[0] if isinstance(r, tuple) else r
    if not isinstance(skm, unreal.SkeletalMesh):
        raise RuntimeError(f"{nom} : Skeletal Mesh non créé ({r})")
    bilan["matieres"] = {str(k): v.get_path_name() if v else None for k, v in matieres.items()}
    bilan["skeletal_mesh"] = skm.get_path_name()
    bilan["squelette"] = skm.get_editor_property("skeleton").get_path_name()
    EAL.save_directory(chemin, only_if_is_dirty=False, recursive=True)
    # le Static Mesh n'a servi qu'au transfert : retiré avec son dossier (le dépôt garde le Skeletal Mesh, sa matière, sa texture)
    del sm
    bilan["transfert_retire"] = EAL.delete_directory(transfert)
    with open(os.path.join(sortie, "poids.json"), "w", encoding="utf-8") as f:
        json.dump(bilan, f, indent=1, ensure_ascii=False)
    log(f"{nom} : fait -> {skm.get_path_name()}")
    return bilan


def main():
    manny = unreal.load_asset(MANNY)
    squelette = unreal.load_asset(SQUELETTE)
    source = unreal.DynamicMesh()
    source = maillage(unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        manny, source, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD()))
    dossiers = [d.strip() for d in os.environ.get("PNJ_CIVILS", "civil_1_poseA").split(",") if d.strip()]
    resultats = {}
    for d in dossiers:
        try:
            resultats[d] = traiter(d, manny, squelette, source)["skeletal_mesh"]
        except Exception:
            resultats[d] = "ERREUR"
            unreal.log_error("PNJ POIDS ERREUR " + d + "\n" + traceback.format_exc())
    log("BILAN " + json.dumps(resultats, ensure_ascii=False))


try:
    main()
finally:
    unreal.SystemLibrary.quit_editor()
