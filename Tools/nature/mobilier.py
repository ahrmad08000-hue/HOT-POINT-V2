"""TG2 (26/12) : le mobilier de rue, une seule famille (fonte bleu-vert, bois verni, pierre claire, laiton), d'après
`Docs/Style/objets_2612/planche_rue.png` (ElevenLabs). Modelé par programme, arêtes adoucies, ombres de contact dans les couleurs.
  blender.exe -b --factory-startup --python Tools/nature/mobilier.py -- [noms,…|tous] [fbx] [rendu <nom>]
Sorties : Saved/Claude/TG2/fbx_obj/SM_OBJ_*.fbx, Saved/Claude/TG2/rendu_<nom>.jpg. 1 unité = 1 m ; pied à z = 0 ; la face regarde -Y.
Matières : 0 = Peint (couleur des sommets ; 2e jeu d'UV : u rugosité, v métal ; 3e : u lumière de nuit), 1 = Eau, 2 = Feuilles."""
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import arbres as A  # noqa: E402

lin, PLEIN = A.lin, A.PLEIN
PI = math.pi
FONTE, LAITON, BOIS, PIERRE = lin("#24505A"), lin("#D9A441"), lin("#96552A"), lin("#E9DAB8")
CREME, TOILE, SARCELLE, NOIR = lin("#F1E6CC"), lin("#EBDFC2"), lin("#2E7080"), lin("#22282E")
JAUNE, ROUGE, ZINC, VERRE = lin("#F2B92A"), lin("#C9402F"), lin("#5E7480"), lin("#C3D6D2")


class Objet:
    def __init__(self, nom, graine=1):
        self.nom, self.rng = nom, np.random.default_rng(graine)
        self.V, self.F, self.C, self.R, self.E, self.M, self.n = [], [], [], [], [], [], 0

    def ajouter(self, v, faces, col, rug=0.55, met=0.0, lampe=0.0, mat=0, rot=None, pos=(0, 0, 0), dos=False):
        if dos:                                                # une toile mince : le dos a ses propres sommets
            self.ajouter(v, [f[::-1] for f in faces], col, rug, met, lampe, mat, rot, pos)
        v = np.asarray(v, float)
        if rot is not None:
            v = v @ np.array(rot.to_3x3()).T
        self.V.append(v + np.asarray(pos, float))
        c = np.asarray(col, float)
        c = np.broadcast_to(c, (len(v), 3)) if c.ndim == 1 else c
        for f in faces:
            self.F.append([i + self.n for i in f])
            self.C.append(c[list(f)])
            self.R.append((rug, met))
            self.E.append(lampe)
            self.M.append(mat)
        self.n += len(v)

    def bm(self, bm, col, **k):
        bm.verts.index_update()
        self.ajouter([v.co[:] for v in bm.verts], [[x.index for x in f.verts] for f in bm.faces], col, **k)
        bm.free()

    def boite(self, c, d, col, biseau=0.008, rot=None, seg=2, **k):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        for v in bm.verts:
            v.co = Vector((v.co.x * d[0], v.co.y * d[1], v.co.z * d[2]))
        b = min(biseau, min(d) * 0.42)
        if b > 0:
            bmesh.ops.bevel(bm, geom=bm.edges[:], offset=b, segments=seg, profile=0.5, affect="EDGES", clamp_overlap=True)
        self.bm(bm, col, rot=rot, pos=c, **k)

    def tour(self, profil, col, n=24, c=(0, 0, 0), rot=None, cannelures=0, creux=0.0, plage=None, phase=0.0, arc=(0, 2 * PI), **k):
        """Forme tournée : profil [(rayon, z)…] ; `cannelures` : godrons entre les hauteurs `plage`."""
        plein = arc[1] - arc[0] >= 2 * PI - 1e-6
        a = np.linspace(arc[0], arc[1], n, endpoint=not plein) + phase
        v, f, m = [], [], len(a)
        for r, z in profil:
            g = 1.0
            if cannelures and (plage is None or plage[0] <= z <= plage[1]):
                g = 1 - creux * (0.5 + 0.5 * np.cos(cannelures * a))
            v.append(np.stack([r * g * np.cos(a), r * g * np.sin(a), np.full(m, z)], 1))
        v = np.concatenate(v)
        for i in range(len(profil) - 1):
            for j in range(m if plein else m - 1):
                k2 = (j + 1) % m
                f.append((i * m + j, i * m + k2, (i + 1) * m + k2, (i + 1) * m + j))
        if plein and profil[0][0] > 1e-3:
            f.append(tuple(range(m - 1, -1, -1)))
        if plein and profil[-1][0] > 1e-3:
            f.append(tuple((len(profil) - 1) * m + j for j in range(m)))
        self.ajouter(v, f, col, rot=rot, pos=c, **k)

    def tube(self, pts, r, col, n=8, ferme=False, **k):
        pts = np.asarray(pts, float)
        r = np.broadcast_to(np.asarray(r, float), (len(pts),))
        tg = np.gradient(pts, axis=0) if not ferme else np.roll(pts, -1, 0) - np.roll(pts, 1, 0)
        tg = A.unit(tg)
        u = A.unit(np.cross(tg[0], (0.21, 0.35, 0.91) if abs(tg[0][2]) < 0.8 else (1, 0.1, 0)))
        a = np.linspace(0, 2 * PI, n, endpoint=False)
        v = []
        for p, t, q in zip(pts, tg, r):
            u = A.unit(u - t * np.dot(u, t))
            w = np.cross(t, u)
            v.append(p + q * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * w))
        m, f = len(pts), []
        for i in range(m if ferme else m - 1):
            for j in range(n):
                f.append((i * n + j, i * n + (j + 1) % n, (i + 1) % m * n + (j + 1) % n, (i + 1) % m * n + j))
        if not ferme:
            f += [tuple(range(n - 1, -1, -1)), tuple((m - 1) * n + j for j in range(n))]
        self.ajouter(np.concatenate(v), f, col, **k)

    def volute(self, c, r, tours, ep, col, plan="xz", sens=1, depart=0.0, n=26, **k):
        """Enroulement de ferronnerie."""
        t = np.linspace(0, 1, n)
        a = depart + sens * t * tours * 2 * PI
        q = r * (1 - 0.86 * t)
        x, z = q * np.cos(a), q * np.sin(a)
        o = np.zeros(n)
        p = np.stack([x, o, z], 1) if plan == "xz" else np.stack([o, x, z], 1)
        self.tube(np.asarray(c) + p, ep * (1 - 0.35 * t), col, n=6, **k)

    def boule(self, c, r, col, ez=1.0, n=14, **k):
        z = np.linspace(-PI / 2, PI / 2, 8)
        self.tour([(max(1e-4, r * math.cos(q)), r * ez * math.sin(q)) for q in z], col, n=n, c=c, **k)

    def pommeau(self, c, r=0.05, **k):
        k = dict(dict(rug=0.28, met=0.9), **k)
        self.tour([(r * 0.9, 0), (r * 0.9, r * 0.25), (r * 0.45, r * 0.5), (r, r * 1.25), (r * 0.95, r * 1.75), (r * 0.4, r * 2.35), (r * 0.12, r * 3.0), (1e-4, r * 3.2)],
                  LAITON, n=12, c=c, **k)

    def feuillage(self, arbre):
        """Les feuilles d'un Arbre de arbres.py deviennent la matière 2."""
        for s, f, n, c, uv in arbre.feuilles:
            self.ajouter(s, f.tolist(), c, rug=0.65, mat=2)

    # ---- assemblage : arêtes, normales pondérées, ombres de contact
    def objet(self, mats, ao=True):
        V = np.concatenate(self.V)
        me = bpy.data.meshes.new("SM_OBJ_" + self.nom)
        me.from_pydata(V.tolist(), [], self.F)
        me.polygons.foreach_set("use_smooth", np.ones(len(self.F), bool))
        me.polygons.foreach_set("material_index", np.array(self.M, np.int32))
        L = np.array([len(f) for f in self.F])
        C = np.concatenate(self.C)
        for nom in ("UV", "Matiere", "Lampe"):
            me.uv_layers.new(name=nom)
        me.uv_layers["Matiere"].data.foreach_set("uv", np.repeat(np.array(self.R), L, 0).astype(np.float32).ravel())
        me.uv_layers["Lampe"].data.foreach_set("uv", np.stack([np.repeat(np.array(self.E, float), L), np.zeros(L.sum())], 1).astype(np.float32).ravel())
        for m in mats:
            me.materials.append(m)
        ob = bpy.data.objects.new(me.name, me)
        bpy.context.scene.collection.objects.link(ob)
        bpy.context.view_layer.objects.active = ob
        for x in bpy.context.selected_objects:
            x.select_set(False)
        ob.select_set(True)
        me.validate()
        me.set_sharp_from_angle(angle=math.radians(42))
        w = ob.modifiers.new("Normales", "WEIGHTED_NORMAL")
        w.keep_sharp, w.weight = True, 60
        bpy.ops.object.modifier_apply(modifier=w.name)
        occ = np.ones(len(me.loops))
        if ao:                                                 # ombre de contact, calculée par rayons, écrite dans les couleurs
            at = me.color_attributes.new("AO", "FLOAT_COLOR", "CORNER")
            me.color_attributes.active_color = at
            sc = bpy.context.scene
            sc.render.engine, sc.cycles.samples = "CYCLES", 48
            A_carte(sc)
            autres = [o for o in sc.objects if o is not ob and not o.hide_render]
            for o in autres:
                o.hide_render = True
            sol = bpy.data.objects.new("_sol", _sol_ao())
            sc.collection.objects.link(sol)
            if sc.world is None:
                sc.world = bpy.data.worlds.new("AO")
            sc.world.light_settings.distance = 0.7
            bpy.ops.object.bake(type="AO", target="VERTEX_COLORS")
            bpy.data.objects.remove(sol)
            for o in autres:
                o.hide_render = False
            b = np.zeros(len(me.loops) * 4, np.float32)
            at.data.foreach_get("color", b)
            occ = b.reshape(-1, 4)[:, 0]
            me.color_attributes.remove(at)
        idx = np.zeros(len(me.loops), np.int32)
        me.loops.foreach_get("vertex_index", idx)
        if ao:                                                 # une valeur par sommet : pas de cassure entre deux faces
            s, n = np.zeros(len(me.vertices)), np.zeros(len(me.vertices))
            np.add.at(s, idx, occ), np.add.at(n, idx, 1)
            occ = (0.5 * occ + 0.5 * (s / np.maximum(n, 1))[idx])
        feu = np.repeat(np.array(self.M) == 2, L)
        occ = np.where(feu, 0.35 * occ + 0.65, 0.22 + 0.78 * np.clip(occ, 0, 1))
        teinte = np.stack([occ ** 1.0, occ ** 1.05, occ ** 0.92], 1)      # les creux tirent un peu vers le violet, comme sur ses images
        cc = me.color_attributes.new("Couleur", "FLOAT_COLOR", "CORNER")
        cc.data.foreach_set("color", np.concatenate([np.sqrt(np.clip(C * teinte / PLEIN, 0, 1)), np.ones((len(C), 1))], 1).astype(np.float32).ravel())
        me.color_attributes.active_color = cc
        ob.select_set(False)
        t = sum(len(f) - 2 for f in self.F)
        d = V.max(0) - V.min(0)
        print(f"[mobilier] {me.name} : {t} triangles, {d[0]:.2f} x {d[1]:.2f} x {V[:, 2].max():.2f} m", flush=True)
        return ob


