"""DA5 : ce que les packs n'ont pas, modelé pour la grande boutique témoin (référence : image A, four à bois en dôme).

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/fournil_decor.py -- [--apercu dossier]

Pièces posées à leur place (repère du plan) : VN_Fournil_Four (four, feu, bûches, conduit, pelle), VN_Fournil_Decor (coffre,
ardoises, lettrage, horloge), VN_Fournil_Suspensions (les lampes). Objets à l'origine, posés par objets_fournil.py : F_<nom>.fbx (pains, viennoiseries, corbeille,
sacs, plateau). Matières : noms VN_F_*, peintes par matieres_fournil.py."""
import math
import os
import random
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(1, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import bmesh  # noqa: E402
import bpy  # noqa: E402
import commun as C  # noqa: E402
import fournil as F  # noqa: E402
from mathutils import Matrix, Vector, noise  # noqa: E402

import plan as P  # noqa: E402

SORTIE = os.path.join(P.RACINE, "Saved", "Claude", "DA5", "fbx")
SOL = F.Z + 0.02
ALEA = random.Random(30)

# les couleurs d'aperçu sont celles des matières d'Unreal (lues dans leur table)
_TABLE = open(os.path.join(P.RACINE, "Tools", "ville_neuve", "matieres_fournil.py"), encoding="utf-8").read()
COULEURS = {m.group(1): m.group(2) for m in re.finditer(r'"(\w+)": \(\d, "(#[0-9A-Fa-f]{6})"', _TABLE)}


def matiere_apercu(nom):
    m = bpy.data.materials.get(nom)
    if m:
        return m
    court = nom[len("VN_F_"):]
    couleur = COULEURS[court]           # une matière absente de la table est une faute : autant s'arrêter ici
    m = bpy.data.materials.new(nom)
    m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = (*C.lineaire(couleur), 1.0)
    b.inputs["Roughness"].default_value = 0.65
    m.use_backface_culling = True      # comme dans le jeu : une face à l'envers se voit à l'aperçu
    if court in ("Laiton", "Coffre"):
        b.inputs["Metallic"].default_value = 0.7
        b.inputs["Roughness"].default_value = 0.35
    if court in ("Flamme", "FlammeCoeur", "Braise", "Ampoule"):
        b.inputs["Emission Color"].default_value = (*C.lineaire(couleur), 1.0)
        b.inputs["Emission Strength"].default_value = 2.5
    return m


class Forme:
    """Un maillage assemblé de morceaux, chacun avec sa matière, lisse ou à facettes."""

    def __init__(self):
        self.s, self.f, self.m, self.l, self.noms = [], [], [], [], []

    def ajouter(self, sommets, faces, mat, lisse=False, repere=None):
        nom = "VN_F_" + mat
        if nom not in self.noms:
            self.noms.append(nom)
        i = len(self.s)
        if repere is not None:
            sommets = [repere @ Vector(v) for v in sommets]
            if repere.to_3x3().determinant() < 0:      # un repère en miroir retourne les faces
                faces = [list(reversed(f)) for f in faces]
        self.s.extend(Vector(v) for v in sommets)
        for f in faces:
            self.f.append([i + k for k in f])
            self.m.append(self.noms.index(nom))
            self.l.append(lisse)

    def bm(self, bm, mat, lisse=False, repere=None):
        bm.verts.ensure_lookup_table()
        bm.verts.index_update()
        self.ajouter([v.co.copy() for v in bm.verts], [[v.index for v in f.verts] for f in bm.faces], mat, lisse, repere)
        bm.free()

    def objet(self, nom):
        me = bpy.data.meshes.new(nom)
        me.from_pydata([tuple(v) for v in self.s], [], self.f)
        for n in self.noms:
            me.materials.append(matiere_apercu(n))
        uv = me.uv_layers.new(name="UVMap")
        for poly, mat, lisse in zip(me.polygons, self.m, self.l):
            poly.material_index = mat
            poly.use_smooth = lisse
            n = poly.normal
            axe = max(range(3), key=lambda k: abs(n[k]))
            a, b = [k for k in range(3) if k != axe]
            for li in poly.loop_indices:
                co = me.vertices[me.loops[li].vertex_index].co
                uv.data[li].uv = (co[a], co[b])
        me.set_sharp_from_angle(angle=math.radians(38))
        ob = bpy.data.objects.new(nom, me)
        bpy.context.scene.collection.objects.link(ob)
        return ob


# ------------------------------------------------------------------ les briques de base

def boite(forme, centre, taille, mat, biseau=0.0, rot=None, repere=None, segments=1):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=taille, verts=bm.verts)
    if biseau > 0:
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=min(biseau, min(taille) * 0.45), segments=segments, profile=0.5,
                        affect="EDGES")
    M = Matrix.Translation(centre) @ (rot or Matrix.Identity(4))
    bmesh.ops.transform(bm, matrix=M, verts=bm.verts)
    forme.bm(bm, mat, segments > 1, repere)


def cylindre(forme, a, b, r, mat, r2=None, n=16, repere=None, lisse=True):
    a, b = Vector(a), Vector(b)
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=n, radius1=r, radius2=r if r2 is None else r2, depth=(b - a).length)
    M = Matrix.Translation((a + b) / 2) @ (b - a).to_track_quat("Z", "Y").to_matrix().to_4x4()
    bmesh.ops.transform(bm, matrix=M, verts=bm.verts)
    forme.bm(bm, mat, lisse, repere)


def boule(forme, centre, rayons, mat, sub=2, repere=None, bruit=0.0, lisse=True):
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1.0)
    for v in bm.verts:
        k = 1.0 + (noise.noise(v.co * 2.3 + Vector(centre) * 7) * bruit if bruit else 0.0)
        v.co = Vector(centre) + Vector((v.co.x * rayons[0] * k, v.co.y * rayons[1] * k, v.co.z * rayons[2] * k))
    forme.bm(bm, mat, lisse, repere)


