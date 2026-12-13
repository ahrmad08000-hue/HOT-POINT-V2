"""Essais des places de voitures rares (S9, 11/11 ; demande de S2 E19) : lus dans les tableaux écrits par la maquette.
python -I -B Tools/ville_neuve/test_rares.py"""
import csv
import math
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import plan as P  # noqa: E402

LONG, LARGE = 4.8, 2.1


def lire(nom):
    with open(os.path.join(P.DATA, nom), newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def coins(x, y, lacet, longueur=LONG, largeur=LARGE):
    a = math.radians(lacet)
    u, v = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
    return [(x + u[0] * sx * longueur / 2 + v[0] * sy * largeur / 2, y + u[1] * sx * longueur / 2 + v[1] * sy * largeur / 2)
            for sx, sy in ((1, 1), (1, -1), (-1, -1), (-1, 1))]


class Rares(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.places = [r for r in lire("Reperes_VilleNeuve.csv") if r["type"] == "PLACE_VOITURE_RARE"]
        cls.xy = [(float(r["x_m"]), float(r["y_m"])) for r in cls.places]

    def test_trente_places_numerotees(self):
        self.assertEqual(len(self.places), 30)
        self.assertEqual({r["Name"] for r in self.places}, {f"PLACE_VOITURE_RARE_{k}" for k in range(1, 31)})

    def test_les_familles_voulues(self):
        notes = [r["notes"] for r in self.places]
        # étape 1 (12/11) : plus de villas ni de village (carte à 2 km²) ; le résidentiel et la cité les remplacent
        for mot, mini in (("concession", 4), ("plaisance", 4), ("zone commerciale", 4), ("tour de bureaux", 3), ("résidentiel", 4),
                          ("cité", 2)):
            self.assertGreaterEqual(sum(mot in n for n in notes), mini, mot)

    def test_ecartees_les_unes_des_autres(self):
        for i, a in enumerate(self.xy):
            for b in self.xy[i + 1:]:
                self.assertGreater(P.dist(a, b), 2.5)

    def test_aucune_voiture_garee_ni_objet_dessus(self):
        garees = [(float(r["x_m"]), float(r["y_m"])) for r in lire("VoituresGarees_VilleNeuve.csv")]
        mobilier = [(float(r["x_m"]), float(r["y_m"])) for r in lire("Mobilier_VilleNeuve.csv") if r["type"] != "HERBE_RUE"]
        for r, p in zip(self.places, self.xy):
            # dans un parking ou le long d'une rue : la place voisine (2,6 m) peut être prise ; dans une allée : rien autour
            self.assertGreater(min(P.dist(p, g) for g in garees), 3.9 if "allée" in r["notes"] else 2.5, p)
            self.assertGreater(min(P.dist(p, m) for m in mobilier), 2.9, p)

    def test_aucune_dans_un_batiment(self):
        bats = lire("Batiments_VilleNeuve.csv")
        for r, p in zip(self.places, self.xy):
            for q in coins(p[0], p[1], float(r["lacet_deg"])) + [p]:
                for b in bats:
                    a = math.radians(float(b["lacet_deg"]))
                    du = (q[0] - float(b["x_m"])) * math.cos(a) + (q[1] - float(b["y_m"])) * math.sin(a)
                    dv = -(q[0] - float(b["x_m"])) * math.sin(a) + (q[1] - float(b["y_m"])) * math.cos(a)
                    # (repère du bâtiment : x vers la rue = profondeur, y le long de la façade = longueur)
                    self.assertFalse(abs(du) < float(b["profondeur_m"]) / 2 and abs(dv) < float(b["longueur_m"]) / 2,
                                     f"{r['Name']} dans {b['Name']}")

    def test_les_allees_sont_hors_de_la_rue(self):
        plan = P.Plan()
        for r, p in zip(self.places, self.xy):
            if "allée" not in r["notes"]:
                continue
            for q in coins(p[0], p[1], float(r["lacet_deg"])):
                for t in plan.troncons:
                    if t.niveau not in ("SOL", "PONT"):
                        continue
                    d = min(P.distance_segment(q, a, b)[0] for a, b in zip(t.points, t.points[1:]))
                    self.assertGreater(d, t.type.chaussee / 2 + t.type.bord, f"{r['Name']} sur {t.nom}")


if __name__ == "__main__":
    unittest.main(verbosity=1)
