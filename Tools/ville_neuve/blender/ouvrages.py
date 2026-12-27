"""Les ouvrages de la ville neuve (fiche TASKS/TM3-ville-neuve.md, TM3d tâche 2) : tunnels (plancher des tranchées, tube
couvert, éclairage), piles des ponts, corps du barrage, glissières et séparateur de la voie rapide, marquages au sol.

Lu par maquette.py (après sol.py) ; les faces vont dans des « morceaux » rangés par tuile (sol.Morceau).
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commun as C  # noqa: E402  (ajoute Tools/ville_neuve au chemin)
import numpy as np  # noqa: E402

import formes as F  # noqa: E402
import plan as P  # noqa: E402
import sol as S  # noqa: E402

PAS_PILE_M = 35.0
EP_PILE_M = 2.4
MARGE_PILE_M = 12.0             # aucune pile à moins de 12 m du bord du lit
H_GLISSIERE = 0.8
EP_GLISSIERE = 0.25
DECALAGE_GLISSIERE_M = 0.6
H_SEPARATEUR = 0.9
EP_SEPARATEUR = 0.6
LOIN_GLISSIERE_M = 40.0
LARGEUR_TRAIT_M = 0.15
LARGEUR_RIVE_AUTOROUTE_M = 0.25
Z_MARQUAGE = 0.02
LARGEUR_LUMIERE_M = 0.6


class _Pose:
    """Petit outil : pose des faces orientées vers un point, dans un morceau, avec une matière."""

    def __init__(self, m):
        self.m = m

    def face(self, pts, matiere, vers):
        a, b, c = pts[0], pts[1], pts[2]
        u = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
        v = (c[0] - a[0], c[1] - a[1], c[2] - a[2])
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        mx = sum(x[0] for x in pts) / len(pts)
        my = sum(x[1] for x in pts) / len(pts)
        mz = sum(x[2] for x in pts) / len(pts)
        if n[0] * (vers[0] - mx) + n[1] * (vers[1] - my) + n[2] * (vers[2] - mz) < 0:
            pts = pts[::-1]
        self.m.face(pts, matiere)

    def dessus(self, pts, matiere):
        """Face qui regarde vers le haut."""
        mx = sum(x[0] for x in pts) / len(pts)
        my = sum(x[1] for x in pts) / len(pts)
        mz = max(x[2] for x in pts)
        self.face(pts, matiere, (mx, my, mz + 100))

    def dessous(self, pts, matiere):
        mx = sum(x[0] for x in pts) / len(pts)
        my = sum(x[1] for x in pts) / len(pts)
        mz = min(x[2] for x in pts)
        self.face(pts, matiere, (mx, my, mz - 100))

    def boite_le_long(self, ligne, zs, largeur, hauteur, matiere, dessus=True):
        """Une bande pleine (mur bas) de `largeur` m centrée sur la ligne, posée à zs, haute de `hauteur`."""
        g = P.decaler(ligne, largeur / 2)
        d = P.decaler(ligne, -largeur / 2)
        for i in range(len(ligne) - 1):
            z0, z1 = zs[i], zs[i + 1]
            c = ((ligne[i][0] + ligne[i + 1][0]) / 2, (ligne[i][1] + ligne[i + 1][1]) / 2, (z0 + z1) / 2 + hauteur / 2)
            for cote in (g, d):
                self.face([(cote[i][0], cote[i][1], z0), (cote[i + 1][0], cote[i + 1][1], z1),
                           (cote[i + 1][0], cote[i + 1][1], z1 + hauteur), (cote[i][0], cote[i][1], z0 + hauteur)],
                          matiere, _loin(c, (cote[i][0] + cote[i + 1][0]) / 2, (cote[i][1] + cote[i + 1][1]) / 2))
            if dessus:
                self.dessus([(g[i][0], g[i][1], z0 + hauteur), (g[i + 1][0], g[i + 1][1], z1 + hauteur),
                             (d[i + 1][0], d[i + 1][1], z1 + hauteur), (d[i][0], d[i][1], z0 + hauteur)], matiere)
        # bouts
        for i, k in ((0, 1), (len(ligne) - 1, -1)):
            z = zs[i]
            dirx, diry = ligne[i][0] - ligne[i + k][0], ligne[i][1] - ligne[i + k][1]
            self.face([(g[i][0], g[i][1], z), (d[i][0], d[i][1], z), (d[i][0], d[i][1], z + hauteur),
                       (g[i][0], g[i][1], z + hauteur)], matiere, (ligne[i][0] + dirx * 10, ligne[i][1] + diry * 10, z))


def _loin(c, x, y):
    """Un point au-delà de (x, y) vu du centre c (pour orienter une face vers l'extérieur)."""
    return (x + (x - c[0]) * 10, y + (y - c[1]) * 10, c[2])


# ---------------------------------------------------------------- tunnels

def tunnels(plan, tranchees, m, eclairage):
    pose, lum = _Pose(m), _Pose(eclairage)
    bilan = {"tube_m": 0.0, "tranchee_m": 0.0}
    for t in plan.troncons:
        if t.niveau != "TUNNEL":
            continue
        h = S.hauteur_tunnel(t)
        ch = t.type.chaussee
        w = ch + 2 * S.TROTTOIR_TUNNEL_M
        ouverts = set()
        for info in tranchees:
            if info["t"] is t:
                ouverts.update(range(info["i0"], info["i1"]))
        lignes = {d: P.decaler(t.points, d) for d in (-w / 2, -ch / 2, ch / 2, w / 2)}
        for i in range(len(t.points) - 1):
            z0, z1 = t.z[i], t.z[i + 1]

            def pt(d, k):
                q = lignes[d][k]
                return (q[0], q[1], t.z_au_point(q, plan.relief))

            for (d0, d1), mat in (((-w / 2, -ch / 2), "VN_Beton_Sol"), ((-ch / 2, ch / 2), "VN_Asphalte"), ((ch / 2, w / 2), "VN_Beton_Sol")):
                pose.dessus([pt(d0, i), pt(d0, i + 1), pt(d1, i + 1), pt(d1, i)], mat)
            longueur = t.s[i + 1] - t.s[i]
            if i in ouverts:
                bilan["tranchee_m"] += longueur
                continue
            bilan["tube_m"] += longueur
            axe = ((t.points[i][0] + t.points[i + 1][0]) / 2, (t.points[i][1] + t.points[i + 1][1]) / 2, (z0 + z1) / 2 + h / 2)
            for d in (-w / 2, w / 2):
                a, b = pt(d, i), pt(d, i + 1)
                pose.face([a, b, (b[0], b[1], b[2] + h), (a[0], a[1], a[2] + h)], "VN_Beton", axe)
            a, b, c, e = pt(-w / 2, i), pt(-w / 2, i + 1), pt(w / 2, i + 1), pt(w / 2, i)
            pose.dessous([(p[0], p[1], p[2] + h) for p in (a, b, c, e)], "VN_Beton")
            # éclairage : une bande claire au plafond, au-dessus de chaque sens
            for dl in (-ch / 4, ch / 4):
                l0 = P.decaler(t.points[i:i + 2], dl - LARGEUR_LUMIERE_M / 2)
                l1 = P.decaler(t.points[i:i + 2], dl + LARGEUR_LUMIERE_M / 2)
                zz0, zz1 = z0 + h - 0.05, z1 + h - 0.05
                lum.dessous([(l0[0][0], l0[0][1], zz0), (l0[1][0], l0[1][1], zz1), (l1[1][0], l1[1][1], zz1),
                             (l1[0][0], l1[0][1], zz0)], "VN_Lumiere")
        if t.type.terre_plein > 0:
            pose.boite_le_long(t.points, t.z, EP_SEPARATEUR, H_SEPARATEUR, "VN_Beton")
    return bilan


# ---------------------------------------------------------------- ponts et barrage

def _fond(plan, p):
    fl = plan.fleuve
    if fl.dans_eau(p):
        return fl.z_eau - 3.0
    if fl.sur_lit(p):
        return fl.z_quai
    return -3.0


def piles(plan, m):
    pose = _Pose(m)
    fl = plan.fleuve
    nb = 0
    for t in plan.troncons:
        if t.niveau != "PONT" or t.nom in S.BARRAGES:
            continue
        s_tot = t.longueur
        pas = 2.0
        sur = []
        d = 0.0
        while d <= s_tot:
            p = F._point_a(t.points, t.s, d)
            sur.append((d, fl.sur_lit(p)))
            d += pas
        runs, debut = [], None
        for d, ok in sur:
            if ok and debut is None:
                debut = d
            if not ok and debut is not None:
                runs.append((debut, d))
                debut = None
        if debut is not None:
            runs.append((debut, s_tot))
        for a, b in runs:
            a, b = a + MARGE_PILE_M, b - MARGE_PILE_M
            if b - a < 10:
                continue
            n = max(1, int((b - a) // PAS_PILE_M))
            for k in range(n):
                d = a + (b - a) * (k + 0.5) / n
                p = F._point_a(t.points, t.s, d)
                q = F._point_a(t.points, t.s, min(s_tot, d + 1.0))
                ux, uy = q[0] - p[0], q[1] - p[1]
                nu = math.hypot(ux, uy) or 1.0
                ux, uy = ux / nu, uy / nu
                vx, vy = -uy, ux
                demi_l = t.type.chaussee / 2 - 1.0
                demi_e = EP_PILE_M / 2
                z_haut = plan.relief.hauteur(p) - S.H_TABLIER
                z_bas = _fond(plan, p) - 0.5
                coins = [(p[0] + ux * eu + vx * el, p[1] + uy * eu + vy * el)
                         for eu, el in ((-demi_e, -demi_l), (demi_e, -demi_l), (demi_e, demi_l), (-demi_e, demi_l))]
                c = (p[0], p[1], (z_haut + z_bas) / 2)
                for i in range(4):
                    a2, b2 = coins[i], coins[(i + 1) % 4]
                    pose.face([(a2[0], a2[1], z_bas), (b2[0], b2[1], z_bas), (b2[0], b2[1], z_haut), (a2[0], a2[1], z_haut)],
                              "VN_Beton", _loin(c, (a2[0] + b2[0]) / 2, (a2[1] + b2[1]) / 2))
                nb += 1
    return nb


def barrage(plan, m):
    """Le corps du barrage : un mur plein sous la route du barrage, partout où elle passe sur l'eau."""
    pose = _Pose(m)
    fl = plan.fleuve
    longueur = 0.0
    for t in plan.troncons:
        if t.nom not in S.BARRAGES:
            continue
        sur = [fl.sur_lit(p) or plan.relief.dans_lac(p) for p in t.points]
        idx = [i for i, ok in enumerate(sur) if ok]
        if not idx:
            continue
        i0, i1 = max(0, idx[0] - 2), min(len(t.points) - 1, idx[-1] + 2)
        ligne = t.points[i0:i1 + 1]
        w = t.type.largeur
        zs_haut = [plan.relief.hauteur(p) - S.H_TABLIER for p in ligne]
        zs_bas = [min(_fond(plan, p), -4.0) - 1.0 for p in ligne]
        for cote in (w / 2, -w / 2):
            l = P.decaler(ligne, cote)
            for i in range(len(ligne) - 1):
                c = ((ligne[i][0] + ligne[i + 1][0]) / 2, (ligne[i][1] + ligne[i + 1][1]) / 2, 0.0)
                pose.face([(l[i][0], l[i][1], zs_bas[i]), (l[i + 1][0], l[i + 1][1], zs_bas[i + 1]),
                           (l[i + 1][0], l[i + 1][1], zs_haut[i + 1]), (l[i][0], l[i][1], zs_haut[i])], "VN_Beton",
                          _loin(c, (l[i][0] + l[i + 1][0]) / 2, (l[i][1] + l[i + 1][1]) / 2))
        longueur += P.longueurs(ligne)[-1]
    return longueur


# ---------------------------------------------------------------- voie rapide : glissières et séparateur

def _hors_zones(ligne, zones):
    """Les morceaux de la ligne hors des zones (point, rayon)."""
    morceaux, suite = [], []
    for p in ligne:
        if any(P.dist(p, c) < r for c, r in zones):
            if len(suite) >= 2:
                morceaux.append(suite)
            suite = []
        else:
            suite.append(p)
    if len(suite) >= 2:
        morceaux.append(suite)
    return morceaux


def voie_rapide(plan, m):
    pose = _Pose(m)
    bilan = {"glissieres_m": 0.0, "separateur_m": 0.0}
    for t in plan.troncons:
        if t.type.nom != "AUTOROUTE" or t.niveau not in ("SOL", "PONT"):
            continue
        jonctions = [(c, [n for n in noms if n != t.nom]) for c, noms, *_ in plan.carrefours if t.nom in noms]
        coupes = [(c, F._cotes(plan, t, c, autres)) for c, autres in jonctions]
        for cote in (1, -1):
            ligne = P.densifier(P.decaler(t.points, cote * (t.type.chaussee / 2 + DECALAGE_GLISSIERE_M)), 5.0)
            zones = [(c, LOIN_GLISSIERE_M) for c, cotes in coupes if cote in cotes]
            for morceau in _hors_zones(ligne, zones):
                zs = [plan.relief.hauteur(p) for p in morceau]
                pose.boite_le_long(morceau, zs, EP_GLISSIERE, H_GLISSIERE, "VN_Garde_Corps")
                bilan["glissieres_m"] += P.longueurs(morceau)[-1]
        if t.type.terre_plein > 0:
            zones = F.zones_carrefours(plan, F.MARGE_TERRE_PLEIN_M, F.LOIN_CARREFOUR_TERRE_PLEIN_M, sauf=t.nom)
            for morceau in _hors_zones(t.points, [(c, r + t.type.terre_plein / 2) for c, r in zones]):
                zs = [plan.relief.hauteur(p) + S.H_TERRE_PLEIN for p in morceau]
                pose.boite_le_long(morceau, zs, EP_SEPARATEUR, H_SEPARATEUR, "VN_Beton")
                bilan["separateur_m"] += P.longueurs(morceau)[-1]
    return bilan


# ---------------------------------------------------------------- marquages

def _z_ligne(plan, t, ligne):
    if t.niveau in ("SOL", "PONT"):
        a = np.array(ligne)
        return (S.relief_np(plan, a[:, 0], a[:, 1]) + Z_MARQUAGE).tolist()
    return [t.z_au_point(q, plan.relief) + Z_MARQUAGE for q in ligne]      # le plancher suit le dévers aux bouts


def _trait(pose, a, b, za, zb, largeur, matiere):
    ux, uy = b[0] - a[0], b[1] - a[1]
    n = math.hypot(ux, uy) or 1.0
    vx, vy = -uy / n * largeur / 2, ux / n * largeur / 2
    pose.dessus([(a[0] + vx, a[1] + vy, za), (b[0] + vx, b[1] + vy, zb), (b[0] - vx, b[1] - vy, zb),
                 (a[0] - vx, a[1] - vy, za)], matiere)


def marquages(plan, m):
    pose = _Pose(m)
    zones = F.zones_carrefours(plan, F.MARGE_MARQUAGE_M, F.LOIN_CARREFOUR_MARQUAGE_M)
    nb = 0
    for t in plan.troncons:
        ty = t.type
        if ty.nom in ("RUELLE", "PISTE"):
            continue
        # TG7 (27/12) : une route qui TRAVERSE un carrefour s'interrompt sur la largeur de l'autre rue, pas sur la sienne (sinon chaque petite
        # rue qui débouche effaçait 40 m de marquage d'une avenue : les « grands carrefours nus »)
        zones = F.zones_carrefours(plan, F.MARGE_MARQUAGE_M, F.LOIN_CARREFOUR_MARQUAGE_M, sauf=t.nom)
        continues, tirets = [], []
        if ty.sens_unique:
            w = ty.voies * ty.largeur_voie
            continues += [-w / 2, w / 2]
            tirets += [-w / 2 + k * ty.largeur_voie for k in range(1, ty.voies)]
        else:
            demi = ty.terre_plein / 2
            if demi > 0:
                continues += [-demi, demi]
            elif ty.voies == 1:
                tirets.append(0.0)               # rue à deux voies : ligne du milieu en tirets
            else:
                continues.append(0.0)
            for cote in (1, -1):
                tirets += [cote * (demi + k * ty.largeur_voie) for k in range(1, ty.voies)]
                continues.append(cote * (demi + ty.voies * ty.largeur_voie))
        if ty.nom in PROFIL_TYPES and t.niveau == "SOL":
            nb += profil_avenue(plan, pose, t, zones)
            continue
        largeur_rive = LARGEUR_RIVE_AUTOROUTE_M if ty.nom == "AUTOROUTE" else LARGEUR_TRAIT_M
        for d, en_tirets in [(d, False) for d in continues] + [(d, True) for d in tirets]:
            ligne = P.decaler(t.points, d)
            zs = _z_ligne(plan, t, ligne)
            s = P.longueurs(ligne)
            if en_tirets:
                k = 0.0
                while k + F.TIRET_M <= s[-1]:
                    a, b = F._point_a(ligne, s, k), F._point_a(ligne, s, k + F.TIRET_M)
                    mid = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
                    if not any(P.dist(mid, c) < r + (PASSAGE_RECUL_M + PASSAGE_BANDE[1] / 2 + 0.6 if ty.nom in PASSAGE_TYPES else 0.0) for c, r in zones):
                        za = _z_a(s, zs, k)
                        zb = _z_a(s, zs, k + F.TIRET_M)
                        _trait(pose, a, b, za, zb, LARGEUR_TRAIT_M, "VN_Peinture")
                        nb += 1
                    k += F.PAS_TIRET_M
            else:
                for i in range(len(ligne) - 1):
                    a, b = ligne[i], ligne[i + 1]
                    mid = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
                    if not any(P.dist(mid, c) < r + (PASSAGE_RECUL_M + PASSAGE_BANDE[1] / 2 + 0.6 if ty.nom in PASSAGE_TYPES else 0.0) for c, r in zones):
                        _trait(pose, a, b, zs[i], zs[i + 1], largeur_rive if abs(d) > 0.01 else LARGEUR_TRAIT_M,
                               "VN_Peinture")
                        nb += 1
    return nb + passages_pietons(plan, pose, zones)


PROFIL_TYPES = {"AVENUE", "BOULEVARD"}
CYCLABLE, PEINTURE = "VN_Piste_Cyclable", "VN_Peinture"
PLACE_M = 5.8                    # une place de stationnement le long du trottoir (les voitures garées sont à 11 m de l'axe)


def profil_avenue(plan, pose, t, zones):
    """27/12 : la chaussée de 24 m des avenues était une plaque nue de bord à bord. Son profil, en peinture seulement (rien de solide : la
    conduite, la circulation et la police ne changent pas), de l'axe vers le trottoir, de chaque côté :
      0 à 0,9 m bande centrale hachurée (sans terre-plein) ; deux voies ; 8,0 à 9,7 m piste cyclable ; 9,9 à 12 m stationnement.
    Lignes d'arrêt et flèches à l'entrée des carrefours, du côté où l'on arrive (on roule à droite)."""
    ty, demi, nb = t.type, t.type.terre_plein / 2, 0
    s = P.longueurs(t.points)
    # TG7 : les lignes s'arrêtent 60 cm avant le passage piéton (elles le traversaient)
    libre = [k for k in _pas(s[-1], 1.0) if not any(P.dist(F._point_a(t.points, s, k), c) < r + PASSAGE_RECUL_M + PASSAGE_BANDE[1] / 2 + 0.6 for c, r in zones)]
    if not libre:
        return 0

    def coin(k, d):
        """Le point à la distance k le long de la route, d mètres à droite de l'axe quand on la suit (à gauche : négatif ; le repère
        d'Unreal est à main gauche)."""
        a, b = F._point_a(t.points, s, max(0.0, k - 0.5)), F._point_a(t.points, s, min(s[-1], k + 0.5))
        n = P.dist(a, b) or 1.0
        p = F._point_a(t.points, s, k)
        q = (p[0] - (b[1] - a[1]) / n * d, p[1] + (b[0] - a[0]) / n * d)
        return q

    def zed(q, bas):
        return t.z_au_point(q, plan.relief) + Z_MARQUAGE - bas

    def pave(k0, k1, d0, d1, matiere=PEINTURE, biais=0.0, bas=0.0):
        nonlocal nb
        pts = [coin(k0, d0), coin(k1, d0), coin(k1 + biais, d1), coin(k0 + biais, d1)]
        pose.dessus([(q[0], q[1], zed(q, bas)) for q in pts], matiere)
        nb += 1

    def bande(d, largeur, matiere=PEINTURE, plein=None, pas=None, bas=0.0):
        """Une ligne à d mètres de l'axe : continue par mètre courant, ou en tirets de `plein` mètres tous les `pas` mètres."""
        for k in libre:
            if plein is None:
                pave(k, min(s[-1], k + 1.0), d - largeur / 2, d + largeur / 2, matiere, bas=bas)
            elif k % pas < 0.5 and k + plein <= s[-1] and all(k + j in permis for j in range(int(plein))):
                pave(k, k + plein, d - largeur / 2, d + largeur / 2, matiere, bas=bas)

    permis = set(libre)
    if demi > 0:
        for d in (-demi, demi):
            bande(d, LARGEUR_TRAIT_M)
    else:
        for d in (-0.9, 0.9):
            bande(d, LARGEUR_TRAIT_M)
        for k in libre:
            if k % 4 < 0.5 and k + 2 in permis:
                pave(k, k + 0.45, -0.82, 0.82, biais=1.4)
    for cote in (1, -1):
        bande(cote * (demi + 4.4), LARGEUR_TRAIT_M, plein=F.TIRET_M, pas=F.PAS_TIRET_M)
        bande(cote * (demi + 8.0), 0.25)
        bande(cote * (demi + 8.92), 1.58, CYCLABLE, bas=0.012)
        bande(cote * (demi + 9.8), 0.12)
        for k in libre:
            # les séparations des places, en T
            if k % PLACE_M < 1.0 and k + 1 in permis:
                j = k - k % PLACE_M + PLACE_M
                if j <= s[-1]:
                    pave(j - 0.06, j + 0.06, cote * (demi + 9.8), cote * (demi + 11.7))
        for k in libre:
            # un vélo stylisé tous les 40 m : deux roues et un cadre
            if k % 40 == 20 and k + 3 in permis:
                axe = cote * (demi + 8.9)
                for r in (0.0, 1.3):
                    _anneau(pose, coin, zed, k + r, axe, 0.42)
                    nb += 1
                pave(k + 0.2, k + 1.1, axe - 0.05, axe + 0.05, biais=0.0)
    # les entrées de carrefour : l'arrêt derrière le passage piéton, puis une flèche par voie
    for bout, sens in ((0, -1), (-1, 1)):
        fin = t.points[bout]
        c, r = min(zones, key=lambda z_: P.dist(fin, z_[0]))
        if P.dist(fin, c) > r + 1.0:
            continue
        arret = r + PASSAGE_RECUL_M + PASSAGE_BANDE[1] / 2 + 1.2
        if arret + 25.0 > s[-1] / 2:
            continue
        en_k = (lambda d_: d_) if bout == 0 else (lambda d_: s[-1] - d_)
        droite = sens                                         # le côté où l'on arrive : à droite dans son sens de marche
        k0, k1 = sorted((en_k(arret), en_k(arret + 0.5)))
        pave(k0, k1, droite * (demi + 1.0), droite * (demi + 7.9))
        for voie, tourne in ((2.65, 1), (6.2, 0)):
            for recul in (9.0, 24.0):
                pointe, talon = en_k(arret + recul), en_k(arret + recul + 4.2)
                axe, dk = droite * (demi + voie), (pointe - talon) / 4.2
                a_, b_ = sorted((talon, talon + dk * 2.9))
                pave(a_, b_, axe - 0.09, axe + 0.09)
                tete = [coin(pointe, axe), coin(talon + dk * 2.8, axe - 0.42), coin(talon + dk * 2.8, axe + 0.42)]
                pose.dessus([(q[0], q[1], zed(q, 0.0)) for q in tete], PEINTURE)
                nb += 1
                if tourne:
                    # tout droit ou à gauche : une branche vers l'axe de la route
                    vers = -droite
                    a_, b_ = sorted((talon + dk * 1.2, talon + dk * 1.4))
                    d0, d1 = sorted((axe, axe + vers * 0.75))
                    pave(a_, b_, d0, d1)
                    k = talon + dk * 1.3
                    tete = [coin(k, axe + vers * 1.35), coin(k - 0.4, axe + vers * 0.7), coin(k + 0.4, axe + vers * 0.7)]
                    pose.dessus([(q[0], q[1], zed(q, 0.0)) for q in tete], PEINTURE)
                    nb += 1
    return nb


def _pas(fin, pas):
    k, sortie = 0.0, []
    while k < fin:
        sortie.append(k)
        k += pas
    return sortie


def _anneau(pose, coin, zed, k, d, rayon, cotes=12, trait=0.09):
    """Une roue peinte au sol, centrée à k mètres le long de la route et d mètres de l'axe."""
    for i in range(cotes):
        a0, a1 = 2 * math.pi * i / cotes, 2 * math.pi * (i + 1) / cotes
        pts = [coin(k + math.cos(a) * r, d + math.sin(a) * r) for a, r in ((a0, rayon), (a1, rayon), (a1, rayon - trait), (a0, rayon - trait))]
        pose.dessus([(q[0], q[1], zed(q, 0.0)) for q in pts], "VN_Peinture")


PASSAGE_TYPES = {"RUE", "PETITE_RUE", "AVENUE", "BOULEVARD", "QUAI_HAUT"}
PASSAGE_RECUL_M = 2.5            # du bord de la zone du carrefour au milieu du passage
PASSAGE_BANDE = (0.5, 3.0)       # une bande : 0,5 m de large, 3 m dans le sens de la route, une tous les 1 m


def passages_pietons(plan, pose, zones):
    """TM3g (comparaison du 05/11) : un passage piéton à chaque bras de carrefour des rues de ville : bandes blanches de 0,5 m dans le
    sens de la route, sur toute la largeur de la chaussée, à 2,5 m du carrefour."""
    nb = 0
    poses = []                                               # (centre, demi-largeur) des passages déjà peints
    for t in plan.troncons:
        ty = t.type
        if ty.nom not in PASSAGE_TYPES or t.niveau != "SOL" or len(t.points) < 2:
            continue
        s = P.longueurs(t.points)
        zones = F.zones_carrefours(plan, F.MARGE_MARQUAGE_M, F.LOIN_CARREFOUR_MARQUAGE_M, sauf=t.nom)
        # TG7 (27/12) : un passage des deux côtés de chaque carrefour que la rue touche, au bout comme en chemin
        bras = []
        for c, r in zones:
            i = min(range(len(t.points)), key=lambda j: P.dist(t.points[j], c))
            if P.dist(t.points[i], c) < 6.0:
                bras += [(c, s[i] - r - PASSAGE_RECUL_M), (c, s[i] + r + PASSAGE_RECUL_M)]
        for c, k in bras:
            if not (PASSAGE_BANDE[1] < k < s[-1] - PASSAGE_BANDE[1]):
                continue
            p = F._point_a(t.points, s, k)
            if any(P.dist(p, c2) < r2 + PASSAGE_BANDE[1] for c2, r2 in zones if c2 != c):
                continue                                     # tronçon trop court : le passage tomberait dans l'autre carrefour
            a = F._point_a(t.points, s, k - 1.0)
            b = F._point_a(t.points, s, k + 1.0)
            u = (b[0] - a[0], b[1] - a[1])
            lu = (u[0] ** 2 + u[1] ** 2) ** 0.5 or 1.0
            u = (u[0] / lu, u[1] / lu)
            n = (-u[1], u[0])
            demi = ty.chaussee / 2 - 0.6
            if any(P.dist(p, q) < max(demi, dq) + 2.0 for q, dq in poses):
                continue                                     # deux rues qui arrivent en biais : un seul passage (photo 22)
            poses.append((p, demi))
            off = -demi + PASSAGE_BANDE[0] / 2
            while off <= demi - PASSAGE_BANDE[0] / 2 + 1e-6:
                q = (p[0] + n[0] * off, p[1] + n[1] * off)
                qa = (q[0] - u[0] * PASSAGE_BANDE[1] / 2, q[1] - u[1] * PASSAGE_BANDE[1] / 2)
                qb = (q[0] + u[0] * PASSAGE_BANDE[1] / 2, q[1] + u[1] * PASSAGE_BANDE[1] / 2)
                _trait(pose, qa, qb, t.z_au_point(qa, plan.relief) + Z_MARQUAGE,
                       t.z_au_point(qb, plan.relief) + Z_MARQUAGE, PASSAGE_BANDE[0], "VN_Peinture")
                nb += 1
                off += 2 * PASSAGE_BANDE[0]
    return nb


def _z_a(s, zs, d):
    import bisect
    i = min(len(s) - 1, max(1, bisect.bisect_left(s, d)))
    u = (d - s[i - 1]) / ((s[i] - s[i - 1]) or 1.0)
    return zs[i - 1] + (zs[i] - zs[i - 1]) * u


def construire(plan, tranchees):
    """Rend (morceaux, bilan) : ouvrages (béton, glissières), marquages, éclairage des tunnels."""
    ouv, marq, lum = S.Morceau(), S.Morceau(), S.Morceau()
    bilan = {}
    bilan.update(tunnels(plan, tranchees, ouv, lum))
    bilan["piles"] = piles(plan, ouv)
    bilan["barrage_m"] = round(barrage(plan, ouv))
    bilan.update(voie_rapide(plan, ouv))
    bilan["traits"] = marquages(plan, marq)
    return {"VN_Ouvrages": ouv, "VN_Marquages": marq, "VN_Eclairage": lum}, bilan


def main():
    """Les marquages seuls (10 s), sans refaire la ville : blender.exe -b --python Tools/ville_neuve/blender/ouvrages.py -- marquages
    Avant : BLENDER_USER_EXTENSIONS=<un dossier vide> ; scene_vide() remet Blender à zéro et, sans cela, il retire les modules des
    extensions du créateur (27/12, Bonsai ; un démarrage normal de Blender les remet).
    Sortie : Saved/Claude/TM3/blender/sol/VN_Marquages_*.fbx ; pose : Tools/ville_neuve/poser_marquages.py (éditeur ouvert, MCP)."""
    C.scene_vide()
    plan = P.Plan()
    plan.analyser()
    m = S.Morceau()
    nb = marquages(plan, m)
    coll = C.collection("Marquages")
    os.makedirs(os.path.join(C.SORTIE, "sol"), exist_ok=True)
    for (i, j), t in sorted(m.tuiles.items()):
        noms = sorted(set(t["mats"]))
        rang = {n: k for k, n in enumerate(noms)}
        ob = C.maillage(f"VN_Marquages_{i}{j}", t["liste"], t["faces"], [rang[x] for x in t["mats"]], noms, coll, lisse=False, uv=t["uv"], couleurs=t["couleurs"])
        C.exporter_fbx([ob], os.path.join(C.SORTIE, "sol", ob.name + ".fbx"))
        C.note(f"{ob.name} : {len(ob.data.polygons)} faces, {noms}")
    C.note(f"fini : {nb} traits")


if __name__ == "__main__":
    main()
