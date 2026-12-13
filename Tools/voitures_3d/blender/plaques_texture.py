# -*- coding: utf-8 -*-
"""Plaques fictives sur les textures des voitures de Vehicles_Vol1 (fiche TC1 E24, S2, 13/11) : remplace les plaques « MATTER » du pack par une
plaque inventée du jeu (même fabrication que nettoyer.py : fond blanc, bande bleue sans étoiles, texte noir) et efface les inscriptions « 911 EMERGENCY »
de la police ; les inscriptions « POLICE » et les numéros d'unité restent. Les rectangles sont ceux relevés sur les textures 2048 exportées par
exporter_textures_vol1.py (coordonnées en pixels, origine en haut à gauche). Sans écran :

  blender -b --factory-startup --python Tools/voitures_3d/blender/plaques_texture.py -- <dossier_textures> <dossier_sortie>

Sortie : <dossier_sortie>/<texture>.png (textures retouchées) et plaques.json.
"""
import json
import math
import os
import random
import sys

import bpy
import numpy as np

def srgb_vers_lin(c):
    return [((x + 0.055) / 1.055) ** 2.4 if x > 0.04045 else x / 12.92 for x in c]


def texte_plaque(graine):
    r = random.Random(graine)
    lettres = "ABCDEFGHJKLMNPQRSTVWXYZ"  # format français : sans I, O, U
    while True:
        a = r.choice(lettres) + r.choice(lettres)
        b = r.choice(lettres) + r.choice(lettres)
        if a not in ("SS", "WW") and b != "SS":
            return f"{a}-{r.randint(1, 999):03d}-{b}"


def fabriquer_plaque(texte, chemin_png):
    """Rend la plaque (520 × 110 mm, fond blanc, bande bleue sans étoiles ni lettres, texte noir) en PNG 1040 × 220, sur le processeur."""
    sc = bpy.data.scenes.new("Plaque")
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = 8
    sc.render.resolution_x, sc.render.resolution_y = 1040, 220
    sc.view_settings.view_transform = "Standard"
    w = bpy.data.worlds.new("NoirPlaque")
    sc.world = w
    w.color = (0, 0, 0)

    def matiere_unie(nom, rgb):
        m = bpy.data.materials.new(nom)
        m.use_nodes = True
        nt = m.node_tree
        for n in list(nt.nodes):
            nt.nodes.remove(n)
        e = nt.nodes.new("ShaderNodeEmission")
        e.inputs["Color"].default_value = (*srgb_vers_lin(rgb), 1)
        o = nt.nodes.new("ShaderNodeOutputMaterial")
        nt.links.new(e.outputs[0], o.inputs[0])
        return m

    def rectangle(nom, sx, sy, x, y, z, mat):
        me = bpy.data.meshes.new(nom)
        me.from_pydata([(-sx / 2, -sy / 2, 0), (sx / 2, -sy / 2, 0), (sx / 2, sy / 2, 0), (-sx / 2, sy / 2, 0)], [], [(0, 1, 2, 3)])
        ob = bpy.data.objects.new(nom, me)
        ob.location = (x, y, z)
        me.materials.append(mat)
        sc.collection.objects.link(ob)
        return ob

    rectangle("fond", 0.52, 0.11, 0, 0, 0, matiere_unie("PlaqueBlanc", (0.97, 0.97, 0.97)))
    rectangle("bande", 0.04, 0.11, -0.24, 0, 0.001, matiere_unie("PlaqueBleu", (0.0, 0.2, 0.6)))
    cu = bpy.data.curves.new("txt", "FONT")
    cu.body = texte
    cu.size = 0.075
    cu.align_x = "CENTER"
    cu.align_y = "CENTER"
    t = bpy.data.objects.new("txt", cu)
    t.location = (0.02, 0, 0.002)
    t.data.materials.append(matiere_unie("PlaqueNoir", (0.02, 0.02, 0.02)))
    sc.collection.objects.link(t)
    cam_d = bpy.data.cameras.new("cam")
    cam_d.type = "ORTHO"
    cam_d.ortho_scale = 0.52
    cam = bpy.data.objects.new("cam", cam_d)
    cam.location = (0, 0, 1)
    sc.collection.objects.link(cam)
    sc.camera = cam
    sc.render.filepath = chemin_png
    bpy.ops.render.render(write_still=True, scene=sc.name)
    img = bpy.data.images.load(chemin_png)
    bpy.data.scenes.remove(sc)
    return img




