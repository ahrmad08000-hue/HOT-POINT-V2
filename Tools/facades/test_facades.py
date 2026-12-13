"""Essais de l'assemblage des façades stylisées (fiche TASKS/TF1-facades-stylisees.md). Python pur :

  python -I -B Tools/facades/test_facades.py

Vérifie la règle d'assemblage (immeuble.py) et la scène d'essai (essai.py) ; si Saved/Claude/TF1/kit.json existe (kit.py a tourné),
vérifie aussi que chaque pièce posée existe dans le kit et que le kit tient son budget.
"""
import json
import math
import os
import sys
import unittest

ICI = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, ICI)
import essai as ES  # noqa: E402
import immeuble as IM  # noqa: E402

KIT = os.path.join(ES.RACINE, "Saved", "Claude", "TF1", "kit.json")


class Assemblage(unittest.TestCase):
    def setUp(self):
        self.temoin = IM.assembler(15.0, 12.0, 5, "SAUMON", graine=7, enseigne="Enseigne_A", mitoyens=("droite",))

    def test_travees(self):
        self.assertEqual(IM.travees(15.0), (5, 1.0))
        n, ex = IM.travees(17.9)
        self.assertEqual(n, 6)
        self.assertAlmostEqual(n * IM.TRAVEE * ex, 17.9)
        self.assertEqual(IM.travees(1.0)[0], 1)

    def test_aucun_balcon(self):
        """Règle du créateur (13/11) : aucun balcon, pas de décor pour le décor."""
        for p in self.temoin:
            self.assertNotIn("Balcon", p["piece"])
            self.assertNotIn("Jardiniere", p["piece"])

    def test_commerce_ou_l_on_entre(self):
        b = IM.bilan(self.temoin)
        self.assertEqual(b["RDC_Porte_Commerce"], 1)
        self.assertEqual(b["RDC_Porte"], 1)
        self.assertEqual(b["RDC_Vitrine"], 3)
        self.assertEqual(b["Porte_Vitree"], 2)          # vantaux en pièces séparées (ils s'ouvriront)
        self.assertEqual(b["Porte_Bois"], 2)
        self.assertEqual(b["RDC_Coque"], 1)
        self.assertEqual(b["Vitre"], 3 + 3)
        self.assertEqual(b["Comptoir"], 1)              # mobilier provisoire : la caisse à braquer             # vitres transparentes : une par vitrine, trois autour de la porte
        self.assertEqual(b["Enseigne_A"], 1)

    def test_etages_complets(self):
        """Chaque mur est couvert : une pièce par travée et par étage, sur les quatre côtés."""
        etages = [p for p in self.temoin if p["piece"].startswith("Etage_")]
        self.assertEqual(len(etages), 5 * (5 + 4 + 5 + 4))
        rdc = [p for p in self.temoin if p["piece"] in ("RDC_Vitrine", "RDC_Porte_Commerce", "RDC_Porte", "RDC_Plein")]
        self.assertEqual(len(rdc), 5 + 4 + 5 + 4)
        self.assertEqual({round(p["z"], 2) for p in etages}, {round(IM.RDC + e * IM.ETAGE, 2) for e in range(5)})

    def test_mur_mitoyen_aveugle(self):
        droite = [p for p in self.temoin if p["piece"].startswith("Etage_") and abs(p["lacet"] - 90.0) < 0.01]
        self.assertTrue(droite)
        self.assertTrue(all(p["piece"] == "Etage_Plein" for p in droite))

    def test_toit_accessible(self):
        b = IM.bilan(self.temoin)
        self.assertEqual(b["Toit_Dalle"], 1)
        self.assertEqual(b["Toit_Edicule"], 1)
        # escalier extérieur : un niveau par étage, du trottoir jusqu'au-dessus de l'acrotère
        self.assertEqual((b["Escalier_RDC"], b["Escalier_Etage"], b["Escalier_Toit"]), (1, 5, 1))
        chemin = IM.chemin_du_toit(15.0, 12.0, 5)
        self.assertAlmostEqual(chemin[0][2], 0.0)
        self.assertAlmostEqual(max(p[2] for p in chemin), IM.RDC + 5 * IM.ETAGE + IM.H_COURONNEMENT)
        self.assertAlmostEqual(chemin[-1][2], IM.RDC + 5 * IM.ETAGE + IM.H_TOIT)   # il finit sur la dalle du toit
        self.assertTrue(0.0 < chemin[-1][0] < 15.0 and 0.0 < chemin[-1][1] < 12.0)
        for p, q in zip(chemin, chemin[1:]):                                       # aucune marche de plus de 45 cm d'un coup
            if math.hypot(q[0] - p[0], q[1] - p[1]) < 0.05:
                self.assertLess(abs(q[2] - p[2]), 0.45)
        self.assertEqual(IM.chemin_du_toit(4.0, 4.0, 2), [])                       # mur trop court : pas d'escalier
        self.assertNotIn("Escalier_RDC", IM.bilan(IM.assembler(15.0, 12.0, 5, mitoyens=("fond",))))

    def test_dans_l_emprise(self):
        """Aucun pivot hors de l'emprise (à la saillie des enseignes près)."""
        for p in self.temoin:
            self.assertTrue(-0.3 <= p["x"] <= 15.3 and -0.3 <= p["y"] <= 12.3, p)
        rayons = [p for p in self.temoin if p["piece"] == "Rayonnage"]
        self.assertTrue(rayons)
        self.assertTrue(all(p["x"] + 2.8 <= 0.25 + 4 * 3.0 - 0.5 for p in rayons))      # dans la boutique (4 travées)

    def test_meme_graine_meme_immeuble(self):
        self.assertEqual(self.temoin, IM.assembler(15.0, 12.0, 5, "SAUMON", graine=7, enseigne="Enseigne_A", mitoyens=("droite",)))

    def test_petit_immeuble(self):
        """Deux travées : un commerce avec sa porte, pas de porte d'immeuble à part ; une travée : rien ne casse."""
        self.assertEqual(IM.bilan(IM.assembler(6.0, 9.0, 2))["RDC_Porte_Commerce"], 1)
        self.assertTrue(IM.assembler(3.0, 6.0, 1))
        sans = IM.bilan(IM.assembler(9.0, 9.0, 3, commerce=False))
        self.assertEqual(sans["RDC_Porte"], 1)
        self.assertNotIn("RDC_Vitrine", sans)

    def test_vers_unreal(self):
        pos, lacet, ech = IM.vers_unreal(dict(x=1.0, y=2.0, z=3.0, lacet=90.0, ex=1.1, ey=1.0, ez=1.0))
        self.assertEqual(pos, (100.0, -200.0, 300.0))
        self.assertEqual(lacet, -90.0)

    def test_accords_voisins_differents(self):
        """Palette A (choix du créateur, 13/11) : 8 accords, deux immeubles qui se suivent n'ont jamais le même."""
        self.assertEqual(len(set(IM.ACCORDS_A)), 8)
        self.assertEqual({IM.palette_de(k) for k in range(8)}, set(IM.ACCORDS_A))
        for k in range(600):
            self.assertNotEqual(IM.palette_de(k), IM.palette_de(k + 1))
            self.assertNotEqual(IM.palette_de(k), IM.palette_de(k + 2))

    def test_palettes(self):
        """Ni bleu vif ni orange vif sur les murs (couleurs des camps, STYLE.md §4)."""
        for nom, (mur, accent) in IM.PALETTES.items():
            r, v, b = (int(mur[i:i + 2], 16) for i in (1, 3, 5))
            self.assertFalse(b > 150 and b > r + 40 and b > v + 20, nom)          # bleu vif
            self.assertFalse(r > 230 and 80 < v < 140 and b < 60, nom)            # orange vif