def A_carte(sc):
    p = bpy.context.preferences.addons["cycles"].preferences
    p.compute_device_type = "OPTIX"
    p.get_devices()
    for d in p.devices:
        d.use = True
    sc.cycles.device = "GPU"


def _sol_ao():
    me = bpy.data.meshes.new("_sol")
    me.from_pydata([(-19, -19, -0.002), (19, -19, -0.002), (19, 19, -0.002), (-19, 19, -0.002)], [], [(0, 1, 2, 3)])
    return me


def pivot(z, axe="Z"):
    return Matrix.Rotation(z, 4, axe)


# ---------------------------------------------------------------- morceaux communs
def lattes(o, x0, x1, poses, large, ep, col=BOIS):
    for k, (y, z, a) in enumerate(poses):
        t = col * (0.86 + 0.28 * o.rng.random()) * np.array((1, 1 + 0.05 * o.rng.normal(), 1))
        o.boite(((x0 + x1) / 2, y, z), (x1 - x0, large, ep), t, biseau=0.008, rot=pivot(a, "X"), rug=0.42)
        for x in (x0 + 0.13, x1 - 0.13):                       # les vis de laiton
            p = Matrix.Translation((x, y, z)) @ pivot(a, "X") @ Vector((0, 0, ep / 2 + 0.001))
            o.boule(tuple(p), 0.011, LAITON, ez=0.4, n=8, rug=0.3, met=0.9)


def banc(nom="Banc", L=1.9):
    o = Objet(nom, 3)
    for x in (-L / 2 + 0.12, L / 2 - 0.12):
        s = 1 if x > 0 else -1
        # pieds en fonte : deux courbes, l'accoudoir qui s'enroule, le montant du dossier
        o.tube([(x, -0.27, 0.03), (x, -0.255, 0.12), (x, -0.20, 0.26), (x, -0.21, 0.40)], [0.030, 0.024, 0.022, 0.026], FONTE, rug=0.45, met=0.35)
        o.tube([(x, 0.30, 0.03), (x, 0.27, 0.13), (x, 0.19, 0.27), (x, 0.17, 0.41)], [0.030, 0.024, 0.022, 0.026], FONTE, rug=0.45, met=0.35)
        o.tube([(x, -0.20, 0.28), (x, 0.0, 0.215), (x, 0.19, 0.28)], 0.017, FONTE, rug=0.45, met=0.35)
        o.tube([(x, -0.25, 0.405), (x, 0.0, 0.395), (x, 0.19, 0.405)], 0.024, FONTE, rug=0.45, met=0.35)
        o.tube([(x, 0.17, 0.40), (x, 0.215, 0.58), (x, 0.27, 0.78), (x, 0.315, 0.91)], [0.026, 0.024, 0.022, 0.024], FONTE, rug=0.45, met=0.35)
        o.tube([(x, 0.235, 0.655), (x, 0.08, 0.675), (x, -0.12, 0.665), (x, -0.235, 0.61), (x, -0.24, 0.52), (x, -0.215, 0.41)], 0.021, FONTE, rug=0.45, met=0.35)
        o.volute((x, -0.175, 0.60), 0.062, 1.2, 0.014, FONTE, plan="yz", sens=-1, depart=PI, rug=0.45, met=0.35)
        o.volute((x, 0.30, 0.925), 0.040, 1.1, 0.014, FONTE, plan="yz", sens=1, rug=0.45, met=0.35)
        for y in (-0.27, 0.30):
            o.tour([(0.058, 0), (0.058, 0.018), (0.038, 0.038), (0.030, 0.055)], FONTE, n=12, c=(x, y, 0), rug=0.45, met=0.35)
    lattes(o, -L / 2, L / 2, [(-0.225 + 0.098 * k, 0.436 - 0.010 * k + 0.018 * (k == 0) * -1, -0.05 + 0.02 * k) for k in range(5)], 0.086, 0.030)
    lattes(o, -L / 2, L / 2, [(0.205 + 0.030 * k, 0.545 + 0.105 * k, math.radians(74)) for k in range(4)], 0.086, 0.028)
    return o


def corbeille(nom="Corbeille"):
    o = Objet(nom, 5)
    f = dict(rug=0.45, met=0.35)
    o.tour([(0.25, 0), (0.25, 0.05), (0.225, 0.075), (0.21, 0.10)], FONTE, n=28, **f)
    o.tour([(0.185, 0.09), (0.185, 0.80)], FONTE * 0.35, n=24, rug=0.8)
    for k in range(22):
        a = 2 * PI * k / 22
        o.boite((0.212 * math.cos(a), 0.212 * math.sin(a), 0.45), (0.016, 0.036, 0.72), FONTE, biseau=0.006, rot=pivot(a), **f)
    for z in (0.14, 0.62):
        o.tour([(0.226, z - 0.018), (0.233, z - 0.010), (0.233, z + 0.010), (0.226, z + 0.018)], FONTE, n=28, **f)
        for k in range(0, 22, 2):
            a = 2 * PI * k / 22
            o.boule((0.236 * math.cos(a), 0.236 * math.sin(a), z), 0.010, LAITON, n=8, rug=0.3, met=0.9)
    o.tour([(0.20, 0.79), (0.245, 0.80), (0.250, 0.825), (0.245, 0.85), (0.205, 0.855), (0.19, 0.80)], FONTE, n=28, **f)
    for k in range(4):
        a = 2 * PI * (k + 0.5) / 4
        o.tube([(0.21 * math.cos(a), 0.21 * math.sin(a), 0.84), (0.215 * math.cos(a), 0.215 * math.sin(a), 0.99)], 0.013, FONTE, **f)
    o.tour([(0.262, 0.975), (0.268, 0.992), (0.255, 1.008), (0.20, 1.055), (0.12, 1.092), (0.045, 1.108), (1e-4, 1.11)], FONTE, n=28, cannelures=14, creux=0.035, plage=(1.0, 1.09), **f)
    o.pommeau((0, 0, 1.105), 0.032)
    return o


def lampadaire(nom="Lampadaire", double=False, h=4.2):
    o = Objet(nom, 7)
    f = dict(rug=0.42, met=0.35)
    o.tour([(0.24, 0), (0.24, 0.06), (0.20, 0.09), (0.185, 0.12), (0.185, 0.17), (0.20, 0.20), (0.155, 0.27), (0.120, 0.62), (0.112, 0.78), (0.135, 0.82), (0.135, 0.87), (0.095, 0.92)],
           FONTE, n=32, cannelures=8, creux=0.10, plage=(0.26, 0.79), **f)
    for z in (0.185, 0.845):
        o.tour([(0.142 if z > 0.5 else 0.204, z - 0.012), (0.150 if z > 0.5 else 0.212, z), (0.142 if z > 0.5 else 0.204, z + 0.012)], LAITON, n=28, rug=0.3, met=0.9)
    hf = h - (0.55 if double else 0.62)
    o.tour([(0.080, 0.90), (0.060, hf * 0.55), (0.056, hf * 0.56), (0.075, hf * 0.565), (0.075, hf * 0.585), (0.052, hf * 0.595), (0.044, hf - 0.10), (0.070, hf - 0.07), (0.070, hf - 0.03), (0.04, hf)],
           FONTE, n=20, cannelures=10, creux=0.12, plage=(0.95, hf * 0.55), **f)
    tetes = [(0, 0, hf)]
    if double:
        tetes = [(-0.52, 0, hf - 0.02), (0.52, 0, hf - 0.02)]
        o.tour([(0.04, hf), (0.055, hf + 0.05), (0.035, hf + 0.12), (0.03, hf + 0.30)], FONTE, n=14, **f)
        o.pommeau((0, 0, hf + 0.29), 0.04)
        for s in (-1, 1):
            o.tube([(s * 0.03, 0, hf - 0.42), (s * 0.20, 0, hf - 0.50), (s * 0.40, 0, hf - 0.42), (s * 0.52, 0, hf - 0.22), (s * 0.52, 0, hf - 0.02)], [0.030, 0.026, 0.023, 0.021, 0.024], FONTE, **f)
            o.volute((s * 0.235, 0, hf - 0.30), 0.125, 1.35, 0.017, FONTE, sens=-s, depart=-PI / 2, **f)
            o.volute((s * 0.42, 0, hf - 0.22), 0.055, 1.1, 0.012, FONTE, sens=s, depart=0 if s > 0 else PI, **f)
    for x, y, z in tetes:                                       # la lanterne : quatre vitres, un chapeau, une petite couronne de laiton
        o.tour([(0.05, z - 0.02), (0.085, z + 0.01), (0.085, z + 0.03), (0.115, z + 0.05)], FONTE, n=16, c=(x, y, 0), **f)
        v = dict(n=4, phase=PI / 4, c=(x, y, 0))
        o.tour([(0.118, z + 0.05), (0.190, z + 0.40)], lin("#FFE3A6"), rug=0.25, lampe=1.0, **v)
        for k in range(4):
            a = PI / 4 + k * PI / 2
            o.tube([(x + 0.125 * math.cos(a), y + 0.125 * math.sin(a), z + 0.045), (x + 0.200 * math.cos(a), y + 0.200 * math.sin(a), z + 0.41)], 0.011, FONTE, n=6, **f)
        o.tour([(0.225, z + 0.395), (0.232, z + 0.415), (0.225, z + 0.435), (0.150, z + 0.515), (0.080, z + 0.545), (0.075, z + 0.57), (0.03, z + 0.585)], FONTE, **dict(v, n=4), **f)
        o.pommeau((x, y, z + 0.575), 0.026)
        for k in range(4):
            a = k * PI / 2 + PI / 4
            o.boule((x + 0.215 * math.cos(a), y + 0.215 * math.sin(a), z + 0.455), 0.020, LAITON, ez=1.5, n=8, rug=0.3, met=0.9)
    return o


