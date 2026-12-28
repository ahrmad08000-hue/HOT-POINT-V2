"""Kit de façades stylisées (fiche TASKS/TF1-facades-stylisees.md) : les pièces, fabriquées par programme dans Blender 5.2.

  blender.exe -b --factory-startup --python-exit-code 1 --python Tools/facades/kit.py -- [fbx] [rendu] [blend]

  (rien)  construit les pièces et écrit Saved/Claude/TF1/kit.json (triangles, boîtes, vitres de chaque pièce) et temoins.json
  fbx     un FBX par pièce dans Saved/Claude/TF1/fbx/ (lus par Tools/facades/importer.py, dans Unreal)
  rendu   assemble les immeubles témoins (immeuble.temoins) et écrit Saved/Claude/TF1/rendu_*.png
  accords une rue de 8 immeubles, un par accord de la palette A (immeuble.ACCORDS_A) : Saved/Claude/TF1/rendu_accords.png
  familles un témoin par famille (immeuble.familles_temoins) : Saved/Claude/TF1/rendu_famille_*.png
  lieux   un témoin par famille de lieux (lieux.temoins) : Saved/Claude/TF1/rendu_lieu_*.png
  blend   enregistre Saved/Claude/TF1/kit.blend

Méthode (fiche, §1) : chaque élément est une boîte chanfreinée ; la couleur est dans les sommets (teinte peinte et ombre de
contact calculée ici par lancer de rayons, violet chaud) ; la rugosité dans leur alpha. Trois jeux d'UV : UV0 = projection en
boîte en mètres (grain d'enduit) ; UV1 = (zone, métal), zone 0 : couleur fixe, 0,2 : verre, 0,5 : couleur du mur de l'immeuble,
1 : couleur d'accent ; UV2 = place dans la fenêtre (0 à 1), pour les stores intérieurs tirés au hasard par fenêtre dans Unreal.
Une seule matière pour tout le kit.
Repère d'une pièce : pivot en bas à gauche sur le plan du mur (y = 0), X le long du mur, la rue vers -Y, Z vers le haut.
Les couleurs des sommets sont écrites en valeurs d'écran (sRGB) : la matière les ramène en linéaire (puissance 2,2).
"""
import json
import math
import os
import sys
import time

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TF1")
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import immeuble as IM  # noqa: E402

W, HE, HR = IM.TRAVEE, IM.ETAGE, IM.RDC
T = 0.30                      # profondeur des tableaux de fenêtre (forcée : 30 cm)
PX0, PX1 = IM.PORTE_X0, IM.PORTE_X1


def hexa(h, k=1.0):
    h = h.lstrip("#")
    return tuple(min(1.0, int(h[i:i + 2], 16) / 255.0 * k) for i in (0, 2, 4))


def lineaire(h):
    return tuple(c ** 2.2 for c in hexa(h))


def gris(v):
    return (v, v, v)


TEINTE = (1.0, 1.0, 1.0)      # zones teintées par l'instance : blanc, multiplié par la couleur du mur ou de l'accent
BLANC = hexa("#F8F1E3")       # encadrements, corniche, pilastres
PIERRE = hexa("#EFE5D0")      # bossages du rez-de-chaussée
JOINT = hexa("#B3A892")
SOCLE = hexa("#8D867D")
FER = hexa("#262A33")
MENUIS = hexa("#FBF8F1")
ZINC = hexa("#9AA3AB")
GRAVIER = hexa("#BDB6A8")
TERRE_CUITE = hexa("#C96B45")
LAITON = hexa("#D9B45A")
CLIM = hexa("#D5D8DA")
PARQUET = hexa("#C9A77A")
MUR_INT = hexa("#EDE2CC")
LETTRES = hexa("#2B3140")
VERRE_HAUT, VERRE_BAS, VERRE_REFLET = hexa("#5E747E"), hexa("#1A2328"), hexa("#B9C6CA")     # TG7 : une pièce sombre derrière la vitre ; le bleu vient du vrai reflet du ciel
OMBRE = (0.62, 0.59, 0.565)   # TG7 (27/12) : ombre de pierre neutre et chaude (le violet d'avant rendait les fenêtres mauves)
PORTEE_AO = 0.75
SEULES = [n for n in os.environ.get("FAC_SEULES", "").split(",") if n]
RAYONS = []
for _i in range(14):
    _z = 1.0 - (_i + 0.5) / 14.0 * 0.85
    _r = math.sqrt(1.0 - _z * _z)
    RAYONS.append((_r * math.cos(_i * 2.39996), _r * math.sin(_i * 2.39996), _z))