def tube(forme, chemin, rayons, mat, n=8, ferme=False, repere=None, aplat=1.0, lisse=True):
    """Un boyau le long de chemin (points), de rayon variable ; ferme : un anneau."""
    pts = [Vector(p) for p in chemin]
    s, faces, anneaux = [], [], len(pts)
    normale = None
    for i, p in enumerate(pts):
        t = (pts[(i + 1) % anneaux] - pts[i - 1]) if ferme else (pts[min(i + 1, anneaux - 1)] - pts[max(i - 1, 0)])
        t.normalize()
        if normale is None:
            normale = t.orthogonal().normalized()
        normale = (normale - t * normale.dot(t)).normalized()
        autre = t.cross(normale)
        for k in range(n):
            a = 2 * math.pi * k / n
            d = normale * math.cos(a) + autre * math.sin(a)
            d.z *= aplat
            s.append(p + d * rayons[i])
    for i in range(anneaux if ferme else anneaux - 1):
        j = (i + 1) % anneaux
        for k in range(n):
            faces.append([i * n + k, i * n + (k + 1) % n, j * n + (k + 1) % n, j * n + k])
    if not ferme:
        faces.append([k for k in range(n - 1, -1, -1)])
        faces.append([(anneaux - 1) * n + k for k in range(n)])
    forme.ajouter(s, faces, mat, lisse, repere)


def tore(forme, centre, grand, petit, mat, n=28, m=8, axe="Z", repere=None):
    c = Vector(centre)
    if axe == "Z":
        chemin = [c + Vector((grand * math.cos(2 * math.pi * k / n), grand * math.sin(2 * math.pi * k / n), 0)) for k in range(n)]
    else:                                  # debout, face à -y
        chemin = [c + Vector((grand * math.cos(2 * math.pi * k / n), 0, grand * math.sin(2 * math.pi * k / n))) for k in range(n)]
    tube(forme, chemin, [petit] * n, mat, m, True, repere)


def tour(forme, profil, mat, n=32, repere=None, ondule=None, aplati=1.0, lisse=True, bouche=True):
    """Une pièce tournée autour de z : profil [(rayon, z)] de bas en haut ; ondule(angle, z) -> facteur de rayon."""
    s, faces = [], []
    for r, z in profil:
        for k in range(n):
            a = 2 * math.pi * k / n
            f = ondule(a, z) if ondule else 1.0
            s.append(Vector((r * f * math.cos(a), r * f * aplati * math.sin(a), z)))
    for i in range(len(profil) - 1):
        for k in range(n):
            faces.append([i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k])
    if bouche:
        faces.append([k for k in range(n - 1, -1, -1)])
        faces.append([(len(profil) - 1) * n + k for k in range(n)])
    forme.ajouter(s, faces, mat, lisse, repere)


def texte(forme, contenu, taille, origine, droite, haut, mat, repere, gras=0.0):
    """Des lettres à plat sur un mur : origine au milieu, droite = sens de lecture, haut = le haut (repère de la boutique)."""
    courbe = bpy.data.curves.new("texte", "FONT")
    courbe.body = contenu
    courbe.size = taille
    courbe.align_x = "CENTER"
    courbe.align_y = "CENTER"
    courbe.offset = gras
    courbe.space_line = 1.15
    ob = bpy.data.objects.new("texte", courbe)
    bpy.context.scene.collection.objects.link(ob)
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    o, r, h = Vector(origine), Vector(droite), Vector(haut)
    s = [o + r * v.co.x + h * v.co.y for v in me.vertices]
    faces = [list(p.vertices) for p in me.polygons]
    normale = r.cross(h)
    if repere is not None and repere.to_3x3().determinant() < 0:      # la boutique est un repère en miroir
        normale = -normale
    faces = [f if (s[f[1]] - s[f[0]]).cross(s[f[2]] - s[f[0]]).dot(normale) >= 0 else list(reversed(f)) for f in faces]
    forme.ajouter(s, faces, mat, False, repere)
    bpy.data.objects.remove(ob)
    bpy.data.meshes.remove(me)
    bpy.data.curves.remove(courbe)


def repere_boutique():
    """(x, d, z) de la boutique -> Blender (le plan avec y retourné)."""
    ux, uy = F.U
    dx, dy = F.D
    cx, cy = F.COIN
    return Matrix(((ux, dx, 0, cx), (-uy, -dy, 0, -cy), (0, 0, 1, 0), (0, 0, 0, 1)))


# ------------------------------------------------------------------ le four

FOUR = F.FOUR              # le milieu du dôme (x, d) ; la bouche regarde la porte du pan coupé
R, HD, ZD = 1.22, 1.12, 1.08       # rayon du dôme, sa hauteur, son départ au-dessus du sol
BOUCHE, NAISSANCE = 0.42, 0.24     # demi-largeur de la bouche, hauteur des piédroits


def dans_bouche(x, y, z, marge):
    """(x, y) depuis le milieu du dôme, z au-dessus de la sole."""
    w = BOUCHE + marge
    return y < 0 and abs(x) < w and z < NAISSANCE + math.sqrt(max(w * w - x * x, 0.0))


def aligne(point, z=SOL, echelle=1.0):
    """Le repère d'un objet de la salle posé en (x, d) : son -y regarde la porte, son +x va vers la gauche."""
    return (repere_boutique() @ Matrix.Translation((point[0], point[1], z))
            @ Matrix.Rotation(math.radians(F.ANGLE_SALLE), 4, "Z") @ Matrix.Diagonal((echelle, echelle, 1.0, 1.0)))


def face(point, sortie, z=0.0):
    """Le repère d'un objet accroché à un mur en (x, d) : son -y sort du mur selon `sortie` (x, d)."""
    return (repere_boutique() @ Matrix.Translation((point[0], point[1], z))
            @ Matrix.Rotation(math.atan2(sortie[0], -sortie[1]), 4, "Z"))


