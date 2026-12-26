"""TG1F : les formes de la cathédrale (Blender) : murs percés d'arcs brisés, moulures balayées, pièces tournées, voûtes, toits, escaliers.

Repère du lieu, le même que dans le jeu (Unreal) : x vers la façade, y vers la droite en regardant dehors, z vers le haut, en mètres,
origine au sol de la crypte. Blender a l'autre main : `Piece.objet` retourne y (et l'ordre des coins) ; l'import d'Unreal le remet.
UV0 en mètres (projection en boîte) sauf pour les images (vitraux, tentures : de 0 à 1). Couleur des sommets : teinte peinte (valeurs
d'écran), alpha : rugosité. Une matière par genre (MATIERES)."""
import math

import bpy
from mathutils import Matrix, Vector
from mathutils.geometry import tessellate_polygon

MATIERES = ["Pierre", "Lisse", "Ardoise", "Sol", "Bois", "Uni", "Vitrail", "Rose", "Medaillon", "Tenture", "Lueur"]
MIEL, CLAIRE, OMBREE = (0.93, 0.825, 0.645), (0.97, 0.895, 0.76), (0.82, 0.73, 0.58)
OR, FER, BRONZE, ROUGE, BLEU = (0.95, 0.70, 0.25), (0.10, 0.10, 0.12), (0.55, 0.40, 0.22), (0.55, 0.06, 0.08), (0.10, 0.17, 0.40)
CHENE, CIRE, FEU = (0.40, 0.275, 0.175), (0.95, 0.90, 0.78), (1.0, 0.66, 0.28)


