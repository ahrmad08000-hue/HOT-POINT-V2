"""DA6 (31/12) : les vues de l'entrepôt du port, en jeu (dehors, dedans, mezzanine, quai). Mêmes réglages que photos_jeu.py.

  TM3_VITE=1 python -I -B -X utf8 Tools/ville_neuve/photos_entrepot.py [E0,E1,...]      images : Saved/Claude/TM3/photos_jeu/"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import photos_jeu as P  # noqa: E402

_VUES_VILLE = P.vues


def vues(plan):
    ville = _VUES_VILLE(plan)

    def pt(u, v, h):
        """Repère de l'entrepôt (blender/entrepot.py) : u le long de la façade, v vers la rue ; centre et lacet d'ENTREPOT_2."""
        c, s = math.cos(math.radians(-113.0)), math.sin(math.radians(-113.0))
        x, y = -737.9 + v * c - u * s, 868.2 + v * s + u * c
        return (x, y, plan.relief.hauteur((x, y)) + h)

    return ville + [(nom,) + P.vise(pt(*de), pt(*vers)) for nom, de, vers in (
        ("E0_entrepot_rue", (13.0, 36.0, 6.5), (-0.5, 4.0, 3.8)),
        ("E1_entrepot_portail", (8.6, 15.0, 1.7), (3.0, 0.0, 2.3)),
        ("E2_entrepot_dedans", (12.0, 7.4, 3.3), (-5.0, -2.5, 2.0)),
        ("E3_entrepot_mezzanine", (-12.4, 7.2, 4.95), (5.0, -3.0, 1.8)),
        ("E4_entrepot_arriere", (-21.0, -27.0, 7.5), (-1.0, -5.0, 3.0)),
        ("E5_entrepot_hauteur_oeil", (1.2, 7.2, 1.7), (-9.0, -1.5, 1.8)))]


P.vues = vues
if len(sys.argv) < 2:
    sys.argv.append("E0,E1,E2,E3,E4,E5")
P.main()
