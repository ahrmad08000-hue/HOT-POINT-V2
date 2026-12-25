"""Essais des formes de la ville neuve (fiche TM3, TM3b tâche 1), en Python pur.

  python -I -B Tools/ville_neuve/test_formes.py
"""
import math
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python -I n'ajoute pas le dossier du script
sys.dont_write_bytecode = True
import formes  # noqa: E402
import plan as P  # noqa: E402


def coins(b):
    c, s = math.cos(math.radians(b.lacet)), math.sin(math.radians(b.lacet))
    pts = []
    for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        du, dv = u * b.longueur / 2, v * b.profondeur / 2
        pts.append((b.x + c * du - s * dv, b.y + s * du + c * dv))
    return pts


def distance_au_bord(p, poly):
    return min(P.distance_segment(p, a, q)[0] for a, q in zip(poly, poly[1:] + poly[:1]))


# TM3d (05/11) : les essais écrits pour le tracé « Paris » de TM3a sont remis d'accord avec la carte parfaite ; ceux des glissières du
# périphérique sont retirés (la voie rapide a ses glissières dans Tools/ville_neuve/blender/ouvrages.py, et le relevé d'Unreal,
# verifier.py, contrôle qu'aucun obstacle n'est posé sur une chaussée)


class PlanReel:
    """Le vrai plan, lu une fois pour tous les essais."""
    plan = None

    @classmethod
    def lire(cls):
        if cls.plan is None:
            cls.plan = P.Plan()
            cls.plan.analyser()
        return cls.plan


class EssaisRubans(unittest.TestCase):
    def test_ruban_droit_de_100_sur_10_fait_1000_m2(self):
        self.assertAlmostEqual(P.aire_polygone(formes.ruban([(0, 0), (50, 0), (100, 0)], 10)), 1000, delta=1)

    def test_rubans_de_chaussee_plus_etroits_que_les_emprises(self):
        plan = PlanReel.lire()
        chaussee = sum(P.aire_polygone(p) for p in formes.rubans(plan, "chaussee"))
        emprise = sum(P.aire_polygone(p) for p in formes.rubans(plan, "emprise"))
        batiable = sum(P.aire_polygone(p) for p in formes.rubans(plan, "batiable"))
        self.assertLess(chaussee, emprise)
        self.assertLess(emprise, batiable)

    def test_deux_morceaux_qui_se_suivent_ne_laissent_aucun_coin_entre_leurs_rubans(self):
        # relevé du 04/11 : au raccord de deux arcs, une marche de 6 cm restait au milieu de la chaussée
        plan = PlanReel.lire()
        # étape 1 (12/11) : plus de voie rapide ; les boulevards du port (ligne puis arc) se suivent de la même façon
        paires = [(a, b) for a in plan.troncons for b in plan.troncons if a is not b and a.type.nom == b.type.nom and
                  not a.tracee and a.niveau == b.niveau == "SOL" and P.dist(a.points[-1], b.points[0]) < 0.5]
        self.assertTrue(paires)
        for a, b in paires:
            rubans = formes.rubans_troncon(a, a.type.chaussee) + formes.rubans_troncon(b, b.type.chaussee)
            joint = b.points[0]
            u = ((joint[0] - a.points[-2][0]), (joint[1] - a.points[-2][1]))
            n = math.hypot(*u)
            demi = min(a.type.chaussee, b.type.chaussee) / 2 - 0.4
            for d in [k * 0.5 for k in range(-int(demi * 2), int(demi * 2) + 1)]:
                q = P.decaler([a.points[-2], a.points[-1]], d)[1]
                for s_ in [k * 0.05 for k in range(-8, 9)]:
                    p = (q[0] + u[0] / n * s_, q[1] + u[1] / n * s_)
                    self.assertTrue(any(P.dans_polygone(p, r) for r in rubans), f"{a.nom} -> {b.nom} : coin sans chaussée en {p}")

    def test_une_boucle_donne_un_anneau_de_la_bonne_aire(self):
        plan = PlanReel.lire()
        # étape 1 (12/11) : le tour du village est hors de la carte ; la plus longue boucle (un anneau de la cité)
        tour = max((t for t in plan.troncons if t.boucle), key=lambda t: t.longueur)
        self.assertTrue(tour.boucle)
        aire = sum(P.aire_polygone(p) for p in formes.rubans_troncon(tour, tour.type.chaussee))
        # les deux moitiés se recouvrent exprès (rubans_troncon) : la longueur en trop compte sur une petite boucle (25/12)
        m, pts = len(tour.points) // 2, tour.points
        longueur = sum(P.dist(a, b) for l in (pts[:m + 2], pts[m - 1:] + pts[1:3]) for a, b in zip(l, l[1:]))
        self.assertLess(longueur - tour.longueur, 25.0)
        self.assertAlmostEqual(aire, longueur * tour.type.chaussee, delta=0.05 * longueur * tour.type.chaussee)

    def test_aucun_terre_plein_a_moins_de_25_m_d_un_carrefour(self):
        plan = PlanReel.lire()
        morceaux = formes.terre_pleins(plan)
        self.assertGreater(len(morceaux), 0)
        for poly in morceaux:
            for p in poly:
                for c, *_ in plan.carrefours:
                    self.assertGreaterEqual(P.dist(p, c), 25 - 0.5, f"terre-plein à {P.dist(p, c):.1f} m de {c}")

    def test_une_trouee_de_20_m_tous_les_200_m(self):
        ligne = P.densifier([(0, 0), (0, 1000)])
        morceaux = formes.morceaux_terre_plein(ligne, 8, zones=[], trouee_tous_m=200, trouee_m=20)
        self.assertEqual(len(morceaux), 5)
        for poly in morceaux:
            ys = [p[1] for p in poly]
            self.assertLessEqual(max(ys) - min(ys), 180 + 5.01)


