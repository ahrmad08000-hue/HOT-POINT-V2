"""Lot 1 DA4. Après blender/da4.py, lancer_unreal.py poser_da4 --rendu.
Verrouiller VN_Alignements_Palmiers et, en reprise, les ressources DA4 avant écriture.
Ne sauvegarde que les paquets ciblés, sans toucher à la navigation ni à la carte globale.
"""
import json
from pathlib import Path
import sys
import unreal as u

racine = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
ici = racine / "Tools/ville_neuve"
sys.path.insert(0, str(ici))
sys.dont_write_bytecode = True
source = ici / "construire.py"
C = {"__name__": "construction_da4", "__file__": str(source)}
exec(compile(source.read_text(encoding="utf-8").split("\ntry:\n    main()")[0], str(source), "exec"), C)
dossier = racine / "Saved/Claude/DA4"
M = u.MaterialEditingLibrary
E = u.EditorAssetLibrary
acteurs = u.get_editor_subsystem(u.EditorActorSubsystem)


def variante(nom, parent, nombres):
    mi = C["charger_ou_creer"]("MI_DA4_"+nom, C["MATIERES"], u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    modele = u.load_asset("/Game/"+parent)
    assert modele and mi
    M.set_material_instance_parent(mi, modele)
    for cle, valeur in nombres.items():
        assert M.set_material_instance_scalar_parameter_value(mi, cle, valeur), cle
    M.update_material_instance(mi)
    assert E.save_loaded_asset(mi, False)
    return mi


def ecorce_douce():
    """Même écorce peinte que TG2. Réduire le contraste des sillons du seul arbre au premier plan."""
    m = C["charger_ou_creer"]("M_DA4_Ecorce", C["MATIERES"], u.Material, u.MaterialFactoryNew())
    M.delete_all_material_expressions(m)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    modele = u.load_asset("/Game/VilleNeuve/Nature/MI_NAT_Ecorce_Brune")
    tex = M.get_material_instance_texture_parameter_value(modele, "Ecorce")
    assert tex
    noeud, relier = C["_expr"], C["_lier"]
    t = noeud(m, u.MaterialExpressionTextureSample, -950, -250, texture=tex)
    uni = noeud(m, u.MaterialExpressionConstant3Vector, -950, 95, constant=u.LinearColor(.23, .14, .087, 1))
    doux = noeud(m, u.MaterialExpressionLinearInterpolate, -610, -100, const_alpha=.34)
    relier(uni, "", doux, "A")
    relier(t, "RGB", doux, "B")
    v = noeud(m, u.MaterialExpressionVertexColor, -1050, 270)
    def produit(a, b, x, y):
        p = noeud(m, u.MaterialExpressionMultiply, x, y)
        relier(a, "", p, "A")
        relier(b, "", p, "B")
        return p
    couleur = produit(produit(v, v, -820, 290), noeud(m, u.MaterialExpressionConstant, -820, 480, r=1.5), -560, 260)
    assert M.connect_material_property(produit(doux, couleur, -300, -80), "", u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(noeud(m, u.MaterialExpressionConstant, -270, 200, r=.9), "", u.MaterialProperty.MP_ROUGHNESS)
    M.recompile_material(m)
    assert E.save_loaded_asset(m, False)
    return m


def palmier(a, feuilles):
    """Séparer la seule instance témoin en gardant son transform et sa collision."""
    composants = a.get_components_by_class(u.InstancedStaticMeshComponent)
    avant = sum(c.get_instance_count() for c in composants)
    candidats = []
    for c in composants:
        if c.static_mesh and c.static_mesh.get_name() == "SM_NAT_Palmier_B":
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True)
                if abs(t.translation.x+14543.9) < 1 and abs(t.translation.y-1093) < 1:
                    candidats.append((c, i, t))
    (origine, indice, pose), = candidats
    a.modify()
    origine.modify()
    cible = origine
    if "DA4_Cafe" not in map(str, origine.get_editor_property("component_tags")):
        sds, lib = u.get_engine_subsystem(u.SubobjectDataSubsystem), u.SubobjectDataBlueprintFunctionLibrary
        parent = sds.k2_gather_subobject_data_for_instance(a)[0]
        h, raison = sds.add_new_subobject(u.AddNewSubobjectParams(
            parent_handle=parent, new_class=u.HierarchicalInstancedStaticMeshComponent, blueprint_context=None))
        assert lib.is_handle_valid(h), raison
        cible = lib.get_object(lib.get_data(h))
        cible.set_editor_property("component_tags", ["DA4_Cafe"])
        cible.set_static_mesh(origine.static_mesh)
        cible.set_collision_profile_name(origine.get_collision_profile_name())
        cible.set_collision_enabled(origine.get_collision_enabled())
        for cle in ("cast_shadow", "instance_end_cull_distance"):
            cible.set_editor_property(cle, origine.get_editor_property(cle))
        cible.add_instances([pose], True, True)
        assert origine.remove_instance(indice)
    assert cible.get_instance_count() == 1
    assert sum(c.get_instance_count() for c in a.get_components_by_class(u.InstancedStaticMeshComponent)) == avant
    ecorce = ecorce_douce()
    assert ecorce
    cible.set_material(0, ecorce)
    cible.set_material(1, feuilles)
    u.log_warning(f"DA4 palmiers {avant} avant et après, collision {cible.get_collision_enabled()}")


def main():
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(C["CARTE"])
    existants = {a.get_actor_label(): a for a in acteurs.get_all_level_actors()}
    arbre = existants["VN_Alignements_Palmiers"]
    assert arbre.get_package().get_name().endswith("QYMW19ZBIUN7X81SNELEM7")
    paquets = []
    feuilles = variante("Palmes", "VilleNeuve/Nature/M_NAT_Feuilles", {"Sobriete": .48, "Reflet": .12, "Vent": 1.3})
    mats = {"DA4_Caniveau": variante("Caniveau", "HotPoint/Style/MI_HP_Sol_Rustine",
                                     {"Flaques": 1., "Rugosite": .53, "Relief": .42}),
            "DA4_Reprise": variante("Reprise", "HotPoint/Style/MI_HP_Sol_Rustine", {"Flaques": .32, "Rugosite": .78})}
    for nom in ("VN_DA4_Porches", "VN_DA4_Rue"):      # VN_DA4_Cafe : remplacé par la grande boulangerie (DA5)
        sm = C["importer_fbx"](str(dossier/(nom+".fbx")), C["MAILLAGES"])
        for slot in sm.get_editor_property("static_materials"):
            cle = str(slot.get_editor_property("material_slot_name")).split(".")[0]
            if cle not in mats:
                mats[cle] = u.load_asset(C["MATIERES"]+"/MI_"+cle)
        manque = C["habiller"](sm, mats, False)
        assert not manque, manque
        assert E.save_loaded_asset(sm, False)
        a = existants.get(nom) or C["poser"](sm, nom, False)
        a.modify()
        c = a.static_mesh_component
        c.modify()
        c.set_static_mesh(sm)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_editor_property("cast_shadow", nom == "VN_DA4_Porches")
        paquets.append(a.get_package())
    for cle, (x, y, z, intensite, rayon) in json.loads((dossier/"lampes.json").read_text()).items():
        nom = "VN_DA4_Lampe_"+cle.replace("-", "S")
        pos = u.Vector(100*x, 100*y, 100*z)
        a = existants.get(nom) or C["finir"](acteurs.spawn_actor_from_class(u.PointLight, pos), nom)
        a.modify()
        cl = a.get_component_by_class(u.PointLightComponent)
        cl.modify()
        cl.set_mobility(u.ComponentMobility.MOVABLE)
        a.set_actor_location(pos, False, True)
        cl.set_editor_property("intensity_units", u.LightUnits.CANDELAS)
        cl.set_editor_property("intensity", intensite)
        cl.set_editor_property("attenuation_radius", rayon)
        cl.set_editor_property("source_radius", 38.)
        cl.set_editor_property("light_color", u.Color(r=255, g=225, b=184, a=255))
        cl.set_editor_property("cast_shadows", False)
        paquets.append(a.get_package())
    palmier(arbre, feuilles)
    paquets.append(arbre.get_package())
    for p in paquets:
        assert p.get_name().startswith("/Game/__ExternalActors__/VilleNeuve/L_VilleNeuve/"), p.get_name()
        u.log_warning("DA4 acteur "+p.get_name())
    assert u.EditorLoadingAndSavingUtils.save_packages(paquets, False)
    u.log_warning("DA4 POSE OK")


main()
