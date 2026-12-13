# -*- coding: utf-8 -*-
"""Reconstruction de la tôle d'une voiture (fiche TC1, créateur 03/12 22 h 50 : « oui, reconstruis » ; méthode écrite dans la fiche).

  blender -b --factory-startup --python Tools/voitures_3d/blender/reconstruire_tole.py -- <config.json>

config.json : {"entree": ".../propres/<Nom>/<Nom>.glb", "fiche": ".../propres/<Nom>/<Nom>.json", "sortie": ".../propres/<Nom>_tole/<Nom>.glb",
               "morceaux": ["CAISSE", ...], "epaisseur_m": 0.008, "voxel_m": 0.004, "taubin": [0.5, -0.53, 60], "tri_par_m2": 20000}

Pour chaque morceau listé : ses faces de peinture (matières de caisse de la fiche) sont refaites — soudure, sens des faces accordé, épaisseur
centrée, remaillage par voxels (surface fermée, régulière, sans fente), lissage de Taubin (facettes effacées, forme gardée), réduction ; ses
autres faces (grilles, ouïes, joints) restent telles quelles. Noms, pivots, matières, autres morceaux : inchangés. Sortie : un .glb « propre »,
entrée de fidele.py.
"""
import json
import os
import sys
import time

import bmesh
import bpy
import numpy as np

cfg = json.load(open(sys.argv[sys.argv.index("--") + 1], encoding="utf-8"))


def base(nom):
    return nom.split(".")[0]


def taubin(me, lam, mu, passes):
    """Lissage de Taubin d'un maillage soudé (sortie du remaillage) ; aucun point fixe : la surface est fermée."""
    n = len(me.vertices)
    co = np.empty(n * 3)
    me.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    ed = np.empty(len(me.edges) * 2, dtype=np.int64)
    me.edges.foreach_get("vertices", ed)
    a, b = ed[0::2], ed[1::2]
    deg = np.bincount(a, minlength=n) + np.bincount(b, minlength=n)
    deg = np.maximum(deg, 1).astype(np.float64)
    for _ in range(passes):
        for f in (lam, mu):
            S = np.empty_like(co)
            for k in range(3):
                S[:, k] = np.bincount(a, weights=co[b, k], minlength=n) + np.bincount(b, weights=co[a, k], minlength=n)
            co += f * (S / deg[:, None] - co)
    me.vertices.foreach_set("co", co.ravel())
    me.update()


def appliquer(obj, mod):
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier=mod.name)


def main():
    t0 = time.time()
    fiche = json.load(open(cfg["fiche"], encoding="utf-8"))
    caisse = set(fiche.get("matieres_caisse", [])) | {c.replace(".", "_") for c in fiche.get("matieres_caisse", [])}
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=cfg["entree"])
    lam, mu, passes = cfg.get("taubin", [0.5, -0.53, 60])
    rapport = {}
    for o in sorted([o for o in bpy.data.objects if o.type == "MESH"], key=lambda o: o.name):
        nom = base(o.name)
        if nom not in cfg["morceaux"]:
            continue
        if o.data.users > 1:
            o.data = o.data.copy()
        mats = [s.material for s in o.material_slots]
        est_p = [bool(m and (m.name in caisse or m.name.replace(".", "_") in caisse)) for m in mats]
        if not any(est_p):
            continue
        i_peint = est_p.index(True)
        # 1. la tôle à part (objet temporaire, même pivot)
        tole = o.copy()
        tole.data = o.data.copy()
        bpy.context.scene.collection.objects.link(tole)
        bm = bmesh.new()
        bm.from_mesh(tole.data)
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if not (f.material_index < len(est_p) and est_p[f.material_index])], context="FACES")
        aire = sum(f.calc_area() for f in bm.faces)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)   # sens accordé par îlot : l'épaisseur part du même côté partout
        bm.to_mesh(tole.data)
        bm.free()
        tole.modifiers.clear()
        # 2. épaisseur centrée, remaillage par voxels
        s = tole.modifiers.new("ep", "SOLIDIFY")
        s.thickness = cfg.get("epaisseur_m", 0.008)
        s.offset = 0.0
        s.use_even_offset = False   # « régulière » : pointes aux plis forts (dents de scie vues le 03/12, toit)
        appliquer(tole, s)
        r = tole.modifiers.new("vox", "REMESH")
        r.mode = "VOXEL"
        r.voxel_size = cfg.get("voxel_m", 0.004)
        r.adaptivity = 0.0
        appliquer(tole, r)
        n_vox = len(tole.data.polygons)
        # 3. lissage ; 4. réduction
        taubin(tole.data, lam, mu, passes)
        cible = max(4000, int(cfg.get("tri_par_m2", 20000) * aire))
        tris = sum(len(p.vertices) - 2 for p in tole.data.polygons)
        if tris > cible:
            d = tole.modifiers.new("red", "DECIMATE")
            d.ratio = cible / tris
            appliquer(tole, d)
        # 5. retour dans le morceau : ses faces non peintes + la tôle neuve (matière de peinture d'origine)
        bm = bmesh.new()
        bm.from_mesh(o.data)
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.material_index < len(est_p) and est_p[f.material_index]], context="FACES")
        bm.to_mesh(o.data)
        bm.free()
        for p in tole.data.polygons:
            p.material_index = i_peint
        tole.data.materials.clear()
        for m in mats:
            tole.data.materials.append(m)
        bpy.ops.object.select_all(action="DESELECT")
        o.select_set(True)
        tole.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.join()
        o.data.shade_smooth()
        rapport[nom] = {"aire_m2": round(aire, 2), "voxels_faces": n_vox, "triangles_tole": sum(len(p.vertices) - 2 for p in o.data.polygons
                                                                                              if p.material_index == i_peint)}
        print("TOLE", nom, rapport[nom], flush=True)
    # inscriptions « POLICE » : la porte reconstruite a pris la moitié de son épaisseur vers le dehors ; l'inscription avance d'autant (+ 2 mm)
    from mathutils import Vector
    for o in bpy.data.objects:
        if o.type == "MESH" and base(o.name).startswith("INSCRIPTION"):
            centre_y = sum((o.matrix_world @ v.co).y for v in o.data.vertices) / max(1, len(o.data.vertices))
            pas = o.matrix_world.inverted().to_3x3() @ Vector((0.0, cfg.get("avance_inscription_m", 0.006) * (1 if centre_y > 0 else -1), 0.0))
            for v in o.data.vertices:
                v.co += pas
            rapport[base(o.name)] = {"avance_m": cfg.get("avance_inscription_m", 0.006)}
    sortie = cfg["sortie"]
    os.makedirs(os.path.dirname(sortie), exist_ok=True)
    bpy.ops.export_scene.gltf(filepath=sortie, export_format="GLB", export_apply=True, export_yup=True)
    json.dump(rapport, open(os.path.splitext(sortie)[0] + "_tole.json", "w", encoding="utf-8"), indent=1, ensure_ascii=False)
    print(f"RECONSTRUIT {len(rapport)} morceaux, {int(time.time() - t0)} s", flush=True)


main()
