"""PNJ civils, contrôle chiffré de la vérification 4 (TASKS/TM2-methode-civils.md), sans Unreal à l'écran : le repos, la marche, la
course et le saut du mannequin sont appliqués au civil tel qu'il est enregistré dans Unreal et au mannequin, avec les matrices de
peau calculées par Unreal (Tools/pnj/sortir_poids.py : points, triangles, poids, matrices par os et par instant ; peau linéaire comme
le moteur : somme des poids x matrices). On mesure la déformation des arêtes (longueur dans la pose / longueur au repos). Le
mannequin sert de témoin : un civil bien pesé se déforme comme lui. Blender sans fenêtre :

  blender -b --factory-startup --disable-autoexec --python Tools/pnj/etirement.py -- <dossier du civil>

Écrit <dossier>/unreal/etirement.json et <dossier>/unreal/pose_<animation>_<instant>.png (civil à gauche, mannequin à droite, de
face ; puis de profil), aux poses les plus fortes de chaque animation.
"""
import json
import math
import os
import sys

import bpy
import numpy as np

DOSSIER = os.path.abspath(sys.argv[sys.argv.index("--") + 1])
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SORTIE = os.path.join(DOSSIER, "unreal")
FORT = 1.5      # arête déformée : plus de 50 % plus longue, ou moitié moins longue


def charger(fichier):
    d = json.load(open(fichier, encoding="utf-8"))
    pts = np.array(d["points"], dtype=np.float64)
    tri = np.array(d["triangles"], dtype=np.int64)
    n = len(pts)
    W = np.zeros((n, len(d["os"])))
    for vid, ws in enumerate(d["poids"]):
        for i, w in ws:
            W[vid, i] = w
    e = np.sort(np.r_[tri[:, [0, 1]], tri[:, [1, 2]], tri[:, [2, 0]]], axis=1)
    e = np.unique(e, axis=0)
    l0 = np.linalg.norm(pts[e[:, 0]] - pts[e[:, 1]], axis=1)
    e, l0 = e[l0 > 0.01], l0[l0 > 0.01]           # arêtes de moins de 0,1 mm : sans signification
    return {"d": d, "pts": pts, "tri": tri, "W": W, "E": e, "L0": l0,
            "dominant": [d["os"][int(np.argmax(W[v]))]["nom"] if W[v].any() else "" for v in range(n)]}


def peau(m, matrices):
    M = np.array(matrices)                         # (os, 4, 4), convention d'Unreal : point ligne x matrice
    h = np.c_[m["pts"], np.ones(len(m["pts"]))]
    sortie = np.zeros((len(h), 3))
    for i in np.nonzero(m["W"].any(0))[0]:
        w = m["W"][:, i]
        k = w > 0
        sortie[k] += w[k, None] * (h[k] @ M[i])[:, :3]
    return sortie


def mesurer(m, p):
    r = np.linalg.norm(p[m["E"][:, 0]] - p[m["E"][:, 1]], axis=1) / m["L0"]
    return r


civil = charger(os.path.join(SORTIE, "maillage.json"))
manny = charger(os.path.join(RACINE, "Saved", "Claude", "PNJ", "mannequin", "maillage.json"))
bilan = {"animations": {}}
extremes = {}
for anim, liste in civil["d"]["poses"].items():
    res = []
    for k, (pc, pm) in enumerate(zip(liste, manny["d"]["poses"][anim])):
        rc, rm = mesurer(civil, peau(civil, pc["matrices"])), mesurer(manny, peau(manny, pm["matrices"]))
        res.append({"instant": pc["instant"],
                    "civil_part": round(float(((rc > FORT) | (rc < 1 / FORT)).mean()), 5),
                    "mannequin_part": round(float(((rm > FORT) | (rm < 1 / FORT)).mean()), 5),
                    "civil_p99": round(float(np.percentile(np.abs(np.log(rc)), 99)), 4),
                    "mannequin_p99": round(float(np.percentile(np.abs(np.log(rm)), 99)), 4),
                    "civil_pire": round(float(np.exp(np.abs(np.log(rc)).max())), 2)})
    bilan["animations"][anim] = res
    # la pose la plus forte de l'animation (plus grande déformation du mannequin) : pour les images
    extremes[anim] = max(range(len(res)), key=lambda k: res[k]["mannequin_p99"])

