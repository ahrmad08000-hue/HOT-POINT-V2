"""PNJ civils, vérifications 1 et 2 de la méthode (TASKS/TM2-methode-civils.md) : parmi les essais TRELLIS.2 d'un civil (une graine
par dossier essai_<type>_<graine>/objet.glb), garder le meilleur. Blender sans fenêtre :

  blender -b --factory-startup --disable-autoexec --python Tools/pnj/choisir_graine.py -- <dossier du civil>

Pour chaque essai :
  1. contrôle de la sortie (vérification 1) : aucun sommet hors de la boîte [-0,5 ; 0,5], aucune arête de plus de 0,1 (« rideaux ») ;
  2. silhouette de face (caméra orthographique vers +Y, le civil regarde -Y) comparée au masque de l'image d'entrée (rgba.png) :
     mêmes hauteurs, centrées ; « recouvrement » = part du masque couverte par la silhouette (seuil 0,90, vérification 2) et IoU
     (seuil 0,85 : pas de forme en trop) ;
le meilleur IoU parmi les essais qui passent les deux est choisi. Écrit <dossier>/graines.json et <dossier>/graines_<graine>.png
(blanc : les deux ; rouge : image seule ; vert : 3D seule).
"""
import glob
import json
import math
import os
import sys

import bpy
import numpy as np

DOSSIER = os.path.abspath(sys.argv[sys.argv.index("--") + 1])
SEUIL_RECOUVREMENT = 0.90
SEUIL_IOU = 0.85        # civil n°4, graine 7 : 99 % de recouvrement mais IoU 0,50 (forme en trop autour du personnage)
H = 512


def charger_alpha(chemin):
    img = bpy.data.images.load(chemin, check_existing=False)
    w, h = img.size
    px = np.zeros(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    bpy.data.images.remove(img)
    return px.reshape(h, w, 4)[::-1, :, 3] > 0.5          # haut de l'image en premier


def normaliser(masque):
    """Masque recadré, mis à la hauteur H (même échelle en largeur), centré dans une toile H x H."""
    ys, xs = np.nonzero(masque)
    y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    s = H / (y1 - y0)
    toile = np.zeros((H, H), dtype=bool)
    lignes = np.clip((np.arange(H) / s + y0).astype(int), y0, y1 - 1)
    w = int(round((x1 - x0) * s))
    cx = (x0 + x1) / 2
    colonnes = (np.arange(H) - H / 2) / s + cx
    dedans = (colonnes >= x0) & (colonnes < x1)
    toile[:, dedans] = masque[lignes][:, colonnes[dedans].astype(int)]
    return toile, w


def silhouette(glb, sortie_png):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=glb)
    objets = [o for o in bpy.data.objects if o.type == "MESH"]
    sc = bpy.context.scene
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = 1.1
    cam.location, cam.rotation_euler = (0, -3, 0), (math.radians(90), 0, 0)
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.render.film_transparent = True
    sc.render.resolution_x = sc.render.resolution_y = 1024
    sc.render.filepath = sortie_png
    bpy.ops.render.render(write_still=True)
    # contrôle de la sortie de TRELLIS.2 (vérification 1)
    hors, longues, sommets = 0, 0, 0
    for o in objets:
        m = np.array(o.matrix_world)
        co = np.zeros(len(o.data.vertices) * 3)
        o.data.vertices.foreach_get("co", co)
        co = co.reshape(-1, 3) @ m[:3, :3].T + m[:3, 3]
        e = np.zeros(len(o.data.edges) * 2, dtype=np.int64)
        o.data.edges.foreach_get("vertices", e)
        e = e.reshape(-1, 2)
        hors += int((np.abs(co) > 0.51).any(1).sum())
        longues += int((np.linalg.norm(co[e[:, 0]] - co[e[:, 1]], axis=1) > 0.1).sum())
        sommets += len(co)
    return {"sommets": sommets, "hors_boite": hors, "aretes_sup_0_1": longues}


def ecrire_comparaison(a, b, chemin):
    rgb = np.zeros((H, H, 4), dtype=np.float32)
    rgb[..., 3] = 1
    rgb[a & b, :3] = 1
    rgb[a & ~b] = (0.9, 0.1, 0.1, 1)
    rgb[~a & b] = (0.1, 0.8, 0.2, 1)
    img = bpy.data.images.new("comparaison", H, H)
    img.pixels.foreach_set(rgb[::-1].ravel())
    img.filepath_raw = chemin
    img.file_format = "PNG"
    img.save()


masque, largeur_image = normaliser(charger_alpha(os.path.join(DOSSIER, "rgba.png")))
resultats = []
for glb in sorted(glob.glob(os.path.join(DOSSIER, "essai_*", "objet.glb"))):
    essai = os.path.basename(os.path.dirname(glb))
    png = os.path.join(os.path.dirname(glb), "silhouette_face.png")
    r = {"essai": essai, **silhouette(glb, png)}
    sil, largeur_3d = normaliser(charger_alpha(png))
    r["recouvrement"] = round(float((masque & sil).sum() / masque.sum()), 4)
    r["iou"] = round(float((masque & sil).sum() / (masque | sil).sum()), 4)
    r["largeur_3d_sur_image"] = round(largeur_3d / largeur_image, 3)
    r["valide"] = (r["hors_boite"] == 0 and r["aretes_sup_0_1"] == 0 and r["recouvrement"] >= SEUIL_RECOUVREMENT
                   and r["iou"] >= SEUIL_IOU)
    ecrire_comparaison(masque, sil, os.path.join(DOSSIER, f"graines_{essai}.png"))
    resultats.append(r)
    print("PNJ GRAINE", json.dumps(r, ensure_ascii=False))
valides = [r for r in resultats if r["valide"]]
choix = max(valides, key=lambda r: r["iou"])["essai"] if valides else None
json.dump({"seuil_recouvrement": SEUIL_RECOUVREMENT, "seuil_iou": SEUIL_IOU, "essais": resultats, "choix": choix},
          open(os.path.join(DOSSIER, "graines.json"), "w", encoding="utf-8"), indent=1, ensure_ascii=False)
print("PNJ CHOIX", choix)
