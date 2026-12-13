# -*- coding: utf-8 -*-
"""Inventaire du dossier MODELES_3D (fiche TC1, session voitures-3d), sans Unreal.

Lit seulement l'en-tête JSON des .glb (et l'en-tête des images embarquées), l'en-tête des .wav et des .png.
Ne lit aucun readme, licence ni journal ; ne modifie rien dans le dossier source.

Sorties :
  Data/Voitures3D/Inventaire_Vehicules.csv   une ligne par voiture (Vehicules/, Police/, Peintures/, Echappements/)
  Data/Voitures3D/Inventaire_Resume.md        les totaux par dossier, les sons par famille, les textures par dossier
  <sortie_detail>/Inventaire_Pieces.csv       une ligne par pièce (3 470), hors Git
  <sortie_detail>/Inventaire_Sons.csv         une ligne par son (7 584), hors Git

Usage : python -I -B Tools/voitures_3d/inventaire.py <MODELES_3D> <depot> <sortie_detail>
"""
import csv
import json
import math
import os
import re
import struct
import sys
import wave
from collections import Counter, defaultdict

# Mots qui signalent une marque ou un logo à ne jamais montrer (noms de nœuds, de matières, d'images)
MOTS_LOGO = re.compile(r"(badge|emblem|logo|decal|sticker|licen[cs]e|plate|plaque|tablica|napis|znaczek)", re.I)
# Pièces qu'on veut savoir séparées
FAMILLES = [
    ("roues", re.compile(r"^(WHEEL|RIM|TIRE|TYRE)_", re.I)),
    ("portes", re.compile(r"^DOOR_[LR](_|$)", re.I)),
    ("capot", re.compile(r"^HOOD", re.I)),
    ("coffre", re.compile(r"^(TRUNK|BOOT|TAILGATE)", re.I)),
    ("pare_chocs", re.compile(r"^(FRONT|REAR)_BUMPER", re.I)),
    ("ailes", re.compile(r"^(FRONT|REAR)_FENDERS?", re.I)),
    ("phares", re.compile(r"^HEADLIGHTS?", re.I)),
    ("feux", re.compile(r"^TAILLIGHTS?", re.I)),
    ("vitres", re.compile(r"(WINDOW|GLASS)", re.I)),
    ("interieur", re.compile(r"^(INTERIOR|SEATS?_|STEERING)", re.I)),
    ("echappement", re.compile(r"^EXHAUST", re.I)),
    ("aileron", re.compile(r"^REAR_SPOILER", re.I)),
]


def lire_glb(chemin, avec_images=False):
    """(json, binaire ou None) d'un .glb ; binaire lu seulement si avec_images."""
    with open(chemin, "rb") as f:
        magic, version, longueur = struct.unpack("<III", f.read(12))
        if magic != 0x46546C67:
            raise ValueError("pas un glb")
        lg_json, type_json = struct.unpack("<II", f.read(8))
        doc = json.loads(f.read(lg_json))
        binaire = None
        if avec_images:
            entete = f.read(8)
            if len(entete) == 8:
                lg_bin, _ = struct.unpack("<II", entete)
                binaire = f.read(lg_bin)
    return doc, binaire