def four(forme):
    M = aligne(FOUR, SOL, F.FOUR_ECHELLE)
    devant = -1.30

    # le socle de pierre : deux joues, un fond, et entre elles la niche à bois
    for x0, x1 in ((-1.34, -0.74), (0.74, 1.34)):
        for k, (z0, z1) in enumerate(((0.0, 0.33), (0.335, 0.66), (0.665, 0.94))):
            coupe = (x0 + x1) / 2 + (0.08 if k % 2 else -0.08) * (1 if x0 < 0 else -1)
            for a, b in ((x0, coupe - 0.004), (coupe + 0.004, x1)):
                boite(forme, ((a + b) / 2, (devant + 1.40) / 2, (z0 + z1) / 2), (b - a, 1.40 - devant, z1 - z0),
                      "PierreFour", 0.018, repere=M)
    boite(forme, (0, 0.55, 0.47), (1.5, 1.7, 0.94), "Mortier", repere=M)
    boite(forme, (0, -0.75, 0.04), (1.48, 1.10, 0.08), "PierreFour", 0.012, repere=M)
    for k in range(9):                       # l'arc de briques de la niche
        a = math.radians(10 + k * 20)
        c = (0.72 * math.cos(a), devant + 0.09, 0.55 + 0.29 * math.sin(a))
        boite(forme, c, (0.20, 0.18, 0.095), ("BriqueA", "BriqueB", "BriqueC")[k % 3], 0.014,
              rot=Matrix.Rotation(math.atan2(0.29 * math.cos(a), 0.72 * math.sin(a)), 4, "Y"), repere=M)
    s, faces = [], []
    for k in range(25):
        x = 0.74 - 1.48 * k / 24
        s += [Vector((x, devant + 0.11, 0.55 + 0.29 * math.sqrt(max(0.0, 1 - (x / 0.72) ** 2)))), Vector((x, devant + 0.11, 0.88))]
    for k in range(24):
        faces.append([2 * k, 2 * k + 2, 2 * k + 3, 2 * k + 1])
    if (s[faces[0][1]] - s[faces[0][0]]).cross(s[faces[0][2]] - s[faces[0][0]]).y > 0:
        faces = [list(reversed(f)) for f in faces]
    forme.ajouter(s, faces, "Mortier", False, M)
    for x in (-0.78, 0.78):                  # les piédroits de brique
        for k in range(4):
            boite(forme, (x * 0.945, devant + 0.09, 0.09 + 0.136 * k), (0.10, 0.18, 0.128),
                  ("BriqueB", "BriqueA", "BriqueC", "BriqueA")[k], 0.014, repere=M)
    boite(forme, (0, devant + 0.09, 0.91), (1.48, 0.18, 0.08), "PierreFour", 0.012, repere=M)
    # le bois rangé : des bûches debout sur leur longueur, l'écorce et la tranche claire
    for rang, (z, n, decal) in enumerate(((0.165, 8, 0.0), (0.315, 7, 0.085), (0.46, 6, 0.17))):
        for k in range(n):
            x = -0.62 + decal + k * 0.176 + ALEA.uniform(-0.008, 0.008)
            r = ALEA.uniform(0.070, 0.084)
            y0 = devant + 0.12 + ALEA.uniform(0.0, 0.07)
            cylindre(forme, (x, y0, z), (x, y0 + 0.62, z), r, "Buche", n=10, repere=M, lisse=False)
            cylindre(forme, (x, y0 - 0.006, z), (x, y0, z), r * 0.86, "Coupe", n=10, repere=M, lisse=False)
    # la tablette de pierre
    boite(forme, (0, 0.02, 1.01), (2.86, 2.86, 0.13), "PierreFour", 0.035, repere=M, segments=2)

    # le dôme : une âme de mortier, puis les briques une à une
    D = aligne(FOUR, SOL + ZD, F.FOUR_ECHELLE)
    n_a, n_b = 48, 14
    s, faces = [], []
    for j in range(n_b + 1):
        phi = math.radians(89) * j / n_b
        for i in range(n_a):
            th = 2 * math.pi * i / n_a
            s.append(Vector(((R - 0.07) * math.cos(phi) * math.cos(th), (R - 0.07) * math.cos(phi) * math.sin(th),
                             (HD - 0.07) * math.sin(phi))))
    for j in range(n_b):
        for i in range(n_a):
            f = [j * n_a + i, j * n_a + (i + 1) % n_a, (j + 1) * n_a + (i + 1) % n_a, (j + 1) * n_a + i]
            m = sum((s[k] for k in f), Vector()) / 4
            if not dans_bouche(m.x, m.y, m.z, 0.15):
                faces.append(f)
    forme.ajouter(s, faces, "Mortier", True, D)
    rangs = 13
    for j in range(rangs):
        phi = math.radians(84) * (j + 0.5) / rangs
        rayon = R * math.cos(phi)
        n = max(5, round(2 * math.pi * rayon / 0.23))
        for i in range(n):
            th = 2 * math.pi * (i + 0.5 * (j % 2)) / n
            p = Vector((rayon * math.cos(th), rayon * math.sin(th), HD * math.sin(phi)))
            if dans_bouche(p.x, p.y, p.z, 0.25):
                continue
            normale = Vector((p.x / R ** 2, p.y / R ** 2, p.z / HD ** 2)).normalized()
            autour = Vector((-math.sin(th), math.cos(th), 0.0))
            haut = normale.cross(autour)
            rot = Matrix((autour, normale, haut)).transposed()
            boite(forme, (0, 0, 0), (2 * math.pi * rayon / n - 0.018, 0.10 + ALEA.uniform(-0.012, 0.012), 0.108),
                  ALEA.choice(("BriqueA", "BriqueA", "BriqueB", "BriqueC")), 0.016,
                  repere=D @ Matrix.Translation(p - normale * 0.035) @ rot.to_4x4())
    boule(forme, (0, 0, HD - 0.03), (0.22, 0.22, 0.09), "PierreFour", 2, D)

    # la bouche : une avancée voûtée de claveaux de pierre
    y0, y1 = -R - 0.10, -R + 0.36
    w, e = BOUCHE, 0.19

    def claveau(q, mat, recul=0.0):
        """q : quatre points (x, z) du devant ; extrudé de y0 (+ recul) à y1."""
        s = [Vector((x, y0 + recul, z)) for x, z in q] + [Vector((x, y1, z)) for x, z in q]
        faces = [[0, 1, 2, 3], [7, 6, 5, 4], [0, 4, 5, 1], [1, 5, 6, 2], [2, 6, 7, 3], [3, 7, 4, 0]]
        bm = bmesh.new()
        vs = [bm.verts.new(v) for v in s]
        for f in faces:
            bm.faces.new([vs[k] for k in f])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=0.012, segments=1, profile=0.5, affect="EDGES")
        forme.bm(bm, mat, False, D)

    for k in range(11):
        a0, a1 = math.pi * k / 11 + 0.008, math.pi * (k + 1) / 11 - 0.008
        claveau([(w * math.cos(a0), NAISSANCE + w * math.sin(a0)), ((w + e) * math.cos(a0), NAISSANCE + (w + e) * math.sin(a0)),
                 ((w + e) * math.cos(a1), NAISSANCE + (w + e) * math.sin(a1)), (w * math.cos(a1), NAISSANCE + w * math.sin(a1))],
                "PierreFour" if k != 5 else "Laiton")
    for c in (-1, 1):
        for za, zb in ((-0.02, 0.115), (0.123, NAISSANCE - 0.004)):
            claveau([(c * w, za), (c * (w + e), za), (c * (w + e), zb), (c * w, zb)], "PierreFour")
    g, ep = w + e + 0.006, 0.125            # un rouleau de briques autour des pierres : il ferme le raccord avec le dôme
    for k in range(17):
        a0, a1 = math.pi * k / 17 + 0.007, math.pi * (k + 1) / 17 - 0.007
        claveau([(g * math.cos(a0), NAISSANCE + g * math.sin(a0)), ((g + ep) * math.cos(a0), NAISSANCE + (g + ep) * math.sin(a0)),
                 ((g + ep) * math.cos(a1), NAISSANCE + (g + ep) * math.sin(a1)), (g * math.cos(a1), NAISSANCE + g * math.sin(a1))],
                ("BriqueB", "BriqueA", "BriqueC")[k % 3], 0.07)
    for c in (-1, 1):
        for za, zb in ((-0.02, 0.115), (0.123, NAISSANCE - 0.004)):
            claveau([(c * g, za), (c * (g + ep), za), (c * (g + ep), zb), (c * g, zb)], "BriqueA", 0.07)
    # l'intérieur noirci : les parois vues de devant, et le fond
    profil = [(w + 0.004, -0.02)] + [(w * math.cos(math.pi * k / 20), NAISSANCE + w * math.sin(math.pi * k / 20))
                                     for k in range(21)] + [(-w - 0.004, -0.02)]
    s = [Vector((x, y0 + 0.05, z)) for x, z in profil] + [Vector((x * 0.92, -0.35, z * 0.95)) for x, z in profil]
    n = len(profil)
    faces = [[k, k + 1, n + k + 1, n + k] for k in range(n - 1)]
    interieur = Vector((0, -0.8, 0.2))
    faces = [f if (s[f[1]] - s[f[0]]).cross(s[f[2]] - s[f[0]]).dot(interieur - s[f[0]]) > 0 else list(reversed(f)) for f in faces]
    forme.ajouter(s, faces, "Suie", True, D)
    fond = [n + k for k in range(n)]
    if (s[fond[1]] - s[fond[0]]).cross(s[fond[5]] - s[fond[0]]).y > 0:
        fond.reverse()
    forme.ajouter(s, [fond], "Suie", False, D)
    boite(forme, (0, -0.80, -0.012), (0.88, 0.95, 0.012), "Suie", repere=D)

    # le feu : des braises, trois bûches croisées, des flammes
    for _ in range(46):
        x, y = ALEA.uniform(-0.30, 0.30), ALEA.uniform(-1.02, -0.62)
        boule(forme, (x, y, 0.02), (ALEA.uniform(0.02, 0.05), ALEA.uniform(0.02, 0.05), ALEA.uniform(0.012, 0.028)),
              "Braise" if ALEA.random() < 0.7 else "Suie", 1, D, 0.3, False)
    for a, b in (((-0.28, -1.0, 0.05), (0.2, -0.72, 0.09)), ((0.3, -0.98, 0.05), (-0.16, -0.70, 0.11)),
                 ((-0.18, -0.66, 0.05), (0.22, -0.62, 0.06))):
        cylindre(forme, a, b, 0.045, "Buche", n=9, repere=D, lisse=False)
    for k in range(17):
        x = ALEA.uniform(-0.24, 0.24)
        y = ALEA.uniform(-0.92, -0.70)
        h = ALEA.uniform(0.16, 0.40) * (1.0 - abs(x) * 1.6)
        r = ALEA.uniform(0.028, 0.055)
        for mat, gros, haut, av in (("Flamme", 1.0, 1.0, 0.0), ("FlammeCoeur", 0.55, 0.6, -0.03)):
            pts, rr = [], []
            for i in range(9):
                t = i / 8
                pts.append((x + math.sin(t * 4.2 + k) * 0.03 * t, y + av, 0.05 + h * haut * t))
                rr.append(max(r * gros * math.sin(math.pi * min(t * 0.8 + 0.16, 1.0)) * (1 - t ** 3), 0.002))
            tube(forme, pts, rr, mat, 7, False, D, lisse=True)

    # le conduit noir jusqu'au plafond, ses colliers
    cylindre(forme, (0, 0, HD - 0.02), (0, 0, F.H - ZD - 0.02), 0.15, "Anthracite", n=20, repere=D)
    for z in (HD + 0.10, HD + 0.75, F.H - ZD - 0.10):
        cylindre(forme, (0, 0, z - 0.025), (0, 0, z + 0.025), 0.185, "Anthracite", n=20, repere=D)

    # la pelle à pain, appuyée contre la joue de droite
    a, b = Vector((-1.47, -1.05, 0.02)), Vector((-1.40, -0.55, 1.72))
    cylindre(forme, a, b, 0.017, "Chene", n=8, repere=M)
    axe = (b - a).normalized()
    rot = axe.to_track_quat("Z", "Y").to_matrix().to_4x4()
    boite(forme, b + axe * 0.17, (0.025, 0.28, 0.36), "Chene", 0.008, rot=rot, repere=M)


