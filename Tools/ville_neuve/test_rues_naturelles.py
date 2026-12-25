"""Essais du traceur de rues naturelles, sur le plan de la ville (fiche TASKS/TM6-rues-naturelles.md).

  python -I -B Tools/ville_neuve/test_rues_naturelles.py
"""
import collections
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import plan as P  # noqa: E402
import rues_naturelles as R  # noqa: E402


class RuesNaturelles(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.plan = P.Plan()
        cls.erreurs, _ = cls.plan.controler()
        cls.lignes = P.lire_csv("RuesTracees.csv", P.DATA)

    def test_le_plan_na_aucune_erreur(self):
        self.assertEqual(self.erreurs, [])

    def test_le_tracage_est_toujours_le_meme(self):
        """Même graine, mêmes rues : le fichier enregistré est bien celui que le traceur refait."""
        refait = {f"{q}_{100 + k}": (sorte, pts) for q, (rues, _) in R.tracer(P.Plan())[0].items() for k, (sorte, pts) in enumerate(rues)}
        self.assertEqual(set(refait), {l["Name"] for l in self.lignes})
        for l in self.lignes:
            sorte, pts = refait[l["Name"]]
            self.assertEqual(sorte, l["type"])
            self.assertEqual("|".join(f"{x:.2f}:{y:.2f}" for x, y in pts), l["points"])

    def test_aucune_impasse(self):
        """Chaque bout de rue tracée touche une autre voie."""
        for l in self.lignes:
            t = self.plan.par_nom.get(l["Name"])
            self.assertIsNotNone(t, l["Name"])
            for bout in (t.points[0], t.points[-1]):
                d = min(P.distance_segment(bout, a, b)[0] for u in self.plan.troncons if u is not t for a, b in zip(u.points, u.points[1:]))
                self.assertLess(d, 1.0, f"{l['Name']} finit à {d:.1f} m d'une voie")

    def test_la_ville_nest_plus_un_damier(self):
        """Même mesure que la planche des quatre plans (rayon de plus de 1 500 m = droit) : 80 % de rues droites avant le 25/12,
        24 % dans le plan D ; moins d'un tiers exigé, et au moins trois largeurs de rue mélangées."""
        droit = total = 0.0
        types = collections.Counter()
        for t in self.plan.troncons:
            types[t.type.nom] += t.longueur
            for i in range(2, len(t.points) - 2):
                d = P.dist(t.points[i], t.points[i + 1])
                total += d
                droit += d * (P.rayon_trois_points(t.points[i - 2], t.points[i], t.points[i + 2]) > 1500)
        self.assertLess(droit / total, 1 / 3)
        self.assertGreaterEqual(sum(1 for m in types.values() if m > 1000), 3, types)


if __name__ == "__main__":
    unittest.main(verbosity=1)
