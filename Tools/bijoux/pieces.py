# -*- coding: utf-8 -*-
"""Les 18 pieces du kit de bijoux. Unite : 1 = 1 cm. Chaque fonction renvoie un objet."""
import math
from math import cos, sin, pi
from mathutils import Vector, Matrix
from formes import (Constructeur, T, Rx, Ry, Rz, S, PROFIL_RECT, profil_cercle,
                    lathe, loft, anneau_carre)

Z = Vector((0, 0, 1))
Y = Vector((0, 1, 0))
X = Vector((1, 0, 0))


# ------------------------------------------------------------------ bagues
def _bande(b, R, rx, ry, n=24):
    chemin = [Vector((R * cos(2 * pi * i / n), 0, R * sin(2 * pi * i / n))) for i in range(n)]
    b.tube(chemin, True, Y, PROFIL_RECT, rx, ry, 'Or')


def alliance():
    b = Constructeur('SM_Bijou_Alliance')
    _bande(b, 0.95, 0.27, 0.52)
    return b.finir()


def solitaire():
    b = Constructeur('SM_Bijou_Solitaire')
    R, rx = 0.95, 0.22
    _bande(b, R, rx, 0.30)
    zt = R + rx
    b.lathe([(0.30, zt - 0.12), (0.52, zt + 0.30)], 8, 'Or')
    b.gemme('Diamant', 0.58, 0.40, 0.60, 8, T(0, 0, zt + 0.42), riche=True)
    for k in range(4):
        a = pi / 4 + k * pi / 2
        b.lathe([(0.075, zt + 0.28), (0.06, zt + 0.64)], 4, 'Or',
                T(0.55 * cos(a), 0.55 * sin(a), 0))
    return b.finir()


def bague_rubis():
    b = Constructeur('SM_Bijou_BagueRubis')
    R, rx = 0.95, 0.24
    _bande(b, R, rx, 0.40)
    zt = R + rx
    b.lathe([(1.1, zt - 0.1), (1.1, zt + 0.12), (0.9, zt + 0.22)], 12, 'Or', S(1.0, 0.88, 1.0))
    b.gemme('Rubis', 0.55, 0.38, 0.5, 8, T(0, 0, zt + 0.36) @ S(1.25, 1.0, 1.0), riche=True)
    for k in range(8):
        a = 2 * pi * k / 8
        b.gemme('Diamant', 0.19, 0.12, 0.15, 6,
                T(0.92 * cos(a), 0.74 * sin(a), zt + 0.26))
    return b.finir()


def bague_emeraude():
    b = Constructeur('SM_Bijou_BagueEmeraude')
    R, rx = 0.95, 0.26
    _bande(b, R, rx, 0.50)
    zt = R + rx
    b.lathe([(0.62, zt - 0.1), (0.84, zt + 0.26)], 8, 'Or', S(1.45, 1.0, 1.0) @ Rz(pi / 8))
    b.gemme('Emeraude', 0.64, 0.34, 0.6, 8, T(0, 0, zt + 0.40) @ S(1.4, 1.0, 1.0),
            etage=True, rot=0.5, table=0.62)
    for sg in (1, -1):
        a = sg * 1.12
        Rr = R + rx + 0.04
        b.gemme('Diamant', 0.22, 0.14, 0.2, 4,
                T(Rr * sin(a), 0, Rr * cos(a)) @ Ry(a))
    return b.finir()


# ------------------------------------------------------------------ colliers
def collier_perles():
    b = Constructeur('SM_Bijou_ColPerles')
    Rc, N, rp = 5.5, 24, 0.7
    for i in range(N):
        a = 2 * pi * i / N
        if i == N // 4:      # emplacement du fermoir (au fond)
            b.sphere(0.5, 8, 4, 'Or', T(Rc * cos(a), Rc * sin(a), 0.5) @ S(1, 1.1, 1))
            continue
        b.sphere(rp, 8, 4, 'Perle', T(Rc * cos(a), Rc * sin(a), rp))
    return b.finir()