class Piece:
    def __init__(self, nom, collision=True):
        self.nom, self.collision = nom, collision
        self.v, self.f, self.m, self.c, self.uv, self.lisse = [], [], [], [], [], []

    # ------------------------------------------------------------ de base
    def faces(self, verts, faces, mat, c, rug=0.85, uv=None, lisse=False):
        k = len(self.v)
        self.v += [tuple(p) for p in verts]
        for i, f in enumerate(faces):
            self.f.append([k + j for j in f])
            self.m.append(MATIERES.index(mat))
            self.c.append(tuple(c) + (rug,))
            self.uv.append(uv[i] if uv else None)
            self.lisse.append(lisse)

    def boite(self, x0, y0, z0, x1, y1, z1, mat="Lisse", c=CLAIRE, rug=0.85, M=None, sans=""):
        x0, x1, y0, y1, z0, z1 = min(x0, x1), max(x0, x1), min(y0, y1), max(y0, y1), min(z0, z1), max(z0, z1)
        p = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
        # normales vers le dehors dans le repère direct (x, y, z)
        f = dict(b=(0, 3, 2, 1), h=(4, 5, 6, 7), a=(0, 1, 5, 4), d=(1, 2, 6, 5), r=(2, 3, 7, 6), g=(3, 0, 4, 7))
        if M is not None:
            p = [M @ Vector(q) for q in p]
        self.faces(p, [f[k] for k in f if k not in sans], mat, c, rug)

    def plaque(self, contour, trous, ep, M, mat="Pierre", c=MIEL, rug=0.9, dos=True, chant=None, uvw=None, cdos=None):
        """Plaque percée : contour et trous en (u, w) ; M place (u, profondeur, w), la face avant à la profondeur 0, le dos à `ep`."""
        def sens(poly, direct):
            a = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(poly, poly[1:] + poly[:1]))
            return poly if (a > 0) == direct else poly[::-1]
        boucles = [sens(list(contour), True)] + [sens(list(t), False) for t in trous]
        plats = [p for b in boucles for p in b]
        tri = tessellate_polygon([[Vector((p[0], p[1], 0.0)) for p in b] for b in boucles])
        n = len(plats)
        verts = [M @ Vector((p[0], 0.0, p[1])) for p in plats] + [M @ Vector((p[0], ep, p[1])) for p in plats]
        direct = M.to_3x3().determinant() > 0
        avant, arriere = [], []
        for t in tri:
            a, b, d = (plats[i] for i in t)
            s = (b[0] - a[0]) * (d[1] - a[1]) - (d[0] - a[0]) * (b[1] - a[1])
            if abs(s) < 1e-9:
                continue
            t = tuple(t) if (s > 0) == direct else tuple(t)[::-1]      # (u, w) direct : la normale va vers -profondeur
            avant.append(t)
            arriere.append(tuple(i + n for i in t[::-1]))
        uvs = [[uvw(*plats[i]) for i in t] for t in avant] if uvw else None
        self.faces(verts, avant, mat, c, rug, uv=uvs)
        if dos:
            self.faces(verts, arriere, mat, cdos or c, rug, uv=[[uvw(*plats[i - n]) for i in t] for t in arriere] if uvw else None)
        if ep:
            cote, k = [], 0
            for b in boucles:
                for i in range(len(b)):
                    a, d = k + i, k + (i + 1) % len(b)
                    q = (a, a + n, d + n, d)
                    cote.append(q if direct else q[::-1])
                k += len(b)
            self.faces(verts, cote, chant or mat, c, rug)

    def balayage(self, chemin, section, mat="Lisse", c=CLAIRE, rug=0.8, ferme=False, haut=(0, 0, 1), lisse=True):
        """Section fermée (a : le long de `haut` × tangente, b : le long de `haut`) glissée le long d'un chemin."""
        P, H = [Vector(p) for p in chemin], Vector(haut).normalized()
        n, k, verts = len(P), len(section), []
        for i in range(n):
            a = P[i - 1] if (i or ferme) else P[0]
            b = P[(i + 1) % n] if (i < n - 1 or ferme) else P[-1]
            t1, t2 = (P[i] - a), (b - P[i])
            t1 = t1.normalized() if t1.length > 1e-6 else t2.normalized()
            t2 = t2.normalized() if t2.length > 1e-6 else t1
            t = (t1 + t2).normalized() if (t1 + t2).length > 1e-6 else t1
            cote = H.cross(t)
            cote = cote.normalized() if cote.length > 1e-5 else Vector((1, 0, 0))
            h = t.cross(cote).normalized()
            e = 1.0 / max(0.45, t.dot(t1))                  # onglet : la moulure garde sa largeur dans les angles
            verts += [P[i] + cote * s[0] * e + h * s[1] for s in section]
        aire = sum(s[0] * q[1] - q[0] * s[1] for s, q in zip(section, section[1:] + section[:1]))
        fs = []
        for i in range(n if ferme else n - 1):
            for j in range(k):
                q = (i * k + j, i * k + (j + 1) % k, ((i + 1) % n) * k + (j + 1) % k, ((i + 1) % n) * k + j)
                fs.append(q if aire > 0 else q[::-1])
        if not ferme:
            a, b = tuple(range(k)), tuple((n - 1) * k + j for j in range(k))
            fs += [a[::-1], b] if aire > 0 else [a, b[::-1]]
        self.faces(verts, fs, mat, c, rug, lisse=lisse)

    def tour(self, x, y, z, profil, n=16, mat="Lisse", c=CLAIRE, rug=0.8, lisse=True, tourne=0.0, ex=1.0, ey=1.0):
        """Pièce tournée : profil (rayon, hauteur) de bas en haut."""
        verts, fs, k = [], [], len(profil)
        for i in range(n):
            a = tourne + 2 * math.pi * i / n
            verts += [(x + math.cos(a) * r * ex, y + math.sin(a) * r * ey, z + h) for r, h in profil]
        for i in range(n):
            j = (i + 1) % n
            for q in range(k - 1):
                f = [i * k + q, j * k + q, j * k + q + 1, i * k + q + 1]
                if profil[q][0] < 1e-6:
                    f = [f[0], f[2], f[3]]
                elif profil[q + 1][0] < 1e-6:
                    f = [f[0], f[1], f[2]]
                fs.append(f)
        if profil[0][0] > 1e-6:
            fs.append([i * k for i in range(n)][::-1])
        if profil[-1][0] > 1e-6:
            fs.append([i * k + k - 1 for i in range(n)])
        self.faces(verts, fs, mat, c, rug, lisse=lisse)

    def dessus(self, contour, z, mat="Sol", c=(1, 1, 1), rug=0.6, trous=(), vers=1, uvw=None):
        """Sol plat (vers = 1) ou plafond plat (vers = -1)."""
        b = [list(contour)] + [list(t) for t in trous]
        plats = [p for q in b for p in q]
        fs = []
        for t in tessellate_polygon([[Vector((p[0], p[1], 0.0)) for p in q] for q in b]):
            a, e, d = (plats[i] for i in t)
            s = (e[0] - a[0]) * (d[1] - a[1]) - (d[0] - a[0]) * (e[1] - a[1])
            if abs(s) > 1e-9:
                fs.append(tuple(t) if (s > 0) == (vers > 0) else tuple(t)[::-1])
        self.faces([(p[0], p[1], z) for p in plats], fs, mat, c, rug, uv=[[uvw(*plats[i]) for i in f] for f in fs] if uvw else None)

    def dalle(self, contour, z0, z1, mat="Sol", c=(1, 1, 1), trous=(), dessous="Lisse", cd=CLAIRE, rug=0.6):
        """Dalle épaisse : sol dessus, plafond dessous, chants."""
        self.dessus(contour, z1, mat, c, rug, trous)
        self.dessus(contour, z0, dessous, cd, 0.9, trous, vers=-1)
        for b, dehors in [(list(contour), True)] + [(list(t), False) for t in trous]:
            a = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(b, b[1:] + b[:1]))
            if (a > 0) != dehors:
                b = b[::-1]
            n = len(b)
            self.faces([(p[0], p[1], z0) for p in b] + [(p[0], p[1], z1) for p in b],
                       [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], dessous, cd, 0.9)

    # ------------------------------------------------------------ objet Blender
    def objet(self, coll, mats):
        me = bpy.data.meshes.new("SM_CAT_" + self.nom)
        me.from_pydata([(x, -y, z) for x, y, z in self.v], [], [f[::-1] for f in self.f])
        couleur = me.color_attributes.new("Couleur", "FLOAT_COLOR", "CORNER")
        uv = me.uv_layers.new(name="UV0")
        for m in mats:
            me.materials.append(m)
        k = 0
        uvs, cols = [], []
        for f, c, u in zip(self.f, self.c, self.uv):
            pts = [Vector(self.v[i]) for i in f]
            n = Vector()
            for p, q in zip(pts, pts[1:] + pts[:1]):
                n += p.cross(q)
            axe = max(range(3), key=lambda i: abs(n[i]))
            pente = axe != 2 and abs(n[2]) > 0.25 * n.length     # toits : la hauteur se mesure le long de la pente
            for j in reversed(range(len(f))):
                x, y, z = pts[j]
                if u:
                    a, b = u[j]
                else:
                    e = 1.0
                    if pente:
                        e = n.length / math.hypot(n[0], n[1])
                    a, b = (y, z * e) if axe == 0 else (x, z * e) if axe == 1 else (x, y)
                uvs += [a, b]
                cols += list(c)
                k += 1
        uv.data.foreach_set("uv", uvs)
        couleur.data.foreach_set("color", cols)
        me.polygons.foreach_set("material_index", self.m)
        me.polygons.foreach_set("use_smooth", self.lisse)
        me.update()
        if any(self.lisse):
            me.set_sharp_from_angle(angle=math.radians(42))
        ob = bpy.data.objects.new("SM_CAT_" + self.nom, me)
        coll.objects.link(ob)
        self.triangles = sum(len(f) - 2 for f in self.f)
        return ob


