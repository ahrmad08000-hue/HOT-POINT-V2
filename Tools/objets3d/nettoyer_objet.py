"""Nettoyage léger d'un objet fixe sorti de trellis.cpp (TM2, « Budget des objets »). Blender sans fenêtre :

  blender -b --factory-startup --disable-autoexec --python Tools/objets3d/nettoyer_objet.py -- <glb> <sortie> <nom> \
      <triangles> <texture_px> <largeur|hauteur> <metres> [rotation_en_plus_en_degres [profondeur_m plateau_m]]

Soude les coutures, retire les miettes flottantes, allège, redresse les murs sur les axes, met à l'échelle réelle (pieds à zéro,
centré), réduit les textures, ajoute une boîte de collision UCX_ (jusqu'au plus grand plateau : on tire par-dessus un comptoir).
Écrit SM_<nom>.fbx, T_<nom>_C.png, T_<nom>_MR.png (V rugosité, B métal), nettoyage.json et deux aperçus."""
import json
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

A = sys.argv[sys.argv.index('--') + 1:]
GLB, SORTIE, NOM = os.path.abspath(A[0]), os.path.abspath(A[1]), A[2]
TRIS, PX, AXE, METRES = int(A[3]), int(A[4]), A[5], float(A[6])
EN_PLUS = float(A[7]) if len(A) > 7 else 0.0
os.makedirs(SORTIE, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=GLB)
maillages = [o for o in bpy.data.objects if o.type == 'MESH']
for o in maillages:
    o.select_set(True)
bpy.context.view_layer.objects.active = maillages[0]
if len(maillages) > 1:
    bpy.ops.object.join()
ob = bpy.context.view_layer.objects.active
ob.parent = None
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
for o in list(bpy.data.objects):
    if o != ob:
        bpy.data.objects.remove(o, do_unlink=True)
me = ob.data


def triangles():
    me.calc_loop_triangles()
    return len(me.loop_triangles)


bilan = {'glb': GLB, 'triangles_bruts': triangles()}

# soudure et miettes (morceaux de diagonale < 1,5 % de la plus grande dimension)
bm = bmesh.new()
bm.from_mesh(me)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
dim = max(ob.dimensions)
vus, miettes, morceaux = set(), [], 0
for v in bm.verts:
    if v in vus:
        continue
    pile, bloc = [v], []
    vus.add(v)
    while pile:
        x = pile.pop()
        bloc.append(x)
        for e in x.link_edges:
            y = e.other_vert(x)
            if y not in vus:
                vus.add(y)
                pile.append(y)
    morceaux += 1
    co = np.array([x.co for x in bloc])
    if np.linalg.norm(co.max(0) - co.min(0)) < 0.015 * dim:
        miettes.extend(bloc)
bmesh.ops.delete(bm, geom=miettes, context='VERTS')
bm.to_mesh(me)
bm.free()
bilan.update(morceaux=morceaux, sommets_miettes_retires=len(miettes), triangles_apres_miettes=triangles())

if triangles() > TRIS:
    m = ob.modifiers.new('d', 'DECIMATE')
    m.ratio = TRIS / triangles()
    bpy.ops.object.modifier_apply(modifier=m.name)

# redresser : direction dominante des murs (azimut des normales, modulo 90 degrés, pondéré par l'aire)
cumul = 0j
for p in me.polygons:
    n = p.normal
    if abs(n.z) < 0.3:
        cumul += p.area * np.exp(4j * math.atan2(n.y, n.x))
yaw = -np.angle(cumul) / 4 + math.radians(EN_PLUS)
me.transform(Matrix.Rotation(float(yaw), 4, 'Z'))
bilan['rotation_redressement_deg'] = round(math.degrees(float(yaw)), 1)


def boite():
    co = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get('co', co)
    co = co.reshape(-1, 3)
    return co.min(0), co.max(0)


lo, hi = boite()
ech = METRES / (hi[2] - lo[2] if AXE == 'hauteur' else hi[0] - lo[0])
me.transform(Matrix.Scale(float(ech), 4) @ Matrix.Translation(Vector((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))))
me.update()
lo, hi = boite()
if len(A) > 9:  # recalage des axes : profondeur (m) et hauteur du plus grand plateau (m), car l'image en perspective trompe trellis
    haut0 = np.zeros(200)
    for p in me.polygons:
        if p.normal.z > 0.9 and p.center.z > 0.3 * hi[2]:
            haut0[min(199, int(p.center.z / hi[2] * 200))] += p.area
    plateau0 = (int(haut0.argmax()) + 1) / 200 * hi[2]
    sy, sz = float(A[8]) / (hi[1] - lo[1]), float(A[9]) / plateau0
    me.transform(Matrix.Diagonal(Vector((1.0, sy, sz, 1.0))))
    me.update()
    lo, hi = boite()
    bilan['recalage_axes'] = [round(sy, 3), round(sz, 3)]
