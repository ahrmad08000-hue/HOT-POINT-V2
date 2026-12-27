"""TG1 (25/12) : le sol de la rue modèle (VIEILLE_VILLE_004), d'après cible_3 du créateur : pavés de granit posés un par un en rangs qui
suivent la courbe, bordures en blocs, dalles, joints moussus, herbes au pied des murs, feuilles mortes. Vraie géométrie (Nanite), sans
collision : elle dépasse de 2 cm au plus du sol de la ville, qui garde la conduite et les pas.

  blender.exe -b --factory-startup --python-exit-code 1 --python Tools/facades/rue_modele.py

Lit Saved/Claude/TG1/sol.json (Tools/ville_neuve/modele_releve.py) et Data/VilleNeuve/Graphe_VilleNeuve.json.
Écrit Saved/Claude/TF1/fbx/SM_FAC_RM_Sol.fbx et SM_FAC_RM_Vivant.fbx, et Saved/Claude/TG1/sol_bilan.json (origine à donner dans Unreal).
Repère : celui du kit (Blender y = - y d'Unreal), origine au premier point de la rue.
"""
import json
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy  # noqa: E402
import kit as K  # noqa: E402
import kit_rue as KR  # noqa: E402

RACINE = K.RACINE
RUE = "VIEILLE_VILLE_004"
R = json.load(open(os.path.join(RACINE, "Saved", "Claude", "TG1", "sol.json"), encoding="utf-8"))
G = json.load(open(os.path.join(RACINE, "Data", "VilleNeuve", "Graphe_VilleNeuve.json"), encoding="utf-8"))
L, PS, PD, DEMI = R["lignes"], R["pas_s"], R["pas_d"], R["demi"]
SOLS = {i for i, n in enumerate(R["noms"]) if n.startswith("SM_VN_Sol")}
PETITS = {i for i, n in enumerate(R["noms"]) if n.endswith(("Borne", "Lampadaire", "Pot_Fleurs"))}
O = (L[0]["x"], L[0]["y"], L[0]["z"])
rng = random.Random(1804)
GRANIT = [(0.50, 0.45, 0.46), (0.57, 0.51, 0.49), (0.45, 0.41, 0.44), (0.63, 0.56, 0.51), (0.53, 0.48, 0.48), (0.48, 0.44, 0.47), (0.60, 0.53, 0.48)]
DALLE = [(0.80, 0.72, 0.62), (0.73, 0.66, 0.60), (0.85, 0.77, 0.66), (0.77, 0.68, 0.60), (0.70, 0.64, 0.61)]
ARRET = 0.32                                                     # largeur de la rangée d'arrêt [m]
JOINT_P, JOINT_M, MOUSSE = (0.25, 0.22, 0.24), (0.42, 0.36, 0.31), (0.27, 0.34, 0.13)


def autres():
    """Les chaussées des autres rues au sol : [(points, demi-largeur)]."""
    larg = {a["troncon"]: a["chaussee"] for a in G["aretes"]}
    return [(t["points"], larg.get(t["nom"], 9.0) / 2) for t in G["troncons"] if t["nom"] != RUE
            and min(math.dist(p[:2], (l["x"], l["y"])) for p in t["points"] for l in L[::20]) < 60.0]


AUTRES = autres()


def dans_autre(x, y, marge=0.0):
    for pts, demi in AUTRES:
        for a, b in zip(pts, pts[1:]):
            dx, dy = b[0] - a[0], b[1] - a[1]
            n2 = dx * dx + dy * dy or 1e-9
            t = max(0.0, min(1.0, ((x - a[0]) * dx + (y - a[1]) * dy) / n2))
            if math.hypot(x - a[0] - t * dx, y - a[1] - t * dy) < demi + marge:
                return True
    return False


def lieu(s, d):
    """(x, y, z de l'axe) monde du point à `s` m le long et `d` m en travers."""
    k = min(len(L) - 1.001, max(0.0, s / PS))
    i, f = int(k), k - int(k)
    a, b = L[i], L[i + 1]
    m = lambda n: a[n] + (b[n] - a[n]) * f  # noqa: E731
    ux, uy = a["u"][0] + (b["u"][0] - a["u"][0]) * f, a["u"][1] + (b["u"][1] - a["u"][1]) * f
    n = math.hypot(ux, uy)
    return m("x") - uy / n * d, m("y") + ux / n * d, m("z")


