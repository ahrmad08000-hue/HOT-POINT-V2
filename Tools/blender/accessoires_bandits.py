"""TP1 : fabrique dans Blender 5.2 les petits objets rigides des bandits (lunettes, chaîne, agal, casquette, sacoche).

Usage (sur le PC : Tools\\Fabriquer_accessoires_bandits.bat, ou à la main depuis le dossier du projet) :
    "C:\\Program Files\\Blender Foundation\\Blender 5.2\\blender.exe" --background --factory-startup
        --python-exit-code 1 --python Tools/blender/accessoires_bandits.py -- [--sortie DOSSIER] [--apercu DOSSIER]
        [--sans-rendu] [--echantillons N]

Tout est construit par ce script, sans rien télécharger : les objets se refabriquent à l'identique.
- Sortie (par défaut Saved/Blender/TP1) : un .fbx par objet (SM_*, en mètres, une seule pièce, pivot au point
  d'accroche) et accessoires_bandits.blend.
- Aperçu (par défaut Saved/Claude/TP1) : images Cycles (planche de 6 cases et vue d'ensemble) et rapport de
  vérification (mesures, triangles, relecture de chaque .fbx).
Repère : le personnage regarde vers -Y (vue de face de Blender), Z vers le haut, 1 unité = 1 m.
Points d'accroche : lunettes = haut du nez ; chaîne = base du cou ; agal = centre du cordon du bas ;
casquette = centre de l'ouverture ; sacoche = milieu de la face posée contre le corps.
Le présentoir gris (tête, cou, épaules) ne sert qu'aux images : il n'est pas exporté.
Ce qui touche au corps (vêtements, sangle complète de la sacoche) se taille sur le corps MetaHuman : fiche TP1, étape 4.
"""
import argparse
import math
import os
import sys

import bpy  # avant bmesh : hors de Blender (module bpy de PyPI, pour les essais), c'est bpy qui rend bmesh accessible
import bmesh
from mathutils import Matrix, Vector

CM = 0.01

# Mesures attendues (cm) et plafond de triangles : vérifiées après la fabrication et après relecture du .fbx.
ATTENDU = {
    "SM_Lunettes_Soleil": {"x": (14.0, 16.5), "y": (12.0, 16.5), "z": (4.0, 7.5), "triangles": 12000},
    "SM_Chaine_Or": {"x": (15.0, 20.0), "y": (14.0, 20.0), "z": (14.0, 19.0), "triangles": 14000},
    "SM_Agal": {"x": (17.0, 20.0), "y": (21.0, 24.5), "z": (2.5, 7.0), "triangles": 16000},
    "SM_Casquette": {"x": (16.0, 19.0), "y": (25.0, 29.0), "z": (11.0, 14.0), "triangles": 12000},
    "SM_Sacoche": {"x": (20.0, 25.0), "y": (6.0, 9.5), "z": (14.0, 24.0), "triangles": 8000},
}


def arguments():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    racine = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
    p = argparse.ArgumentParser(prog="accessoires_bandits.py")
    p.add_argument("--sortie", default=os.path.join(racine, "Saved", "Blender", "TP1"))
    p.add_argument("--apercu", default=os.path.join(racine, "Saved", "Claude", "TP1"))
    p.add_argument("--sans-rendu", action="store_true")
    p.add_argument("--echantillons", type=int, default=96)
    return p.parse_args(argv)


# ---------------------------------------------------------------- scène et matières

def scene_vide():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    return scene


def collection(nom, visible_rendu=True):
    col = bpy.data.collections.new(nom)
    bpy.context.scene.collection.children.link(col)
    col.hide_render = not visible_rendu
    return col


def materiau(nom, couleur, metal=0.0, rugosite=0.5, vernis=0.0):
    mat = bpy.data.materials.new(nom)
    if mat.node_tree is None:
        mat.use_nodes = True
    noeuds = mat.node_tree.nodes
    bsdf = next((n for n in noeuds if n.type == "BSDF_PRINCIPLED"), None)
    if bsdf is None:
        bsdf = noeuds.new("ShaderNodeBsdfPrincipled")
        sortie = next((n for n in noeuds if n.type == "OUTPUT_MATERIAL"), None) or noeuds.new("ShaderNodeOutputMaterial")
        mat.node_tree.links.new(bsdf.outputs["BSDF"], sortie.inputs["Surface"])
    bsdf.inputs["Base Color"].default_value = (*couleur, 1.0)
    bsdf.inputs["Metallic"].default_value = metal
    bsdf.inputs["Roughness"].default_value = rugosite
    bsdf.inputs["Coat Weight"].default_value = vernis
    mat.diffuse_color = (*couleur, 1.0)
    mat.metallic = metal
    mat.roughness = rugosite
    return mat


def matieres():
    return {
        "or": materiau("M_Or", (1.0, 0.71, 0.29), metal=1.0, rugosite=0.22),
        "acetate": materiau("M_Acetate_Noir", (0.012, 0.012, 0.013), rugosite=0.18, vernis=0.6),
        "verre": materiau("M_Verre_Fume", (0.015, 0.017, 0.02), metal=0.35, rugosite=0.04, vernis=1.0),
        "canon": materiau("M_Metal_Canon", (0.32, 0.32, 0.34), metal=1.0, rugosite=0.3),
        "cordon": materiau("M_Cordon_Noir", (0.01, 0.01, 0.01), rugosite=0.75),
        "coton": materiau("M_Coton_Noir", (0.016, 0.016, 0.018), rugosite=0.88),
        "nylon": materiau("M_Nylon_Noir", (0.018, 0.018, 0.02), rugosite=0.45),
        "presentoir": materiau("M_Presentoir", (0.42, 0.42, 0.43), rugosite=0.65),
        "sol": materiau("M_Sol", (0.36, 0.36, 0.37), rugosite=0.8),
    }


