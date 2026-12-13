"""Essais du décor autour de la carte (fiche TASKS/TM3-ville-neuve.md, TM3g lot B) :

  blender.exe -b --factory-startup --python-exit-code 1 --python Tools/ville_neuve/blender/test_decor.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commun as C  # noqa: E402,F401
import numpy as np  # noqa: E402

import decor as D  # noqa: E402
import plan as P  # noqa: E402


class EssaisDecor(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.plan = P.Plan()
        cls.rel = D.Relief(cls.plan)

    def test_pas_de_marche_au_bord_de_la_carte(self):
        """Juste dehors (1 m), le décor est à moins de 30 cm du sol de la carte sur son bord : ni mur ni fossé."""
        tx = np.linspace(P.X_MIN, P.X_MAX, 401)
        ty = np.linspace(P.Y_MIN, P.Y_MAX, 401)
        for bord, dehors in (((np.full_like(ty, P.X_MAX), ty), (np.full_like(ty, P.X_MAX + 1), ty)),
                             ((np.full_like(ty, P.X_MIN), ty), (np.full_like(ty, P.X_MIN - 1), ty)),
                             ((tx, np.full_like(tx, P.Y_MAX)), (tx, np.full_like(tx, P.Y_MAX + 1))),
                             ((tx, np.full_like(tx, P.Y_MIN)), (tx, np.full_like(tx, P.Y_MIN - 1)))):
            z0 = self.rel.hauteur(*bord)[0]
            z1 = self.rel.hauteur(*dehors)[0]
            self.assertLess(float(np.abs(z1 - z0).max()), 0.3)

    def test_la_mer_au_sud_les_montagnes_au_nord(self):
        z_sud = self.rel.hauteur(np.array([-6000.0]), np.array([0.0]))[0][0]
        z_nord = self.rel.hauteur(np.array([6000.0]), np.array([0.0]))[0][0]
        self.assertLess(z_sud, self.rel.z_eau - 5)
        self.assertGreater(z_nord, 150)

    def test_fermeture_eclair_couvre_l_anneau(self):
        """Entre deux rectangles, les triangles couvrent exactement l'aire entre eux (ni trou ni chevauchement)."""
        a, ta = D.contour(0.0, 20.0, (-100.0, 100.0, -60.0, 140.0))
        b, tb = D.contour(30.0, 30.0, (-100.0, 100.0, -60.0, 140.0))
        xy = np.vstack([a, b])
        tris = np.array(D.fermeture(np.arange(len(a)), ta, np.arange(len(a), len(a) + len(b)), tb))
        self.assertEqual(len(tris), len(a) + len(b))
        p0, p1, p2 = xy[tris[:, 0]], xy[tris[:, 1]], xy[tris[:, 2]]
        aire = np.abs((p1[:, 0] - p0[:, 0]) * (p2[:, 1] - p0[:, 1]) - (p1[:, 1] - p0[:, 1]) * (p2[:, 0] - p0[:, 0])) / 2
        self.assertAlmostEqual(float(aire.sum()), 260.0 * 260.0 - 200.0 * 200.0, places=3)

    def test_premier_anneau_suit_le_bord(self):
        o, pas = D.anneaux()[0]
        self.assertEqual((o, pas), (0.0, D.PAS_BORD_M))
        c, _ = D.contour(o, pas)
        sur_bord = np.isclose(c[:, 0], P.X_MIN) | np.isclose(c[:, 0], P.X_MAX) | np.isclose(c[:, 1], P.Y_MIN) | \
            np.isclose(c[:, 1], P.Y_MAX)
        self.assertTrue(sur_bord.all())


if __name__ == "__main__":
    r = unittest.main(argv=["test_decor"], exit=False, verbosity=1).result
    sys.exit(0 if r.wasSuccessful() else 1)
