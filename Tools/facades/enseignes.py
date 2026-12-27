"""TG7 (27/12) : six enseignes de métier en fer forgé, perpendiculaires au mur (avant : un seul disque « soleil » répété sur chaque boutique).
Pièces du kit (SM_FAC_Enseigne_Fer_0 à 5) : pivot sur le mur, au pied de la façade ; la rue vers -Y ; plaque dans le plan Y-Z.
  FAC_SEULES="Enseigne_Fer_0,…" blender.exe -b --factory-startup --python Tools/facades/kit.py -- fbx      Posées par HotPointCiel.cpp."""
import math

from mathutils import Matrix

# un métier par boutique (l'étalage dit lequel) ; noms inventés ; ordre : café, livres, fleurs, disques, céramique, pâtisserie
NOMS = (("CAFÉ DU COURS", "LE PETIT ZINC", "TORRÉFACTION", "CAFÉ DES HALLES"), ("LES PAGES", "LIBRAIRIE DU PORT", "L'ENCRE BLEUE", "LE MARQUE-PAGE"),
        ("PIVOINE", "FLEURS DU MIDI", "LE MIMOSA", "LA SERRE"), ("SILLON", "33 TOURS", "LA FACE B", "LE DIAMANT"),
        ("ARGILE", "TERRE ET FEU", "LE TOUR DE POTIER", "FAÏENCES"), ("SUCRE D'OR", "MAISON AMANDINE", "LA BRIOCHE", "DOUCEURS DU SUD"))
Y, Z = -1.02, 3.58            # centre de la plaque


