"""DA5 : la grande boutique témoin (cotes : ../fournil.py). Sol, murs, plafond, boiseries et meubles
(encore en blocs) en pièces séparées ; matières : ../matieres_fournil.py. Écrit les FBX dans Saved/Claude/DA5/fbx (poser_fournil.py les pose dans Unreal).

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/fournil_blocs.py
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(1, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import commun as C  # noqa: E402
import fournil as F  # noqa: E402
import marche as MA  # noqa: E402

import plan as P  # noqa: E402

SORTIE = os.path.join(P.RACINE, "Saved", "Claude", "DA5", "fbx")
Z, H, EP = F.Z, F.H, F.EP
SOL, MUR, PLAFOND = "VN_F_Tommettes", "VN_F_Enduit", "VN_F_Plafond"
CHENE, POUTRE, MARBRE, BRIQUE = "VN_F_Chene", "VN_F_ChenePoutre", "VN_F_Marbre", "VN_F_Brique"
NOIR, TOILE, COFFRE, PAIN = "VN_F_Anthracite", "VN_F_Toile", "VN_F_Coffre", "VN_F_Pain"
PETROLE, AMPOULE, BRAISE = "VN_F_Petrole", "VN_F_Ampoule", "VN_F_Braise"
PIERRE = "VN_F_Pierre"                       # le sol du passage, qui est à tout le monde
VOLIGE = "VN_F_PlafondBois"


def bloc(piece, pts, z0, z1, mat, dessous=False):
    """Un prisme dont le plan est donné en (x, d) de la boutique."""
    piece.prisme([F.monde(x, d) for x, d in pts], z0, z1, mat, dessous=dessous)


def caisson(piece, x0, x1, d0, d1, z0, z1, mat, dessous=False):
    bloc(piece, [(x0, d0), (x1, d0), (x1, d1), (x0, d1)], z0, z1, mat, dessous)


def mur(piece, a, b, z0, z1, ep=EP, mat=MUR):
    """Un mur de a à b (x, d), d'épaisseur ep centrée sur le trait."""
    dx, dd = b[0] - a[0], b[1] - a[1]
    L = math.hypot(dx, dd)
    if L < 0.02:
        return
    nx, nd = -dd / L * ep / 2, dx / L * ep / 2
    bloc(piece, [(a[0] + nx, a[1] + nd), (b[0] + nx, b[1] + nd), (b[0] - nx, b[1] - nd), (a[0] - nx, a[1] - nd)], z0, z1, mat, True)


def mur_a_porte(piece, d, x0, x1, porte, z1):
    mur(piece, (x0, d), (porte[0], d), Z, z1)
    mur(piece, (porte[1], d), (x1, d), Z, z1)
    mur(piece, (porte[0], d), (porte[1], d), Z + F.H_PORTE, z1)


