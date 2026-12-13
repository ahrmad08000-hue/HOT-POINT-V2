"""La plage habillée (fiche TASKS/TM3-ville-neuve.md, TM3g ; images d'ambiance 1 et 4) : écume au bord de l'eau, parasols de trois
couleurs avec leurs transats, postes de secours. Les objets rejoignent Data/VilleNeuve/Mobilier_VilleNeuve.csv (posés par Unreal
comme le mobilier de rue, cassables avec lui en TM3e) ; l'écume est un maillage plat (VN_Eau_Ecume, sans collision).
"""
import math
import os
import random

import numpy as np

import commun as C
import mobilier as M
import plan as P
import sol as S

C.MATIERES.update({
    "VN_Ecume": ("#C9D6D6", 0.55, 0.0),
    "VN_Toile_Rouge": ("#C8402F", 0.85, 0.0), "VN_Toile_Bleue": ("#2C6CA8", 0.85, 0.0),
    "VN_Toile_Jaune": ("#E7B93B", 0.85, 0.0), "VN_Toile_Blanche": ("#EFEDE6", 0.85, 0.0),
    "VN_Bois_Clair": ("#B98E5E", 0.8, 0.0),
})
TOILES = ("VN_Toile_Rouge", "VN_Toile_Bleue", "VN_Toile_Jaune")
C.MATIERES.update({"VN_Pierre_Blanche": ("#E9E3D6", 0.75, 0.0), "VN_Fleur_Rose": ("#E0558E", 0.8, 0.0),
                   "VN_Fleur_Fuchsia": ("#C2187A", 0.8, 0.0), "VN_Fleur_Blanche": ("#F4F1EA", 0.8, 0.0),
                   "VN_Feuille_Bac": ("#3E6A2A", 0.8, 0.0), "VN_Terreau": ("#4A3A2C", 0.95, 0.0)})
C.MATIERES.update({"VN_Peau_1": ("#E3B894", 0.6, 0.0), "VN_Peau_2": ("#C38C62", 0.6, 0.0), "VN_Peau_3": ("#8A5A3C", 0.6, 0.0),
                   "VN_Cheveux": ("#2B2420", 0.7, 0.0), "VN_Toile_Verte": ("#3E8A5A", 0.85, 0.0),
                   "VN_Toile_Rose": ("#D9708F", 0.85, 0.0)})
PEAUX = ("VN_Peau_1", "VN_Peau_2", "VN_Peau_3")
SERVIETTES = ("VN_Toile_Rouge", "VN_Toile_Bleue", "VN_Toile_Jaune", "VN_Toile_Verte", "VN_Toile_Rose", "VN_Toile_Blanche")
PARAPET = dict(haut=0.85, epais=0.45, ouverture_m=14.0, pas_ouverture_m=75.0)     # ouvertures : la plage reste accessible
PAS_JARDINIERE_M = 18.0
ZONE_M = (14.0, 40.0)           # parasols entre 14 et 40 m de l'eau
PAS_M = 7.5
ECUME_M = (0.3, 1.1)            # bande d'écume, du bord de l'eau vers le large (fine : juges du 06/11, « traits blancs »)


def _parasol(k, coll):
    b = M._Bm()
    b.cylindre(0, 0, -0.3, 2.3, 0.025, "VN_Metal_Fonce", cotes=6)
    # toile : cône à 8 pans, bords à 2,1 m, sommet à 2,55 m, rayon 1,3 m
    km = b.mat(TOILES[k])
    tour = [b.bm.verts.new((1.3 * math.cos(2 * math.pi * i / 8), 1.3 * math.sin(2 * math.pi * i / 8), 2.1)) for i in range(8)]
    sommet = b.bm.verts.new((0, 0, 2.55))
    for i in range(8):
        b.bm.faces.new((tour[i], tour[(i + 1) % 8], sommet)).material_index = km
    dessous = [b.bm.verts.new((v.co.x, v.co.y, 2.09)) for v in tour]
    som2 = b.bm.verts.new((0, 0, 2.5))
    for i in range(8):
        b.bm.faces.new((dessous[(i + 1) % 8], dessous[i], som2)).material_index = km
    return b.objet(f"PARASOL_{k + 1}", coll)


