"""Outils communs des scripts Blender de la ville neuve (fiche TASKS/TM3-ville-neuve.md, TM3d).

Lancement (sans fenêtre, le même résultat à chaque fois) :
  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/<script>.py -- [options]

Repère : celui de plan.py (mètres ; x vers le nord, y vers l'est), posé dans Blender en X = x, Y = -y, Z = z : l'export FBX
(axes par défaut) le rend à Unreal en X = nord, Y = est, au centimètre. Fichiers fabriqués : Saved/Claude/TM3/blender/ (hors Git).
"""
import math
import os
import sys
import time

ICI = os.path.dirname(os.path.abspath(__file__))
OUTILS = os.path.dirname(ICI)
RACINE = os.path.dirname(os.path.dirname(OUTILS))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3", "blender")
if OUTILS not in sys.path:
    sys.path.insert(0, OUTILS)          # plan.py, rues.py, formes.py
if ICI not in sys.path:
    sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

import bpy  # noqa: E402

_DEBUT = time.time()


def note(texte):
    print(f"[{time.time() - _DEBUT:7.1f} s] {texte}", flush=True)


def arguments():
    """Les options après « -- » sur la ligne de Blender."""
    return sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []


def vers_blender(x, y, z=0.0):
    return (x, -y, z)


# ---------------------------------------------------------------- matières
# nom -> (couleur sRGB, rugosité, métal) ; Unreal les retrouve par leur nom (construire.py).

MATIERES = {   # tour 21 (juges des tours 16 et 19 : « une seule palette : herbe olive, bitume gris chaud ») : herbes et bitume revus
    "VN_Asphalte": ("#4A4846", 0.8, 0.0),      # 05/11 : plus sombre (#4E4F57 paraissait sableux) ; TM3g : grain + soleil doré
    "VN_Paves": ("#6B6258", 0.9, 0.0),
    "VN_Terre": ("#8A7356", 0.95, 0.0),
    "VN_Peinture": ("#E8E6DE", 0.6, 0.0),
    "VN_Piste_Cyclable": ("#7A4B3A", 0.8, 0.0),
    "VN_Trottoir": ("#A9A49B", 0.9, 0.0),
    "VN_Bordure": ("#8E8B86", 0.8, 0.0),
    "VN_Dalle": ("#C9BBA3", 0.85, 0.0),
    "VN_Dalle_Grise": ("#A7A9A8", 0.7, 0.0),
    "VN_Parking": ("#474543", 0.85, 0.0),
    "VN_Beton_Industriel": ("#8F8C84", 0.9, 0.0),
    "VN_Herbe_Ville": ("#62793A", 0.95, 0.0),
    "VN_Jardin": ("#5A7433", 0.95, 0.0),
    "VN_Herbe": ("#6C7E3F", 0.95, 0.0),
    "VN_Herbe_Parc": ("#5E7B37", 0.95, 0.0),
    "VN_Champ_Ble": ("#8F8452", 0.95, 0.0),
    "VN_Champ_Vert": ("#717F45", 0.95, 0.0),
    "VN_Champ_Colza": ("#7C8650", 0.95, 0.0),     # foin mûr (le colza jaune vif faisait jouet)
    "VN_Champ_Lavande": ("#8A7DA6", 0.95, 0.0),   # tour 22 : rangs de lavande (Provence)
    "VN_Champ_Vigne": ("#6F7442", 0.95, 0.0),     # tour 22 : vigne en rangs sur terre ocre
    "VN_Sol_Foret": ("#3D5228", 0.95, 0.0),
    "VN_Roche": ("#8A8378", 0.9, 0.0),
    "VN_Sable": ("#E9D6A8", 0.95, 0.0),
    "VN_Sable_Mouille": ("#B8A27A", 0.7, 0.0),
    "VN_Pierre_Quai": ("#B5A68C", 0.85, 0.0),
    "VN_Vase": ("#4F4A3C", 0.9, 0.0),
    "VN_Fond_Mer": ("#6F8A7E", 0.9, 0.0),
    "VN_Beton": ("#B3AFA6", 0.85, 0.0),
    "VN_Beton_Sol": ("#ADA9A0", 0.85, 0.0),     # béton où l'on roule ou marche (trottoirs des tunnels, terre-plein de la voie rapide)
    "VN_Eau": ("#2A8A8E", 0.085, 0.0),        # turquoise ; les sommets l'assombrissent au large (sol.py)
    "VN_Eau_Lac": ("#3B7C7A", 0.05, 0.0),
    "VN_Garde_Corps": ("#5D6066", 0.5, 0.6),
    "VN_Lumiere": ("#FFE2A8", 0.5, 0.0),
}
LUMINEUSES = {"VN_Lumiere": 8.0}     # matières qui éclairent (force)


