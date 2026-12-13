"""Tests hors éditeur du contrôle structurel des banques Hot Point."""
from pathlib import Path
import struct
import tempfile
import unittest

from verifier_banques import verifier


def segment(genre):
    return struct.pack("<H", len(genre)) + genre + struct.pack("<BfH1sIh", 0, 900., 1, b"x", 1, 0)


class TestsBanques(unittest.TestCase):
    def test_controle(self):
        debut = struct.pack("<4sIII", b"HPSB", 1, 44100, 2)
        moteur = segment(b"MOTEUR")
        banque = debut + moteur + segment(b"ECHAPPEMENT")
        with tempfile.TemporaryDirectory() as dossier:
            fichier = Path(dossier) / "car_001.hpbank"
            fichier.write_bytes(banque)
            self.assertEqual(verifier(fichier), 2)
            for cas, donnees in [
                ("troncature", banque[:-1]), ("surplus", banque+b"x"),
                ("voix manquante", debut + moteur*2), ("entête", b"XXXX"+banque[4:]),
                ("vide", b"")
            ]:
                with self.subTest(cas=cas):
                    fichier.write_bytes(donnees)
                    with self.assertRaises((ValueError, struct.error)):
                        verifier(fichier)


if __name__ == "__main__":
    unittest.main()
