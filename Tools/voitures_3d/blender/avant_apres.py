# -*- coding: utf-8 -*-
"""Images avant / après d'une voiture (fiche TC1, 04/12) : le fichier « propre » (origine) et le « fidèle » (simplifié), même cadrage,
rendu Workbench (couleurs des matières, faces des deux côtés), vues 3/4 avant et 3/4 arrière, à hauteur d'homme. Ne change rien.

  blender -b --factory-startup --python Tools/voitures_3d/blender/avant_apres.py -- <origine.glb> <simplifie.glb> <sortie_dossier>
"""
import math
import os
import sys

import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:]
ORIGINE, SIMPLE, SORTIE = args[0], args[1], args[2]
os.makedirs(SORTIE, exist_ok=True)


def charger(glb):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=glb)
    objs = [o for o in bpy.data.objects if o.type == "MESH"]
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    mn = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    mx = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    return (mn + mx) / 2, (mx - mn).length / 2


def photos(glb, etiquette, centre=None, rayon=None):
    c, r = charger(glb)
    centre, rayon = centre or c, rayon or r
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sh = sc.display.shading
    sh.light = "STUDIO"
    sh.color_type = os.environ.get("TC1_COULEUR", "MATERIAL")
    sh.show_backface_culling = False
    sh.show_cavity = True
    sc.render.resolution_x, sc.render.resolution_y = 1400, 800
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.lens = 50
    for nom, az in (("avant", 35.0), ("arriere", 215.0)):
        a = math.radians(az)
        # le repère du glTF importé : l'avant de la voiture vers -Y ou +X selon le fichier ; deux vues opposées couvrent les deux cas
        pos = centre + Vector((math.cos(a), math.sin(a), 0.0)) * rayon * 2.6 + Vector((0, 0, rayon * 0.35))
        cam.location = pos
        cam.rotation_euler = (centre - pos).to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = os.path.join(SORTIE, f"{etiquette}_{nom}.png")
        bpy.ops.render.render(write_still=True)
    return centre, rayon


c, r = photos(ORIGINE, "origine")
photos(SIMPLE, "simplifie", c, r)
print("AVANT_APRES", SORTIE, flush=True)
