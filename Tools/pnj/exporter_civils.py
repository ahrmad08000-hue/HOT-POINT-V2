"""PNJ civils : exporte en FBX les civils habillés du squelette du mannequin (Tools/pnj/poids_unreal.py), pour le contrôle chiffré
des poids dans Blender (Tools/pnj/etirement.py). Éditeur sans fenêtre :

  PNJ_CIVILS=civil_1_poseA,civil_04_homme_affaires python -I Tools/ville_neuve/lancer_unreal.py ../pnj/exporter_civils

Écrit Saved/Claude/PNJ/civils/<dossier>/unreal/SKM_Civil_NN.fbx ; ne modifie aucun fichier du projet.
"""
import os
import re

import unreal

CIVILS = os.path.join(unreal.Paths.project_dir(), "Saved", "Claude", "PNJ", "civils")

try:
    for dossier in [d.strip() for d in os.environ.get("PNJ_CIVILS", "civil_1_poseA").split(",") if d.strip()]:
        nom = "Civil_%02d" % int(re.search(r"civil_(\d+)", dossier).group(1))
        t = unreal.AssetExportTask()
        t.object = unreal.load_asset(f"/Game/PNJ/Civils/{nom}/SKM_{nom}")
        if t.object is None:
            unreal.log_error(f"PNJ EXPORT : {nom} introuvable")
            continue
        os.makedirs(os.path.join(CIVILS, dossier, "unreal"), exist_ok=True)
        t.filename = os.path.join(CIVILS, dossier, "unreal", f"SKM_{nom}.fbx")
        t.automated = True
        t.prompt = False
        t.replace_identical = True
        t.exporter = unreal.SkeletalMeshExporterFBX()
        o = unreal.FbxExportOption()
        o.set_editor_property("collision", False)
        o.set_editor_property("level_of_detail", False)
        o.set_editor_property("bake_material_inputs", unreal.FbxMaterialBakeMode.DISABLED)   # la cuisson demande un rendu
        t.options = o
        unreal.log_warning(f"PNJ EXPORT : {nom} -> {t.filename} : {unreal.Exporter.run_asset_export_task(t)}")
    # animations du contrôle (la marche est déjà exportée par exporter_mannequin.py)
    for chemin in ("Jog/MF_Unarmed_Jog_Fwd", "Jump/MM_Jump", "MM_Idle"):
        nom = chemin.rsplit("/", 1)[-1]
        fichier = os.path.join(os.path.dirname(CIVILS), "mannequin", nom + ".fbx")
        if os.path.exists(fichier):
            continue
        t = unreal.AssetExportTask()
        t.object = unreal.load_asset(f"/Game/Characters/Mannequins/Anims/Unarmed/{chemin}")
        t.filename = fichier
        t.automated = True
        t.prompt = False
        t.replace_identical = True
        t.exporter = unreal.AnimSequenceExporterFBX()
        t.options = unreal.FbxExportOption()
        unreal.log_warning(f"PNJ EXPORT : {nom} -> {fichier} : {unreal.Exporter.run_asset_export_task(t)}")
finally:
    unreal.SystemLibrary.quit_editor()