class Familles(unittest.TestCase):
    def test_chaque_famille_s_assemble(self):
        for im in IM.familles_temoins():
            self.assertTrue(im["pieces"], im["nom"])
            for p in im["pieces"]:
                self.assertNotIn("Balcon", p["piece"])
        noms = {im["nom"]: IM.bilan(im["pieces"]) for im in IM.familles_temoins()}
        self.assertIn("Mod_RDC_Porte", noms["MODERNE"])
        self.assertIn("Cite_Hall", noms["CITE"])
        self.assertIn("RDC_Porte_Commerce", noms["COMMERCE_BAS"])
        self.assertNotIn("Etage_Fenetre", noms["COMMERCE_BAS"])           # de plain-pied
        self.assertEqual(noms["ENTREPOT"]["Ent_Porte_Service"], 1)
        self.assertGreaterEqual(noms["ENTREPOT"]["Ent_Porte_Camion"], 2)

    def test_escalier_de_toute_hauteur(self):
        """L'escalier tombe juste sur le haut du mur, marches de 15 à 27 cm (étirement de 0,77 à 1,30 ; pire cas : 5,85 m)."""
        for haut in (4.5, 5.85, 6.0, 7.6, 12.4, 22.6, 23.1, 30.0):
            k, ez = IM.niveaux_escalier(haut)
            self.assertAlmostEqual((IM.RDC + k * IM.ETAGE) * ez, haut)
            self.assertTrue(0.765 <= ez <= 1.305, (haut, ez))
        chemin = IM.chemin_du_toit(30.0, 11.0, 7, "fond", haut=3.0 + 7 * 2.8)
        self.assertAlmostEqual(max(p[2] for p in chemin), 22.6 + IM.H_COURONNEMENT)

    def test_accords_des_familles(self):
        for famille, liste in IM.ACCORDS_FAMILLE.items():
            self.assertEqual(len(set(liste)), len(liste))
            self.assertNotEqual(IM.palette_de(0, famille), IM.palette_de(1, famille))


