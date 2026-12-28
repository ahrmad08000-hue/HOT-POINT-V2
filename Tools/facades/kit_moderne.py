"""Pièces modernes des Halles (DA2 secteur 1 / charte DA3, 28/12) : verre, béton, brique, métal. Posées par
Tools/ville_neuve/moderne.py ; matière unique M_FAC_Stylise (couleurs dans les sommets ; teinte 1 = mur de l'instance,
teinte 2 = accent). Même repère que kit.py : origine en bas à gauche sur le plan du mur, X le long du mur, la rue vers -Y.
"""
import math

CADRE = "#2E3136"       # menuiseries sombres
PIERRE = "#B9B7B1"


def verre(K):
    p = K.Piece("M_Verre")
    p.vitre(0.0, 0.45, 3.0, 3.1, 0.03, baie=(0.0, 0.45, 3.0, 3.1))
    p.boite(0, -0.07, -0.06, 3.0, 0.05, 0.45, K.TEINTE, teinte=1, rug=0.55, metal=0.2, ch=0.03, axes="x")     # allège
    for x, l in ((0.0, 0.055), (1.5, 0.045), (3.0, 0.055)):                                                    # meneaux saillants
        p.boite(x - l, -0.14, 0.45, x + l, 0.04, 3.04, K.TEINTE, teinte=1, rug=0.4, metal=0.4, ch=0.02)
    p.boite(0, -0.05, 2.32, 3.0, 0.04, 2.40, K.TEINTE, teinte=1, rug=0.4, metal=0.4, ch=0.012, seg=1, axes="x")
    return p


def beton(K):
    p = K.Piece("M_Beton")
    x0, z0, x1, z1 = 0.32, 0.72, 2.68, 2.72
    p.mur(0, 0, 3.0, 3.1, trous=[(x0, z0, x1, z1)], c=K.TEINTE)
    K.tableaux(p, x0, z0, x1, z1, 0.24, c=K.gris(0.55), bas=True)
    K.menuiserie(p, x0, z0, x1, z1, 0.22, c=K.hexa(CADRE), traverse=2.2, e=0.075, store_int=True)
    p.boite(0, -0.22, -0.17, 3.0, 0.02, 0.17, K.TEINTE, teinte=1, rug=0.85, ch=0.04, axes="x")                # nez de dalle épais
    p.boite(x0 - 0.06, -0.12, z0 - 0.12, x1 + 0.06, 0.02, z0, K.hexa(PIERRE), rug=0.7, ch=0.03)               # appui
    p.boite(-0.11, -0.11, 0.17, 0.11, 0.02, 2.93, K.TEINTE, teinte=1, rug=0.85, ch=0.03)                      # pilastre
    return p


def brique(K):
    p = K.Piece("M_Brique")
    trous = [(0.34, 0.82, 1.28, 2.66), (1.72, 0.82, 2.66, 2.66)]
    p.mur(0, 0, 3.0, 3.1, trous=trous, c=K.gris(0.70), y=0.006)                                               # joints
    h = 3.1 / 12.0
    for r in range(12):
        za, zb = r * h + 0.012, (r + 1) * h - 0.012
        x = -0.25 if r % 2 else 0.0
        k = 0
        while x < 3.0 - 1e-6:
            a, b = max(0.0, x), min(3.0, x + 0.5)
            ton = 0.86 + 0.14 * ((r * 7 + k * 5) % 6) / 5.0
            morceaux = [(a, b)]
            for tx0, tz0, tx1, tz1 in trous:
                if za < tz1 and zb > tz0:
                    morceaux = [m for u, w in morceaux for m in ((u, min(w, tx0)), (max(u, tx1), w)) if m[1] - m[0] > 0.04]
            for u, w in morceaux:
                p.quad([(u + 0.01, 0, za), (w - 0.01, 0, za), (w - 0.01, 0, zb), (u + 0.01, 0, zb)], K.gris(ton),
                       ((u + w) / 2, -10, za), rug=0.9, teinte=1)
            x += 0.5
            k += 1
    for x0, z0, x1, z1 in trous:
        K.tableaux(p, x0, z0, x1, z1, 0.22, c=K.gris(0.60), bas=True)
        K.menuiserie(p, x0, z0, x1, z1, 0.20, c=K.hexa(CADRE), traverse=2.15, e=0.07, store_int=True)
        p.boite(x0 - 0.12, -0.12, z0 - 0.15, x1 + 0.12, 0.02, z0, K.TEINTE, teinte=2, rug=0.7, ch=0.035)      # appui de pierre
        p.boite(x0 - 0.12, -0.08, z1, x1 + 0.12, 0.02, z1 + 0.24, K.TEINTE, teinte=2, rug=0.7, ch=0.035)      # linteau
    return p