# ---------------------------------------------------------------- tracés

def ogive(x0, x1, z0, zs, k=1.0, n=10):
    """Arc brisé : bas gauche, naissance gauche, pointe, naissance droite, bas droite. k : rayon en parts de la largeur."""
    w = x1 - x0
    r = k * w
    cg, cd = x0 + r, x1 - r                                # centre de l'arc de gauche, de droite
    xm = (x0 + x1) / 2
    a1 = math.acos((cg - xm) / r)
    g = [(cg - r * math.cos(a1 * i / n), zs + r * math.sin(a1 * i / n)) for i in range(n + 1)]
    d = [(x0 + x1 - p[0], p[1]) for p in reversed(g[:-1])]
    return ([(x0, z0)] if zs > z0 + 1e-6 else []) + g + d + ([(x1, z0)] if zs > z0 + 1e-6 else [])


def hauteur_ogive(w, k=1.0):
    return math.sqrt((k * w) ** 2 - (k * w - w / 2) ** 2)


def cercle(x, z, r, n=32, a0=0.0):
    return [(x + r * math.cos(a0 + 2 * math.pi * i / n), z + r * math.sin(a0 + 2 * math.pi * i / n)) for i in range(n)]


def trefle(x, z, r, lobes=4, n=7, a0=math.pi / 4):
    """Quadrilobe : petits cercles autour du centre."""
    pts, d, rr = [], r * 0.52, r * 0.48
    for i in range(lobes):
        a = a0 + 2 * math.pi * i / lobes
        ouv = math.pi / lobes + math.pi / 2 - 0.35
        pts += [(x + d * math.cos(a) + rr * math.cos(a + t), z + d * math.sin(a) + rr * math.sin(a + t))
                for t in [ouv * (2 * j / (n - 1) - 1) for j in range(n)]]
    return pts


