# -*- coding: utf-8 -*-
"""Planche d'images de controle et gros plans (Cycles, sans ecran)."""
import math
import bpy
from mathutils import Vector, Matrix
import formes

DISPOSITION = [
    ['Alliance', 'Solitaire', 'BagueRubis', 'BagueEmeraude', 'GrosDiamant'],
    ['ColPerles', 'ChainePendentif', 'Riviere', 'Jonc', 'Tennis'],
    ['MontreAcier', 'MontreOr', 'MontreSport', 'Boucles'],
    ['Diademe', 'Buste', 'CoussinBague', 'PlateauMontres'],
]


def _regarder(obj, cible):
    d = Vector(cible) - obj.location
    obj.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


def preparer(rapide, largeur, hauteur):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 24 if rapide else 80
    try:
        sc.cycles.use_denoising = True
    except Exception:
        pass
    sc.render.resolution_x, sc.render.resolution_y = largeur, hauteur
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = 'PNG'
    try:
        sc.view_settings.view_transform = 'Standard'
    except Exception:
        pass
    # monde : gris bleute doux (sert de reflet aux metaux)
    w = bpy.data.worlds.new('Monde') if not sc.world else sc.world
    try:
        w.use_nodes = True
    except Exception:
        pass
    nt = w.node_tree
    bg = [n for n in nt.nodes if n.type == 'BACKGROUND']
    bg = bg[0] if bg else nt.nodes.new('ShaderNodeBackground')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.inputs[1].default_value, mr.inputs[2].default_value = -1.0, 1.0
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.0
    ramp.color_ramp.elements[0].color = (0.10, 0.11, 0.17, 1)
    ramp.color_ramp.elements[1].position = 1.0
    ramp.color_ramp.elements[1].color = (1.0, 1.0, 1.0, 1)
    e = ramp.color_ramp.elements.new(0.5)
    e.color = (0.45, 0.50, 0.65, 1)
    nt.links.new(tc.outputs['Generated'], sep.inputs[0])
    nt.links.new(sep.outputs['Z'], mr.inputs[0])
    nt.links.new(mr.outputs[0], ramp.inputs[0])
    nt.links.new(ramp.outputs[0], bg.inputs[0])
    bg.inputs[1].default_value = 1.1
    sc.world = w
    # lumieres (soleils : independants de la distance)
    for nom, d, force, col in [('Cle', (0.45, 0.55, -0.75), 4.0, (1.0, 0.93, 0.82)),
                               ('Remplissage', (-0.6, 0.4, -0.5), 1.6, (0.8, 0.88, 1.0)),
                               ('Contre', (0.0, -0.7, -0.45), 2.2, (1.0, 1.0, 1.0))]:
        L = bpy.data.lights.new(nom, 'SUN')
        L.energy = force
        L.color = col
        L.angle = math.radians(8)
        o = bpy.data.objects.new(nom, L)
        sc.collection.objects.link(o)
        o.rotation_euler = Vector(d).to_track_quat('-Z', 'Y').to_euler()
    # sol de velours bleu nuit
    m = bpy.data.materials.new('M_Fond')
    try:
        m.use_nodes = True
    except Exception:
        pass
    for n in m.node_tree.nodes:
        if n.type == 'BSDF_PRINCIPLED':
            n.inputs['Base Color'].default_value = (0.002, 0.004, 0.02, 1)
            n.inputs['Roughness'].default_value = 0.9
            if 'Specular IOR Level' in n.inputs:
                n.inputs['Specular IOR Level'].default_value = 0.0
            if 'Sheen Weight' in n.inputs:
                n.inputs['Sheen Weight'].default_value = 0.6
    bpy.ops.mesh.primitive_plane_add(size=800, location=(0, 0, -0.001))
    sol = bpy.context.active_object
    sol.name = 'Sol'
    sol.data.materials.append(m)
    cd = bpy.data.cameras.new('Cam')
    cam = bpy.data.objects.new('Cam', cd)
    sc.collection.objects.link(cam)
    sc.camera = cam
    return cam


def planche(objets, chemin, rapide=False):
    sc = bpy.context.scene
    cam = preparer(rapide, 1920, 1080)
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = 104
    cam.data.clip_end = 3000
    cell_x, cell_y = 20.0, 16.0
    nrows = len(DISPOSITION)
    for r, ligne in enumerate(DISPOSITION):
        for c, nom in enumerate(ligne):
            ob = objets[nom]
            if ob.name not in sc.collection.objects:
                sc.collection.objects.link(ob)
            tris, dim = formes.mesures(ob)
            s = min(14.0 / max(dim[0], dim[1]), 12.0 / dim[2])
            n = len(ligne)
            ob.scale = (s, s, s)
            ob.rotation_euler = (0, 0, 0 if nom in ('Buste', 'PlateauMontres', 'Diademe', 'Boucles',
                                                      'ColPerles', 'ChainePendentif', 'Riviere')
                                 else math.radians(18 if nom.startswith('Montre') else 28))
            ob.location = ((c - (n - 1) / 2) * cell_x, ((nrows - 1) / 2 - r) * cell_y, 0)
    el = math.radians(52)
    cible = Vector((0, 0, 3))
    cam.location = cible + Vector((0, -math.cos(el), math.sin(el))) * 400
    _regarder(cam, cible)
    sc.render.filepath = chemin
    bpy.ops.render.render(write_still=True)


def gros_plan(objets, noms, chemin, rapide=False):
    import numpy as np
    sc = bpy.context.scene
    cam = sc.camera
    cam.data.type = 'PERSP'
    cam.data.lens = 85
    cam.data.clip_start = 0.5
    cam.data.clip_end = 3000
    sc.render.resolution_x, sc.render.resolution_y = 960, 540
    for ob in objets.values():
        if ob.name in sc.collection.objects:
            sc.collection.objects.unlink(ob)
    tuiles = []
    for i, nom in enumerate(noms):
        ob = objets[nom]
        sc.collection.objects.link(ob)
        ob.scale = (1, 1, 1)
        ob.rotation_euler = (0, 0, 0)
        ob.location = (0, 0, 0)
        tris, dim = formes.mesures(ob)
        diag = math.sqrt(dim[0] ** 2 + dim[1] ** 2 + dim[2] ** 2)
        dist = (diag * 0.42) / math.tan(math.radians(13.5 / 2))
        az, el = math.radians(-32), math.radians(28)
        cible = Vector((0, 0, dim[2] * 0.45))
        cam.location = cible + Vector((math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el),
                                       math.sin(el))) * dist
        _regarder(cam, cible)
        p = chemin.replace('.png', '_tmp%d.png' % i)
        sc.render.filepath = p
        bpy.ops.render.render(write_still=True)
        tuiles.append(p)
        sc.collection.objects.unlink(ob)
    imgs = [bpy.data.images.load(p) for p in tuiles]
    W, H = 960, 540
    out = np.zeros((H * 2, W * 2, 4), dtype=np.float32)
    pos = [(1, 0), (1, 1), (0, 0), (0, 1)]    # (ligne depuis le bas, colonne)
    for im, (lr, lc) in zip(imgs, pos):
        a = np.array(im.pixels[:], dtype=np.float32).reshape(H, W, 4)
        out[lr * H:(lr + 1) * H, lc * W:(lc + 1) * W] = a
    res = bpy.data.images.new('gros_plan', W * 2, H * 2, float_buffer=False)
    res.pixels.foreach_set(out.ravel())
    res.filepath_raw = chemin
    res.file_format = 'PNG'
    res.save()