def coque(sol, murs, plafond):
    salle = [(F.droite(0), 0.0), (0.0, 0.0), F.PAN, (F.gauche(F.D_SALLE), F.D_SALLE), (F.droite(F.D_SALLE), F.D_SALLE)]
    arriere = [(F.gauche(F.D_SALLE), F.D_SALLE), (F.droite(F.D_SALLE), F.D_SALLE), (F.droite(F.FOND), F.FOND),
               (F.gauche(F.FOND), F.FOND)]
    passage = [(F.PASSAGE[0][0], 0.0), (F.PASSAGE[0][1], 0.0), (F.PASSAGE[1][1], F.FOND), (F.PASSAGE[1][0], F.FOND)]
    for poly in (salle, arriere, passage):
        # 5 mm sous les seuils de la façade, qui sans cela scintillent
        bloc(sol, poly, Z - 0.05, Z + 0.015, PIERRE if poly is passage else SOL)
        bloc(plafond, poly, Z + H, Z + H + 0.08, PLAFOND, True)

    # le mur de droite (son autre face borde le passage) et l'autre mur du passage
    mur(murs, (F.droite(0) - EP / 2, 0.0), (F.droite(F.FOND) - EP / 2, F.FOND), Z, Z + H)
    mur(murs, (F.PASSAGE[0][1] + EP / 2, 0.0), (F.PASSAGE[1][1] + EP / 2, F.FOND), Z, Z + H)
    # la salle (repère tourné sur la porte du pan coupé) : retour de façade et porte de l'atelier, mur de gauche prolongé
    # jusqu'au mur d = D_SALLE (porte vers la réserve), mur du fond et sa porte, mur de droite
    s0, s1 = F.s_retour(), F.s_separation()
    bas = F.salle(F.SALLE_G, s0)
    mur_ouvert(murs, (F.RETOUR_X, F.FACADE_D), bas, _part((F.RETOUR_X, F.FACADE_D), bas, F.PORTE_ATELIER, 1))
    a, b = bas, F.salle(F.SALLE_G, s1)
    mur_ouvert(murs, a, b, tuple((s - s0) for s in F.PORTE_ATELIER_RESERVE))
    fg, fd = F.salle(F.SALLE_G, F.SALLE_S), F.salle(F.DROIT_FOND, F.SALLE_S)
    mur_ouvert(murs, fg, fd, tuple(F.SALLE_G - g for g in (F.PORTE_RESERVE[1], F.PORTE_RESERVE[0])))
    mur(murs, F.salle(F.mur_droit(0.2), 0.2), fd, Z, Z + H)
    mur(murs, F.salle(F.SALLE_G, s1), (F.droite(F.D_SALLE) - EP, F.D_SALLE), Z, Z + H)
    # le mur de la cour, monté jusqu'à l'étage (un panneau de façade y a été ôté)
    mur_a_porte(murs, F.FOND - EP / 2, F.gauche(F.FOND), F.droite(F.FOND), F.PORTE_COUR, Z + 4.5)
    # les linteaux du passage, côté rue et côté cour
    mur(murs, (F.PASSAGE[0][0], EP / 2), (F.PASSAGE[0][1], EP / 2), Z + H, Z + 4.5)
    mur(murs, (F.PASSAGE[1][0], F.FOND - EP / 2), (F.PASSAGE[1][1], F.FOND - EP / 2), Z + H, Z + 4.5)
    # derrière les dernières vitres de gauche, hors de la boutique : un fond plein
    mur(murs, (F.gauche(F.FOND) + 0.2, F.FOND), (F.GAUCHE[0] + 0.2, F.GAUCHE[1]), Z, Z + H)
    # entre le haut des vitrines (3,45 m) et le plafond, la façade vue du dedans
    for a, b in (((F.droite(0), 0.14), (0.0, 0.14)), ((0.08, 0.14), (F.PAN[0] + 0.1, F.PAN[1] + 0.1)),
                 ((F.PAN[0] + 0.14, F.PAN[1]), (F.gauche(F.FOND) + 0.14, F.FOND))):
        mur(murs, a, b, Z + 3.45, Z + H, 0.1)
    # le plafond de bois de la salle, sous le plafond clair du reste
    for contour in ([(0.0, F.FACADE_D), (F.RETOUR_X, F.FACADE_D), bas, F.PAN], [bas, fg, fd, F.PAN]):   # deux convexes
        bloc(plafond, contour, Z + H - 0.03, Z + H, VOLIGE, True)


def _part(a, b, ds, axe):
    """Les distances depuis a, le long de a-b, des points dont la coordonnée `axe` vaut ds[0] puis ds[1]."""
    L = math.hypot(b[0] - a[0], b[1] - a[1])
    return tuple(L * (v - a[axe]) / (b[axe] - a[axe]) for v in ds)


def mur_ouvert(piece, a, b, porte, z1=None):
    """Un mur de a à b (x, d) percé d'une porte entre porte[0] et porte[1] mètres de a."""
    z1 = Z + H if z1 is None else z1
    L = math.hypot(b[0] - a[0], b[1] - a[1])
    p = [(a[0] + (b[0] - a[0]) * t / L, a[1] + (b[1] - a[1]) * t / L) for t in porte]
    mur(piece, a, p[0], Z, z1)
    mur(piece, p[1], b, Z, z1)
    mur(piece, p[0], p[1], Z + F.H_PORTE, z1)


def bs(piece, pts, z0, z1, mat, dessous=False):
    """Un prisme dont le plan est donné en (g, s) de la salle."""
    bloc(piece, [F.salle(g, s) for g, s in pts], z0, z1, mat, dessous)


def boite_s(piece, g0, g1, s0, s1, z0, z1, mat, dessous=False):
    bs(piece, [(g0, s0), (g1, s0), (g1, s1), (g0, s1)], z0, z1, mat, dessous)


def droit(piece, s0, s1, e0, e1, z0, z1, mat, dessous=False):
    """Contre le mur de droite, de s0 à s1, entre e0 et e1 mètres de sa face."""
    bs(piece, [(F.mur_droit(s) + EP / 2 + e, s) for s, e in ((s0, e0), (s0, e1), (s1, e1), (s1, e0))], z0, z1, mat, dessous)


def gauche_(piece, s0, s1, e0, e1, z0, z1, mat, dessous=False):
    """Contre le mur de gauche, de s0 à s1, entre e0 et e1 mètres de sa face."""
    face = F.SALLE_G - EP / 2
    boite_s(piece, face - e1, face - e0, s0, s1, z0, z1, mat, dessous)


