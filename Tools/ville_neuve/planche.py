"""Planche d'images (fiche TASKS/TM3-ville-neuve.md, boucle noter-corriger) : plusieurs photos côte à côte, réduites.

Lancé par le Python de Blender (le Python du système n'a ni numpy ni PIL) :
    blender -b --factory-startup --python-exit-code 1 --python Tools/ville_neuve/planche.py -- \
        <sortie.png|.jpg> <colonnes> <largeur_tuile> <image1>[@x0,y0,x1,y1] <image2> ...

Chaque image est réduite à la largeur demandée (proportions gardées, hauteur de la première image) puis rangée
de gauche à droite et de haut en bas. Sortie en PNG ou JPEG selon l'extension.
"""
import os
import sys

import bpy
import numpy as np


def charger(chemin, largeur):
    """chemin[@x0,y0,x1,y1] : recadrage facultatif en fractions de l'image (0 à 1, origine en haut à gauche)."""
    cadre = None
    if "@" in chemin:
        chemin, c = chemin.rsplit("@", 1)
        cadre = [float(v) for v in c.split(",")]
    im = bpy.data.images.load(os.path.abspath(chemin))
    w, h = im.size
    px = np.array(im.pixels[:], dtype=np.float32).reshape(h, w, 4)
    bpy.data.images.remove(im)
    if cadre:
        x0, y0, x1, y1 = cadre
        px = px[int(h * (1 - y1)):int(h * (1 - y0)), int(w * x0):int(w * x1)]   # les lignes de Blender partent du bas
        h, w = px.shape[:2]
    hauteur = max(1, round(h * largeur / w))
    tmp = bpy.data.images.new("tmp", w, h)
    tmp.pixels[:] = px.ravel()
    tmp.scale(largeur, hauteur)
    px = np.array(tmp.pixels[:], dtype=np.float32).reshape(hauteur, largeur, 4)
    bpy.data.images.remove(tmp)
    return px


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    sortie, colonnes, largeur = args[0], int(args[1]), int(args[2])
    images = [a for a in args[3:] if os.path.exists(a.rsplit("@", 1)[0])]
    manquantes = [a for a in args[3:] if not os.path.exists(a.rsplit("@", 1)[0])]
    if manquantes:
        print("ABSENTES", manquantes)
    if not images:
        raise SystemExit("aucune image")
    tuiles = [charger(a, largeur) for a in images]
    h = tuiles[0].shape[0]
    lignes = (len(tuiles) + colonnes - 1) // colonnes
    marge = 4
    W = colonnes * largeur + (colonnes - 1) * marge
    H = lignes * h + (lignes - 1) * marge
    fond = np.ones((H, W, 4), dtype=np.float32)
    fond[..., :3] = 0.08
    for k, t in enumerate(tuiles):
        r, c = divmod(k, colonnes)
        th = min(h, t.shape[0])
        y = H - (r * (h + marge)) - h                   # les pixels de Blender partent du bas
        x = c * (largeur + marge)
        fond[y + h - th:y + h, x:x + largeur] = t[t.shape[0] - th:, :largeur]
    im = bpy.data.images.new("planche", W, H)
    im.pixels[:] = fond.ravel()
    im.filepath_raw = os.path.abspath(sortie)
    jpeg = sortie.lower().endswith((".jpg", ".jpeg"))
    im.file_format = "JPEG" if jpeg else "PNG"
    im.save(quality=85) if jpeg else im.save()
    print("PLANCHE", im.filepath_raw, W, "x", H, len(tuiles), "images")


main()
