"""DA2 (28/12) : les incohérences du secteur 1, corrigées par des pièces à part (fiche TASKS/DA2-ville-par-secteurs.md).

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/marche.py -- [--apercu dossier]

  VN_Marche          le marché couvert : halle ouverte sur ses quatre côtés (fer, pierre, zinc, verrière, étals), à la place
                     de la boîte verte aveugle ; même emprise que le lieu MARCHE_1
  VN_Place_Halles    la place du marché et les cours des îlots : pelouses bordées, massifs, jardinières, étals dehors
  VN_Barrage_Amont   le mur nu du bord de carte, au fond de la rivière, habillé en barrage
  VN_Enseignes       les enseignes des boutiques, au-dessus des vitrines du secteur (noms de métiers, aucune marque)
  VN_Boutiques       derrière chaque vitrine, l'intérieur éclairé qui va avec l'enseigne (boutiques.py)
  VN_Terrasses       tables, chaises et parasols devant les cafés
  VN_Balcons         balcons vitrés, bacs et pergolas sur les immeubles du secteur (balcons.py)
  VN_Pistes          pistes cyclables rouges et bandes hachurées des avenues du secteur
Écrit les FBX dans Saved/Claude/DA2/fbx et la place des arbres et des bancs dans Saved/Claude/DA2/place.json
(poser_marche.py les pose dans Unreal).
"""
import bisect
import csv
import json
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy  # noqa: E402
import commun as C  # noqa: E402
import boutiques as B
import salles as SA  # noqa: E402
import balcons as BA  # noqa: E402

import plan as P  # noqa: E402

SORTIE = os.path.join(P.RACINE, "Saved", "Claude", "DA2")
Z0 = 0.12                       # le dessus du dallage (celui des distributeurs et du mobilier)
MARCHE = "MARCHE_1"


class Piece:
    """Un maillage en cours : faces dans le repère du plan, la normale vers le dehors (C.maillage fait le reste)."""

    def __init__(self):
        self.s, self.f, self.m, self.uv, self.noms = [], [], [], [], []

    def face(self, pts, mat, dehors):
        a, b, c = pts[0], pts[1], pts[2]
        u = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
        v = (c[0] - a[0], c[1] - a[1], c[2] - a[2])
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        if n[0] * dehors[0] + n[1] * dehors[1] + n[2] * dehors[2] < 0:
            pts = list(reversed(pts))
            n = (-n[0], -n[1], -n[2])
        L = math.sqrt(sum(k * k for k in n)) or 1.0
        if abs(n[2]) / L > 0.7:
            uv = [(p[0], p[1]) for p in pts]
        else:
            h = math.hypot(n[0], n[1]) or 1.0
            tx, ty = -n[1] / h, n[0] / h
            uv = [(p[0] * tx + p[1] * ty, p[2]) for p in pts]
        if mat not in self.noms:
            self.noms.append(mat)
        i = len(self.s)
        self.s.extend(pts)
        self.f.append(list(range(i, i + len(pts))))
        self.m.append(self.noms.index(mat))
        self.uv.append(uv)

    def prisme(self, poly, z0, z1, mat, dessus=None, dessous=False):
        """poly : [(x, y)] convexe ; côtés et dessus (dessous sur demande)."""
        gx, gy = sum(p[0] for p in poly) / len(poly), sum(p[1] for p in poly) / len(poly)
        for a, b in zip(poly, poly[1:] + poly[:1]):
            m = ((a[0] + b[0]) / 2 - gx, (a[1] + b[1]) / 2 - gy, 0.0)
            self.face([(a[0], a[1], z0), (b[0], b[1], z0), (b[0], b[1], z1), (a[0], a[1], z1)], mat, m)
        self.face([(p[0], p[1], z1) for p in poly], dessus or mat, (0, 0, 1))
        if dessous:
            self.face([(p[0], p[1], z0) for p in poly], mat, (0, 0, -1))

    def objet(self, nom, coll):
        blanc = [(1.0, 1.0, 1.0)] * len(self.f)
        return C.maillage(nom, self.s, self.f, self.m, self.noms, coll, uv=self.uv, lisse=False, couleurs=blanc)


