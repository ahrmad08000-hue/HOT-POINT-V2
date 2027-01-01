"""Contrôle les 40 sons de casse et la plaque de verre avant cuisson.
Lancement : python -I Tools/ville_neuve/lancer_unreal.py verifier_cuisson
"""
from pathlib import Path
import unreal

registre = unreal.AssetRegistryHelpers.get_asset_registry()
registre.wait_for_completion()

config = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_config_dir())) / "DefaultEditor.ini"
sections = {}
section = ""
for ligne in config.read_text(encoding="utf-8-sig").splitlines():
    ligne = ligne.strip()
    if ligne.startswith("["):
        section = ligne
    elif ligne.startswith("+"):
        sections.setdefault(section, []).append(ligne)
actif = "+Section=SonsCasse" in sections.get("[AlwaysCookMaps]", [])
noms = {ligne[5:] for ligne in sections.get("[SonsCasse]", []) if ligne.startswith("+Map=")}
absents = [n for n in sorted(noms) if not unreal.EditorAssetLibrary.does_asset_exist(n)]
unreal.log(f"TM3 cuisson : {len(noms)} sons, section active = {actif}, absents = {absents}")

verre = unreal.EditorAssetLibrary.does_asset_exist("/Game/VilleNeuve/Modeles/SM_VN_Mob_Verre_brise")
unreal.log("TM3 cuisson : SM_VN_Mob_Verre_brise present = %s" % verre)

if not actif or len(noms) != 40 or absents or not verre:
    unreal.log_error("TM3 ERREUR cuisson : attendu 40 sons de casse et la plaque de verre brisé")
else:
    unreal.log("TM3 cuisson : VERT")