class Piece:
    def __init__(self, nom):
        self.nom = nom
        self.v, self.f, self.a = [], [], []      # sommets, faces, attributs de face (c, rug, metal, teinte, lisse, ao)
        self.vitres = []                         # (x0, z0, x1, z1, y) des vitres tournées vers la rue
        self.pied = nom.startswith(("RDC_", "Angle_RDC")) and nom != "RDC_Coque"     # pièce posée sur le trottoir
        self.coulures = []                       # (x0, x1, z du haut, longueur, force) : salissure peinte sous un relief
        self.ponderer = True                     # normales pondérées par la surface (faux : feuillages, formes rondes)

    # ---------------------------------------------------------------- briques
    def _ajouter(self, verts, faces, attrs):
        base = len(self.v)
        self.v += [tuple(v) for v in verts]
        self.f += [tuple(base + i for i in f) for f in faces]
        self.a += attrs

    def _du_bmesh(self, bm, attr, claires=(), clair=1.07):
        bm.verts.index_update()
        verts = [tuple(v.co) for v in bm.verts]
        faces, attrs = [], []
        for f in bm.faces:
            faces.append([v.index for v in f.verts])
            a = dict(attr)
            if f in claires:                     # arête chanfreinée un peu plus claire : elle accroche la lumière (peint)
                a["c"] = tuple(min(1.0, x * clair) for x in attr["c"])
            attrs.append(a)
        self._ajouter(verts, faces, attrs)
        bm.free()

    def boite(self, x0, y0, z0, x1, y1, z1, c, rug=0.8, metal=0.0, teinte=0, ch=0.03, seg=2, axes="xyz", mat=None,
              effile=None, ao=True):
        """Boîte chanfreinée. axes : directions des arêtes chanfreinées (« x » : les 4 arêtes le long de X, pour une pièce qui
        se répète bout à bout) ; effile=(bas, haut) : largeur en X multipliée en bas et en haut ; mat : transformation finale."""
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        sx, sy, sz = x1 - x0, y1 - y0, z1 - z0
        for v in bm.verts:
            v.co = Vector(((v.co.x + 0.5) * sx + x0, (v.co.y + 0.5) * sy + y0, (v.co.z + 0.5) * sz + z0))
        if effile:
            xm = (x0 + x1) / 2
            for v in bm.verts:
                k = effile[0] + (effile[1] - effile[0]) * (v.co.z - z0) / sz
                v.co.x = xm + (v.co.x - xm) * k
        claires = set()
        ch = min(ch, 0.42 * min(sx, sy, sz))
        if ch > 0.001 and axes:
            aretes = []
            for e in bm.edges:
                d = e.verts[1].co - e.verts[0].co
                axe = "xyz"[max(range(3), key=lambda k: abs(d[k]))]
                if axe in axes:
                    aretes.append(e)
            r = bmesh.ops.bevel(bm, geom=aretes, offset=ch, offset_type="OFFSET", segments=seg, profile=0.5, affect="EDGES",
                                clamp_overlap=True)
            claires = set(r["faces"])
        if mat is not None:
            bmesh.ops.transform(bm, matrix=mat, verts=bm.verts)
        self._du_bmesh(bm, dict(c=tuple(c), rug=rug, metal=metal, teinte=teinte, lisse=ch > 0.001, ao=ao), claires)

    def cylindre(self, centre, rayon, hauteur, c, axe="z", rayon2=None, n=14, rug=0.6, metal=0.0, teinte=0, ao=True):
        bm = bmesh.new()
        rot = Matrix.Identity(4) if axe == "z" else Matrix.Rotation(math.radians(90), 4, "X" if axe == "y" else "Y")
        bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=n, radius1=rayon,
                              radius2=rayon if rayon2 is None else rayon2, depth=hauteur,
                              matrix=Matrix.Translation(centre) @ rot)
        self._du_bmesh(bm, dict(c=tuple(c), rug=rug, metal=metal, teinte=teinte, lisse=False, ao=ao))

    def quad(self, pts, c, vers, rug=0.9, metal=0.0, teinte=0, ao=True):
        """Quadrilatère dont la face regarde le point `vers` ; c : une couleur, ou une par coin."""
        a, b, d = Vector(pts[0]), Vector(pts[1]), Vector(pts[-1])
        n = (b - a).cross(d - a)
        m = sum((Vector(p) for p in pts), Vector()) / len(pts)
        cs = list(c) if isinstance(c[0], (tuple, list)) else None
        if n.dot(Vector(vers) - m) < 0:
            pts = pts[::-1]
            cs = cs[::-1] if cs else None
        self._ajouter(pts, [tuple(range(len(pts)))], [dict(c=cs or tuple(c), rug=rug, metal=metal, teinte=teinte, lisse=False,
                                                           ao=ao, coins=cs is not None)])

    def mur(self, x0, z0, x1, z1, trous=(), c=TEINTE, teinte=1, rug=0.9, pas=0.25, y=0.0):
        """Mur plat tourné vers la rue, en carreaux de `pas` m (ils portent le dégradé de l'ombre de contact), percé des `trous`
        (x0, z0, x1, z1)."""
        def coupes(a, b, cles):
            pts = sorted({a, b, *[k for k in cles if a < k < b]})
            sortie = [pts[0]]
            for p, q in zip(pts, pts[1:]):
                k = max(1, int(math.ceil((q - p) / pas - 1e-6)))
                sortie += [p + (q - p) * (i + 1) / k for i in range(k)]
            return sortie
        xs = coupes(x0, x1, [t[0] for t in trous] + [t[2] for t in trous])
        zs = coupes(z0, z1, [t[1] for t in trous] + [t[3] for t in trous])
        for xa, xb in zip(xs, xs[1:]):
            for za, zb in zip(zs, zs[1:]):
                xm, zm = (xa + xb) / 2, (za + zb) / 2
                if any(t[0] < xm < t[2] and t[1] < zm < t[3] for t in trous):
                    continue
                self._ajouter([(xa, y, za), (xb, y, za), (xb, y, zb), (xa, y, zb)], [(0, 1, 2, 3)],
                              [dict(c=tuple(c), rug=rug, metal=0.0, teinte=teinte, lisse=False, ao=True)])

    def vitre(self, x0, z0, x1, z1, y, face=-1, note=True, baie=None):
        """Vitre sombre et brillante, avec son reflet peint : dégradé du bas vers le haut et deux bandes claires en biais."""
        pas = 0.12
        nx, nz = max(1, int(round((x1 - x0) / pas))), max(1, int(round((z1 - z0) / pas)))
        etendue = (x1 - x0) + (z1 - z0) * 0.6

        def couleur(x, z):
            t = (z - z0) / (z1 - z0)
            base = [VERRE_BAS[i] + (VERRE_HAUT[i] - VERRE_BAS[i]) * t ** 1.3 for i in range(3)]
            d = ((x - x0) + (z - z0) * 0.6) / etendue
            k = max(0.0, 1 - abs(d - 0.52) / 0.07) * 0.10 + max(0.0, 1 - abs(d - 0.66) / 0.03) * 0.07
            return tuple(base[i] + (VERRE_REFLET[i] - base[i]) * min(1.0, k) for i in range(3))
        for i in range(nx):
            for j in range(nz):
                xa, xb = x0 + (x1 - x0) * i / nx, x0 + (x1 - x0) * (i + 1) / nx
                za, zb = z0 + (z1 - z0) * j / nz, z0 + (z1 - z0) * (j + 1) / nz
                pts = [(xa, y, za), (xb, y, za), (xb, y, zb), (xa, y, zb)]
                self.quad(pts, [couleur(p[0], p[2]) for p in pts], (xa, y + face * 10.0, za), rug=0.05, metal=0.30, ao=False,
                          teinte=0.4)
                # baie = (x0, z0, x1, z1) de toute la fenêtre : place de chaque coin dans la fenêtre (store intérieur)
                self.a[-1]["baie"] = baie
        if note and face < 0:
            self.vitres.append((round(x0, 3), round(z0, 3), round(x1, 3), round(z1, 3), round(y, 3)))

    def texte(self, mot, hauteur, c, epaisseur=0.05):
        """Lettres en relief, debout contre le mur, centrées sur le pivot."""
        cu = bpy.data.curves.new("txt", "FONT")
        cu.body, cu.size, cu.extrude, cu.bevel_depth, cu.align_x = mot, hauteur, epaisseur, 0.0, "CENTER"
        cu.resolution_u = 3
        cu.space_character = 1.08
        ob = bpy.data.objects.new("txt", cu)
        bpy.context.scene.collection.objects.link(ob)
        me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        self._ajouter([(v.co.x, -v.co.z, v.co.y) for v in me.vertices], [tuple(p.vertices) for p in me.polygons],
                      [dict(c=tuple(c), rug=0.4, metal=0.0, teinte=0, lisse=False, ao=False) for _ in me.polygons])
        bpy.data.objects.remove(ob)
        bpy.data.meshes.remove(me)
        bpy.data.curves.remove(cu)

    # ---------------------------------------------------------------- finition
    def _normale(self, f):
        n = Vector()
        pts = [Vector(self.v[i]) for i in f]
        for p, q in zip(pts, pts[1:] + pts[:1]):
            n += Vector(((p.y - q.y) * (p.z + q.z), (p.z - q.z) * (p.x + q.x), (p.x - q.x) * (p.y + q.y)))
        return n.normalized() if n.length > 1e-12 else Vector((0, 0, 1))

    def _ombres(self):
        """Ombre de contact de chaque coin de face : part des rayons de l'hémisphère arrêtés à moins de PORTEE_AO m."""
        arbre = BVHTree.FromPolygons([Vector(v) for v in self.v], [list(f) for f in self.f], all_triangles=False, epsilon=0.0)
        sortie = []
        for f, a in zip(self.f, self.a):
            if not a["ao"]:
                sortie.append([1.0] * len(f))
                continue
            n = self._normale(f)
            t = n.orthogonal().normalized()
            b = n.cross(t)
            centre = sum((Vector(self.v[i]) for i in f), Vector()) / len(f)
            ligne = []
            for i in f:
                p = Vector(self.v[i])
                o = p + n * 0.012 + (centre - p) * 0.05
                occ = poids = 0.0
                for dx, dy, dz in RAYONS:
                    d = t * dx + b * dy + n * dz
                    hit = arbre.ray_cast(o, d, PORTEE_AO)
                    poids += dz
                    if hit[0] is not None:
                        occ += dz * (1.0 - hit[3] / PORTEE_AO)
                ligne.append(1.0 - occ / poids)
            sortie.append(ligne)
        return sortie

    def objet(self, coll, matiere):
        ombres = self._ombres()
        me = bpy.data.meshes.new("SM_FAC_" + self.nom)
        me.from_pydata(self.v, [], self.f)
        couleur = me.color_attributes.new("Couleur", "FLOAT_COLOR", "CORNER")
        grain = me.uv_layers.new(name="UV0")        # projection en boîte, en mètres : grain d'enduit (et tangentes dans Unreal)
        uv = me.uv_layers.new(name="UV1")           # données : zone de teinte, métal
        store_int = me.uv_layers.new(name="UV2")    # place dans la fenêtre (vitres des étages) ; (0, 0) ailleurs
        k = 0
        for f, a, om in zip(self.f, self.a, ombres):
            n = self._normale(f)
            axe = max(range(3), key=lambda i: abs(n[i]))
            for j in range(len(f)):
                x, y, z = self.v[f[j]]
                grain.data[k].uv = (y, z) if axe == 0 else (x, z) if axe == 1 else (x, y)
                bz = a.get("baie")
                # Unreal retourne v à l'import (v -> 1 - v) : les données rangées dans v sont écrites retournées
                store_int.data[k].uv = ((x - bz[0]) / (bz[2] - bz[0]), 1.0 - (z - bz[1]) / (bz[3] - bz[1])) if bz else (0.0, 1.0)
                c = a["c"][j] if a.get("coins") else a["c"]
                o = max(0.0, min(1.0, om[j])) ** 1.25
                if self.pied and a["teinte"] != 0.4:         # bas des murs sali par la rue (peint) : 60 cm
                    o *= 0.80 + 0.20 * max(0.0, min(1.0, self.v[f[j]][2] / 0.6))
                if abs(y) < 1e-4 and not a.get("coins"):     # coulures sous les appuis et sous le rebord (plan du mur seulement)
                    for cx0, cx1, cz, lon, force in self.coulures:
                        if cx0 - 1e-4 <= x <= cx1 + 1e-4 and cz - lon <= z <= cz + 1e-4:
                            o *= 1.0 - force * (1.0 - (cz - z) / lon)
                couleur.data[k].color = (c[0] * (OMBRE[0] + (1 - OMBRE[0]) * o), c[1] * (OMBRE[1] + (1 - OMBRE[1]) * o),
                                         c[2] * (OMBRE[2] + (1 - OMBRE[2]) * o), a["rug"])
                uv.data[k].uv = (a["teinte"] * 0.5, 1.0 - a["metal"])
                k += 1
        me.polygons.foreach_set("use_smooth", [a["lisse"] for a in self.a])
        me.materials.append(matiere)
        me.update()
        if any("n" in a for a in self.a):            # TG1 : feuilles : la normale de la masse (lumière douce), pas celle de la feuille
            normales = []
            for f, a in zip(self.f, self.a):
                normales += [tuple(n) for n in a["n"]] if "n" in a else [tuple(self._normale(f))] * len(f)
            me.polygons.foreach_set("use_smooth", [True] * len(self.f))
            me.normals_split_custom_set(normales)
        ob = bpy.data.objects.new("SM_FAC_" + self.nom, me)
        coll.objects.link(ob)
        if self.ponderer:
            mod = ob.modifiers.new("Normales", "WEIGHTED_NORMAL")  # normales pondérées par la surface des faces
            mod.keep_sharp, mod.weight = True, 50
        self.triangles = sum(len(f) - 2 for f in self.f)
        return ob

    def infos(self):
        xs, ys, zs = zip(*self.v)
        return dict(triangles=self.triangles, sommets=len(self.v),
                    boite=[round(min(xs), 3), round(min(ys), 3), round(min(zs), 3), round(max(xs), 3), round(max(ys), 3),
                           round(max(zs), 3)], vitres=self.vitres)


# -------------------------------------------------------------------- éléments communs

def menuiserie(p, x0, z0, x1, z1, y, c=MENUIS, teinte=0, meneau=True, traverse=None, e=0.07, store_int=False, verre=True):
    """Châssis (cadre, meneau, traverse) et sa vitre ; y : le plan de la vitre."""
    k = dict(rug=0.45, ch=0.012, seg=1, teinte=teinte)
    p.boite(x0, y - 0.05, z0, x0 + e, y + 0.03, z1, c, **k)
    p.boite(x1 - e, y - 0.05, z0, x1, y + 0.03, z1, c, **k)
    p.boite(x0, y - 0.05, z0, x1, y + 0.03, z0 + e, c, **k)
    p.boite(x0, y - 0.05, z1 - e, x1, y + 0.03, z1, c, **k)
    if meneau:
        xm = (x0 + x1) / 2
        p.boite(xm - e * 0.4, y - 0.045, z0 + e, xm + e * 0.4, y + 0.03, z1 - e, c, **k)
    if traverse:
        p.boite(x0 + e, y - 0.045, traverse - e * 0.4, x1 - e, y + 0.03, traverse + e * 0.4, c, **k)
    if verre:
        p.vitre(x0 + e * 0.6, z0 + e * 0.6, x1 - e * 0.6, z1 - e * 0.6, y - 0.004, baie=(x0, z0, x1, z1) if store_int else None)
    else:                                        # devanture : la vitre transparente est une pièce à part (immeuble.VITRES_RDC)
        p.vitres.append((round(x0 + e * 0.6, 3), round(z0 + e * 0.6, 3), round(x1 - e * 0.6, 3), round(z1 - e * 0.6, 3),
                         round(y - 0.004, 3)))


def tableaux(p, x0, z0, x1, z1, prof, c=BLANC, bas=False):
    zm, xm = (z0 + z1) / 2, (x0 + x1) / 2
    p.quad([(x0, 0, z0), (x0, prof, z0), (x0, prof, z1), (x0, 0, z1)], c, (xm, 0, zm))
    p.quad([(x1, 0, z0), (x1, prof, z0), (x1, prof, z1), (x1, 0, z1)], c, (xm, 0, zm))
    p.quad([(x0, 0, z1), (x1, 0, z1), (x1, prof, z1), (x0, prof, z1)], c, (xm, 0, zm))
    if bas:
        p.quad([(x0, 0, z0), (x1, 0, z0), (x1, prof, z0), (x0, prof, z0)], c, (xm, 0, zm))


