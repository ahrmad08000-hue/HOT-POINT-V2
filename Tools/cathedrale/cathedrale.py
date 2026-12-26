"""TG1F : la cathédrale de la colline, entière : église, clochers, tribune, galeries, chemins de ronde, sacristie, crypte, trésor, socle,
parvis, rampe. Fiche : TASKS/TG1F-cathedrale.md ; dessin : Saved/Claude/TG1/monument/choix_A.jpg.

  blender -b --factory-startup --python-exit-code 1 --python Tools/cathedrale/cathedrale.py -- [fbx] [rendu=vue,vue]

Repère du lieu : voir formes.py. Écrit Saved/Claude/TG1/cathedrale/fbx/SM_CAT_*.fbx, plan.json (repères du jeu, contrôle des pièces)."""
import json
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
from formes import *                                        # noqa: E402,F403
import formes as F                                          # noqa: E402

RACINE = os.path.dirname(os.path.dirname(ICI))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TG1", "cathedrale")
S = 5.4                                                     # sol de l'église au-dessus du sol de la crypte
PARVIS = 3.0                                                # sol du parvis
NEF, BC, EPM = 6.0, 12.5, 1.0                               # axe des piliers, axe du mur des bas-côtés, épaisseur des murs
TX0, TX1, TY = -18.0, -6.0, 20.5                            # transept : murs en x et bout des bras
BAIES = [22.0, 15.0, 8.0, 1.0, -6.0]                        # travées de la nef
ZG, ZV = S + 9.5, S + 12.6                                  # sol des galeries, naissance de la grande voûte
ZH = S + 20.6                                               # haut des grands murs
FACADE, TOUR_X0, TOUR_Y0, TOUR_Y1 = 32.0, 22.0, 7.0, 17.0
APSE = (-30.0, 0.0)
P = {}


def piece(nom, collision=True):
    if nom not in P:
        P[nom] = Piece(nom, collision)
    return P[nom]


def gable(M_mur, L, z0, h):
    return [(L, z0), (L / 2, z0 + h), (0.0, z0)]


def contrefort(p, dec, x, y, s, z0, etages, l=1.0):
    """Contrefort à ressauts contre un mur (s : côté +y ou -y) ; etages : (haut, saillie)."""
    b = z0
    for i, (h, d) in enumerate(etages):
        p.boite(x - l / 2, y, b, x + l / 2, y + s * d, h, "Pierre", MIEL, 0.9)
        if i + 1 < len(etages):                             # glacis
            d2 = etages[i + 1][1]
            v = [(x - l / 2, y + s * d2, h + 0.55), (x + l / 2, y + s * d2, h + 0.55), (x + l / 2, y + s * d, h), (x - l / 2, y + s * d, h)]
            p.faces(v, [(0, 1, 2, 3) if s < 0 else (3, 2, 1, 0)], "Lisse", CLAIRE)
            for a in (-1, 1):
                t = [(x + a * l / 2, y + s * d2, h), (x + a * l / 2, y + s * d, h), (x + a * l / 2, y + s * d2, h + 0.55)]
                p.faces(t, [(0, 1, 2) if a * s > 0 else (2, 1, 0)], "Lisse", CLAIRE)
        dec.boite(x - l / 2 - 0.08, y, h - 0.12, x + l / 2 + 0.08, y + s * (d + 0.10), h + 0.04, "Lisse", CLAIRE)
        b = h


def corniche(dec, a, b, z, n, r=0.18, saillie=0.0, mat="Lisse", c=CLAIRE):
    """Bandeau mouluré le long d'un mur, de a à b ; n : dehors."""
    q = [(a[0] + n[0] * saillie, a[1] + n[1] * saillie, z), (b[0] + n[0] * saillie, b[1] + n[1] * saillie, z)]
    dec.balayage(q, [(-r, -r), (r * 1.2, -r * 0.5), (r * 1.6, r * 0.4), (r * 1.6, r), (-r, r)] if (b[0] - a[0]) * n[1] - (b[1] - a[1]) * n[0] > 0
                 else [(r, -r), (r, r), (-r * 1.6, r), (-r * 1.6, r * 0.4), (-r * 1.2, -r * 0.5)], mat, c, lisse=False)


# ================================================================ la nef, le choeur

def nef():
    g, d, v, vt = piece("Nef"), piece("Nef_Decor", False), piece("Vitraux"), piece("Voutes", False)
    for s in (1, -1):
        travees = [(BAIES[i + 1], BAIES[i], "nef") for i in range(4)] + [(-24.0, -18.0, "choeur"), (-30.0, -24.0, "choeur")]
        for k, (x0, x1, ou) in enumerate(travees):
            L, xm = x1 - x0, (x0 + x1) / 2
            # grand mur sur les piliers : arcade, baies de la galerie, fenêtre haute
            m = Mur(g, (x1, s * NEF), (x0, s * NEF), S, ZH, 1.1) if s > 0 else Mur(g, (x0, s * NEF), (x1, s * NEF), S, ZH, 1.1)
            c = m.porte(L / 2, L - 1.5, S + 4.6, 0.85)
            tri = [m.fenetre(L / 2 + e * L / 4.2, L / 3.1, ZG + 0.95, ZG + 2.1, 0.9) for e in (-1, 0, 1)]
            verriere(m, d, v, L / 2, 2.9, S + 14.9, S + 17.2, 0.95, image=k + (2 if s < 0 else 0), prof=0.35)
            m.construire()
            for pr in (0.0, 1.1):
                m.moulure(d, c[1:-1], 0.17, pr)
                m.moulure(d, ogive(L / 2 - (L - 1.5) / 2 - 0.32, L / 2 + (L - 1.5) / 2 + 0.32, S + 4.6, S + 4.6, 0.85), 0.10, pr)
            for t in tri:
                for pr in (0.12, 0.98):
                    m.moulure(d, t, 0.09, pr)
            for e in (-0.5, 0.5):                           # colonnettes de la galerie
                q = m.pt(L / 2 + e * L / 2.1, 0, 1.1)
                fut(d, q.x, q.y - s * 0.02, ZG + 0.95, ZG + 2.6, 0.13)
            interieur = (0, -s)
            corniche(d, (x0, s * (NEF - 0.55)), (x1, s * (NEF - 0.55)), ZG - 0.25, interieur)
            corniche(d, (x0, s * (NEF - 0.55)), (x1, s * (NEF - 0.55)), S + 14.0, interieur, 0.13)
            corniche(d, (x0, s * (NEF + 0.55)), (x1, s * (NEF + 0.55)), ZH - 0.1, (0, s), 0.26)
            # mur du bas-côté
            b = Mur(g, (x1, s * BC), (x0, s * BC), S, S + 11.9, EPM) if s > 0 else Mur(g, (x0, s * BC), (x1, s * BC), S, S + 11.9, EPM)
            sacristie = ou == "choeur" and s > 0 and k == 4
            if sacristie:
                c = b.porte(L / 2, 1.7, S + 2.0, 0.9)
                b.moulure(d, c, 0.12, EPM)
                b.moulure(d, c, 0.12, 0.0)
            elif not (ou == "choeur" and s > 0):
                verriere(b, d, v, L / 2, 2.6, S + 2.6, S + 5.6, 1.0, image=2 * k + (1 if s < 0 else 0))
            for e in (-1, 1):                               # petites fenêtres de la galerie
                if not (ou == "choeur" and s > 0):
                    verriere(b, d, v, L / 2 + e * L / 5, 0.8, ZG + 0.8, ZG + 1.5, 1.0, image=k + e + 1, r=0.05)
            b.construire()
            corniche(d, (x0, s * (BC + 0.5)), (x1, s * (BC + 0.5)), S + 11.9, (0, s), 0.22)
            corniche(d, (x0, s * (BC + 0.5)), (x1, s * (BC + 0.5)), S + 1.3, (0, s), 0.12)
            corniche(d, (x0, s * (BC + 0.5)), (x1, s * (BC + 0.5)), ZG - 0.3, (0, s), 0.13)
            corniche(d, (x0, s * (BC - 0.5)), (x1, s * (BC - 0.5)), S + 1.6, (0, -s), 0.09)
            # voûtes, galerie, toit du bas-côté
            y0, y1 = sorted((s * (NEF + 0.5), s * (BC - 0.5)))
            voute(vt, d, x0, x1, y0, y1, S + 4.9, 0.62, 0.62, 10)
            piece("Toits").faces([(x0, s * (BC + 0.75), S + 11.85), (x1, s * (BC + 0.75), S + 11.85), (x1, s * (NEF + 0.5), S + 14.5), (x0, s * (NEF + 0.5), S + 14.5)],
                                 [(0, 1, 2, 3) if s < 0 else (3, 2, 1, 0)], "Ardoise", (1, 1, 1), 0.6)
            piece("Toits").faces([(x0, s * (BC + 0.75), S + 11.7), (x1, s * (BC + 0.75), S + 11.7), (x1, s * (NEF + 0.5), S + 14.35), (x0, s * (NEF + 0.5), S + 14.35)],
                                 [(3, 2, 1, 0) if s < 0 else (0, 1, 2, 3)], "Bois", CHENE, 0.8)
            for e in range(1, int(L)):                      # chevrons de la galerie
                xx = x0 + e * L / int(L)
                d.balayage([(xx, s * (BC - 0.4), S + 11.72), (xx, s * (NEF + 0.6), S + 14.2)], rect(0.16, 0.2), "Bois", CHENE, 0.8, lisse=False)
            voute(vt, d, x0, x1, -NEF + 0.55, NEF - 0.55, ZV, 0.72, 0.62, 14) if s > 0 else None
        # sol des galeries, garde-corps côté nef (dans les baies)
        for x0, x1 in ((-6.0, 22.0), (-30.0, -18.0)):
            y0, y1 = sorted((s * (NEF + 0.5), s * (BC - 0.5)))
            g.dalle([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], ZG - 0.35, ZG, "Bois", CHENE, dessous="Lisse")
        # piliers, colonnettes jusqu'aux voûtes, contreforts et arcs-boutants
        for x in BAIES[1:4] + [-24.0]:
            pilier(g, d, x, s * NEF, S, S + 4.6)
            fut(d, x, s * (NEF - 0.62), S + 4.6, ZV + 0.1, 0.24)
            for e in (-0.3, 0.3):
                fut(d, x + e, s * (NEF - 0.56), S + 4.6, ZV + 0.1, 0.13)
            fut(d, x, s * (BC - 0.55), S, S + 5.0, 0.22)
        for x in BAIES[1:4] + [-24.0]:
            if x == -24.0 and s > 0:
                contrefort(g, d, x, s * (BC + 0.5), s, S + 4.8, [(S + 9.0, 1.6), (S + 14.6, 1.3)], 1.1)
            else:
                contrefort(g, d, x, s * (BC + 0.5), s, S - 0.2, [(S + 3.6, 2.4), (S + 9.0, 1.9), (S + 14.6, 1.3)], 1.1)
            pinacle(d, x, s * (BC + 1.15), S + 14.6, 1.15, 4.4)
            for zb, zh, ep in ((S + 12.6, S + 15.4, 0.70), (S + 14.2, S + 17.4, 0.50)):      # deux arcs superposés
                n, arc, dos = 10, [], []
                ya, yb = BC + 0.6, NEF + 0.5
                for i in range(n + 1):
                    t = i / n
                    y = ya + (yb - ya) * t
                    arc.append((y, zb + (zh - zb) * math.sin(t * math.pi / 2) - 0.0))
                    dos.append((y, zb + ep + 0.35 + (zh - zb + 0.15) * t))
                M = Matrix(((0, 1, 0, x - 0.32), (s, 0, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1)))
                g.plaque(arc + dos[::-1], [], 0.64, M, "Lisse", CLAIRE)
                d.balayage([(x, s * y, z + 0.05) for y, z in dos], rect(0.86, 0.16), "Lisse", CLAIRE, lisse=False)
        # parapet et chemin de ronde
        for x0, x1 in ((-5.4, 22.0),):
            y0, y1 = sorted((s * (NEF + 0.55), s * (NEF + LR)))
            g.boite(x0, y0, ZCR - 0.3, x1, y1, ZCR, "Lisse", CLAIRE)
            for i in range(14):                             # corbeaux
                xx = x0 + 1 + i * (x1 - x0 - 2) / 13
                M = Matrix(((0, 1, 0, xx - 0.18), (s, 0, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1)))
                d.plaque([(NEF + 0.5, ZCR - 1.5), (NEF + 0.75, ZCR - 1.35), (NEF + LR - 0.1, ZCR - 0.55), (NEF + LR - 0.1, ZCR - 0.3), (NEF + 0.5, ZCR - 0.3)], [], 0.36, M, "Lisse", CLAIRE)
            balustrade(g, d, (x0 + 0.3, s * (NEF + LR - 0.2)), (19.2, s * (NEF + LR - 0.2)), ZCR, 1.0, bouts=False)
            # devant la porte du clocher, le chemin s'élargit
            a0, a1 = sorted((s * (NEF + LR), s * (NEF + 4.6)))
            g.boite(18.9, a0, ZCR - 0.3, TOUR_X0, a1, ZCR, "Lisse", CLAIRE)
            balustrade(g, d, (19.1, s * (NEF + LR - 0.2)), (19.1, s * (NEF + 4.4)), ZCR, 1.0)
            balustrade(g, d, (19.1, s * (NEF + 4.4)), (TOUR_X0, s * (NEF + 4.4)), ZCR, 1.0, bouts=False)
            g.boite(x0 + 0.05, min(s * (NEF + 0.55), s * (NEF + LR)), ZCR, x0 + 0.35, max(s * (NEF + 0.55), s * (NEF + LR)), ZCR + 1.0, "Lisse", CLAIRE)
    # croisée : quatre gros piliers, voûte, arcs
    for x in (TX0, TX1):
        for s in (1, -1):
            g.tour(x, s * NEF, S, [(1.45, 0), (1.45, 0.4), (1.2, 0.6), (1.2, 0.8), (1.05, 1.0), (1.05, ZV - S)], 8, "Lisse", CLAIRE, tourne=math.pi / 8)
            for a in range(8):
                b = a * math.pi / 4
                fut(d, x + math.cos(b) * 1.08, s * NEF + math.sin(b) * 1.08, S, ZV + 0.1, 0.2)
    voute(vt, d, TX0 + 0.5, TX1 - 0.5, -NEF + 0.5, NEF - 0.5, ZV, 0.70, 0.70, 14)
    for s in (1, -1):                                       # la croisée rejoint les bras du transept
        y0, y1 = sorted((s * NEF, s * 13.2))
        raccord(vt, bord_voute(TX0 + 0.5, TX1 - 0.5, -NEF + 0.5, NEF - 0.5, ZV, 0.70, 0.70, "y", s * (NEF - 0.5)),
                bord_voute(TX0 + 0.5, TX1 - 0.5, y0, y1, ZV, 0.70, 0.80, "y", s * NEF))
    # les grands arcs de la croisée et du rond-point : ils ferment le vide entre deux voûtes
    for a, b in (((TX1, NEF), (TX1, -NEF)), ((TX0, -NEF), (TX0, NEF)), ((TX0, NEF), (TX1, NEF)), ((TX1, -NEF), (TX0, -NEF)), ((APSE[0], -NEF), (APSE[0], NEF))):
        m = Mur(g, a, b, ZV - 0.02, ZH, 0.9, mat="Lisse", c=CLAIRE)
        c = m.porte(m.L / 2, m.L - 1.7, ZV + 0.25, 0.68)
        m.construire()
        for pr in (0.0, 0.9):
            m.moulure(d, c[1:-1], 0.16, pr)
    # toits de la nef et du choeur
    toit_double(piece("Toits"), d, (FACADE - 1.4, 0), (APSE[0], 0), NEF + 0.95, ZH + 0.1, 8.4)
    # sol
    sol = piece("Sols")
    x0, x1 = APSE[0], TOUR_X0
    sol.dessus([(TX1, -BC + 0.4), (x1, -BC + 0.4), (x1, BC - 0.4), (TX1, BC - 0.4)], S, uvw=None)
    sol.dessus([(x0, -BC + 0.4), (TX0, -BC + 0.4), (TX0, BC - 0.4), (x0, BC - 0.4)], S)
    sol.dessus([(TOUR_X0, -TOUR_Y0), (FACADE - 0.6, -TOUR_Y0), (FACADE - 0.6, TOUR_Y0), (TOUR_X0, TOUR_Y0)], S)