def metal(K):
    p = K.Piece("M_Metal")
    z0, z1 = 1.05, 2.55
    for k in range(6):
        x = k * 0.5
        for za, zb in ((0.0, z0 - 0.06), (z1 + 0.06, 3.1)):
            p.boite(x + 0.008, -0.06, za, x + 0.492, 0.02, zb, K.TEINTE, teinte=1, rug=0.45, metal=0.5, ch=0.022)
    p.mur(0, 0, 3.0, 3.1, trous=[(0.0, z0, 3.0, z1)], c=K.gris(0.6), y=0.02)
    for za, zb in ((z0 - 0.07, z0), (z1, z1 + 0.07)):
        p.boite(0, -0.11, za, 3.0, 0.14, zb, K.hexa(PIERRE), rug=0.35, metal=0.5, ch=0.02, axes="x")
    for k in range(3):
        K.menuiserie(p, k * 1.0, z0, (k + 1) * 1.0, z1, 0.12, c=K.hexa(CADRE), meneau=False, e=0.055, store_int=True)
    return p


def mur_plein(K):
    p = K.Piece("M_Mur")
    p.mur(0, 0, 3.0, 3.1, c=K.TEINTE)
    for z in (0.0, 1.55):
        p.boite(0, -0.02, z - 0.015, 3.0, 0.01, z + 0.015, K.gris(0.78), teinte=1, rug=0.9, ch=0.006, seg=1, axes="x")
    return p


def rdc_vitrine(K):
    p = K.Piece("M_RDC_Vitrine")
    sombre = K.hexa(CADRE)
    p.boite(0, -0.10, 0.0, 3.0, 0.12, 0.30, K.TEINTE, teinte=1, rug=0.85, ch=0.03, axes="x")                  # soubassement
    for x0, x1 in ((0.0, 0.14), (2.86, 3.0)):
        p.boite(x0, -0.12, 0.30, x1, 0.12, 3.45, K.TEINTE, teinte=1, rug=0.85, ch=0.03)
    for x0, z0, x1, z1 in ((0.14, 0.30, 2.86, 0.38), (0.14, 3.37, 2.86, 3.45), (0.14, 2.70, 2.86, 2.76)):
        p.boite(x0, -0.02, z0, x1, 0.10, z1, sombre, rug=0.4, metal=0.4, ch=0.012, seg=1)
    p.mur(0, 3.45, 3.0, HR, c=K.TEINTE)
    p.boite(0.08, -0.07, 3.72, 2.92, 0.0, 4.26, K.TEINTE, teinte=2, rug=0.6, ch=0.03)                         # bandeau d'enseigne
    return p