bilan.update(triangles=triangles(), taille_m=(hi - lo).round(3).tolist())

bm = bmesh.new()
bm.from_mesh(me)
for e in bm.edges:
    e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(0) < math.radians(40)
for f in bm.faces:
    f.smooth = True
bm.to_mesh(me)
bm.free()
# normales pondérées par l'aire : moins de traînées sombres sur les grands panneaux après allègement
w = ob.modifiers.new('n', 'WEIGHTED_NORMAL')
w.keep_sharp = True
bpy.ops.object.modifier_apply(modifier=w.name)

# collision : boîte jusqu'au plus grand plateau tourné vers le haut (au-dessus de 30 % de la hauteur)
haut = np.zeros(200)
for p in me.polygons:
    if p.normal.z > 0.9 and p.center.z > 0.3 * hi[2]:
        haut[min(199, int(p.center.z / hi[2] * 200))] += p.area
dessus = (int(haut.argmax()) + 1) / 200 * hi[2] if haut.max() > 0 else hi[2]
if AXE == 'hauteur':
    dessus = hi[2]
bilan['collision_m'] = [round(float(x), 3) for x in (hi[0] - lo[0], hi[1] - lo[1], dessus)]

# textures et matériau unique
mat = me.materials[0]
mat.name = 'MI_' + NOM
bsdf = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')


def source(entree):
    liens = bsdf.inputs[entree].links
    n = liens[0].from_node if liens else None
    while n and n.type != 'TEX_IMAGE':
        suite = [i for i in n.inputs if i.links]
        n = suite[0].links[0].from_node if suite else None
    return n.image if n else None


for entree, suffixe in (('Base Color', 'C'), ('Roughness', 'MR')):
    img = source(entree)
    if img:
        img = img.copy()
        img.scale(PX, PX)
        img.filepath_raw = os.path.join(SORTIE, 'T_%s_%s.png' % (NOM, suffixe))
        img.file_format = 'PNG'
        img.save()
        bilan['texture_' + suffixe] = PX

ob.name = me.name = 'SM_' + NOM
c = bpy.data.meshes.new('c')
bm = bmesh.new()
bmesh.ops.create_cube(bm, size=1)
bm.to_mesh(c)
bm.free()
c.transform(Matrix.Translation(Vector((0, 0, dessus / 2))) @ Matrix.Diagonal(Vector((hi[0] - lo[0], hi[1] - lo[1], dessus, 1))))
ucx = bpy.data.objects.new('UCX_SM_%s_00' % NOM, c)
bpy.context.scene.collection.objects.link(ucx)
bpy.ops.object.select_all(action='SELECT')
bpy.ops.export_scene.fbx(filepath=os.path.join(SORTIE, 'SM_%s.fbx' % NOM), use_selection=True, mesh_smooth_type='EDGE',
                         apply_unit_scale=True, add_leaf_bones=False, bake_anim=False, path_mode='STRIP')
json.dump(bilan, open(os.path.join(SORTIE, 'nettoyage.json'), 'w'), indent=1)
bpy.data.objects.remove(ucx)

sc = bpy.context.scene
sc.render.engine = 'BLENDER_WORKBENCH'
sc.display.shading.light = 'STUDIO'
sc.display.shading.color_type = 'TEXTURE'
sc.render.film_transparent = False
sc.view_settings.view_transform = 'Standard'
sc.world = bpy.data.worlds.new('w')
sc.world.color = (0.18, 0.18, 0.2)
sc.render.resolution_x, sc.render.resolution_y = 1024, 768
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type = 'ORTHO'
larg, h = float(max(hi[0] - lo[0], hi[1] - lo[1])), float(hi[2])
cam.data.ortho_scale = max(larg * 1.25, h * 1.5)
for nom, az in (('face', 0), ('trois_quarts', 35)):
    a, el = math.radians(az), math.radians(12)
    d = Vector((math.sin(a) * math.cos(el), -math.cos(a) * math.cos(el), math.sin(el)))
    cam.location = Vector((0, 0, h / 2)) + d * 10
    cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    sc.render.filepath = os.path.join(SORTIE, 'apercu_%s.png' % nom)
    bpy.ops.render.render(write_still=True)
print('NETTOYE', json.dumps(bilan))
