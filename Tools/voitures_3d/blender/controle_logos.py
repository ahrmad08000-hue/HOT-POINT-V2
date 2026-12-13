# -*- coding: utf-8 -*-
"""Gros plans de contrôle des logos et inscriptions (fiche TC1 E12, règle du 11/11) : 8 vues d'une voiture propre, couleurs de ses
textures, rendu Workbench (rapide), assemblées en une planche 4 × 2. Sans écran.

  blender -b --factory-startup --python Tools/voitures_3d/blender/controle_logos.py -- <voiture.glb> <sortie.png>
"""
import os
import sys

import bpy
import numpy as np
from mathutils import Vector

a = sys.argv[sys.argv.index("--") + 1:]
glb, sortie = a[0], a[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=glb)
objs = [o for o in bpy.data.objects if o.type == "MESH"]
pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
lo = Vector([min(p[i] for p in pts) for i in range(3)])
hi = Vector([max(p[i] for p in pts) for i in range(3)])
c = (lo + hi) / 2
L, W, H = hi - lo
sc = bpy.context.scene
sc.render.engine = "BLENDER_WORKBENCH"
sc.display.shading.light = "STUDIO"
sc.display.shading.color_type = "TEXTURE"
sc.display.shading.show_specular_highlight = True
sc.world = bpy.data.worlds.new("w")
sc.world.color = (0.55, 0.57, 0.6)
LX, LY = 640, 400
sc.render.resolution_x, sc.render.resolution_y = LX, LY
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.lens = 50
# repère des voitures propres (import glTF de Blender) : avant vers +X, gauche vers +Y, sol à z = 0
vues = [
    ("avant", Vector((hi.x + 1.6, 0, 0.75)), Vector((hi.x, 0, 0.6))),
    ("arriere", Vector((lo.x - 1.6, 0, 0.85)), Vector((lo.x, 0, 0.7))),
    ("flanc_g", Vector((c.x, hi.y + 4.2, 0.9)), Vector((c.x, 0, 0.6))),
    ("flanc_d", Vector((c.x, lo.y - 4.2, 0.9)), Vector((c.x, 0, 0.6))),
    ("roue_av", Vector((lo.x + L * 0.78, hi.y + 1.3, 0.45)), Vector((lo.x + L * 0.78, hi.y - 0.2, 0.33))),
    ("capot", Vector((hi.x + 0.9, 0, 1.7)), Vector((hi.x - 0.8, 0, 0.8))),
    ("coffre", Vector((lo.x - 0.9, 0, 1.7)), Vector((lo.x + 0.5, 0, 0.9))),
    ("3/4", Vector((hi.x + 2.5, hi.y + 2.5, 1.6)), Vector((c.x, 0, 0.6))),
]
planche = np.zeros((LY * 2, LX * 4, 4), dtype=np.float32)
for i, (nom, oeil, cible) in enumerate(vues):
    cam.location = oeil
    cam.rotation_euler = (cible - oeil).to_track_quat("-Z", "Y").to_euler()
    sc.render.filepath = sortie + f".{i}.png"
    bpy.ops.render.render(write_still=True)
    img = bpy.data.images.load(sc.render.filepath)
    px = np.array(img.pixels[:], dtype=np.float32).reshape(LY, LX, 4)
    r, col = divmod(i, 4)
    planche[(1 - r) * LY:(2 - r) * LY, col * LX:(col + 1) * LX] = px
    bpy.data.images.remove(img)
    os.remove(sc.render.filepath)
out = bpy.data.images.new("planche", LX * 4, LY * 2, alpha=True)
out.pixels[:] = planche.ravel()
out.filepath_raw = sortie
out.file_format = "PNG"
out.save()
print("CONTROLE", sortie)