# ------------------------------------------------------------------ le coffre, les ardoises, le lettrage, l'horloge

def decor(forme):
    B = repere_boutique()
    # le coffre-fort de la réserve, sa porte vers la salle : on le voit par la porte du fond
    M = aligne(F.salle(-2.2, 11.6))
    boite(forme, (0, 0, 0.71), (1.0, 0.8, 1.22), "Coffre", 0.05, repere=M, segments=3)
    for x in (-0.38, 0.38):
        for y in (-0.28, 0.28):
            cylindre(forme, (x, y, 0.0), (x, y, 0.11), 0.07, "Anthracite", repere=M)
    boite(forme, (0, -0.405, 0.71), (0.84, 0.04, 1.06), "Anthracite", 0.012, repere=M)
    boite(forme, (0, -0.425, 0.71), (0.76, 0.05, 0.98), "Coffre", 0.022, repere=M, segments=2)
    for z in (0.35, 1.07):
        cylindre(forme, (-0.40, -0.45, z - 0.09), (-0.40, -0.45, z + 0.09), 0.032, "Laiton", repere=M)
    centre = Vector((0.12, -0.50, 0.70))
    cylindre(forme, centre + Vector((0, 0.05, 0)), centre, 0.035, "Laiton", repere=M)
    tore(forme, centre, 0.15, 0.018, "Laiton", axe="Y", repere=M)
    for k in range(3):
        a = math.pi * k / 3 + 0.3
        d = Vector((math.cos(a), 0, math.sin(a))) * 0.15
        cylindre(forme, centre - d, centre + d, 0.012, "Laiton", n=8, repere=M)
    cylindre(forme, (0.02, -0.45, 1.02), (0.02, -0.49, 1.02), 0.085, "Laiton", n=24, repere=M)
    cylindre(forme, (0.02, -0.49, 1.02), (0.02, -0.497, 1.02), 0.066, "Cadran", n=24, repere=M)
    boite(forme, (0.02, -0.499, 1.045), (0.008, 0.004, 0.05), "Anthracite", repere=M)

    # les ardoises : « NOS PAINS » sur le mur de gauche ; « VIENNOISERIES » sur le mur de droite, derrière le vendeur
    def ardoise(o, droite, sortie, larg, haut_, titre, lignes):
        o, r, n, h = Vector(o), Vector(droite), Vector(sortie), Vector((0, 0, 1))

        rot = Matrix((r, n, h)).transposed().to_4x4()

        def plaque(du, dv, lu, lv, ep, recul, mat, biseau=0.006):
            c = o + r * du + h * dv + n * (recul + ep / 2)
            boite(forme, c, (lu, ep, lv), mat, biseau, rot=rot, repere=B @ Matrix.Translation((0, 0, SOL)))

        plaque(0, 0, larg, haut_, 0.022, 0.0, "Ardoise", 0.0)
        for du, dv, lu, lv in ((0, haut_ / 2, larg + 0.07, 0.07), (0, -haut_ / 2, larg + 0.07, 0.07),
                               (-larg / 2, 0, 0.07, haut_), (larg / 2, 0, 0.07, haut_)):
            plaque(du, dv, lu, lv, 0.045, 0.0, "ChenePoutre")
        base = o + n * 0.026 + Vector((0, 0, SOL))
        texte(forme, titre, larg * 0.115, base + h * (haut_ * 0.34), r, h, "Craie", B, 0.0016)
        plaque(0, haut_ * 0.23, larg * 0.6, 0.008, 0.003, 0.023, "Craie", 0.0)
        texte(forme, "\n".join(lignes), larg * 0.095, base - h * (haut_ * 0.12), r, h, "Craie", B)

    ep = F.EP / 2
    ardoise((*F.salle(F.SALLE_G - ep, 4.45), 1.85), (*F.direction(0, 1), 0), (*F.direction(-1, 0), 0), 0.72, 1.05,
            "NOS PAINS", ("Campagne", "Seigle", "Noix", "Complet", "Baguette"))
    ug, us = F.mur_droit(1.0) - F.mur_droit(0.0), 1.0                        # le mur de droite est un peu de biais
    ug, us = ug / math.hypot(ug, us), us / math.hypot(ug, us)
    s = 5.75
    ardoise((*F.salle(F.mur_droit(s) + us * ep, s - ug * ep), 1.95), (*F.direction(-ug, -us), 0),
            (*F.direction(us, -ug), 0), 0.82, 1.05, "VIENNOISERIES",
            ("Croissant", "Pain au chocolat", "Chausson", "Brioche", "Tarte"))

    # la petite ardoise posée sur le comptoir, tournée vers la porte
    s = 2.55
    k = math.sqrt(0.5)
    ardoise((*F.salle(F.comptoir_g(s) + 0.16, s), 1.135), (*F.direction(-k, -k), 0), (*F.direction(k, -k), 0), 0.34, 0.26,
            "DU JOUR", ("Campagne", "Tarte Tatin"))

    # l'enseigne peinte sur le mur du fond, à droite du four : visible depuis la porte
    milieu = F.salle(-0.2, F.SALLE_S - ep - 0.012)
    texte(forme, "LE FOURNIL\nDES HALLES", 0.30, Vector((*milieu, SOL + 2.82)), (*F.direction(-1, 0), 0), (0, 0, 1),
          "ChenePoutre", B, 0.0035)
    for dz in (-0.40, 0.40):
        boite(forme, (0, 0, 2.82 + dz), (1.7, 0.012, 0.022), "ChenePoutre", repere=aligne(milieu))

    # l'horloge, haut sur le mur de gauche
    H = face(F.salle(F.SALLE_G - ep, 5.65), F.direction(-1, 0))
    z = SOL + 2.82
    cylindre(forme, (0, 0, z), (0, -0.06, z), 0.27, "ChenePoutre", n=36, repere=H)
    cylindre(forme, (0, -0.06, z), (0, -0.066, z), 0.225, "Cadran", n=36, repere=H)
    for k in range(12):
        a = math.pi * k / 6
        boite(forme, (0.19 * math.sin(a), -0.069, z + 0.19 * math.cos(a)), (0.016, 0.004, 0.05 if k % 3 == 0 else 0.028),
              "Anthracite", rot=Matrix.Rotation(-a, 4, "Y"), repere=H)
    for a, long_, larg in ((math.radians(58), 0.17, 0.014), (math.radians(-55), 0.12, 0.022)):
        boite(forme, (-long_ / 2 * math.sin(a), -0.072, z + long_ / 2 * math.cos(a)), (larg, 0.004, long_),
              "Anthracite", rot=Matrix.Rotation(a, 4, "Y"), repere=H)


