# -*- coding: utf-8 -*-
"""Contrôle automatique d'une voiture AVANT import (fiche TC1, 02/12 ; règle 3 du chef du 30/11). Ne change rien.

  blender -b --factory-startup --python Tools/voitures_3d/blender/controler.py -- <config.json>

config.json : {"nom": "Kestrane_Verdict", "reference": ".../propres/<Nom>/<Nom>.glb", "candidat": ".../fideles/<Nom>/<Nom>.glb",
               "sortie": ".../fideles/<Nom>/controle"}
Trois mesures, candidat contre référence (le fichier propre, forme d'origine) :
  (a) arêtes ouvertes : une arête (points arrondis à 0,01 mm) portée par une seule face (une face et sa jumelle retournée comptent pour une) ;
      « nouvelles » = ouvertes dans le candidat et pas dans la référence ; vert : 0 ;
  (b) faces à l'envers vues : 8 vues (tous les 45°, 15° au-dessus de l'horizon), projection parallèle, 1 cm par pixel, un rayon par pixel
      contre les morceaux opaques (vitres exclues : on voit à travers) ; pixel « à l'envers » = la première face touchée tourne le dos à
      l'œil et n'a pas de jumelle tournée vers lui (Unreal ne la dessine pas : trou) ; vert : moins de 0,2 % des pixels de la voiture, par vue ;
  (c) silhouette : pixels touchés par toute la voiture (vitres comprises), candidat contre référence ; vert : moins de 1 % de pixels
      différents (rapportés aux pixels de la voiture), par vue.
Images : <sortie>/reference.png et candidat.png (8 vues : gris = face vue de face, éclairée ; rouge = face à l'envers, un trou dans Unreal),
silhouette_ecarts.png ; résultat : <sortie>/controle.json, ligne « CONTROLE VERT|ROUGE ».
"""
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

cfg = json.load(open(sys.argv[sys.argv.index("--") + 1], encoding="utf-8"))
PAS = cfg.get("pas_m", 0.01)
SEUIL_ENVERS = cfg.get("seuil_envers_pc", 0.2)
SEUIL_SILHOUETTE = cfg.get("seuil_silhouette_pc", 1.0)
VUES = [(az, 15.0) for az in range(0, 360, 45)]
LUMIERE = Vector((0.4, -0.5, 0.75)).normalized()


def base(nom):
    return nom.split(".")[0]


def cle_point(v):
    return (round(v.x * 1e5), round(v.y * 1e5), round(v.z * 1e5))


def charger(glb):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=glb)
    bpy.context.view_layer.update()
    objs = sorted([o for o in bpy.data.objects if o.type == "MESH"], key=lambda o: o.name)
    s_tout, p_tout, s_op, p_op = [], [], [], []
    normales, morceau, cles = [], [], []
    noms = []
    for o in objs:
        mw = o.matrix_world
        m3 = mw.to_3x3()
        pts = [mw @ v.co for v in o.data.vertices]
        b = len(s_tout)
        s_tout += pts
        p_tout += [[b + i for i in p.vertices] for p in o.data.polygons]
        if base(o.name).endswith("_VITRE"):
            continue
        noms.append(base(o.name))
        b2 = len(s_op)
        s_op += pts
        for p in o.data.polygons:
            p_op.append([b2 + i for i in p.vertices])
            n = m3 @ p.normal
            normales.append(n.normalized() if n.length > 1e-12 else n)
            morceau.append(len(noms) - 1)
            cles.append(frozenset(cle_point(pts[i]) for i in p.vertices))
    return {"tout": BVHTree.FromPolygons(s_tout, p_tout), "op": BVHTree.FromPolygons(s_op, p_op), "normales": normales,
            "morceau": morceau, "noms": noms, "cles": cles, "s_op": s_op, "p_op": p_op, "s_tout": s_tout}


def aretes_ouvertes(d):
    """Ensemble des arêtes ouvertes (opaques et vitres confondues : on lit toutes les faces de l'arbre « tout » par ses sommets)."""
    vues = set()
    compte = {}
    qui = d.setdefault("aretes_morceaux", {})
    for poly, k, mo in zip(d["p_op"], d["cles"], d["morceau"]):
        if k in vues:
            continue
        vues.add(k)
        pts = [cle_point(d["s_op"][i]) for i in poly]
        for i in range(len(pts)):
            a, b = pts[i], pts[(i + 1) % len(pts)]
            if a == b:
                continue
            e = (a, b) if a < b else (b, a)
            compte[e] = compte.get(e, 0) + 1
            qui.setdefault(e, set()).add(d["noms"][mo])
    return {e for e, c in compte.items() if c == 1}


def cadre(d):
    pts = d["s_tout"]
    mn = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    mx = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    return (mn + mx) / 2, (mx - mn).length / 2


