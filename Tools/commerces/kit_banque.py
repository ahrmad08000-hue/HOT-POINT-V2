"""S13 (13/11) : la lumière intérieure de la banque de la ville neuve (S15, 12/11 au soir : « banque noire, aucune lumière intérieure »).

Écrit les lignes LUMIERE du type BANQUE (carte L_VilleNeuve) dans Data/Commerces_Kit.csv (les autres lignes restent) : une grille de
lampes de plafond sans ombre sur le rez-de-chaussée du plan de la banque (Data/Banque_Mobilier.csv), posées par chaque machine
(HotPointDecor::ConstruireKit, appelé par AHotPointBanque). Pas d'ombre : budget des lumières (STYLE.md §10) ; la coque de la banque
est posée par la session carte (S9, 13/11).

  python -I -B Tools/commerces/kit_banque.py
"""
import csv
import io
import os

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CHEMIN = os.path.join(RACINE, "Data", "Commerces_Kit.csv")
TETE = ["Name", "type", "carte", "role", "maillage", "x_m", "y_m", "z_m", "lacet_deg", "tangage_deg", "roulis_deg", "ech_x", "ech_y",
        "ech_z", "collision", "distance_m", "intensite", "rayon_m", "couleur", "notes"]
XS = (-12.0, 0.0, 12.0)   # dans la coque de S9 (13/11) : intérieur x de -19,1 à 18,2 m, y de -16,6 à 16,6 m
YS = (-10.5, 0.0, 10.5)
HAUTEUR_M = 4.6          # sous la dalle du rez-de-chaussée de 6 m de la coque de S19 (13/11 soir)
INTENSITE = 8000.0          # unités par défaut d'une lampe ponctuelle du moteur (celles des lampes du pack Gun_Shop : 5000)
RAYON_M = 16.0
COULEUR = "1:0.93:0.82"     # blanc chaud (hall en marbre et or de ROB RUN)


def main():
    with open(CHEMIN, newline="", encoding="utf-8") as f:
        autres = [l for l in csv.DictReader(f) if l["type"] != "BANQUE"]
    lignes = []
    for x in XS:
        for y in YS:
            lignes.append({"Name": "BANQUE_KIT_%02d" % len(lignes), "type": "BANQUE", "carte": "L_VilleNeuve", "role": "LUMIERE", "maillage": "",
                           "x_m": "%.1f" % x, "y_m": "%.1f" % y, "z_m": "%.2f" % (HAUTEUR_M + 0.16), "lacet_deg": "0", "tangage_deg": "0",
                           "roulis_deg": "0", "ech_x": "1", "ech_y": "1", "ech_z": "1", "collision": "0", "distance_m": "",
                           "intensite": "%.0f" % INTENSITE, "rayon_m": "%.0f" % RAYON_M, "couleur": COULEUR,
                           "notes": "S13 (13/11) : lumière intérieure de la banque, Tools/commerces/kit_banque.py"})
    # la porte de devant de la coque (BP_Doors du pack ModularBank, posé par S9) : ouverte, comme celle de l'armurerie
    lignes.append({"Name": "BANQUE_KIT_PORTE", "type": "BANQUE", "carte": "L_VilleNeuve", "role": "PORTE_OUVERTE",
                   "maillage": "/Game/ModularBank/Models/SM_Doors", "x_m": "0", "y_m": "0", "z_m": "0", "lacet_deg": "0", "tangage_deg": "0",
                   "roulis_deg": "0", "ech_x": "1", "ech_y": "1", "ech_z": "1", "collision": "0", "distance_m": "", "intensite": "",
                   "rayon_m": "", "couleur": "", "notes": "S13 (13/11) : porte de devant de la coque de la banque, ouverte"})
    tampon = io.StringIO()
    w = csv.DictWriter(tampon, fieldnames=TETE, lineterminator="\n")
    w.writeheader()
    w.writerows(autres + lignes)
    with open(CHEMIN, "w", newline="", encoding="utf-8") as f:
        f.write(tampon.getvalue())
    print(f"Commerces_Kit.csv : {len(lignes)} lampes pour la banque ; {len(autres)} autres lignes gardées")


if __name__ == "__main__":
    main()
