"""Essais du contrôle du plan (fiche TM3, TM3c tâche 2), sur de petits tableaux d'essai écrits dans un dossier temporaire.

  python -I -B Tools/ville_neuve/test_plan.py
"""
import csv
import os
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python -I n'ajoute pas le dossier du script
sys.dont_write_bytecode = True
import plan as P  # noqa: E402

TYPES = [
    ["Name", "voies_par_sens", "largeur_voie_m", "terre_plein_m", "bande_arret_m", "bord_m", "bordure_m", "sens_unique",
     "vitesse_visee_kmh", "rayon_min_m", "rayon_long_min_m", "pente_max_pct", "degagement_m", "revetement"],
    ["AUTOROUTE", 3, 4.0, 4, 3, 1.5, 0, 0, 300, 600, 1100, 6, 3, "asphalte"],
    ["AVENUE", 2, 4.0, 0, 0, 6, 0.12, 0, 130, 110, 200, 10, 1, "asphalte"],
    ["RUE", 1, 5.5, 0, 0, 4.5, 0.12, 0, 90, 50, 100, 12, 1, "asphalte"],
    ["RUELLE", 1, 5.0, 0, 0, 1, 0.12, 1, 50, 10, 30, 15, 0.5, "paves"],
]
COLONNES_ROUTES = ["Name", "route", "type", "forme", "points", "coin_m", "centre", "demi_ns_m", "demi_eo_m", "angle_de",
                   "angle_a", "decalage_m", "decalage_fin_m", "de_m", "a_m", "niveau", "z_debut_m", "z_m", "z_fin_m",
                   "rampe_m", "sortie", "notes"]
# un carré d'avenues (x de -400 à 400, y de -400 à 0) et un fleuve nord-sud en y = 300
CARRE = {"Name": "CARRE", "type": "AVENUE", "forme": "BOUCLE", "points": "400:-400|400:0|-400:0|-400:-400"}
POLY = "400:-400|400:0|-400:0|-400:-400"


def ecrire(dossier, nom, lignes):
    with open(os.path.join(dossier, nom), "w", newline="", encoding="utf-8") as f:
        csv.writer(f, lineterminator="\n").writerows(lignes)


def tables(routes=(), motif="AUCUN", lieux=(), relief=()):
    dossier = tempfile.mkdtemp(prefix="tm3_plan_")
    ecrire(dossier, "TypesRoutes.csv", TYPES)
    ecrire(dossier, "Fleuve.csv", [["Name", "points", "coin_m", "largeur_eau_m", "quai_bas_m", "z_eau_m", "z_quai_m", "ile_de_m",
                                    "ile_a_m", "ile_largeur_m"],
                                   ["FLEUVE", "900:300|-900:300", 300, 60, 10, -6, -4, 0, 0, 0]])
    ecrire(dossier, "Relief.csv", [["Name", "type", "centre", "rayon_m", "hauteur_m", "cotes", "demi_ns_m", "demi_eo_m",
                                    "z_eau_m", "polygone"]] + list(relief))
    ecrire(dossier, "Routes.csv", [COLONNES_ROUTES] + [[r.get(c, "") for c in COLONNES_ROUTES] for r in [CARRE, *routes]])
    ecrire(dossier, "Quartiers.csv", [["Name", "type", "titre", "polygone", "hauteur_min_m", "hauteur_max_m", "graine", "motif",
                                       "pas_m", "angle_deg", "ecart_deg", "centre"],
                                      ["Q", "CENTRE", "Essai", POLY, 20, 26, 3, motif, 120, 0, 0, ""]])
    ecrire(dossier, "LieuxPlan.csv", [["Name", "type", "cible", "recul_m", "longueur_m", "largeur_m", "quartier",
                                       "points_fouille", "fouille_rapide_s", "fouille_discrete_s", "restock_s"]] + list(lieux))
    return dossier


