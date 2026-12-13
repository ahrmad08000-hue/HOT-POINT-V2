# -*- coding: utf-8 -*-
"""Voitures de CitySampleVehicles (pack du créateur, 13/11 ; fiche TC1 E25, S2) : assemble une voiture à partir des FBX extraits par
Tools/voitures_3d/unreal/extraire_citysample.py (Saved/Claude/TC1/city/<vehicule>/) et la range comme nos voitures : un .glb dont chaque
nœud est un MORCEAU à l'origine (sommets dans le repère de son pivot), avant +X, gauche +Y, sol à z = 0, plus la fiche .json que lit
importer_voitures.py. Style du jeu (peinture vive d'usine, détails plats sans texture) :
  carrosserie -> Car_Paint (peinture du jeu), le reste -> Detail (couleur cuite dans les sommets), vitres -> Glass, phares et feux -> Light_*.
Les pièces du pack sont déjà dans le repère du jeu (avant +X, gauche +Y, sol 0). Sans écran :

  blender -b --factory-startup --python Tools/voitures_3d/blender/assembler_city.py -- <config.json>

config.json : {"vehicule": "vehicle13_Car", "nom": "Kestrane_Cerbere", "dossier": ".../city/vehicle13_Car", "sortie": ".../legers",
               "ligne": "car_0xx", "police": true, "peinture": "Car_Paint", "n": "13", "portes": true, "budget": {"roue": 1500, "vitres": 3000, "caisse": 20000}}
"""
import json
import math
import os
import sys

import bpy
import bmesh
from mathutils import Matrix, Vector

cfg = json.load(open(sys.argv[sys.argv.index("--") + 1], encoding="utf-8"))
D = cfg["dossier"]
N = cfg["n"]                       # « 13 » : numéro du véhicule (noms des FBX)
B = cfg.get("budget", {})
bpy.ops.wm.read_factory_settings(use_empty=True)

# rôle de chaque matière du pack (MI_vehCar_vehicleNN_<k> : k fixé par le pack, lu par extraire_citysample.py dans infos.json)
infos = json.load(open(os.path.join(D, "infos.json"), encoding="utf-8"))
ROLE = {}
for s in infos["squelettiques"]:
    for m in s.get("materiaux", []):
        if "=" in m:
            slot, mi = m.split("=", 1)
            ROLE[mi] = slot.replace("veh_", "")
COULEUR = {"undercar": (0.04, 0.04, 0.045), "metal_chrome": (0.62, 0.64, 0.66), "interior": (0.07, 0.07, 0.08), "plastic_gloss": (0.03, 0.03, 0.035),
           "plastic_matte": (0.06, 0.06, 0.065), "rubber_smooth": (0.02, 0.02, 0.02), "licensePlate": (0.8, 0.8, 0.78), "engine": (0.09, 0.09, 0.1),
           "metal_steel": (0.38, 0.4, 0.42), "mirror": (0.45, 0.47, 0.5), "tire": (0.02, 0.02, 0.022), "rim": (0.55, 0.57, 0.6),
           "glass_amber": (0.9, 0.45, 0.04), "glass_amber_inner": (0.9, 0.45, 0.04)}
VITRES = {"glass", "glass_inner", "windshield", "window", "glass_lightbar"}
FEU_AR = {"glass_red", "glass_red_inner"}


def importer(nom, lod=None):
    avant = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(D, nom + ".fbx"))
    neufs = set(bpy.data.objects) - avant
    choisis = [o for o in neufs if o.type == "MESH" and not o.name.startswith("UCX")
               and (lod is None or o.name.endswith(f"_LOD{lod}"))]
    if lod is not None and not choisis:
        choisis = [o for o in neufs if o.type == "MESH" and not o.name.startswith("UCX")]
    ob = choisis[0]
    me = ob.data.copy()
    me.transform(ob.matrix_world)
    mats = [m.name for m in ob.data.materials]
    for o in neufs:
        bpy.data.objects.remove(o, do_unlink=True)
    return me, mats


def matiere(nom, couleur=None, sommets=False, emission=0.0, rugosite=0.5, alpha=1.0):
    m = bpy.data.materials.get(nom) or bpy.data.materials.new(nom)
    m.use_nodes = True
    p = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    p.inputs["Roughness"].default_value = rugosite
    if sommets:
        col = m.node_tree.nodes.new("ShaderNodeVertexColor")
        col.layer_name = "Color"
        m.node_tree.links.new(col.outputs["Color"], p.inputs["Base Color"])
    elif couleur:
        p.inputs["Base Color"].default_value = (*couleur, 1.0)
    if emission:
        p.inputs["Emission Color"].default_value = (*couleur, 1.0)
        p.inputs["Emission Strength"].default_value = emission
    if alpha < 1.0:
        p.inputs["Alpha"].default_value = alpha
    return m


