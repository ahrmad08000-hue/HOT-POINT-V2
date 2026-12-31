"""27/12 : la banque habillée (elle était une grande salle nue) : salle des coffres fermée jusqu'au plafond, marbre, bureau du directeur,
tableaux, or. Seulement des pièces du pack ModularBank, comme le reste. Lignes « BANQUE_D27_* » de Data/Banque_Mobilier.csv, refaites à
chaque lancement ; les autres lignes ne bougent pas (sauf les billets vert fluo, remplacés par ceux de ModularBank).

  python -I -B Tools/commerces/banque_decor.py
Puis : table livrée DT_BanqueMobilier (git lfs lock, essai Atelier.CreerTablesS13), et verifier_passages.py : on doit pouvoir marcher partout où le braquage le demande.
Repère : x vers la façade, y vers la droite, sol 0,16 m, plafond 5,34 m, intérieur ±18 (x) et ±16,3 (y).
"""
import csv
import os

CHEMIN = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "Data", "Banque_Mobilier.csv")
M, P = "/Game/ModularBank/Models/", "/Game/ModularBank/Models/Props/"
lignes = []


def poser(nom, mailles, x, y, z=0.16, lacet=0, taille=0, nx=1, ny=1, nz=1, px=0, py=0, pz=0, bloque=1, role="DECOR", notes=""):
    lignes.append(dict(Name="BANQUE_D27_" + nom, type="BANQUE", role=role, maillages=mailles, fx=0, fy=0, dx_m="%.2f" % x, dy_m="%.2f" % y,
                       z_m="%.3f" % z, lacet_deg=lacet, taille_m=taille, nx=nx, ny=ny, nz=nz, pas_x_m=px, pas_y_m=py, pas_z_m=pz,
                       collision=bloque, aliment="", quand="", notes=notes))


def mur(nom, x, y, le_long_de_x, taille, n=1, pas=0, z=0.16, nu=""):
    """Un mur vu des deux côtés : deux panneaux dos à dos (celui du pack n'a qu'une face).
    nu : le côté (A ou B) sans papier peint, celui de la salle des coffres."""
    for cote, lacet, d in (("A", 90 if le_long_de_x else 0, 0.06), ("B", 270 if le_long_de_x else 180, -0.06)):
        poser(f"{nom}_{cote}", M + ("SM_Ext_Wall2" if cote == nu else "SM_Wall3"), x + (0 if le_long_de_x else d), y + (d if le_long_de_x else 0), z, lacet, taille,
              nx=n if le_long_de_x else 1, ny=1 if le_long_de_x else n, px=pas if le_long_de_x else 0, py=0 if le_long_de_x else pas)


