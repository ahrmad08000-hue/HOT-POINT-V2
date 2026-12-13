# -*- coding: utf-8 -*-
"""Écrit les 4 configurations des planches de choix (fiche TC1, étape « 3 ou 4 choix montrés au créateur ») puis les fait rendre
par Blender (Tools/voitures_3d/blender/rendu_planche.py, Cycles sur le processeur).

  A  Les 10 voitures des bandits, d'origine (peinture d'usine prise dans Peintures/couleurs.csv, sans logo ni plaque)
  B  Les mêmes, préparées pour la rue (pare-chocs, aileron, bas de caisse pris dans Pieces/, même peinture)
  C  Les 10 voitures de police (livrées inventées : intercepteur, patrouille, classique, banalisée ; rampe bleue)
  D  La circulation et les voitures garées (modèles légers du dossier)

Usage : python -I -B Tools/voitures_3d/planches_choix.py <MODELES_3D> <dossier_sortie> [A B C D]
"""
import colorsys
import csv
import json
import os
import re
import subprocess
import sys

BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
ICI = os.path.dirname(os.path.abspath(__file__))

# Les 20 voitures choisies par le créateur (D:\Maestro\Selection_Voitures\Top20\top20.csv), leur nom de jeu (Data/Carrosseries.csv)
BANDITS = [
    ("Nissan_Silvia_S15", "Nissan_Silvia_S15", "Volute Boucle"),
    ("AE86", "AE86", "Volute Vrille"),
    ("Honda_S2000", "Honda_S2000", "Volute Rebond"),
    ("Nissan_Z432", "Nissan_Z432", "Violane Tremolo"),
    ("Nissan_Skyline_2000_GT_R", "Nissan_Skyline_2000_GT_R", "Violane Riff"),
    ("Sport_Classic_A", "Thunderbolt_T40", "Violane Toccata"),
    ("Honda_NSX_NC1", "Honda_NSX_NC1", "Kestrane Alibi"),
    ("Sport_Exotic_A", "Taipan", "Garrick Boucan"),
    ("GT_Coupe_A", "RoebuckStriker", "Garrick Fournaise"),
    ("Coupe_Sport_A", "Cotes_Legend", "Embrun Frisson"),
]
BLEU_POLICE = [0.122, 0.310, 0.722]   # STYLE.md §4, #1F4FB8
BLANC = [0.96, 0.96, 0.96]
ANTHRACITE = [0.227, 0.239, 0.259]
LIVREES = {
    # STYLE.md §6 : « base bleue, bandes à nous » ; la banalisée (grise, sans marquage) est l'option B de la question 2
    "intercepteur": {"peinture": BLEU_POLICE, "texte_portes": "POLICE", "couleur_texte": [1, 1, 1], "rampe": True},
    "patrouille": {"peinture": BLEU_POLICE, "portes": BLANC, "texte_portes": "POLICE", "couleur_texte": BLEU_POLICE, "rampe": True},
    "banalisée (option B de la question 2)": {"peinture": ANTHRACITE},
}
POLICES = [
    ("Nissan_GTR_R35", "Kestrane Verdict", "intercepteur"),
    ("Nissan_400Z", "Embrun Fauve", "intercepteur"),
    ("Muscle_A", "Garrick Molosse", "intercepteur"),
    ("Mazda_RX7_FD", "Volute Schuss", "intercepteur"),
    ("Lexus_LFA", "Embrun Masque", "banalisée (option B de la question 2)"),
    ("Nissan_Skyline_R34", "Kestrane Vigie", "patrouille"),
    ("Mitsubishi_GTO", "Kestrane Cordon", "patrouille"),
    ("Honda_NSX", "Embrun Furet", "patrouille"),
    ("Subaru_BRZ_II", "Volute Quadrille", "patrouille"),
    ("Retro_Coupe_A", "Violane Fanfare", "patrouille"),
]
# Circulation et voitures garées : modèles légers (inventaire : 32 000 à 120 000 triangles), noms inventés
CIRCULATION = [
    ("Nissan_Micra", "Volute Pastille", "citadine"),
    ("Honda_N_One", "Volute Bille", "citadine"),
    ("Nissan_Moco", "Volute Moka", "citadine"),
    ("Honda_Civic_VI", "Embrun Ricochet", "compacte"),
    ("Nissan_Primera_P12", "Kestrane Escale", "berline"),
    ("Toyota_Crown", "Garrick Prélat", "grande berline"),
    ("Nissan_Stagea", "Kestrane Cabotage", "break"),
    ("Nissan_Elgrand", "Embrun Caravelle", "monospace"),
    ("Honda_NBOX", "Embrun Boîtier", "petit monospace"),
    ("Suzuki_Jimny", "Volute Galet", "petit 4x4"),
    ("Daihatsu_Truck", "Garrick Brouette", "mini-camion"),
    ("Food_Truck", "Garrick Casse-croûte", "camion-snack"),
]
# Catégorie du dossier Pieces → nœud d'origine qu'elle remplace
REMPLACE = {
    "frontbumper": "FRONT_BUMPER", "front_bumper": "FRONT_BUMPER", "rearbumper": "REAR_BUMPER", "rear_bumper": "REAR_BUMPER",
    "rearspoiler": "REAR_SPOILER", "spoiler": "REAR_SPOILER", "skirts": "SKIRTS", "frontfenders": "FRONT_FENDERS",
    "front_fenders": "FRONT_FENDERS", "rearfenders": "REAR_FENDERS", "rear_fenders": "REAR_FENDERS", "hood": "HOOD",
}
KIT = ["frontbumper", "front_bumper", "rearbumper", "rear_bumper", "rearspoiler", "spoiler", "skirts"]
KIT_SANS_PARE_CHOCS = ["frontfenders", "front_fenders", "rearfenders", "rear_fenders", "skirts"]
EXCLU = re.compile(r"(carbon|plast|test|kopia|drag|wheelie)", re.I)


