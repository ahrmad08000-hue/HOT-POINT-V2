# -*- coding: utf-8 -*-
"""Relit chaque FBX dans Blender (unite par defaut : metre) et affiche taille en cm et triangles."""
import bpy, glob, os
for f in sorted(glob.glob(r'D:\Hot Point\HotPoint\Saved\Claude\Bijoux\fbx\*.fbx')):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=f)
    ob = [o for o in bpy.context.scene.objects if o.type == 'MESH'][0]
    d = ob.dimensions
    tris = sum(len(p.vertices) - 2 for p in ob.data.polygons)
    print('VERIF', os.path.basename(f), 'cm=%.2f x %.2f x %.2f' % (d.x*100, d.y*100, d.z*100), 'tris', tris,
          'mesh', len([o for o in bpy.context.scene.objects if o.type=='MESH']), [m.name for m in ob.data.materials])