class Lieux(unittest.TestCase):
    def test_composer_couvre_le_mur(self):
        import lieux as LX
        segs = LX.composer(9.8, [(8.9, 1.6, "porte")])
        self.assertAlmostEqual(sum(s[1] for s in segs), 9.8)
        self.assertAlmostEqual(segs[1][0] + 0.8, 8.9)                    # la porte est centrée où on la demande
        self.assertEqual(LX.composer(6.0, []), [(0.0, 6.0, None)])
        self.assertEqual([s[2] for s in LX.composer(12.0, [(0.2, 1.6, "a"), (11.9, 1.6, "b")])], ["a", None, "b"])   # poussées dedans
        with self.assertRaises(ValueError):
            LX.composer(2.0, [(0.5, 1.6, "a"), (1.5, 1.6, "b")])

    def test_cotes_de_s13(self):
        """Armurerie : porte de devant centrée à y = -4,0 m du lot, porte de service au fond à y = 3,8 m ; banque : porte au milieu,
        passage de service de 3 m centré à y = 13,1 m (note s13-lieux-pour-s19-coques.md)."""
        import lieux as LX
        self.assertAlmostEqual(LX.abscisse("rue", 9.8, 20.25, y_lot=-4.0), 8.9)
        self.assertAlmostEqual(LX.abscisse("fond", 9.8, 20.25, y_lot=3.8), 8.7)
        self.assertAlmostEqual(LX.abscisse("fond", 33.8, 37.2, y_lot=13.1), 30.0)
        t = {im["nom"]: im for im in LX.temoins()}
        arm = [p for p in t["ARMURERIE"]["pieces"] if p["piece"] == "RDC_Porte_Etroite"]
        self.assertEqual(len(arm), 1)
        self.assertAlmostEqual(arm[0]["x"] + 0.8, 8.9, places=3)         # milieu du module de 1,6 m
        banque = IM.bilan(t["BANQUE"]["pieces"])
        self.assertEqual((banque["RDC_Porte_Large"], banque["RDC_Service_Large"], banque["Banque_Fronton"]), (1, 1, 1))

    def test_chaque_lieu_a_son_entree(self):
        import lieux as LX
        portes = {p[0] for p in LX.PORTES.values()}
        for im in LX.temoins():
            noms = {p["piece"] for p in im["pieces"]}
            self.assertNotIn("Etage_Balcon", noms)
            if im["nom"] != "PARKING":
                self.assertTrue(noms & portes, im["nom"])                  # au moins une porte par où l'on entre
        self.assertEqual(len(LX.temoins()), 11)

    def test_baies_assez_larges(self):
        """Le personnage passe (S13 : 1,2 m au moins) : toute baie libre fait 1,30 m ou plus."""
        import lieux as LX
        for genre, (piece, largeur, ref, baie, vantail, retrait) in LX.PORTES.items():
            if baie:
                self.assertGreaterEqual(baie[1] - baie[0], 1.29, genre)


