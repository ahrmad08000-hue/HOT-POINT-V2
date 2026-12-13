"""Mesure des packs du créateur du 12/11 au soir (SOUS-SESSIONS-ASSETS-1111.md §10) pour la carte (S9) : boîtes englobantes (cm),
triangles, Nanite, collision simple des maillages utiles ; Blueprints (bâtiment de l'armurerie) posés un instant pour mesurer leur
boîte ; acteurs des niveaux de démonstration (maison, armurerie) avec leur maillage et leur position, pour reproduire l'agencement.
Rien n'est enregistré. Écrit Saved/Claude/S9/packs_1211.json.
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py inspecter_packs_1211` (sans fenêtre).
"""
import json
import os

import unreal

SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "S9", "packs_1211.json")
DOSSIERS = ["/Game/HM_Warehouse/Art/ENV/WorldBuilding/Architecture", "/Game/Gun_Shop/Static_meshes/Building"]
MAILLAGES = ["/Game/HQ_ResidentialHouse/Meshes/SM_House_exterior", "/Game/HQ_ResidentialHouse/Meshes/SM_WoodDeck",
             "/Game/HQ_ResidentialHouse/Meshes/SM_Stairs"]
BLUEPRINTS = ["/Game/Gun_Shop/Blueprints/BP_Building"]
NIVEAUX = ["/Game/HQ_ResidentialHouse/Levels/Overview", "/Game/HQ_ResidentialHouse/Levels/Demonstration",
           "/Game/Gun_Shop/Scenes/Gun_shop", "/Game/HM_Warehouse/Maps/L_Warehouse_Gameplay"]
EAL = unreal.EditorAssetLibrary


def mesurer(sm):
    b = sm.get_bounding_box()
    d = {"min": [round(b.min.x, 1), round(b.min.y, 1), round(b.min.z, 1)],
         "max": [round(b.max.x, 1), round(b.max.y, 1), round(b.max.z, 1)]}
    try:
        d["triangles"] = sm.get_num_triangles(0)
    except Exception:
        pass
    try:
        d["nanite"] = bool(sm.get_editor_property("nanite_settings").get_editor_property("enabled"))
    except Exception:
        pass
    try:
        bs = sm.get_editor_property("body_setup")
        if bs:
            ag = bs.get_editor_property("agg_geom")
            d["collision"] = {"boites": len(ag.get_editor_property("box_elems")),
                              "convexes": len(ag.get_editor_property("convex_elems")),
                              "complexe": str(bs.get_editor_property("collision_trace_flag"))}
    except Exception as e:
        d["collision"] = str(e)[:80]
    d["materiaux"] = len(sm.get_editor_property("static_materials"))
    return d


def main():
    sortie = {"maillages": {}, "blueprints": {}, "niveaux": {}}
    chemins = list(MAILLAGES)
    for dossier in DOSSIERS:
        chemins += [a.split(".")[0] for a in EAL.list_assets(dossier, recursive=False, include_folder=False)]
    for c in chemins:
        a = EAL.load_asset(c)
        if isinstance(a, unreal.StaticMesh):
            sortie["maillages"][c] = mesurer(a)
    niveaux = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    acteurs = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for n in NIVEAUX:
        if not EAL.does_asset_exist(n):
            sortie["niveaux"][n] = None
            continue
        niveaux.load_level(n)
        liste = []
        for a in acteurs.get_all_level_actors():
            e = {"classe": a.get_class().get_path_name(), "nom": a.get_actor_label()}
            t = a.get_actor_transform()
            e["position"] = [round(t.translation.x, 1), round(t.translation.y, 1), round(t.translation.z, 1)]
            r = t.rotation.rotator()
            e["rotation"] = [round(r.roll, 2), round(r.pitch, 2), round(r.yaw, 2)]
            e["echelle"] = [round(t.scale3d.x, 3), round(t.scale3d.y, 3), round(t.scale3d.z, 3)]
            if isinstance(a, unreal.StaticMeshActor):
                sm = a.static_mesh_component.static_mesh
                e["maillage"] = sm.get_path_name().split(".")[0] if sm else None
            o, ext = a.get_actor_bounds(False)
            e["boite"] = [round(o.x, 1), round(o.y, 1), round(o.z, 1), round(ext.x, 1), round(ext.y, 1), round(ext.z, 1)]
            liste.append(e)
        sortie["niveaux"][n] = liste
    # Blueprints : posés un instant dans le dernier niveau ouvert (rien n'est enregistré), boîte mesurée, puis retirés
    for c in BLUEPRINTS:
        classe = unreal.EditorAssetLibrary.load_blueprint_class(c)
        if classe is None:
            sortie["blueprints"][c] = None
            continue
        a = acteurs.spawn_actor_from_class(classe, unreal.Vector(0, 0, 100000))
        o, ext = a.get_actor_bounds(False)
        comps = []
        for comp in a.get_components_by_class(unreal.StaticMeshComponent):
            sm = comp.static_mesh
            comps.append({"composant": comp.get_name(), "maillage": sm.get_path_name().split(".")[0] if sm else None})
        sortie["blueprints"][c] = {"boite": [round(o.x, 1), round(o.y, 1), round(o.z - 100000, 1), round(ext.x, 1), round(ext.y, 1),
                                             round(ext.z, 1)], "composants": comps[:200], "nb_composants": len(comps)}
        acteurs.destroy_actor(a)
    os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
    with open(SORTIE, "w", encoding="utf-8") as f:
        json.dump(sortie, f, ensure_ascii=False, indent=1)
    unreal.log(f"packs_1211 : {len(sortie['maillages'])} maillages, {len(sortie['niveaux'])} niveaux -> {SORTIE}")


main()
