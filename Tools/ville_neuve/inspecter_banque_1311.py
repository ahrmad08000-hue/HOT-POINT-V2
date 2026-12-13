"""Banque du pack ModularBank (13/11, consigne §13 : « la banque posée à l'air libre, un bâtiment autour ») : boîtes des maillages
du pack (cm) et acteurs de son niveau de démonstration BankBuild (maillage, position, lacet, échelle), pour reprendre sa coque
extérieure sur le lot BANQUE_1. Rien n'est enregistré. Écrit Saved/Claude/S9/banque_1311.json.
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py inspecter_banque_1311` (sans fenêtre).
"""
import json
import os

import unreal

SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "S9", "banque_1311.json")
EAL = unreal.EditorAssetLibrary


def main():
    sortie = {"maillages": {}, "acteurs": []}
    for c in EAL.list_assets("/Game/ModularBank/Models", recursive=False, include_folder=False):
        a = EAL.load_asset(c.split(".")[0])
        if isinstance(a, unreal.StaticMesh):
            b = a.get_bounding_box()
            sortie["maillages"][c.split(".")[0]] = {"min": [round(b.min.x, 1), round(b.min.y, 1), round(b.min.z, 1)],
                                                    "max": [round(b.max.x, 1), round(b.max.y, 1), round(b.max.z, 1)]}
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level("/Game/ModularBank/Level/BankBuild")
    for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        t = a.get_actor_transform()
        r = t.rotation.rotator()
        e = {"classe": a.get_class().get_path_name(), "nom": a.get_actor_label(),
             "position": [round(t.translation.x, 1), round(t.translation.y, 1), round(t.translation.z, 1)],
             "rotation": [round(r.roll, 2), round(r.pitch, 2), round(r.yaw, 2)],
             "echelle": [round(t.scale3d.x, 3), round(t.scale3d.y, 3), round(t.scale3d.z, 3)]}
        if isinstance(a, unreal.StaticMeshActor):
            sm = a.static_mesh_component.static_mesh
            e["maillage"] = sm.get_path_name().split(".")[0] if sm else None
        o, ext = a.get_actor_bounds(False)
        e["boite"] = [round(o.x, 1), round(o.y, 1), round(o.z, 1), round(ext.x, 1), round(ext.y, 1), round(ext.z, 1)]
        sortie["acteurs"].append(e)
    os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
    with open(SORTIE, "w", encoding="utf-8") as f:
        json.dump(sortie, f, ensure_ascii=False, indent=1)
    unreal.log(f"banque_1311 : {len(sortie['maillages'])} maillages, {len(sortie['acteurs'])} acteurs -> {SORTIE}")


main()