# ---------------------------------------------------------------- outils de géométrie

def objet_maillage(nom, bm, mat, col):
    me = bpy.data.meshes.new(nom)
    bm.to_mesh(me)
    bm.free()
    me.materials.append(mat)
    obj = bpy.data.objects.new(nom, me)
    col.objects.link(obj)
    return obj


def courbe(nom, points, rayon, mat, col, ferme=False, rayons=None, profil=None, cotes=2):
    """Tube (ou barre au profil donné) le long d'une suite de points, en mètres."""
    cu = bpy.data.curves.new(nom, "CURVE")
    cu.dimensions = "3D"
    # profil plat : tenu droit par Z ; tube rond : torsion minimale (Z ferait pincer le tube là où il monte à la verticale)
    cu.twist_mode = "Z_UP" if profil is not None else "MINIMUM"
    if profil is not None:
        cu.bevel_mode = "OBJECT"
        cu.bevel_object = profil
    else:
        cu.bevel_mode = "ROUND"
        cu.bevel_depth = rayon
        cu.bevel_resolution = cotes
    cu.use_fill_caps = not ferme
    sp = cu.splines.new("POLY")
    sp.points.add(len(points) - 1)
    for i, p in enumerate(points):
        sp.points[i].co = (p[0], p[1], p[2], 1.0)
        sp.points[i].radius = rayons[i] if rayons else 1.0
    sp.use_cyclic_u = ferme
    cu.materials.append(mat)
    obj = bpy.data.objects.new(nom, cu)
    col.objects.link(obj)
    return figer(obj)


def profil_rectangle(nom, largeur, hauteur, arrondi, col):
    """Petit rectangle aux coins arrondis, dans le plan XY, pour donner un profil plat à une courbe."""
    pts = []
    for coin, (sx, sy) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        cx, cy = sx * (largeur / 2 - arrondi), sy * (hauteur / 2 - arrondi)
        for k in range(4):
            a = math.pi / 2 * (coin + k / 3)
            pts.append((cx + arrondi * math.cos(a), cy + arrondi * math.sin(a), 0.0))
    cu = bpy.data.curves.new(nom, "CURVE")
    sp = cu.splines.new("POLY")
    sp.points.add(len(pts) - 1)
    for i, p in enumerate(pts):
        sp.points[i].co = (*p, 1.0)
    sp.use_cyclic_u = True
    obj = bpy.data.objects.new(nom, cu)
    col.objects.link(obj)
    obj.hide_render = True
    return obj


def figer(obj):
    """Remplace l'objet par un maillage simple : courbes converties, modificateurs appliqués."""
    deps = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(obj.evaluated_get(deps), preserve_all_data_layers=True, depsgraph=deps)
    nom, cols, mw = obj.name, list(obj.users_collection), obj.matrix_world.copy()
    donnees = obj.data
    bpy.data.objects.remove(obj)
    if isinstance(donnees, bpy.types.Curve) and donnees.users == 0:
        bpy.data.curves.remove(donnees)
    neuf = bpy.data.objects.new(nom, me)
    neuf.matrix_world = mw
    for c in cols:
        c.objects.link(neuf)
    return neuf


def solidifier(obj, epaisseur, decalage=-1.0):
    mod = obj.modifiers.new("Epaisseur", "SOLIDIFY")
    mod.thickness = epaisseur
    mod.offset = decalage
    mod.use_even_offset = True
    return figer(obj)


def fusionner(nom, objets):
    """Réunit plusieurs objets en un seul (une pièce par accessoire dans Unreal)."""
    base = objets[0]
    with bpy.context.temp_override(active_object=base, selected_editable_objects=objets, selected_objects=objets):
        bpy.ops.object.join()
    base.name = nom
    base.data.name = nom
    return base


def lisser(obj, angle_deg=40.0):
    me = obj.data
    me.shade_smooth()
    me.set_sharp_from_angle(angle=math.radians(angle_deg))


def uv_cube(obj, echelle=10.0):
    """Projection en cube (1 unité de texture = 10 cm) : de quoi poser une texture dans Unreal."""
    me = obj.data
    couche = me.uv_layers.new(name="UVMap")
    for poly in me.polygons:
        n = poly.normal
        axe = max(range(3), key=lambda i: abs(n[i]))
        u, v = ((1, 2), (0, 2), (0, 1))[axe]
        for li in poly.loop_indices:
            co = me.vertices[me.loops[li].vertex_index].co
            couche.data[li].uv = (co[u] * echelle, co[v] * echelle)


