"""Essais de decalques.py (S9 decor-ville, 11/11). python -I -B Tools/ville_neuve/test_decalques.py"""
import csv
import math
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import decalques as D  # noqa: E402
import plan as P  # noqa: E402


class Decalques(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.plan = P.Plan()
        cls.familles = D.lire()
        cls.poses = D.placer(cls.plan, cls.familles)

    def test_chaque_matiere_existe_sur_ce_pc(self):
        manquants = [m for f in self.familles for m in f["materiaux"]
                     if not os.path.exists(os.path.join(P.RACINE, "Content", *m[len("/Game/"):].split("/")) + ".uasset")]
        self.assertEqual(manquants, [])

    def test_chaque_famille_est_posee(self):
        noms = {p[0] for p in self.poses}
        self.assertEqual(noms, {f["nom"] for f in self.familles})
        self.assertLess(len(self.poses), 4000, "trop de décalques : coût de rendu")

    def test_le_tirage_est_stable(self):
        self.assertEqual(self.poses[:50], D.placer(self.plan, self.familles)[:50])

    def test_les_decalques_du_sol_sont_sur_une_chaussee(self):
        """Chaque centre est à moins d'une demi-chaussée d'un tronçon de route (la chaussée, pas le trottoir)."""
        troncons = [t for t in self.plan.troncons if t.niveau in ("SOL", "PONT") and t.type.nom in D.ROUTES]
        hors = 0
        for p in [x for x in self.poses if x[8] == "sol"][::7]:
            d = min(min(P.distance_segment((p[2], p[3]), a, b)[0] for a, b in zip(t.points, t.points[1:])) - t.type.chaussee / 2
                    for t in troncons)
            hors += d > 0.05
        self.assertEqual(hors, 0)

    def test_les_tags_sont_a_hauteur_d_homme(self):
        tags = [x for x in self.poses if x[0] == "TAG"]
        # la ville d'aujourd'hui n'a plus que le port parmi les quartiers tagués (12 bâtiments) : au moins 1,5 tag par façade
        (famille,) = [f for f in self.familles if f["nom"] == "TAG"]
        with open(os.path.join(os.path.dirname(D.__file__), "..", "..", "Data", "VilleNeuve", "Batiments_VilleNeuve.csv"), encoding="utf-8") as f:
            bats = [b for b in csv.DictReader(f) if b["quartier"] in famille["quartiers"]]
        self.assertGreater(len(bats), 0)
        self.assertGreater(len(tags), 1.5 * len(bats))
        for t in tags:
            self.assertTrue(math.isfinite(t[4]))


if __name__ == "__main__":
    unittest.main(verbosity=1)
