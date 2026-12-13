# -*- coding: utf-8 -*-
"""Voitures de Vehicles_Vol1 (pack du créateur, 13/11 ; fiche TC1 E24, S2) : assemble une voiture à partir de ses pièces (FBX exportés par
extraire_vol1.py) et la range comme nos voitures : un .glb dont chaque nœud est un MORCEAU à l'origine (sommets dans le repère de son pivot),
avant vers +X, gauche vers +Y, sol à z = 0, mis à l'échelle de la voiture du paquet (empattement) et posé sur ses essieux ; plus la fiche
.json que lit importer_voitures.py (morceaux, pivots, parents, police). Les matières gardent leur nom d'origine : l'import les remplace par
celles du pack (textures et couleurs d'usine). Sans écran :

  blender -b --factory-startup --python Tools/voitures_3d/blender/assembler_vol1.py -- <config.json>

config.json : {"voiture": "police", "nom": "Kestrane_Sentinelle", "dossier": ".../vol1/police", "sortie": ".../legers",
               "ligne": "car_059", "essieu_avant_cm": 146.0, "essieu_arriere_cm": -146.0, "police": true}
Repère des pièces du pack (Unreal) : l'avant de la voiture est vers +Y, la droite vers -X ; passage au repère de Blender : (x, -y, z) / 100.
"""
import json
import math
import os
import re
import sys

import bpy
import bmesh
from mathutils import Matrix, Vector

cfg = json.load(open(sys.argv[sys.argv.index("--") + 1], encoding="utf-8"))
DOSSIER = cfg["dossier"]
comp = json.load(open(os.path.join(DOSSIER, "composants.json"), encoding="utf-8"))["composants"]

bpy.ops.wm.read_factory_settings(use_empty=True)


def importer_mesh(nom):
    """Le maillage d'une pièce, sommets en mètres dans le repère du fichier FBX (importé par Blender : x, -y, z des centimètres d'Unreal)."""
    avant = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(DOSSIER, nom + ".fbx"))
    neufs = [o for o in set(bpy.data.objects) - avant]
    ob = next(o for o in neufs if o.type == "MESH" and not o.name.startswith("UCX"))
    me = ob.data.copy()
    me.transform(ob.matrix_world)   # l'échelle 0,01 de l'import est cuite : mètres
    for o in neufs:
        bpy.data.objects.remove(o, do_unlink=True)
    return me


maillages = {}
for c in comp:
    n = c["nom_maillage"]
    if n and n not in maillages:
        maillages[n] = importer_mesh(n)

roues = [c for c in comp if "Wheel" in (c["nom_maillage"] or "")]
y_av = max(c["position_cm"][1] for c in roues)
y_ar = min(c["position_cm"][1] for c in roues)
y_mid = (y_av + y_ar) / 2
empattement_cible = cfg["essieu_avant_cm"] - cfg["essieu_arriere_cm"]
echelle = empattement_cible / (y_av - y_ar)
x_mid_paquet = (cfg["essieu_avant_cm"] + cfg["essieu_arriere_cm"]) / 2 / 100.0
me_roue = maillages[roues[0]["nom_maillage"]]
rayon = roues[0]["echelle"][2] * (max(v.co.z for v in me_roue.vertices) - min(v.co.z for v in me_roue.vertices)) / 2   # la roue tourne autour de X : son rayon est sa demi-hauteur
z_sol_ue = roues[0]["position_cm"][2] / 100.0 - rayon   # le bas des roues (mètres)
R90 = Matrix.Rotation(math.radians(90), 4, "Z")