def bande(piece, e0, e1, z0, z1, mat, s0=None, s1=None, dessous=False):
    """Un morceau du comptoir : entre les écarts e0 et e1 de son axe (+ : côté salle)."""
    a, b = F.comptoir_decale(e0, s0, s1), F.comptoir_decale(e1, s0, s1)
    for i in range(len(a) - 1):
        bs(piece, [a[i], a[i + 1], b[i + 1], b[i]], z0, z1, mat, dessous)


def comptoir(p, z):
    bande(p, -0.34, 0.34, z, z + 0.10, POUTRE)                                  # la plinthe
    bande(p, -0.30, 0.30, z + 0.10, z + 0.94, CHENE)
    bande(p, -0.36, 0.37, z + 0.94, z + 0.985, MARBRE, dessous=True)
    # les panneaux moulurés de sa face : des montants et deux traverses
    face = F.comptoir_decale(0.30)
    for (g0, s0), (g1, s1) in zip(face, face[1:]):
        L = math.hypot(g1 - g0, s1 - s0)
        t, n = ((g1 - g0) / L, (s1 - s0) / L), ((s1 - s0) / L, -(g1 - g0) / L)

        def plaque(a, b, ep, z0, z1, mat):
            bs(p, [(g0 + t[0] * u + n[0] * e, s0 + t[1] * u + n[1] * e) for u, e in ((a, 0.0), (a, ep), (b, ep), (b, 0.0))],
               z0, z1, mat, True)

        nb = max(1, round(L / 0.75))
        for k in range(nb + 1):
            u0 = min(max(k * L / nb - 0.045, 0.0), L - 0.09)
            plaque(u0, u0 + 0.09, 0.028, z + 0.10, z + 0.94, POUTRE)
        plaque(0.0, L, 0.022, z + 0.80, z + 0.86, POUTRE)
        plaque(0.0, L, 0.022, z + 0.18, z + 0.24, POUTRE)
    # la vitrine à deux étages, sur sa partie médiane
    bande(p, -0.20, 0.06, z + 1.24, z + 1.265, MARBRE, 2.55, 4.7, True)
    bande(p, -0.20, 0.06, z + 1.24, z + 1.265, MARBRE, 5.75, 6.4, True)
    for s in (2.58, 4.67, 5.78, 6.37):
        for e in (-0.19, 0.05):
            g = F.comptoir_g(s) + e
            boite_s(p, g - 0.012, g + 0.012, s - 0.012, s + 0.012, z + 0.985, z + 1.24, NOIR)