def lampadaire_moderne(nom="Lampadaire", h=4.2):
    """DA3 (28/12, image « véhicules et objets » du créateur) : mât fin gris anthracite, crosse courte vers la rue (-Y),
    tête plate dont le dessous éclaire. Même hauteur et même pied que l'ancien : la casse et les lumières ne changent pas."""
    o = Objet(nom, 7)
    anthracite, f = lin("#2C333A"), dict(rug=0.38, met=0.6)
    o.tour([(0.15, 0), (0.15, 0.03), (0.105, 0.06), (0.085, 0.10), (0.085, 0.55), (0.072, 0.58)], anthracite, n=20, **f)
    o.tour([(0.066, 0.56), (0.045, h - 0.30)], anthracite, n=16, **f)
    o.tour([(0.052, 0.90), (0.056, 0.92), (0.052, 0.94)], lin("#9AA3AB"), n=16, rug=0.3, met=0.9)
    o.tube([(0, 0, h - 0.34), (0, -0.02, h - 0.14), (0, -0.14, h - 0.02), (0, -0.34, h)], [0.045, 0.038, 0.033, 0.030], anthracite, n=12, **f)
    o.boite((0, -0.55, h - 0.005), (0.26, 0.48, 0.075), anthracite, biseau=0.03, **f)
    o.boite((0, -0.57, h - 0.048), (0.19, 0.36, 0.016), lin("#FFE3A6"), biseau=0.004, rug=0.25, lampe=1.0)
    return o


def fleurs(o, z, r, graine=4, lavande=True, geranium=True, lierre=True):
    """Une touffe vivante : feuilles, épis de lavande au centre, géraniums au bord, lierre qui retombe."""
    a = A.Arbre("f", graine)
    rng = a.rng
    a.touffe((0, 0, z + 0.02), (r * 1.02, r * 1.02, r * 0.62), 260, 0.105, A.OVALE, A.T_BUISSON, (0, 0, z - 0.2), r * 1.8, bas_z=-0.05, coeur=0.80)
    if geranium:
        B = rng.uniform(0, 2 * PI, 11)
        for b in B:
            c = np.array((r * 0.92 * math.cos(b), r * 0.92 * math.sin(b), z + r * rng.uniform(0.22, 0.52)))
            t = [lin("#8E1F1C"), lin("#D9342B"), lin("#F0573F"), lin("#FF8A6A")]
            a.touffe(c, (0.062, 0.062, 0.050), 26, 0.046, A.OVALE, t, c - (0, 0, 0.1), 0.18, bas_z=-0.4, coeur=0.7, large=1.6, tombe=0.1, dedans=0)
    if lavande:
        n = 46
        b = rng.uniform(0, 2 * PI, n)
        q = r * 0.62 * np.sqrt(rng.random(n))
        for i in range(n):
            p = np.array((q[i] * math.cos(b[i]), q[i] * math.sin(b[i]), z + r * 0.45))
            d = A.unit(np.array((p[0] * 0.9, p[1] * 0.9, 0.55)) + rng.normal(0, 0.05, 3))
            h = rng.uniform(0.20, 0.33)
            k = 9
            u = np.linspace(0.45, 1.0, k)
            base = p + d * h * u[:, None]
            c = rng.uniform(0, 2 * PI, k)
            axe = np.stack([np.cos(c), np.sin(c), np.full(k, 1.3)], 1) + d
            vio = np.outer(rng.uniform(0.8, 1.2, k), lin("#7A5CC8"))
            a.poser(A.FINE, base, axe, axe + (0, 0, 0.4), np.full(k, 0.052), np.tile(A.unit(d + (0, 0, 0.5)), (k, 1)), vio * 0.6, vio * 1.25, 2.6)
            a.poser(A.FINE, p[None], d[None], np.array([[1.0, 0.2, 0]]), np.array([h * 0.7]), d[None], lin("#4F7A38")[None], lin("#6E9A48")[None], 0.25)
    if lierre:
        for b in rng.uniform(0, 2 * PI, 9):
            L = rng.uniform(0.22, 0.46)
            n = int(L / 0.028)
            u = np.linspace(0, 1, n)
            dh = np.array((math.cos(b), math.sin(b), 0))
            base = dh * (r * 1.02 + 0.05 * np.sin(u * 3)[:, None]) + np.outer(z + 0.06 - L * u, (0, 0, 1)) + rng.normal(0, 0.022, (n, 3))
            axe = np.outer(np.ones(n), (0, 0, -1)) + dh * 0.5 + rng.normal(0, 0.5, (n, 3))
            v = rng.uniform(0.25, 0.9, n)[:, None]
            col = A.T_BUISSON[0] + (A.T_BUISSON[2] - A.T_BUISSON[0]) * v
            a.poser(A.LOBES, base, axe, np.tile(dh + (0, 0, 0.3), (n, 1)), rng.uniform(0.055, 0.085, n), np.tile(dh + (0, 0, 0.3), (n, 1)), col * 0.75, col * 1.2)
    o.feuillage(a)


def jardiniere(nom="Jardiniere"):
    o = Objet(nom, 9)
    o.tour([(0.40, 0), (0.40, 0.055), (0.365, 0.085), (0.350, 0.11), (0.395, 0.50), (0.405, 0.515), (0.450, 0.545), (0.455, 0.60), (0.440, 0.625), (0.385, 0.625), (0.375, 0.56)],
           PIERRE, n=8, phase=PI / 8, rug=0.85)
    o.tour([(0.38, 0.55), (0.02, 0.57)], lin("#4A3526"), n=8, phase=PI / 8, rug=0.95)
    for k in range(8):                                         # panneaux en creux et rosace de laiton
        a = k * PI / 4
        u = np.array((math.cos(a), math.sin(a)))
        for z, d in ((0.18, 0.352), (0.44, 0.384)):
            o.boite((u[0] * d, u[1] * d, z), (0.014, 0.22, 0.018), PIERRE * 1.05, biseau=0.005, rot=pivot(a), rug=0.85)
        if k % 2 == 0:
            o.tour([(0.050, 0), (0.046, 0.012), (0.028, 0.012), (0.024, 0.026), (1e-4, 0.030)], LAITON, n=14, c=(u[0] * 0.362, u[1] * 0.362, 0.31),
                   rot=pivot(a) @ pivot(PI / 2, "Y"), rug=0.3, met=0.9)
    fleurs(o, 0.60, 0.40)
    return o


def boite_lettres(nom="Boite_Lettres"):
    o = Objet(nom, 11)
    f = dict(rug=0.45, met=0.35)
    o.tour([(0.18, 0), (0.18, 0.05), (0.145, 0.075), (0.135, 0.11), (0.095, 0.17), (0.070, 0.30), (0.062, 0.62), (0.080, 0.66), (0.080, 0.69), (0.115, 0.72)], FONTE, n=24,
           cannelures=8, creux=0.14, plage=(0.16, 0.62), **f)
    j = dict(rug=0.38)
    o.boite((0, 0, 0.98), (0.42, 0.30, 0.50), JAUNE, biseau=0.025, seg=3, **j)
    o.boite((0, 0, 0.735), (0.46, 0.34, 0.035), JAUNE * 0.9, biseau=0.012, **j)
    o.boite((0, 0, 1.235), (0.47, 0.35, 0.035), JAUNE * 0.95, biseau=0.012, **j)
    o.boite((0, 0, 1.275), (0.40, 0.29, 0.055), JAUNE, biseau=0.024, seg=3, **j)
    o.boite((0, -0.152, 1.145), (0.30, 0.012, 0.038), NOIR, biseau=0.004, rug=0.8)
    o.boite((0, -0.168, 1.180), (0.34, 0.045, 0.014), JAUNE * 0.92, biseau=0.005, rot=pivot(-0.35, "X"), **j)
    for x, z, dx, dz in ((0, 1.055, 0.34, 0.012), (0, 0.805, 0.34, 0.012), (-0.17, 0.93, 0.012, 0.25), (0.17, 0.93, 0.012, 0.25)):
        o.boite((x, -0.153, z), (dx, 0.010, dz), JAUNE * 1.1, biseau=0.004, **j)
    o.tour([(0.040, 0), (0.036, 0.010), (0.020, 0.016), (1e-4, 0.018)], LAITON, n=16, c=(0, -0.150, 0.935), rot=pivot(PI / 2, "X"), rug=0.3, met=0.9)
    return o


def range_velo(nom="Range_Velo"):
    o = Objet(nom, 13)
    f = dict(rug=0.42, met=0.35)
    for x in (-0.62, 0.62):
        o.tour([(0.095, 0), (0.095, 0.03), (0.060, 0.055), (0.045, 0.10), (0.040, 0.86), (0.055, 0.885), (0.055, 0.905), (0.03, 0.92)], FONTE, n=16, c=(x, 0, 0), **f)
        o.pommeau((x, 0, 0.915), 0.034)
    for x in (-0.31, 0.0, 0.31):
        a = np.linspace(0, PI, 11)
        p = [(x - 0.115, 0, 0.05)] + [(x - 0.115 * math.cos(q), 0, 0.68 + 0.115 * math.sin(q)) for q in a] + [(x + 0.115, 0, 0.05)]
        o.tube(p, 0.019, FONTE, n=10, **f)
    o.tube([(-0.62, 0, 0.09), (0.62, 0, 0.09)], 0.017, FONTE, **f)
    velo(o, (0.16, 0.10, 0), 0.10)
    return o