def _transat(coll):
    b = M._Bm()
    b.boite(-0.95, -0.3, 0.28, 0.6, 0.3, 0.34, "VN_Toile_Blanche")
    # dossier incliné
    k = b.mat("VN_Toile_Blanche")
    v = [b.bm.verts.new(p) for p in ((0.6, -0.3, 0.34), (0.6, 0.3, 0.34), (1.0, 0.3, 0.85), (1.0, -0.3, 0.85))]
    b.bm.faces.new(v).material_index = k
    v2 = [b.bm.verts.new((p.co.x - 0.04, p.co.y, p.co.z - 0.03)) for p in v]
    b.bm.faces.new(list(reversed(v2))).material_index = k
    for x in (-0.9, 0.55):
        for y in (-0.27, 0.27):
            b.boite(x - 0.03, y - 0.03, 0.0, x + 0.03, y + 0.03, 0.29, "VN_Bois_Clair")
    return b.objet("TRANSAT", coll)


def _poste(coll):
    """Poste de secours : cabine en bois sur pilotis, toit, échelle."""
    b = M._Bm()
    for x in (-1.0, 1.0):
        for y in (-1.0, 1.0):
            b.boite(x - 0.08, y - 0.08, -0.4, x + 0.08, y + 0.08, 2.2, "VN_Bois_Clair")
    b.boite(-1.2, -1.2, 2.2, 1.2, 1.2, 2.35, "VN_Bois_Clair")
    b.boite(-1.1, -1.1, 2.35, 1.1, 1.1, 4.1, "VN_Toile_Blanche")
    b.boite(-1.4, -1.4, 4.1, 1.4, 1.4, 4.3, "VN_Toile_Rouge")
    for z in np.arange(0.2, 2.2, 0.35):
        b.boite(1.2, -0.3, z, 1.5, 0.3, z + 0.06, "VN_Bois_Clair")
    return b.objet("POSTE_SECOURS", coll)


def _serviette(k, coll):
    """Serviette de plage 1,8 x 0,9 m d'une couleur, à plat (x : la longueur)."""
    b = M._Bm()
    b.boite(-0.9, -0.45, 0.0, 0.9, 0.45, 0.02, SERVIETTES[k])
    return b.objet(f"SERVIETTE_{k + 1}", coll)


def _corps(b, peau, maillot, haut, cheveux=True):
    """Un baigneur debout (repère local : face vers +x, pieds en 0) : jambes, maillot ou short, torse, bras, tête."""
    for y in (-0.09, 0.09):
        b.cylindre(0, y, 0.0, 0.82, 0.065, peau, cotes=6, r1=0.075)
    b.boite(-0.11, -0.18, 0.72, 0.11, 0.18, 0.95, maillot)
    b.boite(-0.12, -0.19, 0.95, 0.12, 0.19, 1.42, haut)
    for y in (-0.25, 0.25):
        b.cylindre(0, y, 0.82, 1.4, 0.045, peau, cotes=6, r1=0.055)
    b.cylindre(0, 0, 1.42, 1.5, 0.05, peau, cotes=6)
    b.cylindre(0, 0, 1.5, 1.74, 0.105, peau, cotes=8, r1=0.085)
    if cheveux:
        b.cylindre(-0.01, 0, 1.66, 1.77, 0.11, "VN_Cheveux", cotes=8, r1=0.06)


def _baigneurs(coll):
    """Deux baigneurs debout (maillots de couleur, torse nu ou en t-shirt) et deux allongés (sur le dos, sur le ventre)."""
    noms = []
    for k, (peau, maillot, haut) in enumerate((("VN_Peau_1", "VN_Toile_Bleue", "VN_Peau_1"),
                                               ("VN_Peau_2", "VN_Toile_Rouge", "VN_Toile_Blanche"),
                                               ("VN_Peau_3", "VN_Toile_Jaune", "VN_Toile_Verte"))):
        b = M._Bm()
        _corps(b, peau, maillot, haut)
        noms.append(b.objet(f"BAIGNEUR_{k + 1}", coll))
    for k, (peau, maillot) in enumerate((("VN_Peau_2", "VN_Toile_Rose"), ("VN_Peau_1", "VN_Toile_Bleue"))):
        b = M._Bm()                                         # allongé : le corps couché le long de x, à 12 cm du sol
        b.boite(-0.85, -0.17, 0.04, -0.05, 0.17, 0.2, peau)            # jambes
        b.boite(-0.1, -0.19, 0.04, 0.12, 0.19, 0.24, maillot)
        b.boite(0.1, -0.2, 0.04, 0.5, 0.2, 0.25, peau if k == 0 else maillot)
        b.boite(0.5, -0.06, 0.06, 0.6, 0.06, 0.2, peau)                # cou
        b.boite(0.58, -0.1, 0.04, 0.82, 0.1, 0.24, peau)               # tête
        b.boite(0.62, -0.11, 0.18, 0.84, 0.11, 0.27, "VN_Cheveux")
        noms.append(b.objet(f"ALLONGE_{k + 1}", coll))
    return noms


