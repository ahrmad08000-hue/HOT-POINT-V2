"""Essais du sol de la maquette (fiche TASKS/TM3-ville-neuve.md, TM3d tâche 1), lancés dans Blender sur de petits tableaux d'essai :

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/test_blender.py

Rend le code 1 si un essai échoue.
"""
import math
import os
import random
import shutil
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commun as C  # noqa: E402,F401
import numpy as np  # noqa: E402

import plan as P  # noqa: E402
import sol as S  # noqa: E402
import test_plan as TP  # noqa: E402

CROIX = {"Name": "CROIX", "type": "RUE", "forme": "LIGNE", "points": "-400:-200|400:-200"}
PONT = {"Name": "TRAVERSE", "type": "AVENUE", "forme": "LIGNE", "points": "100:0|100:600|-100:600|-100:0", "coin_m": "40",
        "niveau": "PONT"}
RELIEF = [["COLLINE_ESSAI", "COLLINE", "-200:-200", 150, 12, "", "", "", "", ""],
          ["TALUS_ESSAI", "TALUS", "", 60, 20, "N|E", "", "", "", ""]]


def _hauteurs_de(morceau, matiere):
    """Hauteur verticale de chaque face de cette matière."""
    sortie = []
    for t in morceau.tuiles.values():
        for f, m in zip(t["faces"], t["mats"]):
            if m == matiere:
                zs = [t["liste"][i][2] for i in f]
                sortie.append(max(zs) - min(zs))
    return sortie


class EssaisSol(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dossier = TP.tables(routes=[CROIX, PONT], relief=RELIEF)
        cls.plan = P.Plan(cls.dossier)
        cls.plan.analyser()
        cls.r = S.construire(cls.plan)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.dossier, True)

    def test_les_coins_des_carrefours_sont_arrondis(self):
        self.assertGreaterEqual(self.r["formes"].cat.count("ARRONDI"), 4)

    def test_aucune_fente_dans_le_sol(self):
        self.assertEqual(self.r["bilan"]["fentes"], 0, self.r["bilan"])

    def test_bordure_de_12_cm_entre_chaussee_et_trottoir(self):
        h = _hauteurs_de(self.r["sol"], "VN_Bordure")
        self.assertTrue(h)
        self.assertTrue(any(abs(x - S.H_TROTTOIR) < 0.005 for x in h), sorted(set(round(x, 3) for x in h))[:10])

    def test_mur_de_quai_de_4_m(self):
        h = _hauteurs_de(self.r["sol"], "VN_Pierre_Quai")
        fl = self.plan.fleuve
        self.assertTrue(any(abs(x - (0 - fl.z_quai)) < 0.15 for x in h), sorted(set(round(x, 2) for x in h))[:10])

    def _triangle(self, p):
        xy, tris = self.r["xy"], self.r["tris"]
        for k, (a, b, c) in enumerate(tris):
            if P.dans_polygone(p, [tuple(xy[a]), tuple(xy[b]), tuple(xy[c])]):
                return k
        return None

    def test_sous_le_pont_le_fleuve_continue_et_le_tablier_est_au_dessus(self):
        k = self._triangle((100.0, 300.0))
        self.assertIsNotNone(k)
        self.assertEqual(self.r["sol_g"][k], S.G_FLEUVE)
        self.assertEqual(self.r["tab_g"][k], S.G_RELIEF)
        self.assertGreater(self.r["bilan"]["garde_corps_m"], 50)

    def test_la_hauteur_rapide_est_celle_du_plan(self):
        rng = random.Random(4)
        pts = [(rng.uniform(-1100, 1100), rng.uniform(-1100, 1100)) for _ in range(300)]
        a = np.array(pts)
        z = S.relief_np(self.plan, a[:, 0], a[:, 1])
        for p, zz in zip(pts, z):
            self.assertAlmostEqual(self.plan.relief.hauteur(p), zz, places=6)

    def test_la_chaussee_suit_le_relief_sur_la_colline(self):
        k = self._triangle((-200.0, -150.0))       # chaussée de la rue CROIX ? non : îlot du centre sur la colline
        self.assertIsNotNone(k)
        a, b, c = self.r["tris"][k]
        g = self.r["sol_g"][k]
        z = self.r["H"][g, a]
        self.assertAlmostEqual(z, self.plan.relief.hauteur(tuple(self.r["xy"][a])) + (S.H_TROTTOIR if g == S.G_TROTTOIR else 0),
                               places=6)


if __name__ == "__main__":
    r = unittest.main(argv=["test_blender"], exit=False, verbosity=1).result
    sys.exit(0 if r.wasSuccessful() else 1)
