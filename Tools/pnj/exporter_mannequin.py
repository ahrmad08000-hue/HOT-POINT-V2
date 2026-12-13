"""PNJ civils (consignes du créateur du 06/11 : les civils marchent, leurs objets sont volables) : exporte le mannequin d'Unreal
(SKM_Manny_Simple, squelette SK_Mannequin) et une marche en FBX, pour poser ce squelette sur les civils faits par TRELLIS.2 dans
Blender (Tools/pnj/habiller.py). Lancé dans l'éditeur sans fenêtre :

  python -I Tools/ville_neuve/lancer_unreal.py ../pnj/exporter_mannequin

Écrit Saved/Claude/PNJ/mannequin/SKM_Manny_Simple.fbx et MF_Unarmed_Walk_Fwd.fbx ; ne modifie aucun fichier du projet.
"""
import os

import unreal

SORTIE = os.path.join(unreal.Paths.project_dir(), "Saved", "Claude", "PNJ", "mannequin")
os.makedirs(SORTIE, exist_ok=True)


def exporter(chemin, nom, exportateur):
    t = unreal.AssetExportTask()
    t.object = unreal.load_asset(chemin)
    if t.object is None:
        unreal.log_error(f"PNJ : {chemin} introuvable")
        return
    t.filename = os.path.join(SORTIE, nom + ".fbx")
    t.automated = True
    t.prompt = False
    t.replace_identical = True
    t.exporter = exportateur
    o = unreal.FbxExportOption()
    o.set_editor_property("collision", False)
    o.set_editor_property("level_of_detail", False)
    t.options = o
    ok = unreal.Exporter.run_asset_export_task(t)
    unreal.log(f"PNJ : export {nom} -> {t.filename} : {ok}")


exporter("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple", "SKM_Manny_Simple", unreal.SkeletalMeshExporterFBX())
exporter("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd", "MF_Unarmed_Walk_Fwd", unreal.AnimSequenceExporterFBX())
unreal.SystemLibrary.quit_editor()
