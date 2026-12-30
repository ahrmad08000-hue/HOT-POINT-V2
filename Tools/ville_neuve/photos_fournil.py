"""DA5 : photos en jeu de la grande boutique témoin, à hauteur des yeux (même mécanisme que photos_jeu.py).
  python -I Tools/ville_neuve/photos_fournil.py
Photos : Saved/Claude/DA5/photos/*.png."""
import os
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import fournil as F  # noqa: E402
import photos_jeu as J  # noqa: E402

# nom, d'où (x, d, hauteur des yeux), vers (x, d, hauteur) dans le repère de la boutique
VUES = (("F1_rue", (3.0, -13.0, 1.7), (3.0, 3.0, 2.2)),
        ("F2_angle", (-10.0, -8.0, 1.7), (0.0, 4.0, 2.2)),
        ("F3_porte", (7.97, 0.7, 1.65), (-3.0, 8.5, 1.2)),
        ("F4_pan", (-0.9, 2.0, 1.65), (7.8, 7.0, 1.2)),
        ("F5_salle", (-4.6, 5.0, 1.65), (8.0, 5.0, 1.4)),
        ("F6_arriere", (8.6, 8.2, 1.65), (8.6, 12.6, 0.9)),
        ("F7_cour", (13.5, 17.5, 1.7), (6.5, 12.9, 1.4)),
        ("F8_passage", (11.0, -5.0, 1.7), (12.2, 13.0, 1.5)),
        ("G1_four", (-1.6, 4.6, 1.65), (-3.7, 9.2, 1.1)),
        ("G2_vitrine", (5.9, 4.0, 1.65), (8.4, 4.6, 0.9)),
        ("G3_rayons", (1.4, 7.0, 1.65), (2.4, 10.4, 1.4)))


def vues(plan):
    def monde(x, d, z):
        wx, wy = F.monde(x, d)
        return (wx, wy, F.Z + z)

    return [(nom,) + J.vise(monde(*de), monde(*vers)) for nom, de, vers in VUES]


J.vues = vues
# la hauteur vraie de la caméra, notée dans le journal de chaque photo
J.SCRIPT = J.SCRIPT.replace('''        cmd(monde, 'HighResShot''',
                            '''        unreal.log_warning("FOURNIL camera %%s %%s" %% (nom, pc.player_camera_manager.get_camera_location()))
        cmd(monde, 'HighResShot''', 1)
assert "FOURNIL camera" in J.SCRIPT
# les yeux du joueur sont 68 cm au-dessus de lui et non 160 (mesuré le 29/12 : les vues sortaient à 90 cm du sol)
assert "YEUX_CM = 160.0" in J.SCRIPT
J.SCRIPT = J.SCRIPT.replace("YEUX_CM = 160.0", "YEUX_CM = 68.0")
J.DOSSIER = os.path.join(J.RACINE, "Saved", "Claude", "DA5", "photos")
sys.argv = [sys.argv[0], ",".join(n[:2] for n, _, _ in VUES)]
sys.exit(J.main())