class SceneEssai(unittest.TestCase):
    def test_kit_devant_la_rue(self):
        s = ES.Scene()
        self.assertAlmostEqual(math.hypot(*s.ex), 1.0)
        self.assertAlmostEqual(s.ex[0] * s.n[0] + s.ex[1] * s.n[1], 0.0)
        # un point devant la façade (y négatif dans le repère du kit) est du côté de la rue de l'immeuble actuel
        a, b = s.monde(5.0, 0.0), s.monde(5.0, -10.0)
        self.assertGreater((b[0] - a[0]) * s.n[0] + (b[1] - a[1]) * s.n[1], 0.0)

    def test_ruelle(self):
        """Le kit commence à 2 m du bout de l'immeuble actuel et s'en éloigne."""
        s = ES.Scene()
        L, prof = float(s.ancien["longueur_m"]), float(s.ancien["profondeur_m"])
        d0 = math.hypot(s.origine[0] - s.centre_ancien[0] - s.n[0] * prof / 2, s.origine[1] - s.centre_ancien[1] - s.n[1] * prof / 2)
        self.assertAlmostEqual(d0, L / 2 + ES.RUELLE_M, places=3)
        fin = s.monde(ES.LARGEUR_SCENE_M, 0.0)
        self.assertGreater(math.hypot(fin[0] / 100 - s.centre_ancien[0], fin[1] / 100 - s.centre_ancien[1]), d0)