def volet(p, xh, z0, z1, sens):
    """Volet de couleur, rabattu contre le mur et un peu entrouvert ; xh : la charnière ; sens : -1 vers la gauche, +1."""
    l = 0.56
    xa, xb = (xh - l, xh) if sens < 0 else (xh, xh + l)
    m = Matrix.Translation((xh, -0.01, 0)) @ Matrix.Rotation(math.radians(-7.0 * sens), 4, "Z") @ Matrix.Translation((-xh, 0.01, 0))
    # TG7 (27/12) : de vraies persiennes : cadre, traverse du milieu et lames inclinées tous les 7,5 cm (avant : six pavés pleins)
    k = dict(teinte=2, rug=0.55, ch=0.008, seg=1, mat=m)
    p.boite(xa, -0.060, z0, xa + 0.075, -0.012, z1, TEINTE, **k)
    p.boite(xb - 0.075, -0.060, z0, xb, -0.012, z1, TEINTE, **k)
    zm = z0 + (z1 - z0) * 0.48
    for za, zb in ((z0, z0 + 0.11), (zm - 0.045, zm + 0.045), (z1 - 0.09, z1)):
        p.boite(xa + 0.07, -0.058, za, xb - 0.07, -0.014, zb, TEINTE, **k)
    for za, zb in ((z0 + 0.11, zm - 0.045), (zm + 0.045, z1 - 0.09)):
        n = max(1, int(round((zb - za) / 0.075)))
        h = (zb - za) / n
        for j in range(n):
            c = za + (j + 0.5) * h
            lame = m @ Matrix.Translation((0, -0.036, c)) @ Matrix.Rotation(math.radians(-38.0), 4, "X") @ Matrix.Translation((0, 0.036, -c))
            p.boite(xa + 0.07, -0.041, c - 0.043, xb - 0.07, -0.031, c + 0.043, gris(0.93), teinte=2, rug=0.55, ch=0, mat=lame)
    p.boite(xh + sens * 0.02, -0.075, z0 + 0.25, xh + sens * 0.02 + 0.03, -0.055, z0 + 0.31, FER, rug=0.5, metal=0.3, ch=0, mat=m)


# -------------------------------------------------------------------- étages

def etage_fenetre(nom, volets):
    p = Piece(nom)
    xa, xb, za, zb = 0.90, 2.10, 0.85, 2.75
    p.mur(0, 0, W, HE, trous=[(xa, za, xb, zb)])
    tableaux(p, xa, za, xb, zb, T)
    menuiserie(p, xa, za, xb, zb, T - 0.03, traverse=za + (zb - za) * 0.70, store_int=True)
    k = dict(rug=0.7, ch=0.035)
    p.boite(xa - 0.20, -0.09, za, xa, 0.03, zb, BLANC, **k)                      # jambages
    p.boite(xb, -0.09, za, xb + 0.20, 0.03, zb, BLANC, **k)
    p.boite(xa - 0.27, -0.13, zb, xb + 0.27, 0.03, zb + 0.27, BLANC, **k)        # linteau qui déborde
    p.boite(xa - 0.33, -0.19, zb + 0.27, xb + 0.33, 0.03, zb + 0.34, BLANC, rug=0.7, ch=0.02)        # larmier (TG7)
    p.boite(1.40, -0.165, zb - 0.03, 1.60, 0.0, zb + 0.28, BLANC, rug=0.7, ch=0.025, effile=(0.72, 1.0))    # agrafe (TG7)
    p.boite(xa - 0.31, -0.25, za - 0.15, xb + 0.31, T, za, BLANC, rug=0.7, ch=0.04)   # appui épais
    for x in (xa - 0.14, xb - 0.02):
        p.boite(x, -0.17, za - 0.36, x + 0.16, 0.0, za - 0.14, BLANC, rug=0.7, ch=0.025, effile=(0.62, 1.0))      # consoles (TG7)
    p.coulures.append((xa - 0.31, xb + 0.31, za - 0.15, 0.70, 0.17))                 # salissure sous l'appui
    if volets:
        volet(p, xa - 0.22, za + 0.03, zb - 0.02, -1)
        volet(p, xb + 0.22, za + 0.03, zb - 0.02, +1)
    return p


def garde_corps_fer(p, xa, xb, z0, z1, y):
    """Garde-corps de fenêtre en ferronnerie, à fleur du mur (pas un balcon) : lisses, barreaux fins, une frise de ronds."""
    k = dict(rug=0.42, metal=0.3, ch=0, ao=False)
    p.boite(xa, y - 0.03, z1 - 0.045, xb, y + 0.02, z1, FER, **k)
    p.boite(xa, y - 0.015, z1 - 0.20, xb, y + 0.01, z1 - 0.175, FER, **k)
    p.boite(xa, y - 0.015, z0, xb, y + 0.01, z0 + 0.03, FER, **k)
    n = int(round((xb - xa) / 0.135))                        # 27/12 : barreaux de 16 mm tous les 10 cm : ils scintillaient à 60 m (film image par image)
    for i in range(n + 1):
        x = xa + (xb - xa) * i / n
        p.boite(x - 0.0125, y - 0.012, z0, x + 0.0125, y + 0.010, z1 - 0.18, FER, **k)
        if i < n:
            p.cylindre((x + (xb - xa) / n / 2, y - 0.002, z1 - 0.11), 0.045, 0.016, FER, axe="y", n=10, rug=0.42, metal=0.3, ao=False)


def etage_noble(nom, volets):
    """TG7 (27/12) : l'étage noble (premier étage des immeubles de Nice et d'Aix) : porte-fenêtre haute, encadrement mouluré à crossettes,
    frise, corniche et fronton une fenêtre sur deux, garde-corps de fer. Même gabarit que Etage_Fenetre (3 x 3,1 m) : il s'échange."""
    p = Piece(nom)
    xa, xb, za, zb = 0.88, 2.12, 0.16, 2.52
    p.mur(0, 0, W, HE, trous=[(xa, za, xb, zb)])
    tableaux(p, xa, za, xb, zb, T, bas=True)
    menuiserie(p, xa, za, xb, zb, T - 0.03, traverse=za + (zb - za) * 0.76, store_int=True)
    p.boite(xa + 0.07, T - 0.075, za + 0.07, xb - 0.07, T - 0.03, za + 0.42, MENUIS, rug=0.45, ch=0.012, seg=1)     # soubassement plein
    k = dict(rug=0.7, ch=0.025)
    for x0, x1 in ((xa - 0.17, xa), (xb, xb + 0.17)):
        p.boite(x0, -0.07, za - 0.10, x1, 0.03, zb, BLANC, **k)
    p.boite(xa - 0.21, -0.105, za - 0.16, xa - 0.13, 0.03, zb + 0.10, BLANC, rug=0.7, ch=0.02)                         # listel dehors
    p.boite(xb + 0.13, -0.105, za - 0.16, xb + 0.21, 0.03, zb + 0.10, BLANC, rug=0.7, ch=0.02)
    p.boite(xa - 0.26, -0.105, zb - 0.02, xb + 0.26, 0.03, zb + 0.10, BLANC, rug=0.7, ch=0.02)
    p.boite(xa - 0.17, -0.05, zb + 0.10, xb + 0.17, 0.03, zb + 0.25, BLANC, rug=0.75, ch=0.01, seg=1)                 # frise
    p.boite(xa - 0.30, -0.20, zb + 0.25, xb + 0.30, 0.03, zb + 0.31, BLANC, rug=0.7, ch=0.02)                          # corniche
    p.boite(xa - 0.36, -0.27, zb + 0.31, xb + 0.36, 0.03, zb + 0.37, BLANC, rug=0.7, ch=0.02)
    if volets:                                               # persiennes hautes, rabattues
        for xh, sens in ((xa - 0.24, -1), (xb + 0.24, +1)):
            volet(p, xh, za + 0.02, zb - 0.02, sens)
    else:                                                    # fronton bas : deux rampants et le tympan
        zf, m = zb + 0.37, (xa + xb) / 2
        demi = m - (xa - 0.34)
        a = math.atan2(0.17, demi)
        for s in (-1, 1):
            mat = Matrix.Translation((m, 0, zf + 0.17)) @ Matrix.Rotation(a * s, 4, "Y") @ Matrix.Translation((-m, 0, -(zf + 0.17)))
            x0, x1 = (m - demi / math.cos(a), m) if s < 0 else (m, m + demi / math.cos(a))
            p.boite(x0, -0.25, zf + 0.105, x1, 0.03, zf + 0.17, BLANC, rug=0.7, ch=0.018, mat=mat)
        p.quad([(m - demi, -0.06, zf), (m + demi, -0.06, zf), (m, -0.06, zf + 0.16)], BLANC, (m, -10.0, zf), rug=0.75)
    p.boite(xa - 0.28, -0.24, za - 0.16, xb + 0.28, T, za - 0.02, BLANC, rug=0.7, ch=0.03)                             # appui
    for x in (xa - 0.13, xb - 0.03):
        p.boite(x, -0.19, za - 0.16 - 0.0, x + 0.16, 0.0, za - 0.10, BLANC, rug=0.7, ch=0.02)
    garde_corps_fer(p, xa - 0.10, xb + 0.10, za + 0.02, za + 0.98, -0.12)
    return p


def etage_attique(nom, volets):
    """TG7 (27/12) : le dernier étage, sous la corniche : bandeau au plancher, fenêtre plus basse à encadrement simple."""
    p = Piece(nom)
    xa, xb, za, zb = 0.95, 2.05, 0.78, 2.28
    p.mur(0, 0, W, HE, trous=[(xa, za, xb, zb)])
    tableaux(p, xa, za, xb, zb, T)
    menuiserie(p, xa, za, xb, zb, T - 0.03, store_int=True)
    p.boite(0, -0.17, -0.02, W, 0.03, 0.07, BLANC, rug=0.7, ch=0.025, axes="x")                                        # bandeau filant
    p.boite(0, -0.10, 0.07, W, 0.03, 0.17, BLANC, rug=0.7, ch=0.02, axes="x")
    p.coulures.append((0.0, W, -0.02, 0.4, 0.10))
    k = dict(rug=0.7, ch=0.025)
    p.boite(xa - 0.15, -0.065, za, xa, 0.03, zb, BLANC, **k)
    p.boite(xb, -0.065, za, xb + 0.15, 0.03, zb, BLANC, **k)
    p.boite(xa - 0.15, -0.065, zb, xb + 0.15, 0.03, zb + 0.16, BLANC, **k)
    p.boite(xa - 0.20, -0.19, za - 0.11, xb + 0.20, T, za, BLANC, rug=0.7, ch=0.03)
    p.coulures.append((xa - 0.20, xb + 0.20, za - 0.11, 0.55, 0.16))
    if volets:
        volet(p, xa - 0.16, za + 0.02, zb - 0.02, -1)
        volet(p, xb + 0.16, za + 0.02, zb - 0.02, +1)
    return p


