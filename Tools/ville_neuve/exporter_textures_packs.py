"""Textures de sol des packs du créateur (13/11, ajout du créateur au §13 de la consigne : « pour les arbres, route, trottoir,
grillage, certains packs que j'avais fournis en disposent, tu peux les prendre de ces packs-là »). Exporte en PNG les textures
couleur (_BC), normales (_N) et rugosité-métal-occlusion (_RMA) des trottoirs, bordures et chaussées de CityStreets, pour la chaîne
des photos de la carte (blender/textures_s9.py les met au format : couleur, normale_dx, rugosite). Rien n'est enregistré dans le
projet ; sortie : Saved/Claude/S9/sources/citystreets/<nom>.png.
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py exporter_textures_packs` (sans fenêtre).
"""
import os

import unreal

SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "S9", "sources", "citystreets")
T = "/Game/CityStreets/Textures"
TEXTURES = [f"{T}/Tileable/Sidewalk/T_Sidewalk0{i}_{c}" for i in (1, 2, 3) for c in ("BC", "N", "RMA")] + \
           [f"{T}/Tileable/Sidewalk/T_SidewalkTrim_{c}" for c in ("BC", "N", "RMA")] + \
           [f"{T}/Tileable/Roads/T_RoadAsphalt0{i}_{c}" for i in (1, 2) for c in ("BC", "N", "RMA")] + \
           [f"{T}/Street/T_Curbs01_{c}" for c in ("BC", "N", "RMA")]


def main():
    os.makedirs(SORTIE, exist_ok=True)
    faits, absents = [], []
    for chemin in TEXTURES:
        tex = unreal.EditorAssetLibrary.load_asset(chemin)
        if not isinstance(tex, unreal.Texture2D):
            absents.append(chemin)
            continue
        tache = unreal.AssetExportTask()
        tache.set_editor_property("object", tex)
        tache.set_editor_property("filename", os.path.join(SORTIE, chemin.rsplit("/", 1)[1] + ".png"))
        tache.set_editor_property("automated", True)
        tache.set_editor_property("prompt", False)
        tache.set_editor_property("replace_identical", True)
        tache.set_editor_property("exporter", unreal.TextureExporterPNG())
        if unreal.Exporter.run_asset_export_task(tache):
            faits.append(f"{chemin.rsplit('/', 1)[1]} {tex.blueprint_get_size_x()}x{tex.blueprint_get_size_y()}")
        else:
            absents.append(chemin + " (export refusé)")
    unreal.log(f"exporter_textures_packs : {len(faits)} textures -> {SORTIE} : {faits} ; absentes : {absents}")


main()