class Pierre(unittest.TestCase):
    """Les maisons de pierre de la vieille ville (pierre.py)."""

    def setUp(self):
        import pierre as PI
        self.PI = PI

    def test_six_niveaux_au_plus(self):
        """Consigne §18 : plus de tours. 5 niveaux de pierre et le comble, pas un de plus."""
        self.assertEqual(self.PI.NIVEAUX_MAX + 1, 6)
        with self.assertRaises(ValueError):
            self.PI.assembler(12.0, 9.0, 6)
        for im in self.PI.temoins():
            self.assertLessEqual(im["etages"] + 1, 6)

    def test_meme_forme_que_le_kit(self):
        cles = set(IM.assembler(12.0, 9.0, 2)[0])
        for p in self.PI.assembler(12.0, 9.0, 3, numero=4, commerce="Enseigne_Cafe"):
            self.assertEqual(set(p), cles)

    def test_une_porte_sur_rue_et_baie_libre(self):
        PI = self.PI
        for L in (6.0, 9.0, 11.0, 15.0, 22.0):
            pieces = PI.assembler(L, 9.0, 3, mitoyens=("droite", "gauche"))
            portes = [p for p in pieces if p["piece"] == "Pierre_Porte"]
            self.assertEqual(len(portes), 1)
            self.assertEqual(portes[0]["lacet"], 0.0)
            self.assertGreaterEqual((IM.PORTE_X1 - IM.PORTE_X0) * portes[0]["ex"], 1.20)       # baie de 1,20 m au moins
            self.assertEqual(sum(1 for p in pieces if p["piece"] == "Porte_Bois"), 2)

    def test_mitoyens_unis_et_cotes_libres_en_pierre(self):
        PI = self.PI
        row = PI.assembler(12.0, 9.0, 3, mitoyens=("droite", "gauche"))
        self.assertEqual(sum(1 for p in row if p["piece"] == "Mur_Uni"), 2)
        self.assertTrue(any(p["lacet"] == 180.0 and p["piece"].startswith("Pierre_") for p in row))    # l'arrière
        seule = PI.assembler(12.0, 9.0, 3, mitoyens=())
        self.assertFalse(any(p["piece"] == "Mur_Uni" for p in seule))
        for lacet in (0.0, 90.0, 180.0, 270.0):
            self.assertTrue(any(p["lacet"] == lacet and p["piece"] == "Mansart" for p in seule), lacet)

    def test_hauteur_et_sol(self):
        PI = self.PI
        self.assertAlmostEqual(PI.hauteur(3), 3 * IM.ETAGE + 0.24 + 2.27, places=3)
        pieces = PI.assembler(12.0, 9.0, 3, sol=4.0, socle=1.2, perron=True)
        toit = next(p for p in pieces if p["piece"] == "Toit_Zinc")
        self.assertAlmostEqual(toit["z"], 4.0 + PI.hauteur(3), places=3)
        socles = [p for p in pieces if p["piece"] == "Pierre_Socle"]
        self.assertTrue(socles)
        for p in socles:                                     # le soubassement descend plus bas que ce qu'on montre
            self.assertLess(p["z"], 4.0 - 1.2)
            self.assertAlmostEqual(p["z"] + 1.8 * p["ez"], 4.0, places=2)
        self.assertEqual(sum(1 for p in pieces if p["piece"] == "Perron"), 1)

    def test_sur_pente(self):
        """Rue de S9 (VIEILLE_VILLE_004 : 8,5 % en moyenne, 11,8 % au plus fort), dans les deux sens et pour toutes les
        largeurs : le sol de la maison reste au-dessus du trottoir, le soubassement couvre le bas, et avec des marches le
        pied du perron tombe sur le trottoir."""
        PI = self.PI
        for pente in (0.0, 0.01, 0.05, 0.085, 0.118, -0.085, -0.118, 0.20):
            for L in (6.0, 9.0, 12.0, 15.0, 21.0):
                z0, z1 = 3.0, 3.0 + pente * L
                r = PI.sur_pente(L, z0, z1)
                self.assertGreaterEqual(r["sol"], max(z0, z1), (pente, L))
                self.assertAlmostEqual(r["socle"], r["sol"] - min(z0, z1), places=3)
                if abs(pente) <= 0.118 and L <= 15.0:        # sur une pente : des maisons de 15 m au plus
                    self.assertLessEqual(r["socle"], 2.4, (pente, L))
                pieces = PI.assembler(L, 9.0, 3, **r)
                if r["perron"]:
                    n, ex = PI.travees(L)
                    pied = (r["porte"] + 0.5) * 3.0 * ex - PI.PERRON_PIED
                    z_pied = z0 + (z1 - z0) * max(0.0, min(L, pied)) / L
                    self.assertAlmostEqual(r["sol"] - z_pied, PI.PERRON_H, places=2)
                    self.assertEqual(sum(1 for p in pieces if p["piece"] == "Perron"), 1)
                for p in pieces:
                    if p["piece"] == "Pierre_Socle":
                        self.assertLess(p["z"], min(z0, z1) + 1e-6, (pente, L))
                for p in pieces:                             # jardinières : dessus 0,30 m sous le sol, pied sous le trottoir
                    if p["piece"] == "Jardiniere":
                        self.assertAlmostEqual(p["z"] + 1.5 * p["ez"], r["sol"] - 0.30, places=2)
                        self.assertLess(p["z"], min(z0, z1) + 1e-6, (pente, L))
        avec = PI.assembler(12.0, 9.0, 3, **PI.sur_pente(12.0, 5.0, 6.0))
        self.assertTrue(any(p["piece"] == "Jardiniere" for p in avec))
        self.assertTrue(any(p["piece"] in ("Massif_Hortensias", "Pot_Fleurs") for p in avec))
        self.assertFalse(any(p["piece"] == "Jardiniere" for p in PI.assembler(12.0, 9.0, 3, **PI.sur_pente(12.0, 5.0, 5.1))))
        mur = PI.mur_de_jardin(12.0, 5.0, 6.0)
        self.assertEqual(sum(1 for p in mur if p["piece"] == "Mur_Soutenement"), 4)
        self.assertEqual(sum(1 for p in mur if p["piece"] == "Grille_Fer"), 4)
        for p in mur:
            if p["piece"] == "Mur_Soutenement":             # le mur descend sous le trottoir et dépasse de 1,35 m au moins
                bas = 5.0 + p["x"] / 12.0                    # le trottoir au bout le plus bas du tronçon
                self.assertLess(p["z"], bas)
                self.assertGreaterEqual(p["z"] + 2.25, bas + 1.35)
        self.assertFalse(PI.sur_pente(12.0, 5.0, 5.1)["perron"])
        self.assertTrue(PI.sur_pente(12.0, 5.0, 6.0)["perron"])

    def test_voisines_differentes(self):
        for k in range(12):
            a, b = self.PI.palette_de(k), self.PI.palette_de(k + 1)
            self.assertNotEqual(a[0], b[0])
            self.assertNotEqual(a[1], b[1])

    def test_commerce(self):
        pieces = self.PI.assembler(9.0, 9.0, 2, commerce="Enseigne_Boulangerie")
        noms = [p["piece"] for p in pieces]
        self.assertEqual(noms.count("Pierre_Devanture_Porte"), 1)
        self.assertEqual(noms.count("Pierre_Devanture"), 2)
        self.assertEqual(noms.count("Store"), 2)
        self.assertEqual(noms.count("Enseigne_Boulangerie"), 1)
        self.assertEqual(noms.count("Porte_Vitree"), 2)


