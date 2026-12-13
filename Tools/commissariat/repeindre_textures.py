"""Repeint les textures du pack du poste de police qui portent des marques, des symboles réels, de l'anglais ou des
personnes réalistes (fiche TASKS/T08c-commissariat.md, E18, lignes E18c à E18k).

  "C:\\Program Files\\Blender Foundation\\Blender 5.2\\5.2\\python\\bin\\python.exe" -I -B Tools/commissariat/repeindre_textures.py

Python de Blender (il a numpy), sans ouvrir Blender. Lit les images sources du pack (D:\\Hot Point\\Assette\\QAPoliceStation,
images seulement : règle du créateur, aucun texte du pack lu) et écrit Saved/Claude/Commissariat/repeint/<Texture>.png, que
Tools/commissariat/pack_police.py (commande « repeindre ») réimporte à la place des textures d'origine.
Lettres : les capitales à traits de la carte (_CAPITALES de Tools/ville_neuve/blender/facades.py, lues sans importer Blender).
Zones : fractions de la taille de l'image, relevées sur les aperçus du 06/11 ; un aperçu réduit de chaque résultat est écrit
dans Saved/Claude/Commissariat/repeint/apercus/ pour la vérification.
"""
import ast
import math
import os
import struct
import sys
import zlib

import numpy as np

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PACK = r"D:\Hot Point\Assette\QAPoliceStation\Textures"
SORTIE = os.path.join(RACINE, "Saved", "Claude", "Commissariat", "repeint")

# couleurs du drapeau de la ville neuve (Tools/ville_neuve/blender/batiments.py l.863-864)
BLEU, BLANC, ROUGE = (0x1F, 0x3C, 0x8C), (0xF1, 0xF1, 0xEC), (0xCF, 0x2A, 0x30)
VERT_SECOURS = (0x00, 0x9A, 0x44)    # vert de sécurité des sorties de secours (ISO 7010 E001, étude [92])


# ------------------------------------------------------------------ images
def lire_tga(chemin):
    with open(chemin, "rb") as f:
        h = f.read(18)
        idlen, itype, w, hgt, bpp, desc = h[0], h[2], *struct.unpack("<HH", h[12:16]), h[16], h[17]
        if itype not in (2, 3):
            raise SystemExit(f"{chemin} : TGA compressé (type {itype}), non pris en charge")
        f.seek(18 + idlen)
        n = bpp // 8
        a = np.frombuffer(f.read(w * hgt * n), dtype=np.uint8).reshape(hgt, w, n).copy()
    if not desc & 0x20:
        a = a[::-1]                                    # origine en bas : on remet le haut en haut
    if n >= 3:
        a[..., :3] = a[..., 2::-1][..., :3]            # BGR -> RGB
    return a


def ecrire_png(chemin, a):
    hgt, w, n = a.shape
    couleur = {3: 2, 4: 6}[n]
    brut = b"".join(b"\x00" + a[y].tobytes() for y in range(hgt))

    def bloc(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    with open(chemin, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + bloc(b"IHDR", struct.pack(">IIBBBBB", w, hgt, 8, couleur, 0, 0, 0))
                + bloc(b"IDAT", zlib.compress(brut, 6)) + bloc(b"IEND", b""))


def apercu(chemin, a, cible=512):
    pas = max(1, max(a.shape[:2]) // cible)
    ecrire_png(chemin, np.ascontiguousarray(a[::pas, ::pas, :3]))


def flou(a, r):
    """Flou en boîte de rayon r (sommes cumulées, séparable), en flottants."""
    a = a.astype(np.float32)
    for axe in (0, 1):
        n = a.shape[axe]
        c = np.cumsum(np.pad(a, [(r + 1, r) if k == axe else (0, 0) for k in range(a.ndim)], mode="edge"), axis=axe)
        haut = np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), axis=axe)
        bas = np.take(c, np.arange(0, n), axis=axe)
        a = (haut - bas) / (2 * r + 1)
    return a


def boite(a, fx0, fy0, fx1, fy1):
    hgt, w = a.shape[:2]
    return int(fx0 * w), int(fy0 * hgt), int(fx1 * w), int(fy1 * hgt)


def dilater(m, r):
    return flou(m.astype(np.float32)[..., None], r)[..., 0] > 0.01 if r > 0 else m


