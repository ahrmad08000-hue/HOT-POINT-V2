"""DA6 (30/12) : la gare centrale au style de la charte DA3 (formes épaisses, arêtes arrondies, couleurs peintes, brique, métal
vert pétrole, grande horloge), dans l'emprise de l'ancienne boîte (ligne GARE_1 de Batiments_VilleNeuve.csv).

  BLENDER_USER_EXTENSIONS=<dossier vide> blender -b --factory-startup --python Tools/ville_neuve/blender/gare.py -- [options]
  --variante A|B|C   A « grande verrière » (retenue), B « campanile », C « halle de fer »
  --rendu <dossier>  deux images de la proposition (face et trois quarts)
  --fbx <dossier>    VN_Gare.fbx (plein) et VN_Gare_Verre.fbx (vitres, à part : pas de Nanite sur le translucide)

Repère de travail : u le long de la façade, v vers la rue (façade à v = +D/2), z depuis le sol fini. Le passage au repère du plan
est fait à la fin (lacet de la ligne du CSV)."""
import csv
import math
import random
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).parent))
import commun as C  # noqa: E402

ARRONDI = 0.07      # le même chanfrein partout (charte DA3, règle 2)

# matière -> (couleur, rugosité, métal, lumière) : reprises dans Unreal par poser_gare.py (M_VN_Peinte)
MATIERES = {
    "VN_Gare_Brique": ("#9C5645", 0.85, 0.0, 0.0),
    "VN_Gare_BriqueSombre": ("#7E4334", 0.85, 0.0, 0.0),
    "VN_Gare_Pierre": ("#CFC8B8", 0.8, 0.0, 0.0),
    "VN_Gare_Socle": ("#8D8F92", 0.8, 0.0, 0.0),
    "VN_Gare_Vert": ("#2F6459", 0.4, 0.45, 0.0),
    "VN_Gare_Zinc": ("#66798B", 0.45, 0.35, 0.0),
    "VN_Gare_Or": ("#C9A14A", 0.35, 0.8, 0.0),
    "VN_Gare_Cadran": ("#F2ECDC", 0.5, 0.0, 0.25),
    "VN_Gare_Noir": ("#26282B", 0.5, 0.0, 0.0),
    "VN_Gare_Int": ("#C89C6E", 0.9, 0.0, 0.25),
    "VN_Gare_IntSol": ("#A98466", 0.7, 0.0, 0.08),
    "VN_Gare_IntSombre": ("#5B4A42", 0.9, 0.0, 0.05),
    "VN_Gare_Bois": ("#8A6242", 0.6, 0.0, 0.08),
    "VN_Gare_Toile": ("#3E6E64", 0.8, 0.0, 0.0),
    "VN_Gare_Rouge": ("#A8483D", 0.7, 0.0, 0.05),
    "VN_Gare_Bleu": ("#4F6F93", 0.7, 0.0, 0.05),
    "VN_Gare_Lampe": ("#FFD59A", 0.6, 0.0, 3.0),
    "VN_Gare_Verre": ("#8FB6CC", 0.08, 0.3, 0.0),
    "VN_Gare_Vitrage": ("#8FB3C4", 0.14, 0.55, 0.0),
}


class Atelier:
    """Des volumes par matière, réunis à la fin en deux objets (plein et vitres)."""

    def __init__(self):
        self.bm = {}

    def _bm(self, mat):
        if mat not in self.bm:
            self.bm[mat] = bmesh.new()
        return self.bm[mat]

    def solide(self, pts, faces, mat):
        bm = self._bm(mat)
        vs = [bm.verts.new(p) for p in pts]
        for f in faces:
            bm.faces.new([vs[i] for i in f])

    def boite(self, u0, u1, v0, v1, z0, z1, mat):
        u0, u1 = sorted((u0, u1))
        v0, v1 = sorted((v0, v1))
        if u1 - u0 < 0.005 or v1 - v0 < 0.005 or z1 - z0 < 0.005:
            return
        p = [(u0, v0, z0), (u1, v0, z0), (u1, v1, z0), (u0, v1, z0), (u0, v0, z1), (u1, v0, z1), (u1, v1, z1), (u0, v1, z1)]
        self.solide(p, [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], mat)

    def extrude(self, poly, a0, a1, mat, axe="v"):
        """poly : [(s, z)] ; extrudé de a0 à a1 le long de v (poly en u, z) ou de u (poly en v, z)."""
        aire = sum(poly[i][0] * poly[(i + 1) % len(poly)][1] - poly[(i + 1) % len(poly)][0] * poly[i][1] for i in range(len(poly)))
        if aire < 0:
            poly = poly[::-1]
        n = len(poly)
        if axe == "v":
            pts = [(s, a0, z) for s, z in poly] + [(s, a1, z) for s, z in poly]
        else:
            pts = [(a0, s, z) for s, z in poly] + [(a1, s, z) for s, z in poly]
        faces = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))]
        faces += [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)]
        if axe == "u":
            faces = [f[::-1] for f in faces]
        self.solide(pts, faces, mat)

    def disque(self, u, z, r, v0, v1, mat, n=40):
        self.extrude([(u + r * math.cos(2 * math.pi * i / n), z + r * math.sin(2 * math.pi * i / n)) for i in range(n)], v0, v1, mat)

    def anneau(self, u, z, r0, r1, v0, v1, mat, a0=0.0, a1=2 * math.pi, n=40, joint=0.0):
        """Un anneau (ou un arc) en claveaux séparés."""
        for i in range(n):
            t0 = a0 + (a1 - a0) * i / n + joint
            t1 = a0 + (a1 - a0) * (i + 1) / n - joint
            poly = [(u + r0 * math.cos(t0), z + r0 * math.sin(t0)), (u + r1 * math.cos(t0), z + r1 * math.sin(t0)),
                    (u + r1 * math.cos(t1), z + r1 * math.sin(t1)), (u + r0 * math.cos(t1), z + r0 * math.sin(t1))]
            self.extrude(poly, v0, v1, mat)

    def objets(self, nom, matieres, matrice, chanfrein=True):
        """Un objet par jeu de matières, chanfreiné, normales pondérées."""
        me = bpy.data.meshes.new(nom)
        bm = bmesh.new()
        for i, mat in enumerate(matieres):
            avant = len(bm.faces)
            temp = bpy.data.meshes.new("t")
            self.bm[mat].to_mesh(temp)
            bm.from_mesh(temp)
            bm.faces.ensure_lookup_table()
            for f in bm.faces[avant:]:
                f.material_index = i
            bpy.data.meshes.remove(temp)
        bm.to_mesh(me)
        bm.free()
        for mat in matieres:
            me.materials.append(materiau(mat))
        ob = bpy.data.objects.new(nom, me)
        bpy.context.scene.collection.objects.link(ob)
        if chanfrein:
            for p in me.polygons:
                p.use_smooth = True
            ch = ob.modifiers.new("chanfrein", "BEVEL")
            ch.width, ch.segments, ch.limit_method, ch.angle_limit = ARRONDI, 1, "ANGLE", math.radians(40)
            ch.use_clamp_overlap, ch.harden_normals = True, True
            bpy.context.view_layer.objects.active = ob
            ob.select_set(True)
            bpy.ops.object.modifier_apply(modifier="chanfrein")
            ob.select_set(False)
        ob.data.transform(matrice)
        return ob


def materiau(nom):
    m = bpy.data.materials.get(nom)
    if m:
        return m
    couleur, rugo, metal, lumiere = MATIERES[nom]
    m = bpy.data.materials.new(nom)
    m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = (*C.lineaire(couleur), 1.0)
    b.inputs["Roughness"].default_value = rugo
    b.inputs["Metallic"].default_value = metal
    if lumiere:
        b.inputs["Emission Color"].default_value = (*C.lineaire(couleur), 1.0)
        b.inputs["Emission Strength"].default_value = lumiere
    if nom.endswith("_Verre"):
        b.inputs["Alpha"].default_value = 0.28
        m.surface_render_method = "BLENDED"
    return m