M = {"Car_Paint": matiere("Car_Paint", (0.5, 0.02, 0.02), rugosite=0.3), "Detail": matiere("Detail", sommets=True),
     "Glass": matiere("Glass", (0.05, 0.08, 0.1), rugosite=0.05, alpha=0.35),
     "Light_Front": matiere("Light_Front", (0.95, 0.9, 0.75), emission=3.0, rugosite=0.3),
     "Light_Rear": matiere("Light_Rear", (0.75, 0.03, 0.02), emission=3.0, rugosite=0.3),
     "Rampe_Optique": matiere("Rampe_Optique", (0.04, 0.2, 1.0), emission=2.0, rugosite=0.3),
     "Rampe_Optique_Rouge": matiere("Rampe_Optique_Rouge", (1.0, 0.03, 0.03), emission=2.0, rugosite=0.3)}


def indice(me, nom):
    if nom not in [m.name for m in me.materials]:
        me.materials.append(M[nom])
    return [m.name for m in me.materials].index(nom)


def reaffecter(me, mats_pack, force_vitre=False, scindre_lumiere=True, zone_portes=None):
    """Remplace les matières du pack par celles du jeu : une couleur de sommet par face pour « Detail »."""
    bm = bmesh.new()
    bm.from_mesh(me)
    cols = bm.loops.layers.color.get("Color") or bm.loops.layers.color.new("Color")
    # les matières de la maille d'origine, dans l'ordre des emplacements
    noms_orig = [m.name for m in me.materials]
    me.materials.clear()
    for nom in M:
        me.materials.append(M[nom])
    idx = {n: i for i, n in enumerate(M)}
    for f in bm.faces:
        mi = noms_orig[f.material_index] if f.material_index < len(noms_orig) else ""
        mi = mi.split(".")[0] if mi.startswith("MI_") and mi.count(".") and mi.rsplit(".", 1)[1].isdigit() else mi
        role = ROLE.get(mi, "")
        c = f.calc_center_median()
        if role == "carPaint":
            cible = "Car_Paint"
            if zone_portes and zone_portes(c):
                cible = "Detail"
                coul = (0.9, 0.9, 0.88)
            else:
                coul = None
        elif role in VITRES:
            cible, coul = "Glass", None
        elif role in FEU_AR:
            cible, coul = "Light_Rear", None
        elif role == "light":
            cible, coul = ("Light_Front", None) if c.x > 0 else ("Light_Rear", None)
        else:
            cible, coul = "Detail", COULEUR.get(role, (0.1, 0.1, 0.1))
        f.material_index = idx[cible]
        if cible == "Detail":
            for l in f.loops:
                l[cols] = (*coul, 1.0)
    bm.to_mesh(me)
    bm.free()
    # ne garder que les matières utilisées
    utilisees = sorted({p.material_index for p in me.polygons})
    return utilisees


def alleger(me, cible):
    """Ramène la maille à environ `cible` triangles (décimation par effondrement ; les couleurs de sommets suivent)."""
    n = sum(len(p.vertices) - 2 for p in me.polygons)
    if not cible or n <= cible:
        return n
    ob = bpy.data.objects.new("tmp", me)
    bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    mod = ob.modifiers.new("d", "DECIMATE")
    mod.ratio = max(0.02, cible / n)
    bpy.ops.object.modifier_apply(modifier="d")
    bpy.data.objects.remove(ob, do_unlink=True)
    return sum(len(p.vertices) - 2 for p in me.polygons)


def nettoyer_materiaux(me):
    """Retire les emplacements vides (aucune face) pour que chaque morceau n'ait que ses matières (vider les emplacements remet les indices à 0 :
    les indices des faces sont gardés avant et reposés après)."""
    anciens = [p.material_index for p in me.polygons]
    noms = [m.name for m in me.materials]
    utilises = sorted(set(anciens))
    garde = [noms[i] for i in utilises]
    remap = {noms[i]: k for k, i in enumerate(utilises)}
    me.materials.clear()
    for n in garde:
        me.materials.append(M[n])
    for p, i in zip(me.polygons, anciens):
        p.material_index = remap[noms[i]]


zone = None
if cfg.get("portes"):
    # livrée de service : les portes (côtés, entre les passages de roue) en blanc ; coordonnées lues de la caisse du pack
    def zone(c):
        return abs(c.y) > 0.70 and -0.95 < c.x < 1.0 and 0.38 < c.z < 1.12


pieces = {}
tri_total = 0
corps, mats = importer(f"SM_vehCar_vehicle{N}_No_Wheel")
reaffecter(corps, mats, zone_portes=zone)
tri_total += alleger(corps, B.get("caisse", 0))
nettoyer_materiaux(corps)
pieces["CAISSE"] = (corps, Vector((0, 0, 0)))