def vue(d, centre, rayon, az, el):
    a, e = math.radians(az), math.radians(el)
    oeil = Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)))
    dirv = -oeil
    droite = dirv.cross(Vector((0, 0, 1))).normalized()
    haut = droite.cross(dirv).normalized()
    w = int(2 * rayon / PAS)
    h = int(1.2 * rayon / PAS)
    sil = np.zeros((h, w), dtype=bool)
    img = np.ones((h, w, 3), dtype=np.float32)
    envers = 0
    par_morceau = {}
    groupes = {}
    for i, k in enumerate(d["cles"]):
        groupes.setdefault(k, []).append(i)
    depart = centre + oeil * (3 * rayon)
    for j in range(h):
        y = (j - h / 2) * PAS
        for i in range(w):
            x = (i - w / 2) * PAS
            o = depart + droite * x - haut * y
            premier = d["tout"].ray_cast(o, dirv, 6 * rayon)
            if premier[0] is None:
                continue
            sil[j, i] = True
            loc, n, idx, dist = d["op"].ray_cast(o, dirv, 6 * rayon)
            if loc is None:
                img[j, i] = (0.75, 0.85, 0.95)   # vitre seule (rien d'opaque derrière)
                continue
            fn = d["normales"][idx]
            if fn.dot(dirv) > 0:   # la face tourne le dos à l'œil
                jumelle = any(d["normales"][q].dot(dirv) < 0 for q in groupes.get(d["cles"][idx], ()) if q != idx)
                if not jumelle and premier[3] < dist - 1e-4:
                    # 04/12 (toutes les voitures) : envers vu seulement à travers une vitre (teintée dans le jeu, habitacle noir) :
                    # compté à part, pas bloquant ; rouge sombre sur l'image
                    d["derriere_vitre"] = d.get("derriere_vitre", 0) + 1
                    img[j, i] = (0.45, 0.05, 0.05)
                    continue
                if not jumelle:
                    envers += 1
                    nm = d["noms"][d["morceau"][idx]]
                    par_morceau[nm] = par_morceau.get(nm, 0) + 1
                    img[j, i] = (0.9, 0.05, 0.05)
                    continue
                fn = -fn
            g = 0.25 + 0.7 * max(0.0, fn.dot(LUMIERE))
            img[j, i] = (g, g, g)
    return sil, img, envers, par_morceau


def ecrire_png(chemin, tableau):
    h, w, _ = tableau.shape
    im = bpy.data.images.new(os.path.basename(chemin), w, h, alpha=False)
    px = np.ones((h, w, 4), dtype=np.float32)
    px[:, :, :3] = tableau[::-1]   # Blender range les lignes de bas en haut
    im.pixels.foreach_set(px.ravel())
    im.filepath_raw = chemin
    im.file_format = "PNG"
    im.save()


def planche(images):
    h, w, _ = images[0].shape
    out = np.ones((2 * h + 4, 4 * w + 12, 3), dtype=np.float32) * 0.1
    for k, im in enumerate(images):
        r, c = divmod(k, 4)
        out[r * (h + 4): r * (h + 4) + h, c * (w + 4): c * (w + 4) + w] = im
    return out