BOUDIN = [(0.10 * math.cos(a), 0.10 * math.sin(a)) for a in [2 * math.pi * i / 8 for i in range(8)]]


def boudin(r, n=8):
    return [(r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n)) for i in range(n)]


def rect(a, b):
    return [(-a / 2, -b / 2), (a / 2, -b / 2), (a / 2, b / 2), (-a / 2, b / 2)]


class Mur:
    """Un mur droit du plan, de p0 à p1 (points du plan), épais de `ep` : u le long de p0 -> p1, w = z. La face « avant » est à gauche
    de p0 -> p1 vue de dessus dans le repère du lieu, quand `cote` vaut 1. Il mémorise ses percements puis se construit."""

    def __init__(self, p, p0, p1, z0, z1, ep=1.0, mat="Pierre", c=MIEL, haut=None):
        self.p, self.p0, self.p1, self.z0, self.z1, self.ep, self.mat, self.c = p, p0, p1, z0, z1, ep, mat, c
        self.L = math.dist(p0, p1)
        ux, uy = (p1[0] - p0[0]) / self.L, (p1[1] - p0[1]) / self.L
        nx, ny = -uy, ux
        self.u, self.n = (ux, uy), (nx, ny)
        # profondeur 0 : face avant (vers +n), ep : face arrière
        self.M = Matrix(((ux, -nx, 0, p0[0] + nx * ep / 2), (uy, -ny, 0, p0[1] + ny * ep / 2), (0, 0, 1, 0), (0, 0, 0, 1)))
        self.portes, self.trous, self.haut = [], [], haut

    def pt(self, u, w, prof=0.0):
        return self.M @ Vector((u, prof, w))

    def porte(self, u, l, zs, k=0.9, arc=True, seuil=None):
        """Baie qui descend au pied du mur (ou à `seuil`)."""
        z0 = self.z0 if seuil is None else seuil
        c = ogive(u - l / 2, u + l / 2, z0, zs, k) if arc else [(u - l / 2, z0), (u - l / 2, zs), (u + l / 2, zs), (u + l / 2, z0)]
        (self.portes if seuil is None or seuil <= self.z0 + 1e-6 else self.trous).append(c)
        return c

    def fenetre(self, u, l, zb, zs, k=1.0):
        c = ogive(u - l / 2, u + l / 2, zb, zs, k)
        self.trous.append(c)
        return c

    def rond(self, u, z, r, n=40):
        c = cercle(u, z, r, n)
        self.trous.append(c)
        return c

    def construire(self):
        bas = [(0.0, self.z0)]
        for c in sorted(self.portes, key=lambda q: q[0][0]):
            bas += c
        bas.append((self.L, self.z0))
        contour = bas + (self.haut or [(self.L, self.z1), (0.0, self.z1)])
        self.p.plaque(contour, self.trous, self.ep, self.M, self.mat, self.c, chant="Lisse")
        return self

    def moulure(self, p, contour, r=0.13, prof=0.0, ferme=False, mat="Lisse", c=CLAIRE, dec=0.0):
        """Boudin le long d'un contour (u, w), à la profondeur donnée."""
        n = self.M.to_3x3() @ Vector((0, -1, 0))
        p.balayage([self.pt(u, w, prof) for u, w in contour], boudin(r), mat, c, ferme=ferme, haut=n)


