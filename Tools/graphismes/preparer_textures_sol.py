"""T10 (19/12), étape B : prépare les textures de sol dessinées par ChatGPT pour Unreal (Python avec PIL et numpy).

  <python avec PIL> -I Tools/graphismes/preparer_textures_sol.py <dossier des PNG> <dossier de sortie>

Pour chaque image : bords rendus continus (fondu croisé avec l'image décalée, seulement si la couture se voit), grands écarts de lumière
retirés (sinon la répétition se voit), puis deux textures : <nom>_C (couleur divisée par sa moyenne, 0,5 = neutre : la teinte reste
réglée par la matière) et <nom>_R (rouge et vert : relief, bleu : brillance, alpha absent). Écrit aussi coutures.json : saut au bord / saut moyen.
"""
import json
import os
import sys
import numpy as np
from PIL import Image

ENTREE, SORTIE = sys.argv[1:3]
TAILLE = 1024
FORCE = {"bitume": 2.2, "trottoir": 2.6, "dalle": 2.6, "herbe": 3.0, "pierre_bordure": 2.2}
DALLES = ("trottoir", "dalle")      # joints alignés sur les bords : aucun fondu, il doublerait les joints


def flou(a, r):
    """flou répétable (bords reliés), par la transformée de Fourier"""
    h, w = a.shape[:2]
    fy, fx = np.fft.fftfreq(h)[:, None], np.fft.fftfreq(w)[None, :]
    g = np.exp(-2 * (np.pi * r) ** 2 * (fx ** 2 + fy ** 2))
    return np.real(np.fft.ifft2(np.fft.fft2(a, axes=(0, 1)) * (g if a.ndim == 2 else g[..., None]), axes=(0, 1)))


def couture(l):
    bord = (np.abs(l[:, 0] - l[:, -1]).mean() + np.abs(l[0] - l[-1]).mean()) / 2
    dedans = (np.abs(np.diff(l, axis=1)).mean() + np.abs(np.diff(l, axis=0)).mean()) / 2
    return float(bord / max(dedans, 1e-6))


def relier(a):
    """fondu croisé : près des bords, on prend l'image décalée d'une demi-largeur (dont le milieu est continu)"""
    n = a.shape[0]
    for axe in (0, 1):
        dec = np.roll(a, n // 2, axis=axe)
        d = np.minimum(np.arange(n), n - 1 - np.arange(n)) / (n * 0.12)
        k = np.clip(d, 0, 1)
        k = k * k * (3 - 2 * k)
        k = k[:, None, None] if axe == 0 else k[None, :, None]
        a = a * k + dec * (1 - k)
    return a


bilan = {}
os.makedirs(SORTIE, exist_ok=True)
for nom, force in FORCE.items():
    im = Image.open(os.path.join(ENTREE, nom + ".png")).convert("RGB")
    c = min(im.size)
    im = im.crop(((im.width - c) // 2, (im.height - c) // 2, (im.width + c) // 2, (im.height + c) // 2)).resize((TAILLE, TAILLE), Image.LANCZOS)
    a = np.asarray(im, np.float64) / 255
    lin = np.where(a <= 0.04045, a / 12.92, ((a + 0.055) / 1.055) ** 2.4)
    avant = couture(lin.mean(2))
    if nom not in DALLES:
        lin = relier(lin)
    large = flou(lin.mean(2), TAILLE * 0.09)
    lin = lin / (large[..., None] / large.mean())
    apres = couture(lin.mean(2))
    moy = lin.reshape(-1, 3).mean(0)
    neutre = np.clip(lin / moy * 0.5, 0, 1)
    Image.fromarray((neutre ** (1 / 2.2) * 255 + 0.5).astype(np.uint8)).save(os.path.join(SORTIE, nom + "_C.png"))
    h = flou(lin.mean(2), 0.8)
    h = h / h.mean()
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * force
    gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * force
    inv = 1 / np.sqrt(gx ** 2 + gy ** 2 + 1)
    rug = np.clip(0.5 - (flou(h, 2) - 1) * 0.6, 0, 1)          # creux plus mats, grains polis plus brillants
    r = np.stack([-gx * inv * 0.5 + 0.5, -gy * inv * 0.5 + 0.5, rug], 2)
    Image.fromarray((np.clip(r, 0, 1) * 255 + 0.5).astype(np.uint8)).save(os.path.join(SORTIE, nom + "_R.png"))
    bilan[nom] = {"couture_avant": round(avant, 2), "couture_apres": round(apres, 2), "moyenne_lin": [round(float(x), 3) for x in moy]}
json.dump(bilan, open(os.path.join(SORTIE, "coutures.json"), "w"), indent=1)
print(json.dumps(bilan, indent=1))
