"""Rares réimportées allégées (fiche TC1 E24d, S2, 13/11) : l'import du 13/11 avait laissé leurs emplacements « Detail » en matière blanche d'import
(roues et intérieurs blancs) : pose M_VoitureDetail (couleurs de sommets) sur ces emplacements, sans réimporter. Sans écran :
  python -I Tools/voitures_3d/lancer_unreal_tc1.py corriger_detail      [TC1_VOITURES=Nom1,Nom2,...]"""
import os

import unreal

EAL = unreal.EditorAssetLibrary
DOSSIER = "/Game/Vehicules/Modeles3D"
try:
    detail = EAL.load_asset("/Game/Vehicules/Materiaux/M_VoitureDetail")
    noms = [x for x in os.environ.get("TC1_VOITURES", "").split(",") if x]
    corriges = 0
    for nom in noms:
        for a in EAL.list_assets(f"{DOSSIER}/{nom}", recursive=True, include_folder=False):
            d = EAL.find_asset_data(a)
            if str(d.asset_class_path.asset_name) != "StaticMesh":
                continue
            sm = EAL.load_asset(a)
            change = False
            for index, e in enumerate(sm.get_editor_property("static_materials")):
                mi = e.get_editor_property("material_interface")
                nm = str(e.get_editor_property("material_slot_name"))
                nom_mi = mi.get_name() if mi else ""
                if nm in ("Detail", "MI_Detail") or nom_mi in ("Detail", "MI_Detail"):
                    sm.set_material(index, detail)
                    change = True
            if change:
                EAL.save_loaded_asset(sm)
                corriges += 1
    unreal.log_warning(f"TC1 DETAIL : {corriges} maillages corrigés")
finally:
    unreal.SystemLibrary.quit_editor()
