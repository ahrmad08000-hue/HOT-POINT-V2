"""Retire la dalle d'ombre au sol d'un GLB de trellis.cpp (l'ombre de contact de l'image devient un volume plat).
  blender -b --factory-startup --python Tools/objets3d/retirer_dalle.py -- <entree.glb> <sortie.glb>
Garde l'empreinte du corps (sommets entre 10 % et 60 % de la hauteur, marge 2 %) et supprime, sous 10 % de hauteur, les sommets hors de cette empreinte."""
import sys, bpy, bmesh
A = sys.argv[sys.argv.index('--') + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=A[0])
ms = [o for o in bpy.data.objects if o.type == 'MESH']
for o in ms: o.select_set(True)
bpy.context.view_layer.objects.active = ms[0]
if len(ms) > 1: bpy.ops.object.join()
ob = bpy.context.view_layer.objects.active
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bm = bmesh.new(); bm.from_mesh(ob.data)
z0 = min(v.co.z for v in bm.verts); z1 = max(v.co.z for v in bm.verts); h = z1 - z0
corps = [v.co for v in bm.verts if z0 + .10 * h <= v.co.z <= z0 + .60 * h]
xs = [c.x for c in corps]; ys = [c.y for c in corps]
mx, my = .02 * (max(xs) - min(xs)), .02 * (max(ys) - min(ys))
sup = [v for v in bm.verts if v.co.z < z0 + .10 * h and not (min(xs) - mx <= v.co.x <= max(xs) + mx and min(ys) - my <= v.co.y <= max(ys) + my)]
bmesh.ops.delete(bm, geom=sup, context='VERTS')
bm.to_mesh(ob.data); bm.free()
print('DALLE', len(sup), 'sommets retires')
bpy.ops.export_scene.gltf(filepath=A[1], export_format='GLB')
