"""TM6. Mêmes vues en jeu pour l'avant/après, plus les ruelles et le trottoir."""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import photos_jeu as pj

vues_tm3 = pj.vues


def vues(plan):
    def sol(x, y, z):
        return x, y, plan.relief.hauteur((x, y)) + z

    return [
        ("64_boulevard",) + pj.vise(sol(-675, 132, 2.4), sol(-677, 180, 4.0)),
        ("60_ruelle",) + pj.vise(sol(-75.25, -461, 1.8), sol(-68, -445, 2.1)),
        ("61_trottoir",) + pj.vise(sol(-294, 336, 1.85), sol(-295.6, 362, 1.3)),
        ("62_quai",) + pj.vise(sol(-40, -179, 1.95), sol(-61, -176, 0.55)),
        ("63_vieille_ville",) + pj.vise(sol(-49, -415.9, 2.1), sol(-37, -401, 3.8)),
    ] + vues_tm3(plan)


if __name__ == "__main__":
    pj.vues = vues
    sys.exit(pj.main())