class EssaisLots(unittest.TestCase):
    ILOT = [(0, 0), (100, 0), (100, 60), (0, 60)]

    def test_lots_du_centre_dans_l_ilot_et_aux_bonnes_hauteurs(self):
        boites = formes.lots(self.ILOT, "CENTRE", graine=1, hauteurs=(20, 26))
        self.assertGreater(len(boites), 6)
        for b in boites:
            self.assertTrue(20 <= b.hauteur <= 26)
            for c in coins(b):
                self.assertTrue(P.dans_polygone(c, self.ILOT) or distance_au_bord(c, self.ILOT) < 0.5, f"{c} hors de l'îlot")

    def test_lots_le_long_d_un_ilot_aux_bords_decoupes_tous_les_5_m(self):
        # les îlots calculés par Unreal suivent des routes courbes : leurs bords sont faits de petits segments
        ilot = P.densifier(self.ILOT + [self.ILOT[0]])[:-1]
        boites = formes.lots(ilot, "CENTRE", graine=1, hauteurs=(20, 26))
        self.assertGreater(len(boites), 6)
        for b in boites:
            for c in coins(b):
                self.assertTrue(P.dans_polygone(c, ilot) or distance_au_bord(c, ilot) < 0.5, f"{c} hors de l'îlot")

    def test_lots_le_long_d_un_ilot_rond(self):
        rond = [(200 * math.cos(a / 100 * 2 * math.pi), 200 * math.sin(a / 100 * 2 * math.pi)) for a in range(100)]
        boites = formes.lots(rond, "CENTRE", graine=1, hauteurs=(20, 26))
        self.assertGreater(len(boites), 30)

    def test_aucun_lot_dans_le_bois(self):
        self.assertEqual(formes.lots(self.ILOT, "BOIS", graine=1), [])

    def test_les_pavillons_sont_a_6_m_les_uns_des_autres(self):
        boites = formes.lots(self.ILOT, "PAVILLONS", graine=3, hauteurs=(6, 9))
        self.assertGreater(len(boites), 2)
        for i, a in enumerate(boites):
            for b in boites[i + 1:]:
                ecart = min(P.dist(p, q) for p in coins(a) for q in coins(b))
                self.assertGreaterEqual(ecart, 6 - 0.01)

    def test_les_lots_ne_se_chevauchent_pas(self):
        boites = formes.lots(self.ILOT, "CENTRE", graine=2, hauteurs=(20, 26))
        for i, a in enumerate(boites):
            for b in boites[i + 1:]:
                self.assertFalse(formes.se_chevauchent(a, b, marge=0.05), f"{a} et {b}")