# ---------------------------------------------------------------- éléments d'architecture (façade tournée vers +v)

def mur_perce(a, u0, u1, z0, z1, vf, ep, baies, mat):
    """Un mur de u0 à u1, face avant à v = vf, percé : baies = [(centre, largeur, appui, haut, en_arc)] de gauche à droite."""
    x = u0
    for c, w, s, t, arc in baies:
        g, d = c - w / 2, c + w / 2
        a.boite(x, g, vf - ep, vf, z0, z1, mat)
        a.boite(g, d, vf - ep, vf, z0, s, mat)
        if arc:
            r = w / 2
            n = 20
            poly = [(g, z1), (g, t - r)] + [(c - r * math.cos(math.pi * i / n), t - r + r * math.sin(math.pi * i / n))
                                             for i in range(1, n)] + [(d, t - r), (d, z1)]
            a.extrude(poly, vf - ep, vf, mat)
        else:
            a.boite(g, d, vf - ep, vf, t, z1, mat)
        x = d
    a.boite(x, u1, vf - ep, vf, z0, z1, mat)


def fenetre(a, c, w, s, t, vf, arc, travers=2, meneaux=1, cadre=0.28, pierre="VN_Gare_Pierre", porte=False):
    """Cadre de pierre épais, appui saillant, croisillons de métal vert, vitre en retrait."""
    g, d, r = c - w / 2, c + w / 2, w / 2
    spring = t - r if arc else t
    a.boite(g - cadre, g, vf - 0.3, vf + 0.14, s, spring, pierre)
    a.boite(d, d + cadre, vf - 0.3, vf + 0.14, s, spring, pierre)
    if arc:
        a.anneau(c, spring, r, r + cadre, vf - 0.3, vf + 0.14, pierre, 0.0, math.pi, n=11, joint=0.008)
        a.boite(c - 0.22, c + 0.22, vf - 0.3, vf + 0.24, t - 0.05, t + cadre + 0.18, pierre)     # clé
        for du in (-r - cadre - 0.08, r + 0.0):
            a.boite(c + du, c + du + cadre + 0.08, vf - 0.3, vf + 0.2, spring - 0.14, spring + 0.14, pierre)
    else:
        a.boite(g - cadre - 0.12, d + cadre + 0.12, vf - 0.3, vf + 0.2, t, t + cadre, pierre)
        a.boite(c - 0.2, c + 0.2, vf - 0.3, vf + 0.26, t - 0.06, t + cadre + 0.1, pierre)
    if not porte:
        a.boite(g - cadre - 0.1, d + cadre + 0.1, vf - 0.3, vf + 0.3, s - 0.22, s, pierre)       # appui
    vv = vf - 0.24
    for k in range(1, meneaux + 1):
        x = g + w * k / (meneaux + 1)
        haut = spring + (math.sqrt(max(r * r - (x - c) ** 2, 0.0)) if arc else 0.0)
        a.boite(x - 0.05, x + 0.05, vv - 0.05, vv + 0.05, s, haut, "VN_Gare_Vert")
    for k in range(1, travers + 1):
        z = s + (spring - s) * k / travers
        if arc or k < travers:
            a.boite(g, d, vv - 0.05, vv + 0.05, z - 0.05, z + 0.05, "VN_Gare_Vert")
    for x in (g, d - 0.1):
        a.boite(x, x + 0.1, vv - 0.06, vv + 0.06, s, spring, "VN_Gare_Vert")
    a.boite(g, d, vv - 0.06, vv + 0.06, s, s + 0.12, "VN_Gare_Vert")
    if arc:
        a.anneau(c, spring, r - 0.12, r, vv - 0.06, vv + 0.06, "VN_Gare_Vert", 0.0, math.pi, n=16)
        poly = [(g, s), (d, s)] + [(c + r * math.cos(math.pi * i / 16), spring + r * math.sin(math.pi * i / 16)) for i in range(17)]
        a.extrude(poly, vv - 0.012, vv + 0.012, "VN_Gare_Verre")
    else:
        a.boite(g, d, vv - 0.06, vv + 0.06, t - 0.12, t, "VN_Gare_Vert")
        a.boite(g, d, vv - 0.012, vv + 0.012, s, t, "VN_Gare_Verre")
    if porte:
        a.boite(c - 0.08, c + 0.08, vv - 0.08, vv + 0.1, s, s + 2.9, "VN_Gare_Vert")
        a.boite(g, d, vv - 0.08, vv + 0.1, s + 2.9, s + 3.15, "VN_Gare_Vert")
        for x in (c - 0.35, c + 0.3):
            a.boite(x, x + 0.05, vv + 0.08, vv + 0.16, s + 1.0, s + 1.5, "VN_Gare_Or")