def etage_plein():
    p = Piece("Etage_Plein")
    p.mur(0, 0, W, HE)
    return p


# -------------------------------------------------------------------- rez-de-chaussée

def rdc_haut(p):
    p.mur(0, 4.07, W, HR, pas=0.15)                          # bande d'enduit entre la devanture et le rebord
    p.coulures.append((0.0, W, HR, 0.43, 0.14))              # salissure sous le rebord


def devanture_haut(p):
    """Bandeau d'enseigne et sa petite corniche : continus d'une travée à l'autre (arêtes chanfreinées le long de X seulement)."""
    p.boite(0, -0.13, 3.10, W, 0.03, 3.95, gris(0.62), teinte=2, rug=0.5, ch=0.03, axes="x")
    p.boite(0, -0.16, 3.24, W, -0.10, 3.82, BLANC, rug=0.6, ch=0.02, axes="x")   # panneau clair où se lit l'enseigne
    p.boite(0, -0.25, 3.95, W, 0.03, 4.07, BLANC, rug=0.7, ch=0.03, axes="x")


def allege(p, x0, x1):
    p.boite(x0, -0.05, 0.0, x1, 0.22, 0.55, gris(0.62), teinte=2, rug=0.5, ch=0.025)
    if x1 - x0 > 0.5:
        p.boite(x0 + 0.13, -0.075, 0.14, x1 - 0.13, -0.04, 0.43, gris(0.78), teinte=2, rug=0.5, ch=0.015, seg=1)


def rdc_vitrine():
    p = Piece("RDC_Vitrine")
    rdc_haut(p)
    devanture_haut(p)
    x0, x1 = 0.22, W - 0.22
    p.mur(0, 0, x0, 3.10, c=BLANC, teinte=0)
    p.mur(x1, 0, W, 3.10, c=BLANC, teinte=0)
    allege(p, x0, x1)
    p.boite(0, -0.07, 0, W, 0.03, 0.10, SOCLE, rug=0.8, ch=0.02, axes="x")
    menuiserie(p, x0, 0.55, x1, 3.10, 0.16, c=gris(0.50), teinte=2, meneau=False, traverse=2.50, e=0.09, verre=False)
    return p


def rdc_porte_commerce():
    """Devanture avec la porte du commerce : une baie libre de 1,30 x 2,50 m (les vantaux sont des pièces à part)."""
    p = Piece("RDC_Porte_Commerce")
    rdc_haut(p)
    devanture_haut(p)
    x0, x1 = 0.22, W - 0.22
    p.mur(0, 0, x0, 3.10, c=BLANC, teinte=0)
    p.mur(x1, 0, W, 3.10, c=BLANC, teinte=0)
    for xa, xb in ((x0, PX0), (PX1, x1)):
        allege(p, xa, xb)
        menuiserie(p, xa, 0.55, xb, 3.10, 0.16, c=gris(0.50), teinte=2, meneau=False, traverse=2.50, e=0.09, verre=False)
    menuiserie(p, PX0, 2.50, PX1, 3.10, 0.16, c=gris(0.50), teinte=2, meneau=False, e=0.09, verre=False)      # imposte
    p.boite(PX0 - 0.02, -0.12, -0.02, PX1 + 0.02, 0.40, 0.03, SOCLE, rug=0.7, ch=0.015)          # seuil
    p.boite(0, -0.07, 0, x0 + 0.6, 0.03, 0.10, SOCLE, rug=0.8, ch=0.02, axes="x")
    p.boite(PX1, -0.07, 0, W, 0.03, 0.10, SOCLE, rug=0.8, ch=0.02, axes="x")
    return p


def bossage(p, trou=None, z0=0.55, z1=4.07):
    """Assises de pierre à joints creux (rez-de-chaussée) ; trou = (x0, x1, z1) : la baie d'une porte."""
    n = 7
    h = (z1 - z0) / n
    for k in range(n):
        za, zb = z0 + k * h, z0 + (k + 1) * h
        xs = [0.0, 1.5, W] if k % 2 == 0 else [0.0, 0.75, 2.25, W]
        for xa, xb in zip(xs, xs[1:]):
            morceaux = [(xa, xb)]
            if trou and za < trou[2] - 0.02:
                morceaux = [(xa, min(xb, trou[0])), (max(xa, trou[1]), xb)]
            for ma, mb in morceaux:
                if mb - ma > 0.12:
                    p.boite(ma + 0.012, -0.06, za + 0.012, mb - 0.012, 0.03, zb - 0.012, PIERRE, rug=0.8, ch=0.03)


def rdc_plein():
    p = Piece("RDC_Plein")
    rdc_haut(p)
    p.mur(0, 0, W, 4.07, c=JOINT, teinte=0)
    bossage(p)
    p.boite(0, -0.10, 0, W, 0.03, 0.55, SOCLE, rug=0.8, ch=0.035, axes="x")
    return p


def rdc_fenetre():
    """TG7 (27/12) : rez-de-chaussée de pierre à fenêtre haute et barreaux (angles et retours d'immeubles : on n'y entre pas, on n'y voit pas)."""
    p = Piece("RDC_Fenetre")
    xa, xb, za, zb = 0.90, 2.10, 1.35, 3.35
    rdc_haut(p)
    p.mur(0, 0, W, 4.07, trous=[(xa, za, xb, zb)], c=JOINT, teinte=0)
    n, h = 7, (4.07 - 0.55) / 7                              # mêmes assises que `bossage`, interrompues par la baie
    for k in range(n):
        z0, z1 = 0.55 + k * h, 0.55 + (k + 1) * h
        xs = [0.0, 1.5, W] if k % 2 == 0 else [0.0, 0.75, 2.25, W]
        for x0, x1 in zip(xs, xs[1:]):
            morceaux = [(x0, x1)]
            if z1 > za - 0.10 and z0 < zb + 0.30:
                morceaux = [(x0, min(x1, xa - 0.18)), (max(x0, xb + 0.18), x1)]
            for ma, mb in morceaux:
                if mb - ma > 0.12:
                    p.boite(ma + 0.012, -0.06, z0 + 0.012, mb - 0.012, 0.03, z1 - 0.012, PIERRE, rug=0.8, ch=0.03)
    p.boite(0, -0.10, 0, W, 0.03, 0.55, SOCLE, rug=0.8, ch=0.035, axes="x")
    tableaux(p, xa, za, xb, zb, T)
    menuiserie(p, xa, za, xb, zb, T - 0.03, traverse=za + (zb - za) * 0.68, store_int=True)
    k = dict(rug=0.7, ch=0.03)
    p.boite(xa - 0.18, -0.09, za, xa, 0.03, zb, BLANC, **k)
    p.boite(xb, -0.09, za, xb + 0.18, 0.03, zb, BLANC, **k)
    p.boite(xa - 0.24, -0.12, zb, xb + 0.24, 0.03, zb + 0.28, BLANC, **k)
    p.boite(1.40, -0.16, zb - 0.03, 1.60, 0.0, zb + 0.31, BLANC, rug=0.7, ch=0.025, effile=(0.72, 1.0))
    p.boite(xa - 0.24, -0.20, za - 0.14, xb + 0.24, T, za, BLANC, rug=0.7, ch=0.035)
    g = dict(rug=0.42, metal=0.3, ch=0, ao=False)
    for i in range(9):
        x = xa + (xb - xa) * (i + 0.5) / 9
        p.boite(x - 0.0125, -0.047, za, x + 0.0125, -0.025, zb, FER, **g)
    for z in (za + 0.12, (za + zb) / 2, zb - 0.12):
        p.boite(xa - 0.02, -0.050, z - 0.012, xb + 0.02, -0.022, z + 0.012, FER, **g)
    return p


def rdc_porte():
    """Porte de l'immeuble : baie libre de 1,30 x 2,15 m, imposte vitrée, encadrement et auvent de couleur (entrée lisible de
    loin, et un rebord de plus)."""
    p = Piece("RDC_Porte")
    zl = 2.75
    rdc_haut(p)
    p.mur(0, 0, W, 4.07, trous=[(PX0, 0, PX1, zl)], c=JOINT, teinte=0)
    bossage(p, trou=(PX0 - 0.22, PX1 + 0.22, zl + 0.28))
    p.boite(0, -0.10, 0, PX0 - 0.22, 0.03, 0.55, SOCLE, rug=0.8, ch=0.035, axes="x")
    p.boite(PX1 + 0.22, -0.10, 0, W, 0.03, 0.55, SOCLE, rug=0.8, ch=0.035, axes="x")
    k = dict(rug=0.7, ch=0.035)
    p.boite(PX0 - 0.22, -0.13, 0, PX0, 0.03, zl, BLANC, **k)
    p.boite(PX1, -0.13, 0, PX1 + 0.22, 0.03, zl, BLANC, **k)
    p.boite(PX0 - 0.28, -0.16, zl, PX1 + 0.28, 0.03, zl + 0.28, BLANC, **k)
    p.boite(PX0 - 0.45, -0.95, zl + 0.28, PX1 + 0.45, 0.03, zl + 0.40, TEINTE, teinte=2, rug=0.5, ch=0.035)      # auvent
    tableaux(p, PX0, 0, PX1, zl, 0.24)
    menuiserie(p, PX0, 2.18, PX1, zl, 0.20, c=gris(0.55), teinte=2, meneau=True, e=0.08)                      # imposte
    p.boite(PX0 - 0.05, -0.32, -0.02, PX1 + 0.05, 0.45, 0.05, SOCLE, rug=0.7, ch=0.02)                        # marche
    return p


def rdc_pilastre():
    p = Piece("RDC_Pilastre")
    p.boite(-0.26, -0.15, 0, 0.26, 0.03, 0.55, SOCLE, rug=0.8, ch=0.035)
    p.boite(-0.20, -0.10, 0.55, 0.20, 0.03, 2.86, BLANC, rug=0.7, ch=0.035)
    p.boite(-0.25, -0.15, 2.86, 0.25, 0.03, 3.10, BLANC, rug=0.7, ch=0.035)
    return p