# zones du civil où les arêtes se déforment plus que chez le mannequin (toutes poses confondues)
pire = np.ones(len(civil["E"]))
for anim, liste in civil["d"]["poses"].items():
    for pc in liste:
        r = mesurer(civil, peau(civil, pc["matrices"]))
        pire = np.where(np.abs(np.log(r)) > np.abs(np.log(pire)), r, pire)
zones = {}
for a in np.nonzero((pire > FORT) | (pire < 1 / FORT))[0]:
    z = civil["dominant"][civil["E"][a, 0]]
    zones[z] = zones.get(z, 0) + 1
bilan["civil_aretes"] = int(len(civil["E"]))
bilan["civil_aretes_deformees"] = int(((pire > FORT) | (pire < 1 / FORT)).sum())
bilan["civil_zones"] = dict(sorted(zones.items(), key=lambda kv: -kv[1])[:10])
bilan["repos_controle"] = {"civil_ecart_max_cm": round(float(np.abs(peau(civil, [np.eye(4).tolist()] * len(civil["d"]["os"]))
                                                                    - civil["pts"]).max()), 4)}

# images (repère d'Unreal en cm -> Blender en m, comme l'export FBX d'Unreal : y retourné)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
objets = {}
for nom, m, dx in (("civil", civil, 0.0), ("mannequin", manny, 1.3)):
    me = bpy.data.meshes.new(nom)
    me.from_pydata((m["pts"] * [0.01, -0.01, 0.01] + [dx, 0, 0]).tolist(), [], m["tri"].tolist())
    ob = bpy.data.objects.new(nom, me)
    sc.collection.objects.link(ob)
    objets[nom] = (ob, m, dx)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type = "ORTHO"
sc.render.engine = "BLENDER_WORKBENCH"
sc.display.shading.light = "STUDIO"
sc.display.shading.color_type = "SINGLE"
sc.render.resolution_x, sc.render.resolution_y = 900, 700
images = []
for anim, k in extremes.items():
    boites = {}
    for nom, (ob, m, dx) in objets.items():
        p = peau(m, m["d"]["poses"][anim][k]["matrices"]) * [0.01, -0.01, 0.01] + [dx, 0, 0]
        ob.data.vertices.foreach_set("co", p.ravel())
        ob.data.update()
        boites[nom] = (p.min(0), p.max(0))
    # cadrage sur les personnages posés (les animations du mannequin avancent : mouvement de la racine)
    tout = (np.minimum(boites["civil"][0], boites["mannequin"][0]), np.maximum(boites["civil"][1], boites["mannequin"][1]))
    for vue, (lo, hi) in (("face", tout), ("profil", boites["civil"])):
        c = (lo + hi) / 2
        if vue == "face":
            cam.location, cam.rotation_euler = (c[0], c[1] - 6, c[2]), (math.radians(90), 0, 0)
            cam.data.ortho_scale = 1.15 * max(hi[0] - lo[0], hi[2] - lo[2]) * 1.0
        else:
            cam.location, cam.rotation_euler = (c[0] + 6, c[1], c[2]), (math.radians(90), 0, math.radians(90))
            cam.data.ortho_scale = 1.15 * max(hi[1] - lo[1], hi[2] - lo[2]) * 900 / 700
        objets["mannequin"][0].hide_render = vue == "profil"
        sc.render.filepath = os.path.join(SORTIE, f"pose_{anim}_{k}_{vue}.png")
        bpy.ops.render.render(write_still=True)
        images.append(sc.render.filepath)
bilan["images"] = images
json.dump(bilan, open(os.path.join(SORTIE, "etirement.json"), "w", encoding="utf-8"), indent=1, ensure_ascii=False)
resume = {a: {"civil_part_max": max(x["civil_part"] for x in r), "mannequin_part_max": max(x["mannequin_part"] for x in r),
              "civil_p99_max": max(x["civil_p99"] for x in r), "mannequin_p99_max": max(x["mannequin_p99"] for x in r)}
          for a, r in bilan["animations"].items()}
print("PNJ ETIREMENT", json.dumps({"resume": resume, "zones": bilan["civil_zones"], "repos": bilan["repos_controle"],
                                   "deformees": bilan["civil_aretes_deformees"], "aretes": bilan["civil_aretes"]}, ensure_ascii=False))
