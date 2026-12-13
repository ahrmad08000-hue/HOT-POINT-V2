"""Efface un relief de marque (ou retire une tôle en double sous un kit : retirer_doublons.py) sur une voiture fidèle déjà validée, sans refaire la chaîne (fiche TC1, 09/12).

Vigie et Fauve ont été faites avec d'anciens réglages : relancer fidele.py changerait d'autres choses (cas de la Verdict, 08/12).
On relit donc <Nom>.glb, on efface (effacer_relief.py), puis on réécrit <Nom>.glb et <Nom>_UE.glb comme fidele.py
(UE : chaque morceau racine ramené à l'origine), dans un dossier de sortie à part ; le remplacement se fait après la comparaison.

blender -b --factory-startup --python effacer_apres.py -- <dossier fidele de la voiture> <zones.json> <dossier de sortie>
"""
import json
import os
import sys

import bpy

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import effacer_relief  # noqa: E402
import retirer_doublons  # noqa: E402

dossier, zones_f, sortie = sys.argv[sys.argv.index("--") + 1:][:3]
nom = os.path.basename(os.path.normpath(dossier))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=os.path.join(dossier, nom + ".glb"))
objs = [o for o in bpy.data.objects if o.type == "MESH"]
res = [retirer_doublons.retirer(objs, z) if "retirer" in z else effacer_relief.effacer(objs, z)
       for z in json.load(open(zones_f, encoding="utf-8"))]
print("EFFACER", res, flush=True)
os.makedirs(sortie, exist_ok=True)
opts = dict(export_format="GLB", export_apply=True, export_yup=True, export_vertex_color="ACTIVE")
bpy.ops.export_scene.gltf(filepath=os.path.join(sortie, nom + ".glb"), **opts)
for o in bpy.data.objects:
    if o.parent is None:
        o.location = (0.0, 0.0, 0.0)
bpy.ops.export_scene.gltf(filepath=os.path.join(sortie, nom + "_UE.glb"), **opts)
json.dump(res, open(os.path.join(sortie, nom + "_reliefs.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
print("FINI", nom, flush=True)