def rdc_coque():
    """Intérieur provisoire d'un commerce : boîte d'un mètre de côté vue de dedans (sol, murs, plafond), étirée par l'instance."""
    p = Piece("RDC_Coque")
    m = (0.5, 0.5, 0.5)
    k = dict(rug=0.6)                                        # peinture lisse : ni grain ni salissure (pièce étirée)
    p.quad([(0, 0, 0.02), (1, 0, 0.02), (1, 1, 0.02), (0, 1, 0.02)], PARQUET, m, rug=0.5)
    p.quad([(0, 0, 1), (1, 0, 1), (1, 1, 1), (0, 1, 1)], hexa("#F4F0E8"), m, **k)
    p.quad([(0, 1, 0), (1, 1, 0), (1, 1, 1), (0, 1, 1)], MUR_INT, m, **k)
    p.quad([(0, 0, 0), (0, 1, 0), (0, 1, 1), (0, 0, 1)], MUR_INT, m, **k)
    p.quad([(1, 0, 0), (1, 1, 0), (1, 1, 1), (1, 0, 1)], MUR_INT, m, **k)
    return p


def comptoir():
    """Comptoir provisoire du commerce, avec sa caisse (ce qu'on braque) : pivot en bas à gauche, la face client vers la rue."""
    p = Piece("Comptoir")
    p.boite(0, 0, 0, 2.2, 0.60, 0.92, gris(0.70), teinte=2, rug=0.5, ch=0.03)
    p.boite(-0.05, -0.06, 0.92, 2.25, 0.66, 0.98, BLANC, rug=0.4, ch=0.02)
    p.boite(0.10, -0.02, 0.10, 2.10, 0.0, 0.80, gris(0.86), teinte=2, rug=0.5, ch=0.015, seg=1)
    p.boite(1.45, 0.12, 0.98, 1.95, 0.50, 1.14, FER, rug=0.4, metal=0.4, ch=0.02)          # caisse
    p.boite(1.52, 0.30, 1.14, 1.88, 0.36, 1.42, FER, rug=0.3, metal=0.4, ch=0.015, seg=1)   # écran
    return p


PRODUITS = [hexa("#D93A2B"), hexa("#F2C230"), hexa("#4FA35A"), hexa("#F7F0E1"), hexa("#7A4E9C"), hexa("#E88F7A"), hexa("#2F6F7A")]


def rayonnage():
    """Rayonnage provisoire (2,8 m, 4 tablettes, boîtes de couleur) : dos au mur du fond, face vers la rue."""
    p = Piece("Rayonnage")
    p.boite(0, 0.34, 0, 2.8, 0.40, 2.05, BLANC, rug=0.6, ch=0.01, seg=1)
    for x in (0.0, 1.38, 2.76):
        p.boite(x, 0, 0, x + 0.04, 0.40, 2.05, BLANC, rug=0.6, ch=0)
    for j in range(5):
        z = 0.12 + j * 0.46
        p.boite(0, 0, z, 2.8, 0.40, z + 0.04, BLANC, rug=0.6, ch=0)
        if j == 4:
            break
        x, i = 0.08, j * 3
        while x < 2.62:
            l = 0.16 + 0.07 * ((i * 7) % 3)
            if not (1.30 < x + l and x < 1.46):
                h = 0.22 + 0.05 * ((i * 5) % 4)
                p.boite(x, 0.05, z + 0.04, x + l, 0.30, z + 0.04 + h, PRODUITS[(i * 3 + j) % len(PRODUITS)], rug=0.5, ch=0,
                        ao=False)
            x += l + 0.03
            i += 1
    return p


def porte_vitree():
    """Vantail vitré du commerce : pivot à la charnière, le vantail vers +X ; les deux faces sont pareilles."""
    p = Piece("Porte_Vitree")
    l, z0, z1, e = 0.645, 0.03, 2.47, 0.075
    k = dict(rug=0.45, ch=0.012, seg=1, teinte=2)
    c = gris(0.50)
    p.boite(0, -0.025, z0, e, 0.025, z1, c, **k)
    p.boite(l - e, -0.025, z0, l, 0.025, z1, c, **k)
    p.boite(0, -0.025, z1 - e, l, 0.025, z1, c, **k)
    p.boite(0, -0.025, z0, l, 0.025, z0 + 0.28, c, **k)                           # plinthe pleine
    for face in (-1, 1):
        p.vitre(e * 0.6, z0 + 0.26, l - e * 0.6, z1 - e * 0.6, face * 0.004, face=face, note=False)
    p.boite(l - 0.13, -0.07, 0.95, l - 0.10, 0.07, 1.45, LAITON, rug=0.3, metal=0.8, ch=0.008, seg=1)   # barre de tirage
    return p


def porte_bois():
    p = Piece("Porte_Bois")
    l, z0, z1 = 0.645, 0.06, 2.16
    p.boite(0, -0.03, z0, l, 0.03, z1, gris(0.70), teinte=2, rug=0.45, ch=0.014, seg=1)
    for za, zb in ((0.20, 0.95), (1.10, 2.02)):
        p.boite(0.10, -0.048, za, l - 0.10, 0.048, zb, gris(0.86), teinte=2, rug=0.45, ch=0.018, seg=1)
    p.cylindre((l - 0.07, 0, 1.05), 0.035, 0.16, LAITON, axe="y", rug=0.3, metal=0.8)
    return p


# -------------------------------------------------------------------- angles, rebord, couronnement

def angle_rdc():
    """Pile d'angle du rez-de-chaussée : le coin du bâtiment est au pivot, l'intérieur vers +X et +Y."""
    p = Piece("Angle_RDC")
    p.boite(-0.15, -0.15, 0, 0.45, 0.45, 0.55, SOCLE, rug=0.8, ch=0.04)
    p.boite(-0.10, -0.10, 0.55, 0.40, 0.40, 3.95, BLANC, rug=0.7, ch=0.04)
    p.boite(-0.27, -0.27, 3.95, 0.42, 0.42, 4.07, BLANC, rug=0.7, ch=0.03)
    return p


def angle_etage():
    """Chaîne d'angle : pierres longues et courtes en alternance, sur un étage."""
    p = Piece("Angle_Etage")
    n = 6
    h = HE / n
    for k in range(n):
        a, b = (0.62, 0.36) if k % 2 == 0 else (0.36, 0.62)
        p.boite(-0.07, -0.07, k * h + 0.015, a, b, (k + 1) * h - 0.015, BLANC, rug=0.75, ch=0.035)
    return p


REBORD = 0.38     # saillie du rebord au-dessus du rez-de-chaussée : assez pour s'y tenir ou s'y accrocher


def bandeau():
    p = Piece("Bandeau")
    p.boite(0, -REBORD, -0.09, W, 0.03, 0.09, BLANC, rug=0.7, ch=0.035, axes="x")
    p.boite(0, -REBORD + 0.12, -0.20, W, 0.03, -0.09, BLANC, rug=0.7, ch=0.03, axes="x")
    return p


def bandeau_angle():
    p = Piece("Bandeau_Angle")
    p.boite(-REBORD, -REBORD, -0.09, 0.03, 0.03, 0.09, BLANC, rug=0.7, ch=0.035)
    p.boite(-REBORD + 0.12, -REBORD + 0.12, -0.20, 0.03, 0.03, -0.09, BLANC, rug=0.7, ch=0.03)
    return p


CORNICHE = ((0.10, -0.12, 0.0, 0.03), (0.34, 0.0, 0.14, 0.04), (0.55, 0.14, 0.34, 0.05))   # saillie, z0, z1, chanfrein


def couronnement():
    """Corniche épaisse en trois ressauts, acrotère (0,88 m au-dessus de la dalle du toit : on s'y cache) et couvertine."""
    p = Piece("Couronnement")
    for s, za, zb, ch in CORNICHE:
        p.boite(0, -s, za, W, 0.03, zb, BLANC, rug=0.7, ch=ch, axes="x")
    p.boite(0, -0.05, -0.46, W, 0.03, -0.12, BLANC, rug=0.75, ch=0.012, seg=1, axes="x")            # frise (TG7)
    p.boite(0, -0.085, -0.52, W, 0.03, -0.46, BLANC, rug=0.7, ch=0.015, seg=1, axes="x")
    for k in range(6):                                                                              # modillons (TG7)
        x = 0.25 + 0.5 * k
        p.boite(x - 0.075, -0.30, -0.10, x + 0.075, 0.0, 0.01, BLANC, rug=0.7, ch=0.02)
        p.boite(x - 0.06, -0.19, -0.30, x + 0.06, 0.0, -0.09, BLANC, rug=0.7, ch=0.02)
    p.boite(0, 0.0, 0.34, W, 0.30, 1.20, TEINTE, teinte=1, rug=0.9, ch=0)
    p.boite(0, -0.07, 1.20, W, 0.37, 1.30, ZINC, rug=0.35, metal=0.6, ch=0.025, axes="x")
    return p


def couronnement_angle():
    p = Piece("Couronnement_Angle")
    for s, za, zb, ch in CORNICHE:
        p.boite(-s, -s, za, 0.03, 0.03, zb, BLANC, rug=0.7, ch=ch)
    p.boite(-0.07, -0.07, 1.20, 0.37, 0.37, 1.30, ZINC, rug=0.35, metal=0.6, ch=0.025)
    return p


# -------------------------------------------------------------------- toit, store, échelle, enseignes

def toit_dalle():
    p = Piece("Toit_Dalle")
    p.quad([(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)], GRAVIER, (0.5, 0.5, 10), rug=0.95, ao=False)
    return p


def vitre_unite():
    """Vitre transparente des devantures : un mètre carré dans le plan du mur, étiré par l'instance (matière M_FAC_Vitre dans
    Unreal ; opaque à reflet peint dans le rendu Blender)."""
    p = Piece("Vitre")
    p.vitre(0.0, 0.0, 1.0, 1.0, 0.0, note=False)
    return p


def sol(nom, couleur):
    """Sol de la carte d'essai (pas une pièce d'immeuble) : un mètre carré, étiré par l'instance."""
    p = Piece(nom)
    p.quad([(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)], couleur, (0.5, 0.5, 10), rug=0.9, ao=False)
    return p


