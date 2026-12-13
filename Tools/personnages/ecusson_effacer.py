"""TP1, écusson de la chemise de police (2/3) : efface le nom de société brodé sous « POLICE » dans des COPIES à nous de la couleur
et du relief de la chemise (Blender 5.2, pour numpy ; rien n'est dessiné à la main, le pack n'est pas touché).

  blender -b --factory-startup --python-exit-code 1 --python Tools/personnages/ecusson_effacer.py -- apercu
      → Saved/Claude/TP1/ecusson/apercu_<texture>.png (réduites à 1024 px) pour trouver l'écusson
  ... -- zoom X0 Y0 X1 Y1
      → Saved/Claude/TP1/ecusson/zoom_<texture>.png (morceau agrandi ; pixels comptés depuis le HAUT de l'image)
  ... -- effacer
      → Saved/Claude/TP1/ecusson/sortie/T_Chemise_Police_Couleur.png et T_Chemise_Police_Relief.png, et zoom avant/après

Méthode (« effacer ») : dans le polygone MASQUE (le bandeau du bas de l'écusson, à l'intérieur de sa bordure), les points des
lettres sont ceux qui sont nettement plus clairs que le fond bleu marine (seuil de luminance, élargi de 2 pixels pour les bords
adoucis). Ils prennent la couleur médiane du fond du bandeau (avec un très léger grain pour ne pas faire une tache plate), et, dans
le relief, la valeur médiane du relief du fond (plus de bosses de broderie). Le reste de l'image ne change pas.
"""
import os
import sys

import bpy
import numpy as np

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DOSSIER = os.path.join(RACINE, "Saved", "Claude", "TP1", "ecusson")
ENTREE = os.path.join(DOSSIER, "textures")
SORTIE = os.path.join(DOSSIER, "sortie")
COULEUR = "T_Police_Shirt_Short_Blue_BaseColor"
RELIEF = "T_Police_T_Police_Shirt_Short_Normal"
NOMS_SORTIE = {COULEUR: "T_Chemise_Police_Couleur", RELIEF: "T_Chemise_Police_Relief"}

# Bandeau du bas de l'écusson, en pixels comptés depuis le HAUT de la texture (à régler d'après le zoom, avant « effacer »)
MASQUE = []
SEUIL_LETTRES = 0.12      # écart de luminance au-dessus du fond qui fait une lettre
ELARGIR_PX = 2


def charger(nom, non_couleur):
    chemin = os.path.join(ENTREE, nom + ".png")
    image = bpy.data.images.load(chemin, check_existing=False)
    if non_couleur:
        image.colorspace_settings.name = "Non-Color"
    l, h = image.size
    px = np.empty(l * h * 4, dtype=np.float32)
    image.pixels.foreach_get(px)
    return px.reshape(h, l, 4)[::-1].copy()      # lignes du haut vers le bas


def enregistrer(tableau, chemin, non_couleur):
    h, l = tableau.shape[:2]
    image = bpy.data.images.new(os.path.basename(chemin), l, h, alpha=True)
    if non_couleur:
        image.colorspace_settings.name = "Non-Color"
    image.pixels.foreach_set(np.ascontiguousarray(tableau[::-1]).reshape(-1).astype(np.float32))
    image.filepath_raw = chemin
    image.file_format = "PNG"
    image.save()


