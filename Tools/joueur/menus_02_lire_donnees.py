# Session Joueur (TJ1), pack de menus du createur : lit les VALEURS PAR DEFAUT des objets qui tiennent ses reglages (sauvegarde, instance
# de jeu, bibliotheque) et les entrees de ses enumerations. Rien n'est modifie. Sortie : Saved/Claude/TJ1/menus_donnees.txt
#   .\Tools\joueur\lancer_script.ps1 -Nom menus_02_lire_donnees -Motif "TJ1 MENUS"
import io
import json

import unreal

from editor_toolset.toolsets.object import ObjectTools as OT

R = "/Game/UltimateMenu/"
NL = chr(10)
OBJETS = [R + "Blueprints/Data/SaveGames/SaveGame_UltimateMenuSystem", R + "Blueprints/Framework/UMS_GameInstance", R + "Blueprints/Framework/PC_GameController",
          R + "UserInterface/WB_MenuMaster", R + "UserInterface/Constructors/WB_SingleSettingBar", R + "UserInterface/Constructors/WB_SettingInfo",
          R + "UserInterface/Examples/InGame/WB_PausedGameplaySettings", R + "UserInterface/Examples/InGame/WB_PauseMenu", R + "UserInterface/Examples/InGame/WB_PausedSettingsPanel"]
sortie = []
for chemin in OBJETS:
    bp = unreal.EditorAssetLibrary.load_asset(chemin)
    sortie.append("##### " + chemin.split("/")[-1])
    try:
        cdo = unreal.get_default_object(bp.generated_class())
        noms = list(json.loads(OT.list_properties(cdo)).keys())
        valeurs = json.loads(OT.get_properties(cdo, noms))
        for n in noms:
            sortie.append("  %s = %s" % (n, json.dumps(valeurs.get(n), ensure_ascii=False)[:900]))
    except Exception as e:
        sortie.append("  ILLISIBLE : %s" % str(e)[:300])
registre = unreal.AssetRegistryHelpers.get_asset_registry()
for d in sorted(registre.get_assets_by_path(R + "Blueprints/Data/Enums", recursive=True), key=lambda d: str(d.package_name)):
    e = unreal.EditorAssetLibrary.load_asset(str(d.package_name))
    noms = []
    try:
        i = 0
        while True:
            t = str(unreal.UserDefinedEnum.get_display_name_text_by_index(e, i)) if hasattr(unreal.UserDefinedEnum, "get_display_name_text_by_index") else ""
            if not t:
                break
            noms.append(t)
            i += 1
            if i > 60:
                break
    except Exception as x:
        noms.append("? %s" % str(x)[:80])
    sortie.append("##### ENUM %s : %s" % (str(d.asset_name), " | ".join(noms)))
p = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/menus_donnees.txt"
io.open(p, "w", encoding="utf-8", newline=NL).write(NL.join(sortie) + NL)
unreal.log_warning("TJ1 MENUS : donnees lues, %d lignes : %s" % (len(sortie), p))
