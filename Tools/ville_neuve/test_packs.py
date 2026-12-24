"""Essais de packs.py et de Data/VilleNeuve/Packs.csv (S9 decor-ville, 11/11). python -I -B Tools/ville_neuve/test_packs.py"""
import csv
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import packs as PK  # noqa: E402

RACINE = PK.RACINE
CASSABLES = os.path.join(RACINE, "Data", "VilleNeuve", "Cassables.csv")


def _sur_disque(maillage):
    """/Game/X/Y/SM_Z -> Content/X/Y/SM_Z.uasset existe."""
    return os.path.exists(os.path.join(RACINE, "Content", *maillage[len("/Game/"):].split("/")) + ".uasset")


class Packs(unittest.TestCase):
    def setUp(self):
        self.p = PK.lire()

    def test_le_tableau_se_lit(self):
        self.assertIn("VN_Mob_Abribus", self.p)
        self.assertEqual(len(self.p["VN_Mob_Abribus"]), 2)
        self.assertEqual(len([n for n in self.p if n.startswith("VN_Pack_Conteneur_")]), 7)

    def test_chaque_maillage_existe_sur_ce_pc(self):
        manquants = [v["maillage"] for vs in self.p.values() for v in vs if v["maillage"] and not _sur_disque(v["maillage"])]
        self.assertEqual(manquants, [])

    @unittest.skipUnless(os.path.isdir(os.path.join(RACINE, "Saved", "Claude", "S9", "sources")),
                         "sources du 11/11 absentes de ce PC : elles ne servent qu'à refaire l'import, les modèles importés sont vérifiés plus haut")
    def test_chaque_fbx_fourni_existe(self):
        manquants = [v["fab_fbx"] for vs in self.p.values() for v in vs
                     if v["fab_fbx"] and not os.path.exists(os.path.join(RACINE, v["fab_fbx"]))]
        self.assertEqual(manquants, [], "lancer Tools/ville_neuve/preparer_s9.py")

    def test_un_fbx_fourni_a_une_taille_voulue(self):
        for nom, vs in self.p.items():
            for v in vs:
                if v["fab_fbx"]:
                    self.assertTrue(v["taille_m"] > 0 or v["hauteur_m"] > 0, nom)

    def test_le_tirage_est_stable_et_suit_les_parts(self):
        vs = self.p["VN_Mob_Arceau_velo"]                    # parts 2 et 1
        tirages = [PK.choisir(vs, x * 1.7, x * 0.9) for x in range(3000)]
        self.assertEqual(tirages, [PK.choisir(vs, x * 1.7, x * 0.9) for x in range(3000)])
        part = tirages.count(0) / len(tirages)
        self.assertAlmostEqual(part, 2 / 3, delta=0.05)

    def test_repartir_applique_lacet_et_echelle(self):
        vs = self.p["VN_Mob_Lampadaire_moderne"]
        par = PK.repartir([(1.0, 2.0, 0.1, 30.0, 1.0)], vs)
        self.assertEqual(par[0], [(1.0, 2.0, 0.1, 30.0 + vs[0]["lacet"], vs[0]["echelle"])])

    def test_chaque_maillage_pose_est_connu_de_la_casse(self):
        """Ce qui est posé dans la rue (mobilier, arbres) doit être cassable, sauf ce qu'on traverse (herbes, buissons) ; les objets
        fournis du port sont solides."""
        with open(CASSABLES, encoding="utf-8") as f:
            connus = {m for l in csv.DictReader(f) for m in (l.get("maillages") or "").split("|") if m}
        oublies = [PK.nom_court(v["maillage"]) for n, vs in self.p.items() if n.startswith(("VN_Mob_", "VN_Arbre_"))
                   for v in vs if v["maillage"] and v["collision"] != "traverse" and PK.nom_court(v["maillage"]) not in connus]
        self.assertEqual(oublies, [])

    def test_un_nom_court_n_appartient_qu_a_un_maillage(self):
        """La casse reconnaît un maillage à son nom court : deux maillages de même nom dans deux dossiers seraient confondus."""
        vus = {}
        for vs in self.p.values():
            for v in vs:
                if v["maillage"]:
                    vus.setdefault(PK.nom_court(v["maillage"]), set()).add(v["maillage"])
        self.assertEqual({k: s for k, s in vus.items() if len(s) > 1}, {})


if __name__ == "__main__":
    unittest.main(verbosity=1)
