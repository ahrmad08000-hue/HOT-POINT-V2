"""S11 (11/11), 3e passage du tour d'Unreal : (1) la course de Run Like Hell reciblée (RLH_Anim) avance : mouvement racine activé
(jouée sur place) ; (2) contrôles v2 des 4 témoins Motifect si leur source réimportée a bien un squelette (sinon : écrit au rapport).
  python -I Tools/ville_neuve/lancer_unreal.py ../pnj/recibler_s11_fin
"""
import json
import os

import unreal

import recibler_s11 as R


def main():
    rapport = {}
    copie = unreal.load_asset("/Game/Animations/Reciblees/RunLikeHell/RLH_Anim")
    if isinstance(copie, unreal.AnimSequence):
        copie.set_editor_property("enable_root_motion", True)
        copie.set_editor_property("root_motion_root_lock", unreal.RootMotionRootLock.REF_POSE)
        R.EAL.save_loaded_asset(copie, False)
        rapport["RLH_Anim"] = "mouvement racine activé"
        R.journal("RLH_Anim : mouvement racine activé")
    m_c = R.charger(R.CIBLE_MESH)
    m_mot = R.charger("/Game/Fab_MotifectDailyLife/SKM_Motifect")
    R.PACKS["Motifect"]["dossier"] = "/Game/Fab_MotifectDailyLife/Controle"
    controles = []
    for t in ("check_phone_standing", "wave_hello", "shake_hands", "sweep_floor"):
        src = unreal.load_asset(f"/Game/Fab_MotifectDailyLife/Controle/{t}_Anim")
        sq = src.get_editor_property("skeleton") if isinstance(src, unreal.AnimSequence) else None
        if sq is None:
            controles.append({"animation": t, "vert": False, "raison": "source réimportée sans squelette : contrôle impossible"})
            R.journal(f"Motifect/{t} : source sans squelette, contrôle sauté")
            continue
        controles.append(R.controler("Motifect", t + "_Anim", m_mot, m_c))
    rapport["Motifect"] = controles
    with open(os.path.join(R.SORTIE_S11, "reciblage_fin.json"), "w", encoding="utf-8") as f:
        json.dump(rapport, f, ensure_ascii=False, indent=1)
    R.journal("fin")


main()