def verriere(mur, dec, ver, u, l, zb, zs, k=1.0, image=None, lancettes=None, prof=None, r=0.09):
    """Fenêtre gothique : trou, vitrail au milieu du mur, meneaux et quadrilobe des deux côtés, moulures d'encadrement."""
    c = mur.fenetre(u, l, zb, zs, k)
    prof = mur.ep / 2 if prof is None else prof
    h = zs + hauteur_ogive(l, k) - zb
    n = lancettes or (2 if l > 1.7 else 1)
    q = image if image is not None else 0

    def uvw(a, w):
        i = min(n - 1, max(0, int((a - (u - l / 2)) / l * n)))
        t = ((a - (u - l / 2)) / l * n) - i
        j = (q + i) % 4
        return ((j + 0.02 + 0.955 * min(1.0, max(0.0, t))) / 4.0, (w - zb) / h)
    # le vitrail, coupé par lancette (l'image change à chaque meneau)
    dedans = []
    for i in range(n):
        a, b = u - l / 2 + l * i / n, u - l / 2 + l * (i + 1) / n
        pts = [(a, zb)] + [pt for pt in c if a + 1e-4 < pt[0] < b - 1e-4 and pt[1] > zs - 1e-6]
        ha, hb = _hauteur(c, a, zs), _hauteur(c, b, zs)
        milieu = [pt for pt in pts[1:]]
        dedans.append([(a, zb), (a, ha)] + sorted(milieu) + [(b, hb), (b, zb)])
    M = mur.M @ Matrix.Translation((0, prof, 0))
    for i, d in enumerate(dedans):
        j = (q + i) % 4
        a = u - l / 2 + l * i / n

        def uvi(x, w, a=a, j=j):
            return ((j + 0.02 + 0.955 * min(1.0, max(0.0, (x - a) / (l / n)))) / 4.0, (w - zb) / h)
        ver.plaque(d, [], 0.0, M, "Vitrail", (1, 1, 1), 0.25, uvw=uvi, cdos=(0, 0, 0))
    for s, pr in ((1, prof - 0.10), (-1, prof + 0.10)):
        for i in range(1, n):
            x = u - l / 2 + l * i / n
            mur.moulure(dec, [(x, zb), (x, _hauteur(c, x, zs) if n > 2 else zs + 0.15 * l)], r, pr)
        if n == 2:
            for i in range(2):
                a = u - l / 2 + l * i / 2
                mur.moulure(dec, ogive(a, a + l / 2, zs - 0.3 * l, zs - 0.12 * l, 1.0, 6)[1:-1], r * 0.9, pr)
            rr = l * 0.17
            mur.moulure(dec, cercle(u, zs + 0.50 * l, rr, 20), r * 0.9, pr, ferme=True)
        mur.moulure(dec, c, r * 1.25, pr)
    for pr in (0.0, mur.ep):
        mur.moulure(dec, c, 0.13, pr)
        mur.moulure(dec, [(u - l / 2 - 0.25, zb - 0.05), (u + l / 2 + 0.25, zb - 0.05)], 0.16, pr)
    e = 0.34                                                # larmier : l'arc extérieur en relief
    g = ogive(u - l / 2 - e, u + l / 2 + e, zs - 0.2, zs, (k * l + e) / (l + 2 * e))
    mur.moulure(dec, g, 0.10, 0.0)
    return c


