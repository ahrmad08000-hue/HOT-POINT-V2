"""TG7 (27/12) : l'Arc de la place de l'Arc, sculpté (avant : cinq boîtes blanches au bout de la plus belle avenue). Il enveloppe l'ancien
volume cuit (22 x 12 x 26 m, passage de 8 m) : mêmes piles, même passage, rien ne change pour la conduite ni pour la police.
Modèles d'ordonnance : porte royale de Marseille et arcs français du XVIIIe et XIXe siècles ; inscription inventée.
Pièce du kit (SM_FAC_Arc_Place), pivot au centre, au sol ; le passage le long de Y.   FAC_SEULES=Arc_Place … kit.py -- fbx
Pose : Tools/ville_neuve/poser_arc.py."""
import math

from mathutils import Matrix, Vector

DX, DY, RP, NAIS = 11.2, 6.2, 3.85, 11.4       # demi-largeur, demi-profondeur, demi-passage, naissance de l'arc
HE_, HA = 15.9, 18.3                            # dessous et dessus de l'entablement


def pieces(K):
    H = K.hexa
    CLAIR, PIERRE, CREUX, BRONZE = H("#E9DFC9"), H("#DCCFB4"), H("#B9AA8C"), H("#4C6A5C")

    def tourner(p, deb_v, deb_f, mat):
        """Recopie tout ce qui a été bâti depuis (deb_v, deb_f), tourné par `mat`."""
        v, f, a = p.v[deb_v:], p.f[deb_f:], p.a[deb_f:]
        base = len(p.v)
        p.v += [tuple(mat @ Vector(q)) for q in v]
        p.f += [tuple(base + i - deb_v for i in g) for g in f]
        p.a += [dict(e) for e in a]

    def colonne(p, x, y, z0, z1, r):
        k = dict(rug=0.75, ao=True)
        p.boite(x - r * 1.45, y - r * 1.45, z0, x + r * 1.45, y + r * 1.45, z0 + 0.28, CLAIR, rug=0.75, ch=0.03)
        p.cylindre((x, y, z0 + 0.40), r * 1.38, 0.24, CLAIR, n=28, **k)
        p.cylindre((x, y, z0 + 0.60), r * 1.16, 0.16, CREUX, n=28, **k)
        p.cylindre((x, y, z0 + 0.76), r * 1.26, 0.16, CLAIR, n=28, **k)
        zc = z1 - 1.45
        p.cylindre((x, y, (z0 + 0.84 + zc) / 2), r, zc - z0 - 0.84, PIERRE, rayon2=r * 0.86, n=32, **k)
        for i in range(16):                                    # cannelures : des listels en relief qui accrochent la lumière
            t = 2 * math.pi * i / 16
            m = Matrix.Translation((x, y, 0)) @ Matrix.Rotation(t, 4, "Z")
            p.boite(r * 0.90, -0.045, z0 + 1.0, r * 1.035, 0.045, zc - 0.15, CLAIR, rug=0.75, ch=0.015, seg=1, mat=m, effile=None)
        p.cylindre((x, y, zc + 0.05), r * 0.98, 0.10, CLAIR, n=28, **k)
        for etage, (h, ra, n) in enumerate(((0.42, 1.02, 8), (0.86, 1.14, 8))):          # deux rangs de feuilles
            for i in range(n):
                t = 2 * math.pi * (i + 0.5 * etage) / n
                m = Matrix.Translation((x, y, zc + 0.10 + 0.36 * etage)) @ Matrix.Rotation(t, 4, "Z") @ Matrix.Rotation(math.radians(14), 4, "Y")
                p.boite(r * 0.74 * ra, -0.15, 0.0, r * 0.98 * ra, 0.15, 0.52, CLAIR, rug=0.75, ch=0.05, seg=2, mat=m, effile=None)
        p.cylindre((x, y, zc + 0.62), r * 0.86, 1.05, CREUX, rayon2=r * 1.15, n=24, **k)
        for sx in (-1, 1):                                      # volutes d'angle
            for sy in (-1, 1):
                p.cylindre((x + sx * r * 0.98, y + sy * r * 0.98, zc + 1.02), 0.16, 0.2, CLAIR, axe="x", n=14, **k)
        p.boite(x - r * 1.36, y - r * 1.36, zc + 1.18, x + r * 1.36, y + r * 1.36, z1, CLAIR, rug=0.75, ch=0.04)

    def moulure(p, z, saillies, demi_x, y, retour=True):
        """Une suite de bandeaux superposés, sur la face -Y ; saillies : [(avancée, hauteur)]."""
        for s, h in saillies:
            p.boite(-demi_x - s, y - s, z, demi_x + s, y + 0.4, z + h, CLAIR, rug=0.75, ch=min(0.05, h * 0.3))
            z += h
        return z

    def bas_relief(p, x0, x1, z0, z1, y, graine):
        """Panneau encadré : trophée d'armes stylisé (bouclier, faisceau, rameaux)."""
        p.boite(x0, y - 0.10, z0, x1, y + 0.02, z1, CREUX, rug=0.8, ch=0.02)
        for a, b, c, d in ((x0 - 0.14, z0 - 0.14, x1 + 0.14, z0), (x0 - 0.14, z1, x1 + 0.14, z1 + 0.14), (x0 - 0.14, z0, x0, z1), (x1, z0, x1 + 0.14, z1)):
            p.boite(a, y - 0.22, b, c, y + 0.02, d, CLAIR, rug=0.75, ch=0.04)
        m, zm = (x0 + x1) / 2, (z0 + z1) / 2
        e = min(x1 - x0, z1 - z0) / 2
        for r, h, c in ((0.62, 0.16, CLAIR), (0.52, 0.22, PIERRE), (0.20, 0.32, CLAIR)):
            p.cylindre((m, y - 0.10 - h / 2, zm + 0.15 * e), r * e, h, c, axe="y", n=30, rug=0.75)
        for s in (-1, 1):
            for k in range(3):                                  # hampes croisées derrière le bouclier
                a = math.radians(s * (26 + 13 * k))
                mt = Matrix.Translation((m, y - 0.13, zm)) @ Matrix.Rotation(a, 4, "Y")
                L = min((z1 - z0) / 2 - 0.12, (x1 - x0) / 2 / max(0.3, abs(math.sin(a))) - 0.12)
                p.boite(-0.05, -0.05, -L, 0.05, 0.05, L, CLAIR, rug=0.75, ch=0.02, seg=1, mat=mt)
                p.boite(-0.11, -0.055, L - 0.30, 0.11, 0.055, L, CLAIR, rug=0.75, ch=0.02, seg=1, mat=mt, effile=(1.0, 0.2))
            for k in range(8):                                  # un rameau de laurier de chaque côté, en bas
                t = k / 7
                cx, cz = m + s * (0.10 + 0.80 * e * math.sin(t * 1.35)), z0 + 0.22 + 0.62 * e * (1 - math.cos(t * 1.35)) * 1.3
                mt = Matrix.Translation((cx, y - 0.13, cz)) @ Matrix.Rotation(s * (1.1 - 0.9 * t), 4, "Y")
                p.boite(-0.065, -0.05, -0.02, 0.065, 0.05, 0.34, CLAIR, rug=0.75, ch=0.03, seg=1, mat=mt, effile=(0.9, 0.25))

    def arc():
        p = K.Piece("Arc_Place")
        p.ponderer = True
        # ------------------------------------------------ une grande face (-Y), puis recopiée derrière
        y = -DY
        for s in (-1, 1):
            x0, x1 = sorted((s * RP, s * DX))
            for za, zb, c in ((2.3, HE_, PIERRE),):
                n = 12
                for k in range(n):                              # assises à refends
                    h = (zb - za) / n
                    p.boite(x0, y, za + k * h + 0.012, x1, y + 0.5, za + (k + 1) * h - 0.012, c, rug=0.8, ch=0.025, seg=1)
            p.quad([(x0, y + 0.03, 2.2), (x1, y + 0.03, 2.2), (x1, y + 0.03, HE_), (x0, y + 0.03, HE_)], CREUX, (0, -50, 5), rug=0.85)
        N = 26                                                   # tympan au-dessus de l'arc, et voussoirs
        for i in range(N):
            a0, a1 = math.pi * i / N, math.pi * (i + 1) / N
            p.quad([(RP * math.cos(a0), y, NAIS + RP * math.sin(a0)), (RP * math.cos(a1), y, NAIS + RP * math.sin(a1)),
                    (RP * math.cos(a1), y, HE_), (RP * math.cos(a0), y, HE_)], PIERRE, (0, -50, 13), rug=0.8)
        V = 17
        for i in range(V):
            t = math.pi * (i + 0.5) / V
            cle = i == V // 2
            mt = Matrix.Translation((0, 0, NAIS)) @ Matrix.Rotation(-t + math.pi / 2, 4, "Y")
            l = RP * math.pi / V / 2 - 0.012
            p.boite(-l, y - (0.42 if cle else 0.16), RP - 0.02, l, y + 0.5, RP + (1.05 if cle else 0.72), CLAIR, rug=0.75, ch=0.04, mat=mt, effile=(1.0, 1.18 if not cle else 1.35))
        for s in (-1, 1):                                        # imposte, renommées en médaillons dans les écoinçons
            x0, x1 = sorted((s * (RP - 0.16), s * (RP + 0.85)))
            p.boite(x0, y - 0.20, NAIS - 0.42, x1, y + 0.5, NAIS, CLAIR, rug=0.75, ch=0.05)
            for r, h, c in ((0.80, 0.18, CLAIR), (0.66, 0.10, CREUX), (0.36, 0.22, CLAIR)):
                p.cylindre((s * 4.35, y - h / 2 - 0.02, 14.75), r * 0.82, h, c, axe="y", n=30, rug=0.75)
        for s in (-1, 1):                                        # stylobates et colonnes engagées
            x0, x1 = sorted((s * (RP + 0.02), s * (DX + 0.02)))
            p.boite(x0 - 0.05, y - 1.32, 0.0, x1 + 0.05, y + 0.5, 0.45, K.SOCLE, rug=0.8, ch=0.05)
            p.boite(x0, y - 1.18, 0.45, x1, y + 0.5, 1.98, PIERRE, rug=0.8, ch=0.03)
            p.boite(x0 - 0.10, y - 1.34, 1.98, x1 + 0.10, y + 0.5, 2.30, CLAIR, rug=0.75, ch=0.07)
            p.boite(x0 + 0.9, y - 1.26, 0.75, x1 - 0.9, y - 1.0, 1.70, CLAIR, rug=0.75, ch=0.03)
            for x in (s * 5.15, s * 10.15):
                colonne(p, x, y - 0.42, 2.30, HE_, 0.56)
            m = s * 7.65
            bas_relief(p, m - 1.45, m + 1.45, 3.7, 8.3, y, 1)
            p.boite(m - 1.75, y - 0.30, 9.2, m + 1.75, y + 0.02, 9.5, CLAIR, rug=0.75, ch=0.05)
            for r, h, c in ((1.42, 0.16, CLAIR), (1.22, 0.10, CREUX), (0.95, 0.20, PIERRE), (0.40, 0.34, CLAIR)):
                p.cylindre((m, y - h / 2 - 0.01, 12.1), r, h, c, axe="y", n=36, rug=0.75)
            for k in range(20):                                  # couronne de laurier
                t = 2 * math.pi * k / 20
                mt = Matrix.Translation((m + 1.08 * math.cos(t), y - 0.16, 12.1 + 1.08 * math.sin(t))) @ Matrix.Rotation(-t + 0.45, 4, "Y")
                p.boite(-0.09, -0.06, -0.20, 0.09, 0.06, 0.20, CLAIR, rug=0.75, ch=0.03, seg=1, mat=mt, effile=(0.4, 1.0))
        # entablement : architrave, frise à triglyphes, corniche à modillons ; ressaut au droit des colonnes
        z = moulure(p, HE_, ((0.10, 0.26), (0.16, 0.26), (0.24, 0.14)), DX, y)
        p.boite(-DX - 0.05, y - 0.05, z, DX + 0.05, y + 0.5, z + 0.86, PIERRE, rug=0.8, ch=0.02)
        for k in range(23):
            x = -DX + 0.25 + (2 * DX - 0.5) * k / 22
            for d in (-0.13, 0.0, 0.13):
                p.boite(x + d - 0.045, y - 0.13, z + 0.04, x + d + 0.045, y, z + 0.80, CLAIR, rug=0.75, ch=0.018, seg=1)
        z += 0.86
        for k in range(38):
            x = -DX - 0.2 + (2 * DX + 0.4) * (k + 0.5) / 38
            p.boite(x - 0.12, y - 0.72, z, x + 0.12, y, z + 0.24, CLAIR, rug=0.75, ch=0.03, seg=1)
        z = moulure(p, z + 0.24, ((0.86, 0.22), (1.0, 0.16), (1.08, 0.26)), DX, y)
        for s in (-1, 1):
            for x in (s * 5.15, s * 10.15):
                p.boite(x - 0.86, y - 1.22, HE_, x + 0.86, y, HE_ + 0.66, CLAIR, rug=0.75, ch=0.04)
                p.boite(x - 0.78, y - 1.14, HE_ + 0.66, x + 0.78, y, HE_ + 1.52, PIERRE, rug=0.8, ch=0.03)
                p.boite(x - 1.02, y - 1.72, HE_ + 1.74, x + 1.02, y, z, CLAIR, rug=0.75, ch=0.06)
                # un piédestal et un vase de bronze au-dessus de chaque colonne
                p.boite(x - 0.62, y - 1.16, z, x + 0.62, y + 0.1, z + 1.25, PIERRE, rug=0.8, ch=0.04)
                p.boite(x - 0.72, y - 1.26, z + 1.25, x + 0.72, y + 0.2, z + 1.42, CLAIR, rug=0.75, ch=0.04)
                for z0, r0, r1, h in ((0.0, 0.34, 0.16, 0.16), (0.16, 0.12, 0.12, 0.16), (0.32, 0.20, 0.52, 0.46), (0.78, 0.52, 0.44, 0.30), (1.08, 0.36, 0.50, 0.12), (1.20, 0.26, 0.05, 0.42)):
                    p.cylindre((x, y - 0.55, z + 1.42 + z0 + h / 2), r0, h, BRONZE, rayon2=r1, n=20, rug=0.45, metal=0.35)
        zt = z
        # attique
        p.boite(-DX + 0.2, y + 0.25, zt, DX - 0.2, y + 1.0, 24.9, PIERRE, rug=0.8, ch=0.03)
        p.boite(-DX + 0.05, y + 0.10, zt, DX - 0.05, y + 1.0, zt + 0.55, CLAIR, rug=0.75, ch=0.05)
        for x in (-10.15, -5.15, 5.15, 10.15):
            p.boite(x - 0.62, y + 0.02, zt + 0.5, x + 0.62, y + 0.6, 24.6, CLAIR, rug=0.75, ch=0.04)
        p.boite(-4.15, y + 0.02, 20.0, 4.15, y + 0.5, 24.1, CLAIR, rug=0.75, ch=0.06)
        p.boite(-3.9, y - 0.04, 20.25, 3.9, y + 0.5, 23.85, CREUX, rug=0.8, ch=0.03)
        for mot, zz, h in (("LA VILLE", 22.35, 1.05), ("À CEUX QUI", 21.35, 0.72), ("L'ONT BÂTIE", 20.5, 0.72)):
            v0, f0 = len(p.v), len(p.f)
            p.texte(mot, h, H("#5A4A32"), 0.05)
            for i in range(v0, len(p.v)):
                q = p.v[i]
                p.v[i] = (q[0], q[1] + y - 0.06, q[2] + zz)
        for s in (-1, 1):
            bas_relief(p, s * 7.65 - 1.45, s * 7.65 + 1.45, 20.3, 23.8, y + 0.25, 2)
        moulure(p, 24.6, ((0.12, 0.22), (0.30, 0.22), (0.62, 0.34), (0.70, 0.18)), DX, y)
        demi_v, demi_f = 0, 0
        tourner(p, demi_v, demi_f, Matrix.Rotation(math.pi, 4, "Z"))
        # ------------------------------------------------ petits côtés (±X)
        v1, f1 = len(p.v), len(p.f)
        n = 12
        for k in range(n):
            h = (HE_ - 2.3) / n
            p.boite(DX - 0.5, -DY + 0.01, 2.3 + k * h + 0.012, DX, DY - 0.01, 2.3 + (k + 1) * h - 0.012, PIERRE, rug=0.8, ch=0.025, seg=1)
        p.boite(DX - 0.5, -DY + 0.51, 0.0, DX + 0.07, DY - 0.51, 0.45, K.SOCLE, rug=0.8, ch=0.05)
        p.boite(DX - 0.5, -DY + 0.51, 0.45, DX + 0.02, DY - 0.51, 1.98, PIERRE, rug=0.8, ch=0.03)
        p.boite(DX - 0.5, -DY + 0.51, 1.98, DX + 0.12, DY - 0.51, 2.30, CLAIR, rug=0.75, ch=0.07)
        for yy in (-4.7, 4.7):                                   # pilastres d'angle
            p.boite(DX, yy - 0.7, 2.3, DX + 0.24, yy + 0.7, 14.9, CLAIR, rug=0.75, ch=0.04)
            p.boite(DX, yy - 0.86, 14.9, DX + 0.36, yy + 0.86, HE_, CLAIR, rug=0.75, ch=0.05)
        p.boite(DX - 0.02, -2.6, 4.4, DX + 0.10, 2.6, 12.4, CREUX, rug=0.8, ch=0.02)
        for a, b, c, d in ((-2.85, 4.15, 2.85, 4.4), (-2.85, 12.4, 2.85, 12.65), (-2.85, 4.4, -2.6, 12.4), (2.6, 4.4, 2.85, 12.4)):
            p.boite(DX, a, b, DX + 0.24, c, d, CLAIR, rug=0.75, ch=0.05)
        for r, h, c in ((1.55, 0.20, CLAIR), (1.32, 0.12, CREUX), (0.95, 0.26, PIERRE), (0.42, 0.40, CLAIR)):
            p.cylindre((DX + 0.10 + h / 2, 0, 8.4), r, h, c, axe="x", n=36, rug=0.75)
        z = HE_
        for s, h in ((0.10, 0.26), (0.16, 0.26), (0.24, 0.14), (0.05, 0.86), (0.72, 0.24), (0.86, 0.22), (1.0, 0.16), (1.08, 0.26)):
            p.boite(DX - 0.5, -DY + 0.41, z, DX + (s if s != 0.72 else 0.3), DY - 0.41, z + h, CLAIR if s != 0.05 else PIERRE, rug=0.75, ch=min(0.05, h * 0.3))
            z += h
        p.boite(DX - 1.0, -DY + 0.25, z, DX - 0.2, DY - 0.25, 24.9, PIERRE, rug=0.8, ch=0.03)
        for a, b, c, d in ((-3.6, 20.0, 3.6, 20.25), (-3.6, 23.9, 3.6, 24.15), (-3.6, 20.25, -3.35, 23.9), (3.35, 20.25, 3.6, 23.9)):
            p.boite(DX - 0.3, a, b, DX - 0.02, c, d, CLAIR, rug=0.75, ch=0.04)
        z = 24.6
        for s, h in ((0.12, 0.22), (0.30, 0.22), (0.62, 0.34), (0.70, 0.18)):
            p.boite(DX - 1.0, -DY + 0.41, z, DX + s, DY - 0.41, z + h, CLAIR, rug=0.75, ch=0.0)
            z += h
        tourner(p, v1, f1, Matrix.Rotation(math.pi, 4, "Z"))
        # ------------------------------------------------ passage : jambages, voûte en plein cintre à caissons
        for s in (-1, 1):
            for k in range(5):
                h = (NAIS - 0.42) / 5
                p.boite(min(s * RP, s * (RP + 0.12)), -DY + 0.05, k * h + 0.015, max(s * RP, s * (RP + 0.12)), DY - 0.05, (k + 1) * h - 0.015, PIERRE, rug=0.8, ch=0.02, seg=1)
            p.quad([(s * (RP + 0.05), -DY, 0), (s * (RP + 0.05), DY, 0), (s * (RP + 0.05), DY, NAIS), (s * (RP + 0.05), -DY, NAIS)], CREUX, (0, 0, 5), rug=0.85)
            x0, x1 = sorted((s * (RP - 0.16), s * (RP + 0.2)))
            p.boite(x0, -DY, NAIS - 0.42, x1, DY, NAIS, CLAIR, rug=0.75, ch=0.05)
        N = 28
        for i in range(N):
            a0, a1 = math.pi * i / N, math.pi * (i + 1) / N
            R = RP + 0.28
            for j in range(12):
                y0, y1 = -DY + 2 * DY * j / 12, -DY + 2 * DY * (j + 1) / 12
                p.quad([(R * math.cos(a0), y0, NAIS + R * math.sin(a0)), (R * math.cos(a1), y0, NAIS + R * math.sin(a1)),
                        (R * math.cos(a1), y1, NAIS + R * math.sin(a1)), (R * math.cos(a0), y1, NAIS + R * math.sin(a0))], CREUX, (0, (y0 + y1) / 2, NAIS), rug=0.85)
        for j in range(8):                                       # arcs doubleaux
            yy = -DY + 0.35 + (2 * DY - 0.7) * j / 7
            for i in range(N):
                t = math.pi * (i + 0.5) / N
                mt = Matrix.Translation((0, yy, NAIS)) @ Matrix.Rotation(-t + math.pi / 2, 4, "Y")
                l = RP * math.pi / N / 2 + 0.02
                p.boite(-l, -0.24, RP, l, 0.24, RP + 0.32, CLAIR, rug=0.75, ch=0.0, mat=mt)
        for i in range(1, 9):                                    # nervures en long
            t = math.pi * i / 9
            mt = Matrix.Translation((0, 0, NAIS)) @ Matrix.Rotation(-t + math.pi / 2, 4, "Y")
            p.boite(-0.17, -DY + 0.1, RP + 0.03, 0.17, DY - 0.1, RP + 0.32, CLAIR, rug=0.75, ch=0.0, mat=mt)
            if i < 9:
                for j in range(7):                               # une rosace par caisson
                    yy = -DY + 0.35 + (2 * DY - 0.7) * (j + 0.5) / 7
                    tt = math.pi * (i - 0.5) / 9
                    c = Vector(((RP + 0.24) * math.cos(tt), yy, NAIS + (RP + 0.24) * math.sin(tt)))
                    mt2 = Matrix.Translation(c) @ Matrix.Rotation(-tt + math.pi / 2, 4, "Y")
                    p.boite(-0.17, -0.17, -0.10, 0.17, 0.17, 0.03, CLAIR, rug=0.75, ch=0.06, seg=2, mat=mt2)
        # toiture de zinc
        p.quad([(-DX, -DY, 25.5), (DX, -DY, 25.5), (DX, DY, 25.5), (-DX, DY, 25.5)], K.ZINC, (0, 0, 60), rug=0.4, metal=0.5)
        p.boite(-DX + 1.2, -DY + 1.0, 25.4, DX - 1.2, DY - 1.0, 26.35, CLAIR, rug=0.75, ch=0.08)
        return p
    return [arc]