def rdc_porte_boutique(K):
    """La travée d'entrée d'une boutique ouverte : porte grande ouverte (2 m), son battant rabattu à l'intérieur."""
    p = K.Piece("M_RDC_Porte_Boutique")
    sombre = K.hexa(CADRE)
    for x0, x1 in ((0.0, 0.14), (2.86, 3.0)):
        p.boite(x0, -0.12, 0.0, x1, 0.12, 3.45, K.TEINTE, teinte=1, rug=0.85, ch=0.03)
    for x0, x1 in ((0.14, 0.46), (2.54, 2.86)):                                                              # parties fixes
        p.boite(x0, -0.10, 0.0, x1, 0.12, 2.76, K.TEINTE, teinte=1, rug=0.85, ch=0.03)
    for x0, z0, x1, z1 in ((0.46, 2.70, 2.54, 2.76), (0.14, 3.37, 2.86, 3.45)):
        p.boite(x0, -0.02, z0, x1, 0.10, z1, sombre, rug=0.4, metal=0.4, ch=0.012, seg=1)
    for x in (0.46, 2.54):                                                                                   # montants
        p.boite(x - 0.04, -0.02, 0.0, x + 0.04, 0.10, 2.76, sombre, rug=0.4, metal=0.4, ch=0.012, seg=1)
    for z0, z1 in ((0.02, 0.12), (1.05, 1.11), (2.56, 2.66)):                                               # battant ouvert
        p.boite(2.45, 0.14, z0, 2.51, 1.06, z1, sombre, rug=0.4, metal=0.4, ch=0.01, seg=1)
    for y in (0.14, 1.00):
        p.boite(2.45, y, 0.02, 2.51, y + 0.06, 2.66, sombre, rug=0.4, metal=0.4, ch=0.01, seg=1)
    p.mur(0, 2.76, 3.0, 3.37, c=sombre)
    p.mur(0, 3.45, 3.0, HR, c=K.TEINTE)
    p.boite(0.08, -0.07, 3.72, 2.92, 0.0, 4.26, K.TEINTE, teinte=2, rug=0.6, ch=0.03)                         # bandeau d'enseigne
    p.boite(0.46, -0.14, -0.02, 2.54, 0.22, 0.02, K.gris(0.45), rug=0.9, ch=0.008)                            # seuil bas
    return p


def rdc_entree(K):
    p = K.Piece("M_RDC_Entree")
    sombre = K.hexa(CADRE)
    x0, x1, z1 = 0.65, 2.35, 3.0
    p.mur(0, 0, 3.0, HR, trous=[(x0, 0.0, x1, z1)], c=K.TEINTE)
    K.tableaux(p, x0, 0.0, x1, z1, 0.28, c=K.gris(0.6))
    K.menuiserie(p, x0, 0.04, x1, z1, 0.26, c=sombre, traverse=2.35, e=0.09)
    p.boite(x0 - 0.14, -0.16, z1, x1 + 0.14, 0.02, z1 + 0.22, K.hexa(PIERRE), rug=0.7, ch=0.04)
    p.boite(x0 - 0.14, -0.10, 0.0, x0, 0.02, z1, K.hexa(PIERRE), rug=0.7, ch=0.03)
    p.boite(x1, -0.10, 0.0, x1 + 0.14, 0.02, z1, K.hexa(PIERRE), rug=0.7, ch=0.03)
    p.boite(x0, -0.30, 0.0, x1, 0.26, 0.05, K.gris(0.45), rug=0.9, ch=0.015)                                   # seuil
    return p


def rdc_mur(K):
    p = K.Piece("M_RDC_Mur")
    p.mur(0, 0, 3.0, HR, c=K.TEINTE)
    p.boite(0, -0.06, 0.0, 3.0, 0.01, 0.45, K.gris(0.72), teinte=1, rug=0.9, ch=0.02, axes="x")
    p.boite(0.45, -0.05, 0.0, 1.45, 0.0, 2.2, K.hexa("#55595E"), rug=0.5, metal=0.4, ch=0.02)                 # porte de service
    p.boite(1.30, -0.09, 1.0, 1.36, -0.05, 1.12, K.hexa(PIERRE), rug=0.35, metal=0.7, ch=0.01, seg=1)
    for k in range(5):                                                                                        # grille d'aération
        p.boite(1.9, -0.05, 2.5 + k * 0.11, 2.6, 0.0, 2.55 + k * 0.11, K.hexa(CADRE), rug=0.5, metal=0.4, ch=0.008, seg=1)
    return p


def acrotere(K):
    p = K.Piece("M_Acrotere")
    p.boite(0, -0.05, -0.05, 3.0, 0.24, 0.85, K.TEINTE, teinte=1, rug=0.85, ch=0.03, axes="x")
    p.boite(0, -0.14, 0.85, 3.0, 0.30, 1.0, K.hexa(PIERRE), rug=0.6, ch=0.045, axes="x")
    return p


