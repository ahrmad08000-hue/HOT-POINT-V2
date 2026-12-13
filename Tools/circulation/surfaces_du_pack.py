"""TM4 (circulation) : écrit Data/CirculationSurfaces.csv, les 38 matériaux physiques de sol du pack PACK_CONDUITE
(DrivingData/terrain_et_routes/grip_et_collision_des_voitures/c_grip_ref.json, « materiaux.tables » : Friction sèche, WetFriction
mouillée, StaticFriction, Restitution, SurfaceType ; valeur absente = défaut du matériau, « materiaux.defauts »).
La circulation s'en sert pour l'adhérence de ses voitures (virages, freinage) selon le sol touché et la pluie, et pour la matière de
leur caisse (« Car »). Lecture seule du pack. Usage : python -I -B Tools/circulation/surfaces_du_pack.py [dossier_du_pack]
"""
import csv
import json
import os
import sys

PACK = sys.argv[1] if len(sys.argv) > 1 else r"D:\ingenering\PACK_CONDUITE"
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SORTIE = os.path.join(RACINE, "Data", "CirculationSurfaces.csv")
SOURCE = os.path.join(PACK, "DrivingData", "terrain_et_routes", "grip_et_collision_des_voitures", "c_grip_ref.json")


def main():
    d = json.load(open(SOURCE, encoding="utf-8-sig"))["materiaux"]
    defauts = d["defauts"]
    lignes = []
    for m in d["tables"]:
        nom = m["nom"].replace("PhysicalMaterial_", "")
        ligne = {"Name": nom}
        for cle, col in (("Friction", "adherence_seche"), ("WetFriction", "adherence_mouillee"),
                         ("StaticFriction", "frottement_statique"), ("Restitution", "rebond")):
            v = m.get(cle)
            ligne[col] = defauts[cle] if v is None else v
        ligne["type_surface"] = m.get("SurfaceType", 0) or 0
        ligne["roulable"] = 1 if m.get("roule_dessus_probable") else 0
        lignes.append(ligne)
    with open(SORTIE, "w", newline="", encoding="utf-8") as s:
        w = csv.DictWriter(s, fieldnames=["Name", "adherence_seche", "adherence_mouillee", "frottement_statique", "rebond",
                                          "type_surface", "roulable"])
        w.writeheader()
        w.writerows(lignes)
    print(f"{len(lignes)} surfaces -> {SORTIE}")


if __name__ == "__main__":
    main()