def _hauteur(c, x, zs):
    pts = [p for p in c if p[1] >= zs - 1e-6]
    pts.sort()
    if x <= pts[0][0]:
        return pts[0][1]
    for a, b in zip(pts, pts[1:]):
        if a[0] <= x <= b[0]:
            return a[1] + (b[1] - a[1]) * ((x - a[0]) / (b[0] - a[0]) if b[0] > a[0] else 0)
    return pts[-1][1]


def voute(p, dec, x0, x1, y0, y1, zs, kx=1.0, ky=1.0, n=12, c=(0.98, 0.92, 0.80), zmax=None):
    """Voûte d'ogives : deux berceaux brisés qui se croisent, nervures sur les diagonales et au bord, clé pendante."""
    def prof(t, w, k):
        r = k * w
        d = abs(t)                                          # distance au milieu
        return math.sqrt(max(0.0, r * r - (r - w / 2 + d) ** 2))
    lx, ly = x1 - x0, y1 - y0
    hx, hy = hauteur_ogive(lx, kx), hauteur_ogive(ly, ky)
    e = hy / hx if hx else 1.0                              # les deux berceaux montent à la même clé
    plat = min(1.0, (zmax - zs) / hy) if zmax else 1.0      # voûte surbaissée : la clé reste sous le plancher du dessus

    def z(x, y):
        return zs + plat * max(prof(x - (x0 + x1) / 2, lx, kx) * e, prof(y - (y0 + y1) / 2, ly, ky))
    vs = [(x0 + lx * i / n, y0 + ly * j / n) for i in range(n + 1) for j in range(n + 1)]
    fs = []
    for i in range(n):
        for j in range(n):
            a, b, d, f = i * (n + 1) + j, (i + 1) * (n + 1) + j, (i + 1) * (n + 1) + j + 1, i * (n + 1) + j + 1
            diag = (i < n / 2) == (j < n / 2)
            fs += [(a, f, d), (a, d, b)] if diag else [(a, f, b), (b, f, d)]
    p.faces([(x, y, z(x, y)) for x, y in vs], fs, "Lisse", c, 0.9, lisse=True)
    m = 2 * n
    for (ax, ay, bx, by, r) in ((x0, y0, x1, y1, 0.15), (x0, y1, x1, y0, 0.15), (x0, y0, x0, y1, 0.20), (x1, y0, x1, y1, 0.20)):
        ch = [(ax + (bx - ax) * i / m, ay + (by - ay) * i / m) for i in range(m + 1)]
        dec.balayage([(x, y, z(x, y) - r * 0.6) for x, y in ch], boudin(r), "Lisse", CLAIRE,
                     haut=(by - ay, -(bx - ax), 0))
    zc = z((x0 + x1) / 2, (y0 + y1) / 2)
    dec.tour((x0 + x1) / 2, (y0 + y1) / 2, zc - 0.55, [(0.0, 0.0), (0.22, 0.05), (0.38, 0.2), (0.38, 0.4), (0.2, 0.6)], 12, "Uni", OR, 0.35)
    return zc


def bord_voute(x0, x1, y0, y1, zs, kx, ky, axe, val, n=28):
    """Le bord d'une voûte (mêmes réglages que voute()) : ses points le long de x (axe "y" = val) ou de y (axe "x" = val)."""
    def prof(t, w, k):
        return math.sqrt(max(0.0, (k * w) ** 2 - (k * w - w / 2 + abs(t)) ** 2))
    lx, ly = x1 - x0, y1 - y0
    e = hauteur_ogive(ly, ky) / hauteur_ogive(lx, kx)

    def z(x, y):
        return zs + max(prof(x - (x0 + x1) / 2, lx, kx) * e, prof(y - (y0 + y1) / 2, ly, ky))
    if axe == "y":
        return [(x0 + lx * i / n, val, z(x0 + lx * i / n, val)) for i in range(n + 1)]
    return [(val, y0 + ly * i / n, z(val, y0 + ly * i / n)) for i in range(n + 1)]


