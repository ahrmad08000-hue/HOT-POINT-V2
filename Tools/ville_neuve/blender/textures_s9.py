"""S9 decor-ville (11/11) : met les textures fournies (Fab Megascans 2K, itch « Mediterranean Ground and Walls ») au format de la
chaîne des photos (textures.photo) : Saved/Claude/TM3/telechargements/<id>/couleur, normale_dx, rugosite (.png).

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/textures_s9.py

Sources : Saved/Claude/S9/sources/ (Tools/ville_neuve/preparer_s9.py). Hors Git, comme les autres téléchargements ; dans Unreal,
construire.py les range dans /Game/Fab_VilleNeuve/Textures (hors Git, comme les packs).
- Megascans : couleur et rugosité telles quelles ; normales mises au format DirectX d'Unreal : le sens du vert est trouvé par le
  calcul (corrélation entre le vert et la pente de la carte de hauteur fournie), pas supposé.
- Méditerranée (couleur seule, peinte) : relief tiré de la luminance (adoucie), rugosité de 0,72 à 0,92 (creux plus rugueux).
"""
import os
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy  # noqa: E402
import numpy as np  # noqa: E402

import commun as C  # noqa: E402

SOURCES = os.path.normpath(os.path.join(C.SORTIE, "..", "..", "S9", "sources"))
SORTIE = os.path.normpath(os.path.join(C.SORTIE, "..", "telechargements"))
MEGASCANS = {"ms_asphalt_road": "Asphalt_Road_tigkfb3o_2K", "ms_stucco_facade": "Stucco_Facade_tjmgedhg_2K"}
MED = ("earth_cracked_01", "soil_vineyard_02", "floor_pine_01", "floor_cobble_01", "floor_flagstone_01", "wall_drystone_02")
FORCE_RELIEF = {"earth_cracked_01": 5.0, "floor_cobble_01": 7.0, "floor_flagstone_01": 6.0, "wall_drystone_02": 8.0}


def lire(chemin):
    img = bpy.data.images.load(chemin)
    img.colorspace_settings.name = "Non-Color"           # valeurs brutes des octets
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    bpy.data.images.remove(img)
    return px.reshape(h, w, 4)                           # ligne 0 = bas de l'image (Blender)


def ecrire(rgb, chemin):
    h, w = rgb.shape[:2]
    img = bpy.data.images.new(os.path.basename(chemin), w, h, alpha=False)
    img.colorspace_settings.name = "Non-Color"
    px = np.ones((h, w, 4), dtype=np.float32)
    px[..., :3] = np.clip(rgb, 0.0, 1.0)
    img.pixels.foreach_set(px.ravel())
    img.filepath_raw = chemin
    img.file_format = "PNG"
    img.save()
    bpy.data.images.remove(img)


def vert_opengl(normale, hauteur):
    """Vrai si le vert de la carte suit la convention OpenGL. Lignes vers le haut (i croissant) : en OpenGL, vert = -dh/di ;
    en DirectX, vert = +dh/di. On mesure la corrélation."""
    g = normale[..., 1] - normale[..., 1].mean()
    hh = hauteur[..., 0]
    dh = (np.roll(hh, -1, axis=0) - np.roll(hh, 1, axis=0)) * 0.5
    c = float((g * dh).mean() / (g.std() * dh.std() + 1e-9))
    return c < 0, c


def megascans(ident, prefixe):
    src = os.path.join(SOURCES, ident)
    dst = os.path.join(SORTIE, ident)
    os.makedirs(dst, exist_ok=True)
    couleur = lire(os.path.join(src, f"{prefixe}_BaseColor.jpg"))
    ecrire(couleur[..., :3], os.path.join(dst, "couleur.png"))
    rug = lire(os.path.join(src, f"{prefixe}_Roughness.jpg"))
    ecrire(np.repeat(rug[..., :1], 3, axis=2), os.path.join(dst, "rugosite.png"))
    n = lire(os.path.join(src, f"{prefixe}_Normal.jpg"))
    gl, c = vert_opengl(n, lire(os.path.join(src, f"{prefixe}_Displacement.jpg")))
    if gl:
        n[..., 1] = 1.0 - n[..., 1]
    ecrire(n[..., :3], os.path.join(dst, "normale_dx.png"))
    if ident == "ms_stucco_facade":
        # grain d'enduit des façades (construire._enduit) : écart de clarté à la moyenne, centré sur 0,5
        lum = 0.2126 * couleur[..., 0] + 0.7152 * couleur[..., 1] + 0.0722 * couleur[..., 2]
        g = np.clip(0.5 + (lum - lum.mean()) * 1.5, 0.0, 1.0)
        ecrire(np.repeat(g[..., None], 3, axis=2), os.path.join(dst, "grain.png"))
    return f"{ident} : vert {'OpenGL retourné' if gl else 'DirectX gardé'} (corrélation {c:+.3f})"


def flou(a, r=2):
    s = np.zeros_like(a)
    for di in range(-r, r + 1):
        for dj in range(-r, r + 1):
            s += np.roll(np.roll(a, di, axis=0), dj, axis=1)
    return s / (2 * r + 1) ** 2


