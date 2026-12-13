"""Efface un relief de marque moulé dans une tôle (fiche TC1, 09/12 : nom de modèle à l'arrière de la Vigie, insigne de la Fauve).

Le relief n'est pas un morceau à part : il est dans la tôle (pare-chocs, caisse). Méthode (une seule, mesurée sur les deux voitures) :
  1. zone « dedans » (boîte monde, en m, mesurée sur les flancs des lettres) et anneau de tôle autour (marge) ;
  2. surface lisse z = f(u, v) de degré 2 dans le repère local de la tôle (axes principaux des points), ajustée sur l'anneau seul :
     les points du relief n'y entrent pas (sinon le disque de l'insigne fait une bosse, essai du 09/12) ;
  3. chaque point du dedans est ramené sur la surface ; topologie inchangée (les flancs aplatis deviennent des faces nulles, invisibles ;
     les souder ouvrait des arêtes : contrôle rouge du 09/12) ;
  4. normales de la zone = normales de la surface, tournées vers le dehors (sinon l'ombrage d'origine redessine les lettres).
Zone : {"piece": "PARECHOC_AR", "cote": "ar"|"av", "y": [y0, y1], "z": [z0, z1], "marge": 0.012}.

Essai seul : blender -b --factory-startup --python effacer_relief.py -- entree.glb zones.json rendu.png
"""
import json
import math
import sys

import bpy
import numpy as np
from mathutils import Vector


def _termes(a, b):
    return [1.0, a, b, a * a, a * b, b * b]


def _derivees(a, b):
    return [0.0, 1.0, 0.0, 2 * a, b, 0.0], [0.0, 0.0, 1.0, 0.0, a, 2 * b]