def velo(o, c, lacet):
    """Vélo de ville, dans l'axe Y."""
    b = Objet("v", 2)
    V, M = lin("#2F6E58"), lin("#B9C0C4")
    for y in (-0.53, 0.53):
        a = np.linspace(0, 2 * PI, 32, endpoint=False)
        b.tube(np.stack([np.zeros(32), y + 0.335 * np.cos(a), 0.35 + 0.335 * np.sin(a)], 1), 0.016, NOIR, n=7, ferme=True, rug=0.8)
        b.tube(np.stack([np.zeros(32), y + 0.314 * np.cos(a), 0.35 + 0.314 * np.sin(a)], 1), 0.009, M, n=6, ferme=True, rug=0.3, met=0.8)
        for k in range(14):
            q = PI * 2 * k / 14
            b.tube([(0.014 * (-1) ** k, y, 0.35), (0, y + 0.31 * math.cos(q), 0.35 + 0.31 * math.sin(q))], 0.0022, M, n=3, rug=0.3, met=0.8)
        b.tube([(-0.04, y, 0.35), (0.04, y, 0.35)], 0.022, M, n=10, rug=0.3, met=0.8)
        q = np.linspace(0.15 * PI, 0.95 * PI, 14)
        g = np.stack([np.zeros(14), y + 0.368 * np.cos(q), 0.35 + 0.368 * np.sin(q)], 1)
        b.tube(g, 0.017, V, n=6, rug=0.35)
    p = dict(rug=0.32)
    ped, selle, tete, bas = (0, 0.10, 0.29), (0, 0.27, 0.76), (0, -0.36, 0.86), (0, -0.40, 0.68)
    b.tube([ped, selle], 0.017, V, **p), b.tube([ped, (0, -0.18, 0.40), bas], 0.020, V, **p), b.tube([(0, 0.225, 0.62), (0, -0.05, 0.56), tete], 0.015, V, **p)
    for x in (-0.035, 0.035):
        b.tube([(x * 0.4, 0.10, 0.29), (x, 0.53, 0.35)], 0.010, V, **p), b.tube([(x * 0.4, 0.25, 0.70), (x, 0.53, 0.35)], 0.009, V, **p)
        b.tube([(x * 0.8, -0.41, 0.66), (x, -0.47, 0.50), (x, -0.53, 0.35)], 0.012, V, **p)
        b.tube([(x, 0.53, 0.36), (x, 0.56, 0.735)], 0.005, M, rug=0.3, met=0.8)
        b.tube([(x * 1.8, 0.30, 0.74), (x * 1.8, 0.74, 0.74)], 0.006, M, rug=0.3, met=0.8)
    for y in (0.40, 0.52, 0.64, 0.73):
        b.tube([(-0.065, y, 0.74), (0.065, y, 0.74)], 0.005, M, rug=0.3, met=0.8)
    b.tube([bas, tete, (0, -0.33, 0.98)], 0.017, V, **p)
    b.tube([(-0.29, -0.16, 0.985), (-0.27, -0.24, 1.03), (-0.10, -0.33, 1.035), (0, -0.335, 0.99), (0.10, -0.33, 1.035), (0.27, -0.24, 1.03), (0.29, -0.16, 0.985)], 0.011, M, rug=0.3, met=0.8)
    for s in (-1, 1):
        b.tube([(s * 0.292, -0.15, 0.982), (s * 0.272, -0.232, 1.026)], 0.017, lin("#7A4526"), rug=0.7)
    b.tube([selle, (0, 0.29, 0.86)], 0.012, M, rug=0.3, met=0.8)
    b.boite((0, 0.31, 0.885), (0.15, 0.17, 0.055), lin("#8A4E2A"), biseau=0.024, seg=3, rug=0.5), b.boite((0, 0.17, 0.885), (0.055, 0.17, 0.045), lin("#8A4E2A"), biseau=0.02, seg=3, rug=0.5)
    b.tour([(0.085, -0.008), (0.090, 0), (0.085, 0.008)], M, n=20, c=(0.035, 0.10, 0.29), rot=pivot(PI / 2, "Y"), rug=0.3, met=0.8)
    for s in (-1, 1):
        b.tube([(s * 0.05, 0.10, 0.29), (s * 0.06, 0.10 + s * 0.13, 0.29 - s * 0.10)], 0.009, M, rug=0.3, met=0.8)
        b.boite((s * 0.105, 0.10 + s * 0.13, 0.29 - s * 0.10), (0.085, 0.055, 0.02), NOIR, biseau=0.005, rug=0.8)
    b.boule((0, -0.40, 0.90), 0.045, LAITON, n=12, rug=0.3, met=0.9)
    r = pivot(lacet) @ pivot(-0.10, "Y")
    for v, base in ((np.concatenate(b.V), 0),):
        o.V.append(v @ np.array(r.to_3x3()).T + np.asarray(c, float))
    o.F += [[i + o.n for i in f] for f in b.F]
    o.C += b.C
    o.R += b.R
    o.E += b.E
    o.M += b.M
    o.n += b.n


def parasol(o, c, r=1.45, h=2.45, toile=TOILE):
    x, y = c
    o.tube([(x, y, 0.70), (x, y, h + 0.05)], 0.022, BOIS, n=10, rug=0.45)
    n = 8
    for k in range(n):
        a0, a1 = 2 * PI * k / n, 2 * PI * (k + 1) / n
        m = 6
        v, f, cc = [], [], []
        for i in range(m + 1):
            t = i / m
            for j in range(m + 1):
                s = j / m
                a = a0 + (a1 - a0) * s
                q = r * t * (math.cos(PI / n) / math.cos((s - 0.5) * 2 * PI / n)) * (1 - 0.05 * math.sin(PI * s) * t)
                z = h - 0.42 * t ** 1.25 - 0.035 * math.sin(PI * s) * t
                v.append((x + q * math.cos(a), y + q * math.sin(a), z))
        f = [(i * (m + 1) + j, (i + 1) * (m + 1) + j, (i + 1) * (m + 1) + j + 1, i * (m + 1) + j + 1) for i in range(m) for j in range(m)]
        t = toile * (0.94 + 0.10 * (k % 2))
        o.ajouter(v, f, t, rug=0.85), o.ajouter(np.array(v) - (0, 0, 0.012), [q[::-1] for q in f], t * 0.72, rug=0.85)
        bord = [v[m * (m + 1) + j] for j in range(m + 1)]        # le volant, festonné
        w = bord + [(p[0], p[1], p[2] - 0.12 - 0.030 * math.sin(PI * 3 * j / m) ** 2) for j, p in enumerate(bord)]
        g = [(j, j + m + 1, j + m + 2, j + 1) for j in range(m)]
        o.ajouter(w, g, t * 0.96, rug=0.85, dos=True)
        o.tube([(x, y, h - 0.02), (x + r * 0.96 * math.cos(a0), y + r * 0.96 * math.sin(a0), h - 0.45)], 0.010, BOIS * 0.9, n=6, rug=0.5)
    o.pommeau((x, y, h + 0.02), 0.032)


def chaise(o, c, lacet):
    b = Objet("c", 4)
    R = lin("#C98A45")
    k = dict(rug=0.5)
    for s in (-1, 1):
        b.tube([(s * 0.19, -0.19, 0), (s * 0.175, -0.175, 0.44)], 0.014, R, **k)
        b.tube([(s * 0.20, 0.22, 0), (s * 0.18, 0.185, 0.45), (s * 0.19, 0.235, 0.68), (s * 0.155, 0.27, 0.86), (0, 0.285, 0.93)], 0.014, R, **k)
        b.tube([(s * 0.185, -0.18, 0.22), (s * 0.19, 0.20, 0.22)], 0.010, R, **k)
    b.tube([(-0.185, -0.18, 0.26), (0.185, -0.18, 0.26)], 0.010, R, **k)
    b.tour([(0.205, 0.432), (0.218, 0.445), (0.205, 0.462), (0.19, 0.462)], R, n=22, **k)
    n = 9                                                      # assise et dossier tressés : damier crème et sarcelle
    for quoi in (0, 1):
        for i in range(n):
            for j in range(n):
                u, v = (i + 0.5) / n * 2 - 1, (j + 0.5) / n * 2 - 1
                if u * u + v * v > 1.0:
                    continue
                t = CREME if (i + j) % 2 else SARCELLE * 0.9
                if quoi == 0:
                    b.boite((u * 0.20, v * 0.20, 0.458 + 0.006 * ((i + j) % 2)), (0.043, 0.043, 0.012), t, biseau=0.004, seg=1, rug=0.6)
                else:
                    b.boite((u * 0.15, 0.232 + 0.05 * (v + 1) / 2, 0.69 + v * 0.20), (0.032, 0.012, 0.043), t, biseau=0.004, seg=1, rot=pivot(-0.2, "X"), rug=0.6)
    r = pivot(lacet)
    o.V.append(np.concatenate(b.V) @ np.array(r.to_3x3()).T + np.asarray(c, float))
    o.F += [[i + o.n for i in f] for f in b.F]
    o.C += b.C
    o.R += b.R
    o.E += b.E
    o.M += b.M
    o.n += b.n


def terrasse(nom="Terrasse", toile=TOILE):
    o = Objet(nom, 15)
    f = dict(rug=0.42, met=0.35)
    for k in range(3):
        a = k * 2 * PI / 3 + 0.3
        o.tube([(0.03 * math.cos(a), 0.03 * math.sin(a), 0.14), (0.13 * math.cos(a), 0.13 * math.sin(a), 0.09), (0.24 * math.cos(a), 0.24 * math.sin(a), 0.02)], [0.03, 0.024, 0.026], FONTE, **f)
    o.tour([(0.045, 0.09), (0.055, 0.16), (0.034, 0.22), (0.030, 0.55), (0.055, 0.62), (0.10, 0.69)], FONTE, n=16, cannelures=8, creux=0.12, plage=(0.2, 0.56), **f)
    o.tour([(0.10, 0.69), (0.385, 0.69), (0.392, 0.700), (0.392, 0.715), (0.380, 0.726), (1e-4, 0.726)], lin("#F0EAE0"), n=36, rug=0.25)
    o.tour([(0.388, 0.690), (0.400, 0.696), (0.400, 0.716), (0.390, 0.721)], LAITON, n=36, rug=0.3, met=0.9)
    parasol(o, (0, 0), toile=toile)
    chaise(o, (-0.66, 0.06, 0), PI / 2 + 0.15), chaise(o, (0.66, -0.05, 0), -PI / 2 + 0.2)
    for x, y in ((-0.16, 0.10), (0.17, -0.08)):                 # deux tasses
        o.tour([(0.055, 0.727), (0.062, 0.733), (0.03, 0.735)], CREME, n=16, c=(x, y, 0), rug=0.25)
        o.tour([(0.020, 0.735), (0.033, 0.755), (0.036, 0.785), (0.031, 0.785), (0.025, 0.775), (1e-4, 0.775)], CREME, n=14, c=(x, y, 0), rug=0.25)
    return o


