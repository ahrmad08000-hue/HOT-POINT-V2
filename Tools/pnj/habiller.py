"""PNJ civils (consignes du créateur du 06/11 : les civils marchent ; ce qu'ils portent est volable, donc fait à part) : pose le
squelette du mannequin d'Unreal (SK_Mannequin) sur un civil fait par TRELLIS.2 en pose A, pour qu'il marche avec les animations du
mannequin. Blender sans fenêtre (le fichier du civil vient de notre propre génération ; les scripts des fichiers restent coupés) :

  blender -b --factory-startup --disable-autoexec --python Tools/pnj/habiller.py -- <civil.glb> <dossier de sortie> [lacet_deg]

Étapes : mannequin (Saved/Claude/PNJ/mannequin/SKM_Manny_Simple.fbx, exporté par Tools/pnj/exporter_mannequin.py) ; civil mis à la
taille du mannequin (1,805 m), pieds au sol, tourné vers -Y comme lui ; allégé ; poids des os copiés de la peau du mannequin (point le
plus proche, 4 os au plus par sommet) ; export FBX pour Unreal (armature « root », sans os de bout) ; rendu de contrôle de la marche
(MF_Unarmed_Walk_Fwd) de côté et de face : <sortie>/marche.png.
"""
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix

ARGS = sys.argv[sys.argv.index("--") + 1:]
GLB, SORTIE = os.path.abspath(ARGS[0]), os.path.abspath(ARGS[1])
LACET = float(ARGS[2]) if len(ARGS) > 2 else 0.0
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MANNEQUIN = os.path.join(RACINE, "Saved", "Claude", "PNJ", "mannequin", "SKM_Manny_Simple.fbx")
MARCHE = os.path.join(RACINE, "Saved", "Claude", "PNJ", "mannequin", "MF_Unarmed_Walk_Fwd.fbx")
FACES = 30000
os.makedirs(SORTIE, exist_ok=True)


def selection(objets, actif=None):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objets:
        o.select_set(True)
    bpy.context.view_layer.objects.active = actif or objets[0]


def sommets(ob):
    co = np.zeros(len(ob.data.vertices) * 3)
    ob.data.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    m = np.array(ob.matrix_world)
    return co @ m[:3, :3].T + m[:3, 3]


bpy.ops.wm.read_factory_settings(use_empty=True)

# 1. le mannequin, ramené en mètres (l'export d'Unreal le met sous un vide à l'échelle 0,01)
bpy.ops.import_scene.fbx(filepath=MANNEQUIN)
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
peau = next(o for o in bpy.data.objects if o.type == "MESH")
vide = arm.parent
selection([arm, peau], arm)
bpy.ops.object.parent_clear(type="CLEAR_KEEP_TRANSFORM")
if vide:
    bpy.data.objects.remove(vide, do_unlink=True)
selection([arm, peau], arm)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
peau.parent = arm
peau.matrix_parent_inverse = arm.matrix_world.inverted()
pm = sommets(peau)
h_mannequin = pm[:, 2].max() - pm[:, 2].min()

# 2. le civil : un seul maillage, tourné, à la taille du mannequin, centré sur ses hanches et ses jambes
avant = set(bpy.data.objects)
bpy.ops.import_scene.gltf(filepath=GLB)
nouveaux = [o for o in bpy.data.objects if o not in avant]
maillages = [o for o in nouveaux if o.type == "MESH"]
selection(maillages)
if len(maillages) > 1:
    bpy.ops.object.join()
civil = bpy.context.view_layer.objects.active
for o in nouveaux:
    if o != civil and o.name in bpy.data.objects:
        bpy.data.objects.remove(o, do_unlink=True)
civil.parent = None
for slot in civil.material_slots:                          # matière opaque : la transparence venue de TRELLIS.2 fait des traînées
    m = slot.material
    if m and m.use_nodes:
        for n in m.node_tree.nodes:
            if n.type == "BSDF_PRINCIPLED":
                for lien in list(n.inputs["Alpha"].links):
                    m.node_tree.links.remove(lien)
                n.inputs["Alpha"].default_value = 1.0
        m.surface_render_method = "DITHERED"
civil.matrix_world = Matrix.Rotation(math.radians(LACET), 4, "Z") @ civil.matrix_world
selection([civil])
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
cv = sommets(civil)
s = h_mannequin / (cv[:, 2].max() - cv[:, 2].min())


def centre_bas(p, h0):
    h = p[:, 2].max() - p[:, 2].min()
    bande = p[(p[:, 2] > h0 + 0.25 * h) & (p[:, 2] < h0 + 0.55 * h)]
    return (bande[:, 0].min() + bande[:, 0].max()) / 2, (bande[:, 1].min() + bande[:, 1].max()) / 2


cx, cy = centre_bas(cv, cv[:, 2].min())
mx, my = centre_bas(pm, pm[:, 2].min())
civil.data.transform(Matrix.Translation((mx, my, pm[:, 2].min())) @ Matrix.Scale(s, 4) @
                     Matrix.Translation((-cx, -cy, -cv[:, 2].min())))