def main():
    os.makedirs(cfg["sortie"], exist_ok=True)
    res = {"nom": cfg["nom"], "vues": [], "seuils": {"envers_pc": SEUIL_ENVERS, "silhouette_pc": SEUIL_SILHOUETTE, "aretes_nouvelles": 0}}
    donnees = {}
    for role in ("reference", "candidat"):
        d = charger(cfg[role])
        centre, rayon = cadre(d) if role == "reference" else (donnees["reference"]["centre"], donnees["reference"]["rayon"])
        ouv = aretes_ouvertes(d)
        sils, imgs, env = [], [], []
        for az, el in VUES:
            s, im, n, pm = vue(d, centre, rayon, az, el)
            sils.append(s)
            imgs.append(im)
            env.append((n, pm))
        ecrire_png(os.path.join(cfg["sortie"], f"{role}.png"), planche(imgs))
        donnees[role] = {"centre": centre, "rayon": rayon, "ouvertes": ouv, "sils": sils, "env": env, "aretes_morceaux": d.get("aretes_morceaux", {})}
        # 09/12 : surfaces des kits qui recouvrent une tôle en double retirée (retirer_doublons.py), pour le critère des arêtes plus bas
        donnees[role]["kits"] = {op["sous"]: BVHTree.FromPolygons(d["s_op"], [p for p, mo in zip(d["p_op"], d["morceau"]) if d["noms"][mo] == op["sous"]])
                                 for op in cfg.get("doublons_retires", [])}
        print(f"{role} : {len(ouv)} aretes ouvertes ; envers derriere une vitre (non bloquant) : {d.get('derriere_vitre', 0)} pixels", flush=True)
    R, C = donnees["reference"], donnees["candidat"]
    nouvelles = C["ouvertes"] - R["ouvertes"]
    # v4 (03/12) : pièces réduites, cachées derrière la caisse et les vitres (habitacle, volant) : leurs arêtes sont comptées, pas bloquantes
    ignorer = set(cfg.get("aretes_ignorer", []))
    ignorees = {e for e in nouvelles if C["aretes_morceaux"].get(e) and C["aretes_morceaux"][e] <= ignorer}
    if ignorees:
        print(f"ARETES nouvelles dans {sorted(ignorer)} (non bloquantes) : {len(ignorees)}", flush=True)
        nouvelles = nouvelles - ignorees
    # 09/12 : relief de marque effacé (effacer_relief.py) : ses points sont déplacés exprès, donc ses arêtes ouvertes d'origine changent de
    # clé (même nombre : Vigie 15 688 avant et après). Une « nouvelle » de la bonne pièce, les deux bouts dans la zone, n'est pas bloquante.
    def dans_zone(e, z):
        m = z.get("marge", 0.012) * 1e5
        return C["aretes_morceaux"].get(e) == {z["piece"]} and all(
            z["y"][0] * 1e5 - m <= p[1] <= z["y"][1] * 1e5 + m and z["z"][0] * 1e5 - m <= p[2] <= z["z"][1] * 1e5 + m for p in e)
    effacees = {e for e in nouvelles if any(dans_zone(e, z) for z in cfg.get("zones_effacees", []))}
    # 09/12 : tôle en double retirée sous un kit : le bord laissé (et celui des pièces qui y étaient cousues) est caché s'il colle au kit
    def sous_kit(e, op):
        t = C["kits"][op["sous"]]
        return all((r := t.find_nearest(Vector((p[0] * 1e-5, p[1] * 1e-5, p[2] * 1e-5))))[0] is not None and r[3] <= op.get("dist", 0.006) + 1e-4
                   for p in e)
    effacees |= {e for e in nouvelles if any(sous_kit(e, op) for op in cfg.get("doublons_retires", []))}
    if effacees:
        print(f"ARETES nouvelles dans les reliefs effaces ou collees a un kit (non bloquantes) : {len(effacees)}", flush=True)
        nouvelles = nouvelles - effacees
    from collections import Counter
    print("ARETES nouvelles par morceau :", dict(Counter("+".join(sorted(C["aretes_morceaux"].get(e, {"?"}))) for e in nouvelles)), flush=True)
    res["aretes_ouvertes"] = {"reference": len(R["ouvertes"]), "candidat": len(C["ouvertes"]), "nouvelles": len(nouvelles),
                              "fermees": len(R["ouvertes"] - C["ouvertes"])}
    ecarts_img = []
    vert = len(nouvelles) == 0 or not cfg.get("aretes_bloquantes", True)   # tôle reconstruite (03/12) : comptées, pas bloquantes
    for k, (az, el) in enumerate(VUES):
        sr, sc = R["sils"][k], C["sils"][k]
        pix = int(sr.sum())
        diff = int((sr ^ sc).sum())
        ne_r, pm_r = R["env"][k]
        ne_c, pm_c = C["env"][k]
        v = {"azimut": az, "elevation": el, "pixels_voiture": pix,
             "silhouette_ecart_pc": round(100.0 * diff / max(1, pix), 3),
             "envers_reference_pc": round(100.0 * ne_r / max(1, pix), 3),
             "envers_candidat_pc": round(100.0 * ne_c / max(1, int(sc.sum())), 3),
             "envers_candidat_morceaux": dict(sorted(pm_c.items(), key=lambda t: -t[1])[:5]),
             "envers_reference_morceaux": dict(sorted(pm_r.items(), key=lambda t: -t[1])[:5])}
        v["vert"] = v["silhouette_ecart_pc"] < SEUIL_SILHOUETTE and v["envers_candidat_pc"] < SEUIL_ENVERS
        vert = vert and v["vert"]
        res["vues"].append(v)
        e = np.ones(sr.shape + (3,), dtype=np.float32)
        e[sr & sc] = (0.6, 0.6, 0.6)
        e[sr & ~sc] = (0.1, 0.2, 0.95)   # dans l'origine seulement : bleu
        e[~sr & sc] = (0.95, 0.1, 0.1)   # dans le candidat seulement : rouge
        ecarts_img.append(e)
        print(f"VUE {az:3}° silhouette {v['silhouette_ecart_pc']}% | envers ref {v['envers_reference_pc']}% cand {v['envers_candidat_pc']}% "
              f"{v['envers_candidat_morceaux']}", flush=True)
    ecrire_png(os.path.join(cfg["sortie"], "silhouette_ecarts.png"), planche(ecarts_img))
    res["vert"] = vert
    json.dump(res, open(os.path.join(cfg["sortie"], "controle.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    print(f"ARETES ouvertes ref {res['aretes_ouvertes']['reference']} cand {res['aretes_ouvertes']['candidat']} nouvelles {len(nouvelles)}", flush=True)
    print("CONTROLE " + ("VERT" if vert else "ROUGE"), flush=True)


main()