def meubles(p):      # le four, le coffre et le décor modelé sont dans fournil_decor.py
    z = Z + 0.02
    comptoir(p, z)
    # ---- le mur de droite : poteaux, meuble bas, haute étagère, grand casier à pain
    for s in (1.6, 4.3, 6.34, 9.2):
        droit(p, s, s + 0.16, 0.0, 0.11, z, z + H - 0.02, POUTRE)
    droit(p, 1.95, 4.2, 0.0, 0.34, z, z + 0.86, CHENE)
    droit(p, 1.92, 4.23, 0.0, 0.38, z + 0.86, z + 0.90, POUTRE, True)
    for s in (2.0, 2.73, 3.46, 4.12):
        droit(p, s, s + 0.04, 0.34, 0.36, z, z + 0.86, POUTRE)
    droit(p, 1.95, 4.2, 0.0, 0.30, z + 2.34, z + 2.38, CHENE, True)
    for s in (2.05, 3.05, 4.08):
        droit(p, s, s + 0.05, 0.0, 0.26, z + 2.14, z + 2.34, POUTRE, True)
    for s, l, h in ((2.1, 0.42, 0.24), (2.62, 0.30, 0.17), (3.55, 0.50, 0.27)):      # des caisses de rangement
        droit(p, s, s + l, 0.02, 0.27, z + 2.38, z + 2.38 + h, CHENE, True)
    droit(p, 4.62, 5.14, 0.0, 0.05, z + 1.55, z + 2.15, POUTRE, True)                # un petit cadre
    droit(p, 4.68, 5.08, 0.05, 0.055, z + 1.62, z + 2.08, "VN_F_Toile", True)
    for s0, s1, h0, h1 in ((4.76, 5.00, 1.70, 1.84), (4.81, 4.95, 1.84, 1.91), (4.86, 4.90, 1.91, 1.97)):   # un dessin : une maison
        droit(p, s0, s1, 0.055, 0.057, z + h0, z + h1, CHENE, True)
    droit(p, 4.55, 5.20, 0.0, 0.24, z + 2.58, z + 2.62, CHENE, True)                 # la tablette de la plante
    droit(p, 6.6, 8.95, 0.0, 0.44, z, z + 0.86, CHENE)
    droit(p, 6.6, 8.95, 0.0, 0.03, z + 0.86, z + 2.55, POUTRE)                       # le fond du grand casier
    for k in (0.90, 1.32, 1.74, 2.16):
        droit(p, 6.6, 8.95, 0.0, 0.42, z + k - 0.04, z + k, CHENE, True)
    for s in (6.6, 7.37, 8.14, 8.91):
        droit(p, s, s + 0.04, 0.0, 0.44, z + 0.86, z + 2.55, POUTRE)
    droit(p, 6.53, 9.02, 0.0, 0.50, z + 2.55, z + 2.66, POUTRE, True)
    # ---- le mur de gauche : le petit meuble, le meuble à pain, le tabouret près du four
    gauche_(p, 4.08, 4.86, 0.0, 0.48, z, z + 0.88, CHENE)
    gauche_(p, 4.05, 4.89, 0.0, 0.51, z + 0.88, z + 0.92, POUTRE, True)
    gauche_(p, 4.95, 6.35, 0.0, 0.50, z, z + 0.88, CHENE)
    gauche_(p, 4.92, 6.38, 0.0, 0.53, z + 0.88, z + 0.92, POUTRE, True)
    for s in (4.98, 5.63, 6.28):
        gauche_(p, s, s + 0.04, 0.48, 0.52, z + 0.04, z + 0.84, POUTRE)
    for s in (5.0, 6.29):
        gauche_(p, s, s + 0.05, 0.0, 0.40, z + 0.92, z + 2.12, POUTRE)
    gauche_(p, 4.97, 6.37, 0.0, 0.40, z + 1.36, z + 1.40, CHENE, True)
    gauche_(p, 4.97, 6.37, 0.0, 0.34, z + 1.84, z + 1.88, CHENE, True)
    gauche_(p, 6.55, 6.69, 0.0, 0.10, z, z + H - 0.02, POUTRE)                        # un poteau avant le four
    for g, s in ((2.35, 6.45), (2.65, 6.45), (2.35, 6.75), (2.65, 6.75)):
        boite_s(p, g - 0.02, g + 0.02, s - 0.02, s + 0.02, z, z + 0.46, POUTRE)
    boite_s(p, 2.30, 2.70, 6.40, 6.80, z + 0.46, z + 0.50, CHENE, True)
    # ---- les présentoirs derrière les vitres : le coin à gauche de la porte, la vitrine à droite
    caisson(p, 0.55, 3.0, 0.34, 0.80, z, z + 0.55, CHENE)
    caisson(p, 0.50, 3.05, 0.30, 0.84, z + 0.55, z + 0.58, POUTRE, True)
    boite_s(p, -4.55, -2.05, 0.30, 0.76, z, z + 0.55, CHENE)
    boite_s(p, -4.60, -2.00, 0.26, 0.80, z + 0.55, z + 0.58, POUTRE, True)
    # ---- l'atelier : le pétrin (table), les échelles à pain contre le mur du passage
    caisson(p, 5.5, 7.1, 3.6, 4.7, z, z + 0.82, CHENE)
    caisson(p, 5.42, 7.18, 3.52, 4.78, z + 0.82, z + 0.90, PIERRE, True)
    for k in (0.5, 1.0, 1.5, 2.0):
        bloc(p, [(F.droite(3.0) - EP - 0.45, 3.0), (F.droite(3.0) - EP, 3.0), (F.droite(8.0) - EP, 8.0),
                 (F.droite(8.0) - EP - 0.45, 8.0)], z + k, z + k + 0.05, CHENE, True)
    for d in (3.0, 4.65, 6.3, 7.95):
        caisson(p, F.droite(d) - EP - 0.45, F.droite(d) - EP, d, d + 0.05, z, z + 2.2, POUTRE)


