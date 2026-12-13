"""Essais des plans des intérieurs et de leur vérificateur (fiche TASKS/TM3i-interieurs.md), sans Blender ni Unreal :

  python -I -B Tools/interieurs/test_interieurs.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disposition as DP  # noqa: E402
import verifier as V  # noqa: E402


def _ko(p):
    res, _, _ = V.verifier(p)
    return [txt for ok, txt in res if not ok]


class Plans(unittest.TestCase):
    def test_tabac_vert(self):
        self.assertEqual(_ko(DP.tabac()), [])
        self.assertEqual(_ko(DP.miroir(DP.tabac())), [])

    def test_passage_trop_etroit_rouge(self):
        """Le passage au bout du comptoir réduit à 1,5 m : le chemin principal de 2 m (C3) doit être refusé."""
        p = DP.tabac()
        bout = p.W / 2 - DP.MUR - 1.5                      # le bout du comptoir à 1,5 m du mur du côté droit
        p.boites = [b._replace(y1=bout) if b.nom in ("COMPTOIR", "DESSUS_COMPTOIR") else b for b in p.boites]
        self.assertTrue(any("chemin principal" in t for t in _ko(p)))

    def test_meuble_dans_le_debattement_rouge(self):
        p = DP.tabac()
        bt = next(b for b in p.battants if b.nom == "BATTANT_ENTREE_G")
        p.boites.append(DP.Boite("GENE", bt.x - 0.6, bt.y - 0.3, 0.0, bt.x - 0.2, bt.y + 0.3, 0.8, "TM3i_Bois", "MEUBLE"))
        self.assertTrue(any("BATTANT_ENTREE_G" in t for t in _ko(p)))

    def test_objectif_gene_rouge(self):
        """Un tabouret devant la caisse : les 1,5 m libres devant l'objectif (accord avec la fouille) doivent manquer."""
        p = DP.tabac()
        caisse = next(r for r in p.reperes if r.nom == "CAISSE")
        p.boites.append(DP.Boite("GENE", caisse.x + 0.7, caisse.y - 0.2, 0.0, caisse.x + 1.0, caisse.y + 0.2, 0.8, "TM3i_Assise",
                                 "MEUBLE"))
        self.assertTrue(any(t.startswith("CAISSE") and "libres devant" in t for t in _ko(p)))

    def test_miroir(self):
        p = DP.tabac()
        m = DP.miroir(p)
        r0 = {r.nom: r for r in p.reperes}
        r1 = {r.nom: r for r in m.reperes}
        self.assertAlmostEqual(r1["CAISSE"].y, -r0["CAISSE"].y)
        self.assertAlmostEqual(r1["CAISSE"].x, r0["CAISSE"].x)
        faces = {o.nom: o.face for o in m.ouvertures}
        self.assertEqual(faces["PORTE_SERVICE"], "ARRIERE")       # à l'arrière depuis le 08/11 : le miroir ne la déplace pas
        self.assertAlmostEqual(next(o for o in m.ouvertures if o.nom == "PORTE_SERVICE").centre,
                               -next(o for o in p.ouvertures if o.nom == "PORTE_SERVICE").centre)
        mm = DP.miroir(m)
        self.assertEqual([(r.nom, r.x, r.y, r.lacet) for r in mm.reperes], [(r.nom, r.x, r.y, r.lacet) for r in p.reperes])

    def test_repere_commun(self):
        """L'entrée est sur la façade avant (x maxi) et regarde la rue (lacet 0) ; la porte de service à l'arrière (x mini),
        tournée vers l'arrière (lacet 180)."""
        p = DP.tabac()
        e = next(r for r in p.reperes if r.nom == "PORTE_ENTREE")
        s = next(r for r in p.reperes if r.nom == "PORTE_SERVICE")
        self.assertGreater(e.x, p.D / 2 - DP.MUR - 1e-6)
        self.assertEqual(e.lacet, 0.0)
        self.assertLess(s.x, -p.D / 2 + DP.MUR + 1e-6)
        self.assertEqual(abs(s.lacet), 180.0)

    def test_bouts_de_facade_libres(self):
        """Les 1,25 m de chaque bout de la façade avant restent pleins : distributeurs muraux de carte-tm3 à 5,35 m du milieu."""
        p = DP.tabac()
        for o in p.ouvertures:
            if o.face == "AVANT":
                self.assertLessEqual(abs(o.centre) + o.largeur / 2, p.W / 2 - 1.25 + 1e-6, o.nom)

    def test_ouvertures_percees(self):
        """Aucun mur au milieu d'une ouverture, à 1 m du sol (porte) ou à 1,5 m (vitrine)."""
        p = DP.tabac()
        for o in p.ouvertures:
            if o.genre == "RIDEAU":
                continue
            if o.face in ("AVANT", "ARRIERE"):
                x = (p.D / 2 if o.face == "AVANT" else -p.D / 2) + (-0.1 if o.face == "AVANT" else 0.1)
                y = o.centre
            else:
                y = (p.W / 2 if o.face == "DROITE" else -p.W / 2) + (-0.1 if o.face == "DROITE" else 0.1)
                x = o.centre
            z = 1.0 if o.allege == 0 else 1.5
            murs = [b.nom for b in p.boites if b.role == "MUR" and b.x0 <= x <= b.x1 and b.y0 <= y <= b.y1 and b.z0 <= z <= b.z1]
            self.assertEqual(murs, [], o.nom)

    def test_arme_cachee_rouge(self):
        """Un étui d'arme posé sous le comptoir ne se voit pas depuis l'entrée : refusé (session commerces, T06c O11)."""
        p = DP.tabac()
        p.reperes = [r._replace(x=r.x + 1.5, z=0.5) if r.nom == "ARME_GERANT" else r for r in p.reperes]
        self.assertTrue(any("ARME_GERANT visible" in t for t in _ko(p)))

    def test_employe_trop_loin_rouge(self):
        """Le comptoir au fond, à plus de 8 m de l'entrée : le bandit ne peut plus tenir l'employé en joue (GAME_DESIGN.md §4,
        07/11)."""
        p = DP.tabac()
        x0, y0, x1, y1 = p.interieur()
        p.reperes = [r._replace(x=x0 + 0.5, y=y1 - 0.5) if r.nom == "COMPTOIR" else r for r in p.reperes]
        self.assertTrue(any("tenu en joue" in t for t in _ko(p)))

    def test_mobilier_des_packs(self):
        """Un objet de pack par tabouret, par table et par suspension ; en miroir, les positions changent de côté et les
        lacets de signe ; chaque maillage existe dans Content."""
        p = DP.tabac()
        m0 = {m.nom: m for m in DP.mobilier(p)}
        m1 = {m.nom: m for m in DP.mobilier(DP.miroir(p))}
        tabourets = [b for b in p.boites if b.nom.startswith("TABOURET_")]
        self.assertEqual(len([n for n in m0 if n.startswith("TABOURET_")]), len(tabourets))
        self.assertFalse([n for n in m0 if n.startswith(("TABLE_", "CHAISE_", "SUSPENSION_"))])   # trop grands (relevé du 07/11)
        self.assertAlmostEqual(m1["CAISSE"].y, -m0["CAISSE"].y)
        self.assertAlmostEqual(m1["CAMERA"].lacet, -m0["CAMERA"].lacet)
        self.assertGreater(m0["CAISSE"].dz, 0.5)          # la caisse et son écran forment une seule place (61 cm)
        for m in m0.values():
            self.assertTrue(os.path.exists(DP.chemin_uasset(m.maillage)), m.maillage)

    def test_objet_trop_grand_rouge(self):
        """Une place réduite de 20 cm : l'objet du pack n'y tient plus à 10 cm près (C19, tailles réelles du 07/11)."""
        p = DP.tabac()
        p.boites = [b._replace(x1=b.x1 - 0.2) if b.nom == "CAISSE" else b for b in p.boites]
        self.assertTrue(any(t.startswith("mobilier CAISSE") and "tient" in t for t in _ko(p)))

    def test_ecart_angle(self):
        self.assertEqual(DP.ecart_angle(-90.0, 180.0), -90.0)
        self.assertEqual(DP.ecart_angle(90.0, 180.0), 90.0)
        self.assertEqual(DP.ecart_angle(0.0, -90.0), -90.0)

    def test_tirage_fixe(self):
        self.assertEqual(DP.miroir_du_lieu("TABAC_ESSAI_1"), DP.miroir_du_lieu("TABAC_ESSAI_1"))


if __name__ == "__main__":
    unittest.main(verbosity=1)