def toit_edicule():
    """La sortie de l'escalier sur le toit (pivot au centre, au sol) : un abri, et la porte par où l'on monte."""
    p = Piece("Toit_Edicule")
    p.boite(-1.3, -1.6, 0, 1.3, 1.6, 2.5, TEINTE, teinte=1, rug=0.9, ch=0.04)
    p.boite(-1.48, -1.78, 2.5, 1.48, 1.78, 2.66, BLANC, rug=0.7, ch=0.04)
    p.boite(-0.47, -1.65, 0.04, 0.47, -1.58, 2.08, gris(0.70), teinte=2, rug=0.45, ch=0.015, seg=1)
    p.cylindre((0.36, -1.67, 1.05), 0.035, 0.06, LAITON, axe="y", rug=0.3, metal=0.8)
    return p


def toit_clim():
    p = Piece("Toit_Clim")
    p.boite(-0.55, -0.32, 0.12, 0.55, 0.32, 0.97, CLIM, rug=0.5, metal=0.3, ch=0.035)
    for x in (-0.45, 0.33):
        p.boite(x, -0.30, 0, x + 0.12, 0.30, 0.12, FER, rug=0.5, metal=0.5, ch=0.01, seg=1)
    p.cylindre((0.0, -0.325, 0.55), 0.30, 0.03, FER, axe="y", n=20, rug=0.5, metal=0.5)
    p.cylindre((0.0, -0.345, 0.55), 0.09, 0.03, CLIM, axe="y", n=12, rug=0.5, metal=0.3)
    return p


def toit_souche():
    p = Piece("Toit_Souche")
    p.boite(-0.45, -0.30, 0, 0.45, 0.30, 1.30, TEINTE, teinte=1, rug=0.9, ch=0.035)
    p.boite(-0.53, -0.38, 1.30, 0.53, 0.38, 1.42, BLANC, rug=0.7, ch=0.03)
    for x in (-0.22, 0.22):
        p.cylindre((x, 0, 1.60), 0.13, 0.36, TERRE_CUITE, rayon2=0.10, rug=0.8)
    return p


def store():
    """Store banne à rayures (couleur d'accent et blanc) : pivot sur le mur, en haut ; il descend de 0,55 m sur 1,25 m."""
    p = Piece("Store")
    pente = Matrix.Rotation(math.asin(0.55 / 1.37), 4, "X")
    n = 10
    for k in range(n):
        xa, xb = W * k / n, W * (k + 1) / n
        c, t = (TEINTE, 2) if k % 2 == 0 else (BLANC, 0)
        p.boite(xa, -1.37, -0.035, xb, 0.0, 0.0, c, teinte=t, rug=0.85, ch=0, mat=pente)
        p.boite(xa, -1.275, -0.80, xb, -1.245, -0.55, c, teinte=t, rug=0.85, ch=0, effile=(0.45, 1.0))    # lambrequin
    p.boite(0, -1.285, -0.585, W, -1.245, -0.545, FER, rug=0.4, metal=0.6, ch=0)
    return p


ACIER = hexa("#5B6068")
ESC_L1, ESC_L2 = (-1.30, -0.45), (-2.15, -1.30)      # les deux volées (y) : la première longe le mur, à 45 cm


def volee(p, xa, xb, ya, yb, za, zb, n, rampes=()):
    """Marches d'acier de xa vers xb (dans un sens ou dans l'autre), de za à zb ; limons ; main courante aux y de `rampes`."""
    k = dict(rug=0.45, metal=0.6, ch=0, ao=False)
    dx, dz = (xb - xa) / n, (zb - za) / n
    for i in range(n):
        x0, x1 = sorted((xa + dx * i, xa + dx * (i + 1)))
        z = za + dz * (i + 1)
        p.boite(x0, ya, z - 0.04, x1 + 0.02, yb, z, ACIER, **k)
    pente = (zb - za) / (xb - xa)
    x0, x1 = sorted((xa, xb))
    cis = Matrix.Identity(4)
    cis[2][0], cis[2][3] = pente, -pente * xa
    for y in (ya, yb - 0.04):
        p.boite(x0, y, za - 0.26, x1, y + 0.04, za - 0.03, FER, mat=cis, **k)
    for y in rampes:
        p.boite(x0, y, za + 1.02, x1, y + 0.04, za + 1.07, FER, mat=cis, **k)
        p.boite(x0, y, za + 0.55, x1, y + 0.03, za + 0.58, FER, mat=cis, **k)
        for j in range(1, n, 3):
            xp, zp = xa + dx * (j + 0.5), za + dz * (j + 1)
            p.boite(xp - 0.02, y, zp, xp + 0.02, y + 0.04, zp + 1.0 - abs(dz) * 0.5, FER, **k)


def garde_corps(p, x0, y0, x1, y1, z):
    """Garde-corps droit d'un palier, de (x0, y0) à (x1, y1), à la hauteur z du palier (le long de X ou de Y)."""
    k = dict(rug=0.45, metal=0.6, ch=0, ao=False)
    e = 0.04
    for h in (0.55, 1.02):
        p.boite(min(x0, x1), min(y0, y1), z + h, max(x0, x1) + e, max(y0, y1) + e, z + h + 0.05, FER, **k)
    n = max(1, int(round(max(abs(x1 - x0), abs(y1 - y0)) / 0.85)))
    for j in range(n + 1):
        x, y = x0 + (x1 - x0) * j / n, y0 + (y1 - y0) * j / n
        p.boite(x, y, z, x + e, y + e, z + 1.05, FER, **k)


def escalier(nom, hauteur):
    """Un niveau de l'escalier extérieur du toit : palier du niveau (x de 0 à 0,9), première volée le long du mur jusqu'au palier
    de mi-étage (x de 3,54 à 4,44), deuxième volée en retour jusqu'au niveau suivant. Pivot sur le mur, au début de la cage. On y
    marche (marches de 19 à 21 cm) : c'est l'accès au toit, pas un décor."""
    p = Piece(nom)
    k = dict(rug=0.45, metal=0.6, ch=0, ao=False)
    x0, x1, x2, x3 = IM.ESC_X
    ya, yb = ESC_L2[0], ESC_L1[1]
    n = 11 if hauteur > 4.0 else 8
    if hauteur < 4.0:                                        # au sol, pas de palier : on part du trottoir
        p.boite(x0, ya, -0.06, x1, yb, 0.0, ACIER, **k)
    volee(p, x1, x2, ESC_L1[0], ESC_L1[1], 0.0, hauteur / 2, n)
    p.boite(x2, ya, hauteur / 2 - 0.06, x3, yb, hauteur / 2, ACIER, **k)
    volee(p, x2, x1, ESC_L2[0], ESC_L2[1], hauteur / 2, hauteur, n, rampes=(ya,))
    garde_corps(p, x3 - 0.04, ya, x3 - 0.04, yb - 0.04, hauteur / 2)               # bout du palier de mi-étage
    garde_corps(p, x2, ya, x3 - 0.04, ya, hauteur / 2)
    garde_corps(p, x0, ya, x0, yb - 0.04, hauteur)                                 # bout du palier du niveau suivant
    garde_corps(p, x0, ya, x1, ya, hauteur)
    for x in (x0, x3 - 0.07):                                                      # poteaux et attaches au mur
        for y in (ya, yb - 0.07):
            p.boite(x, y, 0.0, x + 0.07, y + 0.07, hauteur, FER, **k)
        for z in (hauteur / 2, hauteur):
            p.boite(x, yb - 0.02, z - 0.14, x + 0.07, 0.03, z - 0.06, FER, **k)
    return p


def escalier_toit():
    """Le haut de l'escalier : dernier palier, une volée courte jusqu'au dessus de l'acrotère, une passerelle par-dessus la
    corniche, et deux marches du côté du toit (on redescend sur la dalle, on remonte sans sauter)."""
    p = Piece("Escalier_Toit")
    k = dict(rug=0.45, metal=0.6, ch=0, ao=False)
    x0, x1, _, x3 = IM.ESC_X
    ya, yb = ESC_L2[0], ESC_L1[1]
    h = IM.H_COURONNEMENT
    p.boite(x0, ya, -0.06, x1, yb, 0.0, ACIER, **k)
    volee(p, x1, 3.0, ESC_L1[0], ESC_L1[1], 0.0, h, 7, rampes=(ESC_L1[0] - 0.04,))
    p.boite(3.0, ESC_L1[0], h - 0.06, x3, -0.05, h, ACIER, **k)                    # passerelle jusqu'à la couvertine
    garde_corps(p, 3.0, ESC_L1[0] - 0.04, x3 - 0.04, ESC_L1[0] - 0.04, h)
    garde_corps(p, x3 - 0.04, ESC_L1[0] - 0.04, x3 - 0.04, -0.10, h)
    garde_corps(p, x0, ya, x0, yb - 0.04, 0.0)
    garde_corps(p, x0, ya, x1, ya, 0.0)
    for x in (3.0, x3 - 0.07):
        p.boite(x, ESC_L1[0], -0.06, x + 0.07, ESC_L1[0] + 0.07, h, FER, **k)
    p.boite(3.25, 0.37, IM.H_TOIT, 4.15, 0.67, 1.0, ACIER, **k)                    # marches du côté du toit
    p.boite(3.25, 0.67, IM.H_TOIT, 4.15, 0.97, 0.71, ACIER, **k)
    return p


def echelle():
    """Échelle de toit en acier, sur un étage (pivot sur le mur, au milieu de l'échelle)."""
    p = Piece("Echelle")
    k = dict(rug=0.4, metal=0.6, ch=0, ao=False)
    for x in (-0.26, 0.21):
        p.boite(x, -0.22, 0, x + 0.05, -0.17, HE, FER, **k)
        for z in (0.6, 2.4):
            p.boite(x, -0.20, z, x + 0.05, 0.02, z + 0.04, FER, **k)
    for j in range(10):
        p.boite(-0.21, -0.21, 0.15 + j * 0.31, 0.21, -0.18, 0.18 + j * 0.31, FER, **k)
    return p


def enseigne(nom, mot):
    p = Piece(nom)
    p.texte(mot, 0.40, LETTRES)
    return p