def _jardiniere(coll):
    """Jardinière de pierre blanche 6 x 1,6 m, garnie de fleurs roses, fuchsia et blanches (image d'ambiance 4)."""
    b = M._Bm()
    b.boite(-0.8, -3.0, 0.0, 0.8, 3.0, 0.55, "VN_Pierre_Blanche")
    b.boite(-0.7, -2.9, 0.55, 0.7, 2.9, 0.6, "VN_Terreau")
    rng = random.Random(11)
    for _ in range(130):
        x, y = rng.uniform(-0.65, 0.65), rng.uniform(-2.85, 2.85)
        h = rng.uniform(0.75, 1.05)
        nom = rng.choice(["VN_Fleur_Rose", "VN_Fleur_Rose", "VN_Fleur_Fuchsia", "VN_Fleur_Blanche", "VN_Feuille_Bac",
                          "VN_Feuille_Bac"])
        r_ = rng.uniform(0.07, 0.12)
        b.boite(x - r_, y - r_, h - r_, x + r_, y + r_, h + r_, nom)
    return b.objet("JARDINIERE", coll)


def _sur_route(plan, pts, marge=0.6):
    """Vrai si un des points est sur une chaussée (ou à moins de `marge` de son bord)."""
    for t in plan.troncons:
        if t.niveau not in ("SOL", "PONT"):
            continue
        demi = t.type.chaussee / 2 + marge
        for a, b in zip(t.points, t.points[1:]):
            for q in pts:
                if P.distance_segment(q, a, b)[0] < demi:
                    return True
    return False


def promenade(plan, poly, mer, z_eau, coll, rng):
    """Parapet de pierre blanche le long du haut de la plage (côtés de la plage qui ne touchent pas la mer), ouvert tous les 75 m
    sur 14 m ; jardinières et bancs côté promenade, tournés vers la mer. Rend (maillage du parapet, objets)."""
    from marine import Maille, orienter
    m = Maille()
    objets = []
    for a, b in zip(poly, poly[1:] + poly[:1]):
        mil = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        if min(P.distance_segment(mil, c, d)[0] for c, d in zip(mer, mer[1:] + mer[:1])) < 12.0:
            continue                                         # côté mer
        L = P.dist(a, b)
        if L < 5:
            continue
        u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
        n = (-u[1], u[0])
        if not P.dans_polygone((mil[0] + n[0] * 3, mil[1] + n[1] * 3), poly):
            n = (-n[0], -n[1])                               # n : vers la plage
        s_ = 0.0
        while s_ < L:
            fin = min(L, s_ + PARAPET["pas_ouverture_m"] - PARAPET["ouverture_m"])
            # le parapet est posé 1,5 m sur le sable (la plage touche souvent la chaussée de la corniche : relevé du 06/11)
            p0 = (a[0] + u[0] * s_ + n[0] * 1.5, a[1] + u[1] * s_ + n[1] * 1.5)
            p1 = (a[0] + u[0] * fin + n[0] * 1.5, a[1] + u[1] * fin + n[1] * 1.5)
            if _sur_route(plan, [p0, p1, ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2)]):
                s_ = fin + PARAPET["ouverture_m"]
                continue
            z0 = plan.relief.hauteur(p0) + S.H_TROTTOIR
            z1 = plan.relief.hauteur(p1) + S.H_TROTTOIR
            e = PARAPET["epais"] / 2
            coins = [(p0[0] - n[0] * e, p0[1] - n[1] * e), (p1[0] - n[0] * e, p1[1] - n[1] * e),
                     (p1[0] + n[0] * e, p1[1] + n[1] * e), (p0[0] + n[0] * e, p0[1] + n[1] * e)]
            zb = min(z0, z1) - 1.5
            zh = [z0 + PARAPET["haut"], z1 + PARAPET["haut"], z1 + PARAPET["haut"], z0 + PARAPET["haut"]]
            m.face([(q[0], q[1], zh[i]) for i, q in enumerate(coins)], "VN_Pierre_Blanche")
            for i in range(4):
                j = (i + 1) % 4
                m.face([(coins[i][0], coins[i][1], zb), (coins[j][0], coins[j][1], zb), (coins[j][0], coins[j][1], zh[j]),
                        (coins[i][0], coins[i][1], zh[i])], "VN_Pierre_Blanche")
            # jardinières et bancs côté promenade (n est vers la plage : on recule de 2,5 m)
            k = s_ + PAS_JARDINIERE_M / 2
            alterne = 0
            while k < fin - 3:
                q = (a[0] + u[0] * k - n[0] * 1.2, a[1] + u[1] * k - n[1] * 1.2)
                if _sur_route(plan, [q], marge=1.5):
                    q = (a[0] + u[0] * k + n[0] * 3.6, a[1] + u[1] * k + n[1] * 3.6)    # sur le sable, au pied du parapet
                if not _sur_route(plan, [q], marge=1.5):
                    z = plan.relief.hauteur(q) + S.H_TROTTOIR
                    vers_mer = math.degrees(math.atan2(n[1], n[0]))
                    if alterne % 2 == 0:
                        objets.append(("JARDINIERE", q[0], q[1], z, vers_mer))
                    else:
                        objets.append(("BANC", q[0], q[1], z, vers_mer + 180))
                    alterne += 1
                k += PAS_JARDINIERE_M / 2
            s_ = fin + PARAPET["ouverture_m"]
    ob = m.objet("VN_Ouvrages_Promenade", coll) if m.f else None
    return ob, objets


