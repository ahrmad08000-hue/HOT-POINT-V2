"""Essais des rues tracées par programme (fiche TM3, TM3c tâche 1), en Python pur.

  python -I -B Tools/ville_neuve/test_rues.py
"""
import math
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python -I n'ajoute pas le dossier du script
sys.dont_write_bytecode = True
import rues  # noqa: E402

AVENUE = 28.0


def carre(c):
    return [(0.0, 0.0), (c, 0.0), (c, c), (0.0, c)]


def bords(poly, sauf=()):
    """Une route sur chaque côté du polygone (sauf les côtés dont l'indice est dans `sauf`)."""
    return [([a, b], AVENUE) for i, (a, b) in enumerate(zip(poly, poly[1:] + poly[:1])) if i not in sauf]


def distance_segment(p, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    l2 = dx * dx + dy * dy
    t = 0.0 if l2 == 0 else max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2))
    return math.hypot(p[0] - a[0] - dx * t, p[1] - a[1] - dy * t)


def distance_lignes(p, lignes):
    return min(distance_segment(p, a, b) for pts in lignes for a, b in zip(pts, pts[1:]))


def quartier(poly, motif, pas=120.0, angle=0.0, ecart=0.0, centre=None):
    return {"poly": poly, "motif": motif, "pas_m": pas, "angle_deg": angle, "ecart_deg": ecart, "centre": centre}


class EssaisCouper(unittest.TestCase):
    def test_une_ligne_qui_traverse_un_polygone_en_U_donne_deux_morceaux(self):
        u = [(0, 0), (300, 0), (300, 300), (200, 300), (200, 100), (100, 100), (100, 300), (0, 300)]
        morceaux = rues.couper([(-50, 200), (350, 200)], u)
        self.assertEqual(len(morceaux), 2)
        for m in morceaux:
            self.assertAlmostEqual(abs(m[-1][0] - m[0][0]), 100, delta=0.01)

    def test_une_ligne_entierement_dehors_ne_donne_rien(self):
        self.assertEqual(rues.couper([(-50, -50), (-10, 500)], carre(400)), [])


class EssaisProlonger(unittest.TestCase):
    def test_un_bout_a_20_m_d_une_route_va_jusqu_a_elle(self):
        m = rues.prolonger([(100, 0), (20, 0)], [[(0, 100), (0, -100)], [(130, 100), (130, -100)]])
        self.assertIsNotNone(m)
        self.assertAlmostEqual(m[-1][0], 0.0, delta=0.5)
        self.assertAlmostEqual(m[0][0], 130.0, delta=0.5)

    def test_une_route_a_80_m_est_trop_loin(self):
        self.assertIsNone(rues.prolonger([(200, 0), (80, 0)], [[(0, 100), (0, -100)], [(230, 100), (230, -100)]]))

    def test_un_bout_qui_depasse_une_route_sans_rien_devant_est_recoupe_sur_elle(self):
        m = rues.prolonger([(100, 0), (-15, 0)], [[(0, 100), (0, -100)], [(150, 100), (150, -100)]])
        self.assertIsNotNone(m)
        self.assertAlmostEqual(m[-1][0], 0.0, delta=0.5)
        self.assertAlmostEqual(m[0][0], 150.0, delta=0.5)


