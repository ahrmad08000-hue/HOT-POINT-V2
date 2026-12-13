"""TM4 (circulation) : écrit Data/CirculationCouleurs.csv à partir des peintures de trafic du pack PACK_CONDUITE
(vehicle_data/Vehicles/Database/Traffic_CarPaint/*.json : couleur linéaire R, G, B de chaque peinture « DVKCarPaintDataAsset »).
Lecture seule du pack ; rien d'autre n'est lu. Usage : python -I -B Tools/circulation/couleurs_du_pack.py [dossier_du_pack]
"""
import csv
import glob
import json
import os
import sys

PACK = sys.argv[1] if len(sys.argv) > 1 else r"D:\ingenering\PACK_CONDUITE"
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SORTIE = os.path.join(RACINE, "Data", "CirculationCouleurs.csv")


def main():
    lignes = []
    for f in sorted(glob.glob(os.path.join(PACK, "vehicle_data", "Vehicles", "Database", "Traffic_CarPaint", "*.json"))):
        for a in json.load(open(f, encoding="utf-8-sig")):
            c = a.get("props", {}).get("Color")
            if not c:
                continue
            nom = a["name"].replace("_DataAsset", "")
            # « Common_* » : les teintes communes à toutes les voitures du trafic ; les autres sont propres à un modèle du pack.
            # Nom neutre (aucun nom de modèle ni de marque, même interne) : TEINTE_nn ; la source garde le fichier lu.
            commune = nom.startswith("Common_")
            lignes.append({"Name": f"TEINTE_{len(lignes) + 1:02d}", "r": round(c["R"], 6), "g": round(c["G"], 6), "b": round(c["B"], 6),
                           "commune": 1 if commune else 0, "poids": 1.0, "source": "PACK_CONDUITE Traffic_CarPaint/" + os.path.basename(f)})
    with open(SORTIE, "w", newline="", encoding="utf-8") as s:
        w = csv.DictWriter(s, fieldnames=["Name", "r", "g", "b", "commune", "poids", "source"])
        w.writeheader()
        w.writerows(lignes)
    print(f"{len(lignes)} couleurs -> {SORTIE}")


if __name__ == "__main__":
    main()