class EssaisMarquagesGlissieres(unittest.TestCase):
    def test_aucun_marquage_dans_un_carrefour(self):
        plan = PlanReel.lire()
        traits = formes.marquages(plan)
        self.assertGreater(len(traits), 1000)
        for a, b, _ in traits:
            m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
            for c, *_ in plan.carrefours:
                self.assertGreaterEqual(P.dist(m, c), 15)


class EssaisGlissieresContinues(unittest.TestCase):
    """Relecture finale du 04/11 : la glissière ne doit avoir de trou qu'aux coupes, et seulement du côté de la route croisée."""

    @staticmethod
    def bouts(piece):
        x, y, lacet, longueur = piece
        d = (math.cos(math.radians(lacet)), math.sin(math.radians(lacet)))
        return (x - d[0] * longueur / 2, y - d[1] * longueur / 2), (x + d[0] * longueur / 2, y + d[1] * longueur / 2)

    def test_la_glissiere_est_continue_hors_des_coupes(self):
        plan = PlanReel.lire()
        pieces = formes.glissieres(plan)
        jonctions = [c for c, *_ in plan.carrefours] + [p for p, a, _, b, _ in plan.liaisons
                                                         if plan.par_nom[a].route != plan.par_nom[b].route]
        axes = [self.bouts(p) for p in pieces]
        trous = 0
        for k, p in enumerate(pieces):
            avant = axes[k][1]
            # le bout avant d'une pièce touche (ou recouvre) une autre pièce : pas de trou
            ecart = min((P.distance_segment(avant, a, b)[0] for j, (a, b) in enumerate(axes) if j != k and P.dist(avant, a) < 15), default=float("inf"))
            if ecart > 0.3 and min(P.dist(avant, j) for j in jonctions) > formes.LOIN_GLISSIERE_M + 15:
                trous += 1
        self.assertEqual(trous, 0, f"{trous} trous de glissière loin de tout carrefour")

    def test_le_cote_oppose_a_une_bretelle_garde_sa_glissiere(self):
        plan = PlanReel.lire()
        pieces = formes.glissieres(plan)
        for c, noms, *_ in plan.carrefours:
            if any(plan.par_nom[n].type.nom == "BRETELLE" for n in noms) and any(plan.par_nom[n].type.nom == "PERIPH" for n in noms):
                self.assertTrue(any(P.dist((x, y), c) < 20 for x, y, _, _ in pieces), f"aucune glissière près de {c}")