NOM_FAMILLE = {"rouge": "rouge", "jaune": "jaune", "vert": "verte", "violet": "violette", "noir": "noire", "blanc": "blanche",
               "gris": "grise", "bleu": "bleue", "orange": "orange"}


def couleurs_usine(src):
    par = {}
    with open(os.path.join(src, "Peintures", "couleurs.csv"), encoding="utf-8-sig") as f:
        for r in csv.DictReader(f, delimiter=";"):
            h = r["couleur_sRGB"].lstrip("#")
            if len(h) != 6:
                continue
            par.setdefault(r["voiture"], []).append((r["peinture"], [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]))
    return par


def famille(rgb):
    h, s, v = colorsys.rgb_to_hsv(*rgb)
    h *= 360
    if v < 0.18:
        return "noir"
    if s < 0.15:
        return "blanc" if v > 0.8 else "gris"
    if 180 <= h <= 255 and s > 0.35:
        return "bleu"       # couleur des policiers : interdite aux voitures des bandits (STYLE.md §4)
    if 15 <= h < 40 and s > 0.5:
        return "orange"     # couleur des bandits sur l'interface : pas de grandes surfaces (STYLE.md §4)
    if h >= 345 or h < 15:
        return "rouge"
    if 40 <= h < 70:
        return "jaune"
    if 70 <= h < 180:
        return "vert"
    return "violet"


def choisir_peintures(par, cles):
    """Une peinture d'usine par voiture, la plus vive de sa famille, en variant les familles d'une voiture à l'autre."""
    prises = []
    choix = {}
    for cle in cles:
        cands = [(n, c) for n, c in par.get(cle, []) if famille(c) not in ("bleu", "orange")]
        if not cands:
            choix[cle] = ("blanc (repli)", BLANC)
            continue
        cands.sort(key=lambda nc: -colorsys.rgb_to_hsv(*nc[1])[1])
        neuve = [nc for nc in cands if famille(nc[1]) not in prises]
        n, c = (neuve or cands)[0]
        prises.append(famille(c))
        choix[cle] = (n, c)
    return choix