def matrice_noeud(n):
    if "matrix" in n:
        m = n["matrix"]
        return [[m[c * 4 + r] for c in range(4)] for r in range(4)]
    t = n.get("translation", [0, 0, 0])
    q = n.get("rotation", [0, 0, 0, 1])
    s = n.get("scale", [1, 1, 1])
    x, y, z, w = q
    r = [
        [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
        [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
        [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)],
    ]
    return [
        [r[0][0] * s[0], r[0][1] * s[1], r[0][2] * s[2], t[0]],
        [r[1][0] * s[0], r[1][1] * s[1], r[1][2] * s[2], t[1]],
        [r[2][0] * s[0], r[2][1] * s[1], r[2][2] * s[2], t[2]],
        [0, 0, 0, 1],
    ]


def mult(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def appliquer(m, p):
    return [m[i][0] * p[0] + m[i][1] * p[1] + m[i][2] * p[2] + m[i][3] for i in range(3)]


def parcourir(doc):
    """[(index_noeud, matrice monde, chemin de noms)] pour tous les nœuds de la scène."""
    noeuds = doc.get("nodes", [])
    scene = doc.get("scenes", [{}])[doc.get("scene", 0)] if doc.get("scenes") else {"nodes": list(range(len(noeuds)))}
    sortie = []
    pile = [(i, [[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]], []) for i in scene.get("nodes", [])]
    while pile:
        i, parent, chemin = pile.pop()
        n = noeuds[i]
        m = mult(parent, matrice_noeud(n))
        ch = chemin + [n.get("name") or f"#{i}"]
        sortie.append((i, m, ch))
        for c in n.get("children", []):
            pile.append((c, m, ch))
    return sortie


def boite_maillage(doc, mi):
    """(min, max) local du maillage mi, d'après les accessors POSITION."""
    lo = [math.inf] * 3
    hi = [-math.inf] * 3
    for p in doc["meshes"][mi].get("primitives", []):
        a = doc["accessors"][p["attributes"]["POSITION"]]
        if "min" in a and "max" in a:
            for k in range(3):
                lo[k] = min(lo[k], a["min"][k])
                hi[k] = max(hi[k], a["max"][k])
    return lo, hi


def triangles_maillage(doc, mi):
    t = 0
    for p in doc["meshes"][mi].get("primitives", []):
        if p.get("mode", 4) != 4:
            continue
        if "indices" in p:
            t += doc["accessors"][p["indices"]]["count"] // 3
        else:
            t += doc["accessors"][p["attributes"]["POSITION"]]["count"] // 3
    return t


def taille_image(octets):
    if octets[:8] == b"\x89PNG\r\n\x1a\n":
        return struct.unpack(">II", octets[16:24])
    if octets[:2] == b"\xff\xd8":
        i = 2
        while i < len(octets) - 9:
            if octets[i] != 0xFF:
                i += 1
                continue
            marque = octets[i + 1]
            if marque in (0xC0, 0xC1, 0xC2):
                h, w = struct.unpack(">HH", octets[i + 5:i + 9])
                return w, h
            i += 2 + struct.unpack(">H", octets[i + 2:i + 4])[0]
    return (0, 0)


def analyser(chemin, avec_images=True):
    doc, binaire = lire_glb(chemin, avec_images)
    lo = [math.inf] * 3
    hi = [-math.inf] * 3
    tri = 0
    noms = []
    familles = Counter()
    roues = {}
    logos = set()
    for i, m, ch in parcourir(doc):
        n = doc["nodes"][i]
        nom = ch[-1]
        noms.append(nom)
        for fam, rx in FAMILLES:
            if rx.search(nom):
                familles[fam] += 1
        if MOTS_LOGO.search(nom):
            logos.add(nom)
        if "mesh" in n:
            tri += triangles_maillage(doc, n["mesh"])
            a, b = boite_maillage(doc, n["mesh"])
            if math.isfinite(a[0]):
                coins = [[x, y, z] for x in (a[0], b[0]) for y in (a[1], b[1]) for z in (a[2], b[2])]
                pts = [appliquer(m, c) for c in coins]
                plo = [min(p[k] for p in pts) for k in range(3)]
                phi = [max(p[k] for p in pts) for k in range(3)]
                for k in range(3):
                    lo[k] = min(lo[k], plo[k])
                    hi[k] = max(hi[k], phi[k])
                # roue : tout maillage sous un nœud WHEEL_xxx (jante, pneu, disque) agrandit la boîte de cette roue
                for nm in ch:
                    mw = re.match(r"^WHEEL_(LEFT|RIGHT)_(FRONT|REAR)$", nm, re.I)
                    if mw:
                        cle = mw.group(0).upper()
                        if cle in roues:
                            a0, b0 = roues[cle]
                            plo = [min(a0[k], plo[k]) for k in range(3)]
                            phi = [max(b0[k], phi[k]) for k in range(3)]
                        roues[cle] = (plo, phi)
                        break
                if re.search(r"_LQ(_|$)", nom):
                    familles["variantes_LQ"] += 1
    for mat in doc.get("materials", []):
        if MOTS_LOGO.search(mat.get("name") or ""):
            logos.add("matiere:" + mat["name"])
    tailles = []
    octets_images = 0
    for img in doc.get("images", []):
        if MOTS_LOGO.search(img.get("name") or ""):
            logos.add("image:" + img["name"])
        if "uri" in img and not img["uri"].startswith("data:"):
            pi = os.path.normpath(os.path.join(os.path.dirname(chemin), img["uri"]))
            if os.path.exists(pi):
                octets_images += os.path.getsize(pi)
                with open(pi, "rb") as fi:
                    tailles.append(taille_image(fi.read(65536)))
            else:
                familles["images_absentes"] += 1
        elif binaire is not None and "bufferView" in img:
            bv = doc["bufferViews"][img["bufferView"]]
            debut = bv.get("byteOffset", 0)
            data = binaire[debut:debut + bv["byteLength"]]
            octets_images += bv["byteLength"]
            tailles.append(taille_image(data[:65536]))
    dims = [hi[k] - lo[k] if math.isfinite(lo[k]) else 0 for k in range(3)]
    return {
        "doc": doc,
        "dims": dims,
        "lo": lo,
        "hi": hi,
        "triangles": tri,
        "noeuds": len(doc.get("nodes", [])),
        "maillages": len(doc.get("meshes", [])),
        "matieres": len(doc.get("materials", [])),
        "images": len(doc.get("images", [])),
        "octets_images": octets_images,
        "tailles_images": tailles,
        "familles": familles,
        "roues": roues,
        "logos": sorted(logos),
        "extensions": doc.get("extensionsUsed", []),
    }


def geometrie_roues(r, roues):
    """Empattement, voie, rayon (en m) d'après les pneus. Axe avant = le plus grand des deux axes horizontaux."""
    if len(roues) < 4:
        return None
    c = {k: [(a[i] + b[i]) / 2 for i in range(3)] for k, (a, b) in roues.items()}
    rayon = sum((b[1] - a[1]) / 2 for a, b in roues.values()) / len(roues)  # glTF : Y vers le haut
    av = [c[k] for k in c if "FRONT" in k]
    ar = [c[k] for k in c if "REAR" in k]
    if len(av) != 2 or len(ar) != 2:
        return None
    # axe long : X ou Z, celui où l'avant et l'arrière s'écartent le plus
    dx = abs((av[0][0] + av[1][0]) / 2 - (ar[0][0] + ar[1][0]) / 2)
    dz = abs((av[0][2] + av[1][2]) / 2 - (ar[0][2] + ar[1][2]) / 2)
    long_axe, lat_axe = (0, 2) if dx > dz else (2, 0)
    empattement = max(dx, dz)
    voie = abs(av[0][lat_axe] - av[1][lat_axe])
    signe_avant = 1 if (av[0][long_axe] + av[1][long_axe]) > (ar[0][long_axe] + ar[1][long_axe]) else -1
    return {
        "empattement": empattement,
        "voie": voie,
        "rayon": rayon,
        "axe_long": "XYZ"[long_axe] + ("+" if signe_avant > 0 else "-"),
        "centre_roue_y": sum(p[1] for p in c.values()) / 4,
    }


def classer(dims):
    """Classe de taille d'après la longueur (m)."""
    lg = max(dims[0], dims[2])
    if lg < 2.5:
        return "deux_roues"
    if lg < 3.6:
        return "mini"
    if lg < 4.8:
        return "compacte_coupe"
    if lg < 5.4:
        return "grande"
    return "utilitaire_long"


def main():
    src, depot, detail = sys.argv[1], sys.argv[2], sys.argv[3]
    os.makedirs(os.path.join(depot, "Data", "Voitures3D"), exist_ok=True)
    os.makedirs(detail, exist_ok=True)

    # 1. Voitures entières
    lignes = []
    for dossier in ("Vehicules", "Police", "Peintures", "Echappements"):
        base = os.path.join(src, dossier)
        for racine, _, fichiers in os.walk(base):
            for fn in sorted(fichiers):
                if not fn.lower().endswith(".glb"):
                    continue
                p = os.path.join(racine, fn)
                try:
                    a = analyser(p, True)
                except Exception as e:  # fichier illisible : noté, pas d'arrêt
                    lignes.append({"dossier": dossier, "fichier": os.path.relpath(p, src), "erreur": str(e)})
                    continue
                g = geometrie_roues(a, a["roues"]) or {}
                tex = a["tailles_images"]
                lignes.append({
                    "dossier": dossier,
                    "fichier": os.path.relpath(p, src).replace("\\", "/"),
                    "mo": round(os.path.getsize(p) / 1e6, 2),
                    "longueur_m": round(max(a["dims"][0], a["dims"][2]), 3),
                    "largeur_m": round(min(a["dims"][0], a["dims"][2]), 3),
                    "hauteur_m": round(a["dims"][1], 3),
                    "classe": classer(a["dims"]),
                    "triangles": a["triangles"],
                    "noeuds": a["noeuds"],
                    "maillages": a["maillages"],
                    "matieres": a["matieres"],
                    "images": a["images"],
                    "images_mo": round(a["octets_images"] / 1e6, 1),
                    "image_max_px": max((max(t) for t in tex), default=0),
                    "roues_separees": len(a["roues"]),
                    "portes_separees": a["familles"]["portes"],
                    "capot": a["familles"]["capot"],
                    "coffre": a["familles"]["coffre"],
                    "pare_chocs": a["familles"]["pare_chocs"],
                    "phares": a["familles"]["phares"],
                    "feux": a["familles"]["feux"],
                    "vitres": a["familles"]["vitres"],
                    "interieur": a["familles"]["interieur"],
                    "variantes_LQ": a["familles"]["variantes_LQ"],
                    "images_absentes": a["familles"]["images_absentes"],
                    "empattement_m": round(g.get("empattement", 0), 3),
                    "voie_m": round(g.get("voie", 0), 3),
                    "rayon_roue_m": round(g.get("rayon", 0), 3),
                    "axe_avant": g.get("axe_long", ""),
                    "logos_a_cacher": " | ".join(a["logos"]),
                    "extensions": " ".join(a["extensions"]),
                    "erreur": "",
                })
                print("ok", lignes[-1]["fichier"], lignes[-1]["longueur_m"], lignes[-1]["triangles"], flush=True)
    champs = list(lignes[0].keys())
    for l in lignes:
        for k in l:
            if k not in champs:
                champs.append(k)
    with open(os.path.join(depot, "Data", "Voitures3D", "Inventaire_Vehicules.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=champs, lineterminator="\r\n")
        w.writeheader()
        for l in lignes:
            w.writerow(l)

    # 2. Pièces (en-tête JSON seulement)
    pieces = []
    for racine, _, fichiers in os.walk(os.path.join(src, "Pieces")):
        for fn in sorted(fichiers):
            if not fn.lower().endswith(".glb"):
                continue
            p = os.path.join(racine, fn)
            rel = os.path.relpath(p, os.path.join(src, "Pieces")).replace("\\", "/")
            parts = rel.split("/")
            try:
                a = analyser(p, False)
                pieces.append({
                    "voiture": parts[0],
                    "categorie": parts[1] if len(parts) > 2 else "",
                    "variante": "/".join(parts[2:-1]),
                    "fichier": rel,
                    "ko": os.path.getsize(p) // 1024,
                    "triangles": a["triangles"],
                    "longueur_m": round(max(a["dims"][0], a["dims"][2]), 3),
                    "hauteur_m": round(a["dims"][1], 3),
                    "logo": "oui" if (a["logos"] or MOTS_LOGO.search(rel)) else "",
                    "essai_ou_copie": "oui" if re.search(r"/(test\d*|KOPIA)/", "/" + rel, re.I) else "",
                })
            except Exception as e:
                pieces.append({"voiture": parts[0], "fichier": rel, "logo": "", "essai_ou_copie": "", "erreur": str(e)})
    with open(os.path.join(detail, "Inventaire_Pieces.csv"), "w", newline="", encoding="utf-8") as f:
        ch = ["voiture", "categorie", "variante", "fichier", "ko", "triangles", "longueur_m", "hauteur_m", "logo", "essai_ou_copie", "erreur"]
        w = csv.DictWriter(f, fieldnames=ch, lineterminator="\r\n")
        w.writeheader()
        for l in pieces:
            w.writerow(l)

    # 3. Sons (en-tête wav)
    sons = []
    for racine, _, fichiers in os.walk(os.path.join(src, "SONS_VEHICULE")):
        for fn in sorted(fichiers):
            if not fn.lower().endswith(".wav"):
                continue
            p = os.path.join(racine, fn)
            rel = os.path.relpath(p, os.path.join(src, "SONS_VEHICULE")).replace("\\", "/")
            d = {"famille": rel.split("/")[0], "fichier": rel, "ko": os.path.getsize(p) // 1024}
            m = re.match(r"^(.+?)_(int|exh|engine|eng)?_?(on|off|idle)?_?(\d{3,5})?(_\d+)?\.wav$", fn, re.I)
            d["moteur"] = re.split(r"_(int|exh|engine|ext)_", fn)[0] if re.search(r"_(int|exh|engine|ext)_", fn) else ""
            rpm = re.search(r"_(\d{3,5})(_\d)?\.wav$", fn)
            d["regime"] = rpm.group(1) if rpm and d["famille"] in ("Moteur", "Echappement") else ""
            d["charge"] = "on" if "_on_" in fn else ("off" if "_off_" in fn else ("ralenti" if "idle" in fn.lower() else ""))
            try:
                with wave.open(p, "rb") as wv:
                    d["hz"] = wv.getframerate()
                    d["canaux"] = wv.getnchannels()
                    d["bits"] = wv.getsampwidth() * 8
                    d["secondes"] = round(wv.getnframes() / wv.getframerate(), 2)
            except Exception as e:
                d["erreur"] = str(e)[:60]
            sons.append(d)
    with open(os.path.join(detail, "Inventaire_Sons.csv"), "w", newline="", encoding="utf-8") as f:
        ch = ["famille", "fichier", "ko", "moteur", "regime", "charge", "hz", "canaux", "bits", "secondes", "erreur"]
        w = csv.DictWriter(f, fieldnames=ch, lineterminator="\r\n", extrasaction="ignore")
        w.writeheader()
        for l in sons:
            w.writerow(l)

    # 4. Textures (en-tête png)
    tex = defaultdict(lambda: [0, 0, Counter()])
    for racine, _, fichiers in os.walk(os.path.join(src, "TEXTURES")):
        for fn in fichiers:
            p = os.path.join(racine, fn)
            rel = os.path.relpath(p, os.path.join(src, "TEXTURES")).replace("\\", "/")
            cle = "/".join(rel.split("/")[:2]) if rel.startswith("Vehicles/") else rel.split("/")[0]
            t = tex[cle]
            t[0] += 1
            t[1] += os.path.getsize(p)
            if fn.lower().endswith(".png"):
                with open(p, "rb") as f:
                    w_, h_ = taille_image(f.read(32))
                t[2][f"{w_}x{h_}"] += 1

    # 5. Résumé
    with open(os.path.join(depot, "Data", "Voitures3D", "Inventaire_Resume.md"), "w", encoding="utf-8", newline="\r\n") as f:
        f.write("# Inventaire de MODELES_3D (fait par Tools/voitures_3d/inventaire.py, sans Unreal)\n\n")
        f.write(f"- Voitures entières lues : {len(lignes)} (détail : `Inventaire_Vehicules.csv`)\n")
        f.write(f"- Pièces lues : {len(pieces)} ; avec un logo ou une marque dans le nom : {sum(1 for p in pieces if p.get('logo'))} ; essais ou copies : {sum(1 for p in pieces if p.get('essai_ou_copie'))}\n")
        f.write(f"- Sons lus : {len(sons)}, {round(sum(s.get('secondes', 0) or 0 for s in sons) / 60, 1)} min\n\n")
        f.write("## Pièces par voiture\n\n| Voiture | Pièces | Catégories |\n| --- | --- | --- |\n")
        par_v = defaultdict(list)
        for p in pieces:
            par_v[p["voiture"]].append(p)
        for v, ps in sorted(par_v.items()):
            cats = Counter(p.get("categorie") for p in ps if not p.get("essai_ou_copie"))
            f.write(f"| {v} | {len(ps)} | {', '.join(f'{c} {n}' for c, n in sorted(cats.items()))} |\n")
        f.write("\n## Sons par famille\n\n| Famille | Fichiers | Minutes | Fréquences | Canaux | Jeux moteur (préfixes) |\n| --- | --- | --- | --- | --- | --- |\n")
        par_f = defaultdict(list)
        for s in sons:
            par_f[s["famille"]].append(s)
        for fam, ss in sorted(par_f.items()):
            hz = Counter(s.get("hz") for s in ss)
            can = Counter(s.get("canaux") for s in ss)
            mot = Counter(s["moteur"] for s in ss if s.get("moteur"))
            f.write(f"| {fam} | {len(ss)} | {round(sum(s.get('secondes', 0) or 0 for s in ss) / 60, 1)} | {dict(hz)} | {dict(can)} | {len(mot)} |\n")
        f.write("\n## Textures par dossier\n\n| Dossier | Fichiers | Mo | Tailles |\n| --- | --- | --- | --- |\n")
        for k, (n, o, c) in sorted(tex.items()):
            f.write(f"| {k} | {n} | {round(o / 1e6, 1)} | {', '.join(f'{t} ×{m}' for t, m in c.most_common(4))} |\n")
    print("fini", len(lignes), len(pieces), len(sons))


if __name__ == "__main__":
    main()