PIECES = [
    lambda: etage_fenetre("Etage_Fenetre", False), lambda: etage_fenetre("Etage_Fenetre_Volets", True), etage_plein,
    lambda: etage_noble("Etage_Noble", False), lambda: etage_noble("Etage_Noble_Volets", True),
    lambda: etage_attique("Etage_Attique", False), lambda: etage_attique("Etage_Attique_Volets", True),
    rdc_vitrine, rdc_porte_commerce, rdc_plein, rdc_fenetre, rdc_porte, rdc_pilastre, rdc_coque, porte_vitree, porte_bois,
    comptoir, rayonnage, angle_rdc, angle_etage, bandeau, bandeau_angle, couronnement, couronnement_angle,
    toit_dalle, toit_edicule, toit_clim, toit_souche, store,
    lambda: escalier("Escalier_RDC", HR), lambda: escalier("Escalier_Etage", HE), escalier_toit,
    lambda: enseigne("Enseigne_A", "CHEZ MALOU"), lambda: enseigne("Enseigne_B", "LA BONNE PIOCHE"),
    vitre_unite, lambda: sol("Sol_Trottoir", hexa("#BDB6AA")), lambda: sol("Sol_Chaussee", hexa("#5A5A66")),
]


def grain(chemin, taille=512):
    """La seule texture du kit (T_FAC_Grain, 512 px, données linéaires) : R, V = pente du grain d'enduit (normale), B = variation
    lente de la teinte. Bruit filtré dans l'espace des fréquences : il se répète sans raccord."""
    import numpy as np
    rng = np.random.default_rng(13)
    f = np.fft.fftfreq(taille) * taille
    r = np.hypot(*np.meshgrid(f, f))

    def bruit(bas, haut):
        spectre = np.fft.fft2(rng.standard_normal((taille, taille))) * ((r >= bas) & (r <= haut)) / np.maximum(r, 1.0) ** 0.8
        b = np.real(np.fft.ifft2(spectre))
        return (b - b.mean()) / (b.std() + 1e-9)
    h = bruit(6, 70)
    dx, dy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 0.5, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 0.5
    k = 0.5 / max(np.abs(dx).max(), np.abs(dy).max())
    px = np.ones((taille, taille, 4), dtype=np.float32)
    px[..., 0], px[..., 1] = 0.5 + dx * k, 0.5 + dy * k
    px[..., 2] = np.clip(0.5 + bruit(1, 5) * 0.22, 0.0, 1.0)
    img = bpy.data.images.new("T_FAC_Grain", taille, taille, alpha=False, is_data=True)
    img.pixels.foreach_set(px.ravel())
    img.filepath_raw, img.file_format = chemin, "PNG"
    img.save()
    bpy.data.images.remove(img)


# -------------------------------------------------------------------- matière, scène, rendu

def matiere():
    """La matière unique du kit, version Blender (la version Unreal, M_FAC_Stylise, fait le même calcul : importer.py)."""
    m = bpy.data.materials.new("M_FAC_Stylise")
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    N = nt.nodes.new
    L = nt.links.new
    sortie, bsdf = N("ShaderNodeOutputMaterial"), N("ShaderNodeBsdfPrincipled")
    att = N("ShaderNodeAttribute")
    att.attribute_type, att.attribute_name = "GEOMETRY", "Couleur"
    gamma = N("ShaderNodeGamma")
    gamma.inputs[1].default_value = 2.2
    L(att.outputs["Color"], gamma.inputs[0])
    uv, sep = N("ShaderNodeUVMap"), N("ShaderNodeSeparateXYZ")
    uv.uv_map = "UV1"
    L(uv.outputs[0], sep.inputs[0])

    def math_(op, a, b):
        n = N("ShaderNodeMath")
        n.operation = op
        for i, v in enumerate((a, b)):
            if isinstance(v, (int, float)):
                n.inputs[i].default_value = v
            else:
                L(v, n.inputs[i])
        return n.outputs[0]

    def mix(mode, fac, a, b):
        n = N("ShaderNodeMix")
        n.data_type, n.blend_type = "RGBA", mode
        for i, v in ((0, fac), (6, a), (7, b)):
            if isinstance(v, (int, float)):
                n.inputs[i].default_value = v
            elif isinstance(v, tuple):
                n.inputs[i].default_value = v
            else:
                L(v, n.inputs[i])
        return n.outputs[2]

    m2 = math_("GREATER_THAN", sep.outputs[0], 0.75)
    m1 = math_("MULTIPLY", math_("GREATER_THAN", sep.outputs[0], 0.35), math_("LESS_THAN", sep.outputs[0], 0.75))
    info = N("ShaderNodeObjectInfo")
    acc = N("ShaderNodeAttribute")
    acc.attribute_type, acc.attribute_name = "OBJECT", "accent"
    blanc = (1.0, 1.0, 1.0, 1.0)
    c = mix("MULTIPLY", 1.0, gamma.outputs[0], mix("MIX", m1, blanc, info.outputs["Color"]))
    c = mix("MULTIPLY", 1.0, c, mix("MIX", m2, blanc, acc.outputs["Color"]))
    L(c, bsdf.inputs["Base Color"])
    L(att.outputs["Alpha"], bsdf.inputs["Roughness"])
    metal = math_("SUBTRACT", 1.0, sep.outputs[1])
    lum = math_("GREATER_THAN", metal, 0.9)                  # métal = 1 : une face qui éclaire (verre des lanternes)
    L(math_("MULTIPLY", metal, math_("SUBTRACT", 1.0, lum)), bsdf.inputs["Metallic"])
    L(c, bsdf.inputs["Emission Color"])
    L(math_("MULTIPLY", lum, 1.7), bsdf.inputs["Emission Strength"])
    bruit, bosse = N("ShaderNodeTexNoise"), N("ShaderNodeBump")       # grain d'enduit, sur les surfaces mates seulement
    bruit.inputs["Scale"].default_value = 55.0
    bruit.inputs["Detail"].default_value = 4.0
    L(bruit.outputs[0], bosse.inputs["Height"])
    L(math_("MULTIPLY", math_("GREATER_THAN", att.outputs["Alpha"], 0.75), 0.10), bosse.inputs["Strength"])
    L(bosse.outputs[0], bsdf.inputs["Normal"])
    L(bsdf.outputs[0], sortie.inputs[0])
    return m


def simple(nom, h, rug=0.9):
    m = bpy.data.materials.new(nom)
    m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = lineaire(h) + (1.0,)
    b.inputs["Roughness"].default_value = rug
    return m


def construire():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    coll = bpy.data.collections.new("Kit")
    bpy.context.scene.collection.children.link(coll)
    mat = matiere()
    objets, infos = {}, {}
    import kit_familles as KF                                # immeuble moderne, barre de cité, entrepôt
    import kit_rue as KR                                     # la ville des 8 images : pierre à blocs, rue en pente
    import arc as AR
    import enseignes as EN                                   # TG7 : enseignes de métier
    import kit_moderne as KM                                 # DA2 : les immeubles modernes des Halles
    for fabrique in PIECES + KF.pieces(sys.modules[__name__]) + KR.pieces(sys.modules[__name__]) + EN.pieces(sys.modules[__name__]) + AR.pieces(sys.modules[__name__]) + KM.pieces(sys.modules[__name__]):
        t = time.time()
        p = fabrique()
        if SEULES and p.nom not in SEULES:                   # TG1 : FAC_SEULES="Lierre,Borne" : seulement ces pièces
            continue
        ob = p.objet(coll, mat)
        ob.location = (len(objets) * 4.0, -60.0, 0.0)
        ob.hide_render = True                                # la planche des pièces ne paraît pas dans les rendus
        objets[p.nom], infos[p.nom] = ob, p.infos()
        print(f"[kit] {p.nom} : {p.triangles} triangles ({time.time() - t:.1f} s)", flush=True)
    os.makedirs(SORTIE, exist_ok=True)
    if SEULES:
        return objets, infos
    with open(os.path.join(SORTIE, "kit.json"), "w", encoding="utf-8") as f:
        json.dump(dict(travee=W, etage=HE, rdc=HR, pieces=infos), f, ensure_ascii=False, indent=1)
    IM.ecrire(os.path.join(SORTIE, "temoins.json"), IM.temoins())
    return objets, infos


def exporter(objets):
    dossier = os.path.join(SORTIE, "fbx")
    os.makedirs(dossier, exist_ok=True)
    for nom, ob in objets.items():
        place = ob.location.copy()
        ob.location = (0, 0, 0)
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.export_scene.fbx(filepath=os.path.join(dossier, f"SM_FAC_{nom}.fbx"), use_selection=True, object_types={"MESH"},
                                 apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE", mesh_smooth_type="OFF",
                                 use_mesh_modifiers=True, add_leaf_bones=False, bake_anim=False, path_mode="AUTO",
                                 axis_forward="-Y", axis_up="Z", colors_type="LINEAR")
        ob.location = place
    grain(os.path.join(dossier, "T_FAC_Grain.png"))
    print(f"[kit] {len(objets)} FBX et T_FAC_Grain.png dans {dossier}", flush=True)


def poser(objets, immeubles):
    coll = bpy.data.collections.new("Immeubles")
    bpy.context.scene.collection.children.link(coll)
    n = 0
    for im in immeubles:
        base = Matrix.Translation((im["x"], im["y"], 0.0)) @ Matrix.Rotation(math.radians(im["lacet"]), 4, "Z")
        for p in im["pieces"]:
            ob = bpy.data.objects.new(f"{im['nom']}_{p['piece']}_{n}", objets[p["piece"]].data)
            for mod in objets[p["piece"]].modifiers:
                m2 = ob.modifiers.new(mod.name, mod.type)
                m2.keep_sharp, m2.weight = mod.keep_sharp, mod.weight
            ob.matrix_world = base @ Matrix.Translation((p["x"], p["y"], p["z"])) @ Matrix.Rotation(
                math.radians(p["lacet"]), 4, "Z") @ Matrix.Rotation(math.radians(p.get("pente", 0.0)), 4, "Y") @ Matrix.Diagonal(
                (p["ex"], p["ey"], p["ez"], 1.0))
            ob.color = lineaire(p["mur"]) + (1.0,)
            ob["accent"] = lineaire(p["accent"])
            coll.objects.link(ob)
            n += 1
    return n