LR = 2.95                                                   # largeur du chemin de ronde depuis l'axe des piliers
ZCR = S + 19.0                                              # chemin de ronde


def toit_double(p, dec, a, b, demi, z, h, bouts=(False, False)):
    """Toit à deux pans le long de a -> b, faîtage en crête."""
    L = math.dist(a, b)
    u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
    n = (-u[1], u[0])
    q = lambda pt, k, zz: (pt[0] + n[0] * k, pt[1] + n[1] * k, zz)  # noqa: E731
    for s in (1, -1):
        v = [q(a, s * demi, z), q(b, s * demi, z), q(b, 0, z + h), q(a, 0, z + h)]
        p.faces(v, [(0, 1, 2, 3) if s < 0 else (3, 2, 1, 0)], "Ardoise", (1, 1, 1), 0.6)
        p.faces([(x, y, zz - 0.25) for x, y, zz in v], [(3, 2, 1, 0) if s < 0 else (0, 1, 2, 3)], "Bois", CHENE, 0.8)
    dec.balayage([(a[0], a[1], z + h + 0.05), (b[0], b[1], z + h + 0.05)], boudin(0.16), "Uni", (0.42, 0.46, 0.50), 0.5)
    m = int(L / 1.1)
    for i in range(1, m):                                   # crête de fer
        x, y = a[0] + (b[0] - a[0]) * i / m, a[1] + (b[1] - a[1]) * i / m
        dec.tour(x, y, z + h + 0.15, [(0.05, 0), (0.03, 0.35), (0.10, 0.48), (0.0, 0.70)], 5, "Uni", (0.42, 0.46, 0.50), 0.5, lisse=False)


def transept():
    g, d, v, vt = piece("Transept"), piece("Transept_Decor", False), piece("Vitraux"), piece("Voutes", False)
    sol = piece("Sols")
    L = TX1 - TX0
    for s in (1, -1):
        # murs de côté (x = TX0, TX1), de la croisée au bout du bras
        for x, dehors in ((TX0, -1), (TX1, 1)):
            y0, y1 = NEF, TY
            haut = s * dehors                               # la face avant regarde dehors
            m = Mur(g, (x, s * y1), (x, s * y0), S, ZH, EPM) if haut > 0 and False else \
                (Mur(g, (x, s * y0), (x, s * y1), S, ZH, EPM) if (dehors < 0) == (s > 0) else Mur(g, (x, s * y1), (x, s * y0), S, ZH, EPM))
            U = lambda y, m=m, y0=y0, y1=y1, s=s: (y - y0) if math.dist(m.p0, (x, s * y0)) < 1e-6 else (y1 - y)  # noqa: E731
            c = m.porte(U(9.25), 5.4, S + 4.2, 0.85)          # vers le bas-côté ou le déambulatoire
            t = m.fenetre(U(9.25), 2.4, ZG, ZG + 1.5, 0.9)    # bout de la galerie, au-dessus du bras
            verriere(m, d, v, U(16.7), 2.4, S + 5.2 if x == TX0 else S + 3.4, S + 9.5, 1.0, image=1 if s > 0 else 3)
            verriere(m, d, v, U(16.7), 2.4, S + 14.6, S + 17.2, 1.0, image=2 if s > 0 else 0)
            m.construire()
            for pr in (0.0, EPM):
                m.moulure(d, c[1:-1], 0.16, pr)
                m.moulure(d, t, 0.10, pr)
            q0, q1 = (x + dehors * 0.5, s * (BC + 1.0)), (x + dehors * 0.5, s * (TY + 0.5))
            for z, r in ((S + 1.3, 0.12), (S + 12.0, 0.16), (ZH - 0.1, 0.26)):
                corniche(d, q0, q1, z, (dehors, 0), r)
            corniche(d, (x - dehors * 0.5, s * NEF), (x - dehors * 0.5, s * TY), S + 13.4, (-dehors, 0), 0.14)
            # garde-corps au bout de la galerie
            rampe_fer(d, [(x - dehors * 0.2, s * 7.9, ZG), (x - dehors * 0.2, s * 10.6, ZG)])
            g.boite(x - 0.05, s * 7.9, ZG, x + 0.05, s * 10.6, ZG + 1.0, "Uni", FER, 0.5) if False else None
        # façade du bras : porte, grande verrière, petite rose, pignon
        p0, p1 = ((TX1 + 0.5, s * TY), (TX0 - 0.5, s * TY)) if s > 0 else ((TX0 - 0.5, s * TY), (TX1 + 0.5, s * TY))
        LL = L + 1.0
        m = Mur(g, p0, p1, S, ZH, 1.2, haut=[(LL, ZH), (LL / 2, ZH + 9.2), (0.0, ZH)])
        c = m.porte(LL / 2, 2.6, S + 2.6, 0.9)
        for e in (-1, 1):
            verriere(m, d, v, LL / 2 + e * 2.7, 1.9, S + 6.3, S + 11.2, 1.0, image=1 if s > 0 else 2)
        r = m.rond(LL / 2, S + 16.2, 2.6)
        m.rond(LL / 2, ZH + 3.6, 0.9, 20)
        m.construire()
        rosace(m, d, v, LL / 2, S + 16.2, 2.6, 0.6)
        porche(m, g, d, LL / 2, 2.6, S + 2.6, 4)
        for z, rr in ((S + 5.4, 0.16), (S + 12.9, 0.16), (ZH - 0.1, 0.22)):
            corniche(d, (TX0 - 0.5, s * (TY + 0.6)), (TX1 + 0.5, s * (TY + 0.6)), z, (0, s), rr)
        for a, b in (((LL + 0.15, ZH), (LL / 2, ZH + 9.5)), ((LL / 2, ZH + 9.5), (-0.15, ZH))):
            m.moulure(d, [a, b], 0.3, 0.3)
        for x in (TX0 - 0.35, TX1 + 0.35):                  # contreforts d'angle et clochetons
            contrefort(g, d, x, s * (TY + 0.6), s, S - 0.2, [(S + 5.4, 1.5), (S + 13.0, 1.1), (ZH - 1.0, 0.8)], 1.5)
            pinacle(d, x, s * (TY + 0.35), ZH - 0.4, 1.5, 6.2)
        voute(vt, d, TX0 + 0.5, TX1 - 0.5, *sorted((s * (NEF + 0.0), s * 13.2)), ZV, 0.70, 0.80, 12)
        voute(vt, d, TX0 + 0.5, TX1 - 0.5, *sorted((s * 13.2, s * (TY - 0.6))), ZV, 0.70, 0.80, 12)
        raccord(vt, bord_voute(TX0 + 0.5, TX1 - 0.5, *sorted((s * NEF, s * 13.2)), ZV, 0.70, 0.80, "y", s * 13.2),      # deux travées inégales
                bord_voute(TX0 + 0.5, TX1 - 0.5, *sorted((s * 13.2, s * (TY - 0.6))), ZV, 0.70, 0.80, "y", s * 13.2))
        for x in (TX0 + 0.55, TX1 - 0.55):
            for y in (13.2, TY - 0.7):
                fut(d, x, s * y, S, ZV + 0.1, 0.24)
        toit_double(piece("Toits"), d, (-12.0, s * (TY + 0.2)), (-12.0, 0.0), L / 2 + 0.95, ZH + 0.1, 8.4)
        # sol percé par l'escalier de la crypte
        tr = [(ESC_X0, s * 16.0), (ESC_X1, s * 16.0), (ESC_X1, s * 19.0), (ESC_X0, s * 19.0)]
        bras = [(TX0, 0.0), (TX1, 0.0), (TX1, s * TY), (TX0, s * TY)]      # jusqu'au seuil des portes de côté
        sol.dessus(bras, S, trous=[tr])


ESC_X0, ESC_X1 = -16.6, -8.6                                # trémie des escaliers de la crypte (bras du transept)


def rosace(m, dec, ver, u, z, r, prof):
    """Rose : le vitrail (image entière) et son réseau de pierre."""
    M = m.M @ Matrix.Translation((0, prof, 0))
    ver.plaque(cercle(u, z, r - 0.02, 48), [], 0.0, M, "Rose", (1, 1, 1), 0.25, cdos=(0, 0, 0), uvw=lambda x, w: (0.5 + (x - u) / r * 0.498, 0.5 + (w - z) / r * 0.498))
    for pr in (prof - 0.12, prof + 0.12):
        m.moulure(dec, cercle(u, z, r * 0.985, 40), 0.045 * r, pr, ferme=True)
        m.moulure(dec, cercle(u, z, r * 0.375, 30), 0.022 * r, pr, ferme=True)
        for i in range(10):
            a = math.pi / 2 + math.pi / 10 + i * math.pi / 5
            m.moulure(dec, [(u + math.cos(a) * r * k, z + math.sin(a) * r * k) for k in (0.38, 0.97)], 0.018 * r, pr)
    for pr in (0.0, m.ep):
        m.moulure(dec, cercle(u, z, r + 0.05, 40), 0.16, pr, ferme=True)
        m.moulure(dec, cercle(u, z, r + 0.42, 40), 0.10, pr, ferme=True)


def porche(m, p, dec, u, l, zs, n=5, k=0.9, pignon=True, cr=OR):
    """Portail : voussures en retrait vers l'avant, colonnettes, pignon à crochets, battants ouverts."""
    z0 = m.z0
    for i in range(n):
        e, pr = 0.30 * i, -0.28 * i
        a = ogive(u - l / 2 - e - 0.12, u + l / 2 + e + 0.12, zs, zs, k)
        m.moulure(dec, a, 0.15, pr - 0.1)
        for s in (-1, 1):
            q = m.pt(u + s * (l / 2 + e + 0.12), 0, pr - 0.1)
            fut(dec, q.x, q.y, z0, zs, 0.13)
    e = 0.30 * n + 0.15
    prof = 0.28 * n + 0.1
    h = hauteur_ogive(l + 2 * e, k)
    # massif du porche : deux joues et l'arc plein devant
    M = m.M @ Matrix.Translation((0, -prof, 0))
    larg = l + 2 * e
    zf = zs + h
    ext = [(u - larg / 2 - 0.7, z0), *ogive(u - larg / 2, u + larg / 2, z0, zs, k), (u + larg / 2 + 0.7, z0),
           (u + larg / 2 + 0.7, zs + h * 0.45)] + ([(u, zf + 2.3)] if pignon else [(u + larg / 2 + 0.7, zf + 0.5), (u - larg / 2 - 0.7, zf + 0.5)]) + [(u - larg / 2 - 0.7, zs + h * 0.45)]
    p.plaque(ext, [], prof, M, "Pierre", MIEL, chant="Lisse")
    mm = lambda pts, r, pr: dec.balayage([m.pt(a, b, pr) for a, b in pts], boudin(r), "Lisse", CLAIRE, haut=m.M.to_3x3() @ Vector((0, -1, 0)))  # noqa: E731
    mm(ogive(u - larg / 2, u + larg / 2, z0, zs, k), 0.14, -prof)
    if pignon:
        mm([(u - larg / 2 - 0.95, zs + h * 0.45), (u, zf + 2.65), (u + larg / 2 + 0.95, zs + h * 0.45)], 0.2, -prof + 0.1)
        for s in (-1, 1):
            for i in range(1, 6):
                t = i / 6
                q = m.pt(u + s * (larg / 2 + 0.95) * (1 - t), zs + h * 0.45 + (zf + 2.65 - zs - h * 0.45) * t + 0.28, -prof + 0.1)
                dec.tour(q.x, q.y, q.z - 0.12, [(0.06, 0), (0.15, 0.10), (0.10, 0.22), (0, 0.34)], 6, "Lisse", CLAIRE)
            q = m.pt(u + s * (larg / 2 + 0.5), 0, -prof + 0.3)
            pinacle(dec, q.x, q.y, zs + h * 0.45, 0.7, 3.4)
        q = m.pt(u, 0, -prof + 0.1)
        dec.tour(q.x, q.y, zf + 2.7, [(0.10, 0), (0.22, 0.2), (0.12, 0.45), (0.3, 0.7), (0, 1.2)], 10, "Uni", cr, 0.35)
        dec.plaque(trefle(u, zf + 0.75, 0.42), [], 0.12, m.M @ Matrix.Translation((0, -prof - 0.12, 0)), "Uni", cr, 0.35, dos=False)
    # battants grands ouverts, rabattus dans l'épaisseur
    for s in (-1, 1):
        x = u + s * (l / 2 + 0.02)
        M2 = m.M @ Matrix(((0, s * 1.0, 0, x - s * 0.10), (1, 0, 0, m.ep + 0.02), (0, 0, 1, 0), (0, 0, 0, 1)))
        hv = zs + hauteur_ogive(l, k) * 0.45
        dec.plaque([(0, z0 + 0.02), (l / 2, z0 + 0.02), (l / 2, zs + hauteur_ogive(l, k) - 0.1), (l / 4, hv + 0.5), (0, zs)], [], 0.09, M2, "Bois", CHENE, 0.7)


# ================================================================ l'abside et le déambulatoire