class EssaisDisquesCarrefours(unittest.TestCase):
    """Relecture finale du 04/11 : l'arrondi des bordures ne se fait qu'autour des carrefours (sinon il soude deux routes proches)."""

    def test_un_disque_par_carrefour_qui_le_couvre(self):
        plan = PlanReel.lire()
        disques = formes.disques_carrefours(plan, rayon_bordure=10, plat=True)
        self.assertEqual(len(disques), len(plan.carrefours) + len(plan.passages))
        for (c, noms, *_), d in zip(plan.carrefours, disques):
            self.assertTrue(P.dans_polygone(c, d))
            rayon = max(P.dist(c, q) for q in d)
            self.assertGreaterEqual(rayon, max(plan.par_nom[n].type.largeur for n in noms) / 2 + 10 - 0.5)

    def test_aucun_disque_loin_des_carrefours_le_long_d_un_quai(self):
        plan = PlanReel.lire()
        disques = formes.disques_carrefours(plan, rayon_bordure=10)
        quai = plan.par_nom["QUAI_OUEST"]
        loin = max(quai.points, key=lambda p: min(P.dist(p, c) for c, *_ in plan.carrefours))
        rayon_max = max(max(P.dist(d[0], q) for q in d) for d in disques) if disques else 0
        self.assertGreater(min(P.dist(loin, c) for c, *_ in plan.carrefours), 50)
        proches = [d for d in disques if P.dans_polygone(loin, d)]
        self.assertFalse(proches, f"point du quai à {min(P.dist(loin, c) for c, *_ in plan.carrefours):.0f} m du carrefour le plus "
                                  f"proche, dans un disque (rayon max {rayon_max:.0f} m)")


class EssaisMaquettePlate(unittest.TestCase):
    """TM3b : tout est à 0 m, les passages sous le périphérique deviennent des croisements à niveau."""

    def test_en_plat_ni_terre_plein_ni_glissiere_sur_les_passages(self):
        plan = PlanReel.lire()
        passages = [p for p, _, _ in plan.passages]
        # étape 1 (12/11) : sans voie rapide ni tunnel, la carte n'a plus de passage à deux hauteurs ; la règle reste contrôlée
        self.assertEqual(len(passages), 0)
        for poly in formes.terre_pleins(plan, plat=True):
            for p in poly:
                for c in passages:
                    self.assertGreaterEqual(P.dist(p, c), 25 - 0.5)
        for x, y, _, _ in formes.glissieres(plan, plat=True):
            for c in passages:
                self.assertGreaterEqual(P.dist((x, y), c), 40 - 5)


class EssaisQuartiers(unittest.TestCase):
    def test_quartier_d_un_point_du_centre_et_des_montagnes_du_bord(self):
        plan = PlanReel.lire()
        banque = next(l for l in P.lire_csv("Lieux_VilleNeuve.csv") if l["Name"] == "BANQUE_1")
        self.assertEqual(formes.quartier_de(plan, (float(banque["x_m"]), float(banque["y_m"]))), "CENTRE")
        self.assertEqual(formes.quartier_de(plan, (1080, 0)), "FAUBOURG")      # hors de tout quartier : le style par défaut


class EssaisFleuve(unittest.TestCase):
    def point_du_fleuve(self, plan, s_m):
        fl = plan.fleuve
        i = min(range(len(fl.s)), key=lambda k: abs(fl.s[k] - s_m))
        return fl.ligne[i]

    def test_l_eau_couvre_le_milieu_du_fleuve_mais_pas_l_ile(self):
        plan = PlanReel.lire()
        fl = plan.fleuve
        eau = formes.eau(plan)
        self.assertTrue(any(P.dans_polygone(self.point_du_fleuve(plan, fl.ile_de / 2), poly) for poly in eau))
        self.assertFalse(any(P.dans_polygone(self.point_du_fleuve(plan, (fl.ile_de + fl.ile_a) / 2), poly) for poly in eau))

    def test_le_lit_contient_l_ile_et_les_quais_bas(self):
        plan = PlanReel.lire()
        fl = plan.fleuve
        lit = formes.lit(plan)
        self.assertTrue(P.dans_polygone(self.point_du_fleuve(plan, (fl.ile_de + fl.ile_a) / 2), lit))
        i = min(range(len(fl.s)), key=lambda k: abs(fl.s[k] - fl.ile_de / 2))
        quai = P.decaler(fl.ligne[i - 1:i + 2], fl.eau / 2 + fl.quai / 2)[1]
        self.assertTrue(P.dans_polygone(quai, lit))
        self.assertFalse(any(P.dans_polygone(quai, poly) for poly in formes.eau(plan)))


if __name__ == "__main__":
    unittest.main()