def kit(src, voiture):
    base = os.path.join(src, "Pieces", voiture)
    if not os.path.isdir(base):
        return [], []
    cats = {c: c.lower() for c in os.listdir(base) if os.path.isdir(os.path.join(base, c))}
    voulues = [c for c, l in cats.items() if l in KIT] or [c for c, l in cats.items() if l in KIT_SANS_PARE_CHOCS]
    variantes = {}
    for c in voulues:
        vs = []
        for racine, _, fichiers in os.walk(os.path.join(base, c)):
            rel = os.path.relpath(racine, os.path.join(base, c))
            gl = [f for f in fichiers if f.lower().endswith(".glb")]
            if gl and not EXCLU.search(rel) and rel != ".":
                vs.append((rel.split(os.sep)[0], [os.path.join(racine, f).replace("\\", "/") for f in sorted(gl) if not EXCLU.search(f)]))
        variantes[c] = [v for v in vs if v[1]]
    # le nom de kit présent dans le plus de catégories (pièces assorties)
    compte = {}
    for c, vs in variantes.items():
        for nom, _ in vs:
            compte[nom.lower()] = compte.get(nom.lower(), 0) + 1
    meilleur = max(compte, key=lambda k: (compte[k], -len(k)), default=None)
    pieces, cacher = [], []
    for c, vs in variantes.items():
        if not vs:
            continue
        pris = next((v for v in vs if v[0].lower() == meilleur), sorted(vs)[0])
        pieces += pris[1]
        cacher.append(REMPLACE[cats[c]])
    return pieces, cacher


def config(lettre, src, sortie):
    v = os.path.join(src, "Vehicules").replace("\\", "/")
    commun = {"largeur": 960, "hauteur": 540, "echantillons": 48, "fils": 8, "colonnes": 5,
              "sortie": os.path.join(sortie, f"Choix_{lettre}.jpg").replace("\\", "/")}
    par = couleurs_usine(src)
    peintures = choisir_peintures(par, [c for _, c, _ in BANDITS])
    voitures = []
    if lettre in "AB":
        for fichier, cle, nom in BANDITS:
            pn, pc = peintures[cle]
            d = {"glb": f"{v}/{fichier}.glb", "nom": nom, "peinture": pc}
            if lettre == "A":
                d["sous_titre"] = f"bandits — d'origine, peinture d'usine {NOM_FAMILLE[famille(pc)]}"
            else:
                pieces, cacher = kit(src, fichier)
                d.update({"pieces": pieces, "cacher": cacher, "sous_titre": f"bandits — préparée ({len(pieces)} pièces du dossier), {NOM_FAMILLE[famille(pc)]}"})
            voitures.append(d)
    elif lettre == "C":
        for fichier, nom, livree in POLICES:
            d = {"glb": f"{v}/{fichier}.glb", "nom": nom, "sous_titre": f"police — livrée {livree}"}
            l = dict(LIVREES[livree])
            if l.pop("rampe", False):
                d["rampe"] = f"{v}/Toyota_Crown_Police.glb"
            d.update(l)
            voitures.append(d)
    else:
        commun["colonnes"] = 4
        # couleurs courantes des voitures de tous les jours, sans bleu vif ni orange vif (STYLE.md §4) : la texture garde son détail
        teintes = [None, [0.62, 0.64, 0.66], [0.55, 0.12, 0.12], [0.16, 0.17, 0.18], [0.85, 0.80, 0.68], [0.35, 0.40, 0.33],
                   [0.70, 0.71, 0.72], [0.45, 0.10, 0.20], None, [0.24, 0.26, 0.30], None, None]
        for (fichier, nom, genre), t in zip(CIRCULATION, teintes):
            d = {"glb": f"{v}/{fichier}.glb", "nom": nom, "sous_titre": f"circulation et garées — {genre}"}
            if t:
                d["teinte"] = t
            voitures.append(d)
    commun["voitures"] = voitures
    return commun


def main():
    src, sortie = sys.argv[1], sys.argv[2]
    lettres = sys.argv[3:] or list("ABCD")
    os.makedirs(sortie, exist_ok=True)
    for l in lettres:
        cfg = config(l, src, sortie)
        chemin = os.path.join(sortie, f"Choix_{l}.json")
        with open(chemin, "w", encoding="utf-8") as f:
            json.dump(cfg, f, ensure_ascii=False, indent=1)
        print("config", chemin, len(cfg["voitures"]), "voitures", flush=True)
        r = subprocess.run([BLENDER, "-b", "--factory-startup", "--python", os.path.join(ICI, "blender", "rendu_planche.py"), "--", chemin],
                           capture_output=True, text=True, encoding="utf-8", errors="replace")
        for ligne in r.stdout.splitlines():
            if ligne.startswith(("TUILE", "PLANCHE")) or "Error" in ligne or "Traceback" in ligne:
                print(ligne, flush=True)
        if r.returncode:
            print(r.stderr[-3000:], flush=True)


if __name__ == "__main__":
    main()