def effacer(objs, zone, base=lambda n: n):
    sens = -1.0 if zone.get("cote", "ar") == "ar" else 1.0
    xs = [(o.matrix_world @ Vector(c)).x for o in objs for c in o.bound_box]
    bord = min(xs) if sens < 0 else max(xs)
    o = next(x for x in objs if base(x.name) == zone["piece"])
    mw = o.matrix_world
    inv = mw.inverted()
    m = zone.get("marge", 0.012)
    y0, y1 = zone["y"]
    z0, z1 = zone["z"]

    def pres(w):
        return (w.x - bord) * sens > -0.3

    def dedans(w):
        return pres(w) and y0 < w.y < y1 and z0 < w.z < z1

    def zone_ext(w):
        return pres(w) and y0 - m < w.y < y1 + m and z0 - m < w.z < z1 + m

    me = o.data
    W = [mw @ v.co for v in me.vertices]
    ext = [i for i, w in enumerate(W) if zone_ext(w)]
    anneau = [i for i in ext if not dedans(W[i])]
    ded = [i for i in ext if dedans(W[i])]
    P = np.array([tuple(W[i]) for i in anneau])
    c0 = P.mean(axis=0)
    vecs = np.linalg.eigh((P - c0).T @ (P - c0))[1]
    nrm, u, v = vecs[:, 0], vecs[:, 2], vecs[:, 1]

    def loc(w):
        d = np.array(tuple(w)) - c0
        return float(d @ u), float(d @ v), float(d @ nrm)

    L = {i: loc(W[i]) for i in ext}
    garde = list(anneau)
    for _ in range(6):   # une arête vive de l'anneau (bord de panneau) ne doit pas tirer la surface
        A = np.array([_termes(*L[i][:2]) for i in garde])
        coef = np.linalg.lstsq(A, np.array([L[i][2] for i in garde]), rcond=None)[0]
        ecarts = {i: L[i][2] - float(np.dot(_termes(*L[i][:2]), coef)) for i in anneau}
        garde = [i for i in anneau if abs(ecarts[i]) < 0.0008] or garde
    reste_anneau = max(abs(ecarts[i]) for i in garde)
    relief = max(abs(L[i][2] - float(np.dot(_termes(*L[i][:2]), coef))) for i in ded) if ded else 0.0
    for i in ded:
        a, b, _ = L[i]
        h = float(np.dot(_termes(a, b), coef))
        me.vertices[i].co = inv @ Vector((c0 + a * u + b * v + h * nrm).tolist())
    me.update()
    # 10/12 : l'insigne de la Fauve restait dessiné, aplati, par sa couleur cuite dans les sommets (photo du jeu) : la zone prend la
    # couleur (médiane) et la matière (la plus fréquente) de l'anneau de tôle autour
    sd, sa = set(ded), set(anneau)
    couleurs = 0
    for ca in me.color_attributes:
        if ca.domain == "POINT":
            idx = {i: [i] for i in sd}
            ref = [i for i in sa]
            val = lambda i: ca.data[i].color
        else:   # CORNER
            idx = {}
            for lp in me.loops:
                if lp.vertex_index in sd:
                    idx.setdefault(lp.vertex_index, []).append(lp.index)
            ref = [lp.index for lp in me.loops if lp.vertex_index in sa]
            val = lambda i: ca.data[i].color
        if not ref:
            continue
        med = np.median(np.array([tuple(val(i)) for i in ref]), axis=0)
        for lst in idx.values():
            for i in lst:
                ca.data[i].color = tuple(med)
                couleurs += 1
    from collections import Counter
    mats = Counter(p.material_index for p in me.polygons if all(v in sa for v in p.vertices))
    faces_mat = 0
    if mats:
        m0 = mats.most_common(1)[0][0]
        for p in me.polygons:
            if all(v in sd or v in sa for v in p.vertices) and any(v in sd for v in p.vertices) and p.material_index != m0:
                p.material_index = m0
                faces_mat += 1
    me.update()
    nv0 = nv1 = len(me.vertices)   # topologie inchangée : souder les flancs aplatis ouvrait 157 arêtes (contrôle rouge, 09/12)
    rot_w = mw.to_3x3()
    rot_l = inv.to_3x3()
    normales, changes = [], 0
    for lp, cn in zip(me.loops, me.corner_normals):
        w = mw @ me.vertices[lp.vertex_index].co
        if zone_ext(w):
            a, b, _ = loc(w)
            da, db = _derivees(a, b)
            nw = Vector((nrm - float(np.dot(da, coef)) * u - float(np.dot(db, coef)) * v).tolist()).normalized()
            nl = (rot_l @ nw).normalized()
            if (rot_w @ nl).x * sens < 0:
                nl = -nl
            normales.append(nl)
            changes += 1
        else:
            normales.append(Vector(cn.vector))
    me.normals_split_custom_set(normales)
    me.update()
    return {"piece": zone["piece"], "points_ramenes": len(ded), "relief_max_mm": round(relief * 1000, 1),
            "anneau_ecart_mm": round(reste_anneau * 1000, 2), "points_soudes": nv0 - nv1, "coins_normales": changes, "couleurs_reprises": couleurs, "faces_matiere": faces_mat}


if __name__ == "__main__":
    entree, zones_f, rendu = sys.argv[sys.argv.index("--") + 1:][:3]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=entree)
    objs = [o for o in bpy.data.objects if o.type == "MESH"]
    zones = json.load(open(zones_f, encoding="utf-8"))
    for z in zones:
        print("EFFACER", effacer(objs, z), flush=True)
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.display.shading.light = "MATCAP"
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    sc.collection.objects.link(cam)
    sc.camera = cam
    z = zones[0]
    xs = [(o.matrix_world @ Vector(c)).x for o in objs for c in o.bound_box]
    ar = z.get("cote", "ar") == "ar"
    cam.location = ((min(xs) - 1.2) if ar else (max(xs) + 1.2), sum(z["y"]) / 2, sum(z["z"]) / 2 + 0.15)
    cam.rotation_euler = (math.radians(83), 0, math.radians(-90 if ar else 90))
    cam.data.lens = 60
    sc.render.resolution_x, sc.render.resolution_y = 1400, 700
    sc.render.filepath = rendu
    bpy.ops.render.render(write_still=True)