def affiche(o, rayon, z0, z1, a0, a1, motif):
    """Une affiche peinte, courbe, faite de formes simples (aucun texte)."""
    def pt(u, v, d):
        a = a0 + (a1 - a0) * u
        return ((rayon + d * 2.5) * math.cos(a), (rayon + d * 2.5) * math.sin(a), z0 + (z1 - z0) * v)

    def bande(f_bas, f_haut, col, d, n=16):
        v = [pt(i / n, f_bas(i / n), d) for i in range(n + 1)] + [pt(i / n, f_haut(i / n), d) for i in range(n + 1)]
        o.ajouter(v, [(i, i + 1, i + n + 2, i + n + 1) for i in range(n)], lin(col) if isinstance(col, str) else col, rug=0.55)

    def disque(u, v, r, col, d, n=20):
        k = (z1 - z0) / ((a1 - a0) * rayon)
        p = [pt(u, v, d)] + [pt(u + r * k * math.cos(q), v + r * math.sin(q), d) for q in np.linspace(0, 2 * PI, n, endpoint=False)]
        o.ajouter(p, [(0, 1 + i, 1 + (i + 1) % n) for i in range(n)], lin(col), rug=0.55)
    c = lambda x: (lambda u: x)  # noqa: E731
    bande(c(0), c(1), CREME, 0.0)
    if motif == 0:                                             # le port au soleil
        bande(lambda u: 0.30, c(0.955), "#8FC7DD", 0.002), disque(0.32, 0.80, 0.075, "#F6B93B", 0.004)
        bande(c(0.40), lambda u: 0.60 + 0.16 * math.exp(-((u - 0.68) / 0.17) ** 2) + 0.05 * math.sin(9 * u), "#6E8FB5", 0.004)
        bande(c(0.33), lambda u: 0.44 + 0.07 * abs(math.sin(7 * u)) + 0.06 * (u > 0.45), "#E8A15C", 0.006), bande(c(0.045), c(0.34), "#2F7FA6", 0.006)
        bande(c(0.045), lambda u: 0.10 + 0.42 * math.exp(-((u - 0.12) / 0.055) ** 2), "#24503C", 0.008)
    elif motif == 1:                                           # la feuille et le soleil rouge
        disque(0.55, 0.76, 0.115, "#D9552F", 0.003), bande(c(0.10), c(0.14), "#24505A", 0.003)
        for k in range(5):
            for s in (-1, 1):
                v0 = 0.18 + 0.085 * k
                n = 8
                p = [pt(0.5 + s * 0.30 * t * (1 - 0.1 * k), v0 + 0.10 * t + 0.030 * math.sin(PI * t), 0.004) for t in np.linspace(0, 1, n)]
                q = [pt(0.5 + s * 0.30 * t * (1 - 0.1 * k), v0 + 0.10 * t - 0.022 * math.sin(PI * t), 0.004) for t in np.linspace(0, 1, n)]
                f = [(i, i + 1, i + n + 1, i + n) for i in range(n - 1)]
                o.ajouter(p + q, f if s < 0 else [x[::-1] for x in f], lin("#2F5E4A"), rug=0.55)
    else:                                                      # la course de nuit
        bande(c(0.04), c(0.96), "#2B2F63", 0.002), disque(0.5, 0.66, 0.15, "#F2A65A", 0.004), bande(c(0.04), lambda u: 0.42 + 0.10 * abs(math.sin(11 * u)), "#4A3E86", 0.006)
        bande(lambda u: 0.04, lambda u: 0.30 - 0.18 * abs(u - 0.5), "#C84B6B", 0.008)


def couronne_fer(o, r, z, n, **f):
    """Frise de volutes et de fleurons de laiton autour d'un toit."""
    for k in range(n):
        a = 2 * PI * k / n
        u = Vector((math.cos(a), math.sin(a), 0))
        o.tour([(0.020, 0), (0.012, 0.05), (0.034, 0.085), (0.020, 0.12), (0.008, 0.165), (1e-4, 0.18)], LAITON, n=8, c=(u.x * r, u.y * r, z), rug=0.3, met=0.9)
        a2 = a + PI / n
        c = (math.cos(a2) * r, math.sin(a2) * r, z + 0.055)
        for s in (-1, 1):
            t = np.linspace(0, 1, 14)
            q = 0.050 * (1 - 0.8 * t)
            w = s * t * 2.2 * PI + PI / 2 - s * PI / 2
            d = s * 0.052 + q * np.cos(w)
            p = np.stack([c[0] - math.sin(a2) * d, c[1] + math.cos(a2) * d, c[2] + q * np.sin(w)], 1)
            o.tube(p, 0.008, FONTE, n=5, **f)


def dome(o, r, z, h, n, **f):
    p = [(r * math.cos(t) ** 0.85 if t < PI / 2 - 1e-3 else 1e-4, z + h * math.sin(t)) for t in np.linspace(0, PI / 2, 11)]
    o.tour(p, ZINC * np.array((0.62, 0.86, 0.95)), n=n * 4, cannelures=n, creux=0.045, rug=0.42, met=0.45)
    for k in range(n):
        a = 2 * PI * (k + 0.5) / n
        o.tube([(q * 1.012 * math.cos(a), q * 1.012 * math.sin(a), zz + 0.004) for q, zz in p[:-1]], 0.013, FONTE, n=6, **f)


def colonne(nom="Colonne_Affiches"):
    o = Objet(nom, 17)
    f = dict(rug=0.42, met=0.35)
    o.tour([(0.70, 0), (0.70, 0.10), (0.665, 0.14), (0.655, 0.34), (0.68, 0.37), (0.68, 0.43), (0.615, 0.49), (0.60, 0.56)], FONTE, n=40, **f)
    o.tour([(0.585, 0.55), (0.585, 2.62)], FONTE, n=40, **f)
    o.tour([(0.60, 2.58), (0.63, 2.63), (0.63, 2.68), (0.60, 2.71), (0.60, 2.84), (0.66, 2.89), (0.72, 2.92), (0.72, 2.98), (0.66, 3.01)], FONTE, n=40, **f)
    for z in (0.40, 2.655):
        o.tour([(0.685 if z < 1 else 0.633, z - 0.012), (0.694 if z < 1 else 0.642, z), (0.685 if z < 1 else 0.633, z + 0.012)], LAITON, n=40, rug=0.3, met=0.9)
    for k in range(3):
        a = 2 * PI * k / 3 - PI / 2
        affiche(o, 0.592, 0.66, 2.48, a - 0.86, a + 0.86, k)
        for s in (-1, 1):
            o.tube([(0.602 * math.cos(a + s * 0.89), 0.602 * math.sin(a + s * 0.89), z) for z in (0.62, 2.52)], 0.014, LAITON * 0.9, n=6, rug=0.35, met=0.9)
    couronne_fer(o, 0.655, 3.0, 12, **f)
    dome(o, 0.56, 3.0, 0.62, 12, **f)
    o.pommeau((0, 0, 3.60), 0.06)
    return o