def cellule(s, d):
    """(dessus au-dessus de l'axe, vrai si c'est le sol nu) à l'endroit le plus proche du relevé ; None : rien."""
    i, j = int(round(s / PS)), int(round((d + DEMI) / PD))
    if not (0 <= i < len(L) and 0 <= j < len(L[i]["h"])) or L[i]["h"][j] is None:
        return None
    z, n = L[i]["h"][j]
    if n in PETITS:                                           # sous une borne ou un pot : le sol d'à côté (sinon un trou dans les dalles)
        for e in (1, -1, 2, -2, 3, -3):
            v = L[i]["h"][j + e] if 0 <= j + e < len(L[i]["h"]) else None
            if v and v[1] in SOLS:
                z, n = v
                break
    return z - L[i]["z"], n in SOLS


def _genres():
    """Route, trottoir ou objet pour chaque point du relevé : du milieu vers les bords, une marche de plus de 5,5 cm est la bordure. (La
    hauteur seule ne suffit pas : la chaussée penche en travers, jusqu'à 10 cm en haut de la rue.)"""
    sortie, m = [], int(round(DEMI / PD))
    for i in range(len(L)):
        rang = [None] * len(L[i]["h"])
        for sens in (1, -1):
            etat, z = "ROUTE", None
            for j in range(m, len(rang) if sens > 0 else -1, sens):
                c = cellule(i * PS, j * PD - DEMI)
                if c is None:
                    break
                if not c[1]:
                    rang[j] = "OBJET"
                    continue
                if z is not None:
                    saut = c[0] - z
                    if etat == "ROUTE" and 0.055 < saut < 0.22:
                        etat = "TROTTOIR"
                    elif abs(saut) > 0.075:
                        break
                z, rang[j] = c[0], etat
        sortie.append(rang)
    return sortie


def genre(s, d):
    i, j = int(round(s / PS)), int(round((d + DEMI) / PD))
    return GEN[i][j] if 0 <= i < len(GEN) and 0 <= j < len(GEN[i]) else None


def relief(s, d):
    """Hauteur de la chaussée au-dessus de l'axe (elle penche en travers), lissée entre les points du relevé."""
    i, j = s / PS, (d + DEMI) / PD
    som = poids = 0.0
    for a in (int(i), int(i) + 1):
        for b in (int(j), int(j) + 1):
            c = cellule(a * PS, b * PD - DEMI)
            w = max(0.0, 1 - abs(i - a)) * max(0.0, 1 - abs(j - b)) + 1e-6
            if c and genre(a * PS, b * PD - DEMI) == "ROUTE":
                som, poids = som + c[0] * w, poids + w
    return som / poids if poids else 0.0


GEN = _genres()


def pt(s, d, dz):
    x, y, z = lieu(s, d)
    return (x - O[0], -(y - O[1]), z + dz - O[2])


def bloc(p, s0, s1, d0, d1, bas, haut, c, rug, chanfrein=0.014, teinte=0, bosse=0.0, sol=None):
    """Un bloc de pierre : dessus rentré de `chanfrein`, bords plus sombres, un peu de travers (bosse)."""
    q = [(s0, d0), (s1, d0), (s1, d1), (s0, d1)]
    e = chanfrein
    r = [(s0 + e, d0 + e), (s1 - e, d0 + e), (s1 - e, d1 - e), (s0 + e, d1 - e)]
    z = sol or (lambda s, d: 0.0)
    b = [pt(s, d, bas + z(s, d)) for s, d in q]
    h = [pt(s, d, haut + z(s, d) + rng.uniform(-bosse, bosse)) for s, d in r]
    clair = tuple(min(1.0, v * 1.05) for v in c)
    sombre = tuple(v * 0.62 for v in c)
    p._ajouter(b + h, [(4, 7, 6, 5)] + [(i, 4 + i, 4 + (i + 1) % 4, (i + 1) % 4) for i in range(4)],
               [dict(c=clair, rug=rug, metal=0.0, teinte=teinte, lisse=False, ao=False)]
               + [dict(c=[sombre, c, c, sombre], coins=True, rug=0.8, metal=0.0, teinte=teinte, lisse=False, ao=False) for _ in range(4)])