def abside():
    g, d, v, vt = piece("Abside"), piece("Abside_Decor", False), piece("Vitraux"), piece("Voutes", False)
    cx, cy = APSE
    ang = [math.pi / 2 + i * math.pi / 5 for i in range(6)]
    R0, R1 = NEF, BC
    pt = lambda r, a: (cx + r * math.cos(a), cy + r * math.sin(a))  # noqa: E731
    for i in range(5):
        a, b = ang[i], ang[i + 1]
        # mur bas du déambulatoire : la porte de la crypte est dessous, dans le socle
        m = Mur(g, pt(R1 / math.cos(0), a), pt(R1, b), S, S + 11.9, EPM)
        verriere(m, d, v, m.L / 2, 2.8, S + 2.4, S + 6.0, 1.0, image=i)
        verriere(m, d, v, m.L / 2, 1.2, ZG + 0.7, ZG + 1.5, 1.0, image=i + 1, r=0.05)
        m.construire()
        n = m.n
        for z, r in ((S + 1.3, 0.12), (S + 11.9, 0.22)):
            corniche(d, m.pt(0, 0)[:2], m.pt(m.L, 0)[:2], z, n, r)
        # mur haut du choeur sur ses piliers
        h = Mur(g, pt(R0, a), pt(R0, b), S, ZH, 1.0)
        c = h.porte(h.L / 2, h.L - 1.3, S + 4.6, 1.0)
        t = h.fenetre(h.L / 2, h.L - 1.6, ZG + 0.95, ZG + 1.9, 0.9)
        verriere(h, d, v, h.L / 2, 2.0, S + 14.9, S + 17.4, 1.0, image=i + 2, prof=0.35)
        h.construire()
        for pr in (0.0, 1.0):
            h.moulure(d, c[1:-1], 0.15, pr)
            h.moulure(d, t, 0.09, pr)
        corniche(d, h.pt(0, 0)[:2], h.pt(h.L, 0)[:2], ZH - 0.1, h.n, 0.26)
        # voûtes : quartiers du déambulatoire et du rond-point
        q = [pt(R0 + 0.4, a), pt(R0 + 0.4, b), pt(R1 - 0.4, b), pt(R1 - 0.4, a)]
        secteur(vt, d, q, S + 5.2, 2.2)
        # galerie au-dessus
        g.dalle([pt(R0 + 0.3, a), pt(R1 - 0.3, a), pt(R1 - 0.3, b), pt(R0 + 0.3, b)], ZG - 0.35, ZG, "Bois", CHENE)
        # toits
        T = piece("Toits")
        e0, e1 = R0 + 0.5, R1 + 0.75
        T.faces([(*pt(e1, a), S + 11.85), (*pt(e1, b), S + 11.85), (*pt(e0, b), S + 14.5), (*pt(e0, a), S + 14.5)], [(0, 1, 2, 3)], "Ardoise", (1, 1, 1), 0.6)
        T.faces([(*pt(e1, a), S + 11.7), (*pt(e1, b), S + 11.7), (*pt(e0, b), S + 14.35), (*pt(e0, a), S + 14.35)], [(3, 2, 1, 0)], "Bois", CHENE, 0.8)
        T.faces([(*pt(R0 + 1.0, a), ZH + 0.1), (*pt(R0 + 1.0, b), ZH + 0.1), (cx, cy, ZH + 8.5)], [(0, 1, 2)], "Ardoise", (1, 1, 1), 0.6)
        T.faces([(*pt(R0 + 1.0, a), ZH - 0.1), (*pt(R0 + 1.0, b), ZH - 0.1), (cx, cy, ZH + 8.2)], [(2, 1, 0)], "Bois", CHENE, 0.8)
        # rond-point : voûte en éventail
        k = [(cx, cy, ZV + hauteur_ogive(11, 0.62)), None]
        nn = 8
        vs, fs = [], []
        for ii in range(nn + 1):
            for jj in range(nn + 1):
                r = (R0 - 0.45) * (1 - ii / nn)
                aa = a + (b - a) * jj / nn
                zz = ZV + math.sqrt(max(0.0, 1 - (1 - ii / nn) ** 2)) * hauteur_ogive(11, 0.62)
                vs.append((*pt(r, aa), zz + 0.8 * (1 - ii / nn) * math.sin(math.pi * jj / nn)))
        for ii in range(nn):
            for jj in range(nn):
                o = ii * (nn + 1) + jj
                fs.append((o, o + 1, o + nn + 2, o + nn + 1))
        vt.faces(vs, [f[::-1] for f in fs], "Lisse", (0.98, 0.92, 0.80), 0.9, lisse=True)
    for i, a in enumerate(ang):
        if 0 < i < 5:
            x, y = pt(R0, a)
            pilier(g, d, x, y, S, S + 4.6, r=0.5)
        else:
            pilier(g, d, *pt(R0, a), S, S + 4.6)
        x, y = pt(R0 - 0.55, a)
        fut(d, x, y, S + 4.6, ZV + 0.1, 0.2)
        d.balayage([(*pt((R0 - 0.45) * (1 - q / 12), a), ZV - 0.1 + math.sqrt(1 - (1 - q / 12) ** 2) * hauteur_ogive(11, 0.62)) for q in range(12)],
                   boudin(0.15), "Lisse", CLAIRE)
        # contreforts rayonnants, arcs-boutants
        if 0 < i < 5:
            ux, uy = math.cos(a), math.sin(a)
            M = Matrix(((ux, -uy, 0, cx), (uy, ux, 0, cy), (0, 0, 1, 0), (0, 0, 0, 1)))
            for z0, z1, r in ((S - 0.2, S + 3.6, 2.2), (S + 3.6, S + 9.0, 1.7), (S + 9.0, S + 14.6, 1.2)):
                g.boite(R1 + 0.2, -0.5, z0, R1 + 0.5 + r, 0.5, z1, "Pierre", MIEL, 0.9, M=M)
            q = M @ Vector((R1 + 1.1, 0, 0))
            pinacle(d, q.x, q.y, S + 14.6, 1.05, 4.4)
            arc, dos, nn = [], [], 10
            for j in range(nn + 1):
                t = j / nn
                r = R1 + 0.6 + (R0 + 0.4 - R1 - 0.6) * t
                arc.append((r, S + 13.2 + 3.6 * math.sin(t * math.pi / 2)))
                dos.append((r, S + 14.3 + 3.9 * t))
            g.plaque(arc + dos[::-1], [], 0.6, M @ Matrix.Translation((0, -0.3, 0)), "Lisse", CLAIRE)
            d.balayage([M @ Vector((r, 0, z + 0.05)) for r, z in dos], rect(0.8, 0.16), "Lisse", CLAIRE, lisse=False)
    q = [pt(R1 - 0.4, a) for a in ang]
    piece("Sols").dessus(q, S)
    d.tour(cx, cy, ZH + 8.4, [(0.3, 0), (0.3, 0.3), (0.12, 0.8), (0.32, 1.2), (0.05, 1.6), (0.05, 2.6), (0, 2.8)], 10, "Uni", OR, 0.35)


def secteur(vt, dec, q, z, h):
    """Voûte d'un quartier (quadrilatère du plan) : dôme doux et deux nervures."""
    n = 8
    f = lambda s, t: tuple((1 - s) * ((1 - t) * q[0][i] + t * q[1][i]) + s * ((1 - t) * q[3][i] + t * q[2][i]) for i in range(2))  # noqa: E731
    zz = lambda s, t: z + h * max(math.sqrt(max(0, 1 - (2 * s - 1) ** 2)), math.sqrt(max(0, 1 - (2 * t - 1) ** 2)))  # noqa: E731
    vs = [(*f(i / n, j / n), zz(i / n, j / n)) for i in range(n + 1) for j in range(n + 1)]
    fs = []
    for i in range(n):
        for j in range(n):
            o = i * (n + 1) + j
            fs.append((o, o + 1, o + n + 2, o + n + 1))
    a, b, c = Vector(vs[0]), Vector(vs[1]), Vector(vs[n + 2])
    if (b - a).to_2d().cross((c - a).to_2d()) > 0:
        fs = [x[::-1] for x in fs]
    vt.faces(vs, fs, "Lisse", (0.98, 0.92, 0.80), 0.9, lisse=True)
    for g in (lambda t: (t, t), lambda t: (t, 1 - t)):
        dec.balayage([(*f(*g(i / 16)), zz(*g(i / 16)) - 0.08) for i in range(17)], boudin(0.12), "Lisse", CLAIRE)


# ================================================================ la façade et les clochers

def facade():
    g, d, v, vt = piece("Facade"), piece("Facade_Decor", False), piece("Vitraux"), piece("Voutes", False)
    L = 2 * TOUR_Y0
    m = Mur(g, (FACADE - 0.6, TOUR_Y0), (FACADE - 0.6, -TOUR_Y0), S, ZH + 0.4, 1.2, haut=[(L, ZH + 0.4), (L / 2, ZH + 10.6), (0.0, ZH + 0.4)])
    # Mur : la face avant est à gauche de p0 -> p1 ; de +y vers -y, la gauche est +x : dehors
    m.porte(L / 2, 3.6, S + 3.6, 0.9)
    m.rond(L / 2, S + 14.6, 4.1, 56)
    m.rond(L / 2, ZH + 4.6, 1.3, 24)
    m.construire()
    rosace(m, d, v, L / 2, S + 14.6, 4.1, 0.6)
    porche(m, g, d, L / 2, 3.6, S + 3.6, 6)
    m.moulure(d, trefle(L / 2, ZH + 4.6, 1.15), 0.1, 0.5, ferme=True)
    for a, b in (((L + 0.1, ZH + 0.5), (L / 2, ZH + 10.9)), ((L / 2, ZH + 10.9), (-0.1, ZH + 0.5))):
        m.moulure(d, [a, b], 0.34, 0.35)
    for s in (-1, 1):
        for i in range(1, 7):
            q = m.pt(L / 2 + s * L / 2 * (1 - i / 7), ZH + 0.5 + 10.4 * i / 7 + 0.45, 0.35)
            d.tour(q.x, q.y, q.z - 0.2, [(0.1, 0), (0.24, 0.15), (0.14, 0.35), (0, 0.55)], 6, "Lisse", CLAIRE)
    q = m.pt(L / 2, 0, 0.35)
    d.tour(q.x, q.y, ZH + 11.0, [(0.2, 0), (0.35, 0.3), (0.2, 0.7), (0.5, 1.1), (0.1, 1.6), (0, 2.2)], 10, "Uni", OR, 0.35)
    for z, r in ((S + 9.6, 0.2), (S + 19.6, 0.22)):
        corniche(d, (FACADE, -TOUR_Y0), (FACADE, TOUR_Y0), z, (1, 0), r)
        modillons(d, (FACADE, -TOUR_Y0), (FACADE, TOUR_Y0), z - r, (1, 0))
    for e in (-1, 1):
        for a, l in ((5.35, 1.3),):
            aveugle(m, d, L / 2 + e * a, l, S + 10.1, S + 16.8)
        aveugle(m, d, L / 2 + e * 2.6, 1.3, ZH + 0.6, ZH + 3.4)
    # tribune de l'orgue au-dessus du narthex
    vt_y = TOUR_Y0 - 0.4
    voute(vt, d, TOUR_X0, FACADE - 1.2, -vt_y, vt_y, S + 5.6, 0.7, 0.55, 12, zmax=S + 8.95)
    g.dalle([(TOUR_X0 - 0.4, -TOUR_Y0), (FACADE - 1.0, -TOUR_Y0), (FACADE - 1.0, TOUR_Y0), (TOUR_X0 - 0.4, TOUR_Y0)], ZG - 0.4, ZG, "Bois", CHENE)
    balustrade(g, d, (TOUR_X0 - 0.15, -NEF + 0.75), (TOUR_X0 - 0.15, NEF - 0.75), ZG, 1.05)
    # mur entre narthex et nef : grande arcade basse, arc de la tribune au-dessus (ouvert)
    w = Mur(g, (TOUR_X0, TOUR_Y0), (TOUR_X0, -TOUR_Y0), S, ZH, 1.0)
    c = w.porte(TOUR_Y0, 8.4, S + 4.4, 0.62)
    t = w.fenetre(TOUR_Y0, 10.6, ZG + 0.02, ZV + 0.4, 0.70)
    w.construire()
    for pr in (0.0, 1.0):
        w.moulure(d, c[1:-1], 0.18, pr)
        w.moulure(d, t[1:-1], 0.2, pr)
    voute(vt, d, TOUR_X0 + 0.5, FACADE - 1.2, -vt_y, vt_y, ZV, 0.75, 0.60, 12)
    orgue(g, d)


def modillons(dec, a, b, z, n, pas=0.62):
    """Petits corbeaux serrés sous une corniche."""
    L = math.dist(a, b)
    ux, uy = (b[0] - a[0]) / L, (b[1] - a[1]) / L
    k = max(1, int(L / pas))
    for i in range(k):
        x, y = a[0] + ux * L * (i + 0.5) / k, a[1] + uy * L * (i + 0.5) / k
        M = Matrix(((ux, n[0], 0, x), (uy, n[1], 0, y), (0, 0, 1, z), (0, 0, 0, 1)))
        M = M if M.to_3x3().determinant() > 0 else M @ Matrix.Scale(-1, 4, (1, 0, 0))
        dec.boite(-0.12, -0.05, -0.34, 0.12, 0.26, 0.0, "Lisse", CLAIRE, M=M)
        dec.boite(-0.12, -0.05, -0.52, 0.12, 0.13, -0.34, "Lisse", CLAIRE, M=M)


def aveugle(m, dec, u, l, zb, zs):
    """Lancette aveugle : colonnettes et arc sur le mur."""
    m.moulure(dec, ogive(u - l / 2, u + l / 2, zs, zs, 1.0, 7), 0.10, -0.04)
    for e in (-1, 1):
        q = m.pt(u + e * l / 2, 0, -0.06)
        fut(dec, q.x, q.y, zb, zs, 0.085)