DONNEES_CARTE = os.path.join(ES.RACINE, "Data", "VilleNeuve", "Graphe_VilleNeuve.json")


@unittest.skipUnless(os.path.exists(DONNEES_CARTE), "données de la carte absentes")
class RueDeLaCarte(unittest.TestCase):
    """La rue témoin dans la vraie carte (rue_carte.py, consigne §22) : les lots de S9 le long de VIEILLE_VILLE_004."""

    def setUp(self):
        import csv
        import rue_carte as RC
        self.RC = RC
        try:
            self.axe = RC.troncon()
        except StopIteration:
            self.skipTest("la rue VIEILLE_VILLE_004 n'est pas dans le graphe de la carte")
        with open(os.path.join(RC.DONNEES, "Batiments_VilleNeuve.csv"), newline="", encoding="utf-8") as f:
            self.lots = [r for r in csv.DictReader(f) if RC.borde(r, self.axe)]

    def test_la_rue_monte(self):
        pts = self.axe["points"]
        self.assertGreater(abs(pts[0][2] - pts[-1][2]), 10.0)
        z, d = self.RC.projeter(self.axe, pts[3][0], pts[3][1])
        self.assertAlmostEqual(z, pts[3][2], places=2)
        self.assertAlmostEqual(d, 0.0, places=3)

    def test_des_lots_des_deux_cotes(self):
        self.assertGreaterEqual(len(self.lots), 4)

    def test_maisons_reglees_sur_le_trottoir(self):
        """Chaque maison : 9 à 15 m (sauf lot plus court), 3 ou 4 niveaux, façade à la largeur de la rue / 2 + 1,05 m de l'axe
        au moins, sol au-dessus du trottoir à ses deux bouts, soubassement de 2,4 m au plus."""
        RC = self.RC
        vues = 0
        for r in self.lots:
            hl = float(r["longueur_m"]) / 2
            for m in RC.maisons(r, -hl, hl, self.axe):
                vues += 1
                self.assertLessEqual(m["longueur"], 15.0)
                self.assertIn(m["niveaux"] + 1, (3, 4))
                (ox, oy), ex, L = m["origine"], m["ex"], m["longueur"]
                for bout in (0.0, L):
                    z, d = RC.projeter(self.axe, ox + ex[0] * bout, oy + ex[1] * bout)
                    self.assertGreaterEqual(m["reglage"]["sol"], z + RC.BORDURE_M - 1e-6, m["nom"])
                z, d = RC.projeter(self.axe, ox + ex[0] * L / 2, oy + ex[1] * L / 2)
                self.assertGreaterEqual(d, self.axe["largeur"] / 2 + RC.BANDE_M - 0.25, m["nom"])
                self.assertLessEqual(m["reglage"]["socle"], 2.4, m["nom"])
        self.assertGreaterEqual(vues, 8)

    def test_meme_sortie_que_la_carte(self):
        """Le format de facades_kit.pieces_monde : (pièce, (x, y, z) cm, lacet, (ex, ey, ez), mur, accent, salissure) ; les z
        sont ceux de la carte (au-dessus du bas de la rue, sous le toit le plus haut)."""
        RC = self.RC
        r = self.lots[0]
        hl = float(r["longueur_m"]) / 2
        pieces = RC.pieces_monde(r, -hl, hl, self.axe)
        self.assertTrue(pieces)
        bas = min(p[2] for p in self.axe["points"])
        for p in pieces:
            self.assertEqual(len(p), 7)
            self.assertEqual(len(p[1]), 3)
            self.assertGreater(p[1][2], (bas - 4.0) * 100.0)
            self.assertLess(math.hypot(p[1][0] / 100.0 - float(r["x_m"]), p[1][1] / 100.0 - float(r["y_m"])), 40.0)
        self.assertTrue(RC.lampes(r, -hl, hl, self.axe))


