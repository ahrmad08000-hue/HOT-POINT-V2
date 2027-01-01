"""DA10 (01/01/2027). Les pièces de voirie dans la ville, par l'éditeur ouvert (MCP), en deux temps :

  1. relevé : Saved/Claude/DA10/voirie/poses.json absent -> écrit sol.json (triangles des sols et des marquages), rien n'est modifié ;
     puis : python -I -B Tools/ville_neuve/calculer_voirie_details.py
  2. pose : poses.json présent -> importe les pièces (blender/voirie_details.py), leurs matières, et les instancie sur un acteur
     « VN_Voirie_Details » : décor seul (aucune collision, aucune ombre, effacé au loin) ; la conduite ne change pas.

  python -I -B Tools/mcp_unreal.py 18765 "D:/Hot Point/HotPoint" Tools/ville_neuve/poser_voirie_details.py
Bilan : Saved/Claude/DA10/voirie/bilan.txt. Refaire la pose : l'acteur est retrouvé et ses instances remplacées."""
import json
import os
import traceback

import unreal as u

R = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
D = R + "Saved/Claude/DA10/voirie/"
MESH, MAT = "/Game/VilleNeuve/Voirie", "/Game/VilleNeuve/Materiaux"
NOM = "VN_Voirie_Details"
EAL, MEL = u.EditorAssetLibrary, u.MaterialEditingLibrary
bilan = []


def vec(v):
    return [round(x, 4) for x in (v.x, v.y, v.z)]


def releve(acteurs):
    sol = {}
    for a in acteurs:
        for c in a.get_components_by_class(u.StaticMeshComponent):
            sm = c.static_mesh
            if not sm or not sm.get_name().startswith(("SM_VN_Sol_", "SM_VN_Marquages_")):
                continue
            t = c.get_world_transform()
            sections = []
            for i in range(sm.get_num_sections(0)):
                v, tri = u.ProceduralMeshLibrary.get_section_from_static_mesh(sm, 0, i)[:2]
                sections.append([c.get_material(i).get_name(), [vec(u.MathLibrary.transform_location(t, p)) for p in v], list(tri)])
            sol[sm.get_name()] = sections
    with open(D + "sol.json", "w") as f:
        json.dump(sol, f)
    bilan.append(f"relevé : {sorted(sol)}")


def instance_matiere(nom, parent, couleurs=None, nombres=None):
    chemin = f"{MAT}/{nom}"
    mi = u.load_asset(chemin) if EAL.does_asset_exist(chemin) else u.AssetToolsHelpers.get_asset_tools().create_asset(
        nom, MAT, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, u.load_asset(parent))
    for k, v in (couleurs or {}).items():
        MEL.set_material_instance_vector_parameter_value(mi, k, u.LinearColor(v[0], v[1], v[2], 1))
    for k, v in (nombres or {}).items():
        MEL.set_material_instance_scalar_parameter_value(mi, k, v)
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi, False)
    return mi


def lin(hexa):
    return tuple(((int(hexa[i:i + 2], 16) / 255 + 0.055) / 1.055) ** 2.4 for i in (0, 2, 4))


def importer(nom):
    tache = u.AssetImportTask()
    for k, v in (("filename", D + "fbx/" + nom + ".fbx"), ("destination_path", MESH), ("destination_name", nom),
                 ("replace_existing", True), ("automated", True), ("save", False)):
        tache.set_editor_property(k, v)
    o = u.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.set_editor_property("import_as_skeletal", False)
    d = o.static_mesh_import_data
    d.set_editor_property("combine_meshes", True)
    d.set_editor_property("auto_generate_collision", False)
    d.set_editor_property("generate_lightmap_u_vs", False)
    tache.set_editor_property("options", o)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([tache])
    sm = u.load_asset(f"{MESH}/{nom}")
    assert sm, nom
    return sm