def tour(s, zt):
    """Un clocher : porche de côté, escalier autour du vide, étage de la tribune, chemin de ronde, chambre des cloches, flèche d'ardoise."""
    nom = "Clocher_Nord" if s > 0 else "Clocher_Sud"
    g, d, v = piece(nom), piece(nom + "_Decor", False), piece("Vitraux")
    xa, xb, ya, yb, e = TOUR_X0, FACADE, TOUR_Y0, TOUR_Y1, 1.3
    xm, ym = (xa + xb) / 2, (ya + yb) / 2
    zb = S + 28.5                                           # sol des cloches
    I0, I1, J0, J1 = xa + e, xb - e, ya + e, yb - e          # le vide intérieur : 7,4 × 7,4 m
    # les quatre murs ; repère des percements : distance le long du mur depuis p0
    ax = Mur(g, (xb - e / 2, s * yb), (xb - e / 2, s * ya), S, zt, e) if s > 0 else Mur(g, (xb - e / 2, s * ya), (xb - e / 2, s * yb), S, zt, e)
    ar = Mur(g, (xa + e / 2, s * ya), (xa + e / 2, s * yb), S, zt, e) if s > 0 else Mur(g, (xa + e / 2, s * yb), (xa + e / 2, s * ya), S, zt, e)
    ex = Mur(g, (xa + e, s * (yb - e / 2)), (xb - e, s * (yb - e / 2)), S, zt, e)
    it = Mur(g, (xa + e, s * (ya + e / 2)), (xb - e, s * (ya + e / 2)), S, zt, e)
    if s > 0:                                               # la face avant regarde dehors : à gauche de p0 -> p1
        ex = Mur(g, (xb - e, s * (yb - e / 2)), (xa + e, s * (yb - e / 2)), S, zt, e)
    else:
        it = Mur(g, (xb - e, s * (ya + e / 2)), (xa + e, s * (ya + e / 2)), S, zt, e)
    UX = lambda y: abs(s * y - ax.p0[1])  # noqa: E731
    UR = lambda y: abs(s * y - ar.p0[1])  # noqa: E731
    UE = lambda x: abs(x - ex.p0[0])  # noqa: E731
    UI = lambda x: abs(x - it.p0[0])  # noqa: E731
    # rez-de-chaussée
    ax.porte(UX(ym), 2.4, S + 2.8, 0.9)
    ci = it.porte(UI(xm), 2.0, S + 2.1, 0.8)
    cr = ar.porte(UR(9.9), 2.0, S + 2.1, 0.8)
    # tribune et galeries
    i2 = it.porte(UI(I1 - 0.95), 1.8, ZG + 2.0, 0.8, seuil=ZG)
    i3 = it.porte(UI(24.75), 1.7, ZG + 2.0, 0.8, seuil=ZG)      # de la tribune au plancher qui mène à la galerie
    r2 = ar.porte(UR(10.4), 1.8, ZG + 2.0, 0.8, seuil=ZG)
    # chemin de ronde
    r3 = ar.porte(UR(J0 + 0.95), 1.7, ZCR + 2.0, 0.8, seuil=ZCR)
    for m, U, c in ((ax, UX, ym), (ex, UE, xm)):
        for z0, z1 in ((S + 11.0, S + 15.6),):
            for q in (-1, 1):
                verriere(m, d, v, U(c + q * 1.6), 1.5, z0, z1, 1.0, image=1 + q, lancettes=1)
        verriere(m, d, v, U(c), 1.2, S + 21.4, S + 24.6, 1.0, image=2, lancettes=1)
        for q in (-1, 1):
            aveugle(m, d, U(c + q * 1.75), 1.35, S + 20.1, S + 25.6)
            aveugle(m, d, U(c + q * 3.25), 0.95, S + 20.1, S + 25.6)
            aveugle(m, d, U(c + q * 3.35), 0.9, S + 10.1, S + 16.4)
        aveugle(m, d, U(c), 1.0, S + 10.1, S + 16.8)
    # chambre des cloches : deux baies par face, abat-sons
    for m, U, c in ((ax, UX, ym), (ar, UR, ym), (ex, UE, xm), (it, UI, xm)):
        for q in (-1, 1):
            u = U(c + q * 1.75)
            b = m.fenetre(u, 2.1, zb + 1.0, zt - 4.6, 1.0)
            for pr in (0.0, e):
                m.moulure(d, b, 0.13, pr)
            m.moulure(d, ogive(u - 1.4, u + 1.4, zt - 4.9, zt - 4.6, 0.9), 0.1, 0.0)
            for zz in (zb + 1.9,):
                m.moulure(d, [(u - 1.05, zz), (u + 1.05, zz)], 0.07, e / 2)
            m.moulure(d, [(u, zb + 1.0), (u, zt - 3.2)], 0.09, e / 2)
    for m in (ax, ar, ex, it):
        m.construire()
    for m, c in ((it, ci), (ar, cr), (it, i2), (it, i3), (ar, r2), (ar, r3)):
        for pr in (0.0, e):
            m.moulure(d, c, 0.10, pr)
    porche(ax, g, d, UX(ym), 2.4, S + 2.8, 5)
    # bandeaux, contreforts d'angle, couronnement
    for z, r in ((S + 1.3, 0.13), (S + 9.6, 0.2), (S + 19.6, 0.22), (zb - 0.2, 0.24), (zt - 0.3, 0.34)):
        ring = [(xb, s * ya if z < ZH else s * ya), (xb, s * yb), (xa, s * yb), (xa, s * ya)]
        corniche(d, ring[0], ring[1], z, (1, 0), r)
        corniche(d, ring[1], ring[2], z, (0, s), r)
        if z > S + 9:
            modillons(d, ring[0], ring[1], z - r, (1, 0))
            modillons(d, ring[1], ring[2], z - r, (0, s))
        if z > ZH - 2:
            corniche(d, ring[2], ring[3], z, (-1, 0), r)
            corniche(d, ring[3], ring[0], z, (0, -s), r)
    for x, y, dx, dy in ((xb, ya + 0.6, 1, 0), (xb, yb - 0.6, 1, 0), (xb - 0.6, yb, 0, 1), (xa + 0.6, yb, 0, 1)):
        for z0, z1, r in ((S - 0.2, S + 9.6, 1.25), (S + 9.6, S + 19.6, 0.95), (S + 19.6, zb, 0.7), (zb, zt - 3.0, 0.45)):
            if dx:
                g.boite(x - 0.1, s * (y - 0.6), z0, x + r, s * (y + 0.6), z1, "Pierre", MIEL, 0.9)
                d.boite(x - 0.1, s * (y - 0.68), z1 - 0.1, x + r + 0.1, s * (y + 0.68), z1 + 0.12, "Lisse", CLAIRE)
            else:
                g.boite(x - 0.6, s * (y - 0.1), z0, x + 0.6, s * (y + r), z1, "Pierre", MIEL, 0.9)
                d.boite(x - 0.68, s * (y - 0.1), z1 - 0.1, x + 0.68, s * (y + r + 0.1), z1 + 0.12, "Lisse", CLAIRE)
    for x in (xa + 0.3, xb - 0.3):
        for y in (ya + 0.3, yb - 0.3):
            pinacle(d, x, s * y, zt, 1.5, 6.4)
    for a, b in (((xa + 1.3, ya + 0.1), (xb - 1.3, ya + 0.1)), ((xa + 1.3, yb - 0.1), (xb - 1.3, yb - 0.1)), ((xa + 0.1, ya + 1.3), (xa + 0.1, yb - 1.3)), ((xb - 0.1, ya + 1.3), (xb - 0.1, yb - 1.3))):
        balustrade(d, d, (a[0], s * a[1]), (b[0], s * b[1]), zt, 1.0, bouts=False)
    T = piece("Toits")
    h, r = 12.5, (xb - xa) / 2 - 0.75
    base = [(xm - r, ym - r), (xm + r, ym - r), (xm + r, ym + r), (xm - r, ym + r)]
    for i in range(4):
        a, b = base[i], base[(i + 1) % 4]
        q = [(a[0], s * a[1], zt + 0.1), (b[0], s * b[1], zt + 0.1), (xm, s * ym, zt + h)]
        T.faces(q, [(0, 1, 2) if s > 0 else (2, 1, 0)], "Ardoise", (1, 1, 1), 0.6)
        d.balayage([(a[0], s * a[1], zt + 0.15), (xm, s * ym, zt + h)], boudin(0.13), "Uni", (0.42, 0.46, 0.50), 0.5)
        # lucarne
        mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
        ux, uy = (mx - xm) / r, (my - ym) / r
        cxx, cyy = xm + ux * r * 0.80, ym + uy * r * 0.80
        M = Matrix(((-uy, ux, 0, cxx), (ux * s, uy * s, 0, cyy * s), (0, 0, 1, zt + 1.6), (0, 0, 0, 1)))
        d.plaque([(-0.7, 0), (-0.7, 1.6), (0, 2.9), (0.7, 1.6), (0.7, 0)], [ogive(-0.38, 0.38, 0.25, 1.1, 1.0, 5)], -2.0, M, "Lisse", CLAIRE)
    d.tour(xm, s * ym, zt + h - 0.3, [(0.35, 0), (0.35, 0.3), (0.14, 0.8), (0.42, 1.3), (0.06, 1.8), (0.06, 3.6), (0, 3.8)], 10, "Uni", OR, 0.35)
    g.dessus([(xa + e, s * (ya + e)), (xb - e, s * (ya + e)), (xb - e, s * (yb - e)), (xa + e, s * (yb - e))], zt - 0.4, "Bois", CHENE, vers=-1)
    # sols
    piece("Sols").dessus([(xa, s * ya), (xb - 0.6, s * ya), (xb - 0.6, s * yb), (xa, s * yb)], S)
    lw, n = 1.6, 18
    run = (I1 - I0) - 2 * lw
    hv = 9.5 / 3
    coin = {"a": (I1 - lw / 2, J1 - lw / 2), "b": (I0 + lw / 2, J1 - lw / 2), "c": (I0 + lw / 2, J0 + lw / 2), "d": (I1 - lw / 2, J0 + lw / 2)}
    ordre = ["a", "b", "c", "d"]
    z, k, paliers = S, 0, []
    while z < zb - 0.1:
        p0, p1 = coin[ordre[k % 4]], coin[ordre[(k + 1) % 4]]
        q = math.dist(p0, p1)
        ux, uy = (p1[0] - p0[0]) / q, (p1[1] - p0[1]) / q
        x, y = p0[0] + ux * lw / 2, p0[1] + uy * lw / 2
        volee(g, x, s * y, z, (ux, s * uy), run, lw, hv, n, plein=0.3)
        z += hv
        k += 1
        paliers.append((round(z, 3), ordre[k % 4]))
        if abs(z - ZG) > 0.05 and z < zb - 0.1:
            g.boite(p1[0] - lw / 2, s * (p1[1] - lw / 2), z - 0.3, p1[0] + lw / 2, s * (p1[1] + lw / 2), z, "Lisse", OMBREE)
        # garde-corps côté vide
        nx, ny = xm - (p0[0] + p1[0]) / 2, ym - (p0[1] + p1[1]) / 2
        nn = math.hypot(nx, ny)
        ox, oy = nx / nn * (lw / 2 - 0.08), ny / nn * (lw / 2 - 0.08)
        a = (x + ox, s * (y + oy), z - hv + 0.1)
        b = (x + ux * run + ox, s * (y + uy * run + oy), z)
        rampe_fer(d, [a, b])
        g.faces([a, b, (b[0], b[1], b[2] + 1.0), (a[0], a[1], a[2] + 1.0)], [(0, 1, 2, 3), (3, 2, 1, 0)], "Uni", FER) if False else None
    # plancher de la tribune : centre et côté du mur de la nef, l'arrivée au coin d ; trous : volées a->b et c->d
    c0, c1, d0, d1 = I0 + lw, I1 - lw, J0 + lw, J1 - lw
    PAS = 25.85                                             # passerelle au-dessus du bas de la troisième volée : 2 m dessous
    for z0, poly in ((ZG, [[(I0, d0), (c1, d0), (c1, J1 - lw), (I0, J1 - lw)], [(I0, J0), (PAS, J0), (PAS, d0), (I0, d0)], [(c1, J0), (I1, J0), (I1, d0), (c1, d0)]]),
                     (zb, [[(I0, J0), (I1, J0), (I1, d1), (I0, d1)], [(I0, d1), (c0, d1), (c0, J1), (I0, J1)]])):
        for q in poly:
            g.dalle([(x, s * y) for x, y in q], z0 - 0.3, z0, "Bois", CHENE)
    for pts in ([(c0, J1 - lw), (c1, J1 - lw)], [(PAS, d0), (c1, d0)], [(PAS, J0), (PAS, d0)]):
        rampe_fer(d, [(x, s * y, ZG) for x, y in pts])
        mur_invisible(pts[0], pts[1], ZG, s)
    rampe_fer(d, [(c0, s * d1, zb), (I1, s * d1, zb)])
    mur_invisible((c0, d1), (I1, d1), zb, s)
    # cloches et beffroi
    for q, (dx, r) in enumerate(((-1.5, 1.05), (1.4, 1.35))):
        x, y, z = xm + dx, s * (ym - 1.2), zb + 3.0
        d.tour(x, y, z, [(r, 0), (r * 0.97, 0.10), (r * 0.80, 0.35), (r * 0.62, r * 0.9), (r * 0.55, r * 1.35), (r * 0.35, r * 1.6), (0, r * 1.65)], 24, "Uni", BRONZE, 0.35)
        d.tour(x, y, z + 0.02, [(r * 0.55, r * 1.2), (r * 0.72, r * 0.5), (r * 0.94, 0.0)][::-1], 24, "Uni", (0.25, 0.18, 0.1), 0.6)
        d.tour(x, y, z - 0.35, [(0, 0), (0.16, 0.12), (0.05, 0.35), (0.05, 1.4)], 8, "Uni", FER, 0.5)
        d.balayage([(x, s * (ya + e), z + r * 1.65 + 0.2), (x, s * (yb - e), z + r * 1.65 + 0.2)], rect(0.35, 0.4), "Bois", CHENE, 0.8, lisse=False)
    REPERES[nom] = dict(paliers=paliers, cloches=zb)


REPERES, BLOQUE = {}, []


def mur_invisible(a, b, z, s=1, h=1.05):
    """Garde-corps de fer : une plaque de collision mince dans la pièce Barrieres (jamais dessinée)."""
    p = piece("Barrieres")
    L = math.dist(a, b)
    ux, uy = (b[0] - a[0]) / L, s * (b[1] - a[1]) / L
    M = Matrix(((ux, -uy, 0, a[0]), (uy, ux, 0, s * a[1]), (0, 0, 1, z), (0, 0, 0, 1)))
    p.boite(0, -0.04, 0, L, 0.04, h, "Uni", FER, M=M)


def fleche():
    """Flèche de la croisée : lanterne à huit colonnes, aiguille de plomb."""
    d = piece("Toits_Decor", False)
    x, z = -12.0, ZH + 7.2
    G = (0.36, 0.40, 0.45)
    d.tour(x, 0, z - 2.0, [(2.4, 0), (2.4, 2.6), (2.0, 3.1), (2.0, 3.4)], 8, "Uni", G, 0.5, lisse=False)
    for i in range(8):
        a = i * math.pi / 4 + math.pi / 8
        d.tour(x + math.cos(a) * 1.65, math.sin(a) * 1.65, z + 1.3, [(0.16, 0), (0.12, 0.2), (0.12, 3.0), (0.2, 3.3)], 6, "Uni", G, 0.5, lisse=False)
        b = (x + math.cos(a) * 1.95, math.sin(a) * 1.95)
        d.tour(b[0], b[1], z + 4.9, [(0.24, 0), (0.24, 0.6), (0.32, 0.7), (0.0, 2.6)], 4, "Uni", G, 0.5, lisse=False)
        for k in range(1, 9):
            r = 1.5 * (1 - k / 9.5)
            d.tour(x + math.cos(a) * r, math.sin(a) * r, z + 5.5 + 15.5 * k / 9.5, [(0, -0.1), (0.11, 0.05), (0, 0.2)], 5, "Uni", G, 0.5, lisse=False)
    d.tour(x, 0, z + 4.6, [(2.15, 0), (2.15, 0.35), (1.6, 0.8), (0.06, 16.5)], 8, "Uni", G, 0.5, lisse=False)
    d.tour(x, 0, z + 21.0, [(0.08, 0), (0.35, 0.35), (0.08, 0.7), (0.05, 2.0), (0, 2.2)], 10, "Uni", OR, 0.35)


# ================================================================ meubles

def orgue(g, d):
    x, z = FACADE - 1.4, ZG
    for s in (-1, 1):
        y = s * 2.95                                       # les portes de la tribune, contre les clochers, restent libres
        g.boite(x - 1.7, y - 1.5, z, x, y + 1.5, z + 2.2, "Bois", CHENE, 0.55)
        d.boite(x - 1.85, y - 1.65, z + 2.2, x, y + 1.65, z + 2.45, "Bois", (0.47, 0.33, 0.21), 0.5)
        for i in range(11):
            u = (i - 5) / 5
            h = 2.6 + 2.4 * (abs(u) ** 1.5 if s else 0)
            d.tour(x - 1.35, y + u * 1.3, z + 2.45, [(0.03, 0), (0.115, 0.35), (0.115, h), (0.09, h + 0.02)], 10, "Uni", (0.85, 0.83, 0.78), 0.25)
        for u in (-1.6, 1.6):
            d.tour(x - 1.3, y + u, z + 2.45, [(0.22, 0), (0.16, 0.2), (0.16, 5.0), (0.3, 5.3), (0.0, 6.0)], 8, "Bois", (0.47, 0.33, 0.21), 0.5)
    g.boite(x - 4.2, -0.95, z, x - 3.3, 0.95, z + 1.25, "Bois", CHENE, 0.55)      # console
    d.boite(x - 4.55, -0.75, z + 0.72, x - 4.2, 0.75, z + 0.78, "Uni", (0.93, 0.92, 0.88), 0.3)
    g.boite(x - 5.3, -0.6, z, x - 4.9, 0.6, z + 0.55, "Bois", CHENE, 0.55)


def banc(g, x, y0, y1, z):
    """Banc d'église tourné vers le choeur (-x)."""
    g.boite(x - 0.22, y0, z + 0.42, x + 0.22, y1, z + 0.47, "Bois", CHENE, 0.5)
    g.boite(x + 0.18, y0, z + 0.47, x + 0.23, y1, z + 0.98, "Bois", CHENE, 0.5)
    g.boite(x + 0.23, y0, z + 0.60, x + 0.40, y1, z + 0.63, "Bois", CHENE, 0.5)
    for y in (y0, y1 - 0.07):
        g.boite(x - 0.28, y, z, x + 0.30, y + 0.07, z + 0.72, "Bois", CHENE, 0.5)
        g.boite(x + 0.10, y, z + 0.72, x + 0.30, y + 0.07, z + 1.08, "Bois", CHENE, 0.5)


def cierge(d, x, y, z, h=1.5, r=0.05):
    d.tour(x, y, z, [(0.20, 0), (0.20, 0.05), (0.05, 0.14), (0.05, h * 0.45), (0.09, h * 0.5), (0.05, h * 0.55), (0.05, h - 0.1), (0.13, h)], 10, "Uni", OR, 0.35)
    d.tour(x, y, z + h, [(r, 0), (r, 0.45), (0.0, 0.46)], 8, "Uni", CIRE, 0.6)
    d.tour(x, y, z + h + 0.46, [(0, 0), (0.035, 0.06), (0.0, 0.18)], 6, "Lueur", FEU, 0.5)


