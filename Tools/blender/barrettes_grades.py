"""T36 (24/12) : les barrettes dorées des 7 grades de police (choix du créateur), taillées sur l'épaule de la chemise.

1) dans l'éditeur : Tools/personnages_exporter_epaule.py (sort la chemise en pose de référence, sans la modifier)
2) blender.exe --background --factory-startup --python-exit-code 1 --python Tools/blender/barrettes_grades.py
Sortie : Saved/Claude/T36/barrettes/SM_Barrettes_1..7.fbx (épaule gauche, repère du personnage ; la droite est le miroir) et planche.png.
Dessin inventé : une barrette fine vaut 1, une large vaut 4. Gardien 1 fine ... Lieutenant 3 ; Capitaine 1 large ; Divisionnaire 1 large et 3 fines.
"""
import math
import os

import bpy
import bmesh
from mathutils import Vector
from mathutils.bvhtree import BVHTree

D = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../Saved/Claude/T36/barrettes").replace("\\", "/") + "/"
CENTRE = Vector((0.251, 0.022, 1.4613))
PENTE = math.radians(40)
U = Vector((math.cos(PENTE), 0, -math.sin(PENTE)))  # du cou vers la main
V = Vector((0, 1, 0))
N = Vector((math.sin(PENTE), 0, math.cos(PENTE)))
LONG, LARGE = 0.084, 0.062     # la patte de tissu
FINE, GROSSE, ECART = 0.0085, 0.021, 0.0065

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=D + "SKM_Police_Shirt_Blue.fbx")
chemise = next(o for o in bpy.data.objects if o.type == "MESH")
bm = bmesh.new()
bm.from_mesh(chemise.data)
bm.transform(chemise.matrix_world)
arbre = BVHTree.FromBMesh(bm)


