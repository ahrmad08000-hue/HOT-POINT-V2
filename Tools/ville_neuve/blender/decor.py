"""Le décor autour de la carte (fiche TASKS/TM3-ville-neuve.md, TM3g lot B) : la mer jusqu'à l'horizon, la côte qui continue en
caps de part et d'autre de la baie, les montagnes (bruit en crêtes : falaises de roche, forêts, neige au sommet au nord).

Hors de la zone de jeu (murs invisibles au bord de la carte) : aucune collision dans Unreal. Raccord exact au bord du sol (le
rectangle plan.X_MIN..X_MAX, Y_MIN..Y_MAX depuis l'étape 1, 12/11) : sur le bord, la hauteur est celle du sol de la carte (relief,
ou fond de la mer), puis le décor s'en écarte en douceur sur RACCORD_M. Les anneaux du décor sont des rectangles concentriques.
Repère du plan (m, x vers le nord, y vers l'est). Écrit aussi des arbres sur le bas des pentes (ajoutés à arbres.csv).
"""
import math
import os

import numpy as np

import bruit as Br
import commun as C
import plan as P
import sol as S

LOIN_M = 14000.0           # le relief du décor va jusque-là ; au-delà, la mer (MER_LOIN_M) et le ciel
MER_LOIN_M = 400000.0     # au-delà, plus de bande grise à l'horizon (comparaison du 05/11)
PAS_BORD_M = 20.0          # pas du maillage le long du bord et juste derrière
CROISSANCE = 1.07          # le pas grandit de 7 % par rangée en s'éloignant de la carte
PAS_MAX_M = 120.0          # silhouettes nettes (juges du 06/11 : « montagnes floues », puis « en facettes » à 260 m)
RACCORD_M = 250.0          # le décor quitte la hauteur du bord de la carte en douceur sur cette distance
PENTE_CAP = {"E": 0.35, "O": 0.22}     # la côte s'avance vers le sud en s'éloignant de la carte : deux caps encadrent la baie
NEIGE_M = 1250.0
GRAINE = 2026
ARBRES_LARGEUR_M = 700.0   # des arbres en volume sur le bas des pentes, jusqu'à cette distance du bord
ARBRES_NOMBRE = 14000
TALUS_ARBRES_M = 26.0      # (avant le 12/11) ; depuis l'étape 1 : une forêt sur la bande nue entre les murs et le bord du sol
TALUS_ARBRES = 3500
TEXTURE = os.path.join(C.SORTIE, "textures", "decor_detail.png")
RACCORD_COULEUR_M = 550.0  # tours 18 et 20 : le décor quitte la teinte de l'herbe du bord de la carte sur cette distance
RACCORD_POIDS = 0.0        # tour 22 : coupé (vu du ciel, la bande claire dessinait un cadre autour de la carte : juges du tour 21)

TEINTES = {          # sRGB : forêt sombre et claire, prairie, roche, roche sombre, neige, sable, fond de mer
    # tour 20 : roche en calcaire clair (juges du tour 16 : « maquis, calcaire clair, falaises » ; la roche grise virait au rose)
    "foret": "#2A4722", "foret_claire": "#4C6B2D", "prairie": "#5E7A3C", "roche": "#A29D91", "roche_sombre": "#76716A",
    "neige": "#EEF0F2", "sable": "#D6C49A", "fond": "#5A7468",
}


def _dans_polygone(x, y, poly):
    """Vrai pour chaque point (x, y) dans le polygone (règle du rayon, en tableaux)."""
    dedans = np.zeros(x.shape, dtype=bool)
    n = len(poly)
    for k in range(n):
        (xa, ya), (xb, yb) = poly[k], poly[(k + 1) % n]
        croise = (ya > y) != (yb > y)
        with np.errstate(divide="ignore", invalid="ignore"):
            xi = xa + (y - ya) * (xb - xa) / (yb - ya)
        dedans ^= croise & (x < xi)
    return dedans