def anneau_tube(bm, centre, normale, axe, r, n_tour, n_tube, ferme=True):
    """Ajoute à bm un tube qui suit une suite de points (centre[i]) ; normale[i] et axe[i] orientent la section."""
    anneaux = []
    for c, n, a in zip(centre, normale, axe):
        anneaux.append([bm.verts.new(c + r * (math.cos(b) * n + math.sin(b) * a))
                        for b in (2 * math.pi * j / n_tube for j in range(n_tube))])
    nb = len(anneaux) if ferme else len(anneaux) - 1
    for i in range(nb):
        a, b = anneaux[i], anneaux[(i + 1) % len(anneaux)]
        for j in range(n_tube):
            bm.faces.new((a[j], b[j], b[(j + 1) % n_tube], a[(j + 1) % n_tube]))


# ---------------------------------------------------------------- les objets

def lunettes(m, col):
    """Lunettes de soleil à monture épaisse et verres fumés, sans marque. Pivot : haut du nez."""
    cx, demi_l, demi_h, n_forme = 3.6, 2.75, 2.2, 3.4  # cm : centre d'un verre, demi-largeur, demi-hauteur

    def galbe(x):  # la face avant s'enroule vers l'arrière (1,2 cm aux charnières)
        return 2.3 * (x * CM) ** 2 / CM

    def contour(cote, gonfle=1.0, n=56):
        pts = []
        for i in range(n):
            t = 2 * math.pi * i / n
            ct, st = math.cos(t), math.sin(t)
            x = demi_l * math.copysign(abs(ct) ** (2 / n_forme), ct) * gonfle
            z = demi_h * math.copysign(abs(st) ** (2 / n_forme), st) * gonfle
            if z < 0:  # le bas du verre descend un peu vers l'extérieur
                z *= 1.0 + 0.12 * max(0.0, x / demi_l)
            X = cote * (cx + x)
            pts.append(Vector((X, galbe(X), z - 0.35)) * CM)
        return pts

    pieces = []
    for cote in (-1, 1):
        bm = bmesh.new()
        bord = [bm.verts.new(p) for p in contour(cote, 0.985)]
        milieu = bm.verts.new(sum((v.co for v in bord), Vector()) / len(bord) + Vector((0, -0.12 * CM, 0)))
        for i in range(len(bord)):
            a, b = bord[i], bord[(i + 1) % len(bord)]
            bm.faces.new((milieu, b, a) if cote > 0 else (milieu, a, b))
        verre = objet_maillage(f"Verre_{cote}", bm, m["verre"], col)
        pieces.append(solidifier(verre, 0.15 * CM, 0.0))
        pieces.append(courbe(f"Cercle_{cote}", contour(cote, 1.04), 0.19 * CM, m["acetate"], col, ferme=True, cotes=3))
        # sourcil de la monture, plus épais que le reste
        sourcil = [Vector((cote * (cx + demi_l * 1.06 * math.sin(math.radians(a))), 0,
                           demi_h * 1.02 + 0.05 - 0.35 - 0.25 * (math.sin(math.radians(a)) ** 4))) for a in range(-80, 92, 8)]
        sourcil = [Vector((p.x, galbe(p.x) - 0.08, p.z)) * CM for p in sourcil]
        pieces.append(courbe(f"Sourcil_{cote}", sourcil, 0.27 * CM, m["acetate"], col, cotes=3))
        # plaquette de nez
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=0.38 * CM)
        bmesh.ops.scale(bm, vec=(0.45, 0.25, 1.0), verts=bm.verts)
        bmesh.ops.translate(bm, vec=Vector((cote * 0.95, 0.55, -1.05)) * CM, verts=bm.verts)
        pieces.append(objet_maillage(f"Plaquette_{cote}", bm, m["acetate"], col))
        # branche : de la charnière jusque derrière l'oreille, profil plat
        branche = [(7.0, galbe(7.0) + 0.1, 1.05), (7.35, 3.0, 1.0), (7.65, 7.5, 0.75), (7.85, 11.0, 0.25),
                   (7.8, 12.6, -0.6), (7.55, 13.7, -1.8), (7.3, 14.3, -2.9)]
        profil = profil_rectangle(f"ProfilBranche_{cote}", 0.6 * CM, 0.24 * CM, 0.08 * CM, col)
        pts = [Vector((cote * x, y, z)) * CM for x, y, z in branche]
        pieces.append(courbe(f"Branche_{cote}", pts, 0, m["acetate"], col,
                             rayons=[1.25, 1.1, 0.95, 0.85, 0.8, 0.8, 0.75], profil=profil))
        bpy.data.objects.remove(profil)
        # tenon : relie le cercle à la charnière
        tenon = [Vector((cote * x, galbe(cote * x) + 0.1, 1.0)) * CM for x in (6.35, 6.7, 7.05)]
        pieces.append(courbe(f"Tenon_{cote}", tenon, 0.3 * CM, m["acetate"], col, cotes=3))
        # charnière en métal
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        bmesh.ops.scale(bm, vec=Vector((0.25, 0.7, 0.45)) * CM, verts=bm.verts)
        bmesh.ops.translate(bm, vec=Vector((cote * 7.05, galbe(7.0) + 0.55, 1.0)) * CM, verts=bm.verts)
        pieces.append(objet_maillage(f"Charniere_{cote}", bm, m["canon"], col))
    pont = [Vector((x, galbe(x) - 0.05, 1.2 + 0.35 * math.cos(x / 1.15 * math.pi / 2))) * CM
            for x in (-1.15, -0.8, -0.4, 0.0, 0.4, 0.8, 1.15)]
    pieces.append(courbe("Pont", pont, 0.24 * CM, m["acetate"], col, cotes=3))
    obj = fusionner("SM_Lunettes_Soleil", pieces)
    lisser(obj, 50)
    return obj


