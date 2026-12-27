"""TG7 (27/12) : les arbres à feuilles refaits d'après de vraies photos (platanes du boulevard Victor-Hugo, Nice ; parc des Contades).

Avant : des boules de feuilles de 40 cm posées sur des branches, d'où des couronnes carrées, trouées, « jouet ». Maintenant :
  - les branches POUSSENT vers la lumière (colonisation de l'espace : des points à atteindre dans le volume de la couronne, chaque
    branche va vers les plus proches et les consomme), donc fourches, courbes et finesse naturelles ;
  - des feuilles de 13 à 21 cm, rangées sur les brindilles, étalées vers la lumière ;
  - l'ombre du dedans est calculée d'après les feuilles réellement au-dessus (grille de densité), pas peinte au hasard.
  blender.exe -b --factory-startup --python Tools/nature/feuillus.py -- [noms,…|tous] [rendu nom] [fbx]
Mêmes noms de maillages que arbres.py (SM_NAT_*) : rien à reposer dans la ville. Sorties : Saved/Claude/TG2/.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import arbres as A  # noqa: E402
from arbres import HAUT, unit  # noqa: E402

GRIS_BRUN = A.GRIS_BRUN
# ombre, milieu, soleil, pointe : verts relevés sur les photos (mi-ombre #3B5A24, plein soleil #8DA03C)
T_PLATANE = A.tons("#31502A", "#628834", "#9DB44A", "#B9C566")
T_TILLEUL = A.tons("#28481F", "#4F782E", "#7F9F3F", "#9DB150")
T_CHENE = A.tons("#2B4623", "#527434", "#829A46", "#A0B056")
T_OLIVIER = A.tons("#3B4F3A", "#68805C", "#98A885", "#C2CBA6")

PLATANE = A._eventail([(0.0, 0.0), (0.16, -0.50), (0.40, -0.27), (0.66, -0.47), (1.0, 0.0), (0.66, 0.47), (0.40, 0.27), (0.16, 0.50)], 0.06)
CHENE = A._eventail([(0.0, 0.0), (0.30, -0.22), (0.68, -0.28), (1.0, 0.0), (0.68, 0.28), (0.30, 0.22)], 0.05)


def enveloppe(rng, centre, rayons, lobes, creux=0.62, taille=(0.34, 0.60), plat=0.85):
    """La couronne : un noyau et des bosses inégales tout autour (la silhouette d'un vrai arbre n'est ni une boule ni une boîte)."""
    c, R = np.asarray(centre, float), np.asarray(rayons, float)
    B = [(c, R * creux)]
    for k in range(lobes):
        z = 1 - 2 * (k + 0.5) / lobes * plat
        a = k * 2.39996 + rng.uniform(-0.35, 0.35)
        q = math.sqrt(max(0.0, 1 - z * z))
        s = rng.uniform(*taille)
        v = np.array((q * math.cos(a), q * math.sin(a), z))
        B.append((c + v * R * (1.0 - s * 0.72) * rng.uniform(0.80, 1.16), R * s * np.array((1, 1, 0.92))))
    return B


def dedans(p, bulles):
    """Pour chaque point : profondeur dans la couronne (0 au bord, 1 au centre d'une bosse, négatif dehors)."""
    return np.max([1 - np.linalg.norm((p - c) / r, axis=1) for c, r in bulles], axis=0)


def pousser(rng, tronc, bulles, nb, pas=0.32, tue=0.62, voit=3.2, monte=0.10, hasard=0.10):
    """Colonisation de l'espace (Runions et al., 2007). Renvoie points et parents ; les premiers sont ceux du tronc."""
    bas = np.min([c - r for c, r in bulles], axis=0)
    haut = np.max([c + r for c, r in bulles], axis=0)
    q = rng.uniform(bas, haut, (nb * 14, 3))
    d = dedans(q, bulles)
    # plus de points près du bord (là où est la lumière), un peu dedans
    garde = (d > 0.02) & (rng.random(len(q)) < np.where(d < 0.45, 1.0, 0.35))
    but = q[garde][:nb]
    P = [np.asarray(p, float) for p in tronc]
    parent = [-1] + list(range(len(P) - 1))
    pts = np.array(P)
    # seul le haut du tronc porte des branches
    libre = int(len(P) * 0.62)
    D = np.linalg.norm(but[:, None] - pts[None, libre:], axis=2)
    proche, dist = D.argmin(1) + libre, D.min(1)
    enfants = np.zeros(len(P), int)
    for tour in range(260):
        actif = dist < (voit if tour > 25 else 30.0)
        if not actif.any() or len(P) > 9000:
            break
        neufs, orig = [], []
        for k in np.unique(proche[actif]):
            if enfants[k] > 3:
                continue
            v = unit(but[actif & (proche == k)] - pts[k])
            s = v.sum(0) + rng.normal(0, hasard * len(v) ** 0.5, 3) + HAUT * monte * len(v)
            if parent[k] >= 0:                            # une branche garde son élan
                s = unit(s) + 0.40 * unit(pts[k] - pts[parent[k]])
            n = pts[k] + unit(s) * pas
            neufs.append(n), orig.append(k)
        if not neufs:
            break
        neufs = np.array(neufs)
        base = len(P)
        for n, k in zip(neufs, orig):
            P.append(n), parent.append(int(k))
            enfants[k] += 1
        enfants = np.concatenate([enfants, np.zeros(len(neufs), int)])
        pts = np.array(P)
        D = np.linalg.norm(but[:, None] - neufs[None], axis=2)
        j, m = D.argmin(1), D.min(1)
        mieux = m < dist
        proche, dist = np.where(mieux, j + base, proche), np.where(mieux, m, dist)
        vivant = dist > tue
        but, proche, dist = but[vivant], proche[vivant], dist[vivant]
        if not len(but):
            break
    return np.array(P), np.array(parent)


def arbre(nom, graine, h, large, tronc, r, forme, taille, tons, feuilles, points=1500, lobes=13, teinte=(1.0, 0.98, 0.94), ech_uv=1.3,
          racines=0.8, penche=0.25, plat=0.85, creux=0.50, tombe=0.30, bosses=0.05, r_brin=0.011, larg=1.0, bas=0.0, monte=0.10,
          rameau_m=0.62, tue=0.50, pas_bois=0.30, decale=0.0):
    a = A.Arbre(nom, graine)
    rng = a.rng
    c = np.array((penche * 0.6 + decale, 0.0, (tronc + bas + h) / 2))
    R = np.array((large, large * rng.uniform(0.92, 1.0), (h - tronc - bas) / 2))
    bulles = enveloppe(rng, c, R, lobes, creux=creux, plat=plat)
    fut = A.courbe_tronc(rng, tronc + (h - tronc) * 0.10, penche, n=11, onde=0.07)
    P, parent = pousser(rng, fut, bulles, points, pas=pas_bois, tue=tue, monte=monte)
    n0, nf = len(fut), len(P)
    # épaisseur : la section d'une branche est la somme de celles qu'elle porte (Léonard de Vinci, exposant 2,3)
    w = np.full(nf, 0.0)
    porte = np.zeros(nf, int)
    for k in range(nf - 1, 0, -1):
        if porte[k] == 0:
            w[k] = r_brin ** 2.3
        w[parent[k]] += w[k]
        porte[parent[k]] += 1
    ray = w ** (1 / 2.3)
    k0 = r / ray[0]
    fin = np.clip(ray / ray[0], 0, 1) ** 0.5                      # le tronc a l'épaisseur voulue, les brindilles gardent la leur
    ray = np.maximum(ray * (1 + (k0 - 1) * fin), r_brin)
    ray[:n0] = np.maximum(ray[:n0], r * (1 - 0.30 * np.arange(n0) / n0))
    # chaînes : du bas vers le bout, en suivant toujours la plus grosse
    fils = [[] for _ in range(nf)]
    for k in range(1, nf):
        fils[parent[k]].append(k)
    pile, chaines = [(None, 0)], []
    while pile:
        pere, k = pile.pop()
        ch = [k] if pere is None else [pere, k]
        while fils[k]:
            f = sorted(fils[k], key=lambda x: -w[x])
            pile += [(k, x) for x in f[1:]]
            k = f[0]
            ch.append(k)
        chaines.append(ch)
    t = np.array(teinte, float)
    for ch in chaines:
        q, rr = P[ch].copy(), ray[ch].copy()
        if len(ch) > 4:                                          # adoucir les angles de la croissance
            for _ in range(2):
                q[1:-1] = q[1:-1] * 0.5 + (q[:-2] + q[2:]) * 0.25
        premier = ch[0] == 0
        if not premier:
            rr[0] = min(rr[0], rr[1] * 1.35)
        rr[-1] *= 0.35
        gros = rr[: max(1, len(rr) // 2)].max()
        if len(q) == 2:
            q = np.array([q[0], (q[0] + q[1]) / 2, q[1]])
            rr = np.array([rr[0], rr.mean(), rr[-1]])
        a.tube(q, rr, 22 if premier else 12 if gros > 0.10 else 7 if gros > 0.035 else 4, t, ech_uv, racines=racines if premier else 0.0,
               bosses=bosses if gros > 0.05 else 0.0)
    # rameaux : chaque branche fine porte des rameaux feuillus de 0,35 à 0,9 m, tout autour, et chaque rameau 9 feuilles en alternance,
    # étalées à plat vers la lumière : c'est ce qui fait les « étages » et les trous de ciel d'un vrai arbre
    PAR = 9
    nr = feuilles // PAR
    feuilles = nr * PAR
    brin = np.where((ray < r_brin * 5.5) & (np.arange(nf) >= n0))[0]
    prof = dedans(P[brin], bulles)
    poids = np.where(prof < 0.45, 1.0, 0.55) * np.where(ray[brin] < r_brin * 2, 1.5, 1.0)
    qui = rng.choice(brin, nr, p=poids / poids.sum())
    sens = unit(P[qui] - P[parent[qui]])
    pied = P[qui] - sens * rng.uniform(0, pas_bois, (nr, 1))
    dehors = unit(pied - (c - HAUT * R[2] * 0.35))
    tour = unit(np.cross(sens, rng.normal(0, 1, (nr, 3))))
    dr = unit(sens * rng.uniform(0.1, 0.8, (nr, 1)) + tour * rng.uniform(0.7, 1.2, (nr, 1)) + dehors * 0.45 + HAUT * 0.10)
    lr = rameau_m * rng.uniform(0.55, 1.35, nr)
    u = (np.tile(np.arange(PAR), nr) + 0.7) / PAR
    ir = np.repeat(np.arange(nr), PAR)
    base = pied[ir] + dr[ir] * (lr[ir] * u)[:, None] - HAUT * (tombe * 0.55 * lr[ir] * u ** 2)[:, None]
    for k in range(0, nr, 2):                                       # une tige visible sur deux, très fine
        q = pied[k] + dr[k] * lr[k] * np.array([0, 0.5, 1.0])[:, None] - HAUT * (tombe * 0.55 * lr[k] * np.array([0, 0.25, 1.0]))[:, None]
        a.tube(q, np.array([r_brin * 0.7, r_brin * 0.55, r_brin * 0.3]), 3, t * 0.8, ech_uv, bosses=0.0)
    plan_ = unit(HAUT * 0.9 + dehors * 0.5 + rng.normal(0, 0.30, (nr, 3)))
    cote = unit(np.cross(plan_, dr))[ir] * np.where(np.tile(np.arange(PAR), nr) % 2 == 0, 1.0, -1.0)[:, None]
    cote[u > 0.95] *= 0.15                                          # la feuille du bout est dans l'axe
    dehors = dehors[ir]
    axe = unit(dr[ir] * rng.uniform(0.45, 0.9, (feuilles, 1)) + cote * rng.uniform(0.6, 1.0, (feuilles, 1))
               - HAUT * tombe * rng.uniform(0.2, 1.4, (feuilles, 1)) + rng.normal(0, 0.14, (feuilles, 3)))
    tt = taille * rng.uniform(0.70, 1.15, feuilles) * (1.05 - 0.30 * np.abs(u - 0.5))
    base = base + axe * (tt * 0.22)[:, None]                        # le pétiole
    face = unit(plan_[ir] + rng.normal(0, 0.24, (feuilles, 3)))
    # ombre : la matière traversée au-dessus et vers le dehors, dans une grille de 35 cm
    pas = 0.35
    o = base.min(0) - 1.0
    ij = ((base - o) / pas).astype(int)
    G = np.zeros(ij.max(0) + 4)
    np.add.at(G, tuple(ij.T), (tt / taille) ** 2)
    G *= taille * taille * 0.42 / pas ** 2
    opt = np.zeros(feuilles)
    dirs = [(0, 0, 1), (0.6, 0, 0.8), (-0.6, 0, 0.8), (0, 0.6, 0.8), (0, -0.6, 0.8), (0.95, 0, 0.3), (-0.95, 0, 0.3), (0, 0.95, 0.3), (0, -0.95, 0.3)]
    for d in dirs:
        s = np.zeros(feuilles)
        for m in range(1, 13):
            g = ((base + np.array(d) * pas * m - o) / pas).astype(int)
            ok = np.all((g >= 0) & (g < G.shape), axis=1)
            s[ok] += G[tuple(g[ok].T)]
        opt += np.exp(-0.85 * s)
    jour = (opt / len(dirs))
    jour = np.clip(jour / np.quantile(jour, 0.97), 0, 1)
    ombre, milieu, clair, bout = tons
    # la couleur suit la lumière reçue, avec des nuances par rameau (pas feuille à feuille)
    ph = rng.uniform(0, 6.28, 3)
    rameau = 0.5 + 0.5 * np.sin(1.7 * base[:, 0] + ph[0]) * np.sin(1.9 * base[:, 1] + ph[1]) * np.sin(1.6 * base[:, 2] + ph[2])
    v = np.clip(0.12 + 0.74 * jour ** 0.7 + 0.18 * (rameau - 0.5) + rng.normal(0, 0.07, feuilles), 0, 1)[:, None]
    col = np.where(v < 0.5, ombre + (milieu - ombre) * v * 2, milieu + (clair - milieu) * (v * 2 - 1))
    col = col * rng.uniform(0.86, 1.12, (feuilles, 1)) * (0.50 + 0.50 * jour[:, None])
    seche = rng.random(feuilles) < 0.012                            # quelques feuilles jaunies
    col[seche] = A.lin("#B79A45") * 0.8
    norm = unit(face * 0.75 + dehors * 0.65 + HAUT * 0.15)
    a.poser(forme, base, axe, face, tt, norm, col * 0.80, col * 0.6 + (bout * (0.5 + 0.5 * jour[:, None])) * 0.4, larg)
    print(f"[TG7] {nom} : {nf} points de bois, {len(chaines)} branches, {feuilles} feuilles de {taille * 100:.0f} cm", flush=True)
    return a


PL = dict(forme=PLATANE, tons=T_PLATANE, ech_uv=1.35, racines=0.55, tombe=0.34)
CH = dict(forme=CHENE, tons=T_CHENE, teinte=GRIS_BRUN, ech_uv=1.1, racines=0.6, tombe=0.22, larg=1.15)
TI = dict(forme=A.OVALE, tons=T_TILLEUL, teinte=GRIS_BRUN * 1.05, ech_uv=0.9, racines=0.35, tombe=0.40, larg=1.25)
ESPECES = {
    # mêmes hauteurs que les anciens : les échelles déjà posées dans la ville restent bonnes
    "Platane_A": lambda n: arbre(n, 3, 12.0, 4.9, 2.9, 0.36, taille=0.21, feuilles=27000, points=2300, lobes=15, **PL),
    "Platane_B": lambda n: arbre(n, 17, 10.8, 4.0, 3.0, 0.30, taille=0.20, feuilles=21000, points=1900, lobes=13, **PL),
    "Platane_C": lambda n: arbre(n, 29, 9.2, 3.2, 2.6, 0.23, taille=0.19, feuilles=16000, points=1500, lobes=11, **PL),
    # les platanes d'alignement des boulevards : fût dégagé de 4,6 m (rien à hauteur de voiture ou de camion), voûte au-dessus de la rue
    "Platane_D": lambda n: arbre(n, 41, 16.0, 4.9, 4.7, 0.36, decale=1.5, taille=0.22, feuilles=36000, points=2800, lobes=17, bas=-0.2, monte=0.16, **PL),
    "Platane_E": lambda n: arbre(n, 57, 14.8, 4.6, 4.6, 0.32, decale=1.4, taille=0.22, feuilles=32000, points=2500, lobes=16, bas=-0.2, monte=0.16, **PL),
    "Tilleul_A": lambda n: arbre(n, 5, 7.2, 2.1, 1.9, 0.12, taille=0.125, feuilles=15000, rameau_m=0.34, tue=0.26, pas_bois=0.17, points=1500, lobes=11, penche=0.06, plat=0.95, creux=0.7, r_brin=0.007, **TI),
    "Tilleul_B": lambda n: arbre(n, 8, 6.4, 1.95, 1.8, 0.11, taille=0.125, feuilles=13000, rameau_m=0.34, tue=0.26, pas_bois=0.17, points=1400, lobes=10, penche=0.05, plat=0.95, creux=0.7, r_brin=0.007, **TI),
    "Chene_A": lambda n: arbre(n, 7, 9.5, 4.6, 2.0, 0.33, taille=0.17, feuilles=27000, rameau_m=0.55, points=2300, lobes=15, penche=0.35, **CH),
    "Chene_B": lambda n: arbre(n, 21, 8.2, 4.1, 1.9, 0.29, taille=0.17, feuilles=22500, rameau_m=0.55, points=2000, lobes=13, penche=0.3, **CH),
    "Olivier_A": lambda n: arbre(n, 11, 5.4, 2.4, 1.2, 0.27, A.FINE, 0.135, T_OLIVIER, 19000, points=1400, lobes=10, rameau_m=0.36, tue=0.30, pas_bois=0.18, teinte=GRIS_BRUN * 1.25, ech_uv=0.8,
                                 racines=0.6, penche=0.35, tombe=0.12, bosses=0.12, r_brin=0.008, larg=1.5),
}

def buisson(nom, graine, r, feuilles, taille=0.062):
    """Un arbuste taillé libre (laurier, troène) : tiges partant du pied, petites feuilles serrées ; avant : des feuilles de 15 cm en boule."""
    return arbre(nom, graine, r * 1.45, r * 0.86, 0.06, 0.022, CHENE, taille, T_BUISSON, feuilles, points=900, lobes=9, teinte=GRIS_BRUN, ech_uv=0.4,
                 racines=0.0, penche=0.02, plat=0.95, creux=0.72, tombe=0.10, bosses=0.0, r_brin=0.0035, larg=1.1, bas=-0.04, monte=0.16,
                 rameau_m=0.17, tue=0.11, pas_bois=0.075)


T_BUISSON = A.tons("#2A4A24", "#517A32", "#86A244", "#A6BA58")
ESPECES["Buisson_A"] = lambda n: buisson(n, 13, 0.92, 9000)
ESPECES["Buisson_B"] = lambda n: buisson(n, 23, 0.74, 7000)


def pin(nom, graine, h, penche, large=4.6):
    """Le pin parasol : fût nu un peu courbe, maîtresses branches qui s'ouvrent en parapluie, houppier plat et dense d'aiguilles fines ;
    avant : des coussins posés sur un bâton tordu."""
    return arbre(nom, graine, h, large, h * 0.68, 0.27, AIGUILLES, 0.26, T_PIN, 26000, points=1700, lobes=15, teinte=np.array((0.92, 0.80, 0.72)), ech_uv=1.2,
                 racines=0.35, penche=penche, plat=0.55, creux=0.80, tombe=-0.10, bosses=0.05, r_brin=0.010, larg=0.55, monte=0.05, rameau_m=0.42, tue=0.42,
                 pas_bois=0.26, decale=penche * 0.4)


T_PIN = A.tons("#2B4A2C", "#4C7638", "#7F9F4A", "#A3B45A")


def _bouquet(n=6, large=0.085):
    """Un bouquet d'aiguilles léger : une lame = un triangle."""
    p, t = [], []
    for k in range(n):
        a, o = 2 * math.pi * k / n, 0.0 if k == 0 else 0.62
        d = np.array((math.cos(o), math.sin(o) * math.cos(a), math.sin(o) * math.sin(a)))
        c = unit(np.cross(d, (0.3, math.sin(a), -math.cos(a) + 0.2)))
        t.append((len(p), len(p) + 1, len(p) + 2))
        p += [c * large, -c * large, d]
    return np.array(p), np.array(t)


AIGUILLES = _bouquet()
ESPECES["Pin_A"] = lambda n: pin(n, 2, 12.0, 1.0)
ESPECES["Pin_B"] = lambda n: pin(n, 9, 10.2, -0.8, 4.0)

if __name__ == "__main__":
    A.ESPECES = ESPECES
    A.main()
