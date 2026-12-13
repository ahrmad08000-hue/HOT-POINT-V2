# -*- coding: utf-8 -*-
"""Formes de base pour les bijoux POINT CHAUD (Blender 5.x, sans ecran).
1 unite Blender = 1 cm. Chaque piece est construite par programme dans un
seul maillage (Constructeur), avec des emplacements de matieres nommes."""
import math
import bpy
import bmesh
from mathutils import Vector, Matrix

PI = math.pi

# ---------------------------------------------------------------- matieres
MATIERES = {
    'Or':       dict(c=(1.0, 0.60, 0.12), metal=1.0, rug=0.22),
    'Argent':   dict(c=(0.86, 0.88, 0.92), metal=1.0, rug=0.18),
    'Diamant':  dict(c=(0.88, 0.95, 1.0), metal=1.0, rug=0.03),
    'Rubis':    dict(c=(0.85, 0.02, 0.08), metal=0.35, rug=0.05, emi=(1.0, 0.0, 0.05, 0.35)),
    'Emeraude': dict(c=(0.02, 0.65, 0.25), metal=0.35, rug=0.05, emi=(0.0, 0.9, 0.3, 0.30)),
    'Saphir':   dict(c=(0.05, 0.20, 0.90), metal=0.35, rug=0.05, emi=(0.05, 0.25, 1.0, 0.35)),
    'Perle':    dict(c=(0.96, 0.92, 0.88), metal=0.1, rug=0.18),
    'Noir':     dict(c=(0.025, 0.025, 0.03), metal=0.2, rug=0.35),
    'Verre':    dict(c=(0.9, 0.95, 1.0), metal=0.0, rug=0.02, alpha=0.08, spec=0.05),
    'Velours':  dict(c=(0.012, 0.022, 0.12), metal=0.0, rug=0.9, sheen=0.3),
}
MAT = {}


def _entree(bsdf, noms, valeur):
    for n in noms:
        if n in bsdf.inputs:
            try:
                bsdf.inputs[n].default_value = valeur
            except Exception:
                pass
            return


def creer_materiaux():
    for court, d in MATIERES.items():
        nom = 'M_Bijou_' + court
        m = bpy.data.materials.get(nom) or bpy.data.materials.new(nom)
        try:
            m.use_nodes = True
        except Exception:
            pass
        bsdf = None
        for n in m.node_tree.nodes:
            if n.type == 'BSDF_PRINCIPLED':
                bsdf = n
        if bsdf is None:
            bsdf = m.node_tree.nodes.new('ShaderNodeBsdfPrincipled')
            sortie = [n for n in m.node_tree.nodes if n.type == 'OUTPUT_MATERIAL']
            if sortie:
                m.node_tree.links.new(bsdf.outputs[0], sortie[0].inputs[0])
        _entree(bsdf, ['Base Color'], d['c'] + (1.0,))
        _entree(bsdf, ['Metallic'], d['metal'])
        _entree(bsdf, ['Roughness'], d['rug'])
        if 'emi' in d:
            e = d['emi']
            _entree(bsdf, ['Emission Color', 'Emission'], (e[0], e[1], e[2], 1.0))
            _entree(bsdf, ['Emission Strength'], e[3])
        if 'alpha' in d:
            _entree(bsdf, ['Alpha'], d['alpha'])
        if 'spec' in d:
            _entree(bsdf, ['Specular IOR Level', 'Specular'], d['spec'])
        if 'sheen' in d:
            _entree(bsdf, ['Sheen Weight'], d['sheen'])
        m.diffuse_color = d['c'] + (1.0,)
        MAT[court] = m
    return MAT


# ---------------------------------------------------------------- matrices
def T(x, y, z):
    return Matrix.Translation((x, y, z))


def Rx(a):
    return Matrix.Rotation(a, 4, 'X')


def Ry(a):
    return Matrix.Rotation(a, 4, 'Y')


def Rz(a):
    return Matrix.Rotation(a, 4, 'Z')


def S(x, y, z):
    return Matrix.Diagonal((x, y, z, 1.0))


# ---------------------------------------------------------------- profils
PROFIL_RECT = [(1, .55), (.55, 1), (-.55, 1), (-1, .55),
               (-1, -.55), (-.55, -1), (.55, -1), (1, -.55)]


def profil_cercle(n):
    return [(math.cos(2 * PI * i / n), math.sin(2 * PI * i / n)) for i in range(n)]


