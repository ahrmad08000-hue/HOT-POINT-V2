# -*- coding: utf-8 -*-
"""Lance un script Unreal de la fiche TC1 (Tools/voitures_3d/unreal/<nom>.py), sans fenêtre, avec les règles de
Tools/ville_neuve/lancer_unreal.py (refus si un Unreal ou une compilation tourne ; amorce sans espace dans le chemin ; journal copié
dans Saved/Claude/TC1/<nom>.log).

  python -I Tools/voitures_3d/lancer_unreal_tc1.py importer_voitures [--ecran]
"""
import os
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(ICI), "ville_neuve"))
import lancer_unreal as L  # noqa: E402

L.SORTIE = os.path.join(L.RACINE, "Saved", "Claude", "TC1")
_join = os.path.join


def _chemin(*parts):
    # le script demandé est cherché dans Tools/voitures_3d/unreal au lieu de Tools/ville_neuve
    if len(parts) == 4 and parts[1] == "Tools" and parts[2] == "ville_neuve" and parts[3].endswith(".py"):
        return _join(ICI, "unreal", parts[3])
    return _join(*parts)


L.os.path.join = _chemin
if __name__ == "__main__":
    try:
        sys.exit(L.main())
    finally:
        L.os.path.join = _join