def kiosque(nom="Kiosque"):
    o = Objet(nom, 19)
    f = dict(rug=0.42, met=0.35)
    n, R = 8, 1.42
    ap = R * math.cos(PI / n)                                  # distance du centre au milieu d'un pan
    P8 = dict(n=n, phase=PI / n)
    o.tour([(R + 0.08, 0), (R + 0.08, 0.10), (R + 0.02, 0.14)], FONTE * 0.9, **P8, **f)
    o.tour([(R - 0.03, 0.13), (R - 0.03, 0.92), (R + 0.05, 0.95), (R + 0.05, 1.00), (R - 0.06, 1.01)], FONTE, **P8, **f)
    o.tour([(R - 0.55, 0.9), (R - 0.55, 2.4)], lin("#5A4030"), **P8, rug=0.8)
    o.tour([(R - 0.02, 2.38), (R + 0.06, 2.42), (R + 0.06, 2.62), (R + 0.14, 2.66), (R + 0.20, 2.72), (R + 0.20, 2.80), (R + 0.10, 2.84)], FONTE, **P8, **f)
    cote = 2 * R * math.sin(PI / n)
    for k in range(n):
        a = 2 * PI * k / n - PI / 2
        r = pivot(a + PI / 2)
        u, t = np.array((math.cos(a), math.sin(a), 0)), np.array((-math.sin(a), math.cos(a), 0))
        ici = lambda d, x, z: tuple(u * d + t * x + (0, 0, z))  # noqa: E731
        b = a + PI / n                                         # poteau d'angle
        q = np.array((math.cos(b), math.sin(b), 0)) * (R - 0.01)
        o.tour([(0.055, 0.12), (0.055, 2.42)], FONTE, n=10, c=tuple(q), **f)
        for z in (0.20, 0.97, 2.36):
            o.tour([(0.060, -0.018), (0.069, 0), (0.060, 0.018)], LAITON, n=12, c=(q[0], q[1], z), rug=0.3, met=0.9)
        for x, z, dx, dz in ((0, 0.24, cote * 0.74, 0.022), (0, 0.84, cote * 0.74, 0.022), (-cote * 0.36, 0.54, 0.022, 0.61), (cote * 0.36, 0.54, 0.022, 0.61)):
            o.boite(ici(ap - 0.02, x, z), (dx, 0.022, dz), LAITON * 0.85, biseau=0.006, rot=r, rug=0.35, met=0.85)
        o.tour([(0.062, 0), (0.055, 0.014), (0.034, 0.014), (0.028, 0.030), (1e-4, 0.034)], LAITON, n=14, c=ici(ap - 0.015, 0, 0.54), rot=pivot(a) @ pivot(PI / 2, "Y"), rug=0.3, met=0.9)
        if k in (3, 4, 5):                                     # l'arrière : panneaux et affiches
            o.boite(ici(ap - 0.05, 0, 1.70), (cote * 0.95, 0.04, 1.40), FONTE, rot=r, **f)
            pan = Objet("p", 1)
            affiche(pan, 6.0, 1.10, 2.28, -0.075, 0.075, k - 3)
            v = np.concatenate(pan.V) - (6.0, 0, 0)
            o.V.append(v @ np.array(pivot(a).to_3x3()).T + u * (ap - 0.022))
            o.F += [[i + o.n for i in g] for g in pan.F]
            o.C += pan.C
            o.R += pan.R
            o.E += pan.E
            o.M += pan.M
            o.n += pan.n
            continue
        # la vitrine : étagères de journaux et de cartes, éclairées la nuit
        o.boite(ici(ap - 0.46, 0, 1.70), (cote * 0.70, 0.02, 1.36), lin("#C8894E"), rot=r, rug=0.7, lampe=0.10)
        for z in (1.22, 1.52, 1.82, 2.12):
            o.boite(ici(ap - 0.36, 0, z), (cote * 0.72, 0.22, 0.022), BOIS, biseau=0.005, rot=r, rug=0.5)
            for j in range(6):
                c = lin(["#D9552F", "#2F7FA6", "#F2B544", "#4F8A54", "#8A4F8E", "#F1E6CC"][int(o.rng.integers(6))])
                h = o.rng.uniform(0.17, 0.23)
                o.boite(ici(ap - 0.30 - 0.05 * o.rng.random(), (j - 2.5) * cote * 0.112, z + 0.012 + h / 2), (0.092, 0.012, h), c, biseau=0.002, seg=1,
                        rot=r @ pivot(-0.16, "X"), rug=0.5, lampe=0.10)
        o.boite(ici(ap - 0.10, 0, 1.03), (cote * 0.92, 0.34, 0.035), BOIS * 1.05, biseau=0.01, rot=r, rug=0.45)
        for j in range(3):                                     # piles de journaux
            m = int(o.rng.integers(3, 7))
            for i in range(m):
                o.boite(ici(ap - 0.10 + 0.01 * o.rng.normal(), (j - 1) * cote * 0.28, 1.056 + 0.018 * i), (0.22, 0.27, 0.016), CREME * (0.82 + 0.14 * o.rng.random()), biseau=0.004, seg=1,
                        rot=r @ pivot(0.06 * o.rng.normal()), rug=0.8)
        # le store rayé, avec son volant
        L, m = cote * 0.98, 10
        for i in range(m):
            x0, x1 = -L / 2 + L * i / m, -L / 2 + L * (i + 1) / m
            t0 = SARCELLE if i % 2 else CREME
            haut0, haut1 = ici(ap + 0.02, x0, 2.42), ici(ap + 0.02, x1, 2.42)
            e = 1.16
            bas0, bas1 = ici(ap + 0.62, x0 * e, 2.06), ici(ap + 0.62, x1 * e, 2.06)
            v0 = [haut0, haut1, bas1, bas0]
            o.ajouter(v0, [(0, 3, 2, 1)], t0, rug=0.85), o.ajouter(np.array(v0) - (0, 0, 0.012), [(0, 1, 2, 3)], t0 * 0.7, rug=0.85)
            w = [bas0, bas1] + [tuple(np.array(p) - (0, 0, 0.15)) for p in (bas1, bas0)]
            mil = tuple((np.array(bas0) + np.array(bas1)) / 2 - (0, 0, 0.19))
            v1 = [w[0], w[1], w[2], mil, w[3]]
            o.ajouter(v1, [(0, 4, 3, 2, 1)], t0 * 0.95, rug=0.85, dos=True)
    couronne_fer(o, R + 0.10, 2.83, 16, **f)
    dome(o, R - 0.06, 2.83, 0.92, 16, **f)
    o.tour([(0.20, 3.70), (0.20, 3.76), (0.14, 3.79), (0.10, 3.86)], FONTE, n=16, **f)
    o.pommeau((0, 0, 3.85), 0.085)
    return o


def abribus(nom="Abribus", L=3.4, P=1.35):
    o = Objet(nom, 21)
    f = dict(rug=0.42, met=0.35)
    h0, h1 = 2.35, 2.62
    for x in (-L / 2, L / 2):
        for y, h in ((-P / 2, h1), (P / 2, h0)):
            o.tour([(0.095, 0), (0.095, 0.05), (0.070, 0.08), (0.062, 0.34), (0.075, 0.37), (0.050, 0.41), (0.042, h - 0.16), (0.062, h - 0.13), (0.062, h - 0.08), (0.045, h - 0.05)], FONTE, n=16,
                   c=(x, y, 0), **f)
            o.tour([(0.066, h - 0.12), (0.073, h - 0.105), (0.066, h - 0.09)], LAITON, n=16, c=(x, y, 0), rug=0.3, met=0.9)
        s = 1 if x > 0 else -1
        o.volute((x - s * 0.20, -P / 2, h1 - 0.24), 0.13, 1.3, 0.016, FONTE, sens=s, depart=PI / 2, **f), o.volute((x - s * 0.20, P / 2, h0 - 0.24), 0.13, 1.3, 0.016, FONTE, sens=s, depart=PI / 2, **f)
        o.pommeau((x, -P / 2 - 0.02, h1 + 0.06), 0.045)
    # toit de verre bombé sur arceaux
    n, m = 9, 6
    y = np.linspace(-P / 2 - 0.34, P / 2 + 0.10, n)
    z = np.interp(y, [y[0], -P / 2, P / 2, y[-1]], [h1 + 0.02, h1 + 0.04, h0 + 0.02, h0 - 0.03]) + 0.10 * np.sin(np.linspace(0, PI, n))
    for i in range(m + 1):
        x = -L / 2 - 0.08 + (L + 0.16) * i / m
        o.tube([(x, a, b) for a, b in zip(y, z)], 0.021, FONTE, n=7, **f)
    v = [(-L / 2 - 0.08 + (L + 0.16) * i, a, b) for i in (0, 1) for a, b in zip(y, z)]
    g = [(j, j + n, j + n + 1, j + 1) for j in range(n - 1)]
    o.ajouter(v, g, VERRE, rug=0.12), o.ajouter(np.array(v) - (0, 0, 0.012), [q[::-1] for q in g], VERRE * 0.8, rug=0.12)
    for yy, zz in ((y[0], z[0]), (y[-1], z[-1])):
        o.boite((0, yy, zz), (L + 0.24, 0.05, 0.085), FONTE, biseau=0.015, **f)
        o.boite((0, yy - 0.026 * (1 if yy < 0 else -1), zz), (L + 0.20, 0.008, 0.016), LAITON, biseau=0.003, rug=0.3, met=0.9)
    # fond et petit côté : muret de pierre, vitres dépolies
    for i in range(3):
        x = -L / 2 + L * (i + 0.5) / 3
        o.boite((x, P / 2, 0.24), (L / 3 - 0.10, 0.09, 0.44), PIERRE, biseau=0.012, rug=0.85)
        o.boite((x, P / 2, 1.33), (L / 3 - 0.12, 0.018, 1.62), VERRE, biseau=0.003, rug=0.14)
        if i:
            o.boite((x - L / 6, P / 2, 1.18), (0.05, 0.05, 2.26), FONTE, biseau=0.01, **f)
    for zz in (0.49, 2.17):
        o.boite((0, P / 2, zz), (L, 0.055, 0.055), FONTE, biseau=0.012, **f)
    x = L / 2
    o.boite((x, 0, 0.24), (0.09, P - 0.14, 0.44), PIERRE, biseau=0.012, rug=0.85)
    o.boite((x, 0, 1.33), (0.05, P - 0.18, 1.62), FONTE, biseau=0.012, **f)
    for s in (-1, 1):
        pan = Objet("p", 1)
        affiche(pan, 9.0, 0.60, 2.08, -0.058, 0.058, 0 if s < 0 else 2)
        a = PI if s < 0 else 0.0
        o.V.append((np.concatenate(pan.V) - (9.0, 0, 0)) @ np.array(pivot(a).to_3x3()).T + (x + s * 0.034, 0, 0))
        o.F += [[i + o.n for i in g] for g in pan.F]
        o.C += pan.C
        o.R += pan.R
        o.E += [0.12] * len(pan.E)
        o.M += pan.M
        o.n += pan.n
    b = banc("b", 1.9)
    o.V.append(np.concatenate(b.V) + (-0.35, P / 2 - 0.42, 0))
    o.F += [[i + o.n for i in g] for g in b.F]
    o.C += b.C
    o.R += b.R
    o.E += b.E
    o.M += b.M
    o.n += b.n
    return o