def trajet_chaine(n=720):
    """Tour de cou qui retombe sur la poitrine (cm) : derrière le cou en haut, devant 16 cm plus bas."""
    pts = []
    for i in range(n):
        s = 2 * math.pi * i / n
        w = ((1 + math.cos(s)) / 2) ** 3  # poids du devant
        x = 8.4 * math.sin(s) * (1 - 0.35 * w)
        y = -6.2 * math.cos(s) - 3.6 * w
        z = -16.0 * w ** 0.8
        pts.append(Vector((x, y, z)) * CM)
    return pts


def chaine(m, col):
    """Chaîne en or à maillons, portée au cou. Pivot : base du cou, derrière (z = 0 en haut de la chaîne)."""
    trajet = trajet_chaine()
    longueurs = [0.0]
    for i in range(len(trajet)):
        longueurs.append(longueurs[-1] + (trajet[(i + 1) % len(trajet)] - trajet[i]).length)
    total = longueurs[-1]
    R, r, etire = 0.36 * CM, 0.115 * CM, 1.45      # maillon : rayon, fil, allongement
    pas_vise = 2 * (R * etire - r) - 0.02 * CM
    n = int(round(total / pas_vise / 2)) * 2       # nombre pair : les maillons alternent
    pas = total / n
    bm = bmesh.new()
    k = 0
    for i in range(n):
        d = i * pas
        while longueurs[k + 1] < d:
            k += 1
        t = (d - longueurs[k]) / max(longueurs[k + 1] - longueurs[k], 1e-9)
        a, b = trajet[k], trajet[(k + 1) % len(trajet)]
        p = a.lerp(b, t)
        T = (b - a).normalized()
        cote = T.cross(Vector((0, 0, 1))).normalized()
        haut = cote.cross(T).normalized()
        axe = haut if i % 2 == 0 else cote
        lat = axe.cross(T).normalized()
        cercle, norm, ax = [], [], []
        for j in range(12):
            u = 2 * math.pi * j / 12
            cercle.append(p + T * (R * etire * math.cos(u)) + lat * (R * math.sin(u)))
            norm.append((T * (R * math.cos(u)) + lat * (R * etire * math.sin(u))).normalized())
            ax.append(axe)
        anneau_tube(bm, cercle, norm, ax, r, 12, 6)
    obj = objet_maillage("SM_Chaine_Or", bm, m["or"], col)
    lisser(obj, 70)
    obj["longueur_cm"] = round(total / CM, 1)
    obj["maillons"] = n
    return obj


def agal(m, col):
    """Agal : double cordon noir torsadé posé sur le keffieh. Pivot : centre du cordon du bas."""
    ax, ay = 8.9 * CM, 10.9 * CM                      # demi-axes : tête + épaisseur du tissu
    inclinaison = math.radians(-7.0)                   # l'arrière un peu plus bas que l'avant
    rot = Matrix.Rotation(inclinaison, 3, "X")
    r_cordon, r_brin, tours, n_points = 0.68 * CM, 0.4 * CM, 22, 22 * 10
    bm = bmesh.new()
    for etage in (0.0, 1.42 * CM):
        centres, normales, hauts = [], [], []
        for i in range(n_points):
            t = 2 * math.pi * i / n_points
            c = Vector((ax * math.sin(t), -ay * math.cos(t), etage))
            T = Vector((ax * math.cos(t), ay * math.sin(t), 0)).normalized()
            centres.append(rot @ c)
            normales.append(rot @ T.cross(Vector((0, 0, 1))).normalized())
            hauts.append(rot @ Vector((0, 0, 1)))
        for brin in (0, 1):
            pts, nrm, axe = [], [], []
            for i in range(n_points):
                phi = 2 * math.pi * tours * i / n_points + math.pi * brin
                decal = (r_cordon - r_brin) * (math.cos(phi) * normales[i] + math.sin(phi) * hauts[i])
                pts.append(centres[i] + decal)
                nrm.append(normales[i])
                axe.append(hauts[i])
            anneau_tube(bm, pts, nrm, axe, r_brin, n_points, 8)
    obj = objet_maillage("SM_Agal", bm, m["cordon"], col)
    lisser(obj, 80)
    return obj