def chambranle(p, a, b, porte):
    """Le cadre de chêne d'une porte d'un mur de a à b (x, d), entre porte[0] et porte[1] mètres de a, sur ses deux faces."""
    L = math.hypot(b[0] - a[0], b[1] - a[1])
    t, n = ((b[0] - a[0]) / L, (b[1] - a[1]) / L), (-(b[1] - a[1]) / L, (b[0] - a[0]) / L)

    def piece(u0, u1, e0, e1, z0, z1):
        bloc(p, [(a[0] + t[0] * u + n[0] * e, a[1] + t[1] * u + n[1] * e) for u, e in ((u0, e0), (u1, e0), (u1, e1), (u0, e1))],
             z0, z1, POUTRE, True)

    for e0, e1 in ((EP / 2, EP / 2 + 0.05), (-EP / 2 - 0.05, -EP / 2)):
        piece(porte[0] - 0.11, porte[0], e0, e1, Z, Z + F.H_PORTE)
        piece(porte[1], porte[1] + 0.11, e0, e1, Z, Z + F.H_PORTE)
        piece(porte[0] - 0.11, porte[1] + 0.11, e0, e1, Z + F.H_PORTE, Z + F.H_PORTE + 0.14)


def boiseries(p):
    z = Z + 0.02
    s0, s1 = F.s_retour(), F.s_separation()
    bas = F.salle(F.SALLE_G, s0)
    chambranle(p, (F.RETOUR_X, F.FACADE_D), bas, _part((F.RETOUR_X, F.FACADE_D), bas, F.PORTE_ATELIER, 1))
    chambranle(p, bas, F.salle(F.SALLE_G, s1), tuple(s - s0 for s in F.PORTE_ATELIER_RESERVE))
    chambranle(p, F.salle(F.SALLE_G, F.SALLE_S), F.salle(F.DROIT_FOND, F.SALLE_S),
               tuple(F.SALLE_G - g for g in (F.PORTE_RESERVE[1], F.PORTE_RESERVE[0])))
    chambranle(p, (F.gauche(F.FOND), F.FOND - EP / 2), (F.droite(F.FOND), F.FOND - EP / 2),
               _part((F.gauche(F.FOND), F.FOND), (F.droite(F.FOND), F.FOND), F.PORTE_COUR, 0))
    # une plinthe sombre au pied des murs de la salle
    face, fond = F.SALLE_G - EP / 2, F.SALLE_S - EP / 2
    boite_s(p, face - 0.02, face, 6.69, fond, z, z + 0.12, POUTRE)
    boite_s(p, F.DROIT_FOND, F.PORTE_RESERVE[0] - 0.11, fond - 0.02, fond, z, z + 0.12, POUTRE)
    boite_s(p, F.PORTE_RESERVE[1] + 0.11, face, fond - 0.02, fond, z, z + 0.12, POUTRE)
    droit(p, 0.3, fond, 0.0, 0.02, z, z + 0.12, POUTRE)
    # le plafond à caissons : des maîtresses en travers, des solives vers le fond
    for s in (1.0, 2.65, 4.3, 5.95, 7.6, 9.2):
        boite_s(p, F.mur_droit(s) + 0.05, bords(s)[1] - 0.05, s, s + 0.20, Z + H - 0.26, Z + H - 0.03, POUTRE, True)
    for g in (-2.75, -1.0, 0.75, 2.3):
        deb = next(k / 20 for k in range(2, 190) if bords(k / 20)[0] < g < bords(k / 20)[1] - 0.14)
        boite_s(p, g, g + 0.14, deb, F.SALLE_S - EP / 2, Z + H - 0.17, Z + H - 0.03, POUTRE, True)


def bords(s):
    """De quel g à quel g va la salle à la profondeur s (mur de droite ; mur de gauche, retour, façade)."""
    (ox, od), (gx, gd), (fx, fd) = F.PORTE_SALLE, F.VERS_GAUCHE, F.VERS_FOND
    haut = min(F.SALLE_G - EP / 2, (F.FACADE_D - od - fd * s) / gd)
    if s < F.s_retour():
        haut = min(haut, (F.RETOUR_X - ox - fx * s) / gx - EP / 2)
    return F.mur_droit(s), haut


def main():
    C.scene_vide()
    coll = C.collection("DA5")
    noms = ("VN_Fournil_Sol", "VN_Fournil_Murs", "VN_Fournil_Plafond", "VN_Fournil_Blocs", "VN_Fournil_Boiseries")
    pieces = {n: MA.Piece() for n in noms}
    coque(pieces[noms[0]], pieces[noms[1]], pieces[noms[2]])
    meubles(pieces[noms[3]])
    boiseries(pieces[noms[4]])
    os.makedirs(SORTIE, exist_ok=True)
    for nom, piece in pieces.items():
        for n in piece.noms:        # seuls les noms comptent : Unreal pose ses matières MI_<nom>
            C.MATIERES.setdefault(n, ("#8C8C8C", 0.8, 0.0))
        C.exporter_fbx([piece.objet(nom, coll)], os.path.join(SORTIE, nom + ".fbx"))
        print(f"{nom} : {len(piece.f)} faces, matières {piece.noms}")


if __name__ == "__main__":
    main()