def fontaine(nom="Fontaine"):
    o = Objet(nom, 23)
    p = dict(rug=0.82)

    def pierres(r0, r1, z0, z1, n, prof):
        """Une ceinture de blocs taillés, joints ouverts, chaque bloc a sa nuance."""
        for k in range(n):
            a0, a1 = 2 * PI * k / n + 0.004, 2 * PI * (k + 1) / n - 0.004
            t = PIERRE * (0.90 + 0.16 * o.rng.random()) * np.array((1, 0.985 + 0.03 * o.rng.random(), 0.95 + 0.08 * o.rng.random()))
            a = np.linspace(a0, a1, 5)
            v = np.concatenate([np.stack([r * np.cos(a), r * np.sin(a), np.full(5, z)], 1) for r, z in prof])
            m = len(prof)
            f = [(i * 5 + j, i * 5 + j + 1, (i + 1) * 5 + j + 1, (i + 1) * 5 + j) for i in range(m - 1) for j in range(4)]
            f += [tuple(i * 5 for i in range(m)), tuple(i * 5 + 4 for i in range(m - 1, -1, -1))]
            o.ajouter(v, f, t, **p)
    b = 0.02
    pierres(0, 0, 0, 0, 22, [(2.05, 0), (2.05, 0.30), (2.05 - b, 0.31), (2.05 - b, 0.32), (2.12, 0.34), (2.12, 0.42), (2.09, 0.45), (1.80, 0.45), (1.77, 0.42), (1.77, 0.10)])
    pierres(0, 0, 0, 0, 16, [(1.42, 0.10), (1.42, 0.22), (1.37, 0.26), (1.34, 0.30), (1.34, 0.86), (1.39, 0.90), (1.46, 0.94), (1.46, 1.02), (1.43, 1.05), (1.24, 1.05), (1.21, 1.02), (1.21, 0.5)])
    o.tour([(2.0, 0.02), (1.2, 0.03)], PIERRE * 0.7, n=32, **p)
    # le fût et les vasques
    o.tour([(0.50, 0.5), (0.50, 1.02), (0.46, 1.08), (0.38, 1.12), (0.36, 1.18), (0.40, 1.24), (0.40, 1.74), (0.36, 1.80), (0.30, 1.84), (0.26, 1.92), (0.30, 1.97)], PIERRE, n=32, **p)
    o.tour([(0.24, 1.94), (0.44, 2.00), (0.68, 2.10), (0.80, 2.20), (0.86, 2.24), (0.86, 2.31), (0.83, 2.33), (0.77, 2.33), (0.70, 2.26), (0.20, 2.20)], PIERRE * 1.02, n=48, cannelures=24, creux=0.045, plage=(1.99, 2.21), **p)
    o.tour([(0.22, 2.18), (0.24, 2.40), (0.19, 2.46), (0.16, 2.62), (0.14, 2.76), (0.18, 2.80)], PIERRE, n=24, cannelures=8, creux=0.10, plage=(2.45, 2.77), **p)
    o.tour([(0.13, 2.78), (0.26, 2.84), (0.37, 2.92), (0.40, 2.95), (0.40, 3.00), (0.37, 3.015), (0.31, 2.98), (0.10, 2.94)], PIERRE * 1.02, n=40, cannelures=20, creux=0.05, plage=(2.83, 2.93), **p)
    o.tour([(0.10, 2.92), (0.13, 3.08), (0.08, 3.14), (0.14, 3.24), (0.12, 3.33), (0.05, 3.42), (0.02, 3.50), (1e-4, 3.52)], PIERRE, n=20, **p)
    for k in range(4):                                         # quatre masques de lion simplifiés : crinière, mufle, yeux, gueule
        a = k * PI / 2 + PI / 4
        r = pivot(a + PI / 2)
        u, t = np.array((math.cos(a), math.sin(a), 0)), np.array((-math.sin(a), math.cos(a), 0))
        ici = lambda d, x, z: tuple(u * d + t * x + (0, 0, z))  # noqa: E731
        for i in range(12):
            q = 2 * PI * i / 12
            o.boule(ici(0.405, 0.145 * math.cos(q), 1.50 + 0.155 * math.sin(q)), 0.052, PIERRE * (0.88 + 0.12 * (i % 2)), n=10, **p)
        o.boule(ici(0.42, 0, 1.50), 0.125, PIERRE, n=18, **p), o.boule(ici(0.53, 0, 1.455), 0.062, PIERRE * 1.04, n=14, **p)
        o.boule(ici(0.585, 0, 1.475), 0.022, PIERRE * 0.7, n=10, **p), o.boule(ici(0.545, 0, 1.405), 0.030, PIERRE * 0.35, n=10, **p)
        for s in (-1, 1):
            o.boule(ici(0.515, s * 0.052, 1.535), 0.020, PIERRE * 0.45, n=8, **p), o.boule(ici(0.505, s * 0.052, 1.565), 0.030, PIERRE, ez=0.45, n=8, **p)
            o.boule(ici(0.44, s * 0.115, 1.625), 0.035, PIERRE, n=8, **p)
    e = dict(rug=0.06, mat=1)
    EAU, MOUSSE = lin("#3FA7B8"), lin("#E6F7F8")
    for r0, r1, z in ((1.79, 1.33, 0.375), (1.23, 0.44, 0.965), (0.79, 0.2, 2.285), (0.34, 0.1, 2.985)):
        n, m = 48, 5
        a = np.linspace(0, 2 * PI, n, endpoint=False)
        v = np.concatenate([np.stack([r * np.cos(a), r * np.sin(a), np.full(n, z)], 1) for r in np.linspace(r0, r1, m)])
        o.ajouter(v, [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(m - 1) for j in range(n)], EAU, **e)

    def filet(a, r0, z0, r1, z1, large, n=9):
        """Un filet d'eau qui tombe en courbe, et son écume."""
        u, t = np.array((math.cos(a), math.sin(a), 0)), np.array((-math.sin(a), math.cos(a), 0))
        v, c = [], []
        for i in range(n):
            q = i / (n - 1)
            p0 = u * (r0 + (r1 - r0) * q ** 0.55) + np.array((0, 0, z0 + 0.03 * math.sin(PI * min(1, q * 3)) - (z0 - z1) * q ** 1.7))
            w = large * (1 + 0.5 * q) * (1 + 0.12 * math.sin(9 * q + a * 3))
            v += [p0 - t * w, p0 + t * w, p0 + u * 0.012]
            c += [MOUSSE * 0.9, MOUSSE * 0.9, EAU * 1.5]
        f = [(i * 3, i * 3 + 3, i * 3 + 5, i * 3 + 2) for i in range(n - 1)] + [(i * 3 + 2, i * 3 + 5, i * 3 + 4, i * 3 + 1) for i in range(n - 1)]
        o.ajouter(v, f, np.array(c), dos=True, **e)
        for i in range(5):
            b = 2 * PI * i / 5
            o.boule(tuple(u * (r1 + 0.05 * math.cos(b)) + t * 0.05 * math.sin(b) + (0, 0, z1 + 0.01)), 0.035, MOUSSE, ez=0.55, n=8, **e)
    for k in range(12):
        filet(k * PI / 6 + 0.12, 0.85, 2.32, 1.03, 0.97, 0.020)
    for k in range(8):
        filet(k * PI / 4, 0.39, 3.005, 0.56, 2.29, 0.013)
    for k in range(4):
        filet(k * PI / 2 + PI / 4, 0.56, 1.40, 0.92, 0.97, 0.020)
    for k in range(8):
        filet(k * PI / 4 + 0.2, 1.45, 1.04, 1.60, 0.38, 0.040)
    return o


def potelet(nom="Potelet"):
    o = Objet(nom, 25)
    o.tour([(0.085, 0), (0.085, 0.04), (0.060, 0.07), (0.052, 0.12), (0.046, 0.72), (0.060, 0.76), (0.060, 0.80), (0.038, 0.83), (0.052, 0.88), (0.058, 0.93), (0.045, 0.98), (0.015, 1.005), (1e-4, 1.01)], FONTE, n=20,
           cannelures=8, creux=0.10, plage=(0.11, 0.73), rug=0.42, met=0.35)
    o.tour([(0.063, 0.767), (0.069, 0.780), (0.063, 0.793)], LAITON, n=20, rug=0.3, met=0.9)
    return o


def garde_corps(nom="Garde_Corps", L=2.0, h=0.98):
    """Un pan de garde-corps de 2 m : un poteau (au début), une main courante, des barreaux et une frise d'anneaux."""
    o = Objet(nom, 27)
    f = dict(rug=0.42, met=0.35)
    x0 = -L / 2
    o.tour([(0.070, 0), (0.070, 0.035), (0.048, 0.06), (0.040, 0.10), (0.036, h - 0.06), (0.052, h - 0.03), (0.052, h + 0.01), (0.03, h + 0.035)], FONTE, n=14, c=(x0, 0, 0), **f)
    o.pommeau((x0, 0, h + 0.03), 0.030)
    o.boite((0, 0, h - 0.02), (L, 0.058, 0.030), FONTE, biseau=0.010, **f), o.boite((0, 0, h - 0.20), (L, 0.026, 0.018), FONTE, biseau=0.004, **f)
    o.boite((0, 0, 0.11), (L, 0.032, 0.022), FONTE, biseau=0.005, **f)
    n = 14
    for k in range(1, n):
        x = x0 + L * k / n
        o.tube([(x, 0, 0.11), (x, 0, h - 0.20)], 0.0085, FONTE, n=6, **f)
        if k % 2:
            o.boule((x, 0, (h - 0.09) / 2), 0.019, FONTE, ez=1.6, n=8, **f)
    a = np.linspace(0, 2 * PI, 14, endpoint=False)
    for k in range(n):
        x = x0 + L * (k + 0.5) / n
        o.tube(np.stack([x + 0.066 * np.cos(a), np.zeros(14), h - 0.112 + 0.066 * np.sin(a)], 1), 0.0075, FONTE, n=5, ferme=True, **f)
    return o


def rond(nom, R=6.0, massifs=True):
    """Le sol d'une fontaine : dalles en cercles, bordure, et (grand modèle) quatre massifs fleuris entre les allées."""
    o = Objet(nom, 29)
    rng = o.rng
    p = dict(rug=0.8)

    def bloc(r0, r1, a0, a1, z0, z1, col, biseau=0.012):
        n = max(3, int((a1 - a0) * r1 / 0.35) + 2)
        a = np.linspace(a0, a1, n)
        prof = [(r1, z0), (r1, z1 - biseau), (r1 - biseau, z1), (r0 + biseau, z1), (r0, z1 - biseau), (r0, z0)]
        v = np.concatenate([np.stack([r * np.cos(a), r * np.sin(a), np.full(n, z)], 1) for r, z in prof])
        m = len(prof)
        f = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(m - 1) for j in range(n - 1)]
        f += [tuple(i * n for i in range(m)), tuple(i * n + n - 1 for i in range(m - 1, -1, -1))]
        o.ajouter(v, f, col, **p)
    rayons = np.arange(1.9, R - 0.25, 0.62)
    for k, r in enumerate(rayons):
        r1 = min(r + 0.62, R - 0.28)
        nb = int(2 * PI * r1 / 0.95)
        for i in range(nb):
            a0, d = 2 * PI * (i + 0.5 * (k % 2)) / nb, 2 * PI / nb
            j = 0.011 / r1
            t = lin(["#D9C39C", "#E3D0AB", "#CDB58D", "#D6BFA0", "#C9B49A"][int(rng.integers(5))]) * rng.uniform(0.92, 1.05)
            bloc(r + 0.011, r1 - 0.011, a0 + j, a0 + d - j, -0.30, 0.035 + 0.006 * rng.random(), t)
    nb = int(2 * PI * R / 1.1)
    for i in range(nb):
        a0, d = 2 * PI * i / nb, 2 * PI / nb
        bloc(R - 0.27, R, a0 + 0.002, a0 + d - 0.002, -0.30, 0.11, PIERRE * rng.uniform(0.92, 1.05), 0.02)
    if not massifs:
        return o
    for q in range(4):
        m0, m1 = q * PI / 2 + 0.24, (q + 1) * PI / 2 - 0.24
        ri, re = R + 0.02, R + 1.35
        nb = 7
        for i in range(nb):
            a0, d = m0 + (m1 - m0) * i / nb, (m1 - m0) / nb
            bloc(re - 0.16, re, a0 + 0.002, a0 + d - 0.002, -0.30, 0.30, PIERRE * rng.uniform(0.92, 1.05), 0.02)
            bloc(ri, ri + 0.16, a0 + 0.002, a0 + d - 0.002, -0.30, 0.30, PIERRE * rng.uniform(0.92, 1.05), 0.02)
        for a in (m0, m1):
            o.boite(((ri + re) / 2 * math.cos(a), (ri + re) / 2 * math.sin(a), 0.0), (re - ri, 0.16, 0.62), PIERRE, biseau=0.02, rot=pivot(a), **p)
        bloc(ri + 0.1, re - 0.1, m0, m1, -0.2, 0.24, lin("#4A3526"), 0.01)
        ab = A.Arbre("m", 40 + q)                              # le massif : hortensias, lavande, géraniums
        for i in range(8):
            a = m0 + (m1 - m0) * (i + 0.5) / 8
            c = np.array(((ri + re) / 2 * math.cos(a), (ri + re) / 2 * math.sin(a), 0.33))
            ab.touffe(c, (0.52, 0.52, 0.30), 95, 0.17, A.OVALE, A.T_BUISSON, c - (0, 0, 0.3), 0.7, bas_z=-0.25, coeur=0.8, large=1.2)
            fleur = [("#7A2F86", "#B65AC0", "#E59BE0", "#FFD3F5"), ("#8E1F1C", "#D9342B", "#F0573F", "#FF8A6A"), ("#3E3C9E", "#6A6AD6", "#9AA2F0", "#D9E0FF"), ("#B0641A", "#F0A02E", "#FFCB55", "#FFE99A")][(i + q) % 4]
            for _ in range(7):
                u, w = ab.rng.uniform(0, 2 * PI), 0.36 * math.sqrt(ab.rng.random())
                b = c + (w * math.cos(u), w * math.sin(u), 0.27 + 0.05 * ab.rng.random() - 0.25 * w * w)
                ab.touffe(b, (0.105, 0.105, 0.085), 30, 0.062, A.OVALE, tuple(lin(x) for x in fleur), b - (0, 0, 0.1), 0.2, bas_z=-0.3, coeur=0.75, large=1.6, tombe=0.05, dedans=0)
        o.feuillage(ab)
    return o