def casquette(m, col):
    """Casquette noire à 6 pans, visière courbée et patte de réglage, sans logo. Pivot : centre de l'ouverture."""
    ax, ay, H = 8.2 * CM, 10.0 * CM, 11.6 * CM
    n_tour, n_haut = 72, 18
    coutures = [math.radians(a) for a in range(0, 360, 60)]
    bm = bmesh.new()
    rangs = []
    for k in range(n_haut):
        e = k / n_haut
        phi = e * math.pi / 2
        rayon = math.cos(phi) ** 0.55
        z0 = H * math.sin(phi) ** 0.9
        recul = 1.4 * CM * e ** 2                       # le sommet est un peu en arrière
        rang = []
        for i in range(n_tour):
            th = 2 * math.pi * i / n_tour
            avant, arriere = max(0.0, math.cos(th)), max(0.0, -math.cos(th))
            rr = rayon * (1 + 0.05 * avant * math.sin(phi))  # pans avant plus droits
            z = z0 * (1 - 0.2 * arriere * (1 - e))            # l'arrière descend moins haut que l'avant
            d = min(abs((th - c + math.pi) % (2 * math.pi) - math.pi) for c in coutures)
            creux = 0.22 * CM * math.exp(-(d / 0.022) ** 2) if 0.03 < e < 0.95 else 0.0
            x = ax * rr * math.sin(th)
            y = -ay * rr * math.cos(th) + recul
            norme = math.hypot(x, y - recul) or 1.0
            rang.append(bm.verts.new((x - creux * x / norme, y - creux * (y - recul) / norme, z)))
        rangs.append(rang)
    sommet = bm.verts.new((0, 1.4 * CM, H))
    for k in range(n_haut - 1):
        for i in range(n_tour):
            th = 2 * math.pi * (i + 0.5) / n_tour
            if k < 4 and abs(th - math.pi) < 0.34:          # ouverture arrière au-dessus de la patte
                continue
            a, b = rangs[k], rangs[k + 1]
            bm.faces.new((a[i], a[(i + 1) % n_tour], b[(i + 1) % n_tour], b[i]))
    for i in range(n_tour):
        bm.faces.new((rangs[-1][i], rangs[-1][(i + 1) % n_tour], sommet))
    calotte = solidifier(objet_maillage("Calotte", bm, m["coton"], col), 0.25 * CM, 1.0)
    # bouton du sommet
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=8, radius=0.75 * CM)
    bmesh.ops.scale(bm, vec=(1, 1, 0.45), verts=bm.verts)
    bmesh.ops.translate(bm, vec=(0, 1.4 * CM, H + 0.15 * CM), verts=bm.verts)
    bouton = objet_maillage("Bouton", bm, m["coton"], col)
    # patte de réglage en travers de l'ouverture arrière
    profil = profil_rectangle("ProfilPatte", 0.3 * CM, 1.5 * CM, 0.1 * CM, col)
    arc = [Vector((ax * 1.02 * math.sin(t), -ay * 1.02 * math.cos(t), 0.8 * CM))
           for t in (math.pi + math.radians(a) for a in range(-24, 25, 6))]
    patte = courbe("Patte", arc, 0, m["coton"], col, profil=profil)
    bpy.data.objects.remove(profil)
    # visière : du bord avant de l'ouverture, 7,2 cm vers l'avant, bords qui retombent
    bm = bmesh.new()
    n_u, n_v = 32, 8
    grille = []
    for iu in range(n_u + 1):
        u = -1 + 2 * iu / n_u
        th = u * math.radians(70)
        base = Vector((ax * math.sin(th), -ay * math.cos(th), 0.0))
        dirn = Vector((math.sin(th) * 0.3, -math.cos(th), 0)).normalized()
        longueur = 7.2 * CM * (1 - 0.72 * u ** 2)
        ligne = []
        for iv in range(n_v + 1):
            v = iv / n_v
            p = base + dirn * longueur * v
            p.z -= (0.9 * CM * u ** 2 + 0.7 * CM * v) * v
            ligne.append(bm.verts.new(p))
        grille.append(ligne)
    for iu in range(n_u):
        for iv in range(n_v):
            bm.faces.new((grille[iu][iv], grille[iu][iv + 1], grille[iu + 1][iv + 1], grille[iu + 1][iv]))
    visiere = solidifier(objet_maillage("Visiere", bm, m["coton"], col), 0.32 * CM, 0.0)
    obj = fusionner("SM_Casquette", [calotte, bouton, patte, visiere])
    lisser(obj, 45)
    return obj


def boite_arrondie(nom, dims, arrondi, mat, col, centre=(0, 0, 0), bombe=0.0):
    """Boîte aux arêtes arrondies ; « bombe » gonfle la face avant (-Y) comme un sac rempli."""
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=dims, verts=bm.verts)
    bmesh.ops.bevel(bm, geom=list(bm.edges), offset=arrondi, offset_type="OFFSET", segments=5,
                    profile=0.5, affect="EDGES", clamp_overlap=True)
    if bombe:
        for v in bm.verts:
            if v.co.y < 0:
                f = max(0.0, 1 - (2 * v.co.x / dims[0]) ** 2) * max(0.0, 1 - (2 * v.co.z / dims[2]) ** 2)
                v.co.y -= bombe * f
    bmesh.ops.translate(bm, vec=centre, verts=bm.verts)
    return objet_maillage(nom, bm, mat, col)