def chaine_pendentif():
    b = Constructeur('SM_Bijou_ChainePendentif')
    Rc, n = 6.2, 48
    gap = math.radians(26)
    t0, t1 = pi / 2 + gap / 2, pi / 2 + 2 * pi - gap / 2
    chemin = [Vector((Rc * cos(t0 + (t1 - t0) * i / n), Rc * sin(t0 + (t1 - t0) * i / n), 0.3))
              for i in range(n + 1)]
    prof = [(u, v) for (u, v) in PROFIL_RECT]
    b.tube(chemin, False, Z, prof, 0.36, 0.17, 'Or', torsion=1.3)
    # fermoir au fond
    b.sphere(0.4, 8, 4, 'Or', T(0, Rc, 0.4))
    # anneau d'attache + pendentif
    ch = [Vector((0.5 * cos(2 * pi * i / 10), -Rc + 0.55 + 0.5 * sin(2 * pi * i / 10), 0.3))
          for i in range(10)]
    b.tube(ch, True, Z, profil_cercle(5), 0.13, 0.13, 'Or')
    cy = -Rc + 2.5
    b.lathe([(0, 0), (1.3, 0), (1.3, 0.4), (1.1, 0.62), (0, 0.62)], 14, 'Or',
            T(0, cy, 0) @ S(0.95, 1.2, 1))
    b.gemme('Saphir', 1.0, 0.55, 0.58, 10, T(0, cy, 0.60) @ S(0.95, 1.2, 1), riche=True)
    return b.finir()


def riviere():
    b = Constructeur('SM_Bijou_Riviere')
    Rc, n = 5.5, 40
    chemin = [Vector((Rc * cos(2 * pi * i / n), Rc * sin(2 * pi * i / n), 0.3)) for i in range(n)]
    b.tube(chemin, True, Z, profil_cercle(6), 0.27, 0.27, 'Argent')
    N = 17
    for k in range(N):
        d = -100 + 200 * k / (N - 1)          # degres autour du devant
        a = math.radians(-90 + d)
        r = 0.3 + 0.3 * (1 - abs(d) / 100)
        b.gemme('Diamant', r, 0.55 * r, 0.8 * r, 8, T(Rc * cos(a), Rc * sin(a), 0.5))
    b.boite(0.9, 0.5, 0.5, 'Argent', T(0, Rc, 0))
    return b.finir()


# ------------------------------------------------------------------ bracelets
def jonc():
    b = Constructeur('SM_Bijou_Jonc')
    Rc, n = 3.2, 36
    gap = math.radians(22)
    t0, t1 = -pi / 2 + gap / 2, -pi / 2 + 2 * pi - gap / 2
    chemin = [Vector((Rc * cos(t0 + (t1 - t0) * i / n), Rc * sin(t0 + (t1 - t0) * i / n), 0.5))
              for i in range(n + 1)]
    b.tube(chemin, False, Z, PROFIL_RECT, 0.24, 0.5, 'Or')
    for t in (t0, t1):
        b.sphere(0.46, 8, 4, 'Or', T(Rc * cos(t), Rc * sin(t), 0.5))
    return b.finir()


def tennis():
    b = Constructeur('SM_Bijou_Tennis')
    Rc, n = 3.2, 36
    chemin = [Vector((Rc * cos(2 * pi * i / n), Rc * sin(2 * pi * i / n), 0.36)) for i in range(n)]
    b.tube(chemin, True, Z, profil_cercle(6), 0.14, 0.14, 'Argent')
    N = 22
    for k in range(N):
        a = 2 * pi * k / N + pi / 2 + pi / N
        if abs(((a - pi / 2) % (2 * pi))) < 0.2:
            pass
        b.gemme('Diamant', 0.42, 0.24, 0.34, 8, T(Rc * cos(a), Rc * sin(a), 0.4))
    b.boite(1.1, 0.7, 0.6, 'Argent', T(0, Rc + 0.0, 0.0))
    return b.finir()