class Relief:
    """Hauteur du décor en tout point (tableaux), et ce qu'il y a dessus."""

    def __init__(self, plan):
        self.plan = plan
        mer, self.z_eau = plan.relief.mers[0]
        self.mer = mer
        # où la côte de la carte touche ses bords est et ouest
        self.x_cote = {"E": max(px for px, py in mer if abs(py - P.Y_MAX) < 1),
                       "O": max(px for px, py in mer if abs(py - P.Y_MIN) < 1)}
        self.bruit = Br.Perlin(GRAINE)
        self.bruit2 = Br.Perlin(GRAINE + 1)

    def terre(self, x, y):
        """Distance signée à la côte prolongée (m) : > 0 sur la terre."""
        est = self.x_cote["E"] - PENTE_CAP["E"] * np.maximum(0.0, y - P.Y_MAX - 700.0)
        ouest = self.x_cote["O"] - PENTE_CAP["O"] * np.maximum(0.0, P.Y_MIN - y - 700.0)
        xc = np.where(y > P.CY, est, ouest)
        dehors = np.hypot(x - np.clip(x, P.X_MIN, P.X_MAX), y - np.clip(y, P.Y_MIN, P.Y_MAX))
        xc = xc + (280.0 * self.bruit.fbm(y / 950.0, x / 950.0 + 3.0, 4) + 70.0 * self.bruit2.fbm(y / 230.0, x / 230.0, 3)) \
            * Br.lisse(300.0, 1200.0, dehors)
        return x - xc

    def hauteur(self, x, y):
        cx, cy = np.clip(x, P.X_MIN, P.X_MAX), np.clip(y, P.Y_MIN, P.Y_MAX)
        dehors = np.hypot(x - cx, y - cy)
        # le bord de la carte : la hauteur exacte du sol (relief, ou fond de la mer si le bord est dans la mer)
        groupes = S.hauteurs(self.plan, np.column_stack([cx, cy]))
        en_mer = _dans_polygone(cx, cy, self.mer)
        z_bord = np.where(en_mer, groupes[S.G_MER], groupes[S.G_RELIEF])
        # les montagnes : hautes au nord, collines ailleurs ; elles naissent à quelques centaines de mètres du bord
        nord = Br.lisse(-300.0, 1600.0, x)
        amp = 110.0 + 260.0 * Br.lisse(300.0, 3500.0, dehors) + 820.0 * nord * Br.lisse(400.0, 5000.0, dehors)
        # arêtes et ravines ; arêtes arrondies et pas de détail plus fin que ~2 mailles (06/11 : « dents de scie » au loin)
        m = self.bruit.crete(x / 2600.0, y / 2600.0, 5, douceur=0.12) + \
            0.18 * self.bruit2.crete(x / 650.0 + 9.0, y / 650.0, 3, douceur=0.12) + \
            0.06 * self.bruit.crete(x / 240.0 + 2.0, y / 240.0 + 5.0, 2, douceur=0.12) * (1.0 - Br.lisse(600.0, 2500.0, dehors))
        colline = 0.5 + 0.5 * self.bruit2.fbm(x / 900.0, y / 900.0, 4)
        # tour 20 (juges : « cacher le plateau carré ») : les collines montaient dès le bord, la carte semblait posée dans un bac ;
        # une bande presque plate de 150 m continue la plaine, puis le relief monte plus lentement (sur 900 m au lieu de 350)
        haut = np.maximum(z_bord, self.z_eau + 2.0) + amp * (0.75 * m + 0.25 * colline) * Br.lisse(40.0, 900.0, dehors)
        # une haute chaîne au loin, au nord (sommets vers 2 000 m, enneigés), derrière les premières montagnes
        haut = haut + 1150.0 * self.bruit.crete(x / 3400.0 + 4.0, y / 3400.0, 4, douceur=0.1) * Br.lisse(5500.0, 9500.0, x)
        # la côte : plages en pente douce, falaises par endroits ; puis le fond de la mer
        t = self.terre(x, y)
        falaise = Br.lisse(0.15, 0.45, self.bruit2(x / 700.0 + 7.0, y / 700.0))
        douceur = 350.0 - 260.0 * falaise
        z_cote = self.z_eau + 1.2
        sur_terre = z_cote + (haut - z_cote) * Br.lisse(0.0, 1.0, t / douceur)
        sous_mer = z_cote - 3.5 * Br.lisse(0.0, 40.0, -t) - np.minimum(45.0, 0.04 * np.maximum(0.0, -t))
        z = np.where(t > 0, sur_terre, sous_mer)
        # raccord au bord de la carte
        return z_bord + (z - z_bord) * Br.lisse(0.0, RACCORD_M, dehors), t, dehors