def pieces(K):
    H = K.hexa
    CREME, OR, FER = H("#EFE4CB"), H("#C9A24E"), K.FER

    def rond(p, r, x, c, y=Y, z=Z, r2=None, n=28, **k):
        for s in (-1, 1):
            p.cylindre((s * x, y, z), r, 0.02, c, axe="x", rayon2=r2, n=n, ao=False, **k)

    def bloc(p, y0, z0, y1, z1, x, c, a=0.0, effile=None, **k):
        """Le même relief sur les deux faces ; a : rotation dans le plan de la plaque (degrés)."""
        for s in (-1, 1):
            m = Matrix.Translation((0, Y + (y0 + y1) / 2, Z + (z0 + z1) / 2)) @ Matrix.Rotation(math.radians(a), 4, "X")
            x0, x1 = sorted((s * (x - 0.018), s * x))
            p.boite(x0, -(y1 - y0) / 2, -(z1 - z0) / 2, x1, (y1 - y0) / 2, (z1 - z0) / 2, c, rug=0.5, ch=0.006, seg=1, ao=False, mat=m, **k)

    def fabrique(k):
        def f():
            p = K.Piece(f"Enseigne_Fer_{k}")
            g = dict(rug=0.45, metal=0.3, ch=0.006, seg=1, ao=False)
            p.boite(-0.09, -0.03, 3.93, 0.09, 0.0, 4.27, FER, **g)                      # platine
            p.boite(-0.02, -1.52, 4.12, 0.02, 0.0, 4.16, FER, **g)                      # bras
            for i in range(10):                                                         # jambe de force en volute
                a0, a1 = [math.radians(90 * j / 10) for j in (i, i + 1)]
                y0, z0 = -0.62 * math.sin(a0), 3.50 + 0.62 * (1 - math.cos(a0)) + 0.0
                y1, z1 = -0.62 * math.sin(a1), 3.50 + 0.62 * (1 - math.cos(a1))
                l = math.hypot(y1 - y0, z1 - z0)
                m = Matrix.Translation((0, (y0 + y1) / 2, (z0 + z1) / 2)) @ Matrix.Rotation(math.atan2(z1 - z0, y1 - y0), 4, "X")
                p.boite(-0.013, -l / 2 - 0.004, -0.013, 0.013, l / 2 + 0.004, 0.013, FER, mat=m, **g)
            p.cylindre((0, -1.54, 4.14), 0.045, 0.05, OR, axe="x", n=14, rug=0.35, metal=0.4, ao=False)
            for y in (Y - 0.22, Y + 0.22):                                              # deux anneaux
                p.boite(-0.008, y - 0.008, Z + 0.30, 0.008, y + 0.008, 4.13, FER, **g)
            fond = [H("#1F4A42"), H("#22344F"), H("#7A2B34"), H("#2B2A2C"), H("#B9813A"), H("#3F6E73")][k]
            if k in (0, 3, 5):                                                          # plaque ronde
                rond(p, 0.40, 0.012, OR, rug=0.4, metal=0.35)
                rond(p, 0.365, 0.020, fond, rug=0.5)
            else:                                                                       # plaque rectangulaire à cadre
                p.boite(-0.022, Y - 0.38, Z - 0.42, 0.022, Y + 0.38, Z + 0.40, OR, rug=0.4, metal=0.35, ch=0.02, seg=2, ao=False)
                p.boite(-0.030, Y - 0.345, Z - 0.385, 0.030, Y + 0.345, Z + 0.365, fond, rug=0.5, ch=0.02, seg=2, ao=False)
            x = 0.052 if k in (1, 2, 4) else 0.046
            if k == 0:                                                                  # une tasse fumante
                bloc(p, -0.15, -0.13, 0.11, 0.06, x, CREME)
                bloc(p, -0.11, -0.17, 0.07, -0.12, x, CREME)
                bloc(p, -0.21, -0.215, 0.17, -0.185, x, CREME)
                for a, b, c, d in ((0.11, 0.02, 0.19, 0.045), (0.165, -0.06, 0.19, 0.04), (0.10, -0.075, 0.18, -0.05)):
                    bloc(p, a, b, c, d, x, CREME)
                for y, a in ((-0.09, 14), (-0.02, -14), (0.05, 14)):
                    bloc(p, y - 0.011, 0.10, y + 0.011, 0.23, x, OR, a=a)
            elif k == 1:                                                                # un livre ouvert
                bloc(p, -0.27, -0.14, -0.005, 0.15, x, CREME, a=7)
                bloc(p, 0.005, -0.14, 0.27, 0.15, x, CREME, a=-7)
                for i in range(4):
                    z = 0.08 - 0.055 * i
                    bloc(p, -0.22, z, -0.05, z + 0.014, x + 0.004, fond, a=7)
                    bloc(p, 0.05, z, 0.22, z + 0.014, x + 0.004, fond, a=-7)
                bloc(p, -0.20, -0.29, 0.20, -0.265, x, OR)
            elif k == 2:                                                                # une fleur
                for i in range(6):
                    a = math.pi * i / 3
                    rond(p, 0.082, x - 0.012, CREME, y=Y + 0.115 * math.cos(a), z=Z + 0.10 + 0.115 * math.sin(a), n=14, rug=0.5)
                rond(p, 0.068, x - 0.004, OR, z=Z + 0.10, n=14, rug=0.45)
                bloc(p, -0.012, -0.31, 0.012, -0.05, x, H("#8FB06A"))
                bloc(p, 0.01, -0.22, 0.15, -0.16, x, H("#8FB06A"), a=32)
                bloc(p, -0.15, -0.25, -0.01, -0.19, x, H("#8FB06A"), a=-32)
            elif k == 3:                                                                # un disque
                for r, c in ((0.33, H("#141416")), (0.255, H("#2A2A2E")), (0.248, H("#141416")), (0.185, H("#2A2A2E")), (0.178, H("#141416")), (0.115, H("#C4553A")), (0.022, CREME)):
                    rond(p, r, x - 0.03 + 0.004 * (7 - 20 * r), c, n=26, rug=0.35)
            elif k == 4:                                                                # un vase
                for z0, z1, l0, l1 in ((-0.27, -0.24, 0.10, 0.10), (-0.24, -0.08, 0.10, 0.20), (-0.08, 0.06, 0.20, 0.17), (0.06, 0.16, 0.17, 0.075), (0.16, 0.24, 0.075, 0.075), (0.24, 0.275, 0.12, 0.12)):
                    n = 5
                    for i in range(n):
                        u = (i + 0.5) / n
                        l = l0 + (l1 - l0) * u
                        bloc(p, -l, z0 + (z1 - z0) * i / n, l, z0 + (z1 - z0) * (i + 1) / n + 0.002, x, CREME if not -0.02 < z0 + (z1 - z0) * u < 0.03 else H("#2F5D63"))
            else:                                                                       # une part de gâteau
                bloc(p, -0.17, -0.20, 0.17, -0.02, x, H("#E3B27A"))
                for i in range(5):
                    bloc(p, -0.155 + 0.072 * i, -0.195, -0.135 + 0.072 * i, -0.025, x + 0.004, H("#B97F48"))
                for y, z, r, c in ((-0.10, 0.02, 0.095, CREME), (0.10, 0.02, 0.095, CREME), (0.0, 0.05, 0.11, CREME), (0.0, 0.14, 0.075, CREME)):
                    rond(p, r, x - 0.012, c, y=Y + y, z=Z + z, n=18, rug=0.5)
                rond(p, 0.042, x - 0.002, H("#B02A35"), z=Z + 0.225, n=14, rug=0.3)
            return p
        return f
    def nom(t, v):
        def f():
            p = K.Piece(f"Nom_{t}{v}")
            p.texte(NOMS[t][v], 0.40 if len(NOMS[t][v]) < 12 else 0.34, H("#26303C"), 0.02)
            return p
        return f
    return [fabrique(k) for k in range(6)] + [nom(t, v) for t in range(6) for v in range(4)]