def sacoche(m, col):
    """Sacoche noire à poche avant zippée, portée en bandoulière. Pivot : milieu de la face contre le corps."""
    L, E, H = 22.0 * CM, 6.5 * CM, 16.0 * CM
    pieces = [boite_arrondie("Corps", (L, E, H), 2.2 * CM, m["nylon"], col, (0, -E / 2, 0), bombe=0.7 * CM)]
    pieces.append(boite_arrondie("Poche", (17.0 * CM, 0.9 * CM, 9.5 * CM), 0.9 * CM, m["nylon"], col,
                                 (0, -E - 0.35 * CM, -2.2 * CM), bombe=0.3 * CM))
    # fermetures éclair et tirettes
    haut = [Vector((x * CM, -E / 2, H / 2 + 0.05 * CM)) for x in (-9.0, -4.5, 0.0, 4.5, 9.0)]
    pieces.append(courbe("ZipHaut", haut, 0.22 * CM, m["canon"], col, cotes=2))
    poche = [Vector((x * CM, -E - 0.83 * CM - 0.25 * CM * (1 - (x / 7.2) ** 2), 2.55 * CM)) for x in (-7.2, -3.6, 0.0, 3.6, 7.2)]
    pieces.append(courbe("ZipPoche", poche, 0.18 * CM, m["canon"], col, cotes=2))
    for nom, pos in (("TiretteHaut", (6.0, -E / 2 - 0.6, H / 2 - 0.9)), ("TirettePoche", (5.0, -E - 1.15, 1.5))):
        pieces.append(boite_arrondie(nom, (0.9 * CM, 0.25 * CM, 2.2 * CM), 0.1 * CM, m["canon"], col,
                                     Vector(pos) * CM))
    # anneaux et départs de sangle (la sangle complète se taille sur le corps MetaHuman : étape 4)
    profil = profil_rectangle("ProfilSangle", 3.4 * CM, 0.25 * CM, 0.08 * CM, col)
    for cote in (-1, 1):
        cx = cote * (L / 2 - 1.2 * CM)
        anneau = [Vector((cx + 1.0 * CM * math.cos(t), -E / 2, H / 2 + 0.9 * CM + 1.0 * CM * math.sin(t)))
                  for t in (2 * math.pi * i / 16 for i in range(16))]
        pieces.append(courbe(f"Anneau_{cote}", anneau, 0.17 * CM, m["canon"], col, ferme=True, cotes=2))
        depart = [Vector((cx - cote * d * 0.45, -E / 2, H / 2 + 1.9 * CM + d * 0.9))
                  for d in (0.0, 1.5 * CM, 3.0 * CM, 4.5 * CM)]
        pieces.append(courbe(f"Sangle_{cote}", depart, 0, m["nylon"], col, profil=profil))
    bpy.data.objects.remove(profil)
    obj = fusionner("SM_Sacoche", pieces)
    lisser(obj, 35)
    return obj


# ---------------------------------------------------------------- présentoir et images

def presentoir(m, col):
    """Tête, cou et épaules gris (sans visage), juste pour montrer la taille sur les images."""
    pieces = []
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=48, v_segments=32, radius=1.0)
    bmesh.ops.scale(bm, vec=Vector((7.9, 10.2, 11.8)) * CM, verts=bm.verts)
    bmesh.ops.translate(bm, vec=Vector((0, 0.4, 0)) * CM, verts=bm.verts)
    pieces.append(objet_maillage("Tete", bm, m["presentoir"], col))
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=40, radius1=6.0 * CM, radius2=5.6 * CM, depth=24 * CM)
    bmesh.ops.translate(bm, vec=Vector((0, 1.0, -21.0)) * CM, verts=bm.verts)
    pieces.append(objet_maillage("Cou", bm, m["presentoir"], col))
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=48, v_segments=24, radius=1.0)
    bmesh.ops.scale(bm, vec=Vector((19.0, 9.0, 11.0)) * CM, verts=bm.verts)
    bmesh.ops.translate(bm, vec=Vector((0, 1.6, -41.0)) * CM, verts=bm.verts)
    bm_tranche = [v for v in bm.verts if v.co.z < -44.0 * CM]
    bmesh.ops.delete(bm, geom=bm_tranche, context="VERTS")
    pieces.append(objet_maillage("Epaules", bm, m["presentoir"], col))
    obj = fusionner("Presentoir", pieces)
    lisser(obj, 60)
    return obj


def studio(scene, m, col, echantillons):
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = echantillons
    scene.cycles.use_denoising = True
    scene.render.image_settings.file_format = "PNG"
    try:
        scene.view_settings.view_transform = "AgX"
        scene.view_settings.look = "AgX - Medium High Contrast"
    except TypeError:
        pass
    monde = bpy.data.worlds.new("Monde")
    scene.world = monde
    if monde.node_tree is None:
        monde.use_nodes = True
    monde.node_tree.nodes["Background"].inputs["Color"].default_value = (0.32, 0.33, 0.35, 1.0)
    monde.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.2
    # fond de studio : sol qui remonte en courbe derrière les objets (pas de bord visible)
    bm = bmesh.new()
    profil = [(-4.0, 0.0)] + [(1.0 + 1.5 * math.sin(a), 1.5 - 1.5 * math.cos(a))
                              for a in (math.radians(d) for d in range(0, 91, 10))] + [(2.5, 4.0)]
    rangs = [[bm.verts.new((x, y, z)) for y, z in profil] for x in (-5.0, 5.0)]
    for j in range(len(profil) - 1):
        bm.faces.new((rangs[0][j], rangs[1][j], rangs[1][j + 1], rangs[0][j + 1]))
    sol = objet_maillage("Sol", bm, m["sol"], col)
    lisser(sol, 89)
    for nom, pos, energie, taille in (("Cle", (-1.2, -1.4, 1.6), 110, 1.2), ("Remplissage", (1.6, -0.9, 0.7), 30, 1.6),
                                      ("Contre", (0.6, 1.2, 1.4), 70, 0.8)):
        lum = bpy.data.lights.new(nom, "AREA")
        lum.energy = energie
        lum.size = taille
        o = bpy.data.objects.new(nom, lum)
        o.location = pos
        o.rotation_euler = (Vector((0, 0, 0.25)) - Vector(pos)).to_track_quat("-Z", "Y").to_euler()
        col.objects.link(o)
    cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    cam.data.lens = 85
    col.objects.link(cam)
    scene.camera = cam
    return sol, cam