def couleurs(z, pente_deg, t, x, y, bruit, z_eau):
    lin = {k: np.array(C.lineaire(v)) for k, v in TEINTES.items()}
    n1 = bruit.fbm(x / 350.0, y / 350.0, 4)
    n2 = bruit.fbm(x / 90.0 + 40.0, y / 90.0, 3)
    foret = lin["foret"] + (lin["foret_claire"] - lin["foret"]) * Br.lisse(-0.3, 0.5, n1)[:, None]
    prairie = Br.lisse(0.25, 0.6, n2) * Br.lisse(260.0, 80.0, z) * Br.lisse(18.0, 8.0, pente_deg)
    c = foret + (lin["prairie"] - foret) * prairie[:, None]
    roche = np.clip(Br.lisse(36.0, 50.0, pente_deg + 10.0 * n2) + Br.lisse(1100.0, 1300.0, z), 0.0, 1.0)
    teinte_roche = lin["roche"] + (lin["roche_sombre"] - lin["roche"]) * Br.lisse(-0.4, 0.4, n1)[:, None]
    c = c + (teinte_roche - c) * roche[:, None]
    neige = Br.lisse(NEIGE_M - 90.0, NEIGE_M + 90.0, z + 120.0 * n1) * Br.lisse(48.0, 34.0, pente_deg)
    c = c + (lin["neige"] - c) * neige[:, None]
    sable = Br.lisse(45.0, 10.0, t) * Br.lisse(z_eau + 6.0, z_eau + 2.0, z) * (t > -5)
    c = c + (lin["sable"] - c) * sable[:, None]
    fond = Br.lisse(z_eau + 0.5, z_eau - 1.5, z)
    c = c + (lin["fond"] - c) * fond[:, None]
    return c / 0.78, {"roche": roche, "neige": neige, "sable": sable, "fond": fond, "prairie": prairie}


def texture_detail():
    """Grain du décor (1024², sans couture, gris autour de 0,78) : bouquets d'arbres vus de loin, rides de la roche."""
    import facades as F
    n = 1024
    a = Br.tuile(n, GRAINE + 5, cellules=16, octaves=5, gain=0.55)
    b = Br.tuile(n, GRAINE + 9, cellules=64, octaves=3, gain=0.5)
    v = np.clip(0.60 + 0.30 * a + 0.14 * (b - 0.5), 0.45, 1.0)
    t = F.Toile.__new__(F.Toile)
    t.w = t.hp = n
    t.c = np.ones((n, n, 4))
    t.c[..., 0] = t.c[..., 1] = t.c[..., 2] = v
    os.makedirs(os.path.dirname(TEXTURE), exist_ok=True)
    t.enregistrer(TEXTURE)
    return TEXTURE