def corniche(K):
    p = K.Piece("M_Corniche")
    p.boite(0, -0.30, -0.02, 3.0, 0.02, 0.22, K.hexa(PIERRE), rug=0.7, ch=0.05, axes="x")
    p.boite(0, -0.17, -0.20, 3.0, 0.02, -0.02, K.hexa("#9A9C9B"), rug=0.7, ch=0.035, axes="x")
    return p


def angle(K):
    p = K.Piece("M_Angle")                                     # hauteur 1 m : étirée par l'instance
    p.boite(-0.19, -0.19, 0.0, 0.19, 0.19, 1.0, K.TEINTE, teinte=1, rug=0.85, ch=0.05, axes="z")
    return p


def auvent(K):
    p = K.Piece("M_Auvent")
    p.boite(0.08, -1.15, 0.0, 2.92, 0.0, 0.14, K.TEINTE, teinte=2, rug=0.5, metal=0.2, ch=0.045)
    for x in (0.3, 2.7):
        m = K.Matrix.Translation((x, -0.55, 0.45)) @ K.Matrix.Rotation(math.radians(30.0), 4, "X")
        p.boite(-0.015, -0.62, -0.015, 0.015, 0.62, 0.015, K.hexa(CADRE), rug=0.4, metal=0.6, ch=0, mat=m)
    return p


def edicule(K):
    p = K.Piece("M_Edicule")
    p.boite(-1.4, -1.1, 0.0, 1.4, 1.1, 2.4, K.gris(0.66), rug=0.9, ch=0.06)
    p.boite(-1.52, -1.22, 2.4, 1.52, 1.22, 2.58, K.hexa(PIERRE), rug=0.7, ch=0.05)
    p.boite(-0.55, -1.15, 0.0, 0.45, -1.08, 2.0, K.hexa("#55595E"), rug=0.5, metal=0.4, ch=0.02)
    return p


def reservoir(K):
    p = K.Piece("M_Reservoir")
    for x in (-0.8, 0.8):
        for y in (-0.8, 0.8):
            p.boite(x - 0.07, y - 0.07, 0.0, x + 0.07, y + 0.07, 1.5, K.hexa(CADRE), rug=0.5, metal=0.5, ch=0.02, seg=1)
    bois = K.hexa("#8A6A4A")
    p.cylindre((0, 0, 2.4), 1.15, 1.9, bois, n=18, rug=0.85)
    for z in (1.65, 2.4, 3.15):
        p.cylindre((0, 0, z), 1.19, 0.09, K.hexa(CADRE), n=18, rug=0.5, metal=0.5)
    p.cylindre((0, 0, 3.62), 1.22, 0.55, K.hexa("#55595E"), rayon2=0.05, n=18, rug=0.5, metal=0.3)
    return p


def antenne(K):
    p = K.Piece("M_Antenne")
    fer = K.hexa("#8D9299")
    p.boite(-0.35, -0.35, 0.0, 0.35, 0.35, 0.25, K.gris(0.6), rug=0.9, ch=0.04)
    p.boite(-0.05, -0.05, 0.25, 0.05, 0.05, 4.6, fer, rug=0.4, metal=0.7, ch=0.015, seg=1)
    for z, l in ((3.2, 0.7), (3.7, 0.55), (4.2, 0.4)):
        p.boite(-l, -0.03, z, l, 0.03, z + 0.06, fer, rug=0.4, metal=0.7, ch=0.012, seg=1)
    p.cylindre((0.3, -0.12, 2.3), 0.34, 0.1, K.hexa("#D5D8DA"), axe="y", n=14, rug=0.4, metal=0.2)
    return p


HR = 4.5
PIECES = (verre, beton, brique, metal, mur_plein, rdc_vitrine, rdc_entree, rdc_porte_boutique, rdc_mur, acrotere, corniche, angle, auvent,
          edicule, reservoir, antenne)
NOMS = ("M_Verre", "M_Beton", "M_Brique", "M_Metal", "M_Mur", "M_RDC_Vitrine", "M_RDC_Entree", "M_RDC_Porte_Boutique", "M_RDC_Mur", "M_Acrotere",
        "M_Corniche", "M_Angle", "M_Auvent", "M_Edicule", "M_Reservoir", "M_Antenne")


def pieces(K):
    return [lambda f=f: f(K) for f in PIECES]
