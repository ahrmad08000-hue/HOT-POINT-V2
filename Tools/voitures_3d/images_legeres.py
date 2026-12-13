# -*- coding: utf-8 -*-
"""Relevé sans Unreal (30/11, allègement des textures) : les images de chaque voiture légère, lues dans ses fichiers d'import
(Saved/Claude/TC1/propres/<Nom>/<Nom>_Caisse.glb et _Roue.glb) : nom, taille en px, Mo, et une empreinte du contenu.
Une image d'un fichier peut servir à plusieurs matières ; l'import d'Unreal en fait alors plusieurs textures (T_X, T_X1, T_X2…) :
ce relevé dit lesquelles sont la même image. Écrit Saved/Claude/TC1/textures_3011/images_legeres.json.

  python -I -B Tools/voitures_3d/images_legeres.py
"""
import glob
import hashlib
import json
import os
import struct

RACINE = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
PROPRES = os.path.join(RACINE, "Saved", "Claude", "TC1", "propres")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TC1", "textures_3011")


def images(p):
    d = open(p, "rb").read()
    n = struct.unpack("<I", d[12:16])[0]
    j = json.loads(d[20:20 + n])
    debut = 20 + n + 8
    out = {}
    for im in j.get("images", []):
        bv = j["bufferViews"][im["bufferView"]]
        o = debut + bv.get("byteOffset", 0)
        b = d[o:o + bv["byteLength"]]
        w, h = struct.unpack(">II", b[16:24]) if b[:4] == b"\x89PNG" else (0, 0)
        out[im.get("name")] = {"px": [w, h], "mo": round(len(b) / 1e6, 3), "md5": hashlib.md5(b).hexdigest()}
    return out


def main():
    res = {}
    for caisse in sorted(glob.glob(os.path.join(PROPRES, "*", "*_Caisse.glb"))):
        nom = os.path.basename(caisse)[:-len("_Caisse.glb")]
        im = images(caisse)
        roue = os.path.join(PROPRES, nom, f"{nom}_Roue.glb")
        if os.path.exists(roue):
            for k, v in images(roue).items():
                im.setdefault(k, v)
        res[nom] = im
        print(f"{nom:20} {len(im):3} images, {sum(v['mo'] for v in im.values()):5.1f} Mo, plus grande {max([max(v['px']) for v in im.values()] or [0])} px")
    os.makedirs(SORTIE, exist_ok=True)
    json.dump(res, open(os.path.join(SORTIE, "images_legeres.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)


if __name__ == "__main__":
    main()