vit, mats = importer(f"SM_All_Trans_vehCar_vehicle{N}", lod=0)
reaffecter(vit, mats)
tri_total += alleger(vit, B.get("vitres", 0))
nettoyer_materiaux(vit)
pieces["CAISSE_VITRE"] = (vit, Vector((0, 0, 0)))

for coin, nom in (("AVG", "Front_L"), ("AVD", "Front_R"), ("ARG", "Rear_L"), ("ARD", "Rear_R")):
    r, mats = importer(f"SM_Wheel_{nom}_vehCar_vehicle{N}")
    centre = Vector(((min(v.co.x for v in r.vertices) + max(v.co.x for v in r.vertices)) / 2, (min(v.co.y for v in r.vertices) + max(v.co.y for v in r.vertices)) / 2,
                     (min(v.co.z for v in r.vertices) + max(v.co.z for v in r.vertices)) / 2))
    r.transform(Matrix.Translation(-centre))
    reaffecter(r, mats)
    tri_total += alleger(r, B.get("roue", 0))
    nettoyer_materiaux(r)
    pieces[f"ROUE_{coin}"] = (r, centre)

if cfg.get("police"):
    # la barre : le verre du pack (une moitié, mise en miroir) ; gauche rouge, droite bleue
    barre, _ = importer("lightBar_01_trans", lod=0)
    miroir = barre.copy()
    miroir.transform(Matrix.Scale(-1, 4, Vector((0, 1, 0))))
    # une moitié en miroir : les normales sont à retourner
    bm = bmesh.new()
    bm.from_mesh(miroir)
    bmesh.ops.reverse_faces(bm, faces=bm.faces)
    bm.to_mesh(miroir)
    bm.free()
    x_c = sum(v.co.x for v in barre.vertices) / len(barre.vertices)
    z_b = min(v.co.z for v in barre.vertices)
    pivot = Vector((x_c, 0.0, z_b))
    morceau = bpy.data.meshes.new("RAMPE")
    bm = bmesh.new()
    for src, nom_mat in ((barre, "Rampe_Optique"), (miroir, "Rampe_Optique_Rouge")):
        bm.from_mesh(src)
    bm.to_mesh(morceau)
    bm.free()
    # barre d'origine (y < 0) : bleue (droite) ; miroir (y > 0) : rouge (gauche)
    morceau.materials.append(M["Rampe_Optique"])
    morceau.materials.append(M["Rampe_Optique_Rouge"])
    for p in morceau.polygons:
        p.material_index = 1 if sum(morceau.vertices[v].co.y for v in p.vertices) > 0 else 0
    morceau.transform(Matrix.Translation(-pivot))
    tri_total += alleger(morceau, 1200)
    nettoyer_materiaux(morceau)
    pieces["RAMPE"] = (morceau, pivot)

# export : chaque morceau à l'origine
objets = {}
for nom, (me, pivot) in pieces.items():
    me.name = nom
    ob = bpy.data.objects.new(nom, me)
    bpy.context.scene.collection.objects.link(ob)
    objets[nom] = ob
bpy.ops.object.select_all(action="SELECT")
sortie = os.path.join(cfg["sortie"], cfg["nom"])
os.makedirs(sortie, exist_ok=True)
bpy.ops.export_scene.gltf(filepath=os.path.join(sortie, cfg["nom"] + "_UE.glb"), export_format="GLB", use_selection=True, export_apply=True,
                          export_yup=True, export_image_format="AUTO")
morceaux = {}
tri = 0
for nom, (me, pivot) in pieces.items():
    pts = [Vector(v.co) + pivot for v in me.vertices]
    morceaux[nom] = {"pivot_m": [round(pivot.x, 5), round(pivot.y, 5), round(pivot.z, 5)],
                     "boite_m": [[round(min(p[i] for p in pts), 4) for i in range(3)], [round(max(p[i] for p in pts), 4) for i in range(3)]]}
    tri += sum(len(p.vertices) - 2 for p in me.polygons)
police = None
if cfg.get("police"):
    pr = pieces["RAMPE"][1]
    police = {"feux": "barre", "gyrophares_cm": [[round(pr.x * 100, 2), -27.5, round((pr.z + 0.08) * 100, 2)], [round(pr.x * 100, 2), 27.5, round((pr.z + 0.08) * 100, 2)]],
              "longueur_m": 0.9, "livree": "patrouille", "texte": ""}
fiche = {"nom": cfg["nom"], "source": "pack CitySampleVehicles : " + cfg["vehicule"], "pieces": [], "kit_remplace": {}, "retires": [], "morceaux": morceaux,
         "parents": {}, "matieres_caisse": ["Car_Paint"], "triangles": tri, "ligne_paquet": cfg.get("ligne", ""), "police": police}
json.dump(fiche, open(os.path.join(sortie, cfg["nom"] + ".json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
print("ASSEMBLE", cfg["nom"], "triangles", tri, "morceaux", sorted(morceaux), flush=True)
