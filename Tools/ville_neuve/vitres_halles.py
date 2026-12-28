"""DA2 (28/12) : les lignes « vitre » de Data/VilleNeuve/Vitres.csv des immeubles modernes, refaites d'après les vitres
réellement posées (Saved/Claude/TM3/blender/moderne.json). Sans elles, des vitrines ne se cassaient pas et d'anciennes
lignes cassaient du vide. Python seul : python -I -B -X utf8 Tools/ville_neuve/vitres_halles.py  (relançable)"""
import csv
import json
import math
import sys
from pathlib import Path

RACINE = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(RACINE / "Tools" / "ville_neuve"))
import plan as P                                                       # noqa: E402

CSV = RACINE / "Data" / "VilleNeuve" / "Vitres.csv"
BLENDER = RACINE / "Saved" / "Claude" / "TM3" / "blender"
emprises = json.loads((BLENDER / "moderne_emprises.json").read_text(encoding="utf-8"))
pieces = json.loads((BLENDER / "moderne.json").read_text(encoding="utf-8"))


def pres(p, marge):
    for c in emprises:
        if P.dans_polygone(p, c):
            return True
        if any(P.distance_segment(p, tuple(a), tuple(b))[0] < marge for a, b in zip(c, c[1:] + c[:1])):
            return True
    return False


with CSV.open(encoding="utf-8-sig", newline="") as f:
    lecteur = csv.DictReader(f)
    colonnes, lignes = lecteur.fieldnames, list(lecteur)

gardees, noms_libres = [], []
for r in lignes:
    p = (float(r["x_cm"]) / 100, float(r["y_cm"]) / 100)
    moderne = r["type"] == "VITRE_VITRINE" and r["hauteur_cm"] == "315" and pres(p, 1.6)   # les vitrines modernes d'avant
    fantome = pres(p, 0.4)                                                 # une vieille vitre restée dans un immeuble ôté
    (noms_libres if moderne or fantome else gardees).append(r)
noms_libres = [r["Name"] for r in noms_libres]
dernier = max(int(r["Name"].split("_")[1]) for r in lignes)

neuves = []
for piece, pos, lacet, ech, *_ in pieces:
    if piece != "Vitre":
        continue
    a = math.radians(lacet)
    ux, uy, nx, ny = math.cos(a), math.sin(a), -math.sin(a), math.cos(a)
    large, haut = ech[0], ech[2]
    x = pos[0] / 100 + ux * large / 2 + nx * 0.10                          # la pièce est à 8 cm derrière la façade
    y = pos[1] / 100 + uy * large / 2 + ny * 0.10
    z = pos[2] / 100 + haut / 2
    if noms_libres:
        nom = noms_libres.pop(0)
    else:
        dernier += 1
        nom = f"VITRE_{dernier:06d}"
    neuves.append({"Name": nom, "type": "VITRE_VITRINE", "x_cm": round(x * 100), "y_cm": round(y * 100), "z_cm": round(z * 100),
                   "nx": f"{nx:.4f}", "ny": f"{ny:.4f}", "largeur_cm": round(large * 100), "hauteur_cm": round(haut * 100)})

tout = sorted(gardees + neuves, key=lambda r: r["Name"])
with CSV.open("w", encoding="utf-8", newline="") as f:
    e = csv.DictWriter(f, colonnes, lineterminator="\n")
    e.writeheader()
    e.writerows(tout)
print(f"vitres : {len(lignes)} avant, {len(lignes) - len(gardees)} retirées, {len(neuves)} posées, {len(tout)} après")