# la salle des coffres : fermée sur ses quatre côtés jusqu'au plafond (panneau : largeur = 0,75 x taille)
mur("COFFRES_G", -14.80, -6.05, True, 5.73, 2, 4.30, -0.35, nu="A")
mur("COFFRES_D", -14.80, 6.05, True, 5.73, 2, 4.30, -0.35, nu="B")
mur("COFFRES_FOND", -17.00, -4.05, False, 5.40, 3, 4.05, nu="A")
mur("COFFRES_FACE_G", -8.20, -3.85, False, 6.00, z=-0.55, nu="B")
mur("COFFRES_FACE_D", -8.20, 3.85, False, 6.00, z=-0.55, nu="B")
poser("COFFRES_LINTEAU", M + "SM_Block", -8.36, 0, 3.08, 0, 3.4)
poser("COFFRES_SOL", M + "SM_Floor2", -15.55, -4.5, 0.165, 0, 3, nx=3, ny=4, px=3, py=3, bloque=0)
poser("COFFRES_LAMPES", P + "SM_Ceiling_Lamp", -14.5, 0, 5.18, 0, 1.2, nx=2, px=4, bloque=0)
# le hall : marbre et lustres
poser("HALL_SOL", M + "SM_Floor1", 7.65, -14.7, 0.165, 0, 4.2, nx=3, ny=8, px=4.2, py=4.2, bloque=0)
poser("HALL_LUSTRES", P + "SM_Lamp_Large", 12.0, -7.0, 3.30, 0, 2.6, ny=2, py=14, bloque=0)
poser("HALL_TABLEAUX_G", P + "SM_Painting3|" + P + "SM_Painting5", 8.6, -16.45, 2.1, 90, 2.8, nx=2, px=6.0, bloque=0)
poser("HALL_TABLEAUX_D", P + "SM_Painting4|" + P + "SM_Painting5", 8.6, 16.45, 2.1, 270, 2.8, nx=2, px=6.0, bloque=0)
# le bureau du directeur : une vraie pièce, porte vers les bureaux
mur("DIRECTEUR_FACE", -4.50, 9.20, True, 5.40)
# la forme solide de cette pièce bouche son ouverture (mesuré le 27/12 : le tiroir du code était hors d'atteinte) : vue seulement
poser("DIRECTEUR_PORTE", M + "SM_Wall_Doors_Big", -0.45, 9.20, 0.16, 0, 5.4, bloque=0)
mur("DIRECTEUR_G", -6.52, 11.05, False, 4.90, 2, 3.67)
mur("DIRECTEUR_D", 1.58, 11.05, False, 4.90, 2, 3.67)
poser("DIRECTEUR_TABLEAU", P + "SM_Painting4", 1.42, 12.0, 1.7, 180, 1.9, bloque=0)
poser("DIRECTEUR_TAPIS", P + "SM_Carpet", -2.6, 12.0, 0.17, 90, 4.2, bloque=0)
# l'or : le chariot du pack et une palette de lingots au fond, face à la porte (caisses, puis quatre rangs) ; jamais devant un coffre
poser("OR_CHARIOT", P + "SM_Gold_Cart", -10.60, -2.35, 0.16, 90)
poser("OR_CAISSES", P + "SM_Gold_Box1", -15.35, -0.24, 0.16, 0, nx=2, ny=3, px=0.50, py=0.24)
poser("OR_LINGOTS", P + "SM_Gold_Bar", -15.43, -0.22, 0.345, 90, 0.34, nx=3, ny=4, nz=4, px=0.36, py=0.15, pz=0.056, bloque=0)
# 31/12 : la palette du fond (haute de 57 cm) disparaissait derrière la table (1,04 m) vue de la porte. Deux petites pyramides aux
# bouts de la table, là où les liasses du braquage (BANQUE_LIASSES, au milieu) ne vont pas : trois rangs de lingots de 4,25 cm
for cote, y0 in (("G", -0.96), ("D", 0.68)):
    for rang, lingots in enumerate((3, 2, 1)):
        poser(f"OR_TABLE_{cote}{rang + 1}", P + "SM_Gold_Bar", -12.92, y0 + 0.07 * rang, 1.20 + 0.0425 * rang, 90, 0.34,
              nx=2, ny=lingots, px=0.36, py=0.14, bloque=0)

with open(CHEMIN, newline="", encoding="utf-8") as f:
    lecteur = csv.DictReader(f)
    tete = lecteur.fieldnames
    garde = [l for l in lecteur if not l["Name"].startswith("BANQUE_D27_")]
for l in garde:
    if l["Name"] == "BANQUE_CHARIOT_LIASSES" or "BankHeistBundlePack/Meshes/SM_Money" in l["maillages"]:
        l["maillages"] = l["maillages"].replace("/Game/BankHeistBundlePack/Meshes/SM_Money", P + "SM_Money")
    # 27/12 : posés devant le passage privé du hall (y de 6,2 à 7,7 m), ils le bouchaient : contre les murs pleins, de part et d'autre
    if l["Name"] == "BANQUE_ECRANS":
        l["dy_m"], l["pas_y_m"] = "-5.04", "10.08"
    if l["Name"] == "BANQUE_VASES":
        l["dy_m"], l["pas_y_m"] = "-8.80", "17.6"
with open(CHEMIN, "w", newline="", encoding="utf-8") as f:
    w = csv.DictWriter(f, fieldnames=tete, lineterminator="\n")
    w.writeheader()
    w.writerows(garde + lignes)
print(len(garde), "+", len(lignes), "lignes ; pièces ajoutées :", sum(l["nx"] * l["ny"] * l["nz"] for l in lignes))