def reduire(tableau, largeur):
    pas = max(1, tableau.shape[1] // largeur)
    return tableau[::pas, ::pas]


def agrandir(tableau, x0, y0, x1, y1, facteur):
    morceau = tableau[y0:y1, x0:x1]
    return np.repeat(np.repeat(morceau, facteur, axis=0), facteur, axis=1)


def dans_polygone(h, l, polygone):
    """Masque des pixels à l'intérieur du polygone (lancer de rayon, pixels comptés depuis le haut)."""
    y, x = np.mgrid[0:h, 0:l]
    x = x + 0.5
    y = y + 0.5
    dedans = np.zeros((h, l), dtype=bool)
    n = len(polygone)
    for i in range(n):
        xa, ya = polygone[i]
        xb, yb = polygone[(i + 1) % n]
        croise = ((ya > y) != (yb > y)) & (x < (xb - xa) * (y - ya) / ((yb - ya) if yb != ya else 1e-9) + xa)
        dedans ^= croise
    return dedans


def elargir(masque, px):
    sortie = masque.copy()
    for dy in range(-px, px + 1):
        for dx in range(-px, px + 1):
            sortie |= np.roll(np.roll(masque, dy, axis=0), dx, axis=1)
    return sortie


def effacer():
    if len(MASQUE) < 3:
        raise SystemExit("ERREUR : MASQUE vide ; le régler d'après le zoom avant d'effacer")
    couleur = charger(COULEUR, False)
    relief = charger(RELIEF, True)
    h, l = couleur.shape[:2]
    if relief.shape[:2] != (h, l):
        raise SystemExit(f"ERREUR : tailles différentes {couleur.shape} / {relief.shape}")
    zone = dans_polygone(h, l, MASQUE)
    lum = couleur[..., :3] @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
    fond_lum = np.median(lum[zone])
    lettres = zone & (lum > fond_lum + SEUIL_LETTRES)
    lettres = elargir(lettres, ELARGIR_PX) & zone
    fond = zone & ~lettres
    if fond.sum() < 50 or lettres.sum() == 0:
        raise SystemExit(f"ERREUR : masque à revoir ({lettres.sum()} points de lettres, {fond.sum()} points de fond)")
    couleur_fond = np.median(couleur[fond], axis=0)
    relief_fond = np.median(relief[fond], axis=0)
    hasard = np.random.default_rng(7)
    nouvelle_couleur = couleur.copy()
    nouvelle_couleur[lettres, :3] = np.clip(couleur_fond[:3] + hasard.normal(0, 0.006, (lettres.sum(), 3)), 0, 1)
    nouveau_relief = relief.copy()
    nouveau_relief[lettres] = relief_fond
    os.makedirs(SORTIE, exist_ok=True)
    enregistrer(nouvelle_couleur, os.path.join(SORTIE, NOMS_SORTIE[COULEUR] + ".png"), False)
    enregistrer(nouveau_relief, os.path.join(SORTIE, NOMS_SORTIE[RELIEF] + ".png"), True)
    xs = [p[0] for p in MASQUE]
    ys = [p[1] for p in MASQUE]
    x0, x1, y0, y1 = max(0, min(xs) - 40), min(l, max(xs) + 40), max(0, min(ys) - 40), min(h, max(ys) + 40)
    facteur = max(1, 900 // max(1, x1 - x0))
    for nom, avant, apres, nc in ((COULEUR, couleur, nouvelle_couleur, False), (RELIEF, relief, nouveau_relief, True)):
        enregistrer(np.concatenate([agrandir(avant, x0, y0, x1, y1, facteur), agrandir(apres, x0, y0, x1, y1, facteur)], axis=1),
                    os.path.join(DOSSIER, f"avant_apres_{nom}.png"), nc)
    print(f"TP1 ecusson : {lettres.sum()} points de lettres effacés ; fond {couleur_fond[:3].round(3)} ; "
          f"relief du fond {relief_fond[:3].round(3)}")


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["apercu"]
    os.makedirs(DOSSIER, exist_ok=True)
    if args[0] == "apercu":
        for nom, nc in ((COULEUR, False), (RELIEF, True)):
            t = charger(nom, nc)
            print(f"TP1 ecusson : {nom} : {t.shape[1]} × {t.shape[0]} px")
            enregistrer(reduire(t, 1024), os.path.join(DOSSIER, f"apercu_{nom}.png"), nc)
    elif args[0] == "zoom":
        x0, y0, x1, y1 = (int(v) for v in args[1:5])
        facteur = max(1, 900 // max(1, x1 - x0))
        for nom, nc in ((COULEUR, False), (RELIEF, True)):
            enregistrer(agrandir(charger(nom, nc), x0, y0, x1, y1, facteur), os.path.join(DOSSIER, f"zoom_{nom}.png"), nc)
        print(f"TP1 ecusson : zoom ({x0}, {y0})-({x1}, {y1}) × {facteur}")
    elif args[0] == "effacer":
        effacer()
    else:
        raise SystemExit("usage : -- apercu | zoom X0 Y0 X1 Y1 | effacer")


main()