class Rue(unittest.TestCase):
    """La rue témoin en pente (rue.py), image cible_3 du créateur."""

    def setUp(self):
        import rue as RU
        self.RU = RU
        self.sc = RU.scene()
        self.maisons = [im for im in self.sc["immeubles"] if "sol" in im]

    def test_maisons_basses(self):
        """Consigne §18 : 3 à 6 niveaux, plus de tours. Ici 2 ou 3 niveaux de pierre et un comble : 3 ou 4 niveaux."""
        for im in self.maisons:
            self.assertIn(im["etages"] + 1, (3, 4, 5, 6))

    def test_marches_au_niveau_du_trottoir(self):
        """Le pied des marches est sur le trottoir et le palier au seuil : six hauteurs de 18 cm."""
        RU = self.RU
        for im in self.maisons:
            if im["porte"] is None:
                continue
            xp = im["porte"] * RU.W + 1.5 - RU.PERRON_PIED
            x = im["x"] + xp if im["lacet"] == 0.0 else im["x"] - xp
            self.assertAlmostEqual(im["sol"] - RU.z_trottoir(x), RU.PERRON_H, places=2)
            self.assertAlmostEqual(RU.PERRON_H / 6, 0.18, places=3)

    def test_soubassement_et_jardinieres_couvrent_la_pente(self):
        """Sous chaque maison, le soubassement descend plus bas que le trottoir, d'un bout à l'autre ; idem les jardinières."""
        RU = self.RU
        for im in self.maisons:
            if im["nom"] == "RUE_FOND":
                continue
            bouts = (im["x"], im["x"] + im["longueur"]) if im["lacet"] == 0.0 else (im["x"] - im["longueur"], im["x"])
            bas = min(RU.z_trottoir(x) for x in bouts)
            self.assertLess(im["sol"] - RU.H_SOCLE, bas, im["nom"])
            for p in im["pieces"]:
                if p["piece"] == "Jardiniere":
                    self.assertLess(p["z"], bas, im["nom"])
                    self.assertAlmostEqual(p["z"] + 1.5 * p["ez"], im["sol"] - 0.30, places=2)

    def test_rangees_sans_trou_ni_chevauchement(self):
        gauche = sorted((im["x"], im["x"] + im["longueur"]) for im in self.maisons if im["nom"].startswith("RUE_G"))
        droite = sorted((im["x"] - im["longueur"], im["x"]) for im in self.maisons if im["nom"].startswith("RUE_D"))
        for rangee in (gauche, droite):
            for (a0, a1), (b0, b1) in zip(rangee, rangee[1:]):
                self.assertAlmostEqual(a1, b0, places=3)
        self.assertAlmostEqual(gauche[-1][1], self.RU.X_BAS, places=3)

    def test_sols_sur_la_pente(self):
        """Chaque tuile de chaussée est posée sur la pente : son bout du bas tombe sur le début de la suivante."""
        RU = self.RU
        sols = next(im for im in self.sc["immeubles"] if im["nom"] == "RUE_SOLS")
        paves = [p for p in sols["pieces"] if p["piece"] == "Sol_Paves" and p["y"] == 0.0]
        self.assertGreater(len(paves), 30)
        a = math.radians(RU.ANGLE)
        for p, q in zip(paves, paves[1:]):
            self.assertAlmostEqual(p["x"] + RU.W * math.cos(a), q["x"], places=3)
            self.assertAlmostEqual(p["z"] - RU.W * math.sin(a), q["z"], places=3)
            self.assertAlmostEqual(p["pente"], RU.ANGLE, places=3)

    def test_piece_tournee_avec_sa_maison(self):
        """Une maison de droite (lacet 180) : ses pièces sont du côté -Y de la rue, façade vers +Y ; dans Unreal, la pièce
        tourne avec la maison (essai.Scene.piece)."""
        im = next(i for i in self.maisons if i["nom"] == "RUE_D0")
        sc = ES.SceneRue()
        p = next(q for q in im["pieces"] if q["piece"] == "Perron")
        pos, lacet, _ = sc.piece(im, p)
        attendu = sc.monde(im["x"] - p["x"], im["y"] - p["y"], p["z"])
        for a, b in zip(pos, attendu):
            self.assertAlmostEqual(a, b, places=3)
        self.assertAlmostEqual((lacet - sc.lacet) % 360.0, 180.0, places=3)
        self.assertLess(im["y"], 0.0)

    def test_chemin_et_vues(self):
        RU = self.RU
        pts = RU.chemin()
        self.assertEqual(len(pts), 8)
        im = next(i for i in self.maisons if i["nom"] == "RUE_G1")
        self.assertAlmostEqual(pts[3][2], im["sol"], places=3)          # le palier
        self.assertEqual([v[0] for v in ES.SceneRue().vues()],
                         ["R1_rue_en_pente", "R2_porte_18", "R3_en_montant", "R4_commerces", "R5_marche"])
        self.assertEqual(len(ES.SceneRue().vues()[0]), 5)               # nom, position, tangage, lacet, soleil doré