def construire(plan, r, lieux, coll, coll_modeles):
    plage = next(q for q in plan.quartiers if q["type"] == "PLAGE")
    poly = plage["poly"]
    mer = plan.relief.mers[0][0]
    z_eau = plan.relief.mers[0][1]
    for k in range(3):
        _parasol(k, coll_modeles)
    _transat(coll_modeles)
    _poste(coll_modeles)
    _jardiniere(coll_modeles)
    for k in range(len(SERVIETTES)):
        _serviette(k, coll_modeles)
    _baigneurs(coll_modeles)
    # le bord de l'eau : les côtés de la plage qui touchent la mer
    bord = []
    for a, b in zip(poly, poly[1:] + poly[:1]):
        m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        if min(P.distance_segment(m, c, d)[0] for c, d in zip(mer, mer[1:] + mer[:1])) < 3.0:
            bord.append((a, b))
    rng = random.Random(2026)
    objets = []
    som, faces = [], []
    interdits = [l for l in lieux]
    for a, b in bord:
        L = P.dist(a, b)
        u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
        n = (-u[1], u[0])
        if P.dans_polygone((a[0] + u[0] * L / 2 + n[0] * 8, a[1] + u[1] * L / 2 + n[1] * 8), poly) is False:
            n = (-n[0], -n[1])                              # n : vers la terre
        # écume : des morceaux de 4 à 9 m, côté mer
        s_ = 0.0
        while s_ < L:
            l_ = rng.uniform(1.5, 5.0)
            if rng.random() < 0.55:
                e0, e1 = ECUME_M
                e0 += rng.uniform(-0.3, 0.4)
                p0 = (a[0] + u[0] * s_, a[1] + u[1] * s_)
                p1 = (a[0] + u[0] * min(L, s_ + l_), a[1] + u[1] * min(L, s_ + l_))
                q = [(p0[0] - n[0] * e0, p0[1] - n[1] * e0), (p1[0] - n[0] * e0, p1[1] - n[1] * e0),
                     (p1[0] - n[0] * e1, p1[1] - n[1] * e1), (p0[0] - n[0] * e1, p0[1] - n[1] * e1)]
                i = len(som)
                som += [(x, y, z_eau + 0.03) for x, y in q]
                f = (i, i + 1, i + 2, i + 3)
                p0_, p1_, p2_ = som[i], som[i + 1], som[i + 2]
                if (p1_[0] - p0_[0]) * (p2_[1] - p0_[1]) - (p1_[1] - p0_[1]) * (p2_[0] - p0_[0]) < 0:
                    f = tuple(reversed(f))
                faces.append(f)
            s_ += l_ + rng.uniform(0.5, 3.0)
        # parasols et transats en rangées parallèles à l'eau
        for d in np.arange(ZONE_M[0], ZONE_M[1], PAS_M):
            s_ = rng.uniform(2, 6)
            while s_ < L - 2:
                p = (a[0] + u[0] * s_ + n[0] * d + rng.uniform(-1, 1), a[1] + u[1] * s_ + n[1] * d + rng.uniform(-1, 1))
                s_ += PAS_M + rng.uniform(-1.5, 2.5)
                if rng.random() > 0.55 or not P.dans_polygone(p, poly):
                    continue
                if any(math.hypot(p[0] - l.x, p[1] - l.y) < 18 for l in interdits):
                    continue
                z = float(S.hauteurs(plan, np.array([p]))[S.G_PLAGE][0])
                if z < z_eau + 0.4:
                    continue
                lacet = math.degrees(math.atan2(-n[1], -n[0]))     # transats tournés vers la mer
                objets.append((f"PARASOL_{rng.randrange(3) + 1}", p[0], p[1], z, rng.uniform(0, 360)))
                for cote in (-1, 1):
                    t = (p[0] + u[0] * 0.8 * cote - n[0] * 0.4, p[1] + u[1] * 0.8 * cote - n[1] * 0.4)
                    objets.append(("TRANSAT", t[0], t[1], z, lacet + rng.uniform(-8, 8)))
        # serviettes (et un baigneur allongé sur une sur deux) entre les parasols ; promeneurs debout au bord de l'eau
        s_ = rng.uniform(1, 5)
        while s_ < L - 2:
            d = rng.uniform(6.0, 42.0)
            p = (a[0] + u[0] * s_ + n[0] * d, a[1] + u[1] * s_ + n[1] * d)
            s_ += rng.uniform(3.0, 9.0)
            if not P.dans_polygone(p, poly) or any(math.hypot(p[0] - l.x, p[1] - l.y) < 18 for l in interdits):
                continue
            z = float(S.hauteurs(plan, np.array([p]))[S.G_PLAGE][0])
            if z < z_eau + 0.35:
                continue
            if any(math.hypot(p[0] - o[1], p[1] - o[2]) < 2.2 for o in objets[-12:]):
                continue
            lacet = math.degrees(math.atan2(n[1], n[0])) + rng.uniform(-25, 25)      # tête vers la terre
            objets.append((f"SERVIETTE_{rng.randrange(len(SERVIETTES)) + 1}", p[0], p[1], z + 0.01, lacet))
            if rng.random() < 0.6:
                objets.append((f"ALLONGE_{rng.randrange(2) + 1}", p[0], p[1], z + 0.03, lacet))
        s_ = rng.uniform(2, 10)
        while s_ < L - 2:
            d = rng.uniform(-1.5, 4.0)                      # les pieds dans l'eau, ou juste au bord
            p = (a[0] + u[0] * s_ + n[0] * d, a[1] + u[1] * s_ + n[1] * d)
            s_ += rng.uniform(6.0, 22.0)
            if any(math.hypot(p[0] - l.x, p[1] - l.y) < 18 for l in interdits):
                continue
            z = max(z_eau - 0.25, float(S.hauteurs(plan, np.array([p]))[S.G_PLAGE][0]))
            objets.append((f"BAIGNEUR_{rng.randrange(3) + 1}", p[0], p[1], z, rng.uniform(0, 360)))
    # postes de secours : un tous les ~250 m, à 20 m de l'eau
    for a, b in bord[::3]:
        m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        L = P.dist(a, b)
        u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
        n = (-u[1], u[0])
        if not P.dans_polygone((m[0] + n[0] * 8, m[1] + n[1] * 8), poly):
            n = (-n[0], -n[1])
        p = (m[0] + n[0] * 22, m[1] + n[1] * 22)
        if P.dans_polygone(p, poly) and not any(math.hypot(p[0] - l.x, p[1] - l.y) < 18 for l in interdits):
            z = float(S.hauteurs(plan, np.array([p]))[S.G_PLAGE][0])
            objets.append(("POSTE_SECOURS", p[0], p[1], z, math.degrees(math.atan2(-n[1], -n[0]))))
    if faces:
        C.maillage("VN_Eau_Ecume", som, faces, [0] * len(faces), ["VN_Ecume"], coll, lisse=False)
    _, prom = promenade(plan, poly, mer, z_eau, coll, rng)
    objets += prom
    chemin = os.path.join(P.DATA, "Mobilier_VilleNeuve.csv")
    with open(chemin, encoding="utf-8") as f:
        deja = sum(1 for _ in f) - 1
    with open(chemin, "a", newline="", encoding="utf-8") as f:
        for k, (g, x, y, z, l) in enumerate(objets):
            f.write(f"{g}_{deja + k:05d},{g},{round(x, 2)},{round(y, 2)},{round(z, 2)},{round(l % 360, 1)}\n")
    par = {}
    for o in objets:
        g = o[0].split("_")[0]
        par[g] = par.get(g, 0) + 1
    return {"ecume_morceaux": len(faces), "objets": len(objets), "par_type": par, "bords_eau": len(bord)}
