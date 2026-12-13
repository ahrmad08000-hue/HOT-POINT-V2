# S12 ambiances : importe dans Unreal les sons préparés (Saved/Claude/S12/prets, par preparer_sons.py et synthese.py).
# Lancé dans l'éditeur sans écran par lancer_import.py (python -I Tools/ambiances/lancer_import.py).
# Rangement : /Game/Sons/Ambiances/<dossier>/<nom> (dossier de Data/Ambiances_Sons.csv) ; hors Git comme les packs (un .gitignore
# dans Content/Sons/Ambiances, seul fichier enregistré).
# Réglages de chaque son (USoundWave, Engine/Classes/Sound/SoundWave.h ; SoundWaveLoadingBehavior.h l.23-35) :
#   - boucles (« _Lit_ ») : bLooping ; chargées à la demande (LoadOnDemand : flux, le gros fichier reste sur le disque) ; elles
#     continuent en silence quand elles sont virtualisées (PlayWhenSilent : la reprise ne recommence pas au début) ;
#   - sons isolés : premier morceau gardé en mémoire (RetainOnLoad : départ sans attente, le tonnerre suit l'éclair) ;
#   - qualité de compression 50 (au lieu de 40 : fonds larges et aigus, la mer).
import csv
import os

import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
PRETS = os.path.join(RACINE, "Saved", "Claude", "S12", "prets")
MESURES = os.path.join(RACINE, "Data", "Ambiances_Sons.csv")
DESTINATION = "/Game/Sons/Ambiances"


def main():
    with open(MESURES, encoding="utf-8") as f:
        lignes = list(csv.DictReader(f))
    taches = []
    for l in lignes:
        source = os.path.join(PRETS, l["dossier"], l["Name"] + ".wav")
        if not os.path.exists(source):
            unreal.log_error(f"S12 ERREUR : son préparé absent : {source}")
            continue
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", source)
        t.set_editor_property("destination_path", f"{DESTINATION}/{l['dossier']}")
        t.set_editor_property("destination_name", l["Name"])
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", False)
        taches.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(taches)
    faits = 0
    for l in lignes:
        chemin = f"{DESTINATION}/{l['dossier']}/{l['Name']}"
        son = unreal.EditorAssetLibrary.load_asset(chemin)
        if not son:
            unreal.log_error(f"S12 ERREUR : import manqué : {chemin}")
            continue
        boucle = "_Lit_" in l["Name"]
        son.set_editor_property("looping", boucle)
        son.set_editor_property("compression_quality", 50)
        son.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.LOAD_ON_DEMAND if boucle
                                else unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD)
        son.set_editor_property("virtualization_mode", unreal.VirtualizationMode.PLAY_WHEN_SILENT if boucle
                                else unreal.VirtualizationMode.RESTART)
        unreal.EditorAssetLibrary.save_loaded_asset(son, only_if_is_dirty=False)
        faits += 1
    unreal.log(f"S12 import : {faits} sons sur {len(lignes)} dans {DESTINATION}")


main()
