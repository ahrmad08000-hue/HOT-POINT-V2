"""Essais des bruits : blender.exe -b --factory-startup --python-exit-code 1 --python Tools/ville_neuve/blender/test_bruit.py
(le Python de Blender a numpy ; celui du système non)."""
import os
import sys
import unittest

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bruit as B  # noqa: E402


class Essais(unittest.TestCase):
    def test_perlin_borne_et_continu(self):
        p = B.Perlin(3)
        x = np.linspace(0, 40, 4001)
        v = p(x, x * 0.37)
        self.assertLess(np.abs(v).max(), 1.05)
        self.assertLess(np.abs(np.diff(v)).max(), 0.05)     # pas de saut entre deux points voisins (pas 0,01)

    def test_perlin_nul_aux_noeuds(self):
        p = B.Perlin(5)
        self.assertAlmostEqual(float(p(3.0, 7.0)), 0.0, places=9)

    def test_crete_entre_0_et_1(self):
        v = B.Perlin(1).crete(np.random.default_rng(0).random(5000) * 30, np.random.default_rng(1).random(5000) * 30)
        self.assertGreaterEqual(v.min(), 0.0)
        self.assertLessEqual(v.max(), 1.0)
        self.assertGreater(v.std(), 0.03)

    def test_tuile_sans_couture(self):
        t = B.tuile(256, 7, cellules=4)
        self.assertEqual(t.shape, (256, 256))
        # le bord droit continue le bord gauche (la colonne 0 suit la colonne 255 comme deux colonnes voisines)
        saut_bord = np.abs(t[:, 0] - t[:, -1]).mean()
        saut_dedans = np.abs(np.diff(t, axis=1)).mean()
        self.assertLess(saut_bord, 3 * saut_dedans)
        saut_bord_v = np.abs(t[0, :] - t[-1, :]).mean()
        self.assertLess(saut_bord_v, 3 * np.abs(np.diff(t, axis=0)).mean())

    def test_lisse(self):
        self.assertEqual(float(B.lisse(0, 10, -1)), 0.0)
        self.assertEqual(float(B.lisse(0, 10, 11)), 1.0)
        self.assertAlmostEqual(float(B.lisse(0, 10, 5)), 0.5)
        self.assertAlmostEqual(float(B.lisse(10, 0, 0)), 1.0)


if __name__ == "__main__":
    r = unittest.main(argv=["test_bruit"], exit=False, verbosity=1).result
    sys.exit(0 if r.wasSuccessful() else 1)
