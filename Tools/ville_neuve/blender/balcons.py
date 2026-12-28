"""DA2 (28/12, images du créateur) : sur les immeubles du secteur, des balcons vitrés avec des plantes, des terrasses à
pergola sur les toits ; sur les avenues, les marquages. Appelé par marche.py.

Les travées viennent de Saved/Claude/TM3/blender/moderne.json (les pièces posées dans la carte) ; le dehors de chaque façade
vient de la vitre qui lui correspond dans Data/VilleNeuve/Vitres.csv."""
import csv
import json
import math
import os
import random

import plan as P

ETAGES = ("M_Beton", "M_Brique", "M_Metal")                 # le mur de verre (M_Verre) reste lisse
L_TRAVEE = 3.0


def _travees(repere):
    """Les travées sur rue : (repère au milieu de la travée, largeur, z des planchers, z du toit, clé de la façade)."""
    with open(os.path.join(P.RACINE, "Saved", "Claude", "TM3", "blender", "moderne.json"), encoding="utf-8") as f:
        pieces = json.load(f)
    vitres = {}
    with open(os.path.join(P.DATA, "Vitres.csv"), encoding="utf-8-sig", newline="") as f:
        for r in csv.DictReader(f):
            if r["type"] == "VITRE_VITRINE":
                x, y = float(r["x_cm"]) / 100, float(r["y_cm"]) / 100
                vitres.setdefault((int(x // 4), int(y // 4)), []).append((x, y, float(r["nx"]), float(r["ny"])))
    colonnes = {}
    for piece, pos, lacet, ech, *_ in pieces:
        cle = (round(pos[0] / 20), round(pos[1] / 20), round(lacet / 2))
        colonnes.setdefault(cle, []).append((piece, pos[2] / 100))
    sortie = []
    for piece, pos, lacet, ech, *_ in pieces:
        if piece not in ("M_RDC_Vitrine", "M_RDC_Porte_Boutique"):
            continue
        x0, y0, large = pos[0] / 100, pos[1] / 100, L_TRAVEE * ech[0]
        mx, my, meilleur = None, None, 9.0
        for i in range(int(x0 // 4) - 1, int(x0 // 4) + 2):
            for j in range(int(y0 // 4) - 1, int(y0 // 4) + 2):
                for x, y, nx, ny in vitres.get((i, j), ()):
                    ux, uy = x - nx * 0.02 - x0, y - ny * 0.02 - y0              # du début de la travée à son milieu
                    d = abs(math.hypot(ux, uy) - large / 2) + abs(ux * nx + uy * ny) * 4
                    if d < meilleur:
                        mx, my, meilleur, n = x - nx * 0.02, y - ny * 0.02, d, (nx, ny)
        if piece == "M_RDC_Porte_Boutique":                               # la porte n'a pas de vitre : le milieu de la travée
            a = math.radians(lacet)
            mx, my = x0 + math.cos(a) * large / 2, y0 + math.sin(a) * large / 2
            n, meilleur = (-math.sin(a), math.cos(a)), 0.0
        if meilleur > 0.2:
            continue
        au_dessus = colonnes[(round(pos[0] / 20), round(pos[1] / 20), round(lacet / 2))]
        planchers = sorted(z for p, z in au_dessus if p in ETAGES)
        toits = [z for p, z in au_dessus if p == "M_Acrotere"]
        if not toits:
            continue
        rep = repere(mx, my, math.degrees(math.atan2(n[1], n[0])))
        facade = (round(math.degrees(math.atan2(n[1], n[0]))), round(mx * n[0] + my * n[1], 0))
        sortie.append((rep, large, planchers, max(toits), facade))
    return sortie


def _garde_corps(piece, rep, z, large, v, cotes, plein=False):
    lu = large if plein else large - 0.16
    rep.boite(piece, 0, v, z + 0.08, z + 0.98, lu, 0.025, "VN_Verre_Balcon", dessous=True)
    rep.boite(piece, 0, v, z + 1.00, z + 1.055, lu, 0.06, "VN_Metal_Fonce", dessous=True)
    for u in (-lu / 2 + 0.03, lu / 2 - 0.03):
        rep.boite(piece, u, v, z, z + 1.0, 0.05, 0.05, "VN_Metal_Fonce")
        if cotes:
            rep.boite(piece, u, v / 2, z + 0.08, z + 0.98, 0.025, v, "VN_Verre_Balcon", dessous=True)
            rep.boite(piece, u, v / 2, z + 1.00, z + 1.055, 0.06, v, "VN_Metal_Fonce", dessous=True)


def _balcon(piece, rep, z, large, rng, buissons, bandeau):
    lu = large + 0.02 if bandeau else large - 0.14
    rep.boite(piece, 0, 0.50, z - 0.16, z, lu, 1.00, "VN_Pierre_Blanche", dessous=True)
    _garde_corps(piece, rep, z, large, 0.95, not bandeau, plein=bandeau)
    if rng.random() < 0.45:                                                  # un bac et sa plante
        u = rng.uniform(-0.6, 0.6)
        rep.boite(piece, u, 0.66, z, z + 0.30, 0.90, 0.30, "VN_Metal_Fonce")
        for du in (-0.24, 0.24):
            buissons.append((rep.xy(u + du, 0.66), z + 0.24, rng.uniform(0.38, 0.62)))


def _pergola(piece, rep, z, large, rng, buissons):
    for u in (-large + 0.15, large - 0.15):
        for v in (-0.55, -3.0):
            rep.boite(piece, u, v, z, z + 2.65, 0.11, 0.11, "VN_Bois_Pile")
    for v in (-0.55, -3.0):
        rep.boite(piece, 0, v, z + 2.65, z + 2.78, large * 2 - 0.1, 0.12, "VN_Bois_Pile", dessous=True)
    u = -large + 0.3
    while u < large - 0.2:
        rep.boite(piece, u, -1.77, z + 2.78, z + 2.85, 0.09, 2.9, "VN_Bois_Pont", dessous=True)
        u += 0.34
    for u in (-large + 0.55, large - 0.55):
        rep.boite(piece, u, -2.7, z, z + 0.45, 0.6, 0.6, "VN_Metal_Fonce")
        buissons.append((rep.xy(u, -2.7), z + 0.4, rng.uniform(0.8, 1.1)))


def balcons(piece, repere, buissons):
    rng = random.Random(2815)
    facades = {}
    for t in _travees(repere):
        facades.setdefault(t[4], []).append(t)
    nb = {"balcons": 0, "pergolas": 0}
    for cle in sorted(facades):
        travees = facades[cle]
        travees.sort(key=lambda t: t[0].c[0] * t[0].a[0] + t[0].c[1] * t[0].a[1])
        style = rng.choice(("bandeau", "alterne", "alterne", "rien"))
        for k, (rep, large, planchers, toit, _) in enumerate(travees):
            for e, z in enumerate(planchers):
                if style == "bandeau" or (style == "alterne" and (k + e) % 2 == 0):
                    _balcon(piece, rep, z, large, rng, buissons, style == "bandeau")
                    nb["balcons"] += 1
            if style != "rien":                                              # la terrasse : un garde-corps sur l'acrotère
                _garde_corps(piece, rep, toit + 0.55, large, -0.10, False, plein=True)
                if rng.random() < 0.5:
                    u = rng.uniform(-0.8, 0.8)
                    rep.boite(piece, u, -0.75, toit, toit + 0.62, 1.0, 0.45, "VN_Metal_Fonce")
                    buissons.append((rep.xy(u, -0.75), toit + 0.55, rng.uniform(0.7, 1.0)))
        if style != "rien" and len(travees) >= 3:
            rep, large, _, toit, _ = travees[len(travees) // 2]
            _pergola(piece, rep, toit, large, rng, buissons)
            nb["pergolas"] += 1
    return nb


# ---------------------------------------------------------------- les marquages des avenues du secteur

def marquages(piece, plan):
    """Comme sur l'image de la rue : une bande centrale hachurée et une piste cyclable rouge de chaque côté."""
    quartiers = [q["poly"] for q in plan.quartiers if q["Name"] in ("HALLES", "SQUARE_4")]
    avenues = [t for t in plan.troncons if t.niveau == "SOL" and t.type.chaussee >= 20
               and any(P.dans_polygone(p[:2], q) for p in t.points for q in quartiers)]
    autres = [(t, a, b) for t in plan.troncons if t.niveau in ("SOL", "PONT") for a, b in zip(t.points, t.points[1:])]

    def carrefour(p, moi):
        return any(t is not moi and abs(a[0] - p[0]) < 90 and abs(a[1] - p[1]) < 90
                   and P.distance_segment(p, a, b)[0] < t.type.chaussee / 2 + 7.0 for t, a, b in autres)

    nb = 0
    for t in avenues:
        # des points tous les 2 m le long de l'axe
        axe = []
        for a, b in zip(t.points, t.points[1:]):
            L = math.hypot(b[0] - a[0], b[1] - a[1])
            n = max(1, int(L / 2.0))
            axe += [(a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n) for k in range(n)]
        for i, (p, q) in enumerate(zip(axe, axe[1:])):
            if carrefour(p, t) or carrefour(q, t):
                continue
            dx, dy = q[0] - p[0], q[1] - p[1]
            L = math.hypot(dx, dy) or 1.0
            nx, ny = -dy / L, dx / L
            z = t.z_au_point(p, plan.relief) + 0.026

            def bande(d0, d1, mat, dz=0.0):
                piece.face([(p[0] + nx * d0, p[1] + ny * d0, z + dz), (q[0] + nx * d0, q[1] + ny * d0, z + dz),
                            (q[0] + nx * d1, q[1] + ny * d1, z + dz), (p[0] + nx * d1, p[1] + ny * d1, z + dz)], mat, (0, 0, 1))

            for s in (-1, 1):
                bande(s * 6.6, s * 8.4, "VN_Int_Piste")                     # la piste cyclable
                bande(s * 6.45, s * 6.6, "VN_Peinture", 0.002)
                bande(s * 8.4, s * 8.55, "VN_Peinture", 0.002)
                bande(s * 1.25, s * 1.42, "VN_Peinture", 0.002)             # les bords de la bande centrale
            if i % 2 == 0:                                                  # une hachure en biais tous les 4 m
                ux, uy = dx / L, dy / L
                coin = lambda d, a: (p[0] + nx * d + ux * a, p[1] + ny * d + uy * a, z + 0.004)
                piece.face([coin(-1.25, 0.0), coin(1.25, 1.6), coin(1.25, 2.05), coin(-1.25, 0.45)], "VN_Peinture", (0, 0, 1))
            nb += 1
    return nb
