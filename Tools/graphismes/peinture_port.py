"""TG4. Rebrancher les deux cartes de rugosité monochromes du port après import FBX.
Les deux surfaces sont peintes. Le masque de rugosité ne mesure pas la teneur en métal.
Exécuter dans l'éditeur sur Entry, les deux matières et leurs deux textures verrouillées."""
import unreal as u

M, E, P = u.MaterialEditingLibrary, u.EditorAssetLibrary, u.MaterialProperty
for nom in ("PK16_Shipping_Container_20ft", "PK01_Tee_Bollard_30t"):
    dossier = "/Game/Fab_VilleNeuve/Modeles/SM_" + nom + "/"
    chemin = dossier + "M_" + nom
    carte = dossier + "T_" + nom + "_Roughness"
    m, t = E.load_asset(chemin), E.load_asset(carte)
    metal = M.get_material_property_input_node(m, P.MP_METALLIC)
    rug = M.get_material_property_input_node(m, P.MP_ROUGHNESS)
    if rug and isinstance(metal, u.MaterialExpressionConstant):
        assert rug.get_editor_property("texture") == t and not t.get_editor_property("srgb")
        continue
    assert not rug and isinstance(metal, u.MaterialExpressionTextureSample), nom
    assert metal.get_editor_property("texture") == t
    autres = set(E.find_package_referencers_for_asset(carte)) - {chemin}
    assert not autres, autres
    t.set_editor_property("srgb", False)
    metal.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    peinture = M.create_material_expression(m, u.MaterialExpressionConstant, -280, 130)
    peinture.set_editor_property("r", 0.0)
    assert M.connect_material_property(metal, "R", P.MP_ROUGHNESS)
    assert M.connect_material_property(peinture, "", P.MP_METALLIC)
    erreurs = M.recompile_material(m)
    if erreurs:
        raise RuntimeError((nom, list(erreurs)))
    assert E.save_loaded_asset(t, False) and E.save_loaded_asset(m, False)
    u.log_warning("TG4 port " + nom)