def raccord(p, a, b, c=(0.98, 0.92, 0.80)):
    """26/12 : bouche la fente entre les bords de deux voûtes voisines (on voyait le ciel) : une bande, vue des deux côtés."""
    n = len(a)
    fs = [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)]
    p.faces(list(a) + list(b), fs + [f[::-1] for f in fs], "Lisse", c, 0.9)


def pilier(p, dec, x, y, z0, zc, zh=None, r=0.62, mat="Lisse", c=CLAIRE):
    """Pilier gothique : noyau et quatre colonnettes, base moulurée, chapiteau à feuilles ; les colonnettes montent jusqu'à zh."""
    p.tour(x, y, z0, [(r * 1.55, 0), (r * 1.55, 0.35), (r * 1.35, 0.42), (r * 1.35, 0.60), (r * 1.15, 0.72), (r, 0.85), (r, zc - z0 - 0.9)],
           12, mat, c)
    p.tour(x, y, zc - 0.9, [(r, 0), (r * 1.12, 0.06), (r * 1.02, 0.14), (r * 1.15, 0.45), (r * 1.55, 0.70), (r * 1.6, 0.74), (r * 1.6, 0.9)], 12, mat, c)
    for i in range(4):
        a = math.pi / 4 + i * math.pi / 2
        cx, cy = x + math.cos(a) * r * 0.98, y + math.sin(a) * r * 0.98
        dec.tour(cx, cy, z0 + 0.6, [(0.24, 0), (0.24, 0.1), (0.17, 0.25), (0.17, zc - z0 - 1.6)], 10, mat, c)
    for i in range(12):                                     # feuilles du chapiteau
        a = 2 * math.pi * i / 12
        rr = r * 1.18
        M = Matrix.Translation((x + math.cos(a) * rr, y + math.sin(a) * rr, zc - 0.78)) @ Matrix.Rotation(a, 4, "Z") @ Matrix.Rotation(0.35, 4, "Y")
        dec.faces([M @ Vector(q) for q in ((0, -0.13, 0), (0.05, 0, 0.0), (0, 0.13, 0), (0.05, 0.10, 0.34), (0.16, 0, 0.46), (0.05, -0.10, 0.34))],
                  [(0, 1, 4, 5), (1, 2, 3, 4)], mat, (min(1, c[0] * 1.04), min(1, c[1] * 1.04), c[2]), 0.8)


def fut(dec, x, y, z0, z1, r=0.2, mat="Lisse", c=CLAIRE):
    """Colonnette engagée le long d'un mur, base et petit chapiteau."""
    h = z1 - z0
    dec.tour(x, y, z0, [(r * 1.7, 0), (r * 1.7, 0.2), (r, 0.4), (r, h - 0.6), (r * 1.2, h - 0.5), (r * 1.1, h - 0.4), (r * 1.7, h - 0.12), (r * 1.7, h)], 10, mat, c)


def volee(p, x, y, z0, sens, l, larg, h, n, mat="Lisse", c=OMBREE, plein=0.35, rampe=None, dec=None):
    """Escalier droit : part de (x, y) au milieu de sa largeur, monte de h sur la longueur l dans la direction `sens` (dx, dy)."""
    dx, dy = sens
    M = Matrix(((dx, -dy, 0, x), (dy, dx, 0, y), (0, 0, 1, z0), (0, 0, 0, 1)))
    g, m = l / n, h / n
    prof = [(0.0, 0.0)]
    for i in range(n):
        prof += [(i * g, (i + 1) * m), ((i + 1) * g, (i + 1) * m)]
    bas = [(l, h - plein - m), (plein * l / h, 0.0)] if plein is not None else [(l, 0.0)]
    contour = prof + bas
    N = M @ Matrix(((1, 0, 0, 0), (0, 1, 0, -larg / 2), (0, 0, 1, 0), (0, 0, 0, 1)))
    p.plaque(contour, [], larg, N, mat, c, 0.85)
    if rampe and dec:
        for s in rampe:
            rampe_fer(dec, [M @ Vector((0, s * (larg / 2 - 0.08), m)), M @ Vector((l, s * (larg / 2 - 0.08), h))])


