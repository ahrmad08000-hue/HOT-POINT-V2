"""TG7 (27/12) : plaque d'égout en fonte à relief et reprise d'enrobé rectangulaire (référence : vraies chaussées ; la reprise d'avant était un
octogone, vu en photo comme une tache). blender.exe -b --factory-startup --python Tools/ville_neuve/blender/details_sol.py
Sorties : Saved/Claude/TG7/fbx_sol/SM_VN_Detail_Plaque.fbx et _Rustine.fbx (mêmes noms, mêmes pivots : importer_details.py)."""
import math
import os
import random

import bpy

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
D = os.path.join(R, "Saved", "Claude", "TG7", "fbx_sol")
os.makedirs(D, exist_ok=True)
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)


def exporter(nom, V, F, matiere):
    me = bpy.data.meshes.new(nom)
    me.from_pydata(V, [], F)
    uv = me.uv_layers.new(name="UV")
    for lo in me.loops:
        uv.data[lo.index].uv = V[lo.vertex_index][:2]
    me.materials.append(bpy.data.materials.new(matiere))
    me.update()
    ob = bpy.data.objects.new(nom, me)
    bpy.context.scene.collection.objects.link(ob)
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(D, nom + ".fbx"), use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_NONE", mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False, axis_forward="-Y", axis_up="Z")
    print("[details]", nom, len(F), "faces")


V, F, n = [], [], 40


def anneau(r0, z0, r1, z1):
    b = len(V)
    for r, z in ((r0, z0), (r1, z1)):
        V.extend((r * math.cos(2 * math.pi * k / n), r * math.sin(2 * math.pi * k / n), z) for k in range(n))
    F.extend((b + k, b + (k + 1) % n, b + n + (k + 1) % n, b + n + k) if r0 > r1 else (b + k, b + n + k, b + n + (k + 1) % n, b + (k + 1) % n) for k in range(n))


anneau(0.43, 0.000, 0.425, 0.007)       # cadre
anneau(0.425, 0.007, 0.365, 0.007)
anneau(0.365, 0.007, 0.360, -0.003)     # fente
anneau(0.360, -0.003, 0.345, -0.003)
anneau(0.345, -0.003, 0.340, 0.005)
b = len(V)
V += [(0.340 * math.cos(2 * math.pi * k / n), 0.340 * math.sin(2 * math.pi * k / n), 0.005) for k in range(n)]
F.append(tuple(range(b, b + n)))
for i in range(-7, 8):                  # pavés antidérapants, en quinconce
    for j in range(-7, 8):
        x, y = i * 0.046 + (0.023 if j % 2 else 0), j * 0.046
        if math.hypot(x, y) > 0.305 or abs(x) < 0.05 and abs(y) < 0.05:
            continue
        b, a, h = len(V), 0.0155, 0.0115
        V += [(x - a, y - a, 0.005), (x + a, y - a, 0.005), (x + a, y + a, 0.005), (x - a, y + a, 0.005)]
        a *= 0.72
        V += [(x - a, y - a, h), (x + a, y - a, h), (x + a, y + a, h), (x - a, y + a, h)]
        F += [(b + 4, b + 5, b + 6, b + 7)] + [(b + k, b + (k + 1) % 4, b + 4 + (k + 1) % 4, b + 4 + k) for k in range(4)]
exporter("SM_VN_Detail_Plaque", V, F, "VN_Fonte")

rng, P = random.Random(4), []
L, l = 1.45, 0.78
for (x0, y0), (x1, y1), m in (((-L, -l), (L, -l), 16), ((L, -l), (L, l), 9), ((L, l), (-L, l), 16), ((-L, l), (-L, -l), 9)):
    P += [(x0 + (x1 - x0) * k / m + rng.uniform(-0.010, 0.010), y0 + (y1 - y0) * k / m + rng.uniform(-0.010, 0.010), 0.0) for k in range(m)]
exporter("SM_VN_Detail_Rustine", P, [tuple(range(len(P)))], "VN_Rustine")
