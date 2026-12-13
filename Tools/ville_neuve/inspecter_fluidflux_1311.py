"""FluidFlux (13/11, consigne §13 : l'eau de la mer, du port et de la plage) : composants et propriétés modifiables des Blueprints
d'océan et de côte du pack, posés un instant dans un monde vide (rien n'est enregistré). Écrit Saved/Claude/S9/fluidflux_1311.json.
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py inspecter_fluidflux_1311` (sans fenêtre).
"""
import json
import os

import unreal

SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "S9", "fluidflux_1311.json")
BPS = ["/Game/FluidFlux/Surface/Templates/Ocean/BP_FluxSurface_Ocean", "/Game/FluidFlux/Surface/Templates/Coastline/BP_FluxSurface_Coastline",
       "/Game/FluidFlux/Coastline/Blueprints/BP_FluxCoastlineDomain", "/Game/FluidFlux/Waves/Blueprints/BP_FluxOceanWave"]


def proprietes(obj):
    sortie = {}
    for nom in dir(obj):
        if nom.startswith("_"):
            continue
        try:
            v = obj.get_editor_property(nom)
        except Exception:
            continue
        if isinstance(v, (bool, int, float, str)):
            sortie[nom] = v
        elif isinstance(v, (unreal.Vector, unreal.Vector2D, unreal.IntPoint, unreal.LinearColor)):
            sortie[nom] = str(v)
        elif isinstance(v, unreal.Object):
            sortie[nom] = v.get_path_name()
    return sortie


def main():
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).new_level("/Temp/FluidFluxEssai")
    acteurs = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    sortie = {}
    for c in BPS:
        classe = unreal.EditorAssetLibrary.load_blueprint_class(c)
        if classe is None:
            sortie[c] = None
            continue
        a = acteurs.spawn_actor_from_class(classe, unreal.Vector(0, 0, 0))
        o, ext = a.get_actor_bounds(False)
        comps = [{"nom": k.get_name(), "classe": k.get_class().get_name()} for k in a.get_components_by_class(unreal.ActorComponent)]
        sortie[c] = {"boite": [round(o.x), round(o.y), round(o.z), round(ext.x), round(ext.y), round(ext.z)], "composants": comps,
                     "proprietes": proprietes(a)}
        acteurs.destroy_actor(a)
    os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
    with open(SORTIE, "w", encoding="utf-8") as f:
        json.dump(sortie, f, ensure_ascii=False, indent=1)
    unreal.log(f"fluidflux_1311 -> {SORTIE}")


main()