# tour 21 (juges des tours 16 et 19 : « forêts en bâtons morts » de loin, « pins parasols, chênes verts, garrigue ») : les arbres
# du décor (hors de la zone de jeu, vus de loin) sont des arbres stylisés PLEINS, sans cartes à transparence qui s'effacent au
# loin : résineux en trois cônes, pin parasol en ombrelle, chêne vert en boule ; feuillage en couleurs de sommets (VN_Feuille)
LOINTAINS = {   # nom -> (tronc : hauteur, rayon), couronnes, teintes sRGB (bas, haut)
    "CONIFERE_LOIN": ((3.0, 0.3), [("cone", 2.0, 8.6, 3.7), ("cone", 5.4, 12.2, 2.9), ("cone", 8.8, 15.6, 2.1)], ("#26452A", "#4A7340")),
    "PIN_LOIN": ((8.6, 0.34), [("ombrelle", 9.9, 1.9, 5.6)], ("#365A2C", "#638A45")),
    "FEUILLU_LOIN": ((4.2, 0.34), [("boule", 6.9, 3.3, 4.3)], ("#36552A", "#5E7F3E")),
    # tour 22 (juges du tour 21 : « pins parasols, oliviers, cyprès, de tailles variées ; plus de forêts en blocs »)
    "CYPRES_LOIN": ((1.5, 0.22), [("boule", 8.0, 6.6, 1.35)], ("#2A4528", "#476B39")),
    "OLIVIER_LOIN": ((2.2, 0.3), [("boule", 3.9, 1.9, 3.0)], ("#5E6B4C", "#8D9A72")),
}


def modeles_lointains(coll):
    """Les modèles des arbres lointains (cachés sous la carte, z = -520 m : exporter.py les prend pour des modèles)."""
    import arbres3d as A3
    rng = np.random.default_rng(GRAINE + 21)
    sortie = {}
    for nom, ((h_tronc, r_tronc), couronnes, (bas, haut)) in LOINTAINS.items():
        s, f, mats, cols = [], [], [], []
        c_bas, c_haut = np.array(C.lineaire(bas)), np.array(C.lineaire(haut))
        blanc = np.ones(3)

        def anneau(z, r, n, decal=0.0, bruit=0.0):
            debut = len(s)
            for k in range(n):
                a = 2 * math.pi * (k + decal) / n
                rr = r * (1 + bruit * rng.uniform(-1, 1))
                s.append((rr * math.cos(a), rr * math.sin(a), z))
            return debut

        def tube(z0, z1, r0, r1, n, mat, couleur):
            i0 = anneau(z0, r0, n)
            i1 = anneau(z1, r1, n)
            cols.extend([couleur] * (2 * n))
            for k in range(n):
                f.append((i0 + k, i0 + (k + 1) % n, i1 + (k + 1) % n, i1 + k))
                mats.append(mat)

        tube(-0.4, h_tronc + 0.6, r_tronc, r_tronc * 0.7, 6, 0, blanc)
        for genre, a_, b_, r_ in couronnes:
            if genre == "cone":                             # base à a_, pointe à b_, rayon r_
                n = 10
                i0 = anneau(a_, r_, n, bruit=0.12)
                cols.extend([c_bas * rng.uniform(0.85, 1.1)] * n)
                ip = len(s)
                s.append((0.0, 0.0, b_))
                cols.append(c_haut)
                ic = len(s)
                s.append((0.0, 0.0, a_ + 0.3))
                cols.append(c_bas * 0.8)
                for k in range(n):
                    f.append((i0 + k, i0 + (k + 1) % n, ip))
                    f.append((i0 + (k + 1) % n, i0 + k, ic))
                    mats += [1, 1]
            else:                                           # ombrelle ou boule : ellipsoïde (centre a_, demi-hauteur b_, rayon r_)
                n, m = 12, 6
                anneaux = []
                for j in range(1, m):
                    t = j / m
                    z = a_ + b_ * math.cos(math.pi * t)
                    r = r_ * math.sin(math.pi * t) ** (0.7 if genre == "ombrelle" else 1.0)
                    anneaux.append(anneau(z, r, n, decal=0.5 * (j % 2), bruit=0.1))
                    cols.extend([c_bas + (c_haut - c_bas) * (1 - t)] * n)
                ih, ib = len(s), len(s) + 1
                s.append((0.0, 0.0, a_ + b_))
                s.append((0.0, 0.0, a_ - b_ * (0.55 if genre == "ombrelle" else 1.0)))
                cols += [c_haut, c_bas * 0.8]
                for k in range(n):
                    f.append((anneaux[0] + k, anneaux[0] + (k + 1) % n, ih))
                    f.append((anneaux[-1] + (k + 1) % n, anneaux[-1] + k, ib))
                    mats += [1, 1]
                for j in range(len(anneaux) - 1):
                    a0, a1 = anneaux[j], anneaux[j + 1]
                    for k in range(n):
                        f.append((a0 + k, a1 + k, a1 + (k + 1) % n, a0 + (k + 1) % n))
                        mats.append(1)
        ob = C.maillage("VN_Arbre_" + nom.capitalize(), s, f, mats, [A3.ECORCE, A3.FEUILLE], coll, lisse=True,
                        angle_vif_deg=70.0, couleurs_sommets=np.array(cols))
        ob.location = (0, 0, -520)
        sortie[nom] = ob
    return sortie