class EssaisPlan(unittest.TestCase):
    def controler(self, **k):
        dossier = tables(**k)
        self.addCleanup(shutil.rmtree, dossier, True)
        plan = P.Plan(dossier)
        erreurs, _ = plan.controler()
        return plan, erreurs

    def test_une_route_qui_finit_dans_le_vide_est_une_impasse(self):
        _, erreurs = self.controler(routes=[{"Name": "VIDE", "type": "RUE", "forme": "LIGNE", "points": "200:-100|200:200"}])
        self.assertTrue(any(e.startswith("VIDE : impasse") for e in erreurs), erreurs)

    def test_le_carre_seul_n_a_aucune_impasse(self):
        _, erreurs = self.controler()
        self.assertFalse([e for e in erreurs if "impasse" in e], erreurs)

    def test_sortie_refusee(self):
        _, erreurs = self.controler(routes=[{"Name": "BOUT", "type": "RUE", "forme": "LIGNE", "points": "200:-100|200:0",
                                             "sortie": "1"}])
        self.assertTrue(any(e.startswith("BOUT : « sortie »") for e in erreurs), erreurs)

    def test_route_sur_le_fleuve_sans_pont_refusee_avec_pont_acceptee(self):
        traverse = {"Name": "TRAVERSE", "type": "AVENUE", "forme": "LIGNE", "points": "100:0|100:600|-100:600|-100:0",
                    "coin_m": "40"}
        _, erreurs = self.controler(routes=[traverse])
        self.assertTrue(any(e.startswith("TRAVERSE : sur le fleuve sans pont") for e in erreurs), erreurs)
        _, erreurs = self.controler(routes=[dict(traverse, niveau="PONT")])
        self.assertFalse([e for e in erreurs if "sur le fleuve sans pont" in e], erreurs)

    def test_un_lieu_vise_a_30_m_d_une_avenue_est_pose_de_ce_cote_et_la_regarde(self):
        plan, erreurs = self.controler(lieux=[["SUPERETTE_1", "SUPERETTE", "370:-200", 1, 12, 8, "Q", 3, 2, 6, 600]])
        self.assertFalse([e for e in erreurs if "SUPERETTE_1" in e], erreurs)
        lieu = plan.lieux[0]
        self.assertAlmostEqual(lieu["x"], 400 - (28 / 2 + 1 + 8 / 2), delta=1.0)
        self.assertAlmostEqual(lieu["y"], -200, delta=6.0)
        self.assertAlmostEqual(lieu["lacet"], 0, delta=2.0)          # tourné vers le nord, vers l'avenue

    def test_les_rues_du_quartier_sont_tracees_et_raccordees(self):
        plan, erreurs = self.controler(motif="GRILLE")
        tracees = [t for t in plan.troncons if t.tracee]
        self.assertGreaterEqual(len(tracees), 6)
        self.assertTrue(all(t.nom.startswith("Q_") for t in tracees))
        self.assertFalse([e for e in erreurs if "impasse" in e or "isolées" in e or "chevauchent" in e], erreurs)