def salle(a, g, d, vf, prof, haut, genre, rng):
    """La profondeur visible derrière une baie : sol, fond, côtés, plafond, comptoir, étagères, lampe."""
    v0, v1 = vf - prof, vf - 0.5
    a.boite(g, d, v0, v1, -0.02, 0.04, "VN_Gare_IntSol")
    a.boite(g, d, v0 - 0.15, v0, 0.0, haut, "VN_Gare_Int")
    for x in (g - 0.1, d):
        a.boite(x, x + 0.1, v0, v1, 0.0, haut, "VN_Gare_IntSombre")
    a.boite(g, d, v0, v1, haut, haut + 0.1, "VN_Gare_IntSombre")
    c, w = (g + d) / 2, d - g
    a.boite(c - 0.12, c + 0.12, v0 + prof * 0.45, v0 + prof * 0.55, haut - 0.75, haut - 0.6, "VN_Gare_Lampe")
    a.boite(c - 0.02, c + 0.02, v0 + prof * 0.49, v0 + prof * 0.51, haut - 0.6, haut, "VN_Gare_Noir")
    accent = rng.choice(["VN_Gare_Rouge", "VN_Gare_Bleu", "VN_Gare_Toile"])
    if genre == "guichets":
        a.boite(g + 0.1, d - 0.1, v0 + 0.55, v0 + 1.1, 0.0, 1.15, "VN_Gare_Bois")
        a.boite(g + 0.1, d - 0.1, v0 + 0.55, v0 + 1.18, 1.15, 1.24, "VN_Gare_Pierre")
        a.boite(g + 0.15, d - 0.15, v0 + 0.02, v0 + 0.08, 2.2, 3.0, accent)
        for k in range(int(w // 0.55)):
            a.boite(g + 0.2 + k * 0.55, g + 0.5 + k * 0.55, v0 + 0.08, v0 + 0.11, 2.35, 2.85 - 0.12 * (k % 3), "VN_Gare_Cadran")
    elif genre == "boutique":
        for z in (0.9, 1.55, 2.2, 2.85):
            a.boite(g + 0.1, d - 0.1, v0 + 0.02, v0 + 0.4, z, z + 0.07, "VN_Gare_Bois")
            x = g + 0.2
            while x < d - 0.4:
                lu, h = rng.uniform(0.14, 0.34), rng.uniform(0.18, 0.46)
                a.boite(x, x + lu, v0 + 0.08, v0 + 0.34, z + 0.07, z + 0.07 + h,
                        rng.choice(["VN_Gare_Rouge", "VN_Gare_Bleu", "VN_Gare_Toile", "VN_Gare_Cadran", "VN_Gare_Or"]))
                x += lu + rng.uniform(0.04, 0.18)
        a.boite(g + 0.3, g + 0.3 + w * 0.5, v0 + prof * 0.55, v0 + prof * 0.75, 0.0, 1.05, accent)
        a.boite(g + 0.25, g + 0.35 + w * 0.5, v0 + prof * 0.53, v0 + prof * 0.77, 1.05, 1.13, "VN_Gare_Bois")
    else:                                                   # salle d'attente : bancs
        for x in (g + 0.4, c + 0.2):
            a.boite(x, x + w * 0.35, v0 + 0.9, v0 + 1.45, 0.4, 0.52, "VN_Gare_Bois")
            a.boite(x, x + w * 0.35, v0 + 0.9, v0 + 1.02, 0.52, 1.1, "VN_Gare_Bois")
            for dx in (0.05, w * 0.35 - 0.12):
                a.boite(x + dx, x + dx + 0.07, v0 + 0.95, v0 + 1.4, 0.0, 0.4, "VN_Gare_Noir")
        a.boite(c - 0.9, c + 0.9, v0 + 0.02, v0 + 0.1, 1.9, 2.9, "VN_Gare_Noir")
        for k in range(4):
            a.boite(c - 0.75, c + 0.75, v0 + 0.1, v0 + 0.12, 2.05 + 0.2 * k, 2.13 + 0.2 * k, "VN_Gare_Or")


def corniche(a, u0, u1, v_dos, v_face, z, mat="VN_Gare_Pierre", dents=True):
    """Corniche épaisse en trois assises, denticules."""
    a.boite(u0 - 0.15, u1 + 0.15, v_dos, v_face + 0.15, z, z + 0.22, mat)
    a.boite(u0 - 0.3, u1 + 0.3, v_dos, v_face + 0.34, z + 0.42, z + 0.62, mat)
    a.boite(u0 - 0.45, u1 + 0.45, v_dos, v_face + 0.55, z + 0.62, z + 0.86, mat)
    a.boite(u0 - 0.1, u1 + 0.1, v_dos, v_face + 0.06, z + 0.22, z + 0.42, mat)
    if dents:
        x = u0
        while x < u1 - 0.2:
            a.boite(x, x + 0.22, v_face, v_face + 0.28, z + 0.22, z + 0.42, mat)
            x += 0.55


def chaines(a, u, vf, z0, z1, large=0.9):
    """Chaîne d'angle : blocs de pierre alternés."""
    z, k = z0, 0
    while z < z1 - 0.05:
        w = large if k % 2 == 0 else large * 0.66
        a.boite(u - w / 2, u + w / 2, vf - 0.3, vf + 0.16, z + 0.02, min(z + 0.56, z1), "VN_Gare_Pierre")
        z += 0.6
        k += 1


def horloge(a, u, z, r, vf):
    a.disque(u, z, r, vf, vf + 0.16, "VN_Gare_Cadran")
    a.anneau(u, z, r, r + 0.3, vf, vf + 0.36, "VN_Gare_Vert", n=36)
    a.anneau(u, z, r + 0.3, r + 0.48, vf, vf + 0.26, "VN_Gare_Or", n=36)
    for i in range(12):
        t = 2 * math.pi * i / 12
        dr = 0.34 if i % 3 == 0 else 0.2
        ep = 0.09 if i % 3 == 0 else 0.05
        cx, cz = math.cos(t), math.sin(t)
        p = [(u + cx * (r - 0.12 - dr) - cz * ep, z + cz * (r - 0.12 - dr) + cx * ep),
             (u + cx * (r - 0.12) - cz * ep, z + cz * (r - 0.12) + cx * ep),
             (u + cx * (r - 0.12) + cz * ep, z + cz * (r - 0.12) - cx * ep),
             (u + cx * (r - 0.12 - dr) + cz * ep, z + cz * (r - 0.12 - dr) - cx * ep)]
        a.extrude(p, vf + 0.16, vf + 0.2, "VN_Gare_Noir")
    for angle, long, ep, av in ((math.radians(30), r * 0.52, 0.13, 0.22), (math.radians(150), r * 0.78, 0.08, 0.27)):
        # vu de la rue, u croît vers la gauche : aiguilles à 10 h 10
        cx, cz = math.cos(angle), math.sin(angle)
        p = [(u - cz * ep, z + cx * ep), (u + cx * long, z + cz * long), (u + cz * ep, z - cx * ep), (u - cx * 0.3, z - cz * 0.3)]
        a.extrude(p, vf + av, vf + av + 0.05, "VN_Gare_Noir")
    a.disque(u, z, 0.2, vf + 0.2, vf + 0.38, "VN_Gare_Or", n=16)


def lettres(mots, taille, u, v, z, mat="VN_Gare_Or", ep=0.07):
    cu = bpy.data.curves.new("lettres", "FONT")
    cu.body, cu.size, cu.align_x, cu.align_y, cu.extrude = mots, taille, "CENTER", "CENTER", ep
    cu.offset = taille * 0.018                              # plus gras : lisible de loin
    ob = bpy.data.objects.new("lettres", cu)
    bpy.context.scene.collection.objects.link(ob)
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(ob)
    me.transform(Matrix.Translation((u, v + ep, z)) @ Matrix.Rotation(math.pi, 4, "Z") @ Matrix.Rotation(math.pi / 2, 4, "X"))
    return me


def lanterne(a, u, vf, z):
    a.boite(u - 0.06, u + 0.06, vf, vf + 0.55, z + 0.55, z + 0.65, "VN_Gare_Noir")
    a.boite(u - 0.2, u + 0.2, vf + 0.35, vf + 0.75, z - 0.15, z + 0.4, "VN_Gare_Lampe")
    for du in (-0.24, 0.18):
        for dv in (0.31, 0.73):
            a.boite(u + du, u + du + 0.06, vf + dv, vf + dv + 0.06, z - 0.18, z + 0.45, "VN_Gare_Noir")
    a.boite(u - 0.3, u + 0.3, vf + 0.25, vf + 0.85, z + 0.42, z + 0.55, "VN_Gare_Vert")
    a.boite(u - 0.14, u + 0.14, vf + 0.42, vf + 0.68, z - 0.3, z - 0.18, "VN_Gare_Vert")


def pinacle(a, u, v, z, r=0.9):
    a.boite(u - r, u + r, v - r, v + r, z, z + 0.9, "VN_Gare_Pierre")
    a.boite(u - r - 0.15, u + r + 0.15, v - r - 0.15, v + r + 0.15, z + 0.9, z + 1.15, "VN_Gare_Pierre")
    z += 1.15
    profil = [(1.0, 0.0), (0.96, 0.4), (0.8, 0.75), (0.52, 1.05), (0.2, 1.25), (0.07, 1.45), (0.07, 2.2)]
    for (k0, h0), (k1, h1) in zip(profil, profil[1:]):
        n = 16
        pts = [(u + r * k0 * math.cos(2 * math.pi * i / n), v + r * k0 * math.sin(2 * math.pi * i / n), z + h0 * r) for i in range(n)]
        pts += [(u + r * k1 * math.cos(2 * math.pi * i / n), v + r * k1 * math.sin(2 * math.pi * i / n), z + h1 * r) for i in range(n)]
        a.solide(pts, [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)], "VN_Gare_Vert")
    a.boite(u - 0.14, u + 0.14, v - 0.14, v + 0.14, z + 2.2 * r, z + 2.2 * r + 0.28, "VN_Gare_Or")


def toit_croupe(a, u0, u1, v0, v1, z, h, mat="VN_Gare_Zinc"):
    """Toit à quatre pans avec une courte arête."""
    du, dv = u1 - u0, v1 - v0
    r = min(du, dv) * 0.34
    if du >= dv:
        f0, f1 = (u0 + du / 2 - (du / 2 - r), (v0 + v1) / 2), (u0 + du / 2 + (du / 2 - r), (v0 + v1) / 2)
    else:
        f0, f1 = ((u0 + u1) / 2, v0 + r), ((u0 + u1) / 2, v1 - r)
    p = [(u0, v0, z), (u1, v0, z), (u1, v1, z), (u0, v1, z), (f0[0], f0[1], z + h), (f1[0], f1[1], z + h)]
    if du >= dv:
        faces = [(0, 1, 5, 4), (1, 2, 5), (2, 3, 4, 5), (3, 0, 4)]
    else:
        faces = [(0, 1, 4), (1, 2, 5, 4), (2, 3, 5), (3, 0, 4, 5)]
    a.solide(p, faces + [(0, 3, 2, 1)], mat)
    a.boite(u0 - 0.15, u1 + 0.15, v0 - 0.15, v1 + 0.15, z - 0.12, z + 0.1, "VN_Gare_Vert")
    a.boite(min(f0[0], f1[0]) - 0.12, max(f0[0], f1[0]) + 0.12, min(f0[1], f1[1]) - 0.12, max(f0[1], f1[1]) + 0.12,
            z + h - 0.08, z + h + 0.18, "VN_Gare_Vert")


def verriere(a, u0, u1, v0, v1, z, fleche, pas=6.0):
    """La halle des quais : voûte de verre, fermes de métal vert, pignons à rayons."""
    demi = (v1 - v0) / 2
    r = (demi * demi + fleche * fleche) / (2 * fleche)
    cv, cz = (v0 + v1) / 2, z + fleche - r
    ouvre = math.asin(demi / r)
    n = 16
    arc = [(cv + r * math.sin(-ouvre + 2 * ouvre * i / n), cz + r * math.cos(-ouvre + 2 * ouvre * i / n)) for i in range(n + 1)]
    nb = max(1, round((u1 - u0) / pas))
    for k in range(nb + 1):
        u = u0 + (u1 - u0) * k / nb
        for (va, za), (vb, zb) in zip(arc, arc[1:]):
            a.extrude([(va, za - 0.45), (vb, zb - 0.45), (vb, zb + 0.12), (va, za + 0.12)], u - 0.16, u + 0.16, "VN_Gare_Vert", axe="u")
    for k in range(nb):
        ua, ub = u0 + (u1 - u0) * k / nb + 0.16, u0 + (u1 - u0) * (k + 1) / nb - 0.16
        for (va, za), (vb, zb) in zip(arc, arc[1:]):
            a.solide([(ua, va, za), (ub, va, za), (ub, vb, zb), (ua, vb, zb)], [(0, 1, 2, 3)], "VN_Gare_Vitrage")
        for va, za in arc[2:-2:3]:
            a.boite(ua, ub, va - 0.07, va + 0.07, za - 0.1, za + 0.05, "VN_Gare_Vert")
    # lanterneau au sommet
    a.boite(u0 + 6, u1 - 6, cv - 2.2, cv + 2.2, z + fleche - 0.3, z + fleche + 0.9, "VN_Gare_Vert")
    toit_croupe(a, u0 + 5.6, u1 - 5.6, cv - 2.6, cv + 2.6, z + fleche + 1.0, 1.1)
    for u, sens in ((u0, -1), (u1, 1)):
        a.extrude(arc, u - 0.02, u + 0.02, "VN_Gare_Vitrage", axe="u")
        for i in range(1, n, 2):
            va, za = arc[i]
            L = math.hypot(va - cv, za - z)
            tv, tz = (va - cv) / L * 0.09, (za - z) / L * 0.09
            a.extrude([(cv - tz, z + tv), (va - tz, za + tv), (va + tz, za - tv), (cv + tz, z - tv)],
                      u + sens * 0.02, u + sens * 0.16, "VN_Gare_Vert", axe="u")
        a.boite(u - 0.2, u + 0.2, v0, v1, z - 0.25, z + 0.25, "VN_Gare_Vert")


# ---------------------------------------------------------------- les corps de bâtiment

def aile(a, u0, u1, vf, v_dos, rng, haut=11.4):
    """Une aile à deux niveaux : arcades de boutiques en bas, hautes fenêtres à l'étage, corniche, comble de zinc à lucarnes."""
    n = max(1, round((u1 - u0) / 5.0))
    pas = (u1 - u0) / n
    bas, hautes = [], []
    for k in range(n):
        c = u0 + pas * (k + 0.5)
        bas.append((c, 3.3, 0.35, 4.75, True))
        hautes.append((c, 2.2, 6.7, 10.2, False))
    a.boite(u0, u1, vf - 0.5, vf + 0.12, -1.6, 0.35, "VN_Gare_Socle")
    a.boite(u0, u1, v_dos, v_dos + 0.3, 0.0, haut, "VN_Gare_Brique")
    for x in (u0, u1 - 0.3):
        a.boite(x, x + 0.3, v_dos, vf - 0.5, 0.0, haut, "VN_Gare_Brique")
    mur_perce(a, u0, u1, 0.35, 5.5, vf, 0.5, bas, "VN_Gare_Brique")
    mur_perce(a, u0, u1, 5.5, haut, vf, 0.5, hautes, "VN_Gare_Brique")
    a.boite(u0, u1, vf - 0.5, vf + 0.22, 5.4, 5.85, "VN_Gare_Pierre")                    # bandeau
    a.boite(u0, u1, vf - 0.5, vf + 0.32, 5.85, 6.05, "VN_Gare_Pierre")
    genres = ["boutique", "attente", "boutique", "guichets"]
    for k, (c, w, s, t, _) in enumerate(bas):
        fenetre(a, c, w, s, t, vf, True, travers=2, meneaux=2)
        salle(a, c - pas / 2 + 0.3, c + pas / 2 - 0.3, vf, 3.6, 5.0, genres[(k + int(abs(u0))) % 4], rng)
    for c, w, s, t, _ in hautes:
        fenetre(a, c, w, s, t, vf, False, travers=2, meneaux=1)
        a.boite(c - w / 2, c + w / 2, vf - 0.95, vf - 0.85, s, t, rng.choice(["VN_Gare_IntSombre", "VN_Gare_Int", "VN_Gare_IntSombre"]))
        for dx in (-w / 2, w / 2 - 0.45):
            a.boite(c + dx, c + dx + 0.45, vf - 0.6, vf - 0.52, s, t, "VN_Gare_Cadran")        # rideaux
    for k in range(n + 1):
        x = u0 + pas * k
        x = min(max(x, u0 + 0.32), u1 - 0.32)
        a.boite(x - 0.42, x + 0.42, vf - 0.3, vf + 0.36, 0.0, 0.9, "VN_Gare_Socle")        # base
        a.boite(x - 0.3, x + 0.3, vf - 0.3, vf + 0.24, 0.9, 5.4, "VN_Gare_Pierre")         # pilastre
        a.boite(x - 0.42, x + 0.42, vf - 0.3, vf + 0.36, 4.95, 5.4, "VN_Gare_Pierre")
        a.boite(x - 0.26, x + 0.26, vf - 0.3, vf + 0.2, 6.05, haut - 0.45, "VN_Gare_Pierre")
        a.boite(x - 0.38, x + 0.38, vf - 0.3, vf + 0.32, haut - 0.45, haut, "VN_Gare_Pierre")
    for k in range(1, n, 2):                                                              # marquises d'une travée sur deux
        c = u0 + pas * (k + 0.5)
        a.extrude([(vf + 0.2, 4.95), (vf + 1.7, 4.45), (vf + 1.7, 4.33), (vf + 0.2, 4.83)], c - 2.05, c + 2.05, "VN_Gare_Toile", axe="u")
        a.boite(c - 2.1, c + 2.1, vf + 1.66, vf + 1.76, 4.12, 4.44, "VN_Gare_Vert")
        for dx in (-2.02, 1.96):
            a.extrude([(vf + 0.2, 3.9), (vf + 0.3, 3.9), (vf + 1.6, 4.35), (vf + 1.5, 4.42)], c + dx, c + dx + 0.06, "VN_Gare_Noir", axe="u")
    corniche(a, u0, u1, vf - 0.5, vf, haut)
    z = haut + 0.86
    a.extrude([(v_dos, z), (vf - 0.1, z), (vf - 1.5, z + 2.3), (v_dos + 0.6, z + 2.3)], u0, u1, "VN_Gare_Zinc", axe="u")
    x = u0 + 0.6
    while x < u1 - 0.3:                                                                   # joints debout du zinc
        a.extrude([(vf - 0.1, z), (vf - 0.04, z + 0.04), (vf - 1.44, z + 2.35), (vf - 1.5, z + 2.3)], x, x + 0.08, "VN_Gare_Zinc", axe="u")
        x += 1.2
    a.boite(u0, u1, v_dos + 0.4, vf - 1.4, z + 2.25, z + 2.5, "VN_Gare_Vert")
    for k in range(1, n, 2):                                                              # lucarnes rondes
        c = u0 + pas * (k + 0.5)
        a.boite(c - 0.8, c + 0.8, vf - 1.4, vf - 0.35, z, z + 1.5, "VN_Gare_Pierre")
        a.extrude([(c - 0.95, z + 1.5), (c + 0.95, z + 1.5), (c, z + 2.2)], vf - 1.45, vf - 0.22, "VN_Gare_Vert")
        a.disque(c, z + 0.8, 0.48, vf - 0.35, vf - 0.31, "VN_Gare_Verre", n=20)
        a.anneau(c, z + 0.8, 0.48, 0.66, vf - 0.36, vf - 0.24, "VN_Gare_Vert", n=20)


def pavillon(a, u0, u1, vf, v_dos, rng):
    """Le pavillon d'angle : plus haut que l'aile, une grande arche en bas, deux fenêtres cintrées, toit à quatre pans."""
    c, w = (u0 + u1) / 2, u1 - u0
    haut = 13.8
    a.boite(u0, u1, vf - 0.5, vf + 0.12, -1.6, 0.35, "VN_Gare_Socle")
    mur_perce(a, u0, u1, 0.35, 6.6, vf, 0.5, [(c, 5.4, 0.35, 5.9, True)], "VN_Gare_Brique")
    hautes = [(c - 2.3, 2.1, 8.1, 12.1, True), (c + 2.3, 2.1, 8.1, 12.1, True)]
    mur_perce(a, u0, u1, 6.6, haut, vf, 0.5, hautes, "VN_Gare_Brique")
    fenetre(a, c, 5.4, 0.35, 5.9, vf, True, travers=2, meneaux=3, cadre=0.45)
    salle(a, u0 + 0.8, u1 - 0.8, vf, 4.0, 6.0, "attente", rng)
    for hc, hw, s, t, arc in hautes:
        fenetre(a, hc, hw, s, t, vf, True, travers=2, meneaux=1)
        a.boite(hc - hw / 2, hc + hw / 2, vf - 0.95, vf - 0.85, s, t, "VN_Gare_IntSombre")
    corniche(a, u0, u1, vf - 0.5, vf, 6.6, dents=False)
    corniche(a, u0, u1, vf - 0.5, vf, haut)
    for x in (u0 + 0.45, u1 - 0.45):
        chaines(a, x, vf, 0.35, 6.6)
        chaines(a, x, vf, 7.46, haut)
    a.boite(u0, u1, v_dos, v_dos + 0.3, 0.0, haut, "VN_Gare_Brique")
    toit_croupe(a, u0 - 0.2, u1 + 0.2, v_dos, vf + 0.2, haut + 0.95, 4.2)
    a.disque(c, haut + 2.0, 0.75, vf - 0.55, vf - 0.45, "VN_Gare_Cadran", n=24)
    a.boite(c - 1.1, c + 1.1, vf - 1.6, vf - 0.55, haut + 0.9, haut + 2.6, "VN_Gare_Pierre")
    a.anneau(c, haut + 2.0, 0.75, 0.98, vf - 0.58, vf - 0.36, "VN_Gare_Vert", n=24)
    a.extrude([(c - 1.35, haut + 2.6), (c + 1.35, haut + 2.6), (c, haut + 3.6)], vf - 1.7, vf - 0.4, "VN_Gare_Vert")
    # flancs du pavillon (vus de côté)
    for x, s in ((u0, -1), (u1, 1)):
        a.boite(x - 0.25, x + 0.25, v_dos, vf - 0.5, -1.6, haut, "VN_Gare_Brique")
        for z0 in (1.6, 8.3):
            for vc in (v_dos + 3.0, (v_dos + vf) / 2, vf - 3.0):
                face = x + s * 0.27
                a.boite(face - 0.08, face + 0.08, vc - 0.95, vc + 0.95, z0, z0 + 3.2, "VN_Gare_Verre")
                for dv in (-1.12, 0.92):
                    a.boite(face - 0.14, face + 0.14, vc + dv, vc + dv + 0.2, z0 - 0.1, z0 + 3.3, "VN_Gare_Pierre")
                a.boite(face - 0.2, face + 0.2, vc - 1.25, vc + 1.25, z0 - 0.3, z0 - 0.1, "VN_Gare_Pierre")
                a.boite(face - 0.2, face + 0.2, vc - 1.25, vc + 1.25, z0 + 3.2, z0 + 3.55, "VN_Gare_Pierre")


def porche(a, vf, extra, rng):
    """Le pavillon central de la proposition A : la grande arche vitrée, les trois portes, la marquise et l'horloge."""
    u0, u1 = -17.0, 17.0
    R, naissance = 9.0, 8.4
    haut = 19.0
    a.boite(u0, u1, vf - 1.2, vf + 0.15, -1.6, 0.06, "VN_Gare_Socle")
    for s in (-1, 1):                                                                     # les deux piles de brique
        c = s * 13.3
        g, d = sorted((s * 9.6, s * 17.0))
        mur_perce(a, g, d, 0.06, 7.6, vf, 1.0, [(c, 3.0, 0.9, 5.6, True)], "VN_Gare_Brique")
        mur_perce(a, g, d, 7.6, haut - 1.0, vf, 1.0, [(c, 2.6, 9.6, 14.6, True)], "VN_Gare_Brique")
        fenetre(a, c, 3.0, 0.9, 5.6, vf, True, travers=2, meneaux=1, cadre=0.36)
        salle(a, c - 2.0, c + 2.0, vf - 0.5, 3.2, 5.8, "guichets", rng)
        fenetre(a, c, 2.6, 9.6, 14.6, vf, True, travers=3, meneaux=1, cadre=0.32)
        a.boite(c - 1.4, c + 1.4, vf - 1.6, vf - 1.5, 9.6, 14.6, "VN_Gare_IntSombre")
        corniche(a, g, d, vf - 1.0, vf, 7.0, dents=False)
        chaines(a, s * 16.55, vf, 0.06, 7.0, 1.0)
        chaines(a, s * 16.55, vf, 7.9, haut - 1.0, 1.0)
        chaines(a, s * 10.05, vf, 7.9, haut - 1.0, 1.0)
        pinacle(a, s * 14.9, vf - 1.6, haut + 0.85, 1.25)
        lanterne(a, s * 10.25, vf + 0.05, 4.1)
        for x in (s * 9.6, s * 16.9):
            a.boite(x - 0.25, x + 0.25, vf - 11.0, vf - 1.0, -1.6, haut - 1.0, "VN_Gare_Brique")
        face = s * 17.15
        for z, h, d in ((haut - 1.0, 0.22, 0.15), (haut - 0.58, 0.2, 0.34), (haut - 0.38, 0.24, 0.55), (13.9, 0.45, 0.2)):
            a.boite(face - s * 0.2, face + s * d, vf - 11.0, vf - 0.9, z, z + h, "VN_Gare_Pierre")
        for vc in (vf - 8.4, vf - 4.4):
            a.boite(face - 0.06, face + 0.06, vc - 0.9, vc + 0.9, 14.9, 17.1, "VN_Gare_Verre")
            a.boite(face - 0.1, face + 0.02 * s, vc - 0.9, vc + 0.9, 14.9, 17.1, "VN_Gare_IntSombre")
            for dv in (-1.1, 0.9):
                a.boite(face - 0.16, face + 0.16, vc + dv, vc + dv + 0.2, 14.8, 17.2, "VN_Gare_Pierre")
            a.boite(face - 0.2, face + 0.2, vc - 1.2, vc + 1.2, 14.6, 14.8, "VN_Gare_Pierre")
            a.boite(face - 0.2, face + 0.2, vc - 1.2, vc + 1.2, 17.2, 17.5, "VN_Gare_Pierre")
            a.boite(face - 0.08, face + 0.08, vc - 0.05, vc + 0.05, 14.9, 17.1, "VN_Gare_Vert")
    # l'arche : écoinçons, claveaux à deux tons, grande verrière à rayons
    n = 32
    poly = [(-9.6, haut - 1.0), (-9.6, naissance)] + [(-R * math.cos(math.pi * i / n), naissance + R * math.sin(math.pi * i / n))
                                                      for i in range(n + 1)] + [(9.6, naissance), (9.6, haut - 1.0)]
    a.extrude(poly, vf - 1.0, vf, "VN_Gare_Brique")
    for i in range(19):
        t0, t1 = math.pi * i / 19 + 0.006, math.pi * (i + 1) / 19 - 0.006
        r1 = R + (1.45 if i % 2 == 0 else 1.15)
        a.anneau(0.0, naissance, R - 0.05, r1, vf - 1.0, vf + (0.42 if i % 2 == 0 else 0.3), "VN_Gare_Pierre", t0, t1, n=1)
    a.boite(-0.75, 0.75, vf - 1.0, vf + 0.7, naissance + R - 0.2, naissance + R + 1.85, "VN_Gare_Pierre")
    a.disque(0.0, naissance + R + 0.95, 0.42, vf + 0.7, vf + 0.86, "VN_Gare_Or", n=20)
    for s in (-1, 1):
        a.boite(s * 8.5, s * 11.0, vf - 1.0, vf + 0.55, naissance - 0.55, naissance + 0.25, "VN_Gare_Pierre")
        a.boite(s * 9.0, s * 10.1, vf - 1.0, vf + 0.35, 0.06, naissance - 0.55, "VN_Gare_Pierre")
        a.boite(s * 8.85, s * 10.3, vf - 1.0, vf + 0.5, 0.06, 1.1, "VN_Gare_Socle")
    vv = vf - 0.75
    poly = [(-R, naissance)] + [(-R * math.cos(math.pi * i / n), naissance + R * math.sin(math.pi * i / n)) for i in range(n + 1)] + [(R, naissance)]
    a.extrude(poly[1:-1], vv - 0.02, vv + 0.02, "VN_Gare_Verre")
    for rayon, ep in ((R - 0.3, 0.3), (R * 0.66, 0.2), (R * 0.3, 0.26)):
        a.anneau(0.0, naissance, rayon, rayon + ep, vv - 0.12, vv + 0.14, "VN_Gare_Vert", 0.0, math.pi, n=28)
    for i in range(1, 10):
        t = math.pi * i / 10
        cx, cz = math.cos(t), math.sin(t)
        p = [(cx * R * 0.3 - cz * 0.11, naissance + cz * R * 0.3 + cx * 0.11), (cx * R - cz * 0.11, naissance + cz * R + cx * 0.11),
             (cx * R + cz * 0.11, naissance + cz * R - cx * 0.11), (cx * R * 0.3 + cz * 0.11, naissance + cz * R * 0.3 - cx * 0.11)]
        a.extrude(p, vv - 0.1, vv + 0.12, "VN_Gare_Vert")
    a.disque(0.0, naissance, R * 0.3, vv - 0.04, vv + 0.04, "VN_Gare_Verre", n=24)
    a.boite(-9.0, 9.0, vv - 0.35, vv + 0.4, naissance - 0.45, naissance + 0.12, "VN_Gare_Vert")      # poutre
    # les trois portes sous la poutre
    for c in (-6.0, 0.0, 6.0):
        fenetre(a, c, 5.0, 0.06, naissance - 0.6, vf - 0.5, False, travers=3, meneaux=3, cadre=0.22, porte=True)
    for x in (-9.0, -3.0, 3.0, 9.0):
        a.boite(x - 0.3, x + 0.3, vf - 1.0, vf - 0.3, 0.06, naissance - 0.45, "VN_Gare_Vert")
        a.boite(x - 0.42, x + 0.42, vf - 1.05, vf - 0.2, 0.06, 0.7, "VN_Gare_Vert")
    # le hall visible derrière : deux niveaux, horaires, escalier, lustres
    v0 = vf - 11.0
    a.boite(-9.4, 9.4, v0, vf - 1.0, -0.02, 0.05, "VN_Gare_IntSol")
    for i in range(-9, 9):
        for j in range(int(9)):
            if (i + j) % 2 == 0:
                a.boite(i, i + 1, v0 + j, v0 + j + 1, 0.05, 0.065, "VN_Gare_Pierre")
    a.boite(-9.4, 9.4, v0 - 0.3, v0, 0.0, 17.5, "VN_Gare_Int")
    a.boite(-9.4, 9.4, v0, v0 + 1.6, 5.4, 5.75, "VN_Gare_Bois")
    a.boite(-9.4, 9.4, v0 + 1.55, v0 + 1.65, 5.75, 6.75, "VN_Gare_Vert")
    for c in (-6.3, -2.1, 2.1, 6.3):
        a.boite(c - 1.5, c + 1.5, v0, v0 + 0.05, 0.0, 4.6, "VN_Gare_IntSombre")
        a.boite(c - 1.3, c + 1.3, v0 + 0.3, v0 + 0.8, 0.0, 1.15, "VN_Gare_Bois")
        a.boite(c - 1.0, c + 1.0, v0 + 0.05, v0 + 0.09, 2.6, 3.6, "VN_Gare_Cadran")
    a.boite(-4.6, 4.6, v0, v0 + 0.25, 7.3, 11.6, "VN_Gare_Noir")
    for k in range(6):
        x = -4.2
        while x < 3.9:
            lu = rng.uniform(0.3, 1.5)
            a.boite(x, min(x + lu, 4.2), v0 + 0.25, v0 + 0.28, 7.6 + 0.6 * k, 7.9 + 0.6 * k, "VN_Gare_Lampe" if rng.random() < 0.14 else "VN_Gare_Or")
            x += lu + 0.22
    for s in (-1, 1):
        a.boite(s * 9.1, s * 9.36, v0, vf - 1.0, 0.0, 17.5, "VN_Gare_Int")     # devant les murs de brique des piles
        for c in (vf - 8.0, vf - 4.5):
            a.boite(s * 4.0 - 0.3, s * 4.0 + 0.3, c - 0.3, c + 0.3, 11.2, 11.5, "VN_Gare_Lampe")
            a.boite(s * 4.0 - 0.04, s * 4.0 + 0.04, c - 0.04, c + 0.04, 11.5, 17.5, "VN_Gare_Noir")
    a.boite(-9.7, 9.7, v0, vf - 1.0, 17.5, 17.8, "VN_Gare_IntSombre")
    # la marquise de verre et de métal sur les portes
    za, zb = 7.25, 6.45
    a.boite(-10.2, 10.2, vf + 4.1, vf + 4.35, zb - 0.3, zb + 0.18, "VN_Gare_Vert")
    a.boite(-10.3, 10.3, vf + 4.3, vf + 4.4, zb - 0.02, zb + 0.08, "VN_Gare_Or")
    for k in range(11):
        x = -10.0 + 2.0 * k
        a.extrude([(vf - 0.3, za), (vf + 4.15, zb), (vf + 4.15, zb + 0.14), (vf - 0.3, za + 0.14)], x - 0.07, x + 0.07, "VN_Gare_Vert", axe="u")
    a.solide([(-10.0, vf - 0.3, za + 0.08), (10.0, vf - 0.3, za + 0.08), (10.0, vf + 4.15, zb + 0.08), (-10.0, vf + 4.15, zb + 0.08)],
             [(0, 1, 2, 3)], "VN_Gare_Verre")
    for x in (-10.0, 10.0):
        a.extrude([(vf, 9.55), (vf + 0.12, 9.6), (vf + 3.5, zb + 0.22), (vf + 3.38, zb + 0.16)], x - 0.04, x + 0.04, "VN_Gare_Noir", axe="u")
    # entablement, nom, horloge dans son édicule
    corniche(a, -9.6, 9.6, vf - 1.0, vf, haut - 1.0, dents=False)
    for s in (-1, 1):
        g, d = sorted((s * 9.6, s * 17.0))
        corniche(a, g, d, vf - 1.0, vf, haut - 1.0)
    a.boite(-9.6, 9.6, vf - 1.0, vf + 0.6, haut - 0.14, haut + 1.8, "VN_Gare_Pierre")
    a.boite(-8.4, 8.4, vf + 0.6, vf + 0.66, haut + 0.14, haut + 1.52, "VN_Gare_Vert")
    extra.append((lettres("GARE CENTRALE", 1.28, 0.0, vf + 0.67, haut + 0.83), "VN_Gare_Or"))
    a.boite(-10.0, 10.0, vf - 1.0, vf + 0.8, haut + 1.8, haut + 2.15, "VN_Gare_Pierre")
    z = haut + 2.15
    a.boite(-4.2, 4.2, vf - 1.2, vf + 0.2, z, z + 5.6, "VN_Gare_Pierre")
    for s in (-1, 1):
        a.boite(s * 3.3, s * 4.55, vf - 1.2, vf + 0.45, z, z + 5.6, "VN_Gare_Pierre")
        a.extrude([(s * 4.55, z), (s * 8.6, z), (s * 6.3, z + 0.9), (s * 5.2, z + 2.6), (s * 4.55, z + 3.0)], vf - 0.8, vf + 0.05,
                  "VN_Gare_Pierre")
        a.disque(s * 6.0, z + 0.75, 0.5, vf + 0.05, vf + 0.2, "VN_Gare_Or", n=18)
        pinacle(a, s * 9.2, vf - 0.3, z, 0.55)
    horloge(a, 0.0, z + 2.85, 2.25, vf + 0.22)
    z += 5.6
    a.boite(-4.9, 4.9, vf - 1.3, vf + 0.75, z, z + 0.4, "VN_Gare_Pierre")
    n = 20
    a.extrude([(-4.5, z + 0.4)] + [(-4.5 * math.cos(math.pi * i / n), z + 0.4 + 2.0 * math.sin(math.pi * i / n)) for i in range(1, n)]
              + [(4.5, z + 0.4)], vf - 1.2, vf + 0.5, "VN_Gare_Vert")
    a.boite(-0.45, 0.45, vf - 0.6, vf + 0.3, z + 2.2, z + 3.0, "VN_Gare_Or")
    a.boite(-0.09, 0.09, vf - 0.2, vf - 0.02, z + 3.0, z + 4.6, "VN_Gare_Or")
    # le comble derrière l'édicule
    toit_croupe(a, -17.0, -9.6, vf - 11.0, vf - 0.8, haut - 0.1, 4.4)
    toit_croupe(a, 9.6, 17.0, vf - 11.0, vf - 0.8, haut - 0.1, 4.4)
    a.extrude([(-9.6, haut - 1.0)] + [(-9.6 * math.cos(math.pi * i / 24), haut - 1.0 + 4.6 * math.sin(math.pi * i / 24)) for i in range(1, 24)]
              + [(9.6, haut - 1.0)], vf - 11.4, vf - 1.1, "VN_Gare_Zinc")


def campanile(a, u, v, rng, extra):
    """Proposition B : la tour de l'horloge, à un bout de la façade."""
    l, h = 4.4, 21.0
    a.boite(u - l - 0.4, u + l + 0.4, v - l - 0.4, v + l + 0.4, -1.6, 1.6, "VN_Gare_Socle")
    a.boite(u - l, u + l, v - l, v + l, 1.6, h, "VN_Gare_Brique")
    for z in (6.6, 12.0, 19.6, h):
        corniche(a, u - l, u + l, v - l, v + l, z, dents=z == h)
    for x in (u - l + 0.45, u + l - 0.45):
        chaines(a, x, v + l, 1.6, h)
    for z in (2.0, 8.4, 14.0):
        a.boite(u - 0.9, u + 0.9, v + l - 0.1, v + l + 0.08, z, z + 3.2, "VN_Gare_Verre")
        fenetre(a, u, 1.8, z, z + 3.6, v + l + 0.1, True, travers=2, meneaux=1)
    horloge(a, u, 16.4, 2.1, v + l + 0.35)
    z = h + 0.86
    for x in (-l + 0.4, l - 0.9):
        for y in (-l + 0.4, l - 0.9):
            a.boite(u + x, u + x + 0.5, v + y, v + y + 0.5, z, z + 3.2, "VN_Gare_Pierre")
    a.boite(u - l, u + l, v - l, v + l, z + 3.2, z + 3.9, "VN_Gare_Pierre")
    toit_croupe(a, u - l - 0.3, u + l + 0.3, v - l - 0.3, v + l + 0.3, z + 4.0, 5.5)
    pinacle(a, u, v, z + 8.6, 0.7)


def construire(variante):
    rng = random.Random(30122026)
    a = Atelier()
    extra = []
    L, D = 120.0, 45.0
    vf = D / 2                    # 22.5 : la rue
    # parvis et soubassement de toute l'emprise : aucun trou sous le bâtiment
    a.boite(-60.0, 60.0, -D / 2, vf - 0.2, -1.6, 0.0, "VN_Gare_Socle")
    a.boite(-60.0, 60.0, vf - 0.2, vf + 2.5, -1.6, -0.01, "VN_Gare_Pierre")     # jusque sous le trottoir
    if variante == "A":
        porche(a, vf, extra, rng)
        for s in (-1, 1):
            g, d = sorted((s * 17.0, s * 48.0))
            aile(a, g, d, vf - 2.0, vf - 11.0, rng)
            g, d = sorted((s * 48.0, s * 59.4))
            pavillon(a, g, d, vf, vf - 11.0, rng)
    elif variante == "B":
        aile(a, -48.0, 18.0, vf - 2.0, vf - 11.0, rng)
        aile(a, 30.0, 48.0, vf - 2.0, vf - 11.0, rng)
        campanile(a, 24.0, vf - 5.0, rng, extra)
        for s in (-1, 1):
            g, d = sorted((s * 48.0, s * 59.4))
            pavillon(a, g, d, vf, vf - 11.0, rng)
        a.boite(-15.0, 3.0, vf - 2.0, vf - 1.6, 11.0, 13.0, "VN_Gare_Pierre")
        extra.append((lettres("GARE CENTRALE", 1.4, -6.0, vf - 1.55, 12.0, "VN_Gare_Noir"), "VN_Gare_Noir"))
    else:                                                   # C : façade tout en métal et verre
        for k in range(-7, 8):
            c = k * 6.4
            fenetre(a, c, 5.4, 0.1, 9.6 + (2.6 if abs(k) <= 1 else 0.0), vf - 0.5, True, travers=4, meneaux=3, cadre=0.4,
                    pierre="VN_Gare_Vert")
            a.boite(c - 3.3, c - 3.0, vf - 1.0, vf, 0.0, 13.2, "VN_Gare_Vert")
            salle(a, c - 2.7, c + 2.7, vf - 0.5, 4.0, 6.0, "boutique", rng)
        a.boite(-48.0, 48.0, vf - 1.0, vf, 13.2, 14.6, "VN_Gare_Vert")
        extra.append((lettres("GARE CENTRALE", 1.1, 0.0, vf + 0.02, 13.9), "VN_Gare_Or"))
        horloge(a, 0.0, 17.2, 2.0, vf - 0.4)
        for s in (-1, 1):
            g, d = sorted((s * 48.0, s * 59.4))
            pavillon(a, g, d, vf, vf - 11.0, rng)
    # la halle des quais derrière, ses murs
    # mur arrière : percé comme une façade, puis retourné vers la rue de derrière
    dos = Atelier()
    baies = [(6.0 * k, 3.6, 1.4, 7.0, True) for k in range(-9, 10)]
    mur_perce(dos, -59.4, 59.4, -1.6, 8.6, D / 2, 0.5, baies, "VN_Gare_Brique")
    for c, w, s, t, _ in baies:
        fenetre(dos, c, w, s, t, D / 2, True, travers=2, meneaux=1)
        dos.boite(c - w / 2, c + w / 2, D / 2 - 0.95, D / 2 - 0.85, s, t, "VN_Gare_IntSombre")
    corniche(dos, -59.4, 59.4, D / 2 - 0.5, D / 2, 8.6, dents=False)
    for mat, bm in dos.bm.items():
        bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(math.pi, 3, "Z"))
        temp = bpy.data.meshes.new("t")
        bm.to_mesh(temp)
        a._bm(mat).from_mesh(temp)
        bpy.data.meshes.remove(temp)
    for s in (-1, 1):
        a.boite(s * 58.9, s * 59.4, -D / 2 + 0.5, vf - 11.0, -1.6, 9.5, "VN_Gare_Brique")
    verriere(a, -59.0, 59.0, -D / 2 + 0.8, vf - 10.4, 9.4, 7.0)
    return a, extra