def arbres(rel, nombre=ARBRES_NOMBRE):
    """Arbres en volume sur le bas des pentes autour de la carte (forêt, ni roche ni neige ni sable)."""
    rng = np.random.default_rng(GRAINE + 3)
    n = nombre * 6
    cote = rng.integers(0, 4, n)
    le_long_y = rng.uniform(P.Y_MIN - ARBRES_LARGEUR_M, P.Y_MAX + ARBRES_LARGEUR_M, n)     # côtés nord et sud
    le_long_x = rng.uniform(P.X_MIN - ARBRES_LARGEUR_M, P.X_MAX + ARBRES_LARGEUR_M, n)     # côtés est et ouest
    loin = 15.0 + rng.uniform(0, 1, n) ** 1.6 * ARBRES_LARGEUR_M
    x = np.select([cote == 0, cote == 1, cote == 2, cote == 3], [P.X_MAX + loin, P.X_MIN - loin, le_long_x, le_long_x])
    y = np.select([cote == 0, cote == 1, cote == 2, cote == 3], [le_long_y, le_long_y, P.Y_MAX + loin, P.Y_MIN - loin])
    z, t, dehors = rel.hauteur(x, y)
    pas = 2.0
    zx = (rel.hauteur(x + pas, y)[0] - rel.hauteur(x - pas, y)[0]) / (2 * pas)
    zy = (rel.hauteur(x, y + pas)[0] - rel.hauteur(x, y - pas)[0]) / (2 * pas)
    pente = np.degrees(np.arctan(np.hypot(zx, zy)))
    _, poids = couleurs(z, pente, t, x, y, rel.bruit, rel.z_eau)
    garde = (dehors > 12.0) & (t > 25.0) & (z > rel.z_eau + 3.0) & (pente < 32.0) & (poids["roche"] < 0.3) & \
            (poids["neige"] < 0.2) & (poids["prairie"] < 0.5) & (rng.random(n) < 0.35 + 0.65 * Br.lisse(-0.2, 0.3, rel.bruit.fbm(x / 250.0, y / 250.0, 3)))
    idx = np.flatnonzero(garde)[:nombre]
    sortie = []
    for i in idx:
        r_ = rng.random()                                   # tour 21 : arbres lointains pleins (pins parasols, chênes verts)
        if dehors[i] < 120.0:                               # près du bord (vu de la route) : les arbres détaillés
            genre = "CONIFERE" if r_ < 0.75 else "PIN"
        else:
            genre = ("CONIFERE_LOIN" if r_ < 0.25 else "FEUILLU_LOIN" if r_ < 0.52 else "PIN_LOIN" if r_ < 0.78
                     else "CYPRES_LOIN" if r_ < 0.88 else "OLIVIER_LOIN")
        # tour 18 : plus grands (houppiers qui se touchent : une masse de forêt de loin, pas des troncs isolés), même nombre
        sortie.append((genre, float(x[i]), float(y[i]), float(z[i]) - 0.8, float(rng.uniform(0, 360)), float(rng.uniform(0.9, 2.1))))
    # la bande nue entre les murs (plan.CONTOUR) et le bord du sol, dedans : une forêt (étape 1 : les murs ne se voient pas)
    n = 30000
    x = rng.uniform(P.X_MIN + 3.0, P.X_MAX - 3.0, n)
    y = rng.uniform(P.Y_MIN + 3.0, P.Y_MAX - 3.0, n)
    zr = S.relief_np(rel.plan, x, y)
    hors_jeu = ~_dans_polygone(x, y, P.CONTOUR)
    loin_du_mur = np.array([P.distance_polygone((a, b), P.CONTOUR) > 4.0 for a, b in zip(x, y)])
    garde = hors_jeu & loin_du_mur & ~_dans_polygone(x, y, rel.mer)
    for i in np.flatnonzero(garde)[:TALUS_ARBRES]:
        genre = "CONIFERE" if rng.random() < 0.45 else ("FEUILLU" if rng.random() < 0.6 else "PIN")
        sortie.append((genre, float(x[i]), float(y[i]), float(zr[i]) - 0.6, float(rng.uniform(0, 360)), float(rng.uniform(0.85, 1.3))))
    return sortie


