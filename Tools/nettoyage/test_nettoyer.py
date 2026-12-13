"""Essais unitaires de nettoyer_pack.py : le motif d'essai est fabriqué ici, le vrai mot n'est jamais écrit."""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nettoyer_pack as n

MOT = "zzmotzz"


class T(unittest.TestCase):
    def setUp(self):
        self.m = n.Motifs([MOT])
        self.d = tempfile.mkdtemp()

    def ecrire(self, nom, contenu):
        p = os.path.join(self.d, nom)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "wb") as f:
            f.write(contenu)
        return p

    def test_url_supprime_sans_lecture(self):
        p = self.ecrire("More Assets.url", b"[InternetShortcut]\nURL=http://x/" + MOT.encode())
        r = n.passer([self.d], self.m)
        self.assertFalse(os.path.exists(p))
        self.assertEqual(len(r["url_supprimes"]), 1)

    def test_texte_liste_puis_corrige(self):
        p = self.ecrire("a.txt", ("ligne1\nvoir http://%s.com/x ici\nhttp://%s.org\nfin\n" % (MOT, MOT)).encode())
        r = n.passer([self.d], self.m)
        self.assertEqual(r["texte"], [p])
        self.assertIn(MOT.encode(), open(p, "rb").read())
        n.passer([self.d], self.m, corriger=True)
        t = open(p, "rb").read().decode()
        self.assertNotIn(MOT, t)
        self.assertEqual(t, "ligne1\nvoir ici\nfin\n")
        self.assertEqual(n.passer([self.d], self.m)["texte"], [])

    def test_casse_et_crlf(self):
        p = self.ecrire("b.cfg", ("x=1\r\nA %s B\r\n" % MOT.upper()).encode())
        n.passer([self.d], self.m, corriger=True)
        self.assertEqual(open(p, "rb").read(), b"x=1\r\nA B\r\n")

    def test_utf16(self):
        p = self.ecrire("c.log", ("ok\n%s\n" % MOT).encode("utf-16"))
        n.passer([self.d], self.m, corriger=True)
        self.assertNotIn(MOT, open(p, "rb").read().decode("utf-16"))

    def test_uasset_liste_sans_modifier(self):
        for variante, nom in ((MOT.encode(), "a.uasset"), (MOT.encode("utf-16-le"), "b.umap")):
            p = self.ecrire(nom, b"\x01\x02\x00\x00" + variante + b"\x00\x00")
            avant = open(p, "rb").read()
            r = n.passer([self.d], self.m, corriger=True)
            self.assertIn(p, r["binaires"])
            self.assertEqual(open(p, "rb").read(), avant)

    def test_uasset_propre(self):
        self.ecrire("p.uasset", b"\x00\x01rien\x00")
        self.assertEqual(n.passer([self.d], self.m)["binaires"], [])

    def test_noms_renommes(self):
        p = self.ecrire("sous%s/f_%s.png" % (MOT, MOT), b"\x89PNG\x00")
        r = n.passer([self.d], self.m)
        self.assertTrue(len(r["noms"]) >= 2)
        n.passer([self.d], self.m, corriger=True)
        self.assertEqual(n.passer([self.d], self.m)["noms"], [])
        self.assertFalse(os.path.exists(p))

    def test_masque_rapport(self):
        self.assertNotIn(MOT, self.m.masque("a/%s/b" % MOT))

    def test_binaire_non_ue_ignore(self):
        self.ecrire("x.png", b"\x89PNG\x00\x00" + MOT.encode())
        self.assertEqual(n.passer([self.d], self.m)["texte"], [])


if __name__ == "__main__":
    unittest.main()
