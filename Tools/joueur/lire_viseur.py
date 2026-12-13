# Session Joueur (TJ1) : LIT (sans rien modifier) les matieres du collimateur du pack : ou est dessine le reticule de la vitre.
#   .\Tools\joueur\lancer_script.ps1 -Nom lire_viseur -Motif "TJ1 VISEUR"
import unreal

R = "/Game/RPG_Engine/World/"
MEL = unreal.MaterialEditingLibrary


def log(t):
    unreal.log_warning("TJ1 VISEUR : " + t)


def decrire(chemin):
    m = unreal.EditorAssetLibrary.load_asset(chemin)
    if not m:
        log("introuvable : " + chemin)
        return
    log("=== %s (%s)" % (chemin.split("/")[-1], m.get_class().get_name()))
    base = m
    if isinstance(m, unreal.MaterialInstance):
        parent = m.get_editor_property("parent")
        log("  parent : %s" % (parent.get_path_name() if parent else None))
        for p in m.get_editor_property("scalar_parameter_values"):
            log("  nombre %s = %s" % (p.get_editor_property("parameter_info").get_editor_property("name"), p.get_editor_property("parameter_value")))
        for p in m.get_editor_property("vector_parameter_values"):
            log("  couleur %s = %s" % (p.get_editor_property("parameter_info").get_editor_property("name"), p.get_editor_property("parameter_value")))
        for p in m.get_editor_property("texture_parameter_values"):
            v = p.get_editor_property("parameter_value")
            log("  texture %s = %s" % (p.get_editor_property("parameter_info").get_editor_property("name"), v.get_path_name() if v else None))
        base = m.get_base_material()
    if isinstance(base, unreal.Material):
        log("  matiere de base %s : mode %s, eclairage %s, deux faces %s" % (base.get_name(), base.get_editor_property("blend_mode"), base.get_editor_property("shading_model"), base.get_editor_property("two_sided")))
        log("  parametres nombres : %s" % ", ".join("%s=%s" % (n, MEL.get_material_default_scalar_parameter_value(base, n)) for n in MEL.get_scalar_parameter_names(base)))
        log("  parametres couleurs : %s" % ", ".join("%s=%s" % (n, MEL.get_material_default_vector_parameter_value(base, n)) for n in MEL.get_vector_parameter_names(base)))
        log("  parametres textures : %s" % ", ".join("%s=%s" % (n, (MEL.get_material_default_texture_parameter_value(base, n) or base).get_name()) for n in MEL.get_texture_parameter_names(base)))
        log("  textures utilisees : %s" % ", ".join(t.get_path_name() for t in MEL.get_used_textures(base)))
        log("  nombre de noeuds : %s" % MEL.get_num_material_expressions(base))


for nom in ("Meshes/Modifications/Collimators/SM_Collimator_1", "Meshes/Modifications/Collimators/SM_Collimator_P_1"):
    maille = unreal.EditorAssetLibrary.load_asset(R + nom)
    if not maille:
        ar = unreal.AssetRegistryHelpers.get_asset_registry()
        trouves = [str(a.package_name) for a in ar.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "StaticMesh")) if str(a.asset_name) == nom.split("/")[-1]]
        log("%s : pas a cet endroit ; trouve : %s" % (nom.split("/")[-1], trouves))
        maille = unreal.EditorAssetLibrary.load_asset(trouves[0]) if trouves else None
    if maille:
        log("### %s : %s" % (maille.get_path_name(), " | ".join("%s -> %s" % (s.get_editor_property("material_slot_name"), s.get_editor_property("material_interface").get_path_name() if s.get_editor_property("material_interface") else None) for s in maille.get_editor_property("static_materials"))))
for chemin in ("Meshes/Modifications/Collimators/MI_Collim_1", "Meshes/Modifications/Collimators/MI_Collim_2", "Meshes/Modifications/Collimators/MI_Collim_Glass_1", "Meshes/Modifications/Collimators/M_AimCollimator", "Materials/Modifications/Collimators/MI_Collimator_1", "Materials/Modifications/Collimators/MI_Collimator_1_Alt"):
    decrire(R + chemin)
log("FINI")
