"""Composants du bâtiment de l'armurerie (Gun_Shop, BP_Building) : maillage et position relative de chacun (cm, degrés), pour savoir
où est sa façade (porte, enseigne). Rien n'est enregistré. Écrit Saved/Claude/S9/armurerie_1211.json.
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py inspecter_armurerie_1211` (sans fenêtre).
"""
import json
import os

import unreal

SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "S9", "armurerie_1211.json")


def main():
    acteurs = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    classe = unreal.EditorAssetLibrary.load_blueprint_class("/Game/Gun_Shop/Blueprints/BP_Building")
    a = acteurs.spawn_actor_from_class(classe, unreal.Vector(0, 0, 0))
    comps = []
    for comp in a.get_components_by_class(unreal.StaticMeshComponent):
        sm = comp.static_mesh
        t = comp.get_world_transform()
        bb = sm.get_bounding_box() if sm else None
        c = t.transform_location((bb.min + bb.max) * 0.5) if bb else t.translation
        e = (bb.max - bb.min) * 0.5 if bb else unreal.Vector(0, 0, 0)
        comps.append({"composant": comp.get_name(), "maillage": sm.get_path_name().split(".")[0] if sm else None,
                      "position": [round(t.translation.x, 1), round(t.translation.y, 1), round(t.translation.z, 1)],
                      "lacet": round(t.rotation.rotator().yaw, 1),
                      "centre_boite": [round(c.x, 1), round(c.y, 1), round(c.z, 1)],
                      "demi_boite_locale": [round(e.x, 1), round(e.y, 1), round(e.z, 1)],
                      "collision": str(comp.get_collision_enabled())})
    acteurs.destroy_actor(a)
    os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
    with open(SORTIE, "w", encoding="utf-8") as f:
        json.dump(comps, f, ensure_ascii=False, indent=1)
    unreal.log(f"armurerie_1211 : {len(comps)} composants -> {SORTIE}")


main()
