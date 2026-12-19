"""T10 (19/12), étape A : rend aux matières les autorisations « instances » et « Nanite » que le jeu réclame dans son journal.

À exécuter DANS l'éditeur ouvert (MCP, execute_python) :
    exec(open(r"D:/Hot Point/HotPoint/Tools/graphismes/reparer_matieres.py", encoding="utf-8").read())
Liste : Saved/Claude/T10/usages.json (tirée du journal du jeu : « missing usage flag », « Please fix material usage flag »).
Une instance hérite de sa matière mère : c'est la mère qui est corrigée. Les packs sont les copies de travail du projet.
"""
import json
import os
import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
USAGES = {"InstancedStaticMeshes": unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, "Nanite": unreal.MaterialUsage.MATUSAGE_NANITE}
liste = json.load(open(os.path.join(RACINE, "Saved", "Claude", "T10", "usages.json")))
meres, absentes, instances = {}, [], []
for chemin, noms in liste.items():
    m = unreal.load_asset(chemin)
    if m is None:
        absentes.append(chemin)
        continue
    if isinstance(m, unreal.MaterialInstance):
        instances.append(m)
    meres.setdefault(m.get_base_material().get_path_name(), set()).update(noms)
faites, refusees = [], []
for chemin, noms in meres.items():
    m = unreal.load_asset(chemin)
    change = False
    for n in noms:
        if not unreal.MaterialEditingLibrary.has_material_usage(m, USAGES[n]):
            ok = unreal.MaterialEditingLibrary.set_material_usage(m, USAGES[n])
            change = True
    if chemin.startswith("/Game/"):
        (faites if unreal.EditorAssetLibrary.save_loaded_asset(m, False) else refusees).append(chemin)
    else:
        refusees.append(chemin + " (hors projet)")
for i in instances:
    unreal.EditorAssetLibrary.save_loaded_asset(i, False)
bilan = {"meres": len(meres), "enregistrees": faites, "refusees": refusees, "absentes": absentes, "instances": len(instances)}
json.dump(bilan, open(os.path.join(RACINE, "Saved", "Claude", "T10", "reparation.json"), "w"), indent=1)
unreal.log(f"T10 matières : {len(faites)} mères enregistrées, {len(refusees)} refusées, {len(absentes)} absentes, {len(instances)} instances")

# Les voitures importées par glTF ont pour mère la matière du MOTEUR (M_GLTF), qu'on ne touche pas : copie du projet, autorisée, et
# instances rebranchées dessus (mêmes noms de réglages, donc mêmes couleurs).
COPIE = "/Game/Vehicules/Materiaux/M_GLTF_HotPoint"
enfants = [i for i in instances if "/InterchangeAssets/" in i.get_base_material().get_path_name()]
if enfants:
    directs = sorted({str(i.get_editor_property("parent").get_path_name()) for i in enfants})
    unreal.log("T10 M_GLTF : " + str(len(enfants)) + " instances, mères directes " + str(directs))
    if unreal.EditorAssetLibrary.does_asset_exist(COPIE):
        copie = unreal.load_asset(COPIE)
    else:
        copie = unreal.EditorAssetLibrary.duplicate_asset(enfants[0].get_base_material().get_path_name(), COPIE)
    for u in USAGES.values():
        if not unreal.MaterialEditingLibrary.has_material_usage(copie, u):
            unreal.MaterialEditingLibrary.set_material_usage(copie, u)
    unreal.EditorAssetLibrary.save_loaded_asset(copie, False)
    rebranchees = []
    for i in enfants:
        if str(i.get_editor_property("parent").get_path_name()).startswith("/InterchangeAssets/"):
            unreal.MaterialEditingLibrary.set_material_instance_parent(i, copie)
            unreal.MaterialEditingLibrary.update_material_instance(i)
            rebranchees.append((i.get_path_name(), unreal.EditorAssetLibrary.save_loaded_asset(i, False)))
    bilan["gltf"] = {"directs": directs, "rebranchees": rebranchees}
    json.dump(bilan, open(os.path.join(RACINE, "Saved", "Claude", "T10", "reparation.json"), "w"), indent=1)