# ---------------------------------------------------------------- generateurs
# Chaque generateur renvoie (points, faces).
def loft(anneaux, boucle=False, caps=(True, True)):
    """Relie des anneaux de points (liste de listes). Un anneau d'un seul point = pointe."""
    P, F, idx = [], [], []
    for a in anneaux:
        idx.append(list(range(len(P), len(P) + len(a))))
        P.extend(a)
    m = len(anneaux)
    paires = range(m) if boucle else range(m - 1)
    for k in paires:
        A, B = idx[k], idx[(k + 1) % m]
        if len(A) == 1:
            for i in range(len(B)):
                F.append((A[0], B[(i + 1) % len(B)], B[i]))
        elif len(B) == 1:
            for i in range(len(A)):
                F.append((A[i], A[(i + 1) % len(A)], B[0]))
        else:
            n = len(A)
            for i in range(n):
                F.append((A[i], A[(i + 1) % n], B[(i + 1) % n], B[i]))
    if not boucle:
        if caps[0] and len(idx[0]) > 2:
            F.append(tuple(reversed(idx[0])))
        if caps[1] and len(idx[-1]) > 2:
            F.append(tuple(idx[-1]))
    return P, F


def lathe(profil, n=12, rot=0.0):
    """Surface de revolution autour de Z. profil = [(rayon, z), ...] du bas vers le haut."""
    anneaux = []
    for r, z in profil:
        if r < 1e-9:
            anneaux.append([Vector((0, 0, z))])
        else:
            anneaux.append([Vector((r * math.cos(2 * PI * (i + rot) / n),
                                    r * math.sin(2 * PI * (i + rot) / n), z)) for i in range(n)])
    return loft(anneaux)


def sphere(r, n=8, anneaux=4):
    prof = []
    for k in range(anneaux + 1):
        phi = -PI / 2 + PI * k / anneaux
        prof.append((r * math.cos(phi) if 0 < k < anneaux else 0.0, r * math.sin(phi)))
    return lathe(prof, n)


def boite(sx, sy, sz):
    def rect(z):
        return [Vector((-sx / 2, -sy / 2, z)), Vector((sx / 2, -sy / 2, z)),
                Vector((sx / 2, sy / 2, z)), Vector((-sx / 2, sy / 2, z))]
    return loft([rect(0), rect(sz)])


def anneau_carre(a, b, z, n=20, p=4.0):
    pts = []
    for i in range(n):
        t = 2 * PI * i / n
        c, s = math.cos(t), math.sin(t)
        x = a * math.copysign(abs(c) ** (2.0 / p), c)
        y = b * math.copysign(abs(s) ** (2.0 / p), s)
        pts.append(Vector((x, y, z)))
    return pts


def balayage(chemin, ferme, hint, profil, rx, ry, torsion=0.0):
    anneaux = []
    n = len(chemin)
    for i, p in enumerate(chemin):
        if ferme:
            t = chemin[(i + 1) % n] - chemin[i - 1]
        else:
            t = chemin[min(i + 1, n - 1)] - chemin[max(i - 1, 0)]
        t = t.normalized()
        b = t.cross(hint)
        if b.length < 1e-6:
            b = t.cross(Vector((1, 0, 0)))
        b.normalize()
        nn = b.cross(t)
        ang = torsion * i
        ca, sa = math.cos(ang), math.sin(ang)
        ring = []
        for (u, v) in profil:
            uu, vv = u * ca - v * sa, u * sa + v * ca
            ring.append(p + b * (uu * rx) + nn * (vv * ry))
        anneaux.append(ring)
    return loft(anneaux, boucle=ferme, caps=(True, True))