# ------------------------------------------------------------------ montres
def _maillons(b, chemin, mat, largeur, epais=0.32):
    """Bracelet a maillons : trois rangees de petits blocs decales, le long de la boucle fermee."""
    n = len(chemin)
    c = sum(chemin, Vector((0, 0, 0))) / n
    for i in range(n):
        p, q = chemin[i], chemin[(i + 1) % n]
        mid = (p + q) / 2
        t = q - p
        L = t.length
        t.normalize()
        r = X.cross(t)
        if r.dot(mid - c) < 0:
            r = -r
        for dx, w, dt in ((0.0, largeur * 0.52, 0.0),
                          (-largeur * 0.39, largeur * 0.22, 0.5),
                          (largeur * 0.39, largeur * 0.22, 0.5)):
            pos = mid + t * (dt * L) + X * dx - r * (epais / 2)
            M = Matrix(((X.x, t.x, r.x, pos.x), (X.y, t.y, r.y, pos.y),
                        (X.z, t.z, r.z, pos.z), (0, 0, 0, 1)))
            b.boite(w, L * 0.84, epais, mat, M)


def _montre(nom, boitier, cadran, index, aiguilles, bracelet, maillons):
    b = Constructeur(nom)
    n = 20
    b.lathe([(0, 0), (2.0, 0), (2.3, 0.3), (2.3, 1.0), (2.05, 1.25), (1.8, 1.25),
             (1.8, 0.95), (0, 0.95)], n, boitier)
    b.lathe([(1.82, 0.93), (1.82, 1.05)], n, cadran)
    for k in range(12):
        a = -k * pi / 6
        b.boite(0.2 if k % 3 else 0.3, 0.5 if k % 3 else 0.62, 0.12, index,
                Rz(a) @ T(0, 1.4, 1.05))
    # aiguilles : 10 h 10
    b.boite(0.22, 1.0, 0.06, aiguilles, Rz(pi / 3) @ T(0, 0.35, 1.18))
    b.boite(0.15, 1.5, 0.06, aiguilles, Rz(-pi / 3) @ T(0, 0.55, 1.25))
    b.lathe([(0.15, 1.15), (0.15, 1.31)], 8, aiguilles)
    b.lathe([(1.85, 1.2), (1.85, 1.34), (1.4, 1.42), (0, 1.46)], n, 'Verre')
    b.lathe([(0.3, 0), (0.3, 0.55)], 8, boitier, T(2.2, 0, 0.62) @ Ry(pi / 2))
    # bracelet ferme : boucle dans le plan YZ (hauteur 6 cm, profondeur 5 cm), largeur 1,9 cm
    a_, b_, e = 3.0, 2.4, 0.8
    N = 20 if maillons else 24
    zc = -0.2 - b_
    chemin = []
    for i in range(N):
        s = 2 * pi * i / N
        y = a_ * math.copysign(abs(sin(s)) ** e, sin(s))
        z = zc + b_ * math.copysign(abs(cos(s)) ** e, cos(s))
        chemin.append(Vector((0, y, z)))
    if maillons:
        _maillons(b, chemin, bracelet, 1.9)
    else:
        b.tube(chemin, True, X, PROFIL_RECT, 0.17, 0.95, bracelet)
    return b.finir(Rx(pi / 2))


def montre_acier():
    return _montre('SM_Bijou_MontreAcier', 'Argent', 'Velours', 'Argent', 'Argent', 'Argent', True)


def montre_or():
    return _montre('SM_Bijou_MontreOr', 'Or', 'Perle', 'Or', 'Or', 'Or', True)


def montre_sport():
    return _montre('SM_Bijou_MontreSport', 'Noir', 'Noir', 'Perle', 'Rubis', 'Noir', False)