def nom_du_morceau(c):
    n = c["nom_maillage"]
    x, y = c["position_cm"][0], c["position_cm"][1]
    avant_ = y > y_mid
    gauche = x > 0
    if "Wheel" in n:
        return ("ROUE_AV" if avant_ else "ROUE_AR") + ("G" if gauche else "D")
    verre = n.endswith("_Glass") or "_Glass_" in n
    m = re.search(r"Door_0?(\d)", n) or re.search(r"Door_(Left|Right)", n)
    if m:
        cote = "G" if (m.group(1) in ("1", "2", "Left") and gauche) or (m.group(1) not in ("1", "2", "Left") and gauche) else "D"
        cote = "G" if gauche else "D"
        base = ("PORTE_" if avant_ or "Door_Left" in n or "Door_Right" in n else "PORTE_AR_") + cote
        return base + ("_VITRE" if verre else "")
    if "Seats" in n:
        return "INTERIEUR"
    if "Sign" in n:
        return "ENSEIGNE"
    if verre:
        return "CAISSE_VITRE"
    return "CAISSE"


noeuds = []
for c in comp:
    if not c["nom_maillage"]:
        continue
    nm = nom_du_morceau(c)
    noeuds.append((nm, c))
# deux portes avant seulement ont l'ouvrant du jeu : une 2 portes (compacte) a ses portes « Left » et « Right » comme portes avant
noms = [n for n, _ in noeuds]
assert len(set(noms)) == len(noms), f"noms en double : {sorted(n for n in set(noms) if noms.count(n) > 1)}"


def vers_repere(v_m_blender):
    """Un point (mètres, repère Blender du FBX) → repère du jeu : tourné de 90°, mis à l'échelle, posé sur les essieux, sol à z = 0."""
    p = R90 @ v_m_blender
    p = p * echelle
    return p


pivots = {}
objets = {}
for nm, c in noeuds:
    me = maillages[c["nom_maillage"]].copy()
    me.transform(Matrix.Diagonal((*c["echelle"], 1.0)))   # l'échelle du composant (roues de la compacte : 0,9 ; enseigne du taxi : 1,28)
    yaw_b = -math.radians(c["rotation_deg"][2])
    rot = Matrix.Rotation(yaw_b, 4, "Z")
    me.transform(rot)
    pos_b = Vector((c["position_cm"][0] / 100.0, -c["position_cm"][1] / 100.0, c["position_cm"][2] / 100.0))
    pivot = vers_repere(pos_b)
    # le milieu des essieux du modèle (y_mid) devient x = milieu des essieux du paquet
    pivot.x += -(y_mid / 100.0) * echelle + x_mid_paquet
    pivot.z -= z_sol_ue * echelle
    me.transform(R90 @ Matrix.Scale(echelle, 4))
    me.update()
    me.name = nm
    ob = bpy.data.objects.new(nm, me)
    bpy.context.scene.collection.objects.link(ob)
    objets[nm] = ob
    pivots[nm] = pivot
    ob.location = pivot   # pour mesurer ; remis à l'origine à l'export