def decor():
    """Trottoir, chaussée, soleil de 14 h et ciel bleu pour le rendu."""
    def dalle(nom, x0, y0, z0, x1, y1, z1, mat):
        me = bpy.data.meshes.new(nom)
        v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
        me.from_pydata(v, [], [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)])
        me.materials.append(mat)
        ob = bpy.data.objects.new(nom, me)
        bpy.context.scene.collection.objects.link(ob)
    dalle("Chaussee", -150, -150, -0.6, 150, 150, -0.15, simple("Bitume", "#5A5A66", 0.85))
    dalle("Trottoir", -150, -4.5, -0.5, 150, 60, 0.0, simple("Trottoir", "#CFC8BA", 0.9))
    dalle("Bordure", -150, -4.75, -0.5, 150, -4.5, 0.0, simple("Bordure", "#A9A39A", 0.8))
    sol = bpy.data.lights.new("Soleil", "SUN")
    sol.energy, sol.angle, sol.color = 5.0, math.radians(1.5), (1.0, 0.96, 0.88)
    ob = bpy.data.objects.new("Soleil", sol)
    ob.rotation_euler = (math.radians(52), 0.0, math.radians(-38))
    bpy.context.scene.collection.objects.link(ob)
    monde = bpy.data.worlds.new("Ciel")
    monde.use_nodes = True
    nt = monde.node_tree
    fond = nt.nodes.get("Background")
    grad, rampe, coord = nt.nodes.new("ShaderNodeSeparateXYZ"), nt.nodes.new("ShaderNodeValToRGB"), nt.nodes.new(
        "ShaderNodeTexCoord")
    nt.links.new(coord.outputs["Generated"], grad.inputs[0])
    nt.links.new(grad.outputs[2], rampe.inputs[0])
    rampe.color_ramp.elements[0].position, rampe.color_ramp.elements[0].color = 0.0, lineaire("#BFE3F5") + (1.0,)
    rampe.color_ramp.elements[1].position, rampe.color_ramp.elements[1].color = 0.6, lineaire("#2F7FD0") + (1.0,)
    nt.links.new(rampe.outputs[0], fond.inputs[0])
    fond.inputs[1].default_value = 1.3
    bpy.context.scene.world = monde


def decor_rue(sc):
    """Lumière de la rue en pente : soleil doré de fin d'après-midi (direction de rue.scene), ciel du bleu au rose, et une
    lampe par lanterne."""
    sol = bpy.data.lights.new("Soleil", "SUN")
    sol.energy, sol.angle, sol.color = 4.6, math.radians(2.0), (1.0, 0.70, 0.42)
    ob = bpy.data.objects.new("Soleil", sol)
    ob.rotation_euler = Vector(sc["soleil"]).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.collection.objects.link(ob)
    for k, (x, y, z) in enumerate(sc["lampes"]):
        la = bpy.data.lights.new(f"Lanterne_{k}", "POINT")
        la.energy, la.color, la.shadow_soft_size = 60.0, (1.0, 0.72, 0.38), 0.12
        o = bpy.data.objects.new(f"Lanterne_{k}", la)
        o.location = (x, y, z - 0.35)
        bpy.context.scene.collection.objects.link(o)
    monde = bpy.data.worlds.new("Ciel")
    monde.use_nodes = True
    nt = monde.node_tree
    fond = nt.nodes.get("Background")
    grad, rampe, coord = nt.nodes.new("ShaderNodeSeparateXYZ"), nt.nodes.new("ShaderNodeValToRGB"), nt.nodes.new(
        "ShaderNodeTexCoord")
    nt.links.new(coord.outputs["Generated"], grad.inputs[0])
    nt.links.new(grad.outputs[2], rampe.inputs[0])
    rampe.color_ramp.elements[0].position, rampe.color_ramp.elements[0].color = 0.0, lineaire("#F6C7B4") + (1.0,)
    rampe.color_ramp.elements[1].position, rampe.color_ramp.elements[1].color = 0.45, lineaire("#3E78D8") + (1.0,)
    e = rampe.color_ramp.elements.new(0.12)
    e.color = lineaire("#C9B6E6") + (1.0,)
    nt.links.new(rampe.outputs[0], fond.inputs[0])
    fond.inputs[1].default_value = 1.1
    bpy.context.scene.world = monde


def rendre(nom, depuis, vers, focale=24.0, taille=(1920, 1080), echantillons=96):
    sc = bpy.context.scene
    cam = bpy.data.cameras.new(nom)
    cam.lens, cam.clip_end = focale, 1000.0
    ob = bpy.data.objects.new(nom, cam)
    ob.location = depuis
    ob.rotation_euler = (Vector(vers) - Vector(depuis)).to_track_quat("-Z", "Y").to_euler()
    sc.collection.objects.link(ob)
    sc.camera = ob
    sc.render.engine = "CYCLES"
    try:
        prefs = bpy.context.preferences.addons["cycles"].preferences
        prefs.compute_device_type = "OPTIX"
        prefs.get_devices()
        for d in prefs.devices:
            d.use = True
        sc.cycles.device = "GPU"
    except Exception as e:                                   # pas de carte graphique : le rendu se fait au processeur
        print("[kit] rendu au processeur :", e)
    sc.cycles.samples, sc.cycles.use_denoising = echantillons, True
    sc.render.resolution_x, sc.render.resolution_y = taille
    sc.render.resolution_percentage = 100
    for vue in ("Khronos PBR Neutral", "Standard"):
        try:
            sc.view_settings.view_transform = vue
            break
        except TypeError:
            continue
    sc.render.image_settings.file_format = "PNG"
    sc.render.filepath = os.path.join(SORTIE, f"rendu_{nom}.png")
    bpy.ops.render.render(write_still=True)
    print(f"[kit] rendu {sc.render.filepath}", flush=True)


def rue_des_accords():
    """Une rue de 8 immeubles mitoyens de tailles variées : l'accord de chacun vient de son rang (immeuble.palette_de), comme S9
    le fera sur la carte ; deux voisins n'ont jamais le même."""
    tailles = [(12.0, 4), (9.0, 3), (15.0, 5), (9.0, 4), (12.0, 3), (15.0, 5), (9.0, 4), (12.0, 3)]
    immeubles, x = [], 0.0
    for k, (L, etages) in enumerate(tailles):
        mitoyens = tuple(n for n, ok in (("gauche", k > 0), ("droite", k < len(tailles) - 1)) if ok)
        immeubles.append(dict(nom=f"ACCORD_{k}", x=x, y=0.0, lacet=0.0, longueur=L, profondeur=12.0, etages=etages,
                              pieces=IM.assembler(L, 12.0, etages, IM.palette_de(k), graine=k + 1, mitoyens=mitoyens, acces=None,
                                                  enseigne=("Enseigne_A", None, "Enseigne_B", None)[k % 4])))
        x += L
    return immeubles, x


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    objets, infos = construire()
    if "fbx" in args and ("familles" in args or "accords" in args or "lieux" in args or "rue" in args or "pierre" in args):
        exporter(objets)
    if "repetition" in args:                                # répétition de la rue en pente de S9 (pierre.repetition)
        import pierre as PI
        sc = PI.repetition()
        n = poser(objets, sc["immeubles"])
        print(f"[kit] repetition : {n} pièces posées", flush=True)
        decor_rue(sc)
        for nom, depuis, vers in sc["vues"]:
            rendre("repetition_" + nom, depuis, vers, focale=20.0, echantillons=64)
        return
    if "pierre" in args:                                    # la rangée de maisons de pierre sur terrain plat (pierre.py)
        import pierre as PI
        immeubles = PI.temoins()
        n = poser(objets, immeubles)
        tri = sum(infos[p["piece"]]["triangles"] for im in immeubles for p in im["pieces"])
        print(f"[kit] pierre : {n} pièces posées, {tri} triangles", flush=True)
        decor()
        rendre("pierre_rangee", (18.0, -30.0, 1.75), (36.0, 0.0, 7.0), focale=22.0, echantillons=64)
        rendre("pierre_isolee", (88.0, -17.0, 1.75), (79.0, 3.0, 6.0), focale=24.0, echantillons=64)
        return
    if "rue" in args:                                       # la rue témoin en pente (rue.py), image cible_3 du créateur
        import rue as RU
        sc = RU.scene()
        n = poser(objets, sc["immeubles"])
        tri = sum(infos[p["piece"]]["triangles"] for im in sc["immeubles"] for p in im["pieces"])
        print(f"[kit] rue : {n} pièces posées, {tri} triangles", flush=True)
        decor_rue(sc)
        for nom, depuis, vers, *_ in sc["vues"]:
            rendre("rue_" + nom, depuis, vers, focale=20.0, echantillons=64)
        if "blend" in args:
            bpy.ops.wm.save_as_mainfile(filepath=os.path.join(SORTIE, "rue.blend"))
        return
    if "lieux" in args:                                     # un témoin par famille de lieux (lieux.temoins), ordre de S9
        import lieux as LX
        immeubles = LX.temoins()
        poser(objets, immeubles)
        decor()
        for k, im in enumerate(immeubles):
            L = im["longueur"]
            h = max(p["z"] for p in im["pieces"])
            d = max(L * 0.85, h * 1.25) + 7.0
            rendre(f"lieu_{k + 1}_{im['nom'].lower()}", (im["x"] - 0.3 * L, -d, 1.8 + h * 0.1), (im["x"] + L * 0.5, 0.0, h * 0.45),
                   focale=24.0, echantillons=48)
        return
    if "familles" in args:
        immeubles = IM.familles_temoins()
        poser(objets, immeubles)
        decor()
        for im in immeubles:
            L = im["longueur"]
            h = max(p["z"] for p in im["pieces"])
            d = max(L * 0.85, h * 1.25) + 6.0
            rendre("famille_" + im["nom"].lower(), (im["x"] - 0.25 * L, -d, 1.8 + h * 0.12), (im["x"] + L * 0.5, 0.0, h * 0.5),
                   focale=24.0)
        return
    if "accords" in args:
        immeubles, longueur = rue_des_accords()
        poser(objets, immeubles)
        decor()
        rendre("accords", (longueur / 2, -74.0, 7.0), (longueur / 2, 0.0, 8.5), focale=24.0, taille=(2400, 900))
        return
    print(f"[kit] {len(objets)} pièces, {sum(i['triangles'] for i in infos.values())} triangles en tout", flush=True)
    if "fbx" in args:
        exporter(objets)
    if "rendu" in args or "blend" in args:
        immeubles = IM.temoins("B" if "B" in args else "A")
        n = poser(objets, immeubles)
        tri = sum(infos[p["piece"]]["triangles"] for im in immeubles for p in im["pieces"])
        print(f"[kit] {n} pièces posées, {tri} triangles", flush=True)
        decor()
    if "rendu" in args:
        rendre("rue", (-9.0, -24.0, 1.75), (9.5, 0.0, 9.5), focale=22.0)
        rendre("commerce", (2.0, -9.5, 1.7), (6.5, 0.0, 2.6), focale=26.0)
        rendre("toit", (-7.0, -13.0, 30.0), (9.0, 5.0, 19.5), focale=28.0)
    if "blend" in args:
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(SORTIE, "kit.blend"))


if __name__ == "__main__":
    main()