@unittest.skipUnless(os.path.exists(KIT), "kit.json absent : lancer kit.py dans Blender")
class Kit(unittest.TestCase):
    def setUp(self):
        with open(KIT, encoding="utf-8") as f:
            self.kit = json.load(f)["pieces"]

    def test_pieces_posees_existent(self):
        for im in IM.temoins():
            for p in im["pieces"]:
                self.assertIn(p["piece"], self.kit)

    def test_budget(self):
        """Pièce de kit : légère (aucune pièce au-dessus de 3 200 triangles) ; 6 500 triangles par famille au plus en moyenne
        (9 familles depuis le 13/11 : l'immeuble du centre et les 8 styles de lieux.STYLES ; le seuil de 25 000 du matin valait
        pour la seule famille du centre)."""
        import lieux as LX
        self.assertLess(max(v["triangles"] for v in self.kit.values()), 3200)
        # + 24 000 pour les 38 pièces de la ville des 8 images (kit_rue.py : pierre à blocs, sols, mobilier, plantes, lointain,
        # devantures, étal, enseignes)
        self.assertLess(sum(v["triangles"] for v in self.kit.values()), 6500 * (len(LX.STYLES) + 1) + 24000)

    def test_pieces_de_la_rue_existent(self):
        import pierre as PI
        import rue as RU
        for im in RU.scene()["immeubles"] + PI.temoins():
            for p in im["pieces"]:
                self.assertIn(p["piece"], self.kit)

    def test_modules_sur_la_grille(self):
        for nom in ("Etage_Fenetre", "Etage_Fenetre_Volets", "Etage_Plein"):
            b = self.kit[nom]["boite"]
            self.assertAlmostEqual(b[0], 0.0, places=2)
            self.assertAlmostEqual(b[3], IM.TRAVEE, places=2)
            self.assertAlmostEqual(b[5] - b[2] if nom == "Etage_Plein" else IM.ETAGE, IM.ETAGE, places=2)

    def test_vitres_notees(self):
        """Les vitres de la devanture sont notées (pour Vitres.csv, la casse)."""
        self.assertTrue(self.kit["RDC_Vitrine"]["vitres"])
        self.assertTrue(self.kit["Etage_Fenetre"]["vitres"])


if __name__ == "__main__":
    unittest.main(verbosity=1)
