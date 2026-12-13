"""S11 (11/11) : correctif du reciblage (2e passage du tour d'Unreal) :
  - Run Like Hell : le FBX porte maillage et animation ensemble ; l'import les fait ensemble (animation « RLH_Anim », clés animées),
    enregistrés dans /Game/Fab_RunLikeHell/Source, puis reciblés sur Manny (/Game/Animations/Reciblees/RunLikeHell/RLH_Anim) ;
  - Motifect : l'import nomme chaque animation « <nom>_Anim » et ne l'enregistrait pas : 4 témoins réimportés et enregistrés dans
    /Game/Fab_MotifectDailyLife/Controle pour les contrôles v2 (les 33 copies reciblées du 1er passage sont, elles, enregistrées).
  python -I Tools/ville_neuve/lancer_unreal.py ../pnj/recibler_s11_rlh
"""
import json
import os

import unreal

import recibler_s11 as R

TEMOINS_MOTIFECT = ["check_phone_standing", "wave_hello", "shake_hands", "sweep_floor"]


def importer_ensemble(fbx, dossier, nom, squelette):
    t = unreal.AssetImportTask()
    t.filename = fbx
    t.destination_path = dossier
    t.destination_name = nom
    t.replace_existing = True
    t.automated = True
    t.save = False
    ui = R.ui_fbx(squelette, True)
    ui.set_editor_property("import_animations", True)
    ui.get_editor_property("anim_sequence_import_data").set_editor_property(
        "animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_ANIMATED_KEY)
    t.options = ui
    t.factory = unreal.FbxFactory()
    R.OUTILS.import_asset_tasks([t])
    R.EAL.save_directory(dossier, only_if_is_dirty=False, recursive=True)
    return [str(p) for p in t.imported_object_paths]


def main():
    m_c = R.charger(R.CIBLE_MESH)
    rig_c = R.ik_rig("IK_Manny", m_c, garder=True)

    # ---- Run Like Hell ----
    dossier = "/Game/Fab_RunLikeHell/Source"
    importer_ensemble(os.path.join(R.SOURCES_FAB, "run_like_hell", "run_like_hell_v1.fbx"), dossier, "RLH", None)
    choisies = R.animations(dossier)
    R.journal(f"RunLikeHell : {[str(d.asset_name) for d in choisies]} dans {dossier}")
    m_s = R.charger(f"{dossier}/RLH")
    rig_s = R.ik_rig("IK_RunLikeHell", m_s, R.RLH_RACINE, R.RLH_CHAINES)
    R.PACKS["RunLikeHell"]["dossier"] = dossier
    R.PACKS["RunLikeHell"]["temoins"] = [str(d.asset_name) for d in choisies]
    R.faire("RunLikeHell", m_s, rig_s, True, choisies, m_c, rig_c)

    # ---- témoins Motifect ----
    m_mot = R.charger("/Game/Fab_MotifectDailyLife/SKM_Motifect")
    squelette = m_mot.get_editor_property("skeleton")
    controle = "/Game/Fab_MotifectDailyLife/Controle"
    ouvert = os.path.join(R.SORTIE_S11, "sources", "motifect", "Animations")
    for t in TEMOINS_MOTIFECT:
        importer_ensemble(os.path.join(ouvert, t + ".fbx"), controle, t, squelette)
    R.PACKS["Motifect"]["dossier"] = controle
    ctrl = [R.controler("Motifect", t + "_Anim", m_mot, m_c) for t in TEMOINS_MOTIFECT]
    R.RAPPORT_DONNEES["packs"]["Motifect"] = {"controles": ctrl, "verts": sum(1 for c in ctrl if c["vert"]), "temoins": len(ctrl)}
    with open(os.path.join(R.SORTIE_S11, "reciblage_correctif.json"), "w", encoding="utf-8") as f:
        json.dump(R.RAPPORT_DONNEES, f, ensure_ascii=False, indent=1)
    R.journal("correctif fini")


main()
