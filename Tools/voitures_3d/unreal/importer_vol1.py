# -*- coding: utf-8 -*-
"""Voitures de Vehicles_Vol1 (fiche TC1 E24, S2, 13/11) : importe les voitures assemblées par Tools/voitures_3d/blender/assembler_vol1.py
(Saved/Claude/TC1/legers/<Nom>/<Nom>_UE.glb), donne à leurs emplacements les matières d'usine du pack, et construit l'ensemble visuel
(DA_<Nom>) comme importer_voitures.py. Lancé par : python -I Tools/voitures_3d/lancer_unreal_tc1.py importer_vol1  [TC1_VOITURES=Nom1,Nom2]
(avec TC1_PROPRES=legers, TC1_SANS_EFFACER=1). Un seul Unreal à la fois : l'import verrouille les fichiers.
"""
import os

import unreal

os.environ["TC1_SANS_MAIN"] = "1"
_RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
_src = os.path.join(_RACINE, "Tools", "voitures_3d", "unreal", "importer_voitures.py")
exec(compile(open(_src, encoding="utf-8").read(), _src, "exec"), globals())

voulues = [x for x in os.environ.get("TC1_VOITURES", "").split(",") if x]
EAL.make_directory(MATIERES)
# les matières communes existent déjà : on les charge sans les réécrire (un jeu ouvert qui les a chargées verrouille leurs fichiers)
def _charger(n):
    return EAL.load_asset(f"{MATIERES}/{n}")


_peinture = _charger("M_PeintureVoiture")
_feu = _charger("M_FeuPolice")
DETAIL = _charger("M_VoitureDetail")
FEU_ROUGE = _charger("MI_FeuPolice_Rouge")
# la peinture des civiles : une instance de la matière de carrosserie du pack, avec sa couleur (« Base Color Multiplier », masque de couleur du pack)
CIVILES = {"Embrun_Pavois": (0.85, 0.04, 0.04), "Violane_Randonnee": (0.05, 0.35, 0.9), "Volute_Sautille": (0.1, 0.65, 0.15)}   # le taxi garde son jaune d'usine


# textures de corps retouchées (plaques fictives, sans « 911 EMERGENCY » ; Tools/voitures_3d/blender/plaques_texture.py)
TEXTURES = {"Embrun_Pavois": "T_MM00588_Presentation_Open_BaseColor", "Embrun_Fiacre": "T_MM00588_Presentation_Open_BaseColor",
            "Kestrane_Sentinelle": "T_MM00617_Body_BaseColor"}


def importer_texture(nom, fichier):
    chemin = os.path.join(_RACINE, "Saved", "Claude", "TC1", "vol1", "textures_fictives", fichier + ".png")
    dest = f"{DOSSIER}/{nom}/Textures"
    EAL.make_directory(dest)
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = chemin, dest, f"T_{nom}_Corps"
    t.replace_existing, t.automated, t.save = True, True, True
    OUTILS.import_asset_tasks([t])
    return EAL.load_asset(f"{dest}/T_{nom}_Corps")


def peindre_civile(nom):
    couleur = CIVILES.get(nom)
    fichier = TEXTURES.get(nom)
    if not couleur and not fichier:
        return
    tex = importer_texture(nom, fichier) if fichier else None
    dest = f"{DOSSIER}/{nom}"
    nom_mic = f"MI_{nom}_Peinture"
    mic = None
    for a in EAL.list_assets(dest, recursive=True, include_folder=False):
        d = EAL.find_asset_data(a)
        if str(d.asset_class_path.asset_name) != "StaticMesh":
            continue
        sm = EAL.load_asset(a)
        change = False
        for index, e in enumerate(sm.get_editor_property("static_materials")):
            mi = e.get_editor_property("material_interface")
            if mi and mi.get_name().endswith(("_Body", "-Body")):
                if mic is None:
                    mic = OUTILS.create_asset(nom_mic, dest, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())                         if not EAL.does_asset_exist(f"{dest}/{nom_mic}") else EAL.load_asset(f"{dest}/{nom_mic}")
                    mic.set_editor_property("parent", mi)
                    if couleur:
                        MEL.set_material_instance_vector_parameter_value(mic, "Base Color Multiplier", unreal.LinearColor(*couleur, 1.0))
                    if tex:
                        MEL.set_material_instance_texture_parameter_value(mic, "Base Color Texture", tex)
                    EAL.save_loaded_asset(mic)
                sm.set_material(index, mic)
                change = True
        if change:
            EAL.save_loaded_asset(sm)
    note(nom, "peinture", couleur, "MIC", bool(mic))


_bons = 0
for _nom in voulues:
    try:
        _bons += 1 if construire(_nom, _peinture, _feu) else 0
        peindre_civile(_nom)
    except Exception as ex:
        note(_nom, "ERREUR", repr(ex))
note(f"FIN {_bons} voitures complètes (Vol1)")
with open(os.path.join(PROPRES, "importer_vol1.txt"), "w", encoding="utf-8") as _f:
    _f.write("\n".join(JOURNAL))
