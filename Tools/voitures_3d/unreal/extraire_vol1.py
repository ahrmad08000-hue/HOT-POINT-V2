"""Voitures de Vehicles_Vol1 (pack du créateur, 13/11 ; fiche TC1 E24, S2) : extrait chaque voiture assemblée (Blueprint) en pièces : le nom, le
maillage et la position de chaque composant, et un fichier FBX par maillage (sans Unreal pour les regarder ensuite : Blender). Sans écran :

  python -I Tools/voitures_3d/lancer_unreal_tc1.py extraire_vol1      [TC1_VOL1=police,taxi,...]

Sortie : Saved/Claude/TC1/vol1/<voiture>/composants.json et <maillage>.fbx. Aucune compilation. Ne modifie pas les assets du pack.
"""
import json
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TC1", "vol1")
VOITURES = {
    "police": "/Game/Vehicles_Vol1/Blueprints/BP_MM00617-Police_Car",
    "civile1": "/Game/Vehicles_Vol1/Blueprints/BP_MM00588-Civilian_Car_01",
    "taxi": "/Game/Vehicles_Vol1/Blueprints/BP_MM00588-Civilian_TAXI",
    "civile3": "/Game/Vehicles_Vol1/Blueprints/BP_MM00589-Civilian_Car_03",
    "compacte": "/Game/Vehicles_Vol1/Blueprints/BP_MM00582-Civilian_Car_02",
}
voulues = [x for x in os.environ.get("TC1_VOL1", "").split(",") if x] or list(VOITURES)


def journal(*a):
    unreal.log_warning("TC1 VOL1 : " + " ".join(str(x) for x in a))


def exporter(mesh, chemin):
    t = unreal.AssetExportTask()
    t.object = mesh
    t.filename = chemin
    t.automated = True
    t.replace_identical = True
    t.prompt = False
    return unreal.Exporter.run_asset_export_task(t)


try:
    monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    for nom in voulues:
        chemin_bp = VOITURES[nom]
        classe = unreal.EditorAssetLibrary.load_blueprint_class(chemin_bp)
        if classe is None:
            journal(nom, "blueprint illisible", chemin_bp)
            continue
        acteur = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(classe, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
        dossier = os.path.join(SORTIE, nom)
        os.makedirs(dossier, exist_ok=True)
        composants = []
        meshs = {}
        for c in acteur.get_components_by_class(unreal.StaticMeshComponent):
            m = c.get_editor_property("static_mesh")
            tr = c.get_world_transform()
            rel = c.get_relative_transform() if hasattr(c, "get_relative_transform") else None
            composants.append({
                "composant": c.get_name(),
                "maillage": m.get_path_name() if m else None,
                "nom_maillage": m.get_name() if m else None,
                "position_cm": [tr.translation.x, tr.translation.y, tr.translation.z],
                "rotation_deg": [tr.rotation.rotator().roll, tr.rotation.rotator().pitch, tr.rotation.rotator().yaw],
                "echelle": [tr.scale3d.x, tr.scale3d.y, tr.scale3d.z],
                "parent": c.get_attach_parent().get_name() if c.get_attach_parent() else None,
                "visible": bool(c.is_visible()),
            })
            if m:
                meshs[m.get_name()] = m
        n_fbx = 0
        for nm, m in meshs.items():
            ok = exporter(m, os.path.join(dossier, nm + ".fbx"))
            n_fbx += 1 if ok else 0
            if not ok:
                journal(nom, "export refusé :", nm)
        # les composants skeletal éventuels (roues animées) sont notés aussi
        autres = [c.get_name() + ":" + c.get_class().get_name() for c in acteur.get_components_by_class(unreal.SceneComponent)
                  if not isinstance(c, unreal.StaticMeshComponent)]
        with open(os.path.join(dossier, "composants.json"), "w", encoding="utf-8") as f:
            json.dump({"voiture": nom, "blueprint": chemin_bp, "composants": composants, "autres": autres}, f, ensure_ascii=False, indent=1)
        journal(nom, len(composants), "composants,", n_fbx, "FBX ;", [c["nom_maillage"] for c in composants][:14])
        acteur.destroy_actor()
finally:
    unreal.SystemLibrary.quit_editor()
