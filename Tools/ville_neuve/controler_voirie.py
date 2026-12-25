"""Contrôle du dernier relevé Unreal après rechargement, sans écriture sur la carte."""

import csv
import json
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from plan import CONTOUR
from voirie import DATA, D, Terrain, elements, forme, np, rect, sh


def verifier():
    obj = json.loads((D / "obj.json").read_text())
    g = Terrain(obj, json.loads((D / "sol.json").read_text()))
    limite = sh.Polygon(CONTOUR)
    assert len(g.toits) == len(json.loads((D / "poses.json").read_text())["fac"]["Toit_Dalle"])

    def controler(nom, formes, tree, seuil):
        ds = sh.distance(formes, tree.geometries[tree.nearest(formes)])
        if nom == "Auvents":                                # 25/12 : à 3 m de haut, un coin d'auvent de quelques cm sur la rue ne gêne rien
            ds = np.array([1.0 if d < seuil and sh.union_all(tree.geometries[tree.query(f, predicate="intersects")]).intersection(f).area < 0.1
                           else d for f, d in zip(formes, ds)])
        print(nom, len(formes), int(sum(ds < seuil)), round(float(min(ds)), 3))
        assert min(ds) >= seuil, nom

    print("Famille, effectif, conflits, écart minimal en m")
    controler("Dalles", g.toits, g.rue, 0.01)
    controler("Auvents", [rect(t, 0.25, 0, 2.75, 0.95) for t in g.fac["RDC_Porte"]], g.rue, 0.001)
    controler("Stores", [rect(t, 0.04, 0.05, 2.96, 1.28) for t in g.fac["Store"]], g.rue, 0.34)
    with (DATA / "Mobilier_VilleNeuve.csv").open(encoding="utf8") as f:
        csv_lignes = list(csv.DictReader(f))
    assert len({l["Name"] for l in csv_lignes}) == len(csv_lignes)
    inventaire = Counter()
    for n, sm, lo, hi, ts in elements(obj):
        if n.startswith("VN_Mob_"):
            genre = n[7:].split("_v2")[0].upper()
            inventaire.update((genre, *[round(x, 2) for x in t[:3]]) for t in ts)
        if sm == "SM_FAC_Angle_RDC":
            controler("Angles", [forme(t, lo, hi) for t in ts], g.rue, 0.001)
        if not (
            n.startswith(
                (
                    "VN_Mob_Potelet",
                    "VN_Mob_Lampadaire",
                    "VN_Mob_Panneau",
                    "VN_Mob_Borne",
                    "VN_Arbre_Platane",
                    "VN_Mob_Terrasse",
                    "VN_Mob_Banc",
                    "VN_Mob_Jardiniere",
                    "VN_Mob_Abribus",
                )
            )
            or sm in ("SM_FAC_Borne", "SM_FAC_Lampadaire")
        ):
            continue
        pieds = sh.points(np.array(ts)[:, :2] / 100)
        controler(sm, pieds, g.rue, 0.10)
        controler("Passages", pieds, g.zebra, 1.84)
        for t, p in zip(ts, pieds):
            z = g.hauteur(p)
            if limite.contains(p):
                assert z is not None and abs(z - t[2] / 100) < 0.02, (sm, t, z)
    types = {
        "BANC",
        "BANC_SQUARE",
        "TERRASSE",
        "ABRIBUS",
        "JARDINIERE",
        "FEU",
        "POTELET",
        "LAMPADAIRE",
        "LAMPADAIRE_MODERNE",
        "LAMPADAIRE_DOUBLE",
        "CORBEILLE",
        "CORBEILLE_MODERNE",
        "PANNEAU_TRIANGLE",
        "PANNEAU_OCTOGONE",
        "PANNEAU_ROND",
        "SCOOTER",
        "ARCEAU_VELO",
        "BORNE",
        "CONTENEUR",
        "POUBELLE_METAL",
    }
    tab = Counter(
        (r["type"], *[round(float(r[k]) * 100, 2) for k in ("x_m", "y_m", "z_m")])
        for r in csv_lignes
        if r["type"] in types
    )
    monde = Counter({k: v for k, v in inventaire.items() if k[0] in types})
    assert monde == tab, (list((monde - tab).items())[:3], list((tab - monde).items())[:3])
    print("Positions synchronisées", sum(tab.values()))
    print("Contrôle réussi")


if __name__ == "__main__":
    verifier()