def rampe_fer(dec, pts, h=1.0, pas=0.32):
    """Garde-corps de fer : main courante, lisse basse, barreaux."""
    pts = [Vector(q) for q in pts]
    haut = [q + Vector((0, 0, h)) for q in pts]
    dec.balayage(haut, rect(0.07, 0.05), "Uni", FER, 0.5, lisse=False)
    dec.balayage([q + Vector((0, 0, 0.12)) for q in pts], rect(0.04, 0.04), "Uni", FER, 0.5, lisse=False)
    for a, b in zip(pts, pts[1:]):
        n = max(1, int((b - a).length / pas))
        for i in range(n + 1):
            q = a + (b - a) * i / n
            e = 0.012
            dec.boite(q.x - e, q.y - e, q.z, q.x + e, q.y + e, q.z + h, "Uni", FER, 0.5, sans="bh")


def balustrade(p, dec, a, b, z, h=1.0, pas=0.55, mat="Lisse", c=CLAIRE, bouts=True):
    """Balustrade de pierre : socle, balustres tournés, tablette ; `p` reçoit le socle et la tablette pleins (collision)."""
    L = math.dist(a, b)
    ux, uy = (b[0] - a[0]) / L, (b[1] - a[1]) / L
    M = Matrix(((ux, -uy, 0, a[0]), (uy, ux, 0, a[1]), (0, 0, 1, z), (0, 0, 0, 1)))
    p.boite(0, -0.17, 0, L, 0.17, 0.18, mat, c, M=M)
    p.boite(-0.02, -0.20, h - 0.16, L + 0.02, 0.20, h, mat, c, M=M)
    n = max(1, int(round(L / pas)))
    for i in range(n):
        q = M @ Vector(((i + 0.5) * L / n, 0, 0.18))
        t = h - 0.34
        dec.tour(q.x, q.y, q.z, [(0.11, 0), (0.11, 0.05), (0.06, 0.10), (0.115, t * 0.38), (0.055, t * 0.78), (0.10, t * 0.92), (0.10, t)], 8, mat, c)
    if bouts:
        for u in (0.0, L):
            q = M @ Vector((u, 0, 0))
            p.boite(q.x - 0.27, q.y - 0.27, z, q.x + 0.27, q.y + 0.27, z + h + 0.12, mat, c)
            p.boite(q.x - 0.33, q.y - 0.33, z + h + 0.12, q.x + 0.33, q.y + 0.33, z + h + 0.24, mat, c)


def pinacle(dec, x, y, z, l=0.9, h=3.6, c=CLAIRE):
    """Petit clocheton : dé, quatre frontons, flèche à crochets."""
    a = l / 2
    dec.boite(x - a, y - a, z, x + a, y + a, z + h * 0.30, "Lisse", c, sans="b")
    dec.boite(x - a * 1.18, y - a * 1.18, z + h * 0.30, x + a * 1.18, y + a * 1.18, z + h * 0.35, "Lisse", c)
    dec.tour(x, y, z + h * 0.35, [(a * 1.25, 0), (0.05, h * 0.60), (0.05, h * 0.62)], 4, "Lisse", c, lisse=False, tourne=math.pi / 4)
    for i in range(1, 5):
        r = a * 1.25 * (1 - i / 5.2)
        for j in range(4):
            b = math.pi / 4 + j * math.pi / 2
            q = (x + math.cos(b) * r, y + math.sin(b) * r, z + h * (0.35 + 0.60 * i / 5.2))
            dec.tour(q[0], q[1], q[2], [(0.0, -0.09), (0.09, 0.0), (0.0, 0.11)], 5, "Lisse", c, lisse=False)
    dec.tour(x, y, z + h * 0.96, [(0.0, 0), (0.13, 0.12), (0.05, 0.22), (0.10, 0.30), (0.0, 0.46)], 8, "Lisse", c)
