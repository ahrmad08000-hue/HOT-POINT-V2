"""S10 police-swat (13/11, consigne §21) : recible sur Manny les prises à deux de Game Animation Sample pour les policiers à pied :
plaquage en courant (Tackle, 4 directions, attaquant « _A » et victime « _V ») et prise par-derrière jusqu'au sol (Takedowns : debout
et en courant, pour les militaires de 44:00). Même méthode et mêmes contrôles que Tools/pnj/recibler_s11.py (S11, 11/11), repris
tels quels par import ; seuls changent la liste des fichiers, le dossier de sortie et le nom du recibleur (rien de S11 n'est réécrit :
IK_UEFN_S11 et IK_Manny relus, gardés).

  python -I Tools/police/lancer.py recibler_police

Les fichiers sources sont déjà à leur place dans /Game/Characters/UEFN_Mannequin (copiés de Game Animation Sample, hors Git).
Sortie : /Game/Animations/Reciblees/GameAnimationSample_Police (mouvement racine activé : les prises avancent ; le jeu les joue sur
place, la capsule est déplacée par le serveur). Les touchés (MM_HitReact_*) et les morts (MM_Death_*) n'ont pas besoin de reciblage :
ils sont déjà sur le squelette de Manny (/Game/Characters/Mannequins/Anims). Rapport : Saved/Claude/S10/reciblage_police.json.
"""
import json
import os
import sys

import unreal

sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools", "pnj"))
import recibler_s11 as R  # noqa: E402

SORTIE = "/Game/Animations/Reciblees/GameAnimationSample_Police"
RAPPORT = os.path.join(R.PROJET, "Saved", "Claude", "S10", "reciblage_police.json")
CHOISIES = ([f"Interactions/Tackle/M_relaxed_ragdoll_tackle_run_{d}_Lfoot_{r}" for d in "FBLR" for r in "AV"]
            + [f"Interactions/Takedowns/M_relaxed_takedown_{m}_B_{r}_" for m in ("stand", "run") for r in "AV"])
TEMOINS = ["M_relaxed_ragdoll_tackle_run_B_Lfoot_A", "M_relaxed_ragdoll_tackle_run_B_Lfoot_V", "M_relaxed_takedown_stand_B_A_"]


def journal(texte):
    unreal.log_warning(f"S10 RECIBLAGE : {texte}")


def main():
    R.GAS_CHOISIES = tuple(CHOISIES)
    R.QUI_AVANCENT = R.QUI_AVANCENT + ("tackle", "takedown")
    R.PACKS["GameAnimationSample"]["sortie"] = SORTIE
    R.PACKS["GameAnimationSample"]["temoins"] = TEMOINS
    m_c = R.charger(R.CIBLE_MESH)
    rig_c = R.ik_rig("IK_Manny", m_c, garder=True)
    m_s = R.sources_gas()
    rig_s = R.ik_rig("IK_UEFN_S11", m_s, garder=True)
    choisies = R.animations(R.PACKS["GameAnimationSample"]["dossier"], CHOISIES)
    journal(f"{len(choisies)} sources trouvées sur {len(CHOISIES)}")
    rtg = R.recibleur("RTG_GAS_Police_vers_Manny", rig_s, rig_c, m_s, m_c, False)
    noms = R.lot("GameAnimationSample", rtg, m_s, m_c, choisies)
    controles = [R.controler("GameAnimationSample", t, m_s, m_c) for t in TEMOINS]
    rapport = {"sortie": SORTIE, "copies": len(noms), "noms": noms, "controles": controles,
               "verts": sum(1 for c in controles if c["vert"]), "temoins": len(controles)}
    os.makedirs(os.path.dirname(RAPPORT), exist_ok=True)
    with open(RAPPORT, "w", encoding="utf-8") as f:
        json.dump(rapport, f, ensure_ascii=False, indent=1)
    journal(f"fini : {len(noms)} copies, contrôles {rapport['verts']}/{rapport['temoins']} verts ; {RAPPORT}")
    if len(noms) != len(CHOISIES):
        unreal.log_error(f"S10 RECIBLAGE ERREUR : {len(noms)} copies pour {len(CHOISIES)} voulues")


try:
    main()
except Exception:
    import traceback
    unreal.log_error("S10 RECIBLAGE ERREUR : " + traceback.format_exc())