def hauteur(u, v):
    """Hauteur du tissu au-dessus du plan de la patte, lissée : les plis de la manche ne passent pas dans le métal"""
    t = []
    for a in range(-2, 3):
        for b in range(-2, 3):
            p = CENTRE + U * (u + a * 0.007) + V * (v + b * 0.007)
            c, *_ = arbre.ray_cast(p + N * 0.06, -N, 0.12)
            if c:
                t.append((c - CENTRE).dot(N))
    t.sort()
    return sum(t[len(t) // 3:]) / len(t[len(t) // 3:])


def plaque(bm2, u0, u1, large, bas, haut, bord, matiere, nu, nv=14):
    """Une plaque bombée qui suit l'épaule, aux arêtes adoucies"""
    def pt(i, j, dessus):
        x, y = -1 + 2 * i / nu, -1 + 2 * j / nv
        # coins ronds
        demi_u, demi_v = (u1 - u0) / 2, large / 2
        u, v = x * demi_u, y * demi_v
        r = min(demi_u, demi_v) * 0.45
        du, dv = abs(u) - (demi_u - r), abs(v) - (demi_v - r)
        if du > 0 and dv > 0 and math.hypot(du, dv) > r:
            k = r / math.hypot(du, dv)
            u = math.copysign(demi_u - r + du * k, u)
            v = math.copysign(demi_v - r + dv * k, v)
        d = min(demi_u - abs(u), demi_v - abs(v))
        h = bas if not dessus else bas + (haut - bas) * (0.35 + 0.65 * math.sin(min(1.0, d / bord) * math.pi / 2))
        uu = (u0 + u1) / 2 + u
        return CENTRE + U * uu + V * v + N * (hauteur(uu, v) + h)
    g = [[[bm2.verts.new(pt(i, j, k)) for j in range(nv + 1)] for i in range(nu + 1)] for k in (0, 1)]
    f = []
    for i in range(nu):
        for j in range(nv):
            f.append((g[1][i][j], g[1][i + 1][j], g[1][i + 1][j + 1], g[1][i][j + 1]))
    for i in range(nu):
        f.append((g[0][i][0], g[0][i + 1][0], g[1][i + 1][0], g[1][i][0]))
        f.append((g[0][i + 1][nv], g[0][i][nv], g[1][i][nv], g[1][i + 1][nv]))
    for j in range(nv):
        f.append((g[0][0][j + 1], g[0][0][j], g[1][0][j], g[1][0][j + 1]))
        f.append((g[0][nu][j], g[0][nu][j + 1], g[1][nu][j + 1], g[1][nu][j]))
    for s in f:
        q = bm2.faces.new(s)
        q.material_index = matiere
        q.smooth = True


def matiere(nom, couleur, metal, rugueux):
    m = bpy.data.materials.new(nom)
    m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*couleur, 1)
    p.inputs["Metallic"].default_value = metal
    p.inputs["Roughness"].default_value = rugueux
    return m


TISSU, OR = matiere("Tissu", (0.008, 0.012, 0.03), 0, 0.85), matiere("Or", (0.95, 0.55, 0.08), 0.6, 0.32)
grades = []
for g in range(1, 8):
    bm2 = bmesh.new()
    plaque(bm2, -LONG / 2, LONG / 2, LARGE, -0.006, 0.0045, 0.005, 0, 14)
    barres = ([GROSSE] if g >= 4 else []) + [FINE] * (g % 4)
    total = sum(barres) + ECART * (len(barres) - 1)
    u = -total / 2
    for b in barres:
        plaque(bm2, u, u + b, LARGE * 0.8, 0.002, 0.0085, 0.0035, 1, 6 if b == FINE else 8)
        u += b + ECART
    bmesh.ops.recalc_face_normals(bm2, faces=bm2.faces)
    me = bpy.data.meshes.new("SM_Barrettes_%d" % g)
    bm2.to_mesh(me)
    me.materials.append(TISSU)
    me.materials.append(OR)
    # les deux emplacements existent toujours, dans le même ordre
    o = bpy.data.objects.new(me.name, me)
    bpy.context.collection.objects.link(o)
    grades.append(o)
    dehors = sum(1 for q in me.polygons if q.normal.dot(N) > 0.3)
    c = [v.co for v in me.vertices]
    print("GRADE", g, "triangles", sum(len(q.vertices) - 2 for q in me.polygons), "vers le haut", dehors,
          [(round(min(p[i] for p in c) * 100, 1), round(max(p[i] for p in c) * 100, 1)) for i in range(3)])
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=D + me.name + ".fbx", use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE",
                             add_leaf_bones=False, bake_anim=False, axis_forward="-Y", axis_up="Z")

# planche : chaque grade sur sa manche, vu de trois quarts dos
chemise.data.materials.clear()
chemise.data.materials.append(matiere("Bleu", (0.09, 0.2, 0.5), 0, 0.9))
s = bpy.context.scene
s.render.engine = "BLENDER_EEVEE_NEXT" if "BLENDER_EEVEE_NEXT" in {e.identifier for e in s.render.bl_rna.properties["engine"].enum_items} else "BLENDER_EEVEE"
s.render.resolution_x, s.render.resolution_y = 480, 420
w = bpy.data.worlds.new("M")
s.world = w
w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (0.5, 0.55, 0.65, 1)
l = bpy.data.objects.new("S", bpy.data.lights.new("S", "SUN"))
l.data.energy = 3
l.rotation_euler = (math.radians(-35), math.radians(25), 0)
s.collection.objects.link(l)
cam = bpy.data.objects.new("C", bpy.data.cameras.new("C"))
s.collection.objects.link(cam)
s.camera = cam
cam.data.lens = 60
cam.location = CENTRE + Vector((0.28, 0.42, 0.34))
cam.rotation_euler = (CENTRE - cam.location).to_track_quat("-Z", "Y").to_euler()
for i, o in enumerate(grades):
    for x in grades:
        x.hide_render = x is not o
    s.render.filepath = D + "vue_%d.png" % (i + 1)
    bpy.ops.render.render(write_still=True)
