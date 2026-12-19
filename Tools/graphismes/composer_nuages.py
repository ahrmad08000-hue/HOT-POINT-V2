"""T10 (19/12) : assemble les bancs de nuages de ChatGPT (fond noir) en un panorama du ciel, 360° x 72° (de -2° à 70° au-dessus de l'horizon).

  <python avec PIL> -I Tools/graphismes/composer_nuages.py <dossier des bancs> <sortie.png>

Transparence : la clarté (le fond est noir, les nuages ne descendent pas sous 45 %) ; couleur rendue pleine (division par la transparence) pour
qu'aucun liseré noir ne reste ; bords gauche et droit reliés. Sortie : PNG avec transparence, 8192 x 2048.
"""
import sys
import numpy as np
from PIL import Image

ENTREE, SORTIE = sys.argv[1:3]
L, H, BAS, HAUT = 8192, 2048, -2.0, 70.0
# chaque nuage : banc, cadre (x0, x1, y0, y1 en parts de l'image)
NUAGES = {"grand": (1, .10, .90, .15, .80), "moyen_a": (2, .13, .385, .455, .76), "moyen_b": (2, .365, .67, .17, .565), "petit_c": (2, .66, .83, .56, .78),
          "tour": (3, .34, .675, .14, .86), "petit_d": (3, .655, .83, .44, .63), "petit_e": (3, .20, .325, .65, .81), "petit_f": (4, .22, .38, .26, .45),
          "petit_g": (4, .43, .615, .29, .50), "petit_h": (4, .52, .67, .55, .72)}
# nuage, azimut du centre (°), base (°), largeur apparente (°), miroir : horizon, milieu, haut ; écrit à la main pour laisser du ciel bleu
POSES = [("petit_g", 25, 47, 17, 0), ("moyen_a", 70, 40, 21, 1), ("petit_h", 118, 50, 15, 0), ("moyen_b", 165, 43, 24, 0), ("petit_f", 212, 48, 15, 1), ("moyen_a", 255, 41, 22, 0),
         ("petit_g", 300, 46, 18, 1), ("moyen_b", 342, 42, 22, 1),
         ("moyen_b", 8, 17, 34, 0), ("petit_d", 44, 22, 18, 0), ("moyen_a", 84, 18, 30, 0), ("petit_c", 112, 25, 18, 1), ("moyen_b", 143, 16, 36, 1), ("petit_e", 178, 24, 16, 0),
         ("moyen_a", 205, 19, 30, 1), ("moyen_b", 246, 15, 34, 0), ("petit_c", 278, 24, 20, 0), ("moyen_a", 312, 17, 32, 0), ("petit_d", 338, 26, 17, 1),
         ("grand", 30, .8, 60, 0), ("tour", 76, 1.5, 24, 0), ("grand", 118, .5, 52, 1), ("petit_c", 152, 5, 20, 0), ("grand", 186, 1, 62, 0), ("tour", 231, 1, 26, 1),
         ("grand", 272, .6, 56, 1), ("petit_d", 303, 6, 18, 0), ("grand", 336, 1.2, 48, 0)]
toile = np.zeros((H, L, 4), np.float32)


def nuage(nom):
    n, x0, x1, y0, y1 = NUAGES[nom]
    a = np.asarray(Image.open(f"{ENTREE}/banc_{n}.png").convert("RGB"), np.float32) / 255
    h, w = a.shape[:2]
    a = a[int(y0 * h):int(y1 * h), int(x0 * w):int(x1 * w)]
    clarte = a.max(2)
    al = np.clip((clarte - 0.10) / 0.45, 0, 1)
    al = al * al * (3 - 2 * al)
    coul = np.clip(a / np.maximum(clarte, 1e-3)[..., None] * np.maximum(clarte, 0.92 - 0.26 * al)[..., None], 0, 1)      # aucun liseré sombre
    k = al > 0.2
    ys, xs = np.where(k.any(1))[0], np.where(k.any(0))[0]
    m = 6
    c = slice(max(0, ys.min() - m), ys.max() + m), slice(max(0, xs.min() - m), xs.max() + m)
    b = np.dstack([coul, al])[c]
    if nom == "moyen_a":                                          # le coin du nuage voisin
        b[: int(b.shape[0] * .40), int(b.shape[1] * .86):, 3] = 0
    t = 8                                                         # cadre fondu : aucune coupe nette
    y, x = np.mgrid[0:b.shape[0], 0:b.shape[1]]
    b[..., 3] *= np.clip(np.minimum(np.minimum(x, b.shape[1] - 1 - x), np.minimum(y, b.shape[0] - 1 - y)) / t, 0, 1)
    return b


for nom, az, base, large, miroir in POSES:
    b = nuage(nom)
    if miroir:
        b = b[:, ::-1]
    ratio = b.shape[0] / b.shape[1]
    w = int(L * large / 360 / np.cos(np.radians(base + large * ratio / 2)))       # en hauteur, le panorama se resserre
    h = int(large * ratio * (0.8 if base > 30 else 1.0) / (HAUT - BAS) * H)
    b[..., :3] *= b[..., 3:]
    pm = np.clip(np.dstack([np.asarray(Image.fromarray(b[..., k]).resize((w, h), Image.BICUBIC)) for k in range(4)]), 0, 1)
    y1 = int(H * (HAUT - base) / (HAUT - BAS))
    y0 = max(0, y1 - h)
    pm = pm[h - (y1 - y0):]
    xs = (np.arange(w) + int(L * az / 360) - w // 2) % L
    toile[y0:y1, xs] = pm + toile[y0:y1, xs] * (1 - pm[..., 3:])
al = toile[..., 3:]
rgb = np.where(al > 1e-3, toile[..., :3] / np.maximum(al, 1e-3), np.array([0.85, 0.78, 0.76], np.float32))
Image.fromarray((np.clip(np.dstack([rgb, al]), 0, 1) * 255 + 0.5).astype(np.uint8), "RGBA").save(SORTIE)
print("panorama", (al > 0.5).mean(), "du ciel couvert")