def mediterranee(nom):
    ident = "med_" + nom
    dst = os.path.join(SORTIE, ident)
    os.makedirs(dst, exist_ok=True)
    c = lire(os.path.join(SOURCES, "med", f"med_{nom}_1024.png"))[..., :3]
    ecrire(c, os.path.join(dst, "couleur.png"))
    lum = 0.2126 * c[..., 0] + 0.7152 * c[..., 1] + 0.0722 * c[..., 2]
    h = flou(lum, 2)
    h = (h - h.min()) / max(1e-6, float(h.max() - h.min()))
    f = FORCE_RELIEF.get(nom, 3.0)
    dhj = (np.roll(h, -1, axis=1) - np.roll(h, 1, axis=1)) * 0.5 * f
    dhi = (np.roll(h, -1, axis=0) - np.roll(h, 1, axis=0)) * 0.5 * f
    nrm = np.stack([-dhj, dhi, np.ones_like(h)], axis=-1)       # DirectX (lignes vers le haut) : vert = +dh/di
    nrm /= np.linalg.norm(nrm, axis=-1, keepdims=True)
    ecrire(0.5 + 0.5 * nrm, os.path.join(dst, "normale_dx.png"))
    r = 0.72 + 0.20 * (1.0 - h)
    ecrire(np.repeat(r[..., None], 3, axis=2), os.path.join(dst, "rugosite.png"))
    # sans couture : le bord gauche continue le bord droit (contrôle simple, l'auteur les dit « seamless »)
    ecart = float(np.abs(c[:, 0] - c[:, -1]).mean())
    return f"{ident} : relief {f}, écart des bords {ecart:.3f}"


# 13/11 (ajout du créateur, consigne §13) : chaussée, trottoirs et bordures du pack CityStreets, exportés de Unreal en PNG par
# Tools/ville_neuve/exporter_textures_packs.py. Textures d'Unreal : normales déjà DirectX (vérifié comme les Megascans, par la
# corrélation avec un relief tiré de la couleur), rugosité = canal R de la carte _RMA (rugosité, métal, occlusion).
CITYSTREETS = {"cs_sidewalk_01": "T_Sidewalk01", "cs_sidewalk_02": "T_Sidewalk02", "cs_sidewalk_03": "T_Sidewalk03",
               "cs_sidewalk_trim": "T_SidewalkTrim", "cs_road_asphalt_01": "T_RoadAsphalt01", "cs_road_asphalt_02": "T_RoadAsphalt02",
               "cs_curbs_01": "T_Curbs01"}


def reduire(a, cote=2048):
    """Moyenne par blocs jusqu'à `cote` px (les textures du pack font 4096 px ; la réserve de textures de la carte déborde déjà :
    2048 px comme nos autres photos)."""
    while a.shape[0] > cote and a.shape[0] % 2 == 0 and a.shape[1] % 2 == 0:
        h, w = a.shape[:2]
        a = a.reshape(h // 2, 2, w // 2, 2, a.shape[2]).mean(axis=(1, 3))
    return a


def citystreets(ident, prefixe):
    src = os.path.join(SOURCES, "citystreets")
    if not os.path.exists(os.path.join(src, f"{prefixe}_BC.png")):
        return f"{ident} : absente (lancer exporter_textures_packs dans Unreal)"
    dst = os.path.join(SORTIE, ident)
    os.makedirs(dst, exist_ok=True)
    couleur = reduire(lire(os.path.join(src, f"{prefixe}_BC.png")))
    ecrire(couleur[..., :3], os.path.join(dst, "couleur.png"))
    rma = reduire(lire(os.path.join(src, f"{prefixe}_RMA.png")))
    ecrire(np.repeat(rma[..., :1], 3, axis=2), os.path.join(dst, "rugosite.png"))
    n = reduire(lire(os.path.join(src, f"{prefixe}_N.png")))
    lum = 0.2126 * couleur[..., 0] + 0.7152 * couleur[..., 1] + 0.0722 * couleur[..., 2]
    gl, c = vert_opengl(n, np.repeat(flou(lum, 2)[..., None], 3, axis=2))
    if gl and abs(c) > 0.05:                     # retourné seulement si la mesure est nette (sinon : DirectX d'Unreal gardé)
        n[..., 1] = 1.0 - n[..., 1]
    ecrire(n[..., :3], os.path.join(dst, "normale_dx.png"))
    return (f"{ident} : {couleur.shape[1]} px, vert {'OpenGL retourné' if gl and abs(c) > 0.05 else 'DirectX gardé'} "
            f"(corrélation {c:+.3f}), couleur moyenne {tuple(round(float(v), 3) for v in couleur[..., :3].mean(axis=(0, 1)))}")


def main():
    if not os.path.isdir(SOURCES):
        raise SystemExit("lancer d'abord Tools/ville_neuve/preparer_s9.py")
    if "--citystreets" in sys.argv:
        lignes = [citystreets(i, p) for i, p in CITYSTREETS.items()]
        for l in lignes:
            print("S9 textures :", l)
        return
    lignes = [megascans(i, p) for i, p in MEGASCANS.items()] + [mediterranee(n) for n in MED] + \
        [citystreets(i, p) for i, p in CITYSTREETS.items()]
    for l in lignes:
        print("S9 textures :", l)
    with open(os.path.join(os.path.dirname(SOURCES), "textures_s9.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lignes) + "\n")


if __name__ == "__main__":
    main()