class EssaisRues(unittest.TestCase):
    def test_grille_de_120_m_dans_un_carre_de_400_m_borde_de_routes_donne_6_rues_toutes_raccordees(self):
        poly = carre(400)
        cibles = bords(poly)
        tracees = rues.rues(quartier(poly, "GRILLE"), cibles, graine=1)
        self.assertEqual(len(tracees), 6)
        lignes = [c[0] for c in cibles]
        for r in tracees:
            self.assertFalse(r["boucle"])
            self.assertEqual(r["type"], "RUE")
            for bout in (r["points"][0], r["points"][-1]):
                self.assertLess(distance_lignes(bout, lignes), 0.5)

    def test_meme_graine_meme_trace_autre_graine_autre_trace(self):
        poly = carre(500)
        q = quartier(poly, "ANCIEN", pas=60, angle=28, ecart=6)
        a = rues.rues(q, bords(poly), graine=11)
        b = rues.rues(q, bords(poly), graine=11)
        c = rues.rues(q, bords(poly), graine=12)
        self.assertEqual([r["points"] for r in a], [r["points"] for r in b])
        self.assertNotEqual([r["points"] for r in a], [r["points"] for r in c])
        self.assertIn("RUELLE", {r["type"] for r in a})

    def test_un_cote_sans_route_fait_retirer_les_rues_qui_y_vont(self):
        poly = carre(400)
        cibles = bords(poly, sauf=(1,))      # pas de route sur le côté x = 400
        tracees = rues.rues(quartier(poly, "GRILLE"), cibles, graine=1)
        self.assertEqual(len(tracees), 3)
        lignes = [c[0] for c in cibles]
        for r in tracees:
            for bout in (r["points"][0], r["points"][-1]):
                self.assertLess(distance_lignes(bout, lignes), 0.5)

    def test_une_rue_parallele_a_10_m_d_une_avenue_est_retiree(self):
        poly = carre(400)
        cibles = bords(poly) + [([(210, 0), (210, 400)], AVENUE)]
        tracees = rues.rues(quartier(poly, "GRILLE"), cibles, graine=1)
        for r in tracees:
            xs = [p[0] for p in r["points"]]
            self.assertFalse(max(xs) - min(xs) < 1 and abs(xs[0] - 200) < 1, "la rue de x = 200 aurait dû partir")
        self.assertEqual(len(tracees), 5)

    def test_boucles_anneaux_fermes_et_rayons_raccordes(self):
        poly = carre(600)
        cibles = bords(poly)
        tracees = rues.rues(quartier(poly, "BOUCLES"), cibles, graine=1)
        anneaux = [r for r in tracees if r["boucle"]]
        rayons = [r for r in tracees if not r["boucle"]]
        self.assertEqual(len(anneaux), 3)
        self.assertEqual(len(rayons), 2)
        lignes = [c[0] for c in cibles] + [a["points"] + a["points"][:1] for a in anneaux]
        for r in rayons:
            for bout in (r["points"][0], r["points"][-1]):
                self.assertLess(distance_lignes(bout, lignes), 0.5)

    def test_courbes_anneaux_tous_les_80_m_et_7_montees_raccordees(self):
        poly = carre(800)
        cibles = bords(poly)
        tracees = rues.rues(quartier(poly, "COURBES", pas=80, centre=(400, 400)), cibles, graine=1)
        anneaux = [r for r in tracees if r["boucle"]]
        self.assertEqual(len(anneaux), 4)      # 80, 160, 240, 320 m (400 touche le bord : coupé en morceaux)
        for a in anneaux:
            rayons = [math.hypot(p[0] - 400, p[1] - 400) for p in a["points"]]
            self.assertLess(max(rayons) - min(rayons), 1.0)
        lignes = [c[0] for c in cibles] + [r["points"] + (r["points"][:1] if r["boucle"] else []) for r in tracees]
        montees = 0
        for r in tracees:
            if r["boucle"]:
                continue
            for bout in (r["points"][0], r["points"][-1]):
                autres = [l for l in lignes if l is not r["points"]]
                self.assertLess(distance_lignes(bout, autres), 0.5)
            if math.hypot(r["points"][0][0] - 400, r["points"][0][1] - 400) < 81:
                montees += 1
        self.assertGreaterEqual(montees, 6)      # 7 tracées ; une montée qui arriverait en rasant le bord (< 35°) est retirée

    def test_une_rue_ne_traverse_jamais_la_voie_rapide(self):
        # relecture du 05/11 : une avenue derrière la voie rapide attirait les rues à travers elle
        poly = carre(400)
        cibles = bords(poly, sauf=(1,)) + [([(440, -50), (440, 450)], AVENUE)]
        voie_rapide = [([(410, -50), (410, 450)], 37.0)]
        tracees = rues.rues(quartier(poly, "GRILLE"), cibles, graine=1, obstacles=voie_rapide)
        self.assertTrue(tracees)
        for r in tracees:
            self.assertLess(max(p[0] for p in r["points"]), 410 - 1, r["points"])

    def test_une_arrivee_rasante_est_refusee_une_arrivee_franche_acceptee(self):
        route = [[(-100, 0), (300, 0)]]
        self.assertIsNone(rues.prolonger([(100, 40), (10, 4)], route + [[(130, -50), (130, 100)]]))   # 22° : refusée
        m = rues.prolonger([(100, 60), (40, 20)], route + [[(130, -50), (130, 100)]])                 # 34° : refusée
        self.assertIsNone(m)
        m = rues.prolonger([(60, 100), (30, 30)], route + [[(-50, 140), (200, 140)]])                 # 67° : acceptée
        self.assertIsNotNone(m)
        self.assertAlmostEqual(m[-1][1], 0.0, delta=0.5)

    def test_aucun_motif_aucune_rue(self):
        self.assertEqual(rues.rues(quartier(carre(400), "AUCUN"), bords(carre(400)), graine=1), [])

    def test_les_morceaux_de_moins_de_40_m_sont_retires(self):
        # un triangle très pointu : les rues qui coupent la pointe font moins de 40 m
        poly = [(0, 0), (400, 0), (0, 60)]
        tracees = rues.rues(quartier(poly, "GRILLE", pas=50, angle=90), bords(poly), graine=1)
        for r in tracees:
            longueur = sum(math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(r["points"], r["points"][1:]))
            self.assertGreaterEqual(longueur, 40)


if __name__ == "__main__":
    unittest.main(verbosity=1)
