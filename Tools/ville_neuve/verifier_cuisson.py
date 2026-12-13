"""Vérifie, sans écran, ce que la cuisson prendra pour la casse (coordinatrice, 08/11) : les 40 Cue du type « CasseSon »
(Config/DefaultGame.ini, PrimaryAssetTypesToScan avec SpecificAssets et CookRule=AlwaysCook) et la plaque de verre brisé.
Lancement : python -I Tools/ville_neuve/lancer_unreal.py verifier_cuisson   (journal : Saved/Claude/TM3/verifier_cuisson.log)
UKismetSystemLibrary::GetPrimaryAssetIdList : Engine/Source/Runtime/Engine/Classes/Kismet/KismetSystemLibrary.h l.2228."""
import unreal

registre = unreal.AssetRegistryHelpers.get_asset_registry()
registre.wait_for_completion()

ids = unreal.SystemLibrary.get_primary_asset_id_list(unreal.PrimaryAssetType("CasseSon"))
noms = sorted(str(unreal.SystemLibrary.get_primary_asset_id_from_object(None) if False else i) for i in ids)
unreal.log("TM3 cuisson : CasseSon = %d assets" % len(ids))
for n in noms[:3]:
    unreal.log("TM3 cuisson : exemple %s" % n)

verre = unreal.EditorAssetLibrary.does_asset_exist("/Game/VilleNeuve/Modeles/SM_VN_Mob_Verre_brise")
unreal.log("TM3 cuisson : SM_VN_Mob_Verre_brise present = %s" % verre)

if len(ids) != 40 or not verre:
    unreal.log_error("TM3 ERREUR cuisson : attendu 40 CasseSon et la plaque de verre brisé")
else:
    unreal.log("TM3 cuisson : VERT")