def anneaux():
    """Rectangles concentriques autour du sol de la carte : (écart o au bord du sol, pas s) ; le premier suit le bord tous les
    PAS_BORD_M, le pas grandit ensuite de CROISSANCE par anneau (mailles à peu près carrées : pas de longues faces qui strient
    les pentes), jusqu'à LOIN_M du centre."""
    o, s_ = 0.0, PAS_BORD_M
    sortie = [(o, s_)]
    while max(P.DEMI_X, P.DEMI_Y) + o < LOIN_M:
        o += s_
        s_ = min(PAS_MAX_M, s_ * CROISSANCE)
        sortie.append((o, s_))
    return sortie


def contour(o, pas, bornes=None):
    """Points du rectangle `bornes` (x0, x1, y0, y1 ; le sol de la carte par défaut) agrandi de o, tous les ~pas m (coins compris),
    dans le sens des aiguilles d'une montre vu d'en haut ; et la fraction du tour (0 à 1) de chaque point (un quart par côté :
    les coins tombent au même endroit sur tous les anneaux)."""
    x0, x1, y0, y1 = bornes or (P.X_MIN, P.X_MAX, P.Y_MIN, P.Y_MAX)
    x0, x1, y0, y1 = x0 - o, x1 + o, y0 - o, y1 + o
    nx = max(1, int(round((x1 - x0) / pas)))
    ny = max(1, int(round((y1 - y0) / pas)))
    kx, ky = np.arange(nx) / nx, np.arange(ny) / ny
    cotes = [np.column_stack([x0 + (x1 - x0) * kx, np.full(nx, y0)]), np.column_stack([np.full(ny, x1), y0 + (y1 - y0) * ky]),
             np.column_stack([x1 - (x1 - x0) * kx, np.full(nx, y1)]), np.column_stack([np.full(ny, x0), y1 - (y1 - y0) * ky])]
    return np.vstack(cotes), np.concatenate([kx, 1 + ky, 2 + kx, 3 + ky]) / 4


def fermeture(ia, ta, ib, tb):
    """Triangles entre deux anneaux fermés (indices ia, ib ; fractions ta, tb croissantes) : on avance sur celui qui est en
    retard (« fermeture éclair »)."""
    na, nb = len(ia), len(ib)
    tris, i, j = [], 0, 0
    while i < na or j < nb:
        sa = ta[i + 1] if i + 1 < na else 1.0
        sb = tb[j + 1] if j + 1 < nb else 1.0
        if j >= nb or (i < na and sa <= sb):
            tris.append((ia[i % na], ia[(i + 1) % na], ib[j % nb]))
            i += 1
        else:
            tris.append((ia[i % na], ib[(j + 1) % nb], ib[j % nb]))
            j += 1
    return tris


