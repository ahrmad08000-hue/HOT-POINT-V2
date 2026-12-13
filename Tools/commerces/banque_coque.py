"""S13 (13/11) : le plan de la banque recalé dans la coque du pack ModularBank posée par la session carte (S9, 13/11 à 09 h 33).

Source : Tools/commerces/banque_plan_45x42.csv (le plan du 11/11, dessiné pour un rez-de-chaussée de 45 × 42 m, repère du lot :
x vers la façade). Sortie : Data/Banque_Mobilier.csv, le même plan dans l'intérieur de la coque (murs relevés dans
Data/VilleNeuve/Kits.csv, kit BANQUE : x de -19,7 à 19,1 m, y de -17,6 à 17,5 m ; plafond à 3,8 m) :
  - chaque place et chaque objet isolé garde sa place relative (x et y mis à l'échelle de l'intérieur) ;
  - une rangée de modules (pas de moins de 6 m : murs du hall, coffres, classeurs) garde son pas et perd des éléments, centrée
    au même endroit relatif (pas de modules qui se chevauchent) ; deux objets loin l'un de l'autre (pas de 6 m et plus : sièges,
    canapés, plantes de part et d'autre du hall) gardent leur symétrie, leur écart mis à l'échelle.
Idempotent : on repart toujours du plan source.

  python -I -B Tools/commerces/banque_coque.py
"""
import csv
import io
import os

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SOURCE = os.path.join(RACINE, "Tools", "commerces", "banque_plan_45x42.csv")
SORTIE = os.path.join(RACINE, "Data", "Banque_Mobilier.csv")
# l'étendue du plan source (relevée sur ses lignes) et l'intérieur de la coque, à 30 cm des faces des murs
SOURCE_X, SOURCE_Y = (-23.1, 22.1), (-20.6, 20.6)
COQUE_X, COQUE_Y = (-18.0, 18.0), (-16.3, 16.3)   # coque de banque de S19 (13/11 soir) : 37,2 m (x) sur 33,8 m (y), murs de 30 cm
PAS_MODULE_M = 6.0
# sol de la coque : 0 sur la coque ModularBank (sol du lot) ; 0,16 m dans la coque de S19 (pied au z du lot + 2 cm, S9, 13/11)
SOL_Z_M = 0.16


def echelle(source, cible):
    a = (cible[1] - cible[0]) / (source[1] - source[0])
    return a, cible[0] - a * source[0]


AX, BX = echelle(SOURCE_X, COQUE_X)
AY, BY = echelle(SOURCE_Y, COQUE_Y)


def axe(debut, pas, n, a, b):
    """(nouveau début, nouveau pas, nouveau nombre) pour une rangée le long d'un axe."""
    if n <= 1 or pas == 0:
        return a * debut + b, pas, n
    if abs(pas) >= PAS_MODULE_M:
        return a * debut + b, pas * a, n
    centre = a * (debut + pas * (n - 1) / 2.0) + b
    n2 = max(1, round(n * a))
    return centre - pas * (n2 - 1) / 2.0, pas, n2


def main():
    with open(SOURCE, newline="", encoding="utf-8") as f:
        lecteur = csv.DictReader(f)
        tete = lecteur.fieldnames
        lignes = list(lecteur)
    for l in lignes:
        if l["role"].startswith("HABIT_"):
            continue
        assert l["fx"] in ("0", "0.0") and l["fy"] in ("0", "0.0"), l["Name"]
        x, px, nx = axe(float(l["dx_m"]), float(l["pas_x_m"] or 0), int(l["nx"] or 1), AX, BX)
        y, py, ny = axe(float(l["dy_m"]), float(l["pas_y_m"] or 0), int(l["ny"] or 1), AY, BY)
        l["dx_m"], l["dy_m"] = "%.2f" % x, "%.2f" % y
        l["pas_x_m"], l["pas_y_m"] = ("%.2f" % px).rstrip("0").rstrip(".") or "0", ("%.2f" % py).rstrip("0").rstrip(".") or "0"
        l["nx"], l["ny"] = str(nx), str(ny)
        l["z_m"] = "%.2f" % (float(l["z_m"] or 0) + SOL_Z_M)
        # le mur du hall resserré : ses panneaux se recouvrent un peu ; ceux-ci passent 3 cm devant (pas de scintillement)
        if l["Name"] in ("BANQUE_GUICHET_PAN_G", "BANQUE_GUICHET_PAN_D", "BANQUE_MUR_HALL_D1"):
            l["dx_m"] = "%.2f" % (float(l["dx_m"]) + 0.03)
        # la porte de service : l'ouverture laissée par S9 dans le mur du fond (3 m de large, centrée sur y = 13,1 m, x = -18,66 m)
        if l["Name"] == "BANQUE_PORTE_SERVICE":
            l["dx_m"], l["dy_m"] = "-18.10", "13.10"
    tampon = io.StringIO()
    w = csv.DictWriter(tampon, fieldnames=tete, lineterminator="\n")
    w.writeheader()
    w.writerows(lignes)
    with open(SORTIE, "w", newline="", encoding="utf-8") as f:
        f.write(tampon.getvalue())
    print(f"Banque_Mobilier.csv : {len(lignes)} lignes recalées (x × {AX:.3f}, y × {AY:.3f})")


if __name__ == "__main__":
    main()