dec = civil.modifiers.new("Allegement", "DECIMATE")
dec.ratio = min(1.0, FACES / max(1, len(civil.data.polygons)))
bpy.ops.object.modifier_apply(modifier=dec.name)

# 3. les poids des os : copiés de la peau du mannequin (surface la plus proche), 4 os au plus, normalisés
dt = civil.modifiers.new("Poids", "DATA_TRANSFER")
dt.object = peau
dt.use_vert_data = True
dt.data_types_verts = {"VGROUP_WEIGHTS"}
dt.vert_mapping = "POLYINTERP_NEAREST"
bpy.ops.object.datalayout_transfer(modifier=dt.name)
bpy.ops.object.modifier_apply(modifier=dt.name)
selection([civil])
bpy.ops.object.mode_set(mode="WEIGHT_PAINT")               # (ces opérations ne marchent qu'en mode poids)
bpy.ops.object.vertex_group_smooth(group_select_mode="ALL", factor=0.5, repeat=2)
bpy.ops.object.vertex_group_limit_total(group_select_mode="ALL", limit=4)
bpy.ops.object.vertex_group_normalize_all(group_select_mode="ALL", lock_active=False)
bpy.ops.object.mode_set(mode="OBJECT")
civil.parent = arm
civil.matrix_parent_inverse = arm.matrix_world.inverted()
mod = civil.modifiers.new("Armature", "ARMATURE")
mod.object = arm
civil.name = civil.data.name = "SK_Civil"
bpy.data.objects.remove(peau, do_unlink=True)
arm.name = "root"

# 4. export pour Unreal (squelette SK_Mannequin : l'objet armature « root » devient l'os racine)
selection([arm, civil], arm)
bpy.ops.export_scene.fbx(filepath=os.path.join(SORTIE, "SK_Civil.fbx"), use_selection=True, object_types={"ARMATURE", "MESH"},
                         add_leaf_bones=False, use_armature_deform_only=False, mesh_smooth_type="FACE", bake_anim=False,
                         path_mode="COPY", embed_textures=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(SORTIE, "civil_habille.blend"))

# 5. rendu de contrôle : la marche du mannequin sur le civil, 4 instants, de côté et de face
avant = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=MARCHE)
action = None
arm_marche = None
for o in set(bpy.data.objects) - avant:
    if o.type == "ARMATURE":
        arm_marche = o
    if o.animation_data and o.animation_data.action:
        action = o.animation_data.action
for o in set(bpy.data.objects) - avant:                    # on garde l'armature de la marche (et son vide à 0,01), rien d'autre
    if o.type == "MESH":
        bpy.data.objects.remove(o, do_unlink=True)
sc = bpy.context.scene
if action and arm_marche:
    # l'animation est écrite pour l'armature d'Unreal (centimètres, sous un vide à 0,01) : le civil suit cette armature-là, dont la
    # pose de repos est la même, au même endroit, que celle du mannequin ramené en mètres
    mw = civil.matrix_world.copy()
    civil.parent = arm_marche
    civil.matrix_world = mw
    mod.object = arm_marche
    arm.hide_render = True
    debut, fin = [int(v) for v in action.frame_range]
else:
    debut, fin = 1, 1
sc.render.engine = "BLENDER_EEVEE"
sc.render.resolution_x, sc.render.resolution_y = 480, 640
sc.world = bpy.data.worlds.new("fond")
sc.world.color = (0.75, 0.78, 0.82)
soleil = bpy.data.objects.new("soleil", bpy.data.lights.new("soleil", "SUN"))
soleil.data.energy = 3.0
soleil.rotation_euler = (0.8, 0.2, 0.6)
sc.collection.objects.link(soleil)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
sc.collection.objects.link(cam)
sc.camera = cam
images = []
for vue, pos, rot in (("cote", (4.2, 0.0, 1.0), (math.radians(88), 0, math.radians(90))),
                      ("face", (0.0, -4.2, 1.0), (math.radians(88), 0, 0))):
    cam.location, cam.rotation_euler = pos, rot
    for k in range(4):
        sc.frame_set(debut + (fin - debut) * k // 4)
        suivi = arm_marche if (action and arm_marche) else arm          # la caméra suit le bassin (la marche avance)
        b = suivi.pose.bones.get("pelvis")
        if b:
            p = suivi.matrix_world @ b.head
            cam.location = (pos[0] + p.x, pos[1] + p.y, pos[2])
        chemin = os.path.join(SORTIE, f"marche_{vue}_{k}.png")
        sc.render.filepath = chemin
        bpy.ops.render.render(write_still=True)
        images.append(chemin)
print("PNJ HABILLE", os.path.join(SORTIE, "SK_Civil.fbx"), "action", action.name if action else None, debut, fin,
      "groupes", len(civil.vertex_groups), "faces", len(civil.data.polygons))
