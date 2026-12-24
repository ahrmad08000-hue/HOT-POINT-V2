# T36 (24/12) : coud les barrettes à la chemise : chaque SM_Barrettes_N (épaule gauche) et son miroir deviennent SKM_Barrettes_N,
# avec les os et les poids de la chemise de police (le tissu et le métal bougent ensemble). Éditeur ouvert (MCP).
import unreal

DST = "/Game/Personnages/Grades/"
CHEMISE = "/Game/Personnages/Pieces/CHEMISE_POLICE_BLEUE/SKM_Police_Shirt_Blue"
A, B = unreal.GeometryScript_AssetUtils, unreal.GeometryScript_BoneWeights
lod = unreal.GeometryScriptMeshReadLOD()
eal = unreal.EditorAssetLibrary


def issue(r):
    """Le résultat (réussi ou non) d'une fonction Geometry Script, où qu'il soit dans ce qu'elle rend"""
    r = r if isinstance(r, tuple) else (r,)
    return [str(x) for x in r if "OUTCOME" in str(type(x)).upper()]


chemise = unreal.load_asset(CHEMISE)
source = unreal.DynamicMesh()
r = A.copy_mesh_from_skeletal_mesh(chemise, source, unreal.GeometryScriptCopyMeshFromAssetOptions(), lod)
unreal.log_warning("T36 COUTURE chemise %s triangles %d" % (issue(r), source.get_triangle_count()))
# sans cette autorisation, le jeu remplace la matière par du gris sur un maillage à os (vu le 24/12)
matiere = unreal.load_asset(DST + "M_Barrettes")
unreal.MaterialEditingLibrary.set_material_usage(matiere, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
unreal.MaterialEditingLibrary.recompile_material(matiere)
eal.save_loaded_asset(matiere, False)
unreal.log_warning("T36 COUTURE matiere autorisee sur un maillage a os : %s" % matiere.get_editor_property("used_with_skeletal_mesh"))
mats = [unreal.load_asset(DST + "MI_Barrettes_Tissu"), unreal.load_asset(DST + "MI_Barrettes_Or")]
for g in range(1, 8):
    gauche, tout = unreal.DynamicMesh(), unreal.DynamicMesh()
    A.copy_mesh_from_static_mesh(unreal.load_asset(DST + "SM_Barrettes_%d" % g), gauche, unreal.GeometryScriptCopyMeshFromAssetOptions(), lod)
    unreal.GeometryScript_MeshEdits.append_mesh(tout, gauche, unreal.Transform())
    # le miroir ; l'échelle négative retourne aussi les faces (fix_orientation_for_negative_scale)
    unreal.GeometryScript_MeshTransforms.transform_mesh(gauche, unreal.Transform(scale=[-1, 1, 1]), True)
    unreal.GeometryScript_MeshEdits.append_mesh(tout, gauche, unreal.Transform())
    B.copy_bones_from_mesh(source, tout)
    B.transfer_bone_weights_from_mesh(source, tout, unreal.GeometryScriptTransferBoneWeightsOptions())
    chemin = DST + "SKM_Barrettes_%d" % g
    if eal.does_asset_exist(chemin):
        eal.delete_asset(chemin)  # la nôtre, refaite à l'identique
    o = unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions()
    o.set_editor_property("use_mesh_bone_proportions", True)  # la pose de référence de la chemise, pas celle du squelette partagé
    o.set_editor_property("materials", {"Tissu": mats[0], "Or": mats[1]})
    r = unreal.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh(tout, chemise.skeleton, chemin, o)
    m = unreal.load_asset(chemin)
    b = m.get_bounds() if m else None
    unreal.log_warning("T36 COUTURE %d %s %s triangles %d centre %s taille %s matieres %s" % (g, issue(r), m, tout.get_triangle_count(), b and b.origin, b and b.box_extent,
                       m and [(str(x.material_slot_name), x.material_interface and x.material_interface.get_name()) for x in m.materials]))
eal.save_directory(DST, False, True)
unreal.log_warning("T36 COUTURE FINI")