# ------------------------------------------------------------------ boucles, pierres
def boucles():
    """Paire posee couchee, cote a cote : crochet en or (+Y), perle, chainette, pierre pendante (-Y)."""
    b = Constructeur('SM_Bijou_Boucles')
    for sx, mir in ((-2.3, 1), (2.3, -1)):
        Mx = T(sx, 0, 0) @ S(mir, 1, 1)
        pts = [Vector((0, 0.6, 0.18)), Vector((0, 1.4, 0.18)), Vector((0, 2.2, 0.18))]
        for k in range(1, 12):
            t = pi - pi * k / 11
            pts.append(Vector((0.95 + 0.95 * cos(t), 2.3 + 0.95 * sin(t), 0.18)))
        pts.append(Vector((1.9, 1.7, 0.18)))
        b.tube(pts, False, Z, profil_cercle(6), 0.17, 0.17, 'Or', Mx)
        b.sphere(0.5, 8, 4, 'Perle', Mx @ T(0, 0.0, 0.5))
        l1 = [Vector((0.24 * cos(2 * pi * i / 10), -1.0 + 0.5 * sin(2 * pi * i / 10), 0.2))
              for i in range(10)]
        b.tube(l1, True, Z, profil_cercle(5), 0.09, 0.09, 'Or', Mx)
        l2 = [Vector((0, -1.55 + 0.5 * sin(2 * pi * i / 10), 0.3 + 0.24 * cos(2 * pi * i / 10)))
              for i in range(10)]
        b.tube(l2, True, X, profil_cercle(5), 0.09, 0.09, 'Or', Mx)
        b.lathe([(0.28, 0.0), (0.5, 0.45)], 8, 'Or', Mx @ T(0, -2.3, 0.5) @ Rx(-pi / 2))
        b.gemme('Rubis', 0.6, 0.34, 0.42, 8, Mx @ T(0, -2.95, 0.5), riche=True)
    return b.finir()


def gros_diamant():
    b = Constructeur('SM_Bijou_GrosDiamant')
    b.gemme('Diamant', 1.8, 0.95, 1.6, 10, None, riche=True, table=0.62, culet=0.22)
    return b.finir()


# ------------------------------------------------------------------ piece maitresse
def diademe():
    b = Constructeur('SM_Bijou_Diademe')
    R, n = 7.0, 24
    chemin = [Vector((R * cos(pi + pi * i / n), R * sin(pi + pi * i / n), 0.7)) for i in range(n + 1)]
    b.tube(chemin, False, Z, PROFIL_RECT, 0.25, 0.7, 'Or')
    hauteurs = [1.4, 1.8, 2.3, 2.9, 4.2, 2.9, 2.3, 1.8, 1.4]
    for k, h in enumerate(hauteurs):
        a = math.radians(190 + 20 * k)
        px, py = R * cos(a), R * sin(a)
        centre = (k == 4)
        r0, r1 = (0.9, 0.45) if centre else (0.42, 0.18)
        b.lathe([(r0, 1.3), (r1, 1.3 + h)], 6, 'Or', T(px, py, 0))
        ztop = 1.3 + h
        if centre:
            b.gemme('Saphir', 1.4, 1.0, 1.3, 8, T(px, py, ztop + 0.4), riche=True)
        else:
            b.gemme('Diamant', 0.45, 0.28, 0.36, 8, T(px, py, ztop + 0.15))
    for k in range(8):
        a = math.radians(200 + 20 * k)
        b.sphere(0.4, 8, 4, 'Perle', T(7.2 * cos(a), 7.2 * sin(a), 0.7))
    return b.finir()