def suspensions(forme):
    """Des lampes d'atelier : abat-jour émaillé bleu pétrole (crème dedans), liseré de laiton, ampoule."""
    B = repere_boutique()
    for x, d in F.SUSPENSIONS:
        M = B @ Matrix.Translation((x, d, F.Z))
        tour(forme, [(0.285, 2.842), (0.272, 2.872), (0.228, 2.925), (0.165, 2.968), (0.098, 2.994), (0.070, 3.006),
                     (0.062, 3.072), (0.030, 3.088)], "Petrole", 40, M, bouche=False)
        tour(forme, [(0.040, 2.990), (0.095, 2.982), (0.160, 2.956), (0.222, 2.913), (0.264, 2.866), (0.285, 2.842)],
             "Faience", 40, M, bouche=False)
        tore(forme, (0, 0, 2.842), 0.285, 0.008, "Laiton", 40, 6, repere=M)
        boule(forme, (0, 0, 2.905), (0.062, 0.062, 0.074), "Ampoule", 3, M)
        cylindre(forme, (0, 0, 2.95), (0, 0, 2.99), 0.030, "Laiton", repere=M)
        cylindre(forme, (0, 0, 3.075), (0, 0, F.H), 0.007, "Anthracite", n=8, repere=M)
        cylindre(forme, (0, 0, F.H - 0.035), (0, 0, F.H), 0.06, "Anthracite", repere=M)


