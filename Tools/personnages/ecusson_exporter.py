"""TP1, écusson de la chemise de police (1/3) : exporte la couleur et le relief de la chemise du pack police en PNG, pour effacer le
nom de société brodé sous « POLICE » (GAME_DESIGN.md l.385-387 : aucune vraie marque). Python d'Unreal, sans écran ; rien n'est
modifié dans le pack.

Lancé par : python -I Tools/personnages/lancer.py ecusson_exporter
Sortie : Saved/Claude/TP1/ecusson/textures/<nom>.png ; la suite : Tools/personnages/ecusson_effacer.py (Blender), puis
Tools/personnages/ecusson_importer.py (Unreal).
"""
import os

import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TP1", "ecusson", "textures")
MATIERE = "/Game/Modular_Police/Materials/Clothes_Modules/Police_Shirt/MI_Police_Shirt_Blue"

MEL = unreal.MaterialEditingLibrary


def journal(texte):
    unreal.log("TP1 ecusson : " + texte)


def main():
    os.makedirs(SORTIE, exist_ok=True)
    mi = unreal.load_asset(MATIERE)
    if not mi:
        raise RuntimeError(f"ERREUR : matière introuvable {MATIERE}")
    for parametre in MEL.get_texture_parameter_names(mi):
        texture = MEL.get_material_instance_texture_parameter_value(mi, parametre)
        if not texture:
            continue
        nom = texture.get_name()
        chemin = os.path.join(SORTIE, nom + ".png")
        tache = unreal.AssetExportTask()
        tache.set_editor_property("object", texture)
        tache.set_editor_property("filename", chemin)
        tache.set_editor_property("exporter", unreal.TextureExporterPNG())
        tache.set_editor_property("automated", True)
        tache.set_editor_property("replace_identical", True)
        tache.set_editor_property("prompt", False)
        ok = unreal.Exporter.run_asset_export_task(tache)
        journal(f"paramètre « {parametre} » = {nom} ({texture.blueprint_get_size_x()} × {texture.blueprint_get_size_y()}, "
                f"sRGB {texture.get_editor_property('srgb')}, compression {texture.get_editor_property('compression_settings')}) "
                f"→ {chemin} : {'fait' if ok and os.path.exists(chemin) else 'ÉCHEC'}")
    journal("FIN")


main()
