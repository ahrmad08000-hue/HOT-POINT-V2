# -*- coding: utf-8 -*-
"""Mesure (sans rien changer) des faces tournées vers l'intérieur d'une voiture, par le test des deux rayons de alleger.py (étape 4b).
Ordre du chef du 30/11 : passer ce test sur toutes les voitures avant l'allègement des textures.

  blender -b --factory-startup --python Tools/voitures_3d/blender/mesurer_envers.py -- <liste.json> <sortie.json>

liste.json : [{"nom": "Kestrane_Verdict", "glb": ".../Kestrane_Verdict_UE.glb"}, ...]
Pour chaque face (hors roues, pneus, intérieur, volant) : un rayon tiré du côté de sa normale, un de l'autre, contre toute la voiture.
« À l'envers » = seul l'envers voit le dehors (la face qu'alleger.py 4b retourne). Résultat par côté (gauche / droite, d'après le sens de
marche donné par les phares) : % des faces et % de l'aire, plus les morceaux les plus touchés.
"""
import json
import sys

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

args = sys.argv[sys.argv.index("--") + 1:]
liste = json.load(open(args[0], encoding="utf-8"))
EXCLUS = ("ROUE", "WHEEL", "TIRE", "TYRE", "PNEU", "INTERIEUR", "INTERIOR", "VOLANT", "STEERING", "SEAT", "ETRIER")


def exclu(o):
    n = o.name.upper()
    return any(e in n for e in EXCLUS)


def mesurer(nom, glb, fiche=None):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=glb)
    objs = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if fiche:  # un *_UE.glb a chaque morceau ramené à l'origine : on le remet à son pivot (pivot_m de la fiche), comme le fait le jeu
        piv = {k: v["pivot_m"] for k, v in json.load(open(fiche, encoding="utf-8"))["morceaux"].items()}
        for o in bpy.context.scene.objects:
            if o.parent is None and o.name.split(".")[0] in piv:
                o.location = Vector(piv[o.name.split(".")[0]])
        bpy.context.view_layer.update()
    sommets, polys = [], []
    for o in objs:
        mw = o.matrix_world
        b = len(sommets)
        sommets += [mw @ v.co for v in o.data.vertices]
        polys += [[b + i for i in p.vertices] for p in o.data.polygons]
    arbre = BVHTree.FromPolygons(sommets, polys)
    xs = [v.x for v in sommets]
    ys = [v.y for v in sommets]
    # axe de la longueur = l'axe horizontal le plus long ; l'avant = le bout où sont les phares (morceau PHARES ou matière Light_Front)
    long_x = (max(xs) - min(xs)) >= (max(ys) - min(ys))
    centre = Vector(((max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2, 0))
    av = []
    for o in objs:
        mats = " ".join(s.material.name for s in o.material_slots if s.material).upper()
        if o.name.upper().startswith("PHARES") or "LIGHT_FRONT" in mats:
            av += [o.matrix_world @ Vector(c) for c in o.bound_box]
    signe_avant = 0
    if av:
        m = sum(av, Vector()) / len(av)
        d = (m.x - centre.x) if long_x else (m.y - centre.y)
        signe_avant = 1 if d > 0 else -1
    avant = Vector((signe_avant, 0, 0)) if long_x else Vector((0, signe_avant, 0))
    gauche_dir = Vector((0, 0, 1)).cross(avant)  # repère direct, Z en haut : gauche = haut x avant
    cotes = {"gauche": [0, 0, 0.0, 0.0, 0, 0.0], "droite": [0, 0, 0.0, 0.0, 0, 0.0]}  # faces, à l'envers, aire, aire à l'envers, doublées
    morceaux = {}
    for o in objs:
        if exclu(o):
            continue
        mw = o.matrix_world
        m3 = mw.to_3x3()
        bm = bmesh.new()
        bm.from_mesh(o.data)
        for f in bm.faces:
            n = (m3 @ f.normal)
            if n.length < 1e-9:
                continue
            n.normalize()
            c = mw @ f.calc_center_median()
            a = f.calc_area()
            if signe_avant:
                cote = "gauche" if (c - centre).dot(gauche_dir) > 0 else "droite"
            else:
                cote = "gauche" if ((c.y - centre.y) if long_x else (c.x - centre.x)) > 0 else "droite"
            coup = arbre.ray_cast(c + n * 0.002, n, 20.0)
            devant = coup[0] is None
            derriere = arbre.ray_cast(c - n * 0.002, -n, 20.0)[0] is None
            t = cotes[cote]
            t[0] += 1
            t[2] += a
            if derriere and not devant:
                # face doublée : juste derrière elle (moins de 1 cm), une jumelle tournée vers le dehors ; c'est elle qu'on voit, rien à corriger
                if (coup[3] < 0.01 and coup[1].dot(n) < -0.5) or any(nn.dot(n) < -0.9 for (_, nn, _, _) in arbre.find_nearest_range(c, 0.001)):
                    t[4] += 1
                    t[5] += a
                    continue
                t[1] += 1
                t[3] += a
                morceaux[o.name] = morceaux.get(o.name, 0.0) + a
        bm.free()
    res = {"nom": nom, "glb": glb, "sens_connu": bool(signe_avant)}
    for k, (nf, ne, aire, ae, nd, ad) in cotes.items():
        res[k] = {"faces": nf, "envers": ne, "pc_faces": round(100.0 * ne / max(1, nf), 2), "aire_m2": round(aire, 3),
                  "aire_envers_m2": round(ae, 3), "pc_aire": round(100.0 * ae / max(1e-9, aire), 2),
                  "doublees": nd, "aire_doublees_m2": round(ad, 3)}
    res["morceaux"] = {k: round(v, 3) for k, v in sorted(morceaux.items(), key=lambda kv: -kv[1])[:5]}
    return res


resultats = []
for e in liste:
    try:
        r = mesurer(e["nom"], e["glb"], e.get("fiche"))
    except Exception as ex:  # une voiture illisible ne bloque pas les autres
        r = {"nom": e["nom"], "glb": e["glb"], "erreur": str(ex)}
    resultats.append(r)
    g, d = r.get("gauche", {}), r.get("droite", {})
    print(f"ENVERS {r['nom']:22} G {g.get('pc_faces')}% faces {g.get('pc_aire')}% aire | D {d.get('pc_faces')}% faces {d.get('pc_aire')}% aire"
          f" {r.get('erreur', '')}", flush=True)
    json.dump(resultats, open(args[1], "w", encoding="utf-8"), ensure_ascii=False, indent=1)