def lustre(d, x, y, z, zc, r=1.5, n=12):
    """Couronne de lumière suspendue."""
    d.balayage([(x + r * math.cos(2 * math.pi * i / 24), y + r * math.sin(2 * math.pi * i / 24), z) for i in range(24)], rect(0.06, 0.22), "Uni", OR, 0.35, ferme=True, lisse=False)
    d.balayage([(x + r * 0.5 * math.cos(2 * math.pi * i / 16), y + r * 0.5 * math.sin(2 * math.pi * i / 16), z + 0.8) for i in range(16)], rect(0.05, 0.16), "Uni", OR, 0.35, ferme=True, lisse=False)
    for i in range(n):
        a = 2 * math.pi * i / n
        for rr, zz in ((r, z + 0.1),) + (((r * 0.5, z + 0.88),) if i % 2 == 0 else ()):
            px, py = x + rr * math.cos(a), y + rr * math.sin(a)
            d.tour(px, py, zz, [(0.10, 0), (0.03, 0.05), (0.035, 0.08), (0.035, 0.32)], 6, "Uni", CIRE, 0.6)
            d.tour(px, py, zz + 0.32, [(0, 0), (0.04, 0.06), (0.0, 0.18)], 6, "Lueur", FEU, 0.5)
    for i in range(4):
        a = math.pi / 4 + i * math.pi / 2
        d.balayage([(x + r * math.cos(a), y + r * math.sin(a), z + 0.1), (x + r * 0.5 * math.cos(a), y + r * 0.5 * math.sin(a), z + 0.85), (x, y, z + 2.6)], boudin(0.02, 5), "Uni", FER, 0.5)
    d.balayage([(x, y, z + 2.5), (x, y, zc)], boudin(0.03, 5), "Uni", FER, 0.5, haut=(1, 0, 0))


def tenture(d, x, y, z, larg, h, n, q):
    """Tenture (moitié q de l'image) accrochée, face tournée vers n (dx, dy)."""
    ux, uy = -n[1], n[0]
    M = Matrix(((ux, -n[0], 0, x - ux * larg / 2), (uy, -n[1], 0, y - uy * larg / 2), (0, 0, 1, z), (0, 0, 0, 1)))
    k = 12
    for i in range(k):
        a, b = larg * i / k, larg * (i + 1) / k
        pa, pb = 0.05 * math.sin(i * 1.9), 0.05 * math.sin((i + 1) * 1.9)
        t = [(M @ Vector((a, pa, 0))), (M @ Vector((b, pb, 0))), (M @ Vector((b, pb, h))), (M @ Vector((a, pa, h)))]
        uv = [((q + 0.01 + 0.98 * u / larg) / 2, w / h) for u, w in ((a, 0), (b, 0), (b, h), (a, h))]
        nrm = (t[1] - t[0]).cross(t[2] - t[0])
        f = (0, 1, 2, 3) if nrm.dot(Vector((*n, 0))) > 0 else (3, 2, 1, 0)
        d.faces(t, [f, f[::-1]], "Tenture", (1, 1, 1), 0.9, uv=[[uv[j] for j in f], [uv[j] for j in f[::-1]]], lisse=False)
    d.balayage([M @ Vector((-0.15, 0, h + 0.02)), M @ Vector((larg + 0.15, 0, h + 0.02))], boudin(0.045, 8), "Uni", OR, 0.35)


def confessionnal(g, d, x, y, s):
    """Trois loges contre le mur du bas-côté : on se cache dedans."""
    y0, y1 = sorted((s * y, s * (y - 1.3)))
    for u in (-1.5, -0.5, 0.5, 1.5):
        g.boite(x + u - 0.05, y0, S, x + u + 0.05, y1, S + 2.5, "Bois", CHENE, 0.5)
    g.boite(x - 1.7, y0 - 0.1, S + 2.5, x + 1.7, y1 + 0.1, S + 2.75, "Bois", (0.47, 0.33, 0.21), 0.5)
    g.boite(x - 0.5, s * (y - 1.3) - 0.03, S, x + 0.5, s * (y - 1.3) + 0.03, S + 1.0, "Bois", CHENE, 0.5)
    for u in (-1.0, 1.0):                                   # rideaux
        d.boite(x + u - 0.42, s * (y - 1.28) - 0.02, S + 0.35, x + u - 0.05, s * (y - 1.28) + 0.02, S + 2.45, "Uni", ROUGE, 0.95)
    d.tour(x, s * (y - 0.7), S + 2.75, [(0.5, 0), (0.12, 0.4), (0.18, 0.6), (0, 0.9)], 8, "Bois", (0.47, 0.33, 0.21), 0.5)


def meubles():
    g, d = piece("Mobilier"), piece("Mobilier_Decor", False)
    for i in range(12):
        x = 19.6 - i * 1.75
        for y0, y1 in ((1.15, 4.75), (-4.75, -1.15)):
            banc(g, x, y0, y1, S)
    d.boite(-5.0, -0.95, S + 0.005, 21.0, 0.95, S + 0.02, "Uni", ROUGE, 0.95)          # tapis de l'allée
    for y in (-0.95, 0.87):
        d.boite(-5.0, y, S + 0.006, 21.0, y + 0.08, S + 0.024, "Uni", OR, 0.7)
    r = 4.9                                                                            # médaillon de la croisée
    piece("Sols").dessus(cercle(-12.0, 0.0, r, 64), S + 0.012, "Medaillon", (1, 1, 1), 0.35, uvw=lambda x, y: (0.5 + (x + 12) / r * 0.497, 0.5 + y / r * 0.497))
    # choeur surélevé, autel, sièges, chandeliers
    for i, (a, b) in enumerate(((-20.0, 4.6), (-20.8, 4.3), (-21.6, 4.0))):
        g.boite(-31.5, -b, S + i * 0.17, a, b, S + (i + 1) * 0.17, "Lisse", (0.98, 0.93, 0.85), 0.5)
    za = S + 0.51
    g.boite(-28.4, -1.7, za, -27.2, 1.7, za + 0.98, "Lisse", (0.98, 0.95, 0.90), 0.45)
    g.boite(-28.6, -1.95, za + 0.98, -27.0, 1.95, za + 1.12, "Lisse", (0.98, 0.95, 0.90), 0.45)
    d.boite(-27.18, -0.7, za + 0.15, -27.14, 0.7, za + 0.85, "Uni", OR, 0.35)
    d.boite(-28.62, -0.6, za + 1.125, -26.98, 0.6, za + 1.135, "Uni", ROUGE, 0.95)
    for y in (-2.9, 2.9):
        for x in (-26.8, -29.0):
            cierge(d, x, y, za, 1.7, 0.06)
    for y in (-1.6, -1.2, 1.2, 1.6):
        cierge(d, -28.3, y, za + 1.12, 0.35, 0.035)
    # retable d'or derrière l'autel
    M = Matrix(((0, 1, 0, -30.6), (1, 0, 0, 0), (0, 0, 1, za), (0, 0, 0, 1)))
    d.plaque([(-2.2, 0), (-2.2, 3.0), (-1.1, 3.4), (0, 5.0), (1.1, 3.4), (2.2, 3.0), (2.2, 0)], [ogive(-1.95, -1.0, 0.9, 2.2), ogive(-0.75, 0.75, 0.9, 2.9), ogive(1.0, 1.95, 0.9, 2.2)], 0.3, M, "Uni", OR, 0.35)
    d.plaque([(-2.1, 0.3), (-2.1, 2.9), (0, 4.4), (2.1, 2.9), (2.1, 0.3)], [], 0.05, Matrix.Translation((-0.1, 0, 0)) @ M, "Uni", BLEU, 0.7)
    for (a, b, zz), j in (((-1.95, -1.0, 3.05), 0), ((-0.75, 0.75, 4.2), 2), ((1.0, 1.95, 3.05), 3)):
        d.plaque([(a, 0.9), (b, 0.9), (b, zz), (a, zz)], [], 0.0, Matrix.Translation((0.06, 0, 0)) @ M, "Vitrail", (0, 0, 0), 0.4, cdos=(0, 0, 0),
                 uvw=lambda u, w, a=a, b=b, zz=zz, j=j: ((j + 0.98 - 0.96 * (u - a) / (b - a)) / 4, (w - 0.9) / (zz - 0.9)))
    for u in (-2.05, -0.87, 0.87, 2.05):
        q = M @ Vector((u, 0, 0))
        d.tour(q.x + 0.05, q.y, za + 0.8, [(0.12, 0), (0.07, 0.15), (0.07, 2.2), (0.13, 2.35), (0, 2.8)], 10, "Uni", OR, 0.3)
    g.boite(-30.95, -2.3, za, -30.3, 2.3, za + 0.8, "Lisse", CLAIRE)
    for s in (-1, 1):                                       # stalles
        for i in range(6):
            x = -19.4 - i * 0.95
            g.boite(x - 0.42, s * 3.4, za - 0.2, x + 0.42, s * 3.95, za + 0.45, "Bois", CHENE, 0.5) if i > 1 else None
        g.boite(-25.0, s * 3.95, S + 0.3, -20.9, s * 4.08, za + 2.3, "Bois", CHENE, 0.5)
        d.boite(-25.1, s * 3.3, za + 2.3, -20.8, s * 4.15, za + 2.45, "Bois", (0.47, 0.33, 0.21), 0.5)
    # chaire
    x, y = 1.0, -4.55
    g.tour(x, y, S, [(0.35, 0), (0.25, 0.3), (0.25, 1.6), (0.95, 2.1), (1.0, 2.2), (1.0, 3.1), (1.08, 3.2)], 8, "Bois", CHENE, 0.5, lisse=False)
    d.tour(x, y, S + 5.2, [(1.35, 0), (1.35, 0.15), (0.5, 0.6), (0.2, 1.4), (0, 2.0)], 8, "Bois", (0.47, 0.33, 0.21), 0.5, lisse=False)
    # lustres
    for x in (18.5, 11.5, 4.5, -2.5):
        lustre(d, x, 0, S + 8.2, ZV + 4.6)
    lustre(d, -12.0, 0, S + 9.5, ZV + 6.0, 2.3, 18)
    lustre(d, -24.0, 0, S + 8.2, ZV + 4.6, 1.3)
    # tentures aux piliers et dans le transept
    for i, x in enumerate((15.0, 8.0, 1.0)):
        for s in (1, -1):
            tenture(d, x, s * (NEF - 0.98), S + 5.6, 1.5, 3.4, (0, -s), (i + (s > 0)) % 2)
    for s in (1, -1):
        tenture(d, TX1 - 0.95, s * 13.2, S + 6.5, 2.0, 5.0, (-1, 0), 0 if s > 0 else 1)
        confessionnal(g, d, 11.5, BC - 0.55, s)
        confessionnal(g, d, -2.4, BC - 0.55, s)
        # portants de cierges
        for x in (18.4, 4.6):
            for k in range(3):
                g.boite(x - 0.8, s * (BC - 0.75 - k * 0.22) - 0.1, S + 0.75 + (2 - k) * 0.18, x + 0.8, s * (BC - 0.75 - k * 0.22) + 0.1, S + 0.80 + (2 - k) * 0.18, "Uni", FER, 0.5)
                for q in range(9):
                    px, py, pz = x - 0.72 + q * 0.18, s * (BC - 0.75 - k * 0.22), S + 0.80 + (2 - k) * 0.18
                    if (q * 7 + k * 3) % 5:
                        d.tour(px, py, pz, [(0.035, 0), (0.035, 0.08 + 0.02 * ((q * 5 + k) % 6))], 6, "Uni", CIRE, 0.6)
                        d.tour(px, py, pz + 0.09 + 0.02 * ((q * 5 + k) % 6), [(0, 0), (0.02, 0.03), (0, 0.09)], 5, "Lueur", FEU, 0.5)
            for q in (-0.75, 0.75):
                g.boite(x + q - 0.03, s * (BC - 0.75) - 0.03, S, x + q + 0.03, s * (BC - 0.75) + 0.03, S + 1.1, "Uni", FER, 0.5)
    # fonts et troncs
    g.tour(26.5, 0, S, [(0.0, 0), (1.0, 0), (1.0, 0.18), (0.45, 0.35), (0.35, 0.7), (0.75, 1.0), (0.78, 1.12), (0.62, 1.12), (0.5, 0.98), (0, 0.95)], 8, "Lisse", (0.98, 0.95, 0.90), 0.45, lisse=False) if False else None
    # garde-corps autour des trémies de la crypte
    for s in (1, -1):
        balustrade(g, d, (ESC_X0 - 0.2, s * 15.8), (ESC_X1, s * 15.8), S, 1.0)
        g.boite(ESC_X0 - 0.35, s * 15.8, S, ESC_X0 - 0.05, s * 19.2, S + 1.0, "Lisse", CLAIRE)


# ================================================================ la sacristie

SAX0, SAX1, SAY0, SAY1, SAH = -30.0, -18.5, BC + 0.5, BC + 8.6, 4.6


def sacristie():
    g, d, v = piece("Sacristie"), piece("Sacristie_Decor", False), piece("Vitraux")
    a = Mur(g, (SAX1, SAY1 - 0.4), (SAX0, SAY1 - 0.4), S, S + SAH, 0.8)
    for x in (-21.0, -24.2, -27.4):
        verriere(a, d, v, SAX1 - x, 1.5, S + 1.2, S + 2.7, 1.0, image=2, lancettes=1)
    a.construire()
    b = Mur(g, (SAX0 + 0.4, SAY1 - 0.8), (SAX0 + 0.4, SAY0), S, S + SAH, 0.8)
    c = b.porte(b.L / 2, 1.6, S + 2.0, 0.8)
    b.construire()
    for pr in (0.0, 0.8):
        b.moulure(d, c, 0.1, pr)
    # le mur commun avec le bras du transept existe déjà (x = TX0) ; cloison : bureau du sacristain
    w = Mur(g, (-22.6, SAY0), (-22.6, SAY1 - 0.8), S, S + SAH - 0.3, 0.25, mat="Bois", c=CHENE)
    w.porte(2.4, 1.4, S + 2.3, arc=False)
    w.construire()
    g.boite(SAX1 - 0.02, SAY0, S, SAX1 + 0.3, SAY1, S + SAH, "Pierre", MIEL)
    corniche(d, (SAX0, SAY1), (SAX1, SAY1), S + SAH - 0.1, (0, 1), 0.2)
    corniche(d, (SAX0, SAY0), (SAX0, SAY1), S + SAH - 0.1, (-1, 0), 0.2)
    T = piece("Toits")
    e = 0.45
    T.faces([(SAX0 - e, SAY1 + e, S + SAH), (SAX1, SAY1 + e, S + SAH), (SAX1, SAY0, S + SAH + 3.4), (SAX0 - e, SAY0, S + SAH + 3.4)], [(3, 2, 1, 0)], "Ardoise", (1, 1, 1), 0.6)
    g.faces([(SAX0, SAY1, S + SAH - 0.05), (SAX0, SAY0, S + SAH - 0.05), (SAX0, SAY0, S + SAH + 3.2)], [(0, 1, 2)][::-1], "Pierre", MIEL)
    g.faces([(SAX0, SAY1, S + SAH - 0.05), (SAX0, SAY0, S + SAH - 0.05), (SAX0, SAY0, S + SAH + 3.2)], [(2, 1, 0)], "Pierre", MIEL)
    g.dessus([(SAX0, SAY0), (SAX1, SAY0), (SAX1, SAY1), (SAX0, SAY1)], S + SAH - 0.25, "Bois", CHENE, vers=-1)
    for i in range(1, 9):
        x = SAX0 + i * (SAX1 - SAX0) / 9
        d.boite(x - 0.11, SAY0, S + SAH - 0.55, x + 0.11, SAY1 - 0.8, S + SAH - 0.25, "Bois", (0.32, 0.19, 0.10), 0.7)
    piece("Sols").dessus([(SAX0 + 0.4, SAY0 - 0.9), (SAX1 + 0.3, SAY0 - 0.9), (SAX1 + 0.3, SAY1 - 0.4), (SAX0 + 0.4, SAY1 - 0.4)], S, "Bois", CHENE, 0.6)
    # meubles : grand chapier, armoires, table, bureau du sacristain
    z = S
    g.boite(-28.9, SAY1 - 1.75, z, -24.9, SAY1 - 0.85, z + 1.0, "Bois", CHENE, 0.5)
    for i in range(4):
        for k in range(4):
            d.boite(-28.8 + i, SAY1 - 1.79, z + 0.08 + k * 0.23, -27.9 + i, SAY1 - 1.75, z + 0.28 + k * 0.23, "Bois", (0.47, 0.33, 0.21), 0.5)
            d.tour(-28.35 + i, SAY1 - 1.80, z + 0.18 + k * 0.23, [(0.03, -0.03), (0.03, 0.03)], 6, "Uni", OR, 0.35)
    for x in (-26.2, -24.2):
        g.boite(x - 0.8, SAY0 + 0.05, z, x + 0.8, SAY0 + 0.65, z + 2.5, "Bois", CHENE, 0.5) if x == -26.2 else None
    g.boite(-20.9, SAY1 - 3.4, z + 0.72, -19.9, SAY1 - 1.4, z + 0.78, "Bois", (0.47, 0.33, 0.21), 0.5)
    for yy in (SAY1 - 3.35, SAY1 - 1.95):
        g.boite(-20.85, yy, z, -19.95, yy + 0.5, z + 0.72, "Bois", CHENE, 0.5)
    g.boite(-19.4, SAY0 + 0.4, z, -18.55, SAY0 + 2.6, z + 2.6, "Bois", CHENE, 0.5)    # bibliothèque
    for k in range(5):
        for i in range(14):
            h = 0.28 + 0.05 * ((i * 7 + k) % 3)
            col = [(0.45, 0.10, 0.10), (0.12, 0.20, 0.35), (0.15, 0.28, 0.16), (0.50, 0.36, 0.16)][(i * 3 + k) % 4]
            d.boite(-19.47, SAY0 + 0.5 + i * 0.145, z + 0.15 + k * 0.48, -19.36, SAY0 + 0.62 + i * 0.145, z + 0.15 + k * 0.48 + h, "Uni", col, 0.7)
    tenture(d, -29.15, SAY0 + 1.35, S + 1.3, 1.1, 2.4, (1, 0), 1)
    for x in (-27.0, -20.6):
        lustre(d, x, SAY0 + 3.8, S + 3.0, S + SAH - 0.3, 0.6, 8)