class EssaisRelecture(unittest.TestCase):
    """Les trous trouvés par la relecture indépendante du 05/11."""

    def controler(self, **k):
        dossier = tables(**k)
        self.addCleanup(shutil.rmtree, dossier, True)
        plan = P.Plan(dossier)
        erreurs, _ = plan.controler()
        return plan, erreurs

    def test_le_plan_des_routes_n_a_aucun_noeud_de_degre_1(self):
        plan, erreurs = self.controler(motif="GRILLE")
        self.assertFalse([e for e in erreurs if "cul-de-sac" in e or "morceaux" in e], erreurs)
        g = plan.graphe()
        degre = {}
        for e in g["aretes"]:
            degre[e["de"]] = degre.get(e["de"], 0) + 1
            degre[e["a"]] = degre.get(e["a"], 0) + 1
        self.assertTrue(degre)
        self.assertGreaterEqual(min(degre.values()), 2)

    def test_un_bout_dans_le_vide_fait_un_cul_de_sac_dans_le_plan_des_routes(self):
        _, erreurs = self.controler(routes=[{"Name": "VIDE", "type": "RUE", "forme": "LIGNE", "points": "200:-100|200:200"}])
        self.assertTrue(any("cul-de-sac" in e for e in erreurs), erreurs)

    def test_un_pont_ne_passe_ni_la_mer_ni_le_lac(self):
        mer = ["MER", "MER", "", "", "", "", "", "", -6, "-700:-900|-700:900|-1000:900|-1000:-900"]
        jetee = {"Name": "JETEE", "type": "AVENUE", "forme": "LIGNE", "points": "-400:-200|-800:-200", "niveau": "PONT"}
        _, erreurs = self.controler(routes=[jetee], relief=[mer])
        self.assertTrue(any(e.startswith("JETEE : dans la mer") for e in erreurs), erreurs)
        lac = ["LAC", "LAC", "-600:-200", "", "", "", 60, 60, -1, ""]
        _, erreurs = self.controler(routes=[jetee], relief=[lac])
        self.assertTrue(any(e.startswith("JETEE : dans le lac") for e in erreurs), erreurs)

    def test_deux_avenues_doublees_a_5_m_se_chevauchent(self):
        double = {"Name": "DOUBLE", "type": "AVENUE", "forme": "LIGNE", "points": "395:-350|395:-50"}
        _, erreurs = self.controler(routes=[double])
        self.assertTrue(any("se chevauchent" in e and "DOUBLE" in e for e in erreurs), erreurs)

    def test_deux_troncons_qui_se_suivent_en_cassant_a_45_degres_sont_refuses(self):
        a = {"Name": "A", "type": "AVENUE", "forme": "LIGNE", "points": "0:-400|0:-650"}
        b = {"Name": "B", "type": "AVENUE", "forme": "LIGNE", "points": "0:-650|-150:-800"}
        _, erreurs = self.controler(routes=[a, b])
        self.assertTrue(any(e.startswith("A -> B : cassure de 45") for e in erreurs), erreurs)

    def test_au_bout_d_un_tunnel_la_chaussee_prend_le_devers_du_sol(self):
        # relevé du 05/11 : marche de 5 à 9 cm entre le plancher plat du tunnel et la route au sol penchée qui le prolonge
        colline = ["C", "COLLINE", "-330:-300", 300, 20, "", "", "", "", ""]
        trou = {"Name": "TROU", "type": "RUE", "forme": "LIGNE", "points": "-400:-300|-400:300", "niveau": "TUNNEL", "z_m": "-6",
                "rampe_m": "100"}
        dossier = tables(routes=[trou], relief=[colline])
        self.addCleanup(shutil.rmtree, dossier, True)
        plan = P.Plan(dossier)
        t = plan.par_nom["TROU"]
        bout = (t.points[0][0] + 7.0, t.points[0][1])          # au bord de la chaussée, au début (sur la pente)
        self.assertGreater(abs(plan.relief.hauteur(bout) - plan.relief.hauteur(t.points[0])), 0.2)     # il y a bien un dévers
        self.assertAlmostEqual(t.z_au_point(bout, plan.relief), plan.relief.hauteur(bout), places=3)
        milieu = t.points[len(t.points) // 2]
        cote = (milieu[0] + 7.0, milieu[1])
        self.assertAlmostEqual(t.z_au_point(cote, plan.relief), -6.0, places=3)

    def test_un_lieu_pose_loin_de_son_point_vise_est_refuse(self):
        _, erreurs = self.controler(lieux=[["MAISON_1", "MAISON", "0:-200", 1, 10, 8, "", 3, 2, 6, 600]])
        self.assertTrue(any(e.startswith("lieu MAISON_1 : posé à") for e in erreurs), erreurs)

    # étape 1 (12/11) : la zone de jeu (ligne CONTOUR de Relief.csv) fait de 1,8 à 2,2 km², les routes restent loin de ses murs
    @staticmethod
    def contour(demi_x, demi_y):
        poly = f"{-demi_x}:{-demi_y}|{demi_x}:{-demi_y}|{demi_x}:{demi_y}|{-demi_x}:{demi_y}"
        return ["CONTOUR", "CONTOUR", "", "", "", "", "", "", "", poly]

    def test_une_zone_de_jeu_de_1_km2_est_refusee(self):
        _, erreurs = self.controler(relief=[self.contour(500, 500)])
        self.assertTrue(any(e.startswith("zone de jeu : 1.00 km²") for e in erreurs), erreurs)

    def test_une_zone_de_jeu_de_1_5_km2_est_acceptee(self):
        _, erreurs = self.controler(relief=[self.contour(612, 612)])
        self.assertFalse([e for e in erreurs if e.startswith("zone de jeu")], erreurs)

    def test_une_route_contre_le_mur_est_refusee(self):
        # le carré d'essai va de -400 à 400 sur x : un mur à 410 m le touche presque
        _, erreurs = self.controler(relief=[self.contour(410, 2440)])
        self.assertTrue(any("du mur de la zone de jeu" in e for e in erreurs), erreurs)


if __name__ == "__main__":
    unittest.main(verbosity=1)
