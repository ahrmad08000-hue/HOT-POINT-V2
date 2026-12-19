"""T10 (19/12), étape C : feuillage vert et lumineux (arbres, buissons, herbes des packs posés dans la ville). À exécuter dans l'éditeur (MCP).

Constat : 1 656 arbres portaient la texture « feuilles mortes » de leur pack avec une teinte brune ; les hêtres et chênes étaient sombres.
On ne change que les réglages des instances de la copie de travail (Content/) ; maillages, textures et originaux intacts. Rejouable.
"""
import unreal
M = unreal.MaterialEditingLibrary
E = unreal.EditorAssetLibrary
T, V, S = "textures", "couleurs", "nombres"
REGLAGES = {
    "/Game/City/Materials/Instances/Foliage/MI_MT00515-Tree_Leaves": {
        T: {"Basecolor": "/Game/City/Textures/Foliage/MT00515-Tree_Leaves/T_MT00515_Basecolor"},
        V: {"Color_Tint": (0.62, 0.73, 0.34), "SubsurfaceColor": (0.30, 0.42, 0.08)}, S: {"Sub_Amount": 0.45, "Roughness_Amount": 0.55}},
    "/Game/City/Materials/Instances/Foliage/MI_MM00305-Shrub_Flowers": {V: {"Color_Tint": (0.85, 0.80, 0.78)}},
    "/Game/CityStreets/Materials/Foliage/Trees/BeechTree/SmallTree/MI_BeachTree_Leaves_Tree2_NoWind": {
        V: {"Color": (0.85, 1.00, 0.46), "SSS Color": (0.50, 0.62, 0.16)}, S: {"Color Brightness": 1.6, "Color Variation": 0.35}},
    "/Game/CityStreets/Materials/Foliage/Bushes/Shrub/MI_Shrub01": {
        V: {"Color": (0.80, 1.10, 0.45), "SSS Color": (0.50, 0.72, 0.15)}, S: {"Color Brightness": 2.0, "Desaturation": 0.0, "Color Variation": 0.4}},
    "/Game/CityStreets/Materials/Foliage/Grass/MI_GrassStreet": {
        V: {"Color": (0.80, 1.05, 0.42), "SSS Color": (0.40, 0.60, 0.12)}, S: {"Desaturation": 0.0}},
    "/Game/CityStreets/Materials/Foliage/Grass/MI_Grass02b": {
        V: {"Color": (0.80, 1.05, 0.42), "SSS Color": (0.40, 0.60, 0.12)}, S: {"Desaturation": 0.0, "Color Brightness": 0.9}},
    "/Game/DZ_Assets/DZ_Trees/Material_Instances/Cork_Oak/MI_Cork_Oak_Leaves_1": {
        V: {"Base Color Tint": (0.85, 1.10, 0.50), "Color Tint SSS": (0.75, 1.00, 0.25)}, S: {"Dead Leaves Color Amount": 0.0}},
}
ratees = []
for chemin, r in REGLAGES.items():
    mi = unreal.load_asset(chemin)
    if not mi:
        ratees.append(chemin)
        continue
    for n, c in r.get(T, {}).items():
        M.set_material_instance_texture_parameter_value(mi, n, unreal.load_asset(c))
    for n, c in r.get(V, {}).items():
        M.set_material_instance_vector_parameter_value(mi, n, unreal.LinearColor(*c, 1.0))
        v = M.get_material_instance_vector_parameter_value(mi, n)
        if abs(v.r - c[0]) > 0.01:
            ratees.append(f"{chemin} {n}")
    for n, x in r.get(S, {}).items():
        M.set_material_instance_scalar_parameter_value(mi, n, x)
        if abs(M.get_material_instance_scalar_parameter_value(mi, n) - x) > 0.01:
            ratees.append(f"{chemin} {n}")
    M.update_material_instance(mi)
    if not E.save_loaded_asset(mi, False):
        ratees.append(chemin + " (non enregistrée)")
open(unreal.Paths.project_saved_dir() + "Claude/T10/feuillage_bilan.txt", "w", encoding="utf-8").write(f"{len(REGLAGES)} matières, ratées : {ratees}")