class Repere:
    """Repère d'un objet posé : u le long, v vers la façade (le lacet), z."""

    def __init__(self, x, y, lacet_deg):
        a = math.radians(lacet_deg)
        self.c, self.f, self.a = (x, y), (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))

    def xy(self, u, v):
        return (self.c[0] + v * self.f[0] + u * self.a[0], self.c[1] + v * self.f[1] + u * self.a[1])

    def p(self, u, v, z):
        x, y = self.xy(u, v)
        return (x, y, z)

    def vers(self, du, dv, dz=0.0):
        return (dv * self.f[0] + du * self.a[0], dv * self.f[1] + du * self.a[1], dz)

    def boite(self, piece, u, v, z0, z1, lu, lv, mat, dessus=None, dessous=False):
        poly = [self.xy(u + du * lu / 2, v + dv * lv / 2) for du, dv in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        piece.prisme(poly, z0, z1, mat, dessus, dessous)

    def plan(self, piece, pts, mat, du=0.0, dv=0.0, dz=0.0):
        piece.face([self.p(*q) for q in pts], mat, self.vers(du, dv, dz))


def texte(piece, rep, mots, taille, u, v, z, cote_u=0, cote_v=0, mat="VN_Creme"):
    """Des lettres en relief sur une face tournée vers (cote_u, cote_v)."""
    c = bpy.data.curves.new("txt", "FONT")
    c.body, c.size, c.align_x, c.align_y, c.extrude = mots, taille, "CENTER", "CENTER", 0.0
    ob = bpy.data.objects.new("txt", c)
    bpy.context.scene.collection.objects.link(ob)
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    me.calc_loop_triangles()
    for t in me.loop_triangles:
        pts = []
        for i in t.vertices:
            x, y = me.vertices[i].co.x, me.vertices[i].co.y
            if cote_u:      # la droite du lecteur : +v sur le pignon +u, -v sur l'autre
                pts.append(rep.p(u, v + x * cote_u, z + y))
            else:           # -u sur la longue face +v, +u sur l'autre
                pts.append(rep.p(u - x * cote_v, v, z + y))
        piece.face(pts, mat, rep.vers(cote_u, cote_v))
    bpy.data.objects.remove(ob)


def boule(piece, x, y, z, r, mat, h=None):
    """Une boule à facettes (huit côtés, trois anneaux) : fruits et fleurs."""
    h = r if h is None else h
    n = 8
    anneaux = [[(x + r * c * math.cos(2 * math.pi * (k + d) / n), y + r * c * math.sin(2 * math.pi * (k + d) / n), z + h * q)
                for k in range(n)] for c, q, d in ((0.72, -0.69, 0.0), (1.0, 0.0, 0.5), (0.72, 0.69, 0.0))]
    bas, haut = (x, y, z - h), (x, y, z + h)
    tris = []
    for k in range(n):
        j = (k + 1) % n
        a, b, c = anneaux
        tris += [(bas, a[k], a[j]), (a[k], b[k], a[j]), (a[j], b[k], b[j]), (b[k], c[k], c[j]), (b[k], c[j], b[j]),
                 (c[k], haut, c[j])]
    for t in tris:
        g = (sum(p[0] for p in t) / 3 - x, sum(p[1] for p in t) / 3 - y, sum(p[2] for p in t) / 3 - z)
        piece.face(list(t), mat, g)


def tonneau(piece, x, y, z0):
    for i, (za, zb, r) in enumerate(((0.0, 0.3, 0.31), (0.3, 0.68, 0.36), (0.68, 0.98, 0.31))):
        piece.prisme([(x + r * math.cos(math.pi * k / 5), y + r * math.sin(math.pi * k / 5)) for k in range(10)], z0 + za, z0 + zb,
                     "VN_Bois_Pile", dessus="VN_Bois_Pont" if i == 2 else None)
    for za in (0.2, 0.72):
        piece.prisme([(x + 0.365 * math.cos(math.pi * k / 5), y + 0.365 * math.sin(math.pi * k / 5)) for k in range(10)], z0 + za,
                     z0 + za + 0.06, "VN_Metal_Fonce")


# ---------------------------------------------------------------- la halle

FRUITS = ["VN_Rouge", "VN_Fleur_Jaune", "VN_Feuillage_Clair", "VN_Feuillage", "VN_Fleur_Fuchsia", "VN_Creme", "VN_Bois"]
TOILES = ["VN_Toile_Rouge", "VN_Toile_Verte", "VN_Toile_Terrasse"]


def etal(piece, rep, u, v, sens, rng, toit=True):
    """Un étal de 2,6 m : comptoir de bois, cageots garnis, auvent rayé sur quatre piquets. sens : ±1, le client est en v+sens."""
    rep.boite(piece, u, v, Z0, Z0 + 0.92, 2.6, 0.95, "VN_Bois_Pile", dessus="VN_Bois_Pont")
    for k in range(4):              # les planches du devant et les montants
        rep.boite(piece, u, v + sens * 0.49, Z0 + 0.06 + k * 0.21, Z0 + 0.22 + k * 0.21, 2.56, 0.035, "VN_Bois_Pont")
    for du in (-1.29, 0.0, 1.29):
        rep.boite(piece, u + du, v + sens * 0.52, Z0, Z0 + 0.92, 0.09, 0.05, "VN_Bois")
    for k in range(4):
        du = -0.96 + k * 0.64
        fruit = rng.choice(FRUITS)
        rep.boite(piece, u + du, v + sens * 0.08, Z0 + 0.92, Z0 + 1.06, 0.58, 0.72, "VN_Bois_Clair")
        for i in range(3):
            for j in range(3 - i % 2):
                x, y = rep.xy(u + du - 0.17 + j * 0.17 + (i % 2) * 0.085, v + sens * 0.08 - 0.22 + i * 0.22)
                boule(piece, x, y, Z0 + 1.13 + rng.uniform(-0.01, 0.02), 0.095, fruit)
    if not toit:
        return
    for du in (-1.3, 1.3):
        for dv, h in ((-0.62, 2.55), (0.62, 2.2)):
            rep.boite(piece, u + du, v + sens * dv, Z0, Z0 + h, 0.06, 0.06, "VN_Metal_Fonce")
    toile = rng.choice(TOILES)
    n = 7
    for k in range(n):
        a, b = u - 1.42 + 2.84 * k / n, u - 1.42 + 2.84 * (k + 1) / n
        mat = toile if k % 2 == 0 else "VN_Toile_Blanche"
        arr, av = (v - sens * 0.7, Z0 + 2.62), (v + sens * 0.85, Z0 + 2.18)
        rep.plan(piece, [(a, arr[0], arr[1]), (b, arr[0], arr[1]), (b, av[0], av[1]), (a, av[0], av[1])], mat, dz=1)
        rep.plan(piece, [(a, arr[0], arr[1] - 0.03), (b, arr[0], arr[1] - 0.03), (b, av[0], av[1] - 0.03),
                         (a, av[0], av[1] - 0.03)], mat, dz=-1)
        rep.plan(piece, [(a, av[0], av[1]), (b, av[0], av[1]), (b, av[0], av[1] - 0.22), (a, av[0], av[1] - 0.22)], mat, dv=sens)


def arche(piece, rep, a, b, v, z_naissance, z_haut):
    """Entre deux poteaux (u = a et b) : l'arc surbaissé, son tympan et la traverse."""
    n = 10
    pts = []
    for k in range(n + 1):
        t = k / n
        pts.append((a + (b - a) * t, z_naissance + (z_haut - 0.45 - z_naissance) * math.sqrt(max(0.0, 1 - (2 * t - 1) ** 2))))
    for (u0, z0), (u1, z1) in zip(pts, pts[1:]):
        for dv in (-0.09, 0.09):
            s = 1 if dv > 0 else -1
            rep.plan(piece, [(u0, v + dv, z0), (u1, v + dv, z1), (u1, v + dv, z_haut), (u0, v + dv, z_haut)], "VN_Vert_Mobilier",
                     dv=s)
        rep.plan(piece, [(u0, v - 0.09, z0), (u1, v - 0.09, z1), (u1, v + 0.09, z1), (u0, v + 0.09, z0)], "VN_Vert_Mobilier",
                 dz=-1)
    rep.boite(piece, (a + b) / 2, v, z_haut, z_haut + 0.28, b - a, 0.3, "VN_Vert_Mobilier", dessous=True)


def halle(piece, rep, rng):
    L, l, nef = 30.0, 17.5, 7.5
    z_bas, z_haut_bas, z_clair, z_faite = Z0 + 5.2, Z0 + 6.9, Z0 + 8.8, Z0 + 12.0
    # le sol de la halle (pavés) et son liseré de pierre
    rep.boite(piece, 0, 0, Z0 - 0.05, Z0 + 0.012, 2 * L + 1.2, 2 * l + 1.2, "VN_Pierre_Monument")
    rep.boite(piece, 0, 0, Z0, Z0 + 0.022, 2 * L - 0.4, 2 * l - 0.4, "VN_Paves")
    travees = [-30 + 5 * k for k in range(13)]
    # poteaux : sur les deux façades, sur les deux files de la nef et aux pignons
    poteaux = [(u, v, z_bas) for u in travees for v in (-l, l)] + [(u, v, z_clair) for u in travees for v in (-nef, nef)]
    poteaux += [(u, v, z_bas + 0.35) for u in (-L, L) for v in (-12.5, 12.5)]
    for u, v, h in poteaux:
        rep.boite(piece, u, v, Z0, Z0 + 1.0, 0.55, 0.55, "VN_Pierre_Monument", dessus="VN_Pierre_Blanche")
        rep.boite(piece, u, v, Z0 + 1.0, h, 0.26, 0.26, "VN_Vert_Mobilier")
        rep.boite(piece, u, v, h - 0.35, h - 0.2, 0.46, 0.46, "VN_Vert_Mobilier", dessous=True)
    # façades longues : une arche par travée, un muret de pierre une travée sur deux (abris), les entrées ailleurs
    for s in (-1, 1):
        v = s * l
        for i, (a, b) in enumerate(zip(travees, travees[1:])):
            arche(piece, rep, a + 0.13, b - 0.13, v, Z0 + 3.3, z_bas - 0.28)
            if i in (0, 2, 9, 11):
                rep.boite(piece, (a + b) / 2, v, Z0, Z0 + 1.05, b - a - 0.55, 0.32, "VN_Pierre_Monument",
                          dessus="VN_Pierre_Blanche")
    # pignons : deux bas-côtés en arche, la nef ouverte en grand
    for s in (-1, 1):
        for a, b in ((-17.5, -12.5), (-12.5, -7.5), (7.5, 12.5), (12.5, 17.5)):
            rep.boite(piece, s * L, (a + b) / 2, z_bas - 0.28, z_bas, 0.3, b - a, "VN_Vert_Mobilier", dessous=True)
            rep.boite(piece, s * L, (a + b) / 2, z_bas - 0.9, z_bas - 0.28, 0.14, b - a, "VN_Vert_Mobilier", dessous=True)
        for v in (-4.0, 4.0):       # bornes : les voitures n'entrent pas
            rep.boite(piece, s * (L + 0.3), v, Z0, Z0 + 0.85, 0.28, 0.28, "VN_Metal_Fonce")
        for v in (-6.0, -2.0, 0.0, 2.0, 6.0):
            rep.boite(piece, s * (L + 0.3), v, Z0, Z0 + 0.85, 0.28, 0.28, "VN_Metal_Fonce")
        # le bandeau de l'enseigne, en travers de la nef
        rep.boite(piece, s * L, 0, Z0 + 5.6, Z0 + 8.2, 0.34, 2 * nef, "VN_Vert_Mobilier", dessous=True)
        rep.boite(piece, s * (L + 0.19), 0, Z0 + 5.95, Z0 + 7.85, 0.06, 12.4, "VN_Metal_Fonce")
        texte(piece, rep, "LES HALLES", 1.75, s * (L + 0.24), 0, Z0 + 6.9, cote_u=s)
    for s in (-1, 1):               # petites enseignes au milieu des longues façades
        rep.boite(piece, 0, s * (l + 0.2), z_bas - 1.1, z_bas - 0.35, 7.0, 0.12, "VN_Metal_Fonce", dessous=True)
        texte(piece, rep, "MARCHÉ COUVERT", 0.55, 0, s * (l + 0.27), z_bas - 0.72, cote_v=s)
    # toits des bas-côtés (en appentis), leur dessous en bois, leur gouttière
    for s in (-1, 1):
        bord, haut = s * (l + 0.85), s * nef
        rep.plan(piece, [(-L - 0.8, bord, z_bas + 0.25), (L + 0.8, bord, z_bas + 0.25), (L + 0.8, haut, z_haut_bas),
                         (-L - 0.8, haut, z_haut_bas)], "VN_T_Zinc", dz=1)
        rep.plan(piece, [(-L - 0.8, bord, z_bas + 0.13), (L + 0.8, bord, z_bas + 0.13), (L + 0.8, haut, z_haut_bas - 0.12),
                         (-L - 0.8, haut, z_haut_bas - 0.12)], "VN_Bois_Clair", dz=-1)
        rep.boite(piece, 0, bord, z_bas + 0.08, z_bas + 0.27, 2 * L + 1.6, 0.16, "VN_Vert_Mobilier", dessous=True)
        for u in (-L, L):           # le triangle de rive de l'appentis
            su = 1 if u > 0 else -1
            rep.plan(piece, [(u, s * l, z_bas), (u, haut, z_bas), (u, haut, z_haut_bas - 0.12)], "VN_Vert_Mobilier", du=su)
            rep.plan(piece, [(u - su * 0.05, s * l, z_bas), (u - su * 0.05, haut, z_bas), (u - su * 0.05, haut, z_haut_bas - 0.12)],
                     "VN_Vert_Mobilier", du=-su)
        # la verrière haute entre les deux toits
        rep.plan(piece, [(-L, haut, z_haut_bas), (L, haut, z_haut_bas), (L, haut, z_clair), (-L, haut, z_clair)], "VN_Verre", dv=s)
        rep.plan(piece, [(-L, haut - s * 0.05, z_haut_bas), (L, haut - s * 0.05, z_haut_bas), (L, haut - s * 0.05, z_clair),
                         (-L, haut - s * 0.05, z_clair)], "VN_Verre", dv=-s)
        for k in range(25):
            rep.boite(piece, -L + 2.5 * k, haut + s * 0.04, z_haut_bas - 0.05, z_clair, 0.12, 0.14, "VN_Vert_Mobilier")
        for z in (z_haut_bas, z_clair - 0.22):
            rep.boite(piece, 0, haut + s * 0.04, z, z + 0.22, 2 * L, 0.18, "VN_Vert_Mobilier", dessous=True)
    # le grand toit à deux pentes et son lanterneau
    for s in (-1, 1):
        bord = s * (nef + 0.75)
        rep.plan(piece, [(-L - 0.8, bord, z_clair), (L + 0.8, bord, z_clair), (L + 0.8, 0, z_faite), (-L - 0.8, 0, z_faite)],
                 "VN_T_Zinc", dz=1)
        rep.plan(piece, [(-L - 0.8, bord, z_clair - 0.14), (L + 0.8, bord, z_clair - 0.14), (L + 0.8, 0, z_faite - 0.14),
                         (-L - 0.8, 0, z_faite - 0.14)], "VN_Bois_Clair", dz=-1)
        rep.boite(piece, 0, bord, z_clair - 0.16, z_clair + 0.03, 2 * L + 1.6, 0.14, "VN_Vert_Mobilier", dessous=True)
        for k in range(17):         # joints debout du zinc
            u = -L + 3.75 * k
            rep.plan(piece, [(u - 0.05, bord, z_clair + 0.05), (u + 0.05, bord, z_clair + 0.05), (u + 0.05, 0, z_faite + 0.05),
                             (u - 0.05, 0, z_faite + 0.05)], "VN_Metal_Fonce", dz=1)
        rep.boite(piece, 0, s * 1.35, z_faite - 0.6, z_faite + 0.7, 40.0, 0.1, "VN_Verre")
        for k in range(17):
            rep.boite(piece, -20 + 2.5 * k, s * 1.4, z_faite - 0.6, z_faite + 0.7, 0.12, 0.12, "VN_Vert_Mobilier")
        rep.plan(piece, [(-20.3, s * 1.9, z_faite + 0.55), (20.3, s * 1.9, z_faite + 0.55), (20.3, 0, z_faite + 1.25),
                         (-20.3, 0, z_faite + 1.25)], "VN_T_Zinc", dz=1)
        rep.plan(piece, [(-20.3, s * 1.9, z_faite + 0.45), (20.3, s * 1.9, z_faite + 0.45), (20.3, 0, z_faite + 1.15),
                         (-20.3, 0, z_faite + 1.15)], "VN_Bois_Clair", dz=-1)
    for u in (-20.0, 20.0):
        su = 1 if u > 0 else -1
        rep.plan(piece, [(u, -1.4, z_faite - 0.6), (u, 1.4, z_faite - 0.6), (u, 1.4, z_faite + 0.7), (u, 0, z_faite + 1.2),
                         (u, -1.4, z_faite + 0.7)], "VN_Vert_Mobilier", du=su)
    # pignons vitrés et horloges
    for s in (-1, 1):
        u = s * L
        for su, uu in ((s, u), (-s, u - s * 0.05)):
            rep.plan(piece, [(uu, -nef - 0.6, z_clair - 0.6), (uu, nef + 0.6, z_clair - 0.6), (uu, nef + 0.6, z_clair),
                             (uu, 0, z_faite - 0.1), (uu, -nef - 0.6, z_clair)], "VN_Verre", du=su)
        for v in (-6.0, -4.0, -2.0, 2.0, 4.0, 6.0):
            h = z_clair + (z_faite - z_clair) * (1 - abs(v) / (nef + 0.75)) - 0.12
            rep.boite(piece, u + s * 0.04, v, z_clair - 0.6, h, 0.12, 0.12, "VN_Vert_Mobilier")
        rep.boite(piece, u + s * 0.04, 0, z_clair - 0.6, z_clair - 0.4, 0.16, 2 * nef + 1.2, "VN_Vert_Mobilier", dessous=True)
        n, r, zc = 24, 1.15, Z0 + 10.1
        cercle = [(r * math.cos(2 * math.pi * k / n), r * math.sin(2 * math.pi * k / n)) for k in range(n)]
        rep.plan(piece, [(u + s * 0.16, x, zc + y) for x, y in cercle], "VN_Creme", du=s)
        for (x0, y0), (x1, y1) in zip(cercle, cercle[1:] + cercle[:1]):
            rep.plan(piece, [(u + s * 0.17, x0, zc + y0), (u + s * 0.17, x1, zc + y1), (u + s * 0.17, x1 * 1.14, zc + y1 * 1.14),
                             (u + s * 0.17, x0 * 1.14, zc + y0 * 1.14)], "VN_Metal_Fonce", du=s)
        rep.plan(piece, [(u + s * 0.19, -0.05, zc), (u + s * 0.19, 0.05, zc), (u + s * 0.19, 0.03, zc + 0.9),
                         (u + s * 0.19, -0.03, zc + 0.9)], "VN_Metal_Fonce", du=s)
        rep.plan(piece, [(u + s * 0.2, 0, zc - 0.06), (u + s * 0.2, 0, zc + 0.06), (u + s * 0.2, s * 0.62, zc + 0.04),
                         (u + s * 0.2, s * 0.62, zc - 0.04)], "VN_Metal_Fonce", du=s)
    # la charpente : chevrons sous les toits, entraits en travers de la nef
    for k in range(21):
        u = -30.0 + 3.0 * k
        for s in (-1, 1):
            for bord, z0, haut, z1 in ((s * (nef + 0.7), z_clair - 0.2, 0.0, z_faite - 0.22),
                                       (s * (l + 0.8), z_bas + 0.08, s * nef, z_haut_bas - 0.18)):
                rep.plan(piece, [(u - 0.07, bord, z0), (u + 0.07, bord, z0), (u + 0.07, haut, z1), (u - 0.07, haut, z1)],
                         "VN_Bois", dz=-1)
                for du in (-0.07, 0.07):
                    rep.plan(piece, [(u + du, bord, z0), (u + du, haut, z1), (u + du, haut, z1 + 0.16), (u + du, bord, z0 + 0.16)],
                             "VN_Bois", du=1 if du > 0 else -1)
        if k % 2 == 0:
            rep.boite(piece, u, 0, z_clair - 0.36, z_clair - 0.2, 0.14, 2 * nef, "VN_Vert_Mobilier", dessous=True)
            rep.boite(piece, u, 0, z_clair - 0.2, z_faite - 0.25, 0.1, 0.1, "VN_Vert_Mobilier")

    # suspensions de la nef et des bas-côtés
    for u in (-25, -15, -5, 5, 15, 25):
        rep.boite(piece, u, 0, Z0 + 6.3, z_faite - 0.3, 0.03, 0.03, "VN_Metal_Fonce")
        rep.boite(piece, u, 0, Z0 + 6.05, Z0 + 6.3, 0.6, 0.6, "VN_Vert_Mobilier", dessous=True)
        rep.boite(piece, u, 0, Z0 + 5.98, Z0 + 6.04, 0.4, 0.4, "VN_Lumiere", dessous=True)
        for v in (-12.5, 12.5):
            rep.boite(piece, u, v, Z0 + 4.45, Z0 + 4.7, 0.45, 0.45, "VN_Vert_Mobilier", dessous=True)
            rep.boite(piece, u, v, Z0 + 4.38, Z0 + 4.44, 0.3, 0.3, "VN_Lumiere", dessous=True)
            rep.boite(piece, u, v, Z0 + 4.7, Z0 + 5.8, 0.03, 0.03, "VN_Metal_Fonce")
    # les étals : deux rangées par bas-côté, des îlots dans la nef (le milieu reste libre)
    for u in (-26.5, -21.5, -16.5, -11.5, -6.5, 6.5, 11.5, 16.5, 21.5, 26.5):
        for v in (-14.2, 14.2):
            etal(piece, rep, u, v, -1 if v > 0 else 1, rng)
        for v in (-9.6, 9.6):
            if int(abs(u)) % 10 == 1:
                etal(piece, rep, u, v, 1 if v > 0 else -1, rng, toit=False)
    for u in (-20.0, -10.0, 10.0, 20.0):
        etal(piece, rep, u, -1.0, -1, rng)
        etal(piece, rep, u, 1.0, 1, rng)
        for du, dv in ((-1.85, -0.3), (-1.95, 0.42), (1.9, 0.1)):
            tonneau(piece, *rep.xy(u + du, dv), Z0)
    # derrière les deux distributeurs (façade +v, u = ±14,5) : un pan de pierre pour les adosser
    for u in (-14.5, 14.5):
        rep.boite(piece, u, l + 0.12, Z0, Z0 + 2.7, 2.6, 0.5, "VN_Pierre_Monument", dessus="VN_Pierre_Blanche")
        rep.boite(piece, u, l + 0.12, Z0 + 2.7, Z0 + 2.86, 2.8, 0.62, "VN_Pierre_Blanche")


# ---------------------------------------------------------------- la place et les cours

class Sol:
    """Où l'on peut poser quelque chose : hors des immeubles, des rues, du marché et de ce qui est déjà là."""

    def __init__(self, plan, contours, marche):
        self.contours = [(c, (min(p[0] for p in c), min(p[1] for p in c), max(p[0] for p in c), max(p[1] for p in c)))
                         for c in contours]
        self.marche = marche
        self.segments = [(a, b, t.type.chaussee / 2) for t in plan.troncons if t.niveau in ("SOL", "PONT")
                         for a, b in zip(t.points, t.points[1:])]
        self.objets = []
        for nom, chemin in (("arbres", os.path.join(P.SORTIE, "blender", "arbres.csv")),
                            ("mobilier", os.path.join(P.DATA, "Mobilier_VilleNeuve.csv")),
                            ("distributeurs", os.path.join(P.DATA, "Distributeurs_VilleNeuve.csv"))):
            with open(chemin, encoding="utf-8-sig", newline="") as f:
                for r in csv.DictReader(f):
                    self.objets.append((float(r["x_m"]), float(r["y_m"]), 3.0 if nom == "arbres" else 1.4))

    def dans_immeuble(self, p, marge):
        for c, (x0, y0, x1, y1) in self.contours:
            if x0 - marge <= p[0] <= x1 + marge and y0 - marge <= p[1] <= y1 + marge:
                if P.dans_polygone(p, c):
                    return True
                if marge and any(P.distance_segment(p, a, b)[0] < marge for a, b in zip(c, c[1:] + c[:1])):
                    return True
        return False

    def dans_marche(self, p, marge):
        dx, dy = p[0] - self.marche.c[0], p[1] - self.marche.c[1]
        v, u = dx * self.marche.f[0] + dy * self.marche.f[1], dx * self.marche.a[0] + dy * self.marche.a[1]
        return abs(u) < 30 + marge and abs(v) < 17.5 + marge

    def libre(self, p, marge=2.0, rue=6.0, objets=True):
        if self.dans_marche(p, marge) or self.dans_immeuble(p, marge):
            return False
        for a, b, demi in self.segments:
            if abs(a[0] - p[0]) < 80 and abs(a[1] - p[1]) < 80 and P.distance_segment(p, a, b)[0] < demi + rue:
                return False
        return not objets or all(math.hypot(p[0] - x, p[1] - y) > r for x, y, r in self.objets)

    def rect_libre(self, rep, u, v, lu, lv, marge=1.0, rue=6.0):
        nu, nv = max(1, int(lu // 1.5)), max(1, int(lv // 1.5))
        return all(self.libre(rep.xy(u - lu / 2 + lu * i / nu, v - lv / 2 + lv * j / nv), marge, rue)
                   for i in range(nu + 1) for j in range(nv + 1))

    def enferme(self, p, portee=60.0):
        """Une cour : des immeubles dans au moins six des huit directions."""
        n = 0
        for k in range(8):
            a = math.pi * k / 4 + 0.2
            d = 3.0
            while d < portee:
                if self.dans_immeuble((p[0] + d * math.cos(a), p[1] + d * math.sin(a)), 0):
                    n += 1
                    break
                d += 3.0
        return n >= 6


def jardiniere(piece, rep, u, v, rng, buissons):
    rep.boite(piece, u, v, Z0, Z0 + 0.6, 1.8, 0.7, "VN_Pierre_Monument", dessus="VN_Terreau")
    for k in (-1, 0, 1):
        buissons.append((rep.xy(u + 0.55 * k, v), Z0 + 0.55, rng.uniform(0.45, 0.65)))


def place(piece, plan, sol, marche, rng, arbres, bancs, buissons):
    # le parvis du marché : étals dehors le long des façades, arbres en files, bancs entre les arbres, jardinières aux angles
    for v in (-22.5, 22.5):
        for u in (-25.0, -20.0, -9.0, -4.0, 4.0, 9.0, 20.0, 25.0):
            if sol.rect_libre(marche, u, v, 3.4, 3.0, 0.5, 4.5):
                etal(piece, marche, u, v, 1 if v > 0 else -1, rng)
    for v in (-28.5, 28.5):
        for k, u in enumerate(range(-36, 37, 8)):
            if sol.libre(marche.xy(u, v), 3.5, 5.0):
                arbres.append(marche.xy(u, v))
            if k < 9 and sol.rect_libre(marche, u + 4, v, 2.4, 1.0, 1.0, 5.0):
                bancs.append((marche.xy(u + 4, v), 90.0 if v < 0 else -90.0))
    for u in (-37.5, 37.5):
        for k, v in enumerate(range(-20, 21, 8)):
            if sol.libre(marche.xy(u, v), 3.5, 5.0):
                arbres.append(marche.xy(u, v))
    for u in (-32.5, 32.5):
        for v in (-20.0, -10.0, 10.0, 20.0):
            if sol.rect_libre(marche, u, v, 2.0, 1.0, 0.6, 4.5):
                jardiniere(piece, marche, u, v, rng, buissons)
    # les cours : un jardin d'un seul tenant par îlot, coupé d'allées, là où l'on est entouré d'immeubles
    return jardins(piece, plan, sol, marche, rng, arbres, bancs, buissons)


PAS_JARDIN = 2.0


def massif(piece, x, y, fleur, rng):
    """Un massif : de la terre au contour irrégulier, des touffes de feuilles et de petites fleurs."""
    rayons = [rng.uniform(0.65, 0.95) for _ in range(11)]
    piece.prisme([(x + r * math.cos(2 * math.pi * k / 11), y + r * math.sin(2 * math.pi * k / 11)) for k, r in enumerate(rayons)],
                 Z0 + 0.08, Z0 + 0.13, "VN_Terreau")
    for n, rayon, z, mat in ((26, (0.07, 0.13), 0.16, "VN_Feuillage"), (40, (0.028, 0.05), 0.27, fleur)):
        for _ in range(n):
            a, r = rng.uniform(0, 2 * math.pi), 0.66 * math.sqrt(rng.random())
            g = rng.uniform(*rayon)
            boule(piece, x + r * math.cos(a), y + r * math.sin(a), Z0 + z + rng.uniform(-0.02, 0.05), g, mat, h=g * 0.7)


def allees(a, b, rng):
    """Les rangées d'allées : à intervalles inégaux (5 à 11 cases), pour que les jardins ne fassent pas un damier."""
    sortie, i = [], a + rng.randint(1, 4)
    while i <= b:
        sortie.append(i)
        i += rng.randint(5, 11)
    return sortie


def jardins(piece, plan, sol, marche, rng, arbres, bancs, buissons):
    """Cases de 2 m : vertes loin des murs et des rues, coupées d'allées de 2 m ; bordure de pierre au pourtour."""
    quartiers = [q["poly"] for q in plan.quartiers if q["Name"] in ("HALLES", "SQUARE_4")]
    contours = [c for c, _ in sol.contours]
    i0, i1 = int(min(p[0] for c in contours for p in c) // PAS_JARDIN), int(max(p[0] for c in contours for p in c) // PAS_JARDIN)
    j0, j1 = int(min(p[1] for c in contours for p in c) // PAS_JARDIN), int(max(p[1] for c in contours for p in c) // PAS_JARDIN)
    ai, aj = allees(i0, i1, rng), allees(j0, j1, rng)
    vert = set()
    for i in range(i0, i1 + 1):
        for j in range(j0, j1 + 1):
            p = ((i + 0.5) * PAS_JARDIN, (j + 0.5) * PAS_JARDIN)
            if i in ai or j in aj or math.hypot(p[0] - marche.c[0], p[1] - marche.c[1]) <= 45:
                continue
            if (any(P.dans_polygone(p, q) for q in quartiers) and sol.libre(p, 3.0, 4.5, False) and sol.enferme(p)):
                vert.add((i, j))
    # les lambeaux (moins de 6 cases d'un tenant dans leur carreau) restent dallés
    carreaux = {}
    for i, j in sorted(vert):
        carreaux.setdefault((bisect.bisect(ai, i), bisect.bisect(aj, j)), []).append((i, j))
    carreaux = {k: c for k, c in carreaux.items() if len(c) >= 6}
    vert = {c for cases in carreaux.values() for c in cases}
    h = PAS_JARDIN / 2
    for i, j in sorted(vert):
        x, y = (i + 0.5) * PAS_JARDIN, (j + 0.5) * PAS_JARDIN
        piece.face([(x - h, y - h, Z0 + 0.1), (x + h, y - h, Z0 + 0.1), (x + h, y + h, Z0 + 0.1), (x - h, y + h, Z0 + 0.1)],
                   "VN_Herbe_Ville", (0, 0, 1))
        for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            if (i + di, j + dj) not in vert:
                cx, cy = x + di * h, y + dj * h
                lx, ly = (0.22, PAS_JARDIN + 0.22) if di else (PAS_JARDIN + 0.22, 0.22)
                piece.prisme([(cx - lx / 2, cy - ly / 2), (cx + lx / 2, cy - ly / 2), (cx + lx / 2, cy + ly / 2),
                              (cx - lx / 2, cy + ly / 2)], Z0 - 0.02, Z0 + 0.19, "VN_Pierre_Monument", dessus="VN_Pierre_Blanche")
    # massifs en bordure, fleurs, arbres ; un banc au bord de l'allée
    nb = 0
    for i, j in sorted(vert):
        x, y = (i + 0.5) * PAS_JARDIN, (j + 0.5) * PAS_JARDIN
        bord = any((i + di, j + dj) not in vert for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        if bord and rng.random() < 0.3:
            for _ in range(rng.randint(2, 3)):
                buissons.append(((x + rng.uniform(-0.5, 0.5), y + rng.uniform(-0.5, 0.5)), Z0 + 0.05, rng.uniform(0.45, 1.0)))
        elif rng.random() < 0.08:
            fleur = rng.choice(["VN_Fleur_Rose", "VN_Fleur_Blanche", "VN_Fleur_Jaune", "VN_Fleur_Fuchsia"])
            massif(piece, x, y, fleur, rng)
    for cases in carreaux.values():
        coeur = [(i, j) for i, j in cases
                 if all((i + di, j + dj) in vert for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)))]
        plantes = []
        for i, j in rng.sample(coeur, len(coeur)):
            p = ((i + 0.5) * PAS_JARDIN + rng.uniform(-0.8, 0.8), (j + 0.5) * PAS_JARDIN + rng.uniform(-0.8, 0.8))
            if len(plantes) < 1 + len(cases) // 24 and sol.libre(p, 3.5, 4.5) and all(math.dist(p, q) > 6.0 for q in plantes):
                plantes.append(p)
        arbres.extend(plantes)
        nb += len(plantes)
        i, j = min(cases, key=lambda c: (c[0], abs(c[1] - sum(k for _, k in cases) / len(cases))))
        p = ((i - 0.5) * PAS_JARDIN, (j + 0.5) * PAS_JARDIN)
        if i - 1 in ai and sol.libre(p, 1.2, 4.5):
            bancs.append((p, -90.0 - marche_lacet(marche)))
    print(f"jardins : {len(vert)} cases ({len(vert) * 4} m2), {len(carreaux)} carrés, {nb} arbres")
    if carreaux:
        # la plus belle vue : d'un coin du plus grand carré, vers son milieu
        cases = max(carreaux.values(), key=len)
        mx = sum(i + 0.5 for i, _ in cases) / len(cases) * PAS_JARDIN
        my = sum(j + 0.5 for _, j in cases) / len(cases) * PAS_JARDIN
        ci, cj = min(cases, key=lambda c: c[0] + c[1])
        with open(os.path.join(SORTIE, "vue_cour.json"), "w", encoding="utf-8") as f:
            json.dump({"de": [ci * PAS_JARDIN - 1.0, cj * PAS_JARDIN - 1.0], "vers": [mx, my]}, f)
    return len(vert)


def marche_lacet(marche):
    return math.degrees(math.atan2(marche.f[1], marche.f[0]))


# ---------------------------------------------------------------- les enseignes des boutiques

METIERS = ("BOULANGERIE", "PHARMACIE", "TABAC PRESSE", "CAFÉ", "BOUCHERIE", "FLEURISTE", "LIBRAIRIE", "ÉPICERIE", "COIFFEUR",
           "FROMAGERIE", "CORDONNERIE", "OPTIQUE", "PRIMEURS", "BAZAR", "PÂTISSERIE", "LAVERIE", "QUINCAILLERIE", "POISSONNERIE",
           "MERCERIE", "BISTROT", "TRAITEUR", "PAPETERIE")
FONDS = (("VN_Vert_Mobilier", "VN_Creme"), ("VN_Toile_Rouge", "VN_Creme"), ("VN_Metal_Fonce", "VN_Creme"),
         ("VN_Bois_Pile", "VN_Creme"), ("VN_Creme", "VN_Metal_Fonce"), ("VN_Pierre_Blanche", "VN_Vert_Mobilier"))


def enseignes(piece, plan, rng, dedans, dur, terrasses, sol):
    """Une enseigne par boutique (boutiques_plan.py), sa pièce derrière la vitrine (salles.py) et une terrasse devant les cafés."""
    hasard = random.Random(2814)                    # les intérieurs n'ont pas à changer les enseignes
    with open(os.path.join(P.RACINE, "Saved", "Claude", "TM3", "blender", "boutiques.json"), encoding="utf-8") as f:
        d = json.load(f)
    for b in d["halls"]:
        SA.salle(dedans, dur, b, hasard, boule, Repere)
    nb = 0
    for b in d["boutiques"]:
        if b.get("fournil") or b.get("absorbee"):          # DA5 : blender/fournil_blocs.py ; les tirages restent les mêmes
            SA.salle(Piece(), Piece(), b, hasard, boule, Repere)
            rng.choice(FONDS)
            continue
        SA.salle(dedans, dur, b, hasard, boule, Repere)
        nom, (x0, y0), (x1, y1), (nx, ny) = b["metier"], b["p0"], b["p1"], b["n"]
        angle = math.degrees(math.atan2(ny, nx))
        large = math.hypot(x1 - x0, y1 - y0) - 0.3
        rep = Repere((x0 + x1) / 2, (y0 + y1) / 2, angle)
        if nom in B.TERRASSES:
            for k, t in enumerate(b["travees"]):
                ux, uy = b["u"]
                ici = Repere(t["x"] + ux * t["l"] / 2, t["y"] + uy * t["l"] / 2, angle)
                centre = (ici.c[0] - x0) * ux + (ici.c[1] - y0) * uy
                if b.get("ouverte") and abs(centre - b["porte"]) < 0.5:
                    continue                                # pas de table devant la porte
                if not all(sol.libre(ici.xy(du, 1.05), 0.2, 1.2) for du in (-0.9, 0.0, 0.9)):
                    continue
                B.table(terrasses, ici, 0.0, 1.05, b["z"])
                B.chaise(terrasses, ici, -0.58, 1.05, b["z"], -1)
                B.chaise(terrasses, ici, 0.58, 1.05, b["z"], 1)
                if k == 0 and sol.libre(ici.xy(1.25, 1.35), 0.6, 1.6):
                    B.parasol(terrasses, ici, 1.25, 1.35, b["z"])
        fond, lettres = rng.choice(FONDS)
        zc = b["z"] + 3.99                                  # le milieu du bandeau
        rep.boite(piece, 0, 0.07, zc - 0.26, zc + 0.26, large, 0.04, fond, dessous=True)
        taille = min(0.36, (large - 0.3) / (0.68 * len(nom)))
        texte(piece, rep, nom, taille, 0, 0.096, zc, cote_v=1, mat=lettres)
        nb += 1
    return nb


# ---------------------------------------------------------------- le barrage du bord de carte

def barrage(piece, rng):
    x, y0, y1, bas, haut = 369.8, 44.0, 184.0, -9.0, 30.2
    rep = Repere(x, (y0 + y1) / 2, 180.0)          # v vers l'ouest (vers la ville), u le long
    demi = (y1 - y0) / 2
    rep.boite(piece, 0, 0.3, bas, haut, 2 * demi, 0.6, "VN_Beton")
    for k in range(int(2 * demi // 11) + 1):       # contreforts, plus larges en bas
        u = -demi + 4.0 + 11.0 * k
        if abs(u) < 19 or u > demi - 2:
            continue
        for i, (z0, z1, sail) in enumerate(((bas, 4.0, 4.2), (4.0, 16.0, 2.9), (16.0, haut - 1.6, 1.7))):
            rep.boite(piece, u, 0.6 + sail / 2, z0, z1, 2.6 - 0.3 * i, sail, "VN_Beton", dessus="VN_Pierre_Quai")
    for z in (2.0, 9.0, 16.0, 23.0):               # joints de coulée
        rep.boite(piece, 0, 0.66, z, z + 0.22, 2 * demi, 0.12, "VN_Pierre_Quai", dessous=True)
    # le couronnement : corniche, chemin de crête et garde-corps
    rep.boite(piece, 0, 1.1, haut - 1.6, haut - 0.6, 2 * demi, 1.8, "VN_Pierre_Quai", dessous=True)
    rep.boite(piece, 0, 0.9, haut - 0.6, haut, 2 * demi, 2.4, "VN_Beton", dessus="VN_Dalle_Grise", dessous=True)
    rep.boite(piece, 0, 2.0, haut + 1.0, haut + 1.15, 2 * demi, 0.16, "VN_Garde_Corps", dessous=True)
    for k in range(int(2 * demi // 2.4) + 1):
        rep.boite(piece, -demi + 2.4 * k, 2.0, haut, haut + 1.0, 0.12, 0.12, "VN_Garde_Corps")
    # trois vannes et leurs chutes d'eau
    for u in (-10.5, 0.0, 10.5):
        rep.boite(piece, u, 0.75, 19.0, 26.0, 7.4, 0.3, "VN_Metal_Fonce")
        for du in (-4.1, 4.1):
            rep.boite(piece, u + du, 1.6, bas, haut - 1.6, 1.0, 2.0, "VN_Pierre_Quai")
        rep.boite(piece, u, 1.2, 25.4, 26.2, 7.2, 0.5, "VN_Vert_Mobilier", dessous=True)
        profil = [(19.6, 0.95), (17.0, 2.4), (11.0, 3.6), (3.0, 4.4), (-6.2, 5.2)]
        for (z0, v0), (z1, v1) in zip(profil, profil[1:]):
            rep.plan(piece, [(u - 3.3, v0, z0), (u + 3.3, v0, z0), (u + 3.3, v1, z1), (u - 3.3, v1, z1)], "VN_Eau", dv=1, dz=0.5)
            for _ in range(7):                     # filets d'écume
                a = u + rng.uniform(-3.1, 2.7)
                lg = rng.uniform(0.15, 0.4)
                rep.plan(piece, [(a, v0 + 0.06, z0), (a + lg, v0 + 0.06, z0), (a + lg, v1 + 0.06, z1), (a, v1 + 0.06, z1)],
                         "VN_Ecume", dv=1, dz=0.5)
        for _ in range(26):                        # bouillons au pied
            a, b, r = u + rng.uniform(-3.8, 3.8), rng.uniform(5.0, 7.6), rng.uniform(0.35, 1.0)
            rep.boite(piece, a, b, -6.3, -5.9 + rng.uniform(0, 0.35), r, r, "VN_Ecume")
    # deux tours de manoeuvre
    for u in (-19.5, 19.5):
        rep.boite(piece, u, 2.0, bas, haut + 4.5, 5.0, 4.0, "VN_Beton")
        for z in (haut + 1.6, haut - 6.0, haut - 14.0):
            for du in (-1.2, 1.2):
                rep.boite(piece, u + du, 4.04, z, z + 2.0, 1.1, 0.1, "VN_Metal_Fonce", dessous=True)
        rep.boite(piece, u, 2.0, haut + 4.5, haut + 5.1, 5.8, 4.8, "VN_Pierre_Quai", dessous=True)
        for s in (-1, 1):
            rep.plan(piece, [(u - 2.9, 2.0 + s * 2.4, haut + 5.1), (u + 2.9, 2.0 + s * 2.4, haut + 5.1),
                             (u + 2.9, 2.0, haut + 7.2), (u - 2.9, 2.0, haut + 7.2)], "VN_T_Zinc", dv=s * 0.6, dz=1)
            rep.plan(piece, [(u + s * 2.9, -0.4, haut + 5.1), (u + s * 2.9, 4.4, haut + 5.1), (u + s * 2.9, 2.0, haut + 7.2)],
                     "VN_Beton", du=s)


# ---------------------------------------------------------------- tout

def verre_casse(eclat, dents, rng):
    """Le verre cassé (CasseMonde.cpp) : un éclat triangulaire d'un mètre (1 cm d'épaisseur) et, pour une vitre d'un mètre sur un
    mètre, les dents qui restent au cadre ; tout dans le plan YZ, centré, mis à l'échelle par le jeu."""
    coins = ((-0.5, -0.36), (0.46, -0.2), (0.06, 0.5))
    for x in (-0.005, 0.005):
        eclat.face([(x, y, z) for y, z in coins], "VN_Verre_Eclat", (x, 0, 0))
    for (y0, z0), (y1, z1) in zip(coins, coins[1:] + coins[:1]):
        eclat.face([(-0.005, y0, z0), (-0.005, y1, z1), (0.005, y1, z1), (0.005, y0, z0)], "VN_Verre_Eclat",
                   (0, (y0 + y1) / 2, (z0 + z1) / 2))
    # les quatre bords : (départ, sens le long, sens vers le milieu, profondeurs)
    for dep, long_, dedans, mini, maxi in (((-0.5, -0.5), (1, 0), (0, 1), 0.015, 0.085), ((-0.5, 0.5), (1, 0), (0, -1), 0.02, 0.11),
                                           ((-0.5, -0.5), (0, 1), (1, 0), 0.02, 0.09), ((0.5, -0.5), (0, 1), (-1, 0), 0.02, 0.09)):
        u = 0.0
        while u < 0.99:
            large = min(rng.uniform(0.07, 0.2), 1.0 - u)
            prof, pointe = rng.uniform(mini, maxi), u + large * rng.uniform(0.15, 0.85)
            pts = [(u, 0.0), (u + large, 0.0), (pointe, prof)]
            dents.face([(0.0, dep[0] + long_[0] * a + dedans[0] * b, dep[1] + long_[1] * a + dedans[1] * b) for a, b in pts],
                       "VN_Verre_Eclat", (1, 0, 0))
            u += large


def main():
    C.scene_vide()
    plan = P.Plan()
    plan.analyser()
    with open(os.path.join(P.DATA, "Lieux_VilleNeuve.csv"), encoding="utf-8-sig", newline="") as f:
        lieu = next(r for r in csv.DictReader(f) if r["Name"] == MARCHE)
    marche = Repere(float(lieu["x_m"]), float(lieu["y_m"]), float(lieu["lacet_deg"]))
    with open(os.path.join(SORTIE, "halles.json"), encoding="utf-8") as f:
        contours = [[tuple(p) for p in c] for c in json.load(f)["contours"]]
    rng = random.Random(2812)
    coll = C.collection("DA2")
    pieces = {"VN_Marche": Piece(), "VN_Place_Halles": Piece(), "VN_Barrage_Amont": Piece(), "VN_Enseignes": Piece(),
              "VN_Boutiques": Piece(), "VN_Salles": Piece(), "VN_Terrasses": Piece(),
              "VN_Balcons": Piece(), "VN_Pistes": Piece()}
    halle(pieces["VN_Marche"], marche, rng)
    arbres, bancs, buissons = [], [], []
    nb = place(pieces["VN_Place_Halles"], plan, Sol(plan, contours, marche), marche, rng, arbres, bancs, buissons)
    barrage(pieces["VN_Barrage_Amont"], rng)
    nb_e = enseignes(pieces["VN_Enseignes"], plan, random.Random(2813), pieces["VN_Boutiques"], pieces["VN_Salles"],
                     pieces["VN_Terrasses"],
                     Sol(plan, contours, marche))
    print(f"enseignes : {nb_e}")
    print(f"façades : {BA.balcons(pieces['VN_Balcons'], Repere, buissons)}")
    print(f"marquages : {BA.marquages(pieces['VN_Pistes'], plan)} tronçons de 2 m")
    espaces = []                                       # moins d'arbres (créateur, 28/12) : un tous les 14 m au plus
    for p in arbres:
        if all(math.hypot(p[0] - q[0], p[1] - q[1]) >= 14.0 for q in espaces):
            espaces.append(p)
    arbres = espaces
    pieces["VN_Verre_Eclat"], pieces["VN_Verre_Dents"] = Piece(), Piece()
    verre_casse(pieces["VN_Verre_Eclat"], pieces["VN_Verre_Dents"], random.Random(2817))
    os.makedirs(os.path.join(SORTIE, "fbx"), exist_ok=True)
    for nom, piece in pieces.items():
        for n in piece.noms:        # seuls les noms comptent : Unreal pose ses matières MI_<nom>
            C.MATIERES.setdefault(n, ("#8C8C8C", 0.8, 0.0))
        ob = piece.objet(nom, coll)
        C.exporter_fbx([ob], os.path.join(SORTIE, "fbx", nom + ".fbx"))
        print(f"{nom} : {len(piece.f)} faces, matières {piece.noms}")
    with open(os.path.join(SORTIE, "place.json"), "w", encoding="utf-8") as f:
        json.dump({"arbres": [[round(x, 2), round(y, 2), round(rng.uniform(0, 360), 1), round(rng.uniform(0.62, 0.86), 2)]
                              for x, y in arbres],
                   "bancs": [[round(p[0], 2), round(p[1], 2), round(marche_lacet(marche) + d, 1)] for p, d in bancs],
                   "buissons": [[round(p[0], 2), round(p[1], 2), round(z, 2), round(rng.uniform(0, 360), 1), round(h, 2)]
                                for p, z, h in buissons],
                   "z": Z0}, f)
    print(f"cours et parvis : {nb} cases d'herbe, {len(arbres)} arbres, {len(bancs)} bancs, {len(buissons)} buissons")
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if "--apercu" in args:
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(args[args.index("--apercu") + 1], "marche.blend"))


if __name__ == "__main__":
    main()