def pose():
    poses = json.load(open(D + "poses.json"))
    sds = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    lib = u.SubobjectDataBlueprintFunctionLibrary
    style = "/Game/HotPoint/Style/"
    rouge = instance_matiere("MI_VN_Voirie_BordureRouge", style + "MI_HP_Sol_Bordure",
                             {"Couleur": lin("8E362C"), "Couleur2": lin("A0453A"), "CouleurJoints": (0.7, 0.7, 0.7)})
    picots = instance_matiere("MI_VN_Voirie_Picots", style + "MI_HP_Sol_Bordure",
                              {"Couleur": lin("CFCBBF"), "Couleur2": lin("DCD8CC"), "CouleurJoints": (1, 1, 1)}, {"Joints": 0.0})
    creux = instance_matiere("MI_VN_Voirie_Creux", f"{MAT}/MI_VN_Fonte", {"Couleur": (0.004, 0.004, 0.005)})
    fonte = u.load_asset(f"{MAT}/MI_VN_Fonte")
    peinture = u.load_asset(f"{MAT}/MI_VN_Peinture")
    # nom : (maillage, matières, début et fin d'effacement en cm)
    familles = {
        "BordurePeinte": (importer("SM_VN_Voirie_BordurePeinte"), [rouge], 12000),
        "Podotactile": (importer("SM_VN_Voirie_Podotactile"), [picots], 5000),
        "Arret": (importer("SM_VN_Voirie_Arret"), [peinture], 15000),
        "Grille": (importer("SM_VN_Voirie_Grille"), [fonte, creux], 6000),
        "Plaque": (u.load_asset("/Game/VilleNeuve/Maillages/Modeles/SM_VN_Detail_Plaque"), None, 10000),
    }
    if not familles["Plaque"][0]:
        chemins = [p for p in EAL.list_assets("/Game/VilleNeuve", True, False) if p.split(".")[-1] == "SM_VN_Detail_Plaque"]
        familles["Plaque"] = (u.load_asset(chemins[0]), None, 10000)
    for nom, (sm, mats, _) in familles.items():
        if mats:
            for i, m in enumerate(mats):
                sm.set_material(i, m)
            EAL.save_loaded_asset(sm, False)
        bilan.append(f"{sm.get_name()} {sm.get_num_triangles(0)} triangles, matières {[str(s.material_slot_name) for s in sm.static_materials]}")

    acteurs = u.get_editor_subsystem(u.EditorActorSubsystem)
    a = next((x for x in acteurs.get_all_level_actors() if x.get_actor_label() == NOM), None)
    if not a:
        a = acteurs.spawn_actor_from_class(u.Actor, u.Vector(0, 0, 0))
        a.set_actor_label(NOM)
    a.modify()
    for nom, (sm, mats, loin) in familles.items():
        tag = "DA10_" + nom
        cs = [c for c in a.get_components_by_class(u.InstancedStaticMeshComponent) if tag in map(str, c.get_editor_property("component_tags"))]
        if cs:
            c = cs[0]
        else:
            racine = sds.k2_gather_subobject_data_for_instance(a)[0]
            h, raison = sds.add_new_subobject(u.AddNewSubobjectParams(
                parent_handle=racine, new_class=u.HierarchicalInstancedStaticMeshComponent, blueprint_context=None))
            assert lib.is_handle_valid(h), raison
            c = lib.get_object(lib.get_data(h))
            c.set_editor_property("component_tags", [tag])
        c.modify()
        c.set_editor_property("mobility", u.ComponentMobility.STATIC)
        c.set_static_mesh(sm)
        if mats:
            for i, m in enumerate(mats):
                c.set_material(i, m)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_editor_property("can_ever_affect_navigation", False)
        c.set_editor_property("cast_shadow", False)
        c.set_editor_property("instance_start_cull_distance", int(loin * 0.8))
        c.set_editor_property("instance_end_cull_distance", loin)
        c.clear_instances()
        c.add_instances([u.Transform(u.Vector(*t[:3]), u.Rotator(roll=0, pitch=0, yaw=t[3]), u.Vector(*t[4:]))
                         for t in poses[nom]], False, True)
        bilan.append(f"{nom} : {c.get_instance_count()} instances")
    sauve = u.EditorLoadingAndSavingUtils
    paquets = [p for p in list(sauve.get_dirty_map_packages()) + list(sauve.get_dirty_content_packages())]
    bilan.append(f"paquets à enregistrer : {[p.get_name() for p in paquets]}")
    paquet = a.get_outermost()
    bilan.append(f"acteur {paquet.get_name()} enregistré {sauve.save_packages([paquet], True)}")


try:
    os.makedirs(D, exist_ok=True)
    u.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")
    if not u.get_editor_subsystem(u.LevelEditorSubsystem).load_level("/Game/VilleNeuve/L_VilleNeuve"):
        raise RuntimeError("Chargement de Ville Neuve impossible")
    if os.path.exists(D + "poses.json"):
        pose()
    else:
        releve(u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors())
except Exception:
    bilan.append("ERR " + traceback.format_exc())
open(D + "bilan.txt", "w", encoding="utf-8").write("\n".join(bilan + ["FIN"]))