# ------------------------------------------------------------------ les objets (à l'origine, le dessous à z = 0)

def pain_rond(forme, a, b, c, grignes, large):
    """Une miche : un ellipsoïde aplati dessous et un peu cabossé ; les grignes (lignes (x, y) en unités de a et b) sont des
    lames de mie claire bordées d'une lèvre de croûte."""
    def creux(p):
        return 1.0 + noise.noise(p * 2.6) * 0.06 + noise.noise(p * 7.0) * 0.015

    def dessus(u, v):
        p = Vector((u, v, math.sqrt(max(0.0, 1 - u * u - v * v))))
        k = creux(p)
        return Vector((p.x * a * k, p.y * b * k, p.z * c * k + 0.45 * c))

    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=4, radius=1.0)
    for v in bm.verts:
        p = v.co.copy()
        k = creux(p)
        v.co = Vector((p.x * a * k, p.y * b * k, max(p.z, -0.45) * c * k + 0.45 * c))
    forme.bm(bm, "Croute", True)
    for (u0, v0), (u1, v1) in grignes:
        n = 12
        du, dv = u1 - u0, v1 - v0
        long_ = math.hypot(du, dv)
        nu, nv = -dv / long_, du / long_
        for mat, ecart, gros, haut in (("Mie", 0.0, 1.0, -0.001), ("Croute", 1.0, 0.38, 0.0015),
                                       ("Croute", -1.0, 0.38, 0.0015)):
            pts, rr = [], []
            for i in range(n + 1):
                t = i / n
                ventre = math.sin(math.pi * (0.06 + 0.88 * t))
                d = ecart * ventre * large / min(a, b)
                pts.append(dessus(u0 + du * t + nu * d, v0 + dv * t + nv * d) + Vector((0, 0, haut)))
                rr.append(max(large * gros * ventre, 0.0015))
            tube(forme, pts, rr, mat, 8, False, aplat=0.45)


def miche(forme):
    pain_rond(forme, 0.125, 0.125, 0.095, (((-0.62, 0.0), (0.62, 0.0)), ((0.0, -0.62), (0.0, 0.62))), 0.014)


def batard(forme):
    pain_rond(forme, 0.175, 0.078, 0.070, tuple(((k - 0.14, -0.45), (k + 0.14, 0.45)) for k in (-0.44, 0.02, 0.48)), 0.011)


def croissant(forme):
    n = 44
    pts, rr = [], []
    for i in range(n + 1):
        t = i / n
        a = math.radians(-118 + 236 * t)
        pts.append((0.062 * math.sin(a), 0.062 * math.cos(a) - 0.03, 0.026 + 0.006 * math.sin(math.pi * t)))
        ventre = math.sin(math.pi * (0.04 + 0.92 * t)) ** 1.1
        pli = 1.0 - 0.17 * (abs((t * 7.0) % 1.0 - 0.5) > 0.40)
        rr.append(0.006 + 0.028 * ventre * pli)
    tube(forme, pts, rr, "Dore", 14, False, aplat=0.82)


def pain_chocolat(forme):
    boite(forme, (0, 0, 0.026), (0.118, 0.082, 0.052), "Dore", 0.022, segments=3)
    for y in (-0.016, 0.018):
        cylindre(forme, (-0.064, y, 0.026), (0.064, y, 0.026), 0.009, "Chocolat", n=10)
    for k in (-1, 0, 1):
        tube(forme, [(k * 0.033 - 0.006, -0.028, 0.050), (k * 0.033, 0, 0.054), (k * 0.033 + 0.006, 0.028, 0.050)],
             [0.004, 0.006, 0.004], "Croute", 6)


def chausson(forme):
    R_, h = 0.095, 0.046
    n, m = 20, 10

    def point(u, v):
        larg = math.sqrt(max(0.0, 1 - u * u))
        return Vector((R_ * u, v * R_ * 0.92 * larg - 0.03, 0.004 + h * larg ** 0.7 * math.sin(math.pi * v) ** 0.55))

    s = [point(-math.cos(math.pi * i / n), j / m) for j in range(m + 1) for i in range(n + 1)]
    faces = []
    for j in range(m):
        for i in range(n):
            k = j * (n + 1) + i
            faces.append([k, k + 1, k + n + 2, k + n + 1])
    forme.ajouter(s, faces, "Dore", True)
    for i in range(1, 16):                    # le bord pincé
        a = math.pi * i / 16
        boule(forme, (R_ * math.cos(a), R_ * 0.92 * math.sin(a) - 0.03, 0.008), (0.011, 0.011, 0.008), "Croute", 1)
    tube(forme, [point(-math.cos(math.pi * i / n), 0.0) for i in range(n + 1)], [0.006] * (n + 1), "Croute", 6)
    for u in (-0.35, 0.0, 0.35):              # trois entailles sur le dessus
        pts = [point(u + 0.16 * (t / 6 - 0.5), 0.25 + 0.5 * t / 6) + Vector((0, 0, 0.001)) for t in range(7)]
        tube(forme, pts, [0.0015 + 0.0035 * math.sin(math.pi * t / 6) for t in range(7)], "Croute", 6, False, aplat=0.5)


def brioche(forme):
    tour(forme, [(0.040, 0.0), (0.050, 0.016), (0.052, 0.022)], "Dore", 24, ondule=lambda a, z: 1 + 0.05 * math.cos(12 * a))
    for k in range(7):
        a = 2 * math.pi * k / 7
        boule(forme, (0.032 * math.cos(a), 0.032 * math.sin(a), 0.036), (0.030, 0.030, 0.024), "Dore", 2)
    boule(forme, (0, 0, 0.068), (0.028, 0.028, 0.026), "Croute", 2, bruit=0.06)