# rectangles relevés sur les textures vues en 1024 (x0, y0, x1, y1), origine en haut à gauche, mis à l'échelle de la taille réelle ; tourne = nombre de demi-tours à donner à la plaque
PLAQUES = {
    "T_MM00588_Presentation_Open_BaseColor": [((308, 93, 472, 126), 0), ((225, 848, 335, 890), 2)],
}
# inscriptions à effacer (rectangles) : remplies par la couleur voisine
EFFACER = {
    "T_MM00588_Presentation_Open_BaseColor": [(630, 185, 712, 275, (0.16, 0.16, 0.17))],
    "T_MM00617_Body_BaseColor": [(120, 500, 155, 545), (450, 780, 500, 805)],
}


def charger(chemin):
    im = bpy.data.images.load(chemin)
    larg, haut = im.size
    px = np.array(im.pixels[:], dtype=np.float32).reshape(haut, larg, 4)   # origine en bas
    return im, px[::-1].copy()   # origine en haut


def enregistrer(im, px, chemin):
    haut, larg = px.shape[:2]
    im.pixels.foreach_set(px[::-1].reshape(-1))
    im.filepath_raw = chemin
    im.file_format = "PNG"
    im.save()


def main():
    ent, sor = sys.argv[sys.argv.index("--") + 1:][:2]
    os.makedirs(sor, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rapport = {}
    for tex in sorted(set(PLAQUES) | set(EFFACER)):
        im, px = charger(os.path.join(ent, tex + ".png"))
        e = px.shape[1] / 1024.0
        for k, (r, tours) in enumerate(PLAQUES.get(tex, [])):
            texte = texte_plaque(f"{tex}-{k}")
            plaque = fabriquer_plaque(texte, os.path.join(sor, f"plaque_{tex}_{k}.png"))
            pw, ph = plaque.size
            pp = np.array(plaque.pixels[:], dtype=np.float32).reshape(ph, pw, 4)[::-1]
            x0, y0, x1, y1 = [int(v * e) for v in r]
            # redimensionnement au plus proche voisin sur le rectangle visé
            ys = (np.arange(y1 - y0) * ph / (y1 - y0)).astype(int)
            xs = (np.arange(x1 - x0) * pw / (x1 - x0)).astype(int)
            pat = pp[ys][:, xs]
            if tours % 2:
                pat = pat[:, ::-1]
            if tours >= 2:
                pat = pat[::-1, ::-1]
            px[y0:y1, x0:x1, :3] = pat[:, :, :3]
            rapport.setdefault(tex, []).append({"plaque": texte, "rect": [int(v * e) for v in r]})
        for rr in EFFACER.get(tex, []):
            x0, y0, x1, y1 = [int(v * e) for v in rr[:4]]
            couleur = np.array(rr[4], dtype=np.float32) if len(rr) > 4 else px[max(0, y0 - 6), max(0, x0 - 6), :3].copy()
            px[y0:y1, x0:x1, :3] = couleur
        enregistrer(im, px, os.path.join(sor, tex + ".png"))
        if im.size[0] > 2048:   # la mémoire de textures à 14 joueurs : 2048 suffit (le pack est en 4096)
            im.scale(2048, 2048)
            im.save()
        print("PLAQUES", tex, rapport.get(tex), flush=True)
    json.dump(rapport, open(os.path.join(sor, "plaques.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)


main()