def construire(plan, coll):
    rel = Relief(plan)
    pts, params, debuts = [], [], []
    for R, pas in anneaux():
        c, t_ = contour(R, pas)
        debuts.append(sum(len(q) for q in pts))
        pts.append(c)
        params.append(t_)
    xy = np.vstack(pts)
    x, y = xy[:, 0], xy[:, 1]
    z, t, dehors = rel.hauteur(x, y)
    h = 2.0
    zx = (rel.hauteur(x + h, y)[0] - rel.hauteur(x - h, y)[0]) / (2 * h)
    zy = (rel.hauteur(x, y + h)[0] - rel.hauteur(x, y - h)[0]) / (2 * h)
    pente = np.degrees(np.arctan(np.hypot(zx, zy)))
    teinte, poids = couleurs(z, pente, t, x, y, rel.bruit, rel.z_eau)
    # tour 18 (juges du tour 16 : « cacher le plateau carré ») : vu du ciel, le bord de la carte se lisait comme une ligne droite
    # où l'herbe claire de la carte touchait la forêt sombre du décor ; sur les 300 premiers mètres, le décor part de la teinte
    # de l'herbe du bord (sur terre, hors roche et sable) et rejoint la sienne en douceur
    herbe = np.array(C.lineaire(C.MATIERES["VN_Herbe"][0])) / 0.78
    raccord = Br.lisse(RACCORD_COULEUR_M, 0.0, dehors) * (t > 0) * (1.0 - poids["roche"]) * (1.0 - poids["sable"]) * RACCORD_POIDS
    teinte = teinte + (herbe - teinte) * raccord[:, None]
    C.matiere_texturee("VN_Decor", texture_detail(), rugosite=0.92)
    tris = []
    for k in range(len(pts) - 1):
        ia = np.arange(debuts[k], debuts[k] + len(pts[k]))
        ib = np.arange(debuts[k + 1], debuts[k + 1] + len(pts[k + 1]))
        tris += fermeture(ia, params[k], ib, params[k + 1])
    tris = np.array(tris)
    # même sens que le sol de la carte (aire signée > 0 dans le repère du plan)
    p0, p1, p2 = xy[tris[:, 0]], xy[tris[:, 1]], xy[tris[:, 2]]
    aire = (p0[:, 0] * p1[:, 1] - p1[:, 0] * p0[:, 1]) + (p1[:, 0] * p2[:, 1] - p2[:, 0] * p1[:, 1]) + \
           (p2[:, 0] * p0[:, 1] - p0[:, 0] * p2[:, 1])
    tris[aire < 0] = tris[aire < 0][:, ::-1]
    centre = (p0 + p1 + p2) / 3
    noms = np.array([("N" if cx > P.X_MAX else "S" if cx < P.X_MIN else "") + ("E" if cy > P.Y_MAX else "O" if cy < P.Y_MIN else "")
                     for cx, cy in centre])
    objets, faces_total, nb_pieces = [], 0, 0
    for nom in sorted(set(noms)):
        q = tris[noms == nom]
        utiles, inverse = np.unique(q.ravel(), return_inverse=True)
        faces = inverse.reshape(q.shape)
        sommets = np.column_stack([x[utiles], y[utiles], z[utiles]])
        # tour 20 (juges du tour 16 : « montagnes sans textures étirées ») : sur une pente raide, la texture de détail projetée
        # d'en haut s'étirait en traînées ; ces faces la prennent de côté (selon leur orientation)
        p_ = sommets[faces]
        nrm = np.cross(p_[:, 1] - p_[:, 0], p_[:, 2] - p_[:, 0])
        nrm = nrm / np.maximum(np.linalg.norm(nrm, axis=1), 1e-9)[:, None]
        raide = np.abs(nrm[:, 2]) < 0.6
        selon_x = np.abs(nrm[:, 0]) > np.abs(nrm[:, 1])
        uv = []
        for i_f, f in enumerate(faces):
            if not raide[i_f]:
                uv.append([(sommets[k, 0] / 40.0, sommets[k, 1] / 40.0) for k in f])
            elif selon_x[i_f]:
                uv.append([(sommets[k, 1] / 40.0, sommets[k, 2] / 40.0) for k in f])
            else:
                uv.append([(sommets[k, 0] / 40.0, sommets[k, 2] / 40.0) for k in f])
        ob = C.maillage(f"VN_Decor_{nom}", sommets, faces.tolist(), [0] * len(faces), ["VN_Decor"], coll, uv=uv,
                        lisse=True, angle_vif_deg=80.0, couleurs_sommets=teinte[utiles])
        objets.append(ob)
        faces_total += len(faces)
        nb_pieces += 1
    # la mer près des côtes : les mêmes anneaux que le relief, au niveau de la mer, là où le décor est sous l'eau ; turquoise à
    # moins de 25 m de la côte prolongée, bleu profond au-delà de 225 m (même dégradé que sol._teinte_mer)
    sous = tris[(z[tris] < rel.z_eau + 0.5).any(axis=1)]
    utiles, inverse = np.unique(sous.ravel(), return_inverse=True)
    f_mer = inverse.reshape(sous.shape)
    s_mer = np.column_stack([x[utiles], y[utiles], np.full(len(utiles), rel.z_eau)])
    k_ = np.clip((-t[utiles] - 8.0) / 110.0, 0.0, 1.0)
    k_ = k_ * k_ * (3 - 2 * k_)
    teinte_mer = 1.0 + (np.array(S.EAU_LARGE)[None, :] - 1.0) * k_[:, None]
    objets.append(C.maillage("VN_Decor_Mer_Cote", s_mer, f_mer.tolist(), [0] * len(f_mer), ["VN_Eau"], coll, lisse=False,
                             couleurs_sommets=teinte_mer))
    # au-delà du décor, la mer jusqu'à l'horizon : un anneau du dernier rectangle du décor à MER_LOIN_M
    L, o = MER_LOIN_M, anneaux()[-1][0]
    x0, x1, y0, y1 = P.X_MIN - o, P.X_MAX + o, P.Y_MIN - o, P.Y_MAX + o
    som = [(x0, y0, rel.z_eau), (x1, y0, rel.z_eau), (x1, y1, rel.z_eau), (x0, y1, rel.z_eau),
           (-L, -L, rel.z_eau), (L, -L, rel.z_eau), (L, L, rel.z_eau), (-L, L, rel.z_eau)]
    faces = [(0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)]
    # même sens que le sol : faces vues d'en haut dans le sens des aiguilles d'une montre (repère du plan)
    faces = [tuple(reversed(f)) for f in faces] if _sens(som, faces[0]) < 0 else faces
    objets.append(C.maillage("VN_Decor_Mer", som, faces, [0] * 4, ["VN_Eau"], coll, lisse=False, couleurs=[S.EAU_LARGE] * 4))
    plantes = arbres(rel)
    modeles_lointains(coll)
    hauts = [float(z.max()), float(np.percentile(z, 99))]
    return objets, plantes, {"pieces": nb_pieces, "faces": faces_total, "sommet_m": round(hauts[0]), "p99_m": round(hauts[1]),
                             "arbres": len(plantes), "pas_max_m": PAS_MAX_M, "loin_m": LOIN_M}


def _sens(som, f):
    """Aire signée (repère du plan) de la face f : le sol de la carte a ses faces dans le sens des aiguilles d'une montre."""
    p = [som[k] for k in f]
    return sum(p[k][0] * p[(k + 1) % len(p)][1] - p[(k + 1) % len(p)][0] * p[k][1] for k in range(len(p))) / 2