def tarte(forme):
    tour(forme, [(0.112, 0.0), (0.135, 0.032), (0.128, 0.040)], "Dore", 40)
    tore(forme, (0, 0, 0.038), 0.130, 0.009, "Croute", 40, 6)
    cylindre(forme, (0, 0, 0.030), (0, 0, 0.042), 0.118, "Confiture", n=40)
    for rayon, n, dz in ((0.088, 18, 0.046), (0.048, 10, 0.051)):
        for k in range(n):
            a = 2 * math.pi * k / n
            boule(forme, (rayon * math.cos(a), rayon * math.sin(a), dz), (0.030, 0.011, 0.007), "Miel", 1,
                  repere=None, lisse=True)
    boule(forme, (0, 0, 0.052), (0.018, 0.018, 0.012), "Miel", 2)


def corbeille(forme):
    """Osier tressé : des montants et des rangs qui passent devant puis derrière ; évasée, 24 x 9 cm à l'échelle 1 (31 x 31 x 20
    une fois agrandie par la pose, comme le bol qu'elle remplace)."""
    montants = 18

    def rayon(z):
        return 0.108 + 0.040 * (z / 0.085) ** 0.8

    for k in range(montants):
        a = 2 * math.pi * k / montants
        tube(forme, [(rayon(z) * math.cos(a), rayon(z) * math.sin(a), z) for z in (0.004, 0.03, 0.058, 0.088)],
             [0.0042] * 4, "Osier", 5)
    for j in range(8):
        z = 0.008 + j * 0.0108
        n = montants * 6
        pts = []
        for i in range(n):
            a = 2 * math.pi * i / n
            r = rayon(z) + 0.0052 * math.cos(a * montants / 2 + math.pi * j)
            pts.append((r * math.cos(a), r * math.sin(a), z))
        tube(forme, pts, [0.0052] * n, "Osier" if j % 3 else "OsierClair", 5, True)
    tore(forme, (0, 0, 0.094), rayon(0.09), 0.0095, "OsierClair", 48, 7)
    tore(forme, (0, 0, 0.007), rayon(0.0), 0.0075, "Osier", 40, 6)
    cylindre(forme, (0, 0, 0.0), (0, 0, 0.012), 0.108, "Osier", n=36)


def sac(forme):
    """Un sac de farine en toile, noué : ventru en bas, plissé, le col retombant (environ 27 x 24 x 37 cm, agrandi à la pose)."""
    profil = [(0.090, 0.0), (0.122, 0.018), (0.138, 0.075), (0.136, 0.150), (0.122, 0.215), (0.094, 0.260), (0.052, 0.292),
              (0.042, 0.305), (0.060, 0.335), (0.084, 0.372), (0.060, 0.362), (0.030, 0.335)]

    def plis(a, z):
        fort = 0.05 + 0.22 * max(0.0, (z - 0.19) / 0.17)
        return 1 + noise.noise(Vector((math.cos(a) * 2.1, math.sin(a) * 2.1, z * 9))) * fort + 0.03 * math.sin(7 * a + z * 20)

    tour(forme, profil, "Toile", 40, ondule=plis, aplati=0.84)
    tore(forme, (0, 0, 0.300), 0.042, 0.0075, "Osier", 24, 6)

    def ventre(x, z):                        # le devant du sac, pour y peindre
        for (r0, z0), (r1, z1) in zip(profil, profil[1:]):
            if z0 <= z <= z1:
                r = r0 + (r1 - r0) * (z - z0) / (z1 - z0)
                break
        else:
            r = 0.13
        a = -math.acos(max(-1.0, min(1.0, x / r)))
        rr = r * plis(a, z) + 0.004
        return Vector((x, rr * 0.84 * math.sin(a), z))

    plat = Forme()
    texte(plat, "FARINE", 0.040, (0, 0, 0.115), (1, 0, 0), (0, 0, 1), "Petrole", None, 0.0008)
    forme.ajouter([ventre(v.x, v.z) for v in plat.s], plat.f, "Petrole")
    for z in (0.078, 0.152):
        tube(forme, [ventre(-0.07 + 0.14 * i / 16, z) for i in range(17)], [0.0035] * 17, "Petrole", 6)


def farine(forme):
    """Un paquet de farine en papier, le haut replié, une bande peinte."""
    boite(forme, (0, 0, 0.115), (0.17, 0.105, 0.23), "Farine", 0.016, segments=3)
    boite(forme, (0, 0.006, 0.244), (0.158, 0.060, 0.038), "Farine", 0.010, segments=2)
    boite(forme, (0, 0.010, 0.268), (0.156, 0.022, 0.020), "Farine", 0.006, segments=2)
    boite(forme, (0, 0, 0.105), (0.173, 0.108, 0.075), "Petrole", 0.004)
    boite(forme, (0, -0.0552, 0.105), (0.085, 0.001, 0.045), "Cadran")
    boite(forme, (0, 0.0552, 0.105), (0.085, 0.001, 0.045), "Cadran")


def plateau(forme):
    boite(forme, (0, 0, 0.006), (0.44, 0.30, 0.012), "Anthracite", 0.004)
    for x, y, lx, ly in ((0, 0.146, 0.44, 0.010), (0, -0.146, 0.44, 0.010), (0.216, 0, 0.010, 0.30), (-0.216, 0, 0.010, 0.30)):
        boite(forme, (x, y, 0.018), (lx, ly, 0.018), "Laiton", 0.003)