# ------------------------------------------------------------------ presentoirs
def buste():
    """Buste de presentation : cou, epaules tombantes, ni tete ni bras, socle rond noir, velours bleu nuit."""
    b = Constructeur('SM_Bijou_Buste')
    b.lathe([(0, 0), (9.5, 0), (9.5, 1.2), (8.5, 2.0), (0, 2.0)], 24, 'Noir')

    def an(w, d, z, p):
        return anneau_carre(w, d, z, 28, p)
    anneaux = [an(9.0, 6.0, 1.9, 3.0), an(11.5, 7.0, 6.0, 3.0), an(13.0, 7.4, 11.0, 2.8),
               an(12.8, 7.0, 15.0, 2.6), an(10.0, 6.0, 17.0, 2.4), an(6.5, 4.6, 19.0, 2.2),
               an(3.6, 3.4, 21.0, 2.0), an(3.0, 3.0, 23.0, 2.0), an(3.0, 3.0, 28.5, 2.0),
               an(2.4, 2.4, 29.6, 2.0), an(1.2, 1.2, 30.0, 2.0)]
    b.ajouter(loft(anneaux), 'Velours', None, True)
    return b.finir()


def coussin_bague():
    """Coussin a bague : deux rouleaux de velours separes par une fente centrale nette."""
    b = Constructeur('SM_Bijou_CoussinBague')
    b.ajouter(loft([anneau_carre(3.7, 3.1, 0.0, 20, 5.0), anneau_carre(3.7, 3.1, 1.2, 20, 5.0)]),
              'Velours', None, True)
    for sg in (-1, 1):
        d = Vector((sg * 1.95, 0, 0))
        hs = [(1.7, 2.7, 1.0), (1.7, 2.7, 1.8), (1.55, 2.5, 2.7), (1.2, 2.0, 3.3), (0.7, 1.4, 3.5)]
        rings = [[p + d for p in anneau_carre(a_, b_, z_)] for (a_, b_, z_) in hs]
        b.ajouter(loft(rings), 'Velours', None, True)
    b.boite(0.35, 4.8, 0.1, 'Noir', T(0, 0, 1.15))
    return b.finir()


def plateau_montres():
    b = Constructeur('SM_Bijou_PlateauMontres')
    b.boite(32, 12, 1.0, 'Noir')
    for sx in (-15.7, 15.7):
        b.boite(0.6, 12, 1.6, 'Or', T(sx, 0, 0))
    for sy in (-5.7, 5.7):
        b.boite(32, 0.6, 1.6, 'Or', T(0, sy, 0))
    for cx in (-9.5, 0, 9.5):
        b.lathe([(3.5, 1.0), (3.5, 2.0), (3.2, 3.0), (2.0, 3.5), (0, 3.6)], 16, 'Velours',
                T(cx, 0, 0))
    return b.finir()


# (nom de fichier, fonction, categorie, palier)
CATALOGUE = [
    ('Alliance', alliance, 'Bague', 1),
    ('Solitaire', solitaire, 'Bague', 3),
    ('BagueRubis', bague_rubis, 'Bague', 3),
    ('BagueEmeraude', bague_emeraude, 'Bague', 2),
    ('GrosDiamant', gros_diamant, 'Pierre', 4),
    ('ColPerles', collier_perles, 'Collier', 1),
    ('ChainePendentif', chaine_pendentif, 'Collier', 2),
    ('Riviere', riviere, 'Collier', 3),
    ('Jonc', jonc, 'Bracelet', 1),
    ('Tennis', tennis, 'Bracelet', 3),
    ('MontreAcier', montre_acier, 'Montre', 2),
    ('MontreOr', montre_or, 'Montre', 3),
    ('MontreSport', montre_sport, 'Montre', 1),
    ('Boucles', boucles, 'Boucles', 2),
    ('Diademe', diademe, 'Piece maitresse', 4),
    ('Buste', buste, 'Presentoir', 0),
    ('CoussinBague', coussin_bague, 'Presentoir', 0),
    ('PlateauMontres', plateau_montres, 'Presentoir', 0),
]
