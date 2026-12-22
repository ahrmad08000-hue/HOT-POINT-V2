"""TM7. Comparaison en partie de la rue commerçante et des boutiques."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import photos_jeu as pj


def vues(plan):
    def cadre(nom, x, y, z, angle, distance, biais, centre=1.2):
        c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
        return (nom,) + pj.vise((x + c*biais - s*distance, y + s*biais + c*distance, z+1.93),
                                (x + c*centre, y + s*centre, z+2.10))

    return [
        cadre("80_arcades", -141.394, -474.636, .744, -107.4, 5.4, 4.8, 3.1),
        cadre("81_centre", -116.901, -511.889, 1.764, 72.7, 3.6, -1.2),
        cadre("82_promenade", -292.744, 22.9, .744, 90, 4.0, 7.3, .2),
        cadre("83_quais", -36.785, -199.726, .744, 9.7, 4.7, -3.2),
        cadre("84_colline", -50.737, -412.745, 2.304, -127, 3.9, 2.1),
        cadre("85_passage", -72.033, -462.026, 3.714, 62.9, 3.4, -2.2),
        cadre("86_pivoine", -292.711, 38.258, .747, 90, 2.85, .3, 1.26),
        cadre("87_argile", -292.711, 22.901, .747, 90, 2.95, 2.9, 1.24),
        cadre("88_cafe", -292.711, 32.115, .747, 90, 3.2, 1.95, 1.26),
    ]


if __name__ == "__main__":
    pj.vues = vues
    sys.exit(pj.main())
