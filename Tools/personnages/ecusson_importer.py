"""TP1, écusson de la chemise de police (3/3) : importe nos copies sans nom de société (Tools/personnages/ecusson_effacer.py) et fait
une instance de matière enfant de celle du pack qui les utilise. Python d'Unreal, sans écran ; le pack n'est pas touché.

Lancé par : python -I Tools/personnages/lancer.py ecusson_importer
Fabrique /Game/Personnages/Textures/T_Chemise_Police_Couleur, T_Chemise_Police_Relief (réglages recopiés des textures du pack :
sRGB, compression, groupe) et /Game/Personnages/Materiaux/MI_Chemise_Police_SansMarque (enfant de MI_Police_Shirt_Blue : seules les
deux textures changent, trouvées d'après leur valeur dans la matière du pack, pas d'après un nom deviné). Data/Personnages/Pieces.csv
la donne ensuite à la pièce CHEMISE_POLICE_BLEUE (colonne « matiere »).
"""
import os

import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SOURCE = os.path.join(RACINE, "Saved", "Claude", "TP1", "ecusson", "sortie")
DOSSIER_TEXTURES = "/Game/Personnages/Textures"
DOSSIER_MATIERES = "/Game/Personnages/Materiaux"
PARENT = "/Game/Modular_Police/Materials/Clothes_Modules/Police_Shirt/MI_Police_Shirt_Blue"
INSTANCE = "MI_Chemise_Police_SansMarque"
REMPLACEMENTS = {   # texture du pack → notre copie
    "T_Police_Shirt_Short_Blue_BaseColor": "T_Chemise_Police_Couleur",
    "T_Police_T_Police_Shirt_Short_Normal": "T_Chemise_Police_Relief",
}
REGLAGES = ["srgb", "compression_settings", "lod_group", "mip_gen_settings", "flip_green_channel"]

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary


def journal(texte):
    unreal.log("TP1 ecusson : " + texte)


def importer(nom, modele):
    fichier = os.path.join(SOURCE, nom + ".png")
    if not os.path.exists(fichier):
        raise RuntimeError(f"ERREUR : {fichier} absent (lancer ecusson_effacer.py avant)")
    tache = unreal.AssetImportTask()
    tache.set_editor_property("filename", fichier)
    tache.set_editor_property("destination_path", DOSSIER_TEXTURES)
    tache.set_editor_property("destination_name", nom)
    tache.set_editor_property("replace_existing", True)
    tache.set_editor_property("automated", True)
    tache.set_editor_property("save", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([tache])
    texture = unreal.load_asset(f"{DOSSIER_TEXTURES}/{nom}")
    if not texture:
        raise RuntimeError(f"ERREUR : import refusé pour {fichier}")
    for reglage in REGLAGES:
        try:
            texture.set_editor_property(reglage, modele.get_editor_property(reglage))
        except Exception as e:
            journal(f"{nom} : réglage « {reglage} » non recopié ({e})")
    EAL.save_loaded_asset(texture, only_if_is_dirty=False)
    journal(f"{nom} importée ({texture.blueprint_get_size_x()} × {texture.blueprint_get_size_y()}), réglages de {modele.get_name()}")
    return texture


def main():
    parent = unreal.load_asset(PARENT)
    if not parent:
        raise RuntimeError(f"ERREUR : matière du pack introuvable {PARENT}")
    chemin = f"{DOSSIER_MATIERES}/{INSTANCE}"
    if EAL.does_asset_exist(chemin):
        mi = unreal.load_asset(chemin)
    else:
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(INSTANCE, DOSSIER_MATIERES, unreal.MaterialInstanceConstant,
                                                                     unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    MEL.clear_all_material_instance_parameters(mi)
    faits = 0
    for parametre in MEL.get_texture_parameter_names(parent):
        valeur = MEL.get_material_instance_texture_parameter_value(parent, parametre)
        if valeur and valeur.get_name() in REMPLACEMENTS:
            notre = importer(REMPLACEMENTS[valeur.get_name()], valeur)
            MEL.set_material_instance_texture_parameter_value(mi, parametre, notre)
            relu = MEL.get_material_instance_texture_parameter_value(mi, parametre)
            journal(f"« {parametre} » : {valeur.get_name()} → {relu.get_name() if relu else 'RIEN'}")
            faits += 1 if relu == notre else 0
    if faits != len(REMPLACEMENTS):
        raise RuntimeError(f"ERREUR : {faits} texture(s) remplacée(s) sur {len(REMPLACEMENTS)}")
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi, only_if_is_dirty=False)
    journal(f"{INSTANCE} enregistrée (parent {parent.get_name()})")
    journal("FIN")


main()