def ligne_gare():
    with open(Path(C.RACINE) / "Data/VilleNeuve/Batiments_VilleNeuve.csv", encoding="utf-8-sig", newline="") as f:
        for r in csv.DictReader(f):
            if r["lieu"] == "GARE_1":
                return r
    raise SystemExit("GARE_1 absente de Batiments_VilleNeuve.csv")


def matrice_monde(r):
    """(u, v, z) -> repère Blender du plan (x, -y, z) ; façade (+v) au lacet de la ligne."""
    t = math.radians(float(r["lacet_deg"]))
    c, s = math.cos(t), math.sin(t)
    return Matrix(((-s, c, 0, float(r["x_m"])), (-c, -s, 0, -float(r["y_m"])), (0, 0, 1, float(r["z_m"])), (0, 0, 0, 1)))


def assembler(a, extra, matrice):
    for me, mat in extra:
        bm = a._bm(mat)
        bm.from_mesh(me)
    pleines = [m for m in a.bm if m != "VN_Gare_Verre"]
    plein = a.objets("VN_Gare", pleines, matrice)
    verre = a.objets("VN_Gare_Verre", ["VN_Gare_Verre"], matrice, chanfrein=False) if "VN_Gare_Verre" in a.bm else None
    return plein, verre


def rendre(dossier, nom):
    """Deux vues de travail avec un sol, une route, des passants et une voiture pour l'échelle (repère u, v)."""
    sc = bpy.context.scene

    def cube(x0, x1, y0, y1, z0, z1, couleur):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        bmesh.ops.scale(bm, verts=bm.verts, vec=(x1 - x0, y1 - y0, z1 - z0))
        bmesh.ops.translate(bm, verts=bm.verts, vec=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
        me = bpy.data.meshes.new("d")
        bm.to_mesh(me)
        bm.free()
        m = bpy.data.materials.new("d")
        m.use_nodes = True
        b = m.node_tree.nodes.get("Principled BSDF")
        b.inputs["Base Color"].default_value = (*C.lineaire(couleur), 1.0)
        b.inputs["Roughness"].default_value = 0.85
        me.materials.append(m)
        sc.collection.objects.link(bpy.data.objects.new("d", me))

    cube(-90, 90, -60, 30.0, -2.0, -1.62, "#7F9168")
    cube(-90, 90, 22.3, 30.0, -1.62, 0.0, "#B9B7B1")
    cube(-90, 90, 30.0, 70.0, -1.8, -0.15, "#46484C")
    for x in range(-88, 90, 7):
        cube(x, x + 3.5, 41.9, 42.1, -0.15, -0.13, "#E8E4D8")
    for x, v, couleur in ((-8, 27, "#2456C4"), (-3, 28.5, "#55595E"), (6, 26, "#F26A1B"), (31, 27, "#7E4334")):
        cube(x, x + 0.55, v, v + 0.35, 0.0, 1.45, couleur)
        cube(x + 0.08, x + 0.48, v + 0.0, v + 0.36, 1.45, 1.82, "#D9A67E")
    cube(16, 20.4, 33, 34.9, 0.2, 0.95, "#B9BCC2")
    cube(17, 19.4, 33.05, 34.85, 0.95, 1.55, "#3A4550")
    monde = bpy.data.worlds.new("ciel")
    sc.world = monde
    monde.use_nodes = True
    fond = monde.node_tree.nodes.get("Background")
    fond.inputs["Color"].default_value = (*C.lineaire("#9FC4EE"), 1.0)
    fond.inputs["Strength"].default_value = 0.85
    soleil = bpy.data.lights.new("soleil", "SUN")
    soleil.energy, soleil.angle, soleil.color = 3.6, math.radians(3), (1.0, 0.94, 0.84)
    s = bpy.data.objects.new("soleil", soleil)
    s.rotation_euler = Vector((-0.45, -0.62, -0.64)).to_track_quat("-Z", "Y").to_euler()
    sc.collection.objects.link(s)
    cam = bpy.data.cameras.new("cam")
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    moteurs = [i.identifier for i in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items]
    sc.render.engine = "BLENDER_EEVEE" if "BLENDER_EEVEE" in moteurs else "BLENDER_EEVEE_NEXT"
    try:
        sc.eevee.taa_render_samples = 32
        sc.eevee.use_raytracing = True
    except AttributeError:
        pass
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x, sc.render.resolution_y = 1600, 800
    for vue, pos, vise, focale in (("face", (0, 128, 9), (0, 0, 13), 42), ("biais", (70, 78, 16), (6, 8, 10), 34),
                                   ("entree", (11, 52, 1.7), (-1, 20, 11), 24)):
        co.location = pos
        co.rotation_euler = (Vector(vise) - Vector(pos)).to_track_quat("-Z", "Y").to_euler()
        cam.lens = focale
        sc.render.filepath = str(Path(dossier) / f"{nom}_{vue}.png")
        bpy.ops.render.render(write_still=True)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    opt = dict(zip(args[::2], args[1::2]))
    variante = opt.get("--variante", "A")
    C.scene_vide()
    a, extra = construire(variante)
    if "--rendu" in opt:
        plein, verre = assembler(a, extra, Matrix.Identity(4))
        Path(opt["--rendu"]).mkdir(parents=True, exist_ok=True)
        rendre(opt["--rendu"], variante)
    else:
        plein, verre = assembler(a, extra, matrice_monde(ligne_gare()))
    for ob in (plein, verre):
        if ob:
            ob.data.calc_loop_triangles()
            C.note(f"{ob.name} : {len(ob.data.loop_triangles)} triangles, {len(ob.data.materials)} matières")
    if "--fbx" in opt:
        # coque de collision : la gare sans les chanfreins, vitres comprises. La version allégée que Nanite tirait du maillage
        # visible avait des trous : on traversait des murs (sonde du 30/12).
        coque = a.objets("VN_Gare_Collision", list(a.bm), matrice_monde(ligne_gare()), chanfrein=False)
        coque.data.calc_loop_triangles()
        C.note(f"{coque.name} : {len(coque.data.loop_triangles)} triangles")
        for ob in (plein, verre, coque):
            if ob:
                C.exporter_fbx([ob], str(Path(opt["--fbx"]) / f"{ob.name}.fbx"))
        C.note("fbx écrits")


if __name__ == "__main__":      # entrepot.py reprend l'atelier et les éléments d'architecture de la gare
    main()