# ================================================================ la crypte (dans le socle)

CX0, CX1, CY = -17.5, -5.5, 19.2                            # salle des gisants (sous le transept)
COULOIR, VX = 2.75, -28.0                                   # demi-largeur du couloir, porte blindée
TRX0, TRY = -42.0, 7.0                                      # trésor
HC = S - 0.75                                               # plafond de la crypte
GX0, GX1, GY1 = -26.5, -17.5, 11.5                          # salle des gardes (y < 0) et passage de sortie (y > 0)
SORTIE_X = -47.6                                            # face arrière du socle


def crypte():
    g, d, vt = piece("Crypte"), piece("Crypte_Decor", False), piece("Voutes", False)
    P2, C2 = "Pierre", (0.86, 0.77, 0.62)
    sol = piece("Sols")
    e = 0.8
    sol.dessus([(CX0 - e, -CY - 0.6), (CX1 + 0.6, -CY - 0.6), (CX1 + 0.6, CY + 0.6), (CX0 - e, CY + 0.6)], 0.0, c=(0.86, 0.82, 0.76))
    # murs de la grande salle
    Mur(g, (CX1 + e / 2, CY + e), (CX1 + e / 2, -CY - e), 0, S - 0.05, e, P2, C2).construire()
    for s in (1, -1):
        p0, p1 = ((CX1 + e, s * (CY + e / 2)), (CX0 - e, s * (CY + e / 2)))
        Mur(g, *((p0, p1) if s > 0 else (p1, p0)), 0, S - 0.05, e, P2, C2).construire()
    m = Mur(g, (CX0 - e / 2, -CY - e), (CX0 - e / 2, CY + e), 0, S - 0.05, e, P2, C2)
    u = lambda y: y + CY + e  # noqa: E731
    cs = [m.porte(u(0), 2 * COULOIR - 1.0, 2.3, 0.62), m.porte(u(-7.2), 1.6, 1.9, 0.8), m.porte(u(9.6), 1.8, 1.9, 0.8)]
    m.construire()
    for c in cs:
        for pr in (0.0, e):
            m.moulure(d, c, 0.13, pr)
    # piliers trapus et voûtes basses
    xs, ys = [CX0, (CX0 + CX1) / 2, CX1], [-15.6, -9.36, -3.12, 3.12, 9.36, 15.6]
    for y in ys:
        pilier(g, d, xs[1], y, 0, 2.3, r=0.45, c=OMBREE)
        for x, sx in ((xs[0], 1), (xs[2], -1)):
            fut(d, x + sx * 0.12, y, 0, 2.3, 0.26, c=OMBREE)
    for i in range(2):
        for j in range(5):
            voute(vt, d, xs[i], xs[i + 1], ys[j], ys[j + 1], 2.3, 0.55, 0.53, 8, (0.90, 0.80, 0.62), zmax=4.5)
    # plafond des deux bouts (à côté des escaliers)
    for s in (1, -1):
        for x0, x1, y0, y1 in ((CX0, CX1, 15.6, 16.0), (ESC_X1, CX1, 16.0, CY), (CX0, ESC_X0, 16.0, CY), (ESC_X0, ESC_X1, 19.0, CY)):
            g.dalle([(x0, s * y0), (x1, s * y0), (x1, s * y1), (x0, s * y1)] if s > 0 else [(x0, s * y1), (x1, s * y1), (x1, s * y0), (x0, s * y0)], HC, S - 0.02, "Lisse", CLAIRE, cd=OMBREE)
        # l'escalier : 5,4 m sur 7,8 m, il part du haut côté nef et descend vers le choeur
        volee(g, ESC_X0 + 0.2, s * 17.5, 0.0, (1, 0), ESC_X1 - ESC_X0 - 0.2, 3.0, S, 30, plein=0.4, c=CLAIRE)
        g.boite(ESC_X0, s * 15.75, HC - 0.0, ESC_X1, s * 16.0, S, "Lisse", CLAIRE)
        for y in (16.05, 18.95):
            d.balayage([(ESC_X0 + 0.2, s * y, 1.0), (ESC_X1, s * y, S + 1.0)], boudin(0.05), "Uni", FER, 0.5)
    # gisants
    for i, y in enumerate((-12.4, -6.2, 6.2, 12.4)):
        for x in (-14.6, -8.4):
            g.boite(x - 0.6, y - 1.25, 0, x + 0.6, y + 1.25, 0.22, "Lisse", OMBREE)
            g.boite(x - 0.5, y - 1.15, 0.22, x + 0.5, y + 1.15, 0.85, "Lisse", CLAIRE)
            g.boite(x - 0.58, y - 1.23, 0.85, x + 0.58, y + 1.23, 0.98, "Lisse", CLAIRE)
            for k in range(4):
                d.plaque(ogive(-0.2, 0.2, 0.05, 0.25, 0.9, 4), [], 0.03, Matrix(((0, -1, 0, x + 0.53), (1, 0, 0, y - 0.84 + k * 0.56), (0, 0, 1, 0.25), (0, 0, 0, 1))), "Lisse", OMBREE)
            gisant(d, x, y, 0.98)
    for x, y in ((-6.0, 3.12), (-6.0, -3.12), (-6.0, 9.36), (-6.0, -9.36), (-17.0, 3.6), (-17.0, -3.6), (-17.0, 12.9), (-17.0, -12.9)):
        torche(d, x, y, 1.9, 1 if x < -10 else -1)
    # couloir des faisceaux
    for s in (1, -1):
        p0, p1 = (CX0 - e, s * (COULOIR + 0.2)), (VX - 0.3, s * (COULOIR + 0.2))
        Mur(g, *((p0, p1) if s < 0 else (p1, p0)), 0, S - 0.05, 0.4, P2, C2).construire()
        for x in (-20.4, -23.0, -25.6):
            fut(d, x, s * (COULOIR - 0.05), 0, 3.0, 0.2, c=OMBREE)
            torche(d, x + 1.3, s * (COULOIR - 0.05), 1.9, 0, -s)
    berceau(g, d, CX0 - e, VX - 0.3, COULOIR, 2.6, 1.2)
    sol.dessus([(VX - 0.6, -COULOIR - 0.1), (CX0 - e, -COULOIR - 0.1), (CX0 - e, COULOIR + 0.1), (VX - 0.6, COULOIR + 0.1)], 0.0, c=(0.86, 0.82, 0.76))
    # le trésor : mur de la porte (le modèle de la banque, 5,5 × 3 m), salle, abside
    g.boite(VX - 0.45, -COULOIR - 0.4, 3.0, VX + 0.45, COULOIR + 0.4, S - 0.05, P2, C2)
    for s in (1, -1):
        g.boite(VX - 0.45, s * COULOIR, 0, VX + 0.45, s * (TRY + 0.8), S - 0.05, P2, C2)
        p0, p1 = (VX + 0.4, s * (TRY + 0.4)), (TRX0 - 0.8, s * (TRY + 0.4))
        Mur(g, *((p0, p1) if s > 0 else (p1, p0)), 0, S - 0.05, 0.8, P2, C2).construire()
    Mur(g, (TRX0 - 0.4, TRY + 0.8), (TRX0 - 0.4, -TRY - 0.8), 0, S - 0.05, 0.8, P2, C2).construire()
    sol.dessus([(TRX0, -TRY), (VX - 0.4, -TRY), (VX - 0.4, TRY), (TRX0, TRY)], 0.0, "Sol", (1.0, 0.97, 0.92))
    L = (VX - 0.45 - TRX0) / 2
    for i in range(2):
        for s in (1, -1):
            voute(vt, d, TRX0 + i * L, TRX0 + (i + 1) * L, *sorted((0.0, s * TRY)), 2.2, 0.55, 0.55, 10, (0.95, 0.86, 0.68), zmax=4.5)
        fut(d, TRX0 + (i + 0.5) * L * 1, TRY - 0.1, 0, 2.2, 0.01) if False else None
    pilier(g, d, TRX0 + L, 0, 0, 2.2, r=0.5)
    for s in (1, -1):
        for x in (TRX0 + 0.12, TRX0 + L, VX - 0.55):
            fut(d, x, s * (TRY - 0.1), 0, 2.2, 0.26)
        tenture(d, TRX0 + 0.06, s * 3.5, 0.5, 1.5, 2.6, (1, 0), 0 if s > 0 else 1)
    lustre(d, TRX0 + L / 2, 0, 2.75, HC, 0.8, 10)
    lustre(d, TRX0 + 1.5 * L, 0, 2.75, HC, 0.8, 10)
    tresor(g, d, L)
    # salle des gardes (y < 0) ; passage vers la porte de la crypte (y > 0)
    y0, y1 = -COULOIR - 0.4, -GY1
    Mur(g, (GX0 - 0.3, y1), (GX0 - 0.3, y0), 0, S - 0.05, 0.6, P2, C2).construire()
    Mur(g, (GX0 - 0.6, y1 - 0.3), (CX0 - e, y1 - 0.3), 0, S - 0.05, 0.6, P2, C2).construire()
    g.dalle([(GX0 - 0.6, y1 - 0.6), (CX0 - e, y1 - 0.6), (CX0 - e, y0), (GX0 - 0.6, y0)], 3.2, 3.5, "Lisse", OMBREE, cd=OMBREE)
    sol.dessus([(GX0, y1), (CX0 - e, y1), (CX0 - e, y0), (GX0, y0)], 0.0, c=(0.80, 0.76, 0.70))
    g.boite(-22.6, -9.4, 0.72, -20.8, -8.4, 0.78, "Bois", CHENE, 0.5)
    for q in ((-22.5, -9.3), (-20.95, -9.3), (-22.5, -8.55), (-20.95, -8.55)):
        g.boite(q[0], q[1], 0, q[0] + 0.07, q[1] + 0.07, 0.72, "Bois", CHENE, 0.5)
    for x in (-24.9, -24.0, -23.1):
        g.boite(x - 0.4, -11.45, 0, x + 0.4, -10.95, 1.9, "Uni", (0.24, 0.28, 0.33), 0.5)
    lustre(d, -21.7, -7.4, 2.35, 3.2, 0.5, 6)
    # passage : de la salle des gisants à la face arrière du socle
    for y in (8.4, 10.8):
        o = 0.3 if y > 9 else -0.3
        a, b = (CX0 - e, y + o), (SORTIE_X, y + o)
        Mur(g, *((b, a) if y < 9 else (a, b)), 0, S - 0.05, 0.6, P2, C2).construire()
    berceau(g, d, CX0 - e, SORTIE_X, 1.2, 2.2, 0.7, yc=9.6)
    sol.dessus([(SORTIE_X, 8.4), (CX0 - e, 8.4), (CX0 - e, 10.8), (SORTIE_X, 10.8)], 0.0, c=(0.80, 0.76, 0.70))
    for x in (-22.0, -29.0, -36.0, -43.0):
        torche(d, x, 10.75, 1.8, 0, -1)