def lineaire(hexa):
    c = [int(hexa[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return [v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in c]


TEXTUREES = {}      # nom de matière -> (chemin de l'image, rugosité, métal) : texture x couleur des sommets
SOMMETS_COLORES = set()     # matières dont la couleur est celle des sommets (attribut « Couleur ») : feuilles des arbres
FEUILLAGES_CARTES = set()   # matières texturées à transparence (cartes de feuilles) : masquées, deux faces dans Unreal


def matiere_texturee(nom, chemin, rugosite=0.85, metal=0.0):
    TEXTUREES[nom] = (chemin, rugosite, metal)


def _matiere_texturee(nom):
    chemin, rugosite, metal = TEXTUREES[nom]
    m = bpy.data.materials.new(nom)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    tex = nt.nodes.new("ShaderNodeTexImage")
    img = bpy.data.images.get(os.path.splitext(os.path.basename(chemin))[0])
    if img is None or img.filepath_raw != chemin:
        img = bpy.data.images.load(chemin, check_existing=True)
    tex.image = img
    tex.interpolation = "Linear"
    attr = nt.nodes.new("ShaderNodeVertexColor")
    attr.layer_name = "Couleur"
    mult = nt.nodes.new("ShaderNodeMix")
    mult.data_type = "RGBA"
    mult.blend_type = "MULTIPLY"
    mult.inputs["Factor"].default_value = 1.0
    nt.links.new(tex.outputs["Color"], mult.inputs["A"])
    nt.links.new(attr.outputs["Color"], mult.inputs["B"])
    nt.links.new(mult.outputs["Result"], bsdf.inputs["Base Color"])
    if nom in FEUILLAGES_CARTES:
        nt.links.new(tex.outputs["Alpha"], bsdf.inputs["Alpha"])
        m.use_backface_culling = False
    bsdf.inputs["Roughness"].default_value = rugosite
    bsdf.inputs["Metallic"].default_value = metal
    return m


def matiere(nom):
    """La matière Blender (pour les rendus et l'aperçu) ; créée une fois."""
    m = bpy.data.materials.get(nom)
    if m:
        return m
    if nom in TEXTUREES:
        return _matiere_texturee(nom)
    couleur, rugosite, metal = MATIERES[nom]
    if nom in SOMMETS_COLORES:
        m = bpy.data.materials.new(nom)
        m.use_nodes = True
        nt = m.node_tree
        bsdf = nt.nodes.get("Principled BSDF")
        attr = nt.nodes.new("ShaderNodeVertexColor")
        attr.layer_name = "Couleur"
        nt.links.new(attr.outputs["Color"], bsdf.inputs["Base Color"])
        bsdf.inputs["Roughness"].default_value = rugosite
        m.use_backface_culling = False
        return m
    m = bpy.data.materials.new(nom)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*lineaire(couleur), 1.0)
    bsdf.inputs["Roughness"].default_value = rugosite
    bsdf.inputs["Metallic"].default_value = metal
    if nom in LUMINEUSES:
        bsdf.inputs["Emission Color"].default_value = (*lineaire(couleur), 1.0)
        bsdf.inputs["Emission Strength"].default_value = LUMINEUSES[nom]
    if nom.startswith("VN_Eau"):
        m.diffuse_color = (*lineaire(couleur), 0.85)
    else:
        m.diffuse_color = (*lineaire(couleur), 1.0)
    return m


# ---------------------------------------------------------------- scène et maillages

def scene_vide():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = "METRIC"
    sc.unit_settings.scale_length = 1.0
    return sc


def collection(nom, parent=None):
    c = bpy.data.collections.get(nom)
    if c is None:
        c = bpy.data.collections.new(nom)
        (parent or bpy.context.scene.collection).children.link(c)
    return c


def maillage(nom, sommets, faces, matieres_faces, noms_matieres, coll, uv=None, lisse=True, angle_vif_deg=40.0, couleurs=None,
             couleurs_sommets=None):
    """Un objet maillage : sommets [(x, y, z)] dans le repère du plan (converti ici), faces [indices], une matière par face
    (index dans noms_matieres), uv : une liste de (u, v) par coin de face (dans l'ordre des faces), ou None (uv = x, y en mètres) ;
    couleurs : une couleur (r, g, b) linéaire par face (attribut « Couleur » des coins), ou None ; couleurs_sommets : une couleur
    linéaire par sommet (fondus d'une face à l'autre : décor), ou None."""
    import numpy as np
    me = bpy.data.meshes.new(nom)
    s = np.asarray(sommets, dtype=np.float64).reshape(-1, 3)
    sb = np.column_stack([s[:, 0], -s[:, 1], s[:, 2]])
    # le passage y -> -y retourne le sens des faces : on les remet dans l'ordre (vues d'en haut, dans le sens des aiguilles
    # d'une montre dans le repère du plan = sens direct dans Blender)
    faces_b = [list(reversed(f)) for f in faces]
    me.from_pydata(sb.tolist(), [], faces_b)
    me.validate(clean_customdata=False)
    if len(me.polygons) != len(faces_b):
        raise RuntimeError(f"{nom} : {len(faces_b) - len(me.polygons)} face(s) refusée(s) par Blender")
    for n in noms_matieres:
        me.materials.append(matiere(n))
    me.polygons.foreach_set("material_index", np.asarray(matieres_faces, dtype=np.int32))
    couche = me.uv_layers.new(name="UVMap")
    if uv is None:
        coins = np.zeros(len(me.loops) * 3, dtype=np.float64)
        me.vertices.foreach_get("co", coins[:len(me.vertices) * 3])
        co = coins[:len(me.vertices) * 3].reshape(-1, 3)
        idx = np.zeros(len(me.loops), dtype=np.int32)
        me.loops.foreach_get("vertex_index", idx)
        uvs = np.column_stack([co[idx, 0], -co[idx, 1]])
    else:
        uvs = np.asarray([c for f in uv for c in reversed(f)], dtype=np.float64).reshape(-1, 2)
    couche.data.foreach_set("uv", uvs.ravel())
    if couleurs is not None:
        attr = me.color_attributes.new(name="Couleur", type="BYTE_COLOR", domain="CORNER")
        tailles = np.zeros(len(me.polygons), dtype=np.int32)
        me.polygons.foreach_get("loop_total", tailles)
        c = np.asarray(couleurs, dtype=np.float64).reshape(-1, 3)
        c = np.repeat(c, tailles, axis=0)
        attr.data.foreach_set("color", np.column_stack([c, np.ones(len(c))]).ravel())
        me.color_attributes.active_color = attr
    elif couleurs_sommets is not None:
        attr = me.color_attributes.new(name="Couleur", type="BYTE_COLOR", domain="CORNER")
        idx = np.zeros(len(me.loops), dtype=np.int32)
        me.loops.foreach_get("vertex_index", idx)
        c = np.asarray(couleurs_sommets, dtype=np.float64).reshape(-1, 3)[idx]
        attr.data.foreach_set("color", np.column_stack([c, np.ones(len(c))]).ravel())
        me.color_attributes.active_color = attr
    if lisse:
        me.shade_smooth()
        me.set_sharp_from_angle(angle=math.radians(angle_vif_deg))
    ob = bpy.data.objects.new(nom, me)
    coll.objects.link(ob)
    return ob


def exporter_fbx(objets, chemin):
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    for ob in objets:
        ob.select_set(True)
    bpy.context.view_layer.objects.active = objets[0]
    bpy.ops.export_scene.fbx(filepath=chemin, use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_NONE", mesh_smooth_type="FACE", use_mesh_modifiers=True,
                             add_leaf_bones=False, bake_anim=False, path_mode="AUTO", axis_forward="-Y", axis_up="Z",
                             colors_type="LINEAR")   # Unreal lit les couleurs des sommets comme linéaires (relecture du 05/11)


def exporter_glb(chemin, compression=True):
    """Toute la scène en GLB (aperçu Three.js) : maillages compressés (Draco), instances gardées (EXT_mesh_gpu_instancing)."""
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    options = dict(filepath=chemin, export_format="GLB", export_apply=True, export_yup=True, export_materials="EXPORT",
                   export_gpu_instances=True, export_cameras=False, export_lights=False)
    if compression:
        options.update(export_draco_mesh_compression_enable=True, export_draco_mesh_compression_level=6,
                       export_draco_position_quantization=16, export_draco_normal_quantization=8,
                       export_draco_texcoord_quantization=10)
    bpy.ops.export_scene.gltf(**options)


def enregistrer_blend(chemin):
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=chemin, compress=True)