def cadrer(cam, objets, direction=(-0.55, -1.0, 0.42), marge=1.3):
    bpy.context.view_layer.update()
    pts = [o.matrix_world @ Vector(c) for o in objets for c in o.bound_box]
    bas = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    haut = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    centre = (bas + haut) / 2
    rayon = (haut - bas).length / 2
    champ = 2 * math.atan(cam.data.sensor_width / (2 * cam.data.lens))
    d = Vector(direction).normalized()  # de l'objet vers la caméra
    cam.location = centre + d * (rayon * marge / math.tan(champ / 2))
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()


def poser_au_sol(objets, sol_z=0.0, decalage=Vector()):
    """Copie les objets (mêmes maillages) dans la scène d'images, posés sur le sol."""
    copies = []
    for o in objets:
        c = o.copy()
        bpy.context.scene.collection.objects.link(c)
        copies.append(c)
    bpy.context.view_layer.update()
    zmin = min((c.matrix_world @ Vector(v)).z for c in copies for v in c.bound_box)
    for c in copies:
        c.location += Vector((0, 0, sol_z - zmin)) + decalage
    bpy.context.view_layer.update()
    return copies


def rendre(scene, chemin, largeur, hauteur):
    scene.render.resolution_x = largeur
    scene.render.resolution_y = hauteur
    scene.render.resolution_percentage = 100
    scene.render.filepath = chemin
    bpy.ops.render.render(write_still=True)


def images(scene, objets, m, dossier, echantillons):
    col = collection("Studio")
    sol, cam = studio(scene, m, col, echantillons)
    for o in objets.values():
        o.hide_render = True
    buste = presentoir(m, col)
    buste.hide_render = True
    bpy.context.view_layer.update()
    tete_z = 0.5  # le centre de la tête du présentoir sur les images
    cases = []

    def montrer(liste):
        for o in bpy.context.scene.objects:
            if o.type == "MESH" and o not in (sol,):
                o.hide_render = o not in liste

    # 1. lunettes seules
    l = poser_au_sol([objets["SM_Lunettes_Soleil"]])
    montrer(l)
    cadrer(cam, l, (-0.6, -1.0, 0.35), 1.25)
    rendre(scene, os.path.join(dossier, "case_1_lunettes.png"), 700, 700)
    cases.append("case_1_lunettes.png")
    # 2. chaîne seule, dans sa forme portée
    ch = poser_au_sol([objets["SM_Chaine_Or"]])
    montrer(ch)
    cadrer(cam, ch, (-0.3, -1.0, 0.3), 1.2)
    rendre(scene, os.path.join(dossier, "case_2_chaine.png"), 700, 700)
    cases.append("case_2_chaine.png")
    # 3. agal posé au sol
    a = poser_au_sol([objets["SM_Agal"]])
    montrer(a)
    cadrer(cam, a, (-0.4, -1.0, 0.8), 1.2)
    rendre(scene, os.path.join(dossier, "case_3_agal.png"), 700, 700)
    cases.append("case_3_agal.png")
    # 4. casquette seule
    c = poser_au_sol([objets["SM_Casquette"]])
    montrer(c)
    cadrer(cam, c, (-0.8, -1.0, 0.45), 1.2)
    rendre(scene, os.path.join(dossier, "case_4_casquette.png"), 700, 700)
    cases.append("case_4_casquette.png")
    # 5. sacoche seule
    s = poser_au_sol([objets["SM_Sacoche"]])
    montrer(s)
    cadrer(cam, s, (-0.55, -1.0, 0.3), 1.25)
    rendre(scene, os.path.join(dossier, "case_5_sacoche.png"), 700, 700)
    cases.append("case_5_sacoche.png")
    # 6. ensemble porté : casquette, lunettes et chaîne sur le présentoir, agal et sacoche à côté
    buste.location = (0, 0, tete_z)
    portes = []
    for nom, pos in (("SM_Casquette", (0, 0.2, 2.6)), ("SM_Lunettes_Soleil", (0, -10.7, -0.6)),
                     ("SM_Chaine_Or", (0, 0.7, -22.0))):
        o = objets[nom].copy()
        scene.collection.objects.link(o)
        o.location = Vector(pos) * CM + Vector((0, 0, tete_z))
        if nom == "SM_Casquette":
            o.rotation_euler = (math.radians(-6), 0, 0)
        portes.append(o)
    cote = poser_au_sol([objets["SM_Agal"]], decalage=Vector((-0.34, -0.12, 0)))
    cote += poser_au_sol([objets["SM_Sacoche"]], decalage=Vector((0.33, -0.08, 0)))
    buste_bas = min((buste.matrix_world @ Vector(v)).z for v in buste.bound_box)
    for o in [buste] + portes:
        o.location.z -= buste_bas
    bpy.context.view_layer.update()
    montrer([buste] + portes + cote)
    cadrer(cam, [buste] + cote, (-0.3, -1.0, 0.22), 1.05)
    rendre(scene, os.path.join(dossier, "case_6_ensemble.png"), 700, 700)
    cases.append("case_6_ensemble.png")
    rendre(scene, os.path.join(dossier, "ensemble.png"), 1600, 1000)
    planche(dossier, cases, os.path.join(dossier, "planche_accessoires.png"))


