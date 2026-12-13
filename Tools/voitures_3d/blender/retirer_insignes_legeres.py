"""Insignes des légères : zones tirées des pixels de la vue de face (ortho 700x600), effacées sur <Nom>_Caisse.glb (copie _avant_insigne gardée), rendu de contrôle."""
import os, shutil, sys, bpy
from mathutils import Vector

racine = r"D:\Hot Point\HotPoint"
sys.path.insert(0, racine + r"\Tools\voitures_3d\blender")
import effacer_relief

out = os.path.join(racine, "Saved", "Claude", "TC1", "fideles")
# nom : (x0, x1, y0, y1) en pixels de la vue de face
PX = {"Volute_Bille": (324, 374, 311, 357), "Embrun_Boitier": (324, 377, 313, 367),
      "Garrick_Prelat": (324, 376, 335, 384), "Embrun_Caravelle": (324, 376, 331, 372)}
for nom, (x0, x1, p0, p1) in PX.items():
    chemin = rf"{racine}\Saved\Claude\TC1\fideles\{nom}\{nom}_Caisse.glb"
    garde = chemin.replace(".glb", "_avant_insigne.glb")
    if not os.path.exists(garde):
        shutil.copy2(chemin, garde)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=garde)
    objs = [o for o in bpy.data.objects if o.type == "MESH"]
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    mn = Vector([min(p[i] for p in pts) for i in range(3)])
    mx = Vector([max(p[i] for p in pts) for i in range(3)])
    s = (mx.y - mn.y) * 1.1 / 700
    cz = (mn.z + mx.z) / 2
    demi = max(350 - x0, x1 - 350) * s
    z0, z1 = cz + (300 - p1) * s, cz + (300 - p0) * s
    import bmesh
    o = objs[0]
    mw = o.matrix_world
    bm = bmesh.new()
    bm.from_mesh(o.data)
    # îlots par position (les coins sont dédoublés par le glTF)
    cle = lambda v: tuple(round(c, 4) for c in v.co)
    parent = {}
    def tr(a):
        while parent.setdefault(a, a) != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a
    for f in bm.faces:
        k = [cle(v) for v in f.verts]
        for q in k[1:]:
            parent[tr(q)] = tr(k[0])
    iles = {}
    for f in bm.faces:
        iles.setdefault(tr(cle(f.verts[0])), []).append(f)
    jeter, n = [], 0
    for fs in iles.values():
        W = [mw @ v.co for f in fs for v in f.verts]
        if (min(w.x for w in W) > mx.x - 0.35 and all(abs(w.y) < demi * 1.15 for w in W)
                and min(w.z for w in W) > z0 - 0.02 and max(w.z for w in W) < z1 + 0.02):
            jeter += fs
            n += 1
    bmesh.ops.delete(bm, geom=jeter, context="FACES")
    bm.to_mesh(o.data)
    bm.free()
    print("INSIGNE", nom, "ilots", n, "faces", len(jeter), flush=True)
    bpy.ops.export_scene.gltf(filepath=chemin, export_format="GLB")
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.display.shading.light = "MATCAP"
    sc.display.shading.show_cavity = True
    sc.render.resolution_x, sc.render.resolution_y = 700, 600
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = (mx.y - mn.y) * 1.1
    cam.location = ((mn.x + mx.x) / 2 + 8, 0, cz)
    cam.rotation_euler = (1.5707963, 0, 1.5707963)
    sc.render.filepath = rf"{out}\i_{nom}.png"
    bpy.ops.render.render(write_still=True)
