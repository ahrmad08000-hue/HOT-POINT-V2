# Session Joueur (TJ1), reglage n° 20 (15/11, decision du chef) : UNE SEULE VERITE POUR LES CADENCES, notre table Data/Armes.csv.
#   - Le fusil d'assaut du pack tirait a 600 coups par minute (10 par seconde, mesure : 0,100 s entre deux tirs) ; notre table dit 9
#     par seconde (FUSIL_ASSAUT) : sa fiche passe a 540 coups par minute. Le fusil n'est pas encore note par le createur.
#   - Le pistolet du pack (200 coups par minute, note 19,5 sur 20 par le createur) ne change pas : c'est la ligne PISTOLET de la table
#     qui prend sa cadence (3,33 par seconde).
# La cadence est LUE dans la table (colonne cadence_par_s), pas ecrite en dur. Le serveur refuse au-dessus (UHotPointTirPack).
# Sans danger si rejoue. Journal : « TJ1 CADENCES ».
import csv
import io
import json
import os
import shutil

import unreal

from editor_toolset.toolsets.object import ObjectTools as OT

racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
FICHE = "/Game/RPG_Engine/World/Blueprints/Data/Assets/ClarInfo/Weapon/DA_CL_Rifle"
LIGNE = "FUSIL_ASSAUT"


def log(m):
    unreal.log_warning("TJ1 CADENCES : " + m)


vert = True
cadence = None
for ligne in csv.DictReader(io.open(racine + "Data/Armes.csv", encoding="utf-8-sig")):
    if ligne.get("Name") == LIGNE:
        cadence = float(ligne["cadence_par_s"])
a = unreal.EditorAssetLibrary.load_asset(FICHE)
if cadence is None or not a:
    log("ligne %s ou fiche du fusil introuvable" % LIGNE)
    vert = False
else:
    voulu = round(cadence * 60.0)
    avant = json.loads(OT.get_properties(a, ["rate Of Fire"])).get("rate Of Fire")
    if avant is not None and abs(float(avant) - voulu) < 0.5:
        log("fusil du pack : deja a %s coups par minute (%.2f par seconde, table %s)" % (avant, cadence, LIGNE))
    else:
        source = racine + "Content" + FICHE[len("/Game"):] + ".uasset"
        copie = racine + "Saved/Claude/TJ1/avant/DA_CL_Rifle_avant_reglage_20.uasset"
        if os.path.exists(source) and not os.path.exists(copie):
            os.makedirs(os.path.dirname(copie), exist_ok=True)
            shutil.copy2(source, copie)
        if not OT.set_properties(a, json.dumps({"rate Of Fire": voulu})):
            log("cadence non ecrite")
            vert = False
        else:
            relu = json.loads(OT.get_properties(a, ["rate Of Fire"])).get("rate Of Fire")
            if not unreal.EditorAssetLibrary.save_loaded_asset(a, False):
                log("ENREGISTREMENT REFUSE (fichier tenu par un jeu ouvert ?)")
                vert = False
            else:
                log("fusil du pack : %s -> %s coups par minute (%.2f par seconde, table %s), enregistre" % (avant, relu, cadence, LIGNE))
log("FINI " + ("vert" if vert else "ROUGE"))