def planche(dossier, cases, chemin):
    """Assemble les 6 cases en une seule image (3 colonnes, 2 rangées)."""
    import numpy as np
    imgs = [bpy.data.images.load(os.path.join(dossier, c)) for c in cases]
    w, h = imgs[0].size
    grand = np.ones((2 * h, 3 * w, 4), dtype=np.float32)
    for i, im in enumerate(imgs):
        px = np.array(im.pixels[:], dtype=np.float32).reshape(h, w, 4)
        ligne, colonne = 1 - i // 3, i % 3
        grand[ligne * h:(ligne + 1) * h, colonne * w:(colonne + 1) * w] = px
    sortie = bpy.data.images.new("Planche", 3 * w, 2 * h, alpha=False)
    sortie.colorspace_settings.name = imgs[0].colorspace_settings.name
    sortie.pixels.foreach_set(grand.ravel())
    sortie.filepath_raw = chemin
    sortie.file_format = "PNG"
    sortie.save()


# ---------------------------------------------------------------- export et vérification

def mesures(obj):
    pts = [obj.matrix_world @ v.co for v in obj.data.vertices]
    taille = [max(p[i] for p in pts) - min(p[i] for p in pts) for i in range(3)]
    tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
    return [round(t / CM, 2) for t in taille], tris


def exporter(obj, dossier):
    chemin = os.path.join(dossier, obj.name + ".fbx")
    with bpy.context.temp_override(selected_objects=[obj], active_object=obj):
        bpy.ops.export_scene.fbx(filepath=chemin, use_selection=True, object_types={"MESH"},
                                 apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                                 mesh_smooth_type="FACE", use_mesh_modifiers=True, add_leaf_bones=False,
                                 path_mode="AUTO")
    return chemin


def relire_fbx(chemin):
    """Réimporte un .fbx dans une scène vide et rend ses mesures (le .fbx doit garder la taille réelle)."""
    avant = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=chemin)
    nouveaux = [o for o in bpy.data.objects if o not in avant and o.type == "MESH"]
    resultat = mesures(nouveaux[0]) if len(nouveaux) == 1 else (None, None)
    for o in nouveaux:
        bpy.data.objects.remove(o)
    return len(nouveaux), resultat


def verifier(objets, fbx, dossier_apercu):
    lignes, erreurs = [], []
    lignes.append("Objet                 L x P x H (cm)            triangles  matieres  fbx relu")
    for nom, obj in objets.items():
        taille, tris = mesures(obj)
        att = ATTENDU[nom]
        for i, axe in enumerate("xyz"):
            lo, hi = att[axe]
            if not lo <= taille[i] <= hi:
                erreurs.append(f"{nom} : {axe} = {taille[i]} cm, attendu {lo} à {hi}")
        if tris > att["triangles"]:
            erreurs.append(f"{nom} : {tris} triangles, plafond {att['triangles']}")
        if not obj.data.uv_layers:
            erreurs.append(f"{nom} : pas de coordonnées de texture")
        n, (taille_fbx, tris_fbx) = relire_fbx(fbx[nom])
        if n != 1:
            erreurs.append(f"{nom} : le .fbx contient {n} maillages au lieu d'un")
        elif any(abs(a - b) > 0.05 * max(a, 1.0) for a, b in zip(taille, taille_fbx)):
            erreurs.append(f"{nom} : taille du .fbx {taille_fbx} au lieu de {taille}")
        mats = ", ".join(s.material.name for s in obj.material_slots if s.material)
        lignes.append(f"{nom:<21} {taille[0]:>6} x {taille[1]:>6} x {taille[2]:>6}   {tris:>9}  {mats}  "
                      f"{'ok' if n == 1 else 'NON'} {taille_fbx}")
    ch = objets["SM_Chaine_Or"]
    lignes.append(f"Chaîne : {ch['longueur_cm']} cm de tour, {ch['maillons']} maillons.")
    lignes.append("Erreurs : " + ("aucune" if not erreurs else str(len(erreurs))))
    lignes += ["  - " + e for e in erreurs]
    texte = "\n".join(lignes)
    print(texte)
    with open(os.path.join(dossier_apercu, "accessoires_rapport.txt"), "w", encoding="utf-8") as f:
        f.write(texte + "\n")
    return erreurs


def main():
    args = arguments()
    os.makedirs(args.sortie, exist_ok=True)
    os.makedirs(args.apercu, exist_ok=True)
    scene = scene_vide()
    m = matieres()
    col = collection("Accessoires")
    objets = {}
    for fabrique in (lunettes, chaine, agal, casquette, sacoche):
        obj = fabrique(m, col)
        uv_cube(obj)
        objets[obj.name] = obj
    fbx = {nom: exporter(obj, args.sortie) for nom, obj in objets.items()}
    erreurs = verifier(objets, fbx, args.apercu)
    bpy.context.preferences.filepaths.save_version = 0  # pas de copie .blend1 à chaque fabrication
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(args.sortie, "accessoires_bandits.blend"))
    if not args.sans_rendu:
        images(scene, objets, m, args.apercu, args.echantillons)
    print(f"Fichiers : {args.sortie}\nImages et rapport : {args.apercu}")
    if erreurs:
        sys.exit(1)


if __name__ == "__main__":
    main()