def fosse(nom="Fosse_Arbre", c=1.5):
    """La fosse d'un arbre planté dans un trottoir : un cadre de fonte, la terre au pied du tronc, une grille à barreaux tout autour."""
    o = Objet(nom, 31)
    f = dict(rug=0.55, met=0.3)
    h = c / 2
    for s in (-1, 1):
        o.boite((0, s * (h - 0.03), 0.012), (c, 0.06, 0.055), FONTE * 0.8, biseau=0.008, **f), o.boite((s * (h - 0.03), 0, 0.012), (0.06, c, 0.055), FONTE * 0.8, biseau=0.008, **f)
    a = np.linspace(0, 2 * PI, 28, endpoint=False)              # la terre, un peu bombée
    q = (0.66 * h, 0.40 * h, 0.05)
    v = np.concatenate([np.stack([r * np.cos(a), r * np.sin(a), np.full(28, z) + 0.006 * np.sin(5 * a + k)], 1) for k, (r, z) in enumerate(zip(q, (0.004, 0.035, 0.055)))])
    o.ajouter(v, [(i * 28 + j, i * 28 + (j + 1) % 28, (i + 1) * 28 + (j + 1) % 28, (i + 1) * 28 + j) for i in range(2) for j in range(28)], lin("#5A4330"), rug=0.95)
    o.boite((0, 0, -0.02), (c - 0.08, c - 0.08, 0.02), lin("#3A2C20"), biseau=0, rug=0.95)
    o.tube(np.stack([0.66 * h * np.cos(a), 0.66 * h * np.sin(a), np.full(28, 0.022)], 1), 0.016, FONTE * 0.8, n=6, ferme=True, **f)
    n = 52
    for k in range(n):                                          # les barreaux, du rond central au cadre
        b = 2 * PI * k / n
        u = np.array((math.cos(b), math.sin(b)))
        r1 = (h - 0.06) / max(abs(u[0]), abs(u[1]))
        m, L = (0.66 * h + r1) / 2, r1 - 0.66 * h
        if L > 0.03:
            o.boite((u[0] * m, u[1] * m, 0.020), (L, 0.022, 0.022), FONTE * 0.8, biseau=0.003, seg=1, rot=pivot(b), **f)
    return o


def bac_tri(nom="Bac_Tri"):
    """Point de tri : trois bacs de fonte à couvercle de couleur (jaune, vert, bleu), sans aucun texte."""
    o = Objet(nom, 33)
    f = dict(rug=0.45, met=0.35)
    o.boite((0, 0, 0.05), (1.62, 0.62, 0.10), FONTE * 0.8, biseau=0.015, **f)
    for k, c in enumerate(("#D9A52E", "#3E7A4A", "#3A6E96")):
        x, c = (k - 1) * 0.52, lin(c)
        o.boite((x, 0, 0.56), (0.48, 0.54, 0.92), FONTE, biseau=0.03, seg=3, **f)
        for i in range(5):                                      # lattes de façade
            o.boite((x + (i - 2) * 0.082, -0.272, 0.50), (0.052, 0.014, 0.66), FONTE * 1.15, biseau=0.005, seg=1, **f)
        o.boite((x, 0.0, 1.045), (0.50, 0.57, 0.05), c, biseau=0.018, rug=0.45)
        o.boite((x, 0.02, 1.095), (0.42, 0.44, 0.07), c * 1.05, biseau=0.03, seg=3, rug=0.45)
        o.boite((x, -0.279, 0.945), (0.30, 0.012, 0.085), NOIR, biseau=0.02, rug=0.8), o.boite((x, -0.284, 0.875), (0.36, 0.022, 0.018), c, biseau=0.005, rug=0.45)
    for s in (-1, 1):
        o.tour([(0.045, 0), (0.045, 0.03), (0.030, 0.05), (0.028, 1.10), (0.04, 1.13)], FONTE, n=12, c=(s * 0.83, 0, 0.02), **f)
        o.pommeau((s * 0.83, 0, 1.14), 0.028)
    return o


def fleurs_basses(nom, teintes, graine):
    """Une touffe de fleurs de massif, 80 cm de large, 45 cm de haut : pour les parterres et le grand rond-point."""
    o = Objet(nom, graine)
    a = A.Arbre("f", graine)
    a.touffe((0, 0, 0.10), (0.42, 0.42, 0.24), 120, 0.15, A.OVALE, A.T_BUISSON, (0, 0, -0.2), 0.7, bas_z=-0.4, coeur=0.85, large=1.2)
    for i in range(9):
        b, r = i * 2.39996 + a.rng.uniform(-0.2, 0.2), 0.36 * math.sqrt((i + 0.5) / 9)
        c = np.array((r * math.cos(b), r * math.sin(b), 0.36 + 0.04 * a.rng.random() - 0.5 * r * r))
        a.touffe(c, (0.10, 0.10, 0.08), 28, 0.060, A.OVALE, tuple(lin(x) for x in teintes), c - (0, 0, 0.1), 0.2, bas_z=-0.3, coeur=0.75, large=1.6, tombe=0.05, dedans=0)
    o.feuillage(a)
    return o


OBJETS = {"Fosse_Arbre": fosse, "Bac_Tri": bac_tri, "Fleurs_Rose": lambda n: fleurs_basses(n, ("#7A2F56", "#B0587E", "#D793AE", "#F0CBD8"), 51),
          "Fleurs_Blanc": lambda n: fleurs_basses(n, ("#9A958A", "#D5D0C2", "#F0ECE0", "#FFFDF5"), 52), "Fleurs_Rouge": lambda n: fleurs_basses(n, ("#6E1D1C", "#A8352E", "#C9553F", "#E08A6C"), 53),
          "Fleurs_Violet": lambda n: fleurs_basses(n, ("#40386E", "#6A60A0", "#978FC2", "#C9C4E4"), 54), "Rond_Fleuri": lambda n: rond(n), "Rond_Petit": lambda n: rond(n, 4.0, False), "Garde_Corps": garde_corps, "Banc": banc, "Corbeille": corbeille, "Lampadaire": lampadaire_moderne, "Lampadaire_Double": lambda n: lampadaire(n, True), "Jardiniere": jardiniere,
          "Boite_Lettres": boite_lettres, "Range_Velo": range_velo, "Terrasse": terrasse, "Terrasse_Rouge": lambda n: terrasse(n, lin("#D2573F")), "Colonne_Affiches": colonne,
          "Kiosque": kiosque, "Abribus": abribus, "Fontaine": fontaine, "Potelet": potelet}


def matieres():
    """Les trois matières, en version Blender (contrôle)."""
    sortie = []
    for nom in ("Peint", "Eau"):
        m = A.matiere("OBJ_" + nom)
        nt = m.node_tree
        b = nt.nodes["Principled BSDF"]
        nt.links.new(b.outputs[0], nt.nodes["Material Output"].inputs[0])
        uv, sep = nt.nodes.new("ShaderNodeUVMap"), nt.nodes.new("ShaderNodeSeparateXYZ")
        uv.uv_map = "Matiere"
        nt.links.new(uv.outputs[0], sep.inputs[0]), nt.links.new(sep.outputs[0], b.inputs["Roughness"]), nt.links.new(sep.outputs[1], b.inputs["Metallic"])
        sortie.append(m)
    return sortie + [A.matiere("OBJ_Feuilles")]


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    noms = list(OBJETS) if args[0] == "tous" else args[0].split(",")
    d = os.path.join(A.SORTIE, "fbx_obj")
    os.makedirs(d, exist_ok=True)
    mats, objets = matieres(), []
    for nom in noms:
        ob = OBJETS[nom](nom).objet(mats)
        objets.append(ob)
        if "fbx" in args:
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            bpy.ops.export_scene.fbx(filepath=os.path.join(d, ob.name + ".fbx"), use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                                     apply_scale_options="FBX_SCALE_NONE", mesh_smooth_type="OFF", add_leaf_bones=False, bake_anim=False, path_mode="AUTO",
                                     axis_forward="-Y", axis_up="Z", colors_type="LINEAR")
    if "rendu" in args:
        for ob in objets:                                      # de trois quarts, comme la planche
            ob.rotation_euler = (0, 0, math.radians(-24))
            bpy.context.view_layer.update()
        A.rendre(objets, args[args.index("rendu") + 1])


if __name__ == "__main__":
    main()