def cafetiere(forme):
    """Une machine à café de comptoir : émail bleu pétrole, laiton, deux porte-filtres ; la face utile vers -y."""
    boite(forme, (0, 0, 0.025), (0.46, 0.30, 0.05), "Anthracite", 0.008, segments=2)
    for k in range(9):                       # la grille d'égouttage
        boite(forme, (-0.18 + k * 0.045, -0.105, 0.053), (0.018, 0.08, 0.008), "Laiton", 0.002)
    boite(forme, (0, 0.055, 0.155), (0.44, 0.17, 0.22), "Petrole", 0.03, segments=3)
    boite(forme, (0, -0.005, 0.305), (0.46, 0.29, 0.10), "Petrole", 0.035, segments=3)
    boite(forme, (0, -0.152, 0.305), (0.40, 0.004, 0.012), "Laiton", 0.001)
    for x in (-0.11, 0.11):
        cylindre(forme, (x, -0.085, 0.262), (x, -0.085, 0.215), 0.038, "Laiton", n=20)
        cylindre(forme, (x, -0.085, 0.215), (x, -0.085, 0.192), 0.032, "Anthracite", n=20)
        cylindre(forme, (x, -0.085, 0.203), (x + 0.02, -0.19, 0.195), 0.011, "Buche", n=10)
        tour(forme, [(0.020, 0.056), (0.028, 0.072), (0.031, 0.110)], "Faience", 20, Matrix.Translation((x, -0.085, 0)),
             bouche=False)
        cylindre(forme, (x, -0.085, 0.056), (x, -0.085, 0.060), 0.022, "Faience", n=20)
        cylindre(forme, (x, -0.152, 0.335), (x, -0.16, 0.335), 0.016, "Laiton", n=16)
    cylindre(forme, (0, -0.150, 0.305), (0, -0.162, 0.305), 0.034, "Laiton", n=24)
    cylindre(forme, (0, -0.162, 0.305), (0, -0.165, 0.305), 0.027, "Cadran", n=24)
    boite(forme, (0.006, -0.167, 0.314), (0.004, 0.002, 0.020), "Anthracite", rot=Matrix.Rotation(0.7, 4, "Y"))
    tube(forme, [(0.215, -0.07, 0.285), (0.262, -0.09, 0.270), (0.268, -0.10, 0.20), (0.262, -0.105, 0.12)], [0.008] * 4,
         "Laiton", 8)                        # la buse à vapeur
    for x, y in ((-0.21, -0.13), (0.21, -0.13), (0.21, 0.12), (-0.21, 0.12)):
        cylindre(forme, (x, y, 0.355), (x, y, 0.395), 0.006, "Laiton", n=8)
    tube(forme, [(-0.21, -0.13, 0.395), (0.21, -0.13, 0.395), (0.21, 0.12, 0.395), (-0.21, 0.12, 0.395), (-0.21, -0.13, 0.395)],
         [0.007] * 5, "Laiton", 8, lisse=False)
    for x in (-0.12, -0.03, 0.06, 0.14):     # les tasses au chaud sur le dessus
        tour(forme, [(0.022, 0.355), (0.030, 0.372), (0.032, 0.402)], "Faience", 20, Matrix.Translation((x, 0.02, 0)),
             bouche=False)
        cylindre(forme, (x, 0.02, 0.355), (x, 0.02, 0.359), 0.024, "Faience", n=20)


OBJETS = {"Miche": miche, "Batard": batard, "Croissant": croissant, "PainChocolat": pain_chocolat, "Chausson": chausson,
          "Brioche": brioche, "Tarte": tarte, "Corbeille": corbeille, "Sac": sac, "Farine": farine, "Plateau": plateau, "Cafetiere": cafetiere}
PIECES = {"VN_Fournil_Four": four, "VN_Fournil_Decor": decor, "VN_Fournil_Suspensions": suspensions}


# ------------------------------------------------------------------ rendus d'aperçu

def rendre(dossier, nom, cibles, depuis, vers, focale=40, taille=(1400, 900)):
    sc = bpy.context.scene
    for o in sc.collection.objects:
        if o.type == "MESH":
            o.hide_render = o not in cibles
    cam = sc.camera
    cam.location = Vector(depuis)
    cam.rotation_euler = (Vector(vers) - Vector(depuis)).to_track_quat("-Z", "Y").to_euler()
    cam.data.lens = focale
    sc.render.resolution_x, sc.render.resolution_y = taille
    sc.render.filepath = os.path.join(dossier, nom + ".png")
    bpy.ops.render.render(write_still=True)


def apercus(dossier, pieces, objets):
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_EEVEE"
    monde = bpy.data.worlds.new("w")
    sc.world = monde
    monde.use_nodes = True
    monde.node_tree.nodes["Background"].inputs["Color"].default_value = (0.55, 0.52, 0.48, 1)
    monde.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.7
    soleil = bpy.data.objects.new("s", bpy.data.lights.new("s", "SUN"))
    soleil.data.energy = 2.5
    soleil.rotation_euler = (math.radians(45), 0, math.radians(30))
    sc.collection.objects.link(soleil)
    cam = bpy.data.objects.new("c", bpy.data.cameras.new("c"))
    sc.collection.objects.link(cam)
    sc.camera = cam
    B = repere_boutique()
    vue = lambda g, s, z: B @ Vector((*F.salle(g, s), z))
    rendre(dossier, "four", [pieces["VN_Fournil_Four"]], vue(0.2, 4.0, 1.75), vue(1.75, 8.2, 1.45), 45)
    rendre(dossier, "bouche", [pieces["VN_Fournil_Four"]], vue(1.75, 5.6, 1.65), vue(1.75, 7.6, 1.25), 55)
    rendre(dossier, "decor", [pieces["VN_Fournil_Decor"]], vue(-0.4, 1.0, 2.1), vue(0.0, 9.0, 1.7), 20)
    for k, o in enumerate(objets.values()):
        o.location = ((k % 4) * 0.42, -(k // 4) * 0.40, 0)
    rendre(dossier, "objets", list(objets.values()), (0.63, -2.05, 1.5), (0.63, -0.38, 0.05), 55)


def main():
    C.scene_vide()
    args = C.arguments()
    os.makedirs(SORTIE, exist_ok=True)
    pieces, objets = {}, {}
    for nom, fabrique in PIECES.items():
        forme = Forme()
        fabrique(forme)
        pieces[nom] = forme.objet(nom)
        C.exporter_fbx([pieces[nom]], os.path.join(SORTIE, nom + ".fbx"))
        print(f"{nom} : {len(forme.f)} faces")
    for nom, fabrique in OBJETS.items():
        forme = Forme()
        fabrique(forme)
        objets[nom] = forme.objet("F_" + nom)
        C.exporter_fbx([objets[nom]], os.path.join(SORTIE, f"F_{nom}.fbx"))
        d = objets[nom].dimensions
        print(f"F_{nom} : {len(forme.f)} faces, {d.x:.2f} x {d.y:.2f} x {d.z:.2f} m")
    if "--apercu" in args:
        apercus(args[args.index("--apercu") + 1], pieces, objets)


if __name__ == "__main__":
    main()