def berceau(g, d, x1, x0, demi, zs, h, yc=0.0):
    """Voûte en berceau brisé d'un couloir le long de x."""
    n, r = 10, 2 * demi
    a = ogive(-demi, demi, zs, zs, 0.55, n // 2)
    e = h / max(1e-3, max(p[1] for p in a) - zs)
    pts = [(yc + y, zs + (z - zs) * e) for y, z in a]
    vs = [(x0, y, z) for y, z in pts] + [(x1, y, z) for y, z in pts]
    k = len(pts)
    g.faces(vs, [(i, i + 1, k + i + 1, k + i) for i in range(k - 1)][::1], "Pierre", (0.86, 0.77, 0.62), lisse=False)
    g.faces(vs, [(k + i, k + i + 1, i + 1, i) for i in range(k - 1)][::1], "Pierre", (0.86, 0.77, 0.62), lisse=False)
    m = max(1, int(abs(x1 - x0) / 2.6))
    for i in range(m + 1):
        x = x0 + (x1 - x0) * i / m
        d.balayage([(x, y, z - 0.06) for y, z in pts], rect(0.3, 0.2), "Lisse", OMBREE, haut=(1, 0, 0), lisse=False)


def torche(d, x, y, z, sx=0, sy=0):
    d.boite(x - 0.05, y - 0.05, z - 0.25, x + 0.05, y + 0.05, z + 0.1, "Uni", FER, 0.5)
    cx, cy = x + sx * 0.22, y + sy * 0.22
    d.balayage([(x, y, z - 0.1), (cx, cy, z)], boudin(0.03, 6), "Uni", FER, 0.5)
    d.tour(cx, cy, z, [(0.05, -0.12), (0.12, 0.0), (0.14, 0.14), (0.10, 0.14)], 8, "Uni", FER, 0.5)
    d.tour(cx, cy, z + 0.12, [(0, 0), (0.09, 0.08), (0.06, 0.22), (0, 0.42)], 8, "Lueur", FEU, 0.5)


def gisant(d, x, y, z):
    """Chevalier couché, très simplifié : corps, tête, épée ; pierre claire."""
    c = (0.90, 0.86, 0.78)
    d.tour(x, y - 0.75, z + 0.16, [(0, -0.16), (0.14, -0.08), (0.16, 0.0), (0.13, 0.09), (0, 0.15)], 12, "Lisse", c, 0.8)
    d.boite(x - 0.24, y - 1.05, z, x + 0.24, y - 0.6, z + 0.08, "Lisse", c, 0.8)
    n = 10
    ch = [(x, y - 0.55 + 1.6 * i / n, z + 0.02) for i in range(n + 1)]
    for i in range(n):
        r0 = 0.30 - 0.12 * i / n
        d.balayage([ch[i], ch[i + 1]], [(r0 * math.cos(math.pi * k / 6), 0.72 * r0 * math.sin(math.pi * k / 6)) for k in range(7)], "Lisse", c, 0.8)
    d.boite(x - 0.03, y - 0.35, z + 0.20, x + 0.03, y + 0.75, z + 0.27, "Lisse", CLAIRE, 0.7)
    d.boite(x - 0.18, y - 0.30, z + 0.20, x + 0.18, y - 0.24, z + 0.27, "Lisse", CLAIRE, 0.7)


def tresor(g, d, L):
    """Le milieu de la salle : estrade, colonnes d'or, grilles ; les six reliquaires sont des pièces à part (le jeu les pose)."""
    x = TRX0 + 0.5 * L
    g.tour(x, 0, 0, [(1.9, 0), (1.9, 0.16), (1.55, 0.16), (1.55, 0.32)], 8, "Lisse", (0.98, 0.94, 0.86), 0.45, lisse=False)
    g.tour(x, 0, 0.32, [(0.55, 0), (0.55, 0.12), (0.38, 0.22), (0.38, 0.95), (0.6, 1.05), (0.6, 1.12)], 8, "Lisse", (0.98, 0.95, 0.90), 0.45, lisse=False)
    couronne(d, x, 0, 1.52, 0.26)
    d.tour(x, 0, 1.44, [(0.34, 0), (0.36, 0.05), (0.30, 0.10), (0, 0.10)], 12, "Uni", ROUGE, 0.9)
    for i in range(4):
        a = math.pi / 4 + i * math.pi / 2
        cierge(d, x + 1.7 * math.cos(a), 1.7 * math.sin(a), 0.16, 1.2)
    REPERES["couronne"] = [round(x, 2), 0.0, 1.5]


def couronne(d, x, y, z, r):
    n = 40
    d.balayage([(x + r * math.cos(2 * math.pi * i / 24), y + r * math.sin(2 * math.pi * i / 24), z + 0.06) for i in range(24)], rect(0.03, 0.12), "Uni", OR, 0.3, ferme=True, lisse=False)
    for i in range(8):
        a = 2 * math.pi * i / 8
        px, py = x + r * math.cos(a), y + r * math.sin(a)
        d.tour(px, py, z + 0.12, [(0.035, 0), (0.05, 0.04), (0.02, 0.09), (0.05, 0.13), (0, 0.20)], 6, "Uni", OR, 0.3)
        d.tour(x + (r + 0.018) * math.cos(a), y + (r + 0.018) * math.sin(a), z + 0.06, [(0, -0.028), (0.026, 0), (0, 0.028)], 6, "Uni", [(0.65, 0.05, 0.1), (0.08, 0.2, 0.65)][i % 2], 0.15)


def reliquaire():
    """Pièce à part, posée six fois par le jeu : socle de pierre, coffre d'or en forme de petite église. Origine au sol, au milieu."""
    p = piece("Reliquaire")
    p.boite(-0.62, -0.42, 0, 0.62, 0.42, 0.14, "Lisse", (0.98, 0.94, 0.86), 0.5)
    p.boite(-0.52, -0.33, 0.14, 0.52, 0.33, 0.86, "Lisse", CLAIRE, 0.6)
    p.boite(-0.62, -0.42, 0.86, 0.62, 0.42, 0.98, "Lisse", (0.98, 0.94, 0.86), 0.5)
    p.boite(-0.44, -0.24, 0.98, 0.44, 0.24, 1.36, "Uni", OR, 0.3)
    for s in (1, -1):
        v = [(-0.48, s * 0.28, 1.36), (0.48, s * 0.28, 1.36), (0.48, 0, 1.66), (-0.48, 0, 1.66)]
        p.faces(v, [(0, 1, 2, 3) if s < 0 else (3, 2, 1, 0)], "Uni", (0.80, 0.52, 0.16), 0.35)
        for i in range(4):
            u = -0.33 + i * 0.22
            q = Matrix(((s * -1.0, 0, 0, u), (0, s * -1.0, 0, s * 0.255), (0, 0, 1, 1.0), (0, 0, 0, 1)))
            p.plaque(ogive(-0.075, 0.075, 0.05, 0.2, 1.0, 4), [], 0.02, q, "Uni", BLEU if i % 2 else (0.5, 0.05, 0.08), 0.2)
            p.tour(u + 0.11, s * 0.25, 0.98, [(0.025, 0), (0.018, 0.04), (0.018, 0.34), (0.03, 0.38)], 6, "Uni", OR, 0.3) if i < 3 else None
    for x in (-0.48, 0.48):
        t = [(x, -0.28, 1.36), (x, 0.28, 1.36), (x, 0, 1.66)]
        p.faces(t, [(0, 1, 2) if x > 0 else (2, 1, 0)], "Uni", OR, 0.3)
        p.tour(x, 0, 1.64, [(0.03, 0), (0.05, 0.05), (0, 0.16)], 6, "Uni", OR, 0.3)
    p.tour(0, 0, 1.66, [(0.05, 0), (0.09, 0.05), (0.03, 0.14), (0, 0.3)], 8, "Uni", OR, 0.3)


def tronc():
    """Tronc des dons : pilier de bois ferré."""
    p = piece("Tronc")
    p.boite(-0.22, -0.22, 0, 0.22, 0.22, 0.1, "Lisse", CLAIRE, 0.6)
    p.boite(-0.17, -0.17, 0.1, 0.17, 0.17, 1.02, "Bois", CHENE, 0.5)
    p.boite(-0.21, -0.21, 1.02, 0.21, 0.21, 1.10, "Bois", (0.47, 0.33, 0.21), 0.5)
    for z in (0.3, 0.6, 0.9):
        p.boite(-0.182, -0.182, z, 0.182, 0.182, z + 0.05, "Uni", FER, 0.45)
    p.boite(0.17, -0.06, 0.70, 0.20, 0.06, 0.84, "Uni", OR, 0.35)


def secretaire():
    """Le secrétaire du sacristain : le code du trésor est dans son tiroir."""
    p = piece("Secretaire")
    p.boite(-0.55, -0.26, 0, 0.55, 0.26, 0.80, "Bois", CHENE, 0.5)
    p.boite(-0.60, -0.31, 0.80, 0.60, 0.31, 0.86, "Bois", (0.47, 0.33, 0.21), 0.5)
    p.boite(-0.55, -0.26, 0.86, 0.55, 0.02, 1.55, "Bois", CHENE, 0.5)
    p.boite(-0.60, -0.29, 1.55, 0.60, 0.07, 1.62, "Bois", (0.47, 0.33, 0.21), 0.5)
    for z0, z1 in ((0.08, 0.28), (0.32, 0.52), (0.56, 0.76)):
        p.boite(-0.49, 0.26, z0, 0.49, 0.285, z1, "Bois", (0.47, 0.33, 0.21), 0.5)
        for x in (-0.25, 0.25):
            p.boite(x - 0.05, 0.285, (z0 + z1) / 2 - 0.012, x + 0.05, 0.31, (z0 + z1) / 2 + 0.012, "Uni", OR, 0.3)
    for i in range(4):
        x = -0.49 + i * 0.25
        p.boite(x, 0.02, 0.94, x + 0.22, 0.04, 1.48, "Bois", (0.47, 0.33, 0.21), 0.5)
    p.boite(-0.30, 0.06, 0.86, 0.02, 0.26, 0.875, "Uni", CIRE, 0.7)


def mur_tresor():
    """Le mur autour de la porte ronde (modèle de la banque) : mêmes cotes que le sien, en pierre. Largeur le long de x, avant : -y."""
    p = piece("MurTresor")
    M = Matrix.Translation((0, -0.32, 0))
    p.plaque([(-2.75, 0), (2.75, 0), (2.75, 3.0), (-2.75, 3.0)], [cercle(0.0, 1.33, 1.17, 40)], 0.5, M, "Pierre", (0.86, 0.77, 0.62))
    for y in (-0.36, 0.22):
        p.balayage([(1.24 * math.cos(2 * math.pi * i / 40), y, 1.33 + 1.24 * math.sin(2 * math.pi * i / 40)) for i in range(40)], boudin(0.09), "Uni", BRONZE, 0.3, ferme=True, haut=(0, -1, 0))


def calices():
    """Le meuble aux calices de la sacristie (objectif RESERVE)."""
    p = piece("Calices")
    p.boite(-0.65, -0.28, 0, 0.65, 0.28, 0.95, "Bois", CHENE, 0.5)
    p.boite(-0.7, -0.33, 0.95, 0.7, 0.33, 1.02, "Bois", (0.47, 0.33, 0.21), 0.5)
    for x, k in ((-0.45, 1.0), (-0.15, 1.25), (0.18, 0.9), (0.46, 1.1)):
        p.tour(x, 0, 1.02, [(0.075 * k, 0), (0.07 * k, 0.015), (0.015 * k, 0.05), (0.03 * k, 0.10), (0.015 * k, 0.14), (0.065 * k, 0.18), (0.075 * k, 0.28), (0.068 * k, 0.28), (0.055 * k, 0.2), (0, 0.19)], 14, "Uni", OR, 0.25)


# ================================================================ le socle, le parvis, la rampe

SOCLE = [(38.0, -27.0), (38.0, 27.0), (-40.0, 27.0), (-47.6, 19.0), (-47.6, -19.0), (-40.0, -27.0)]
PX0, PX1, PY = 43.4, 78.0, 21.0                             # parvis
RX0, RX1, RY0, RY1 = 50.0, 104.0, -29.5, -22.0              # rampe des voitures (côté y < 0)


def terrain(x, y):
    """Hauteur de la colline (Relief.csv, relevé du 25/12) dans le repère du lieu."""
    r = min(1.0, math.hypot(x, y) / 165.0)
    return -0.4 - 25.9 + 26 * (0.5 + 0.5 * math.cos(math.pi * r)) if False else SOL_COLLINE(x, y)


def SOL_COLLINE(x, y):
    i, j = (x + 140) / 2, (y + 120) / 2
    a, b = max(0, min(139, int(i))), max(0, min(119, int(j)))
    u, v = min(1, max(0, i - a)), min(1, max(0, j - b))
    q = H
    return (q[a][b] * (1 - u) + q[a + 1][b] * u) * (1 - v) + (q[a][b + 1] * (1 - u) + q[a + 1][b + 1] * u) * v


def lire_colline():
    d = json.load(open(os.path.join(RACINE, "Saved", "Claude", "TG1", "colline.json")))
    noms = d["noms"]
    g = [[None] * 121 for _ in range(141)]
    for a, b, r in d["h"]:
        z = [h for h, n in r if "Sol" in noms[n]]
        g[int(a / 2 + 70)][int(b / 2 + 60)] = max(z) - Z0 if z else None
    for _ in range(40):                                     # sous l'ancien volume : le sol des voisins
        for a in range(141):
            for b in range(121):
                if g[a][b] is None:
                    v = [g[i][j] for i, j in ((a - 1, b), (a + 1, b), (a, b - 1), (a, b + 1)) if 0 <= i < 141 and 0 <= j < 121 and g[i][j] is not None]
                    if v:
                        g[a][b] = sum(v) / len(v)
    return g


Z0 = 26.3                                                   # hauteur du sol de la crypte dans le monde


def mur_socle(g, d, a, b, z1, z0=None, portes=()):
    """Mur de soutènement vu du dehors, pied dans la colline, plinthe et cordon."""
    L = math.dist(a, b)
    bas = min(terrain(a[0] + (b[0] - a[0]) * t / 8, a[1] + (b[1] - a[1]) * t / 8) for t in range(9)) - 1.5 if z0 is None else z0
    m = Mur(g, a, b, bas, z1, 0.8)
    for u, l, seuil, zs in portes:
        m.porte(u, l, zs, 0.8, seuil=seuil)
    m.construire()
    corniche(d, m.pt(0, 0)[:2], m.pt(L, 0)[:2], z1 - 0.15, m.n, 0.2)
    n = int(L / 6.5)
    for i in range(1, n):
        u = L * i / n
        if any(abs(u - q[0]) < q[1] + 0.8 for q in portes):
            continue
        q = m.pt(u, 0, 0)
        M = Matrix(((m.u[0], m.n[0], 0, q.x), (m.u[1], m.n[1], 0, q.y), (0, 0, 1, 0), (0, 0, 0, 1)))
        M = M if M.to_3x3().determinant() > 0 else M @ Matrix.Scale(-1, 4, (1, 0, 0))
        g.boite(-0.5, -0.1, bas, 0.5, 0.7, z1 - 0.9, "Pierre", MIEL, 0.9, M=M)
        g.boite(-0.58, -0.1, z1 - 0.9, 0.58, 0.8, z1 - 0.72, "Lisse", CLAIRE, 0.9, M=M)
    return m


def socle():
    g, d, sol = piece("Socle"), piece("Socle_Decor", False), piece("Socle_Sol")
    n = len(SOCLE)
    for i in range(n):
        a, b = SOCLE[i], SOCLE[(i + 1) % n]
        # contour direct (sens trigonométrique) : dehors est à droite de a -> b ; Mur regarde à gauche : on inverse
        if i == 0:                                          # façade : l'escalier du parvis passe au milieu
            for y0, y1 in ((-27.0, -17.0), (17.0, 27.0)):
                mur_socle(g, d, (38.0, y1), (38.0, y0), S)
                balustrade(g, d, (37.6, y0 + 0.3), (37.6, y1 - 0.3), S)
            continue
        portes = ()
        if i == 3:                                          # face arrière : la porte de la crypte (y = 9,6)
            portes = ((9.6 + 19.0, 2.4, 0.0, 1.9),)
        m = mur_socle(g, d, b, a, S, portes=portes)
        for u, l, seuil, zs in portes:
            c = ogive(u - l / 2, u + l / 2, seuil, zs, 0.8)
            m.moulure(d, c, 0.16, 0.0)
        nx, ny = -m.n[0] * 0.35, -m.n[1] * 0.35
        balustrade(g, d, (b[0] + nx, b[1] + ny), (a[0] + nx, a[1] + ny), S)
    # dessus du socle, percé par l'église (son sol est posé dedans)
    eglise = [(FACADE - 0.6, -TOUR_Y1), (FACADE - 0.6, TOUR_Y1), (TOUR_X0, TOUR_Y1), (TOUR_X0, BC), (TX1, BC), (TX1, TY), (TX0, TY), (TX0, SAY1 - 0.4), (SAX0 + 0.4, SAY1 - 0.4),
              (SAX0 + 0.4, BC), (APSE[0], BC)]
    ang = [math.pi / 2 + i * math.pi / 5 for i in range(1, 5)]
    eglise += [(APSE[0] + BC * math.cos(a), BC * math.sin(a)) for a in ang]
    eglise += [(APSE[0], -BC), (TX0, -BC), (TX0, -TY), (TX1, -TY), (TX1, -BC), (TOUR_X0, -BC), (TOUR_X0, -TOUR_Y1)]
    sol.dessus(SOCLE, S, "Pierre", (0.86, 0.80, 0.70), 0.9, trous=[eglise])
    # escalier d'honneur vers le parvis, 34 m de large
    volee(g, PX0, 0, PARVIS, (-1, 0), PX0 - 38.0, 34.0, S - PARVIS, 14, plein=None, c=CLAIRE)
    for y in (-17.0, 17.0):
        g.boite(38.0, y - 0.5, PARVIS - 1, PX0 + 0.6, y + 0.5, PARVIS + 0.9, "Pierre", MIEL)
        g.boite(38.0, y - 0.6, PARVIS + 0.9, PX0 + 0.7, y + 0.6, PARVIS + 1.1, "Lisse", CLAIRE)
        lampadaire(d, PX0 + 0.1, y, PARVIS + 1.1)
    # parvis : murs, sol, balustrades, grand escalier vers l'allée
    sol.dessus([(38.0, -PY), (PX1, -PY), (PX1, PY), (38.0, PY)], PARVIS, "Pierre", (0.88, 0.82, 0.72), 0.9)
    mur_socle(g, d, (PX1, PY), (38.0, PY), PARVIS)
    balustrade(g, d, (38.6, PY - 0.35), (PX1 - 0.4, PY - 0.35), PARVIS)
    mur_socle(g, d, (38.0, -PY), (PX1, -PY), PARVIS)
    balustrade(g, d, (38.6, -PY + 0.35), (RX0 - 0.4, -PY + 0.35), PARVIS)              # la rampe arrive de x = 43 à 50
    balustrade(g, d, (RX0 + 7.4, -PY + 0.35), (PX1 - 0.4, -PY + 0.35), PARVIS)
    for y0, y1 in ((-PY, -5.0), (5.0, PY)):
        mur_socle(g, d, (PX1, y1), (PX1, y0), PARVIS)
        balustrade(g, d, (PX1 - 0.4, y0 + 0.4), (PX1 - 0.4, y1 - 0.2), PARVIS)
    zp = terrain(95.0, 0) + 0.05
    h = PARVIS - zp
    nn = int(round(h / 0.17))
    l = 17.0
    volee(g, PX1 + l, 0, zp, (-1, 0), l, 10.0, h, nn, plein=None, c=CLAIRE)
    for y in (-5.3, 5.3):
        M = Matrix(((1, 0, 0, 0), (0, 1, 0, y - 0.35), (0, 0, 1, 0), (0, 0, 0, 1)))
        g.plaque([(PX1 - 0.4, PARVIS + 0.9), (PX1 + l + 0.4, zp + 0.9), (PX1 + l + 0.4, zp - 2), (PX1 - 0.4, zp - 2)], [], 0.7, M, "Pierre", MIEL, chant="Lisse")
        lampadaire(d, PX1 + l + 0.05, y, zp + 0.9)
    # rampe des voitures : monte de l'allée au côté du parvis, puis tourne dessus par l'ouverture de 7 m
    za = terrain(RX1, (RY0 + RY1) / 2) + 0.06
    k = 24
    pts = [(RX1 + (RX0 - RX1) * i / k, za + (PARVIS - za) * min(1.0, i / (k - 0.0))) for i in range(k + 1)]
    for (x0, z0), (x1, z1) in zip(pts, pts[1:]):
        sol.faces([(x0, RY0, z0), (x0, RY1, z0), (x1, RY1, z1), (x1, RY0, z1)], [(0, 1, 2, 3)[::1]], "Pierre", (0.80, 0.74, 0.66), 0.9)
        sol.faces([(x0, RY0, z0), (x0, RY1, z0), (x1, RY1, z1), (x1, RY0, z1)], [(3, 2, 1, 0)], "Pierre", (0.80, 0.74, 0.66), 0.9)
    sol.dessus([(RX0 - 8.0, RY0), (RX0, RY0), (RX0, RY1), (RX0 - 8.0, RY1)], PARVIS, "Pierre", (0.80, 0.74, 0.66), 0.9)
    sol.dessus([(RX0 - 8.0, RY1), (RX0 + 7.0, RY1), (RX0 + 7.0, -PY), (RX0 - 8.0, -PY)], PARVIS, "Pierre", (0.80, 0.74, 0.66), 0.9)
    for y, mur in ((RY0, 1), (RY1, 0)):
        hv = [(RX1, za + 0.75), (RX0 + (7.0 if not mur else 0), PARVIS + 0.75 if mur else pts[0][1] * 0 + (za + (PARVIS - za) * (RX1 - RX0 - 7.0) / (RX1 - RX0)) + 0.75)]
        if mur:
            hv.append((RX0 - 8.4, PARVIS + 0.75))
        bas = min(terrain(x, y) for x in range(42, 105, 6)) - 1.5
        c = hv + [(hv[-1][0], bas), (RX1, bas)]
        M = Matrix(((1, 0, 0, 0), (0, 1, 0, y - (0.5 if mur else 0.0)), (0, 0, 1, 0), (0, 0, 0, 1)))
        g.plaque(c, [], 0.5, M, "Pierre", MIEL, chant="Lisse")
    g.boite(RX0 - 8.5, RY0 - 0.5, terrain(RX0 - 8, RY0) - 1.5, RX0 - 8.0, -PY, PARVIS + 0.75, "Pierre", MIEL)
    # allées posées sur la pelouse : de la route de la colline au grand escalier et à la rampe
    allee(sol, [(139.0, 2.0), (118.0, 0.0), (96.0, 0.0)], 8.0)
    allee(sol, [(122.0, -1.0), (114.0, -14.0), (103.6, (RY0 + RY1) / 2)], 7.0)
    # derrière : quelques marches de la porte de la crypte à la pelouse
    zp = terrain(SORTIE_X - 3.6, 9.6)
    hh = 0.0 - zp
    volee(g, SORTIE_X - 0.35 - 3.4, 9.6, zp, (1, 0), 3.4, 3.2, hh, max(1, int(round(hh / 0.17))), plein=None, c=CLAIRE)
    # lampadaires, bacs et bancs du parvis
    for x in (48.0, 58.0, 68.0):
        lampadaire(d, x, 18.6, PARVIS)
        lampadaire(d, x, -18.6, PARVIS) if x > 58 else None
    for x in (52.0, 63.0, 73.0):
        for y in (15.5, -15.5):
            bac(g, x, y, PARVIS)
    fontaine(g, d, 60.0, 0.0, PARVIS)


def lampadaire(d, x, y, z):
    d.tour(x, y, z, [(0.26, 0), (0.26, 0.12), (0.14, 0.35), (0.09, 0.6), (0.07, 2.7), (0.12, 2.8), (0.05, 2.9)], 10, "Uni", FER, 0.45)
    d.tour(x, y, z + 2.9, [(0.10, 0), (0.20, 0.5), (0.0, 0.5)], 6, "Lueur", FEU, 0.3, lisse=False)
    d.tour(x, y, z + 3.4, [(0.27, 0), (0.10, 0.2), (0.04, 0.3), (0, 0.45)], 6, "Uni", FER, 0.45, lisse=False)


def bac(g, x, y, z):
    g.boite(x - 1.3, y - 0.8, z, x + 1.3, y + 0.8, z + 0.6, "Pierre", MIEL)
    g.boite(x - 1.4, y - 0.9, z + 0.6, x + 1.4, y + 0.9, z + 0.74, "Lisse", CLAIRE)
    REPERES.setdefault("bacs", []).append([x, y, z + 0.7])


def fontaine(g, d, x, y, z):
    g.tour(x, y, z, [(3.2, 0), (3.2, 0.12), (3.0, 0.2), (3.0, 0.62), (3.2, 0.72), (3.2, 0.8), (2.75, 0.8), (2.7, 0.35), (0, 0.35)], 16, "Lisse", CLAIRE, 0.7, lisse=False)
    g.tour(x, y, z + 0.3, [(0.7, 0), (0.45, 0.4), (0.35, 1.2), (0.5, 1.4), (1.35, 1.7), (1.4, 1.8), (1.25, 1.8), (0.3, 1.6), (0.22, 2.2), (0.65, 2.5), (0.6, 2.55), (0.12, 2.5), (0.1, 2.9), (0.2, 3.1), (0, 3.4)], 14, "Lisse", CLAIRE, 0.7)
    d.tour(x, y, z + 0.62, [(2.76, 0.0), (0, 0.001)], 24, "Uni", (0.35, 0.60, 0.68), 0.05, lisse=False)


def allee(p, axe, larg):
    """Allée dallée qui épouse la pelouse, 6 cm au-dessus."""
    P2 = [Vector((*q, 0)) for q in axe]
    pts = []
    for a, b in zip(P2, P2[1:]):
        n = max(1, int((b - a).length / 1.5))
        pts += [a + (b - a) * i / n for i in range(n)]
    pts.append(P2[-1])
    vs, m = [], 6
    for i, q in enumerate(pts):
        t = (pts[min(len(pts) - 1, i + 2)] - pts[max(0, i - 2)]).normalized()
        c = Vector((-t.y, t.x, 0))
        for j in range(m + 1):
            r = q + c * larg * (j / m - 0.5)
            vs.append((r.x, r.y, terrain(r.x, r.y) + 0.06))
    fs = []
    for i in range(len(pts) - 1):
        for j in range(m):
            o = i * (m + 1) + j
            f = (o, o + 1, o + m + 2, o + m + 1)
            a, b, c = (Vector(vs[k]) for k in f[:3])
            fs.append(f if (b - a).cross(c - a).z > 0 else f[::-1])
    p.faces(vs, fs, "Pierre", (0.84, 0.78, 0.68), 0.9)


# ================================================================ tout

def construire():
    global H
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    H = lire_colline()
    nef(); transept(); abside(); facade(); tour(1, S + 41.0); tour(-1, S + 37.0); fleche(); meubles(); sacristie(); crypte(); socle(); reliquaire(); tronc(); calices(); secretaire(); mur_tresor()  # noqa: E702
    coll = bpy.data.collections.new("Cathedrale")
    bpy.context.scene.collection.children.link(coll)
    mats = [matiere(n) for n in F.MATIERES]
    obs, total = {}, 0
    for nom, p in P.items():
        obs[nom] = p.objet(coll, mats)
        obs[nom].hide_render = nom == "Barrieres"
        total += p.triangles
        print(f"[cathedrale] {nom} : {p.triangles} triangles", flush=True)
    print(f"[cathedrale] total {total}", flush=True)
    return obs


def matiere(nom):
    m = bpy.data.materials.new("M_CAT_" + nom)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes.get("Principled BSDF")
    att = nt.nodes.new("ShaderNodeAttribute")
    att.attribute_name = "Couleur"
    ga = nt.nodes.new("ShaderNodeGamma")
    ga.inputs[1].default_value = 2.2
    nt.links.new(att.outputs["Color"], ga.inputs[0])
    nt.links.new(att.outputs["Alpha"], b.inputs["Roughness"])
    images = dict(Pierre="T_CAT_Pierre", Lisse="T_CAT_Lisse", Ardoise="T_CAT_Ardoise", Sol="T_CAT_Sol", Bois="T_CAT_Bois", Vitrail="T_CAT_Vitrail", Rose="T_CAT_Rose", Medaillon="T_CAT_Medaillon", Tenture="T_CAT_Tenture")
    tuile = dict(Pierre=4.8, Lisse=3.0, Ardoise=2.4, Sol=4.0, Bois=2.0)
    if nom in images:
        t = nt.nodes.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(os.path.join(SORTIE, "textures", images[nom] + ".png"), check_existing=True)
        uv, mp = nt.nodes.new("ShaderNodeUVMap"), nt.nodes.new("ShaderNodeMapping")
        mp.inputs["Scale"].default_value = (1 / tuile.get(nom, 1),) * 3
        nt.links.new(uv.outputs[0], mp.inputs[0])
        nt.links.new(mp.outputs[0], t.inputs[0])
        x = nt.nodes.new("ShaderNodeMix")
        x.data_type, x.blend_type = "RGBA", "MULTIPLY"
        x.inputs[0].default_value = 1.0
        nt.links.new(ga.outputs[0], x.inputs[6])
        nt.links.new(t.outputs[0], x.inputs[7])
        nt.links.new(x.outputs[2], b.inputs["Base Color"])
        if nom in ("Vitrail", "Rose"):
            nt.links.new(t.outputs[0], b.inputs["Emission Color"])
            b.inputs["Emission Strength"].default_value = 1.6
    else:
        nt.links.new(ga.outputs[0], b.inputs["Base Color"])
        if nom == "Lueur":
            nt.links.new(ga.outputs[0], b.inputs["Emission Color"])
            b.inputs["Emission Strength"].default_value = 12.0
        else:
            r = nt.nodes.new("ShaderNodeMath")
            r.operation, r.inputs[1].default_value = "LESS_THAN", 0.36
            nt.links.new(att.outputs["Alpha"], r.inputs[0])
            nt.links.new(r.outputs[0], b.inputs["Metallic"])
    return m


def exporter(obs):
    os.makedirs(os.path.join(SORTIE, "fbx"), exist_ok=True)
    for nom, ob in obs.items():
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.export_scene.fbx(filepath=os.path.join(SORTIE, "fbx", f"SM_CAT_{nom}.fbx"), use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                                 apply_scale_options="FBX_SCALE_NONE", mesh_smooth_type="OFF", use_mesh_modifiers=True, add_leaf_bones=False, bake_anim=False,
                                 path_mode="AUTO", axis_forward="-Y", axis_up="Z", colors_type="LINEAR")
    json.dump(dict(reperes=REPERES, collision={n: p.collision for n, p in P.items()}, triangles={n: p.triangles for n, p in P.items()}),
              open(os.path.join(SORTIE, "plan.json"), "w"), indent=1)


VUES = dict(  # (oeil, cible, focale) dans le repère du lieu
    dehors=((118, 62, 46), (8, 0, 20), 34), facade=((92, -4, 7), (20, 0, 22), 26), arriere=((-88, 52, 34), (-16, 0, 16), 34), parvis=((66, 13, 4.7), (28, -1, 17), 22),
    nef=((20.5, 0.2, S + 1.7), (-25, 0, S + 6.5), 20), revers=((-16, 0.6, S + 1.7), (30, 0, S + 11), 20), croisee=((-9, -11, S + 1.7), (-18, 12, S + 6), 18),
    basse=((19, 9.4, S + 1.7), (-20, 8.6, S + 3), 20), galerie=((19, 9.6, ZG + 1.7), (0, 7, ZG + 0.8), 18), choeur=((-19, -1.2, S + 1.7), (-34, 0.5, S + 5), 18),
    crypte=((-7, -13, 1.7), (-15, 9, 1.4), 18), couloir=((-18.6, 0.4, 1.7), (-28, 0, 1.6), 18), tresor=((-29.5, 3.5, 1.7), (-41, -2.5, 1.2), 17), sacristie=((-29.0, 14.2, S + 1.7), (-20, 18.5, S + 1.1), 17),
    clocher=((29.5, 14.6, S + 1.7), (24, 9, S + 5), 15), cloches=((23.6, 9.0, S + 30.2), (30, 14, S + 31.5), 16), dessus=((-5, -0.1, 150), (15, 0, 0), 28), ronde=((20.5, 7.4, ZCR + 1.7), (-5, 7.6, ZCR + 0.6), 20))


def rendre(vues, taille=(960, 540)):
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_EEVEE"
    sc.render.resolution_x, sc.render.resolution_y = taille
    sc.view_settings.view_transform = "Standard"
    sc.eevee.taa_render_samples = 16
    w = bpy.data.worlds.new("W")
    sc.world = w
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (0.42, 0.55, 0.85, 1)
    w.node_tree.nodes["Background"].inputs[1].default_value = 0.9
    s = bpy.data.lights.new("Soleil", "SUN")
    s.energy, s.color, s.angle = 4.5, (1.0, 0.80, 0.55), 0.02
    so = bpy.data.objects.new("Soleil", s)
    so.rotation_euler = (math.radians(58), 0, math.radians(55))
    sc.collection.objects.link(so)
    for x, y, z, e in ([(q, 0, S + 8, 2500) for q in (18, 8, -2, -12, -24)] + [(-11.5, q, 2.4, 350) for q in (-10, 0, 10)] + [(-22, 0, 2.2, 150), (-35, 0, 2.4, 300), (-24, 17, S + 3, 300), (27, 12, S + 4, 300), (27, 12, S + 32, 300), (8, 9, S + 4, 500)]):
        li = bpy.data.lights.new("L", "POINT")
        li.energy, li.color, li.shadow_soft_size = e, (1.0, 0.78, 0.5), 0.5
        o = bpy.data.objects.new("L", li)
        o.location = (x, -y, z)
        sc.collection.objects.link(o)
    # la colline
    me = bpy.data.meshes.new("Colline")
    me.from_pydata([(a * 2 - 140, -(b * 2 - 120), H[a][b]) for a in range(141) for b in range(121)], [], [(a * 121 + b, a * 121 + b + 1, (a + 1) * 121 + b + 1, (a + 1) * 121 + b) for a in range(140) for b in range(120)])
    v = bpy.data.materials.new("Herbe")
    v.use_nodes = True
    v.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.10, 0.22, 0.05, 1)
    me.materials.append(v)
    sc.collection.objects.link(bpy.data.objects.new("Colline", me))
    cam = bpy.data.cameras.new("C")
    cam.clip_end = 2000
    co = bpy.data.objects.new("C", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    for n in vues:
        o, c, f = VUES[n]
        cam.lens = f
        co.location = (o[0], -o[1], o[2])
        co.rotation_euler = (Vector((c[0], -c[1], c[2])) - co.location).to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = os.path.join(SORTIE, "rendu", n + ".png")
        bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    obs = construire()
    if "fbx" in args:
        exporter(obs)
    for a in args:
        if a.startswith("rendu="):
            rendre(VUES if a[6:] == "tout" else a[6:].split(","))
