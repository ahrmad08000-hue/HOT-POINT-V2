"""Retire une tôle en double sous un kit (fiche TC1, 09/12 : escalier du pare-chocs avant de Rebond et Frisson).

Cause mesurée : le pare-chocs d'origine (PARECHOC_AV) et celui du kit (KIT_PARECHOC_AV) sont presque confondus (Rebond 0,75 m², Frisson
0,59 m² à moins de 6 mm ; Alibi, propre : 0) ; les deux tôles se disputent l'affichage, d'où les plaques en escalier.
Règle : le kit est la forme voulue ; une face de la pièce d'origine dont le centre et tous les coins sont à moins de `dist` du kit est
retirée. Le reste de la pièce (ce que le kit ne couvre pas) est gardé.
Opération : {"retirer": "PARECHOC_AV", "sous": "KIT_PARECHOC_AV", "dist": 0.006}.
"""
import bmesh
from mathutils.bvhtree import BVHTree


def retirer(objs, op, base=lambda n: n):
    a = next(o for o in objs if base(o.name) == op["retirer"])
    k = next(o for o in objs if base(o.name) == op["sous"])
    kw = k.matrix_world
    arbre = BVHTree.FromPolygons([kw @ v.co for v in k.data.vertices], [list(p.vertices) for p in k.data.polygons])
    d = op.get("dist", 0.006)
    mw = a.matrix_world
    bm = bmesh.new()
    bm.from_mesh(a.data)

    def colle(w):
        r = arbre.find_nearest(w)
        return r[0] is not None and r[3] < d

    faces = [f for f in bm.faces if colle(mw @ f.calc_center_median()) and all(colle(mw @ v.co) for v in f.verts)]
    aire = sum(f.calc_area() for f in faces)
    n0 = len(bm.faces)
    bmesh.ops.delete(bm, geom=faces, context="FACES")
    bm.to_mesh(a.data)
    bm.free()
    a.data.update()
    return {"piece": op["retirer"], "sous": op["sous"], "faces_retirees": len(faces), "sur": n0, "aire_cm2": round(aire * 1e4, 1)}