# la barre de police : un socle noir et deux optiques (gauche rouge, droite bleue), posée sur le toit
police = None
if cfg.get("police"):
    corps = objets["CAISSE"]
    pts = [corps.matrix_world @ v.co for v in corps.data.vertices]
    zs = sorted(p.z for p in pts if abs(p.y) < 0.30 and -0.6 < p.x < 0.3 and p.z > 1.0)
    toit = zs[int(len(zs) * 0.8)]   # le toit (pas l'antenne ni le dôme : 80e centile des points du dessus)
    x_c = -0.05

    def boite(nom, centre, taille, matiere, couleur, emission=0.0):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        for v in bm.verts:
            v.co = Vector((v.co.x * taille[0], v.co.y * taille[1], v.co.z * taille[2]))
        me = bpy.data.meshes.new(nom)
        bm.to_mesh(me)
        bm.free()
        mat = bpy.data.materials.new(matiere)
        mat.use_nodes = True
        p = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        p.inputs["Base Color"].default_value = (*couleur, 1.0)
        me.materials.append(mat)
        ob = bpy.data.objects.new(nom, me)
        bpy.context.scene.collection.objects.link(ob)
        ob.location = centre
        return ob
    socle = boite("RAMPE_socle", Vector((x_c, 0.0, toit + 0.025)), (0.30, 0.90, 0.05), "Rampe_Noir", (0.02, 0.02, 0.02))
    gauche = boite("RAMPE_g", Vector((x_c, 0.225, toit + 0.075)), (0.26, 0.40, 0.05), "Rampe_Optique_Rouge", (1.0, 0.03, 0.03))
    droite = boite("RAMPE_d", Vector((x_c, -0.225, toit + 0.075)), (0.26, 0.40, 0.05), "Rampe_Optique", (0.04, 0.2, 1.0))
    pivot_rampe = Vector((x_c, 0.0, toit + 0.05))
    for o in (socle, gauche, droite):
        o.data.transform(Matrix.Translation(o.location - pivot_rampe))   # sommets dans le repère du pivot de la barre
        o.location = pivot_rampe
    bpy.ops.object.select_all(action="DESELECT")
    for o in (socle, gauche, droite):
        o.select_set(True)
    bpy.context.view_layer.objects.active = socle
    objets["RAMPE"] = socle
    pivots["RAMPE"] = pivot_rampe
    # fusion en un seul objet RAMPE (trois matières)
    bpy.ops.object.join()
    objets["RAMPE"].name = "RAMPE"
    police = {"feux": "barre", "gyrophares_cm": [[round((x_c - 0.2) * 100.0, 2), -27.5, round((toit + 0.09) * 100.0, 2)], [round((x_c - 0.2) * 100.0, 2), 27.5, round((toit + 0.09) * 100.0, 2)]],
              "longueur_m": 0.9, "livree": "patrouille", "texte": ""}

# export : chaque nœud à l'origine (sommets dans le repère de son pivot)
for nm, ob in list(objets.items()):
    ob.location = (0.0, 0.0, 0.0)
bpy.ops.object.select_all(action="SELECT")
os.makedirs(os.path.join(cfg["sortie"], cfg["nom"]), exist_ok=True)
glb = os.path.join(cfg["sortie"], cfg["nom"], cfg["nom"] + "_UE.glb")
bpy.ops.export_scene.gltf(filepath=glb, export_format="GLB", use_selection=True, export_apply=True, export_yup=True, export_image_format="AUTO")

morceaux = {}
parents = {}
tri = 0
for nm, ob in objets.items():
    pts = [Vector(v.co) + pivots[nm] for v in ob.data.vertices]
    morceaux[nm] = {"pivot_m": [round(pivots[nm].x, 5), round(pivots[nm].y, 5), round(pivots[nm].z, 5)],
                    "boite_m": [[round(min(p[i] for p in pts), 4) for i in range(3)], [round(max(p[i] for p in pts), 4) for i in range(3)]]}
    tri += sum(len(p.vertices) - 2 for p in ob.data.polygons)
    if nm.endswith("_VITRE") and nm[:-6] in objets:
        parents[nm] = nm[:-6]
fiche = {"nom": cfg["nom"], "source": "pack Vehicles_Vol1 : " + cfg["voiture"], "pieces": [], "kit_remplace": {}, "retires": [], "morceaux": morceaux,
         "parents": parents, "matieres_caisse": [], "triangles": tri, "pack": True, "echelle": round(echelle, 4), "ligne_paquet": cfg["ligne"],
         "empattement_modele_cm": round(y_av - y_ar, 2), "empattement_paquet_cm": empattement_cible, "police": police,
         "matieres": sorted({m.name for ob in objets.values() for m in ob.data.materials})}
json.dump(fiche, open(os.path.join(cfg["sortie"], cfg["nom"], cfg["nom"] + ".json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
print("ASSEMBLE", cfg["nom"], "échelle", round(echelle, 4), "triangles", tri, "morceaux", sorted(morceaux), flush=True)