def boucher(z, masque, r):
    """Remplit les pixels masqués par la moyenne des pixels non masqués voisins (convolution normalisée), en élargissant
    le voisinage tant qu'il reste des trous."""
    while masque.any() and r < max(z.shape[:2]):
        w = (~masque).astype(np.float32)[..., None]
        num, den = flou(z * w, r), flou(w, r)
        ok = masque & (den[..., 0] > 0.05)
        z[ok] = (num / np.maximum(den, 1e-6))[ok]
        masque = masque & ~ok
        r *= 2
    return z


def effacer_texte(a, b, r=24, seuil=18, passes=3, marge=2):
    """Dans la boîte b, trouve les pixels qui s'écartent du fond (lettres, dessins fins) et les bouche avec le fond voisin."""
    x0, y0, x1, y1 = b
    z = a[y0:y1, x0:x1, :3].astype(np.float32)
    masque = np.zeros(z.shape[:2], bool)
    for _ in range(passes):
        w = (~masque).astype(np.float32)[..., None]
        fond = flou(z * w, r) / np.maximum(flou(w, r), 1e-6)
        masque = dilater(np.abs(z - fond).max(axis=2) > seuil, marge)
    z = boucher(z, masque, max(4, r // 2))
    a[y0:y1, x0:x1, :3] = np.clip(z, 0, 255).astype(np.uint8)


def remplir_bord(a, b):
    """Remplit la boîte b avec la couleur médiane de son bord (efface un motif plus grand que le flou)."""
    x0, y0, x1, y1 = b
    bord = np.concatenate([a[y0, x0:x1, :3], a[y1 - 1, x0:x1, :3], a[y0:y1, x0, :3], a[y0:y1, x1 - 1, :3]])
    a[y0:y1, x0:x1, :3] = np.median(bord, axis=0).astype(np.uint8)


def flouter(a, b, r):
    x0, y0, x1, y1 = b
    a[y0:y1, x0:x1, :3] = np.clip(flou(a[y0:y1, x0:x1, :3], r), 0, 255).astype(np.uint8)


# ------------------------------------------------------------------ lettres
def capitales():
    src = open(os.path.join(RACINE, "Tools", "ville_neuve", "blender", "facades.py"), encoding="utf-8").read()
    for noeud in ast.parse(src).body:
        if isinstance(noeud, ast.Assign) and getattr(noeud.targets[0], "id", "") == "_CAPITALES":
            return eval(compile(ast.Expression(noeud.value), "facades.py", "eval"), {"math": math})
    raise SystemExit("_CAPITALES introuvable dans facades.py")


LETTRES = capitales()


def texte(a, mot, b, couleur, quart=0, epais=0.09):
    """Écrit `mot` (capitales) centré dans la boîte b, tourné de quart x 90° (sens trigonométrique), bords adoucis."""
    x0, y0, x1, y1 = b
    bw, bh = x1 - x0, y1 - y0
    lw, lh = (bh, bw) if quart % 2 else (bw, bh)       # taille de la zone avant rotation
    pas = [(0.18 if c == "I" else 0.5 if c == " " else 0.66) + 0.2 for c in mot]
    larg = sum(pas) - 0.2
    haut = min(lh * 0.62, lw * 0.9 / larg)             # hauteur de lettre (pixels)
    traits, cx = [], (lw - larg * haut) / 2
    cy = (lh - haut) / 2
    for c, p in zip(mot, pas):
        l_ = (0.18 if c == "I" else 0.66) * haut
        for ligne in LETTRES.get(c, []):
            traits.append([(cx + (u * l_ if c != "I" else 0.09 * haut), cy + (1 - v) * haut) for u, v in ligne])
        cx += p * haut
    yy, xx = np.mgrid[0:lh, 0:lw].astype(np.float32) + 0.5
    d = np.full((lh, lw), 1e9, np.float32)
    for ligne in traits:
        for (px0, py0), (px1, py1) in zip(ligne[:-1], ligne[1:]):
            vx, vy = px1 - px0, py1 - py0
            t_ = np.clip(((xx - px0) * vx + (yy - py0) * vy) / max(vx * vx + vy * vy, 1e-6), 0, 1)
            d = np.minimum(d, np.hypot(xx - (px0 + t_ * vx), yy - (py0 + t_ * vy)))
    e = epais * haut
    m = np.clip((e + 0.75 - d) / 1.5, 0, 1)
    m = np.rot90(m, quart)
    z = a[y0:y1, x0:x1, :3].astype(np.float32)
    z = z * (1 - m[..., None]) + np.array(couleur, np.float32) * m[..., None]
    a[y0:y1, x0:x1, :3] = np.clip(z, 0, 255).astype(np.uint8)
    return m


# ------------------------------------------------------------------ textures
def source(dossier, nom):
    return lire_tga(os.path.join(PACK, dossier, nom + ".tga"))


def drapeau():
    a = source("Flag", "T_Flag_bc")
    hgt, w = a.shape[:2]
    rgb = a[..., :3].astype(np.int16)
    orange = (rgb[..., 0] > 170) & (rgb[..., 1] > 110) & (rgb[..., 1] < 205) & (rgb[..., 2] < 100)
    gauche = ~orange[:, : int(0.86 * w)]
    lignes = gauche.mean(axis=1) > 0.8
    zones, debut = [], None
    for y, v in enumerate(list(lignes) + [False]):
        if v and debut is None:
            debut = y
        elif not v and debut is not None:
            if y - debut > 0.1 * hgt:
                zones.append((debut, y))
            debut = None
    for y0, y1 in zones:
        cols = gauche[y0:y1].mean(axis=0) > 0.8
        xs = np.nonzero(cols)[0]
        x0, x1 = int(xs.min()), int(xs.max()) + 1
        bandes = np.zeros((y1 - y0, x1 - x0, 3), np.float32)
        tiers = (x1 - x0) / 3
        for k, c in enumerate((BLEU, BLANC, ROUGE)):               # bleu côté mât (le canton américain y était)
            bandes[:, int(k * tiers):int((k + 1) * tiers)] = c
        a[y0:y1, x0:x1, :3] = np.clip(bandes, 0, 255).astype(np.uint8)
    print(f"T_Flag_bc : {len(zones)} drapeaux repeints")
    return "T_Flag_bc", a, len(zones) == 2


def insigne():
    a = source("PoliceBadge", "T_PoliceBadge_bc")
    b = boite(a, 0.02, 0.0, 0.46, 0.35)
    flouter(a, b, max(8, a.shape[1] // 64))
    x0, y0, x1, y1 = b
    cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
    texte(a, "POLICE", (cx - (x1 - x0) // 3, cy - (y1 - y0) // 8, cx + (x1 - x0) // 3, cy + (y1 - y0) // 8), (0x1B, 0x2F, 0x6B))
    print("T_PoliceBadge_bc : armoiries et inscriptions effacées, « POLICE »")
    return "T_PoliceBadge_bc", a, True


def plaques():
    a = source("Nameplate", "T_Nameplate_bc")
    sombre = boite(a, 0.035, 0.155, 0.645, 0.895)
    blanches = [boite(a, 0.62, 0.07, 0.925, 0.58), boite(a, 0.50, 0.06, 0.89, 0.14)]   # plaques verticales, plaque du haut
    for b in [sombre] + blanches:
        effacer_texte(a, b, r=max(10, a.shape[1] // 80), seuil=16, passes=3, marge=3)
    # plaque sombre : textes à l'envers sur l'image (lus à l'endroit sur l'objet), couleur dorée d'origine ; les plaques
    # blanches restent sans texte
    mots = ["SALLE DE RÉUNION", "LIEUTENANT", "BRIGADE CRIMINELLE", "POLICE JUDICIAIRE", "BRIGADIER"]
    for mot, cy in zip(mots, (0.232, 0.379, 0.526, 0.677, 0.814)):
        texte(a, mot, boite(a, 0.07, cy - 0.035, 0.61, cy + 0.035), (0xC9, 0xA8, 0x5C), quart=2)
    print("T_Nameplate_bc : noms et anglais effacés, 5 plaques en français, plaques blanches sans texte")
    return "T_Nameplate_bc", a, True


def sorties():
    a = source("SignExit", "T_SignExit_bc")
    e = source("SignExit", "T_SignExit_ao_r_m_e")
    rgb = a[..., :3].astype(np.int16)
    couleur = dilater((rgb.max(axis=2) - rgb.min(axis=2)) > 40, 3)   # lettres rouges ou vertes sur fond gris clair
    a[..., :3] = np.clip(boucher(a[..., :3].astype(np.float32), couleur, 8), 0, 255).astype(np.uint8)
    canal_e = e.shape[2] - 1 if e.shape[2] == 4 else 2           # émission : canal alpha, sinon le 3e canal
    if e.shape[:2] == a.shape[:2]:
        e[..., canal_e] = 0
    panneaux = [((0.06, 0.06, 0.56, 0.33), "SORTIE", 0), ((0.66, 0.08, 0.94, 0.56), "SORTIE", 3),
                ((0.24, 0.67, 0.76, 0.96), "SORTIE", 0)]
    for f, mot, quart in panneaux:
        b = boite(a, *f)
        m = texte(a, mot, b, VERT_SECOURS, quart=quart, epais=0.11)
        if e.shape[:2] == a.shape[:2]:
            x0, y0, x1, y1 = b
            e[y0:y1, x0:x1, canal_e] = np.maximum(e[y0:y1, x0:x1, canal_e], (m * 255).astype(np.uint8))
    print("T_SignExit_bc : « EXIT » -> « SORTIE » en vert ; émission redessinée")
    return [("T_SignExit_bc", a, True), ("T_SignExit_ao_r_m_e", e, e.shape[:2] == a.shape[:2])]


def secours():
    a = source("FireSafety", "T_FireSafety_bc")
    rouge = boite(a, 0.62, 0.13, 0.735, 0.38)
    effacer_texte(a, rouge, r=max(10, a.shape[1] // 80), seuil=40, passes=3)
    texte(a, "URGENCE", rouge, (0xF4, 0xF4, 0xF0), quart=3, epais=0.1)
    for f in [(0.19, 0.65, 0.27, 0.84), (0.78, 0.52, 0.91, 0.62), (0.74, 0.17, 0.82, 0.30)]:
        remplir_bord(a, boite(a, *f))
    print("T_FireSafety_bc : « EMERGENCY » -> « URGENCE », consignes en anglais effacées")
    return "T_FireSafety_bc", a, True


def tableau():
    a = source("InformationBoard", "T_InformationBoard_bc")
    r = max(12, a.shape[1] // 100)
    for f in [(0.02, 0.43, 0.58, 0.74), (0.60, 0.04, 1.0, 0.45), (0.60, 0.58, 0.89, 0.81), (0.87, 0.80, 1.0, 1.0)]:
        flouter(a, boite(a, *f), r)
    print("T_InformationBoard_bc : photos de personnes, plan de ville et textes rendus illisibles")
    return "T_InformationBoard_bc", a, True


def preuves():
    a = source("Evidence", "T_Evidence_bc")
    hgt, w = a.shape[:2]
    r = max(12, w // 48)
    for cy in range(5):
        for cx in range(4):
            b = (cx * w // 4, cy * hgt // 5, (cx + 1) * w // 4, (cy + 1) * hgt // 5)
            flouter(a, b, r)
            x0, y0, x1, y1 = b
            z = a[y0:y1, x0:x1, :3].astype(np.float32)
            g = z.mean(axis=2, keepdims=True)
            a[y0:y1, x0:x1, :3] = np.clip(0.5 * z + 0.5 * g, 0, 255).astype(np.uint8)   # moitié moins de couleur
    print("T_Evidence_bc : 20 photos rendues illisibles (visages, victime, voitures, taxi)")
    return "T_Evidence_bc", a, True


def etiquettes():
    a = source("Props", "T_Props_bc")
    for f in [(0.81, 0.80, 1.0, 1.0), (0.36, 0.06, 0.51, 0.24), (0.08, 0.68, 0.25, 0.99)]:
        effacer_texte(a, boite(a, *f), r=max(10, a.shape[1] // 80), seuil=30, passes=3)
    print("T_Props_bc : marque de piles et étiquettes effacées")
    return "T_Props_bc", a, True


def gobelets():
    a = source("Cups", "T_Cups_bc")
    for f in [(0.06, 0.035, 0.19, 0.17), (0.815, 0.52, 0.965, 0.66)]:
        remplir_bord(a, boite(a, *f))
    print("T_Cups_bc : « I ♥ my job » et étoile de shérif effacés")
    return "T_Cups_bc", a, True


# ---------------------------------------------------------------- textures vues dans l'éditeur (vignettes exportées par
# pack_police.py, leur image source n'étant pas lisible)
VIGNETTES = os.path.join(RACINE, "Saved", "Claude", "Commissariat", "vignettes")


def vignette(nom):
    return lire_tga(os.path.join(VIGNETTES, nom + ".tga"))


def bandes(a, b):
    x0, y0, x1, y1 = b
    tiers = (x1 - x0) / 3
    for k, c in enumerate((BLEU, BLANC, ROUGE)):
        a[y0:y1, x0 + int(k * tiers):x0 + int((k + 1) * tiers), :3] = c


def bannieres():
    a = vignette("T_Banner_bc")
    r = max(10, a.shape[1] // 80)
    bandes(a, boite(a, 0.0, 0.0, 0.56, 0.155))                     # drapeau américain -> tricolore
    bandes(a, boite(a, 0.35, 0.16, 0.56, 0.31))
    bandes(a, boite(a, 0.0, 0.155, 0.35, 0.31))                    # rayures sous le premier drapeau
    remplir_bord(a, boite(a, 0.03, 0.93, 0.21, 1.0))                # bas de l'écusson à l'étoile
    for f in [(0.59, 0.01, 0.74, 0.16), (0.59, 0.16, 0.79, 0.32)]:   # sceau, affiche et son texte vertical
        flouter(a, boite(a, *f), r)
    vert = boite(a, 0.0, 0.335, 1.0, 0.565)                         # « County Sheriff's Department », « Major Crimes Division »
    effacer_texte(a, vert, r=r, seuil=18, passes=3, marge=3)
    remplir_bord(a, boite(a, 0.62, 0.42, 0.92, 0.555))              # écusson en forme de drapeau
    texte(a, "BRIGADE CRIMINELLE", boite(a, 0.06, 0.40, 0.94, 0.55), (0xC9, 0xA8, 0x5C))
    for f, fond in [((0.0, 0.595, 1.0, 0.755), (0.83, 0.61, 0.96, 0.745)), ((0.0, 0.775, 1.0, 0.955), (0.04, 0.79, 0.19, 0.94))]:
        effacer_texte(a, boite(a, *f), r=r, seuil=18, passes=3, marge=3)  # « to protect and to serve »
        remplir_bord(a, boite(a, *fond))                                  # sceau, écusson à l'étoile
        texte(a, "POLICE", boite(a, f[0] + 0.2, f[1], f[2] - 0.2, f[3]), (0xF1, 0xEA, 0xD0))
    print("T_Banner_bc : drapeaux américains -> tricolore, devise, sceaux et anglais effacés")
    return "T_Banner_bc", a, True


def bouteilles():
    a = vignette("T_BottleWater_bc")
    effacer_texte(a, boite(a, 0.0, 0.0, 0.56, 0.27), r=max(10, a.shape[1] // 60), seuil=20, passes=3, marge=4)
    print("T_BottleWater_bc : marque effacée")
    return "T_BottleWater_bc", a, True


def casquettes():
    sorties = []
    for nom in ("T_CapSheriff_bc", "T_CapSheriffA_bc"):
        a = vignette(nom)
        for f in [(0.66, 0.42, 0.87, 0.63), (0.46, 0.72, 0.68, 0.95)]:
            remplir_bord(a, boite(a, *f))
        sorties.append((nom, a, True))
    print("T_CapSheriff_bc, T_CapSheriffA_bc : « SHERIFF » et écussons effacés")
    return sorties


def dossiers():
    a = vignette("T_CaseFile_bc")
    r = max(8, a.shape[1] // 80)
    for f in [(0.35, 0.08, 0.66, 0.52), (0.18, 0.43, 0.32, 0.52), (0.67, 0.54, 1.0, 0.99), (0.30, 0.21, 0.37, 0.39)]:
        effacer_texte(a, boite(a, *f), r=r, seuil=18, passes=3, marge=2)
    print("T_CaseFile_bc : écusson, tampons et texte anglais effacés")
    return "T_CaseFile_bc", a, True


def cadres():
    a = vignette("T_Frame_bc")
    flouter(a, (0, 0, a.shape[1], a.shape[0]), max(24, a.shape[1] // 32))
    print("T_Frame_bc : photos de personnes et diplômes rendus illisibles")
    return "T_Frame_bc", a, True


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    os.makedirs(os.path.join(SORTIE, "apercus"), exist_ok=True)
    resultats = []
    for f in (drapeau, insigne, plaques, sorties, secours, tableau, preuves, etiquettes, gobelets,
              bannieres, bouteilles, casquettes, dossiers, cadres):
        r = f()
        resultats += r if isinstance(r, list) else [r]
    ok = True
    for nom, a, bon in resultats:
        if not bon:
            print(f"ÉCHEC {nom} : rien écrit")
            ok = False
            continue
        ecrire_png(os.path.join(SORTIE, nom + ".png"), np.ascontiguousarray(a))
        apercu(os.path.join(SORTIE, "apercus", nom + ".png"), a)
    print(f"{sum(1 for _, _, b in resultats if b)} textures écrites dans Saved/Claude/Commissariat/repeint")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