def gemme_pf(r, hc, hp, n=8, riche=False, etage=False, table=0.6, culet=0.0, rot=0.0):
    """Pierre taillee : ceinture a z=0, pointe vers le bas (z=-hp), table en haut."""
    P, F = [], []

    def anneau(rad, z, off=0.0):
        i0 = len(P)
        for i in range(n):
            a = 2 * PI * (i + off + rot) / n
            P.append((rad * math.cos(a), rad * math.sin(a), z))
        return i0

    def quads(a, b):
        for i in range(n):
            F.append((a + i, a + (i + 1) % n, b + (i + 1) % n, b + i))

    if culet > 0:
        c = anneau(r * culet, -hp)
        F.append(tuple(c + i for i in range(n)))
        g0 = anneau(r, 0)
        quads(c, g0)
    else:
        apex = len(P)
        P.append((0, 0, -hp))
        g0 = anneau(r, 0)
        for i in range(n):
            F.append((g0 + i, g0 + (i + 1) % n, apex))
    if riche or etage:
        tg = 0.14 * r
        g1 = anneau(r, tg)
        quads(g0, g1)
        if etage:
            m = anneau(r * 0.8, tg + hc * 0.5)
            quads(g1, m)
            t = anneau(r * table, tg + hc)
            quads(m, t)
        else:
            m = anneau(r * 0.8, tg + hc * 0.5, 0.5)
            for i in range(n):
                F.append((g1 + i, g1 + (i + 1) % n, m + i))
                F.append((g1 + (i + 1) % n, m + (i + 1) % n, m + i))
            t = anneau(r * table, tg + hc)
            for i in range(n):
                F.append((m + (i - 1) % n, m + i, t + i))
                F.append((t + i, t + (i + 1) % n, m + i))
    else:
        t = anneau(r * table, hc)
        quads(g0, t)
    F.append(tuple(t + i for i in range(n)))
    return P, F


# ---------------------------------------------------------------- constructeur
class Constructeur:
    def __init__(self, nom):
        self.nom = nom
        self.bm = bmesh.new()
        self.slots = []

    def _slot(self, mat):
        if mat not in self.slots:
            self.slots.append(mat)
        return self.slots.index(mat)

    def ajouter(self, pf, mat, M=None, lisse=True):
        pts, faces = pf
        if M is not None:
            pts = [M @ Vector(p) for p in pts]
        verts = [self.bm.verts.new(Vector(p)) for p in pts]
        si = self._slot(mat)
        for f in faces:
            try:
                fa = self.bm.faces.new([verts[i] for i in f])
            except ValueError:
                continue
            fa.material_index = si
            fa.smooth = lisse

    # raccourcis
    def lathe(self, profil, n, mat, M=None, lisse=True):
        self.ajouter(lathe(profil, n), mat, M, lisse)

    def sphere(self, r, n, anneaux, mat, M=None):
        self.ajouter(sphere(r, n, anneaux), mat, M, True)

    def boite(self, sx, sy, sz, mat, M=None):
        self.ajouter(boite(sx, sy, sz), mat, M, False)

    def tube(self, chemin, ferme, hint, profil, rx, ry, mat, M=None, torsion=0.0):
        self.ajouter(balayage(chemin, ferme, hint, profil, rx, ry, torsion), mat, M, True)

    def gemme(self, mat, r, hc, hp, n=8, M=None, **kw):
        self.ajouter(gemme_pf(r, hc, hp, n, **kw), mat, M, False)

    def finir(self, transfo=None):
        bm = self.bm
        if transfo is not None:
            bmesh.ops.transform(bm, matrix=transfo, verts=list(bm.verts))
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        xs = [v.co.x for v in bm.verts]
        ys = [v.co.y for v in bm.verts]
        zs = [v.co.z for v in bm.verts]
        cx, cy, z0 = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2, min(zs)
        bmesh.ops.translate(bm, vec=(-cx, -cy, -z0), verts=list(bm.verts))
        bm.normal_update()
        # aretes vives au-dela de 50 degres entre deux faces lisses
        for e in bm.edges:
            if len(e.link_faces) == 2:
                f1, f2 = e.link_faces
                if f1.smooth and f2.smooth:
                    if f1.normal.angle(f2.normal, 0.0) > math.radians(50):
                        e.smooth = False
        # depliage simple : projection selon l'axe dominant de la face
        uv = bm.loops.layers.uv.new('UVMap')
        for f in bm.faces:
            n = f.normal
            ax = max(range(3), key=lambda k: abs(n[k]))
            for l in f.loops:
                c = l.vert.co
                u, v = [(c.y, c.z), (c.x, c.z), (c.x, c.y)][ax]
                l[uv].uv = (u / 20.0, v / 20.0)
        me = bpy.data.meshes.new(self.nom)
        bm.to_mesh(me)
        bm.free()
        for s in self.slots:
            me.materials.append(MAT[s])
        ob = bpy.data.objects.new(self.nom, me)
        return ob


def mesures(ob):
    me = ob.data
    tris = sum(len(p.vertices) - 2 for p in me.polygons)
    xs = [v.co.x for v in me.vertices]
    ys = [v.co.y for v in me.vertices]
    zs = [v.co.z for v in me.vertices]
    dim = (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs))
    return tris, dim