def verifier_sens(p):
    """Le dessus de chaque bloc doit regarder le ciel : sinon toute la pièce est retournée."""
    haut = sum(1 for f in p.f[::5] if p._normale(f).z > 0)
    if haut < len(p.f[::5]) / 2:
        p.f = [tuple(reversed(f)) for f in p.f]
        for a in p.a:
            if a.get("coins"):
                a["c"] = a["c"][::-1]


def bord_trottoir(s, cote):
    """d de la bordure de ce côté (premier passage route -> trottoir), ou None (carrefour)."""
    d = 0.0
    while abs(d) < DEMI - 0.3:
        if genre(s, d) == "TROTTOIR":
            return d - cote * PD / 2
        if genre(s, d) != "ROUTE":
            return None
        d += cote * PD
    return None


def lisse_bord(cote):
    """Le bord de chaque rang, moyenné sur 5 rangs (le relevé a des marches de 25 cm)."""
    brut = [bord_trottoir(i * PS, cote) for i in range(len(L))]
    sortie = []
    for i, v in enumerate(brut):
        v5 = [w for w in brut[max(0, i - 3):i + 4] if w is not None and v is not None and abs(w - v) < 0.6]
        sortie.append(sum(v5) / len(v5) if v5 else None)
    return sortie


def main():
    sol, vif = K.Piece("RM_Sol"), K.Piece("RM_Vivant")
    sol.ponderer = vif.ponderer = False
    long = (len(L) - 2) * PS
    bords = {c: lisse_bord(c) for c in (1, -1)}

    def bord(s, cote):
        return bords[cote][min(len(L) - 1, int(round(s / PS)))]
    def regulier(s, cote):
        """Faux dans l'évasement d'un carrefour : on y laisse le trottoir de la ville, des dalles droites s'y chevaucheraient."""
        v = [bord(max(0.0, min(long, s + e)), cote) for e in (-1.5, -0.75, 0.0, 0.75, 1.5)]
        return None not in v and max(v) - min(v) < 0.30
    n = dict(paves=0, bordures=0, dalles=0, feuilles=0, herbes=0)

    # 1. le fond des joints (il cache l'ancien dessin), plus moussu vers les bords
    fonds = []
    for i in range(len(L) - 2):
        s = i * PS
        for j in range(int(2 * DEMI / PD)):
            d = -DEMI + j * PD
            coins = [(s, d), (s + PS, d), (s + PS, d + PD), (s, d + PD)]
            gs = {genre(*q) for q in coins}
            if len(gs) != 1 or gs & {None, "OBJET"}:
                continue
            g = gs.pop()
            if g == "TROTTOIR" and not all(regulier(s + e, 1 if d > 0 else -1) for e in (-0.9, 0.0, 1.2)):
                continue
            x, y, _ = lieu(s + PS / 2, d + PD / 2)
            if g == "ROUTE" and dans_autre(x, y):
                continue
            c = JOINT_P if g == "ROUTE" else JOINT_M
            m = min((abs(d - b) for b in (bord(s, 1), bord(s, -1)) if b is not None), default=9.0)
            c = KR._mel(c, MOUSSE, max(0.0, 0.75 - m * 0.9) if g == "ROUTE" else 0.25)
            z = [cellule(*q)[0] + 0.005 for q in coins]
            fonds.append(([pt(q[0], q[1], h) for q, h in zip(coins, z)], c))
    for pts, c in fonds:
        sol.quad(pts, c, (pts[0][0], pts[0][1], pts[0][2] + 50.0), rug=0.9, ao=False)
    blocs = K.Piece("blocs")

    # 2. les pavés : rangs de 19 cm en travers de la rue
    s = 0.05
    while s < long - 0.3:
        e = 0.185 + rng.uniform(-0.012, 0.012)
        bs = [b for b in (bord(s, 1), bord(s, -1))]
        d = -DEMI + rng.uniform(0.0, 0.3) if bs[1] is None else bs[1] - 0.05       # le rang part de la bordure
        premier = True
        while d < DEMI - 0.3:
            l = rng.choice((0.24, 0.28, 0.31, 0.35)) * (rng.uniform(0.55, 1.0) if premier else 1.0)
            premier = False
            if bs[0] is not None and d < bs[0] < d + l + 0.10:                    # et finit contre l'autre
                l = bs[0] + 0.05 - d
            m = (s + e / 2, d + l / 2)
            ok = genre(*m) == "ROUTE" and (bs[1] is not None or genre(s, d + 0.03) == "ROUTE") and (bs[0] is not None or genre(s, d + l - 0.03) == "ROUTE")
            if ok and bs[0] is not None and d + l > bs[0] + 0.06:
                ok = False
            if ok and bs[1] is not None and d < bs[1] - 0.06:
                ok = False
            dd, ll = d, l
            if ok:                                               # TG7 : au débouché sur une autre rue, le pavé est taillé contre la rangée d'arrêt
                def dehors(a_, b_):
                    return not any(dans_autre(*lieu(u_, v_)[:2], marge=ARRET + 0.01) for u_ in (s, s + e) for v_ in (a_, b_))
                essais = [(d, l)] + [(d + g * l, l * (1 - g)) for g in (0.25, 0.5, 0.7)] + [(d, l * (1 - g)) for g in (0.25, 0.5, 0.7)]
                bon = next(((a_, l_) for a_, l_ in essais if l_ > 0.06 and dehors(a_, a_ + l_)), None)
                ok = bon is not None
                if ok:
                    dd, ll = bon
            if ok:
                c = rng.choice(GRANIT)
                k = rng.uniform(0.86, 1.10)
                c = tuple(min(1.0, v * k) for v in c)
                trav = min((abs(d - b) for b in bs if b is not None), default=2.0)
                usure = 0.36 if 0.6 < trav < 2.0 else 0.50        # les bandes de roulement sont polies : elles brillent
                bloc(blocs, s + 0.007, s + e - 0.007, dd + 0.007, dd + ll - 0.007, 0.0, 0.021, c, usure + rng.uniform(-0.05, 0.08), 0.013, bosse=0.0035, teinte=0.06, sol=relief)
                n["paves"] += 1
            d += l
        s += e

    # 2 bis (TG7, 27/12) : la rangée d'arrêt : une bande de granit qui suit exactement le bord de la chaussée croisée (avant : les pavés
    # finissaient en marches d'escalier sur le bitume)
    def sd(x, y):
        i = min(range(len(L)), key=lambda k_: (L[k_]["x"] - x) ** 2 + (L[k_]["y"] - y) ** 2)
        ux, uy = L[i]["u"]
        dx, dy = x - L[i]["x"], y - L[i]["y"]
        return i * PS + dx * ux + dy * uy, -dx * uy + dy * ux
    n["arret"] = 0
    for pts, demi in AUTRES:
        for sens in (1, -1):
            bord_ = []
            for a, b in zip(pts, pts[1:]):
                t_ = math.dist(a[:2], b[:2]) or 1e-9
                for k_ in range(max(1, int(t_ / 0.05))):
                    f_ = k_ * 0.05 / t_
                    bord_.append((a[0] + (b[0] - a[0]) * f_ - (b[1] - a[1]) / t_ * demi * sens, a[1] + (b[1] - a[1]) * f_ + (b[0] - a[0]) / t_ * demi * sens,
                                  -(b[1] - a[1]) / t_ * sens, (b[0] - a[0]) / t_ * sens))
            k_ = 0
            while k_ + 11 < len(bord_):
                l_ = rng.choice((9, 10, 11))
                q = []
                for (x, y, nx, ny), e_ in ((bord_[k_], 0.0), (bord_[k_ + l_], 0.0), (bord_[k_ + l_], ARRET), (bord_[k_], ARRET)):
                    q.append(sd(x + nx * e_, y + ny * e_))
                k_ += l_
                cs, cd = sum(v[0] for v in q) / 4, sum(v[1] for v in q) / 4
                if not (0.3 < cs < long - 0.3 and abs(cd) < DEMI - 0.3) or genre(cs, cd) != "ROUTE" or any(genre(*v) not in ("ROUTE", "TROTTOIR") for v in q):
                    continue
                if any(dans_autre(*lieu(cs, cd)[:2], marge=-0.02) for _ in (0,)):
                    continue
                q = [(cs + (u - cs) * 0.975, cd + (v - cd) * 0.965) for u, v in q]
                c = tuple(v * rng.uniform(0.92, 1.06) for v in (0.66, 0.62, 0.57))
                bas, mil = [pt(u, v, -0.02) for u, v in q], [pt(u, v, relief(u, v) + 0.012) for u, v in q]
                top = [pt(cs + (u - cs) * 0.965, cd + (v - cd) * 0.93, relief(u, v) + 0.022) for u, v in q]
                base = dict(rug=0.62, metal=0.0, teinte=0.06, lisse=False, ao=False, coins=True)
                for bas_, haut_ in ((bas, mil), (mil, top)):
                    blocs._ajouter(bas_ + haut_, [(i, 4 + i, 4 + (i + 1) % 4, (i + 1) % 4) for i in range(4)], [dict(base, c=[c] * 4) for _ in range(4)])
                blocs._ajouter(top, [(0, 3, 2, 1)], [dict(base, c=[c] * 4)])
                n["arret"] += 1

    # 3. les bordures (blocs de 0,8 à 1,1 m) et les dalles de trottoir
    for cote in (1, -1):
        s = 0.1
        while s < long - 1.2:
            l = rng.uniform(0.8, 1.1)
            b0, b1 = bord(s, cote), bord(s + l, cote)
            if b0 is None or b1 is None or abs(b0 - b1) > 0.35 or not (regulier(s, cote) and regulier(s + l, cote)):
                s += 0.5
                continue
            b = (b0 + b1) / 2
            haut = (cellule(s + l / 2, b + cote * 0.4) or (0.12, 1))[0]
            k = rng.uniform(0.90, 1.05)
            c = tuple(v * k for v in (0.80, 0.74, 0.67))
            # le bloc suit le bord : deux moitiés d'axe différent feraient une cassure ; on incline par ses coins
            q = [(s + 0.006, b0 - cote * 0.13), (s + l - 0.006, b1 - cote * 0.13), (s + l - 0.006, b1 + cote * 0.17), (s + 0.006, b0 + cote * 0.17)]
            if cote < 0:
                q = [q[3], q[2], q[1], q[0]]
            bas = [pt(u, v, -0.01) for u, v in q]
            mil = [pt(u, v, haut + 0.002) for u, v in q]
            sm, dm = s + l / 2, b + cote * 0.02
            top = [pt(u + (sm - u) * 0.03, v + (dm - v) * 0.22, haut + 0.020) for u, v in q]
            sombre, clair = tuple(v * 0.70 for v in c), tuple(min(1.0, v * 1.08) for v in c)
            base = dict(rug=0.80, metal=0.0, teinte=0.06, lisse=False, ao=False, coins=True)
            for bas_, haut_, c0, c1 in ((bas, mil, sombre, c), (mil, top, clair, clair)):
                blocs._ajouter(bas_ + haut_, [(i, 4 + i, 4 + (i + 1) % 4, (i + 1) % 4) for i in range(4)] , [dict(base, c=[c0, c1, c1, c0]) for _ in range(4)])
            blocs._ajouter(top, [(0, 3, 2, 1)], [dict(base, c=[c] * 4)])
            n["bordures"] += 1
            s += l
        rang, d = 0, 0.175
        while d < 3.6:
            large = (0.42, 0.50, 0.38)[rang % 3]
            s = 0.1 + (rang % 2) * 0.33
            while s < long - 1.0:
                l = rng.choice((0.55, 0.65, 0.80))
                b0, b1 = bord(s, cote), bord(min(long, s + l), cote)
                if b0 is not None and b1 is not None and regulier(s, cote) and regulier(s + l, cote):
                    a = (b0 + b1) / 2 + cote * d
                    b = a + cote * large
                    zs = [cellule(u, v) for u in (s, s + l / 2, s + l) for v in (a, (a + b) / 2, b)]
                    if all(genre(u, v) == "TROTTOIR" for u in (s, s + l / 2, s + l) for v in (a, (a + b) / 2)) and all(z for z in zs):
                        z = max(z[0] for z in zs[:2] + zs[3:5] + zs[6:8])
                        k = rng.uniform(0.90, 1.06)
                        c = tuple(min(1.0, v * k) for v in rng.choice(DALLE))
                        d0, d1 = min(a, b), max(a, b)
                        bloc(blocs, s + 0.005, s + l - 0.005, d0 + 0.005, d1 - 0.005, z - 0.004, z + 0.015, c, 0.60 + rng.uniform(-0.05, 0.12), 0.008,
                             bosse=0.0015, teinte=0.06)
                        n["dalles"] += 1
                s += l
            d += large
            rang += 1
    # sens des faces : (dessus vers le ciel) réglé une fois pour toutes, face par face, d'après le centre du bloc
    import collections
    comp = collections.defaultdict(list)
    for f, a in zip(blocs.f, blocs.a):
        nn = blocs._normale(f)
        if nn.z < -1e-6:
            f = tuple(reversed(f))
            a = dict(a, c=a["c"][::-1]) if a.get("coins") else a
        comp["f"].append(f)
        comp["a"].append(a)
    blocs.f, blocs.a = comp["f"], comp["a"]
    sol._ajouter(blocs.v, blocs.f, blocs.a)

    # 4. feuilles mortes (en tas contre la bordure et les murs) et herbes au pied des murs
    tons = [(0.90, 0.48, 0.10), (0.97, 0.68, 0.16), (0.74, 0.34, 0.10), (0.88, 0.60, 0.18), (0.80, 0.66, 0.20)]
    for k in range(5200):
        s, cote = rng.uniform(0.5, long - 0.5), rng.choice((1, -1))
        b = bord(s, cote)
        if b is None:
            continue
        if math.sin(s * 0.9 + cote) + math.sin(s * 0.37) + rng.uniform(-1.6, 1.6) < 0.2:
            continue
        z = rng.random()
        d = b - cote * abs(rng.gauss(0.05, 0.30)) if z < 0.55 else b + cote * rng.uniform(0.2, 1.4) if z < 0.85 else rng.uniform(-2.2, 2.2)
        g = genre(s, d)
        if g not in ("ROUTE", "TROTTOIR"):
            continue
        x, y, zz = pt(s, d, cellule(s, d)[0] + 0.026 + rng.uniform(0, 0.012))
        a, t, c = rng.uniform(0, 6.28), rng.uniform(0.07, 0.125), rng.choice(tons)
        KR.feuille(vif, (x, y, zz), (math.cos(a), math.sin(a), rng.uniform(0, 0.18)), (0, 0, 1), t, t * 0.75, KR._mel(c, (0.3, 0.12, 0.04), 0.35),
                   KR._mel(c, (1.0, 0.85, 0.35), 0.3), (0, 0, 1), pli=0.10)
        n["feuilles"] += 1
    for cote in (1, -1):
        s = 0.6
        while s < long - 0.5:
            s += rng.expovariate(1.1) + 0.12
            b = bord(min(s, long), cote)
            if b is None or s > long - 0.5:
                continue
            d = b + cote * 0.3                                    # jusqu'au mur
            while abs(d - b) < 3.0 and genre(s, d) == "TROTTOIR":
                d += cote * 0.05
            if genre(s, d) != "OBJET":
                continue
            d -= cote * 0.10
            z = cellule(s, d - cote * 0.1)
            if z is None:
                continue
            for m in range(rng.randint(7, 16)):
                x, y, zz = pt(s + rng.gauss(0, 0.07), d + rng.gauss(0, 0.03), z[0] + 0.01)
                a, h = rng.uniform(0, 6.28), rng.uniform(0.07, 0.20)
                w = 0.012
                ca, sa = math.cos(a), math.sin(a)
                bout = (x + ca * h * 0.5, y + sa * h * 0.5, zz + h)
                b0, b1 = (x - sa * w, y + ca * w, zz), (x + sa * w, y - ca * w, zz)
                sombre, clair = (0.12, 0.26, 0.08), KR._mel((0.45, 0.64, 0.18), (0.75, 0.74, 0.26), rng.random() * 0.6)
                for tri, cc in (((b0, b1, bout), [sombre, sombre, clair]), ((b1, b0, bout), [sombre, sombre, clair])):
                    vif._ajouter(tri, [(0, 1, 2)], [dict(c=cc, coins=True, rug=0.65, metal=0.0, teinte=0, lisse=True, ao=False, n=[(0, 0, 1)] * 3)])
            n["herbes"] += 1

    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    coll = bpy.data.collections.new("Kit")
    bpy.context.scene.collection.children.link(coll)
    mat = K.matiere()
    objets = {q.nom: q.objet(coll, mat) for q in (sol, vif)}
    K.exporter(objets)
    bilan = dict(origine_m=O, triangles={q.nom: q.triangles for q in (sol, vif)}, **n)
    json.dump(bilan, open(os.path.join(RACINE, "Saved", "Claude", "TG1", "sol_bilan.json"), "w"))
    print("[TG1]", bilan, flush=True)


main()
