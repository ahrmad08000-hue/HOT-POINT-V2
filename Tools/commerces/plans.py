"""Les plans d'intérieur des commerces (S13, fiche TASKS/T06c-commerces.md, « Intérieurs remplis ») : écrit Data/Commerces_Mobilier.csv.

Chaque ligne est un objet ou une place d'un TYPE de commerce, dans le repère du lieu (origine au centre du sol, x vers la façade,
y vers la droite en regardant la rue depuis l'intérieur) : position = (fx * L/2 + dx, fy * W/2 + dy, z). La même ligne sert donc aux
lieux de toutes les tailles (une supérette de 12 x 8 m, une grande surface de 64 x 44 m). Les maillages viennent des packs du créateur
(StorePropsCollection, Vendors_And_Customers, QAPoliceStation, CityStreets, InfimaGames), choisis d'après leurs noms seulement
(règle du créateur du 11/11 : on n'ouvre pas ses packs pour les regarder) ; le jeu les cale par leur boîte (HotPointDecor.cpp) et pose
les articles des rayons par un rayon tracé vers le bas sur la vraie tablette (jamais d'objet qui flotte).

Le bar-tabac (TABAC) garde le repère de son intérieur témoin (Data/Interieurs/Reperes_Interieurs.csv, session intérieurs, 08/11) :
ses lignes sont en mètres absolus (fx = fy = 0), pour que le zinc, la caisse et les présentoirs tombent sur ses repères.

  python -I -B Tools/commerces/plans.py [dossier_Data]      (par défaut : Data du projet)
"""
import csv
import math
import io
import os
import sys

def _racine():
    """Le dossier du projet (celui de HotPoint.uproject), en remontant depuis ce fichier."""
    d = os.path.dirname(os.path.abspath(__file__))
    while d and not os.path.isfile(os.path.join(d, "HotPoint.uproject")):
        parent = os.path.dirname(d)
        if parent == d:
            break
        d = parent
    return d


RACINE = _racine()
SP = "/Game/StorePropsCollection/StaticMeshes/"
G = SP + "GroceryPack/StaticMeshes/"
VC = "/Game/Vendors_And_Customers/Props/"
QA = "/Game/QAPoliceStation/Meshes/Props/"

COLONNES = ["Name", "type", "role", "maillages", "fx", "fy", "dx_m", "dy_m", "z_m", "lacet_deg", "taille_m", "nx", "ny", "nz",
            "pas_x_m", "pas_y_m", "pas_z_m", "collision", "aliment", "quand", "notes"]

# HABIT_<TYPE> : le maillage qui habille l'objectif de ce type de la fouille (caisse, coffre…) ; sa place est celle de l'objectif
# les familles d'objets (un maillage tiré par lieu dans chaque liste : deux supérettes ne se ressemblent pas)
GONDOLES = "|".join(SP + "StoreShelvings2/SM_Shelving%d" % i for i in (1, 2, 3, 4))
ETAGERES_MUR = "|".join(SP + "StoreShelvings2/SM_Shelving%d" % i for i in (5, 6, 7, 8)) + "|" + SP + "StoreShelvings1/SM_WoodenShelvings1"
FRIGOS = SP + "StoreFreezers1/SM_StoreFreezer1|" + SP + "StoreFreezers1/SM_StoreFreezer2|" + SP + "Refrigerators/SM_Refrigerator1|" + SP + "Refrigerators/SM_Refrigerator2"
EPICERIE = "|".join(G + n for n in ("SM_Can1", "SM_Can2", "SM_Can3", "SM_Can4", "SM_Pasta", "SM_Rice", "SM_Flour", "SM_Sugar", "SM_Salt",
                                     "SM_CornFlakes", "SM_Cracker", "SM_Noodle", "SM_Oil", "SM_Ketchup", "SM_Jam1", "SM_Jam2",
                                     "SM_PeanutButter", "SM_Coffee", "SM_Tea1", "SM_Tea2", "SM_SmallJar", "SM_Spice", "SM_Chips"))
BOISSONS = "|".join(G + n for n in ("SM_Soda", "SM_EnergyDrink", "SM_Juice", "SM_Water", "SM_Milk1", "SM_Milk2"))
FRAIS = "|".join(G + n for n in ("SM_Cheese1", "SM_Cheese2", "SM_Cheese3", "SM_Cheese4", "SM_Yogurt", "SM_Butter", "SM_Curd",
                                  "SM_Pudding", "SM_Pudding2", "SM_Eggs", "SM_Meat1", "SM_Meat2", "SM_Meat3"))
FRUITS = "|".join(G + n for n in ("SM_Apple1", "SM_Apple2", "SM_Apple3", "SM_Orange", "SM_Lemon", "SM_Lime", "SM_Pear", "SM_Banana1",
                                   "SM_Banana2", "SM_Tomato1", "SM_Tomato2", "SM_Onion", "SM_Avocado", "SM_Carrot1", "SM_Cucumber1",
                                   "SM_Pepper1", "SM_Pepper2", "SM_Corn1", "SM_PotatoPackage"))
CONFISERIE = "|".join(G + n for n in ("SM_ChocolateBar", "SM_CanadyBar", "SM_BubbleGum", "SM_Chips", "SM_Cracker"))
PAINS = "|".join(G + n for n in ("SM_Baguette", "SM_BaguettePackage", "SM_Bread1", "SM_Bread2"))
PLANTES = "|".join(SP + "Plants/SM_Pot%d" % i for i in (1, 2, 3, 5, 7, 9, 12))
CARTONS = "|".join(QA + n for n in ("SM_BoxA", "SM_BoxB", "SM_BoxBig", "SM_BoxBigA", "SM_BoxBigB", "SM_BoxC"))

lignes = []


def L(typ, nom, role, maillages="", fx=0, fy=0, dx=0, dy=0, z=0, lacet=0, taille=0, nx=1, ny=1, nz=1, px=0, py=0, pz=0,
      collision=1, aliment="", quand="", notes=""):
    taille = 0  # échelle d'origine : les packs sont à l'échelle réelle (Tailles_Objets.csv : gondole 1 x 1 x 2 m, zinc 1,07 m)
    lignes.append({"Name": "%s_%s" % (typ, nom), "type": typ, "role": role, "maillages": maillages, "fx": fx, "fy": fy, "dx_m": dx,
                   "dy_m": dy, "z_m": z, "lacet_deg": lacet, "taille_m": taille, "nx": nx, "ny": ny, "nz": nz, "pas_x_m": px,
                   "pas_y_m": py, "pas_z_m": pz, "collision": collision, "aliment": aliment, "quand": quand, "notes": notes})


def rayon(typ, nom, fx, fy, dx, dy, lacet, n, pas, produits, hauteurs=(0.35, 0.8, 1.25, 1.65), taille=0.2, nombre=8, profondeur=0.0):
    """Une gondole (n éléments le long de x) et ses articles sur chaque tablette (posés par rayon tracé). Une gondole du pack fait
    1 m de long (SM_Shelving1, Tailles_Objets.csv) : la longueur voulue (n x pas) est faite d'éléments de 1 m."""
    n, pas = max(1, int(round(n * pas))), 1.0
    L(typ, nom, "DECOR", GONDOLES, fx=fx, fy=fy, dx=dx, dy=dy, lacet=lacet, taille=1.9, nx=n, px=pas, notes="gondole de rayon")
    for i, h in enumerate(hauteurs):
        for cote in ((-0.22, "A"), (0.22, "B")) if profondeur == 0.0 else ((profondeur, "A"),):
            L(typ, "%s_ART_%d%s" % (nom, i, cote[1]), "PRODUITS", produits, fx=fx, fy=fy, dx=dx - pas * 0.45 + 0.1, dy=dy + cote[0],
              z=h + 0.25, lacet=lacet + (0 if cote[0] < 0 else 180), taille=taille, nx=max(1, int(n * pas / 0.16)), px=0.16, pz=0.45,
              collision=0, notes="articles sur la tablette (posés par rayon tracé)")


# ---------------------------------------------------------------------------------------------------------------------------
# SUPERETTE (12 x 8 m en ville ; 6 lieux) : caisse à droite de l'entrée, 2 gondoles, frigos au fond, primeurs, réserve et bureau
# ---------------------------------------------------------------------------------------------------------------------------
T = "SUPERETTE"
L(T, "COMPTOIR_PLACE", "COMPTOIR", fx=1, fy=1, dx=-3.4, dy=-1.3, lacet=0, notes="le caissier, face à l'entrée, derrière sa caisse (P1)")
L(T, "CAISSE_HABIT", "HABIT_CAISSE", VC + "Cashier_Counter/StaticMesh_CashierCounter", lacet=180, taille=1.6,
  notes="habille l'objectif CAISSE de la fouille (comptoir de caisse du pack des commerçants : les gestes de caisse sont faits pour lui)")
L(T, "CAISSE", "CAISSE", fx=1, fy=1, dx=-2.6, dy=-1.3, lacet=180, collision=0, notes="objectif de la fouille, côté salle")
L(T, "TIROIR_CAISSE", "DECOR", SP + "MarketAssets/SM_CashRegister", fx=1, fy=1, dx=-2.6, dy=-1.0, z=0.98, lacet=180, taille=0.45, collision=0)
L(T, "ECRAN_CAISSE", "DECOR", SP + "MarketAssets/SM_PC", fx=1, fy=1, dx=-2.6, dy=-1.65, z=0.98, lacet=0, taille=0.4, collision=0)
L(T, "PRESENTOIR", "PRESENTOIR", fx=1, fy=1, dx=-2.35, dy=-0.55, z=1.15, lacet=180, aliment="BARRE", notes="barres au bord de la caisse")
L(T, "PRESENTOIR_FRIGO", "DECOR", SP + "Refrigerators/SM_Refrigerator3", fx=1, fy=1, dx=-1.1, dy=-0.45, lacet=-90, taille=1.9, notes="frigo à boissons près de la caisse")
L(T, "PRESENTOIR_2", "PRESENTOIR", fx=1, fy=1, dx=-1.75, dy=-0.45, z=1.2, lacet=-90, aliment="CANETTE")
L(T, "PRESENTOIR_3", "PRESENTOIR", fx=1, fy=0, dx=-1.2, dy=1.0, z=1.0, lacet=90, aliment="SANDWICH")
L(T, "TABLE_SANDWICH", "DECOR", SP + "StoreFurniture/SM_MetalTable", fx=1, fy=0, dx=-1.2, dy=1.0, lacet=0, taille=1.2)
L(T, "PRESENTOIR_4", "PRESENTOIR", fx=1, fy=0, dx=-1.2, dy=1.6, z=1.0, lacet=90, aliment="CROISSANT")
rayon(T, "GONDOLE_A", 0, 0, -1.2, -1.6, 0, 3, 2.0, EPICERIE)
rayon(T, "GONDOLE_B", 0, 0, -1.2, 0.6, 0, 3, 2.0, EPICERIE + "|" + CONFISERIE)
L(T, "FRIGOS_FOND", "DECOR", FRIGOS, fx=-1, fy=0, dx=0.55, dy=-2.4, lacet=-90, taille=2.0, ny=4, py=1.25, notes="frigos du mur du fond")
for i, h in enumerate((0.5, 1.0, 1.5)):
    L(T, "FRIGOS_ART_%d" % i, "PRODUITS", BOISSONS + "|" + FRAIS, fx=-1, fy=0, dx=0.65, dy=-2.9, z=h + 0.25, lacet=-90, taille=0.18,
      ny=20, py=0.24, pz=0.45, collision=0)
L(T, "ETAGERES_MUR", "DECOR", ETAGERES_MUR, fx=0, fy=-1, dx=-3.0, dy=0.55, lacet=0, nx=6, px=1.0, notes="étagères du mur gauche")
for i, h in enumerate((0.4, 0.85, 1.3, 1.7)):
    L(T, "MUR_ART_%d" % i, "PRODUITS", EPICERIE, fx=0, fy=-1, dx=-3.4, dy=0.5, z=h + 0.25, nx=36, px=0.16, pz=0.45, collision=0)
L(T, "PRIMEURS", "DECOR", SP + "StoreFurniture/SM_CounterFreezer", fx=0, fy=1, dx=-2.8, dy=-0.8, lacet=180, taille=2.0, notes="bac réfrigéré (frais)")
L(T, "PRIMEURS_ART", "PRODUITS", FRAIS + "|" + FRUITS, fx=0, fy=1, dx=-3.6, dy=-0.8, z=1.1, taille=0.16, nx=7, ny=2, px=0.24, py=0.24, pz=0.9, collision=0)
L(T, "BUREAU_TABLE", "DECOR", SP + "OfficeFurniture/SM_OfficeTable", fx=-1, fy=1, dx=1.2, dy=-0.9, lacet=180, taille=1.4)
L(T, "BUREAU_CHAISE", "DECOR", SP + "OfficeFurniture/SM_OfficeChair", fx=-1, fy=1, dx=1.2, dy=-1.7, lacet=0, taille=0.0, collision=0)
L(T, "ENREGISTREUR", "ENREGISTREUR", SP + "MarketAssets/SM_PC", fx=-1, fy=1, dx=1.2, dy=-0.9, z=0.95, lacet=180, notes="l'enregistreur sur le bureau (O12)")
L(T, "COFFRE_HABIT", "HABIT_COFFRE", QA + "SM_Cabinet", lacet=180, taille=1.1, notes="armoire forte du bureau (coffre-fort dédié : demande d'asset)")
L(T, "COFFRE", "COFFRE", fx=-1, fy=1, dx=0.6, dy=-2.2, lacet=0, collision=0, notes="objectif de la fouille")
L(T, "RESERVE_HABIT", "HABIT_RESERVE", SP + "WarehouseAssets/SM_WarehouseShelfSingle", lacet=0, taille=1.8)
L(T, "RESERVE", "RESERVE", fx=-1, fy=-1, dx=0.6, dy=0.9, lacet=0, collision=0, notes="objectif de la fouille : la réserve")
L(T, "RESERVE_CARTONS", "DECOR", CARTONS, fx=-1, fy=-1, dx=1.5, dy=0.5, lacet=12, taille=0.6, nx=2, px=0.7, collision=1)
L(T, "PORTE_SERVICE", "PORTE_SERVICE", fx=-1, fy=-1, dx=0.4, dy=2.0, lacet=180, notes="fuite du caissier : la porte percée par devantures.py (fond = -4)")
L(T, "ARME_GERANT", "ARME_GERANT", fx=1, fy=1, dx=-3.4, dy=-0.4, z=0.98, lacet=0, notes="étui sous la caisse, visible depuis l'entrée (O11)")
L(T, "BOUTON_ALARME", "BOUTON_ALARME", fx=1, fy=1, dx=-2.9, dy=-1.8, z=0.8, lacet=180)
L(T, "CAMERA", "CAMERA", SP + "MarketAssets/SM_CCTV_Camera", fx=1, fy=-1, dx=-0.4, dy=0.4, z=2.75, lacet=120, notes="voit la caisse et le magasin (O8)")
L(T, "PANNEAU", "PANNEAU", fx=1, fy=-1, dx=0.1, dy=1.2, z=1.7, lacet=0)
L(T, "PLANTE", "DECOR", PLANTES, fx=1, fy=-1, dx=-0.5, dy=0.4, lacet=0, taille=0.9, collision=0)
L(T, "HORLOGE", "DECOR", SP + "MarketAssets/SM_Clock", fx=-1, fy=0, dx=0.15, dy=2.6, z=2.4, lacet=-90, taille=0.35, collision=0)
L(T, "POUBELLE", "DECOR", SP + "OfficeMediumProps/SM_TrashBin", fx=1, fy=1, dx=-0.6, dy=-0.4, taille=0.6, collision=0)

# ---------------------------------------------------------------------------------------------------------------------------
# TABAC (repère de l'intérieur témoin : façade x = +4,5 ; zinc le long de y en x = -1,2 ; bureau au fond)
# ---------------------------------------------------------------------------------------------------------------------------
T = "TABAC"
L(T, "ZINC", "DECOR", VC + "Bar_Table/StaticMesh_Bar_Table", dx=-1.25, dy=-2.2, lacet=90, ny=5, py=1.07,
  notes="le zinc (comptoir de bar du pack : les gestes du barman sont faits pour lui)")
L(T, "TABOURETS", "DECOR", VC + "Furniture/StaticMesh_BarStool", dx=-0.55, dy=-2.1, lacet=180, nx=1, ny=3, py=0.85, collision=1)
L(T, "PERCOLATEUR", "DECOR", SP + "OfficeMediumProps/SM_CoffeeMachine", dx=-4.05, dy=-1.69, z=0.94, taille=0.47, collision=0)
L(T, "MEUBLE_FOND", "DECOR", SP + "StoreShelvings1/SM_Cupboard_1", dx=-4.1, dy=-1.2, lacet=-90, taille=2.0)
L(T, "STOCK_HABIT", "HABIT_STOCK", SP + "StoreShelvings1/SM_WoodenShelvings2", lacet=-90, taille=1.8, notes="présentoir mural des cartouches (sans marque)")
L(T, "STOCK_ART", "PRODUITS", SP + "OfficePapers/SM_CigarettePackage1|" + SP + "OfficePapers/SM_CigarettePackage2", dx=-4.1, dy=1.55,
  z=1.35, lacet=-90, taille=0.09, ny=9, py=0.14, nz=3, pz=0.42, collision=0, notes="paquets (marques effacées : règle §13)")
L(T, "CAISSE_HABIT", "HABIT_CAISSE", SP + "MarketAssets/SM_CashRegister", lacet=180, taille=0.5)
L(T, "TABLES", "DECOR", VC + "Furniture/StaticMesh_KitchenTable_Small", dx=1.6, dy=-4.2, nx=2, ny=3, px=1.7, py=3.0, taille=0.8)
L(T, "CHAISES", "DECOR", VC + "Furniture/StaticMesh_Chair", dx=1.6, dy=-3.5, lacet=180, nx=2, ny=3, px=1.7, py=3.0, collision=0)
L(T, "TASSES", "PRODUITS", SP + "OfficeSmallProps/SM_Cup1|" + SP + "OfficeSmallProps/SM_Cup2", dx=1.5, dy=-4.25, z=1.0,
  taille=0.09, nx=2, ny=3, px=1.7, py=3.0, pz=0.4, collision=0)
L(T, "BUREAU_TABLE", "DECOR", SP + "OfficeFurniture/SM_OfficeTable", dx=-2.35, dy=-4.65, lacet=90, taille=1.3)
L(T, "PLANTE", "DECOR", PLANTES, dx=3.9, dy=5.3, taille=1.0, collision=0)
L(T, "HORLOGE", "DECOR", SP + "MarketAssets/SM_Clock2", dx=-4.4, dy=0.0, z=2.5, lacet=-90, taille=0.35, collision=0)

# ---------------------------------------------------------------------------------------------------------------------------
# BAR (café, 12 x 9) : zinc en long au fond à droite, tables en salle, percolateur, terrasse dehors (TM3)
# ---------------------------------------------------------------------------------------------------------------------------
T = "BAR"
L(T, "COMPTOIR_PLACE", "COMPTOIR", fx=0, fy=1, dx=-1.0, dy=-0.7, lacet=-90,
  notes="le cafetier derrière le zinc, face à la salle (-Y ; corrigé le 11/11 : il regardait le long du zinc)")
L(T, "ZINC", "DECOR", VC + "Bar_Table/StaticMesh_Bar_Table", fx=0, fy=1, dx=-2.9, dy=-1.6, lacet=0, nx=5, px=1.07)
L(T, "CAISSE_HABIT", "HABIT_CAISSE", SP + "MarketAssets/SM_CashRegister", lacet=0, taille=0.5)
L(T, "CAISSE", "CAISSE", fx=0, fy=1, dx=0.2, dy=-1.6, z=1.1, lacet=0, collision=0)
L(T, "PRESENTOIR", "PRESENTOIR", fx=0, fy=1, dx=-0.6, dy=-1.75, z=1.35, aliment="CAFE")
L(T, "PRESENTOIR_2", "PRESENTOIR", fx=0, fy=1, dx=-1.6, dy=-1.75, z=1.35, aliment="CROISSANT")
L(T, "PRESENTOIR_3", "PRESENTOIR", fx=0, fy=1, dx=-2.4, dy=-1.75, z=1.35, aliment="SANDWICH")
L(T, "PRESENTOIR_4", "PRESENTOIR", fx=0, fy=1, dx=1.0, dy=-1.75, z=1.35, aliment="ASSIETTE")
L(T, "TABOURETS", "DECOR", VC + "Furniture/StaticMesh_BarStool", fx=0, fy=1, dx=-2.9, dy=-2.4, nx=2, px=0.9, collision=1)
L(T, "TABOURETS_2", "DECOR", VC + "Furniture/StaticMesh_BarStool", fx=0, fy=1, dx=0.6, dy=-2.4, nx=2, px=0.9, collision=1,
  notes="la place du comptoir laissée libre devant le cafetier : les clients y commandent")
L(T, "PERCOLATEUR", "DECOR", SP + "OfficeMediumProps/SM_CoffeeMachine", fx=0, fy=1, dx=-1.6, dy=-0.15, z=0.95, lacet=180, taille=0.47, collision=0)
L(T, "MEUBLE_FOND", "DECOR", SP + "StoreShelvings1/SM_Cupboard_1", fx=0, fy=1, dx=-3.4, dy=-0.3, lacet=180, taille=2.0)
L(T, "TABLES", "DECOR", VC + "Furniture/StaticMesh_KitchenTable_Small", fx=0, fy=-1, dx=-2.8, dy=1.4, nx=3, ny=2, px=2.0, py=2.0, taille=0.8)
L(T, "CHAISES", "DECOR", VC + "Furniture/StaticMesh_Chair", fx=0, fy=-1, dx=-2.8, dy=0.75, nx=3, ny=2, px=2.0, py=2.0, collision=0)
L(T, "TASSES", "PRODUITS", SP + "OfficeSmallProps/SM_Cup1|" + SP + "OfficeSmallProps/SM_Cup2|" + SP + "OfficeSmallProps/SM_Plate1",
  fx=0, fy=-1, dx=-2.85, dy=1.4, z=1.0, taille=0.1, nx=3, ny=2, px=2.0, py=2.0, pz=0.4, collision=0)
L(T, "BUREAU_TABLE", "DECOR", SP + "OfficeFurniture/SM_OfficeTable", fx=-1, fy=-1, dx=1.0, dy=1.0, lacet=0, taille=1.3)
L(T, "ENREGISTREUR", "ENREGISTREUR", SP + "MarketAssets/SM_PC", fx=-1, fy=-1, dx=1.0, dy=1.0, z=0.95, lacet=0)
L(T, "COFFRE_HABIT", "HABIT_COFFRE_BUREAU", QA + "SM_Cabinet", lacet=0, taille=1.1)
L(T, "COFFRE_BUREAU", "COFFRE_BUREAU", fx=-1, fy=-1, dx=0.5, dy=2.3, lacet=0, collision=0)
L(T, "PORTE_SERVICE", "PORTE_SERVICE", fx=-1, fy=1, dx=0.4, dy=-0.5, lacet=180)
L(T, "BOUTON_ALARME", "BOUTON_ALARME", fx=0, fy=1, dx=-0.2, dy=-1.2, z=0.85, lacet=180)
L(T, "ARME_GERANT", "ARME_GERANT", fx=0, fy=1, dx=-3.0, dy=-0.4, z=1.0, notes="étui (le cafetier n'est armé que pendant la méfiance)")
L(T, "PANNEAU", "PANNEAU", fx=1, fy=-1, dx=0.1, dy=1.2, z=1.7)
L(T, "PLANTES", "DECOR", PLANTES, fx=1, fy=-1, dx=-0.5, dy=0.5, ny=2, py=7.0, taille=1.0, collision=0)
L(T, "HORLOGE", "DECOR", SP + "MarketAssets/SM_Clock2", fx=-1, fy=0, dx=0.15, z=2.5, lacet=-90, taille=0.35, collision=0)

# ---------------------------------------------------------------------------------------------------------------------------
# BOULANGERIE (10 x 9) : vitrine réfrigérée en travers, pains au mur, four et pétrin au fond
# ---------------------------------------------------------------------------------------------------------------------------
T = "BOULANGERIE"
L(T, "COMPTOIR_PLACE", "COMPTOIR", fx=0, fy=0, dx=-1.2, dy=1.2, lacet=0, notes="la boulangère derrière la vitrine, face à l'entrée")
L(T, "VITRINE", "DECOR", SP + "StoreFurniture/SM_CounterFreezer", fx=0, fy=0, dx=-0.2, dy=-0.6, lacet=0, taille=2.2, ny=2, py=2.2,
  notes="vitrine des viennoiseries et sandwichs")
L(T, "CAISSE_HABIT", "HABIT_CAISSE", VC + "Cashier_Counter/StaticMesh_CashierCounter", lacet=180, taille=1.4)
L(T, "CAISSE", "CAISSE", fx=0, fy=0, dx=-0.2, dy=2.4, lacet=180, collision=0)
L(T, "TIROIR_CAISSE", "DECOR", SP + "MarketAssets/SM_CashRegister", fx=0, fy=0, dx=-0.2, dy=2.4, z=0.98, lacet=180, taille=0.45, collision=0)
L(T, "PRESENTOIR", "PRESENTOIR", fx=0, fy=0, dx=0.15, dy=-1.6, z=1.3, aliment="CROISSANT")
L(T, "PRESENTOIR_2", "PRESENTOIR", fx=0, fy=0, dx=0.15, dy=-0.6, z=1.3, aliment="SANDWICH")
L(T, "PRESENTOIR_3", "PRESENTOIR", fx=0, fy=0, dx=0.15, dy=0.6, z=1.3, aliment="PIZZA")
L(T, "PRESENTOIR_4", "PRESENTOIR", fx=0, fy=0, dx=0.15, dy=1.6, z=1.3, aliment="CAFE")
L(T, "VITRINE_ART", "PRODUITS", PAINS + "|" + VC + "Food/StaticMesh_PizzaSlice", fx=0, fy=0, dx=-0.35, dy=-1.7, z=1.3, taille=0.25,
  ny=16, py=0.27, pz=0.6, collision=0)
L(T, "PAINS_MUR", "DECOR", SP + "StoreShelvings1/SM_WoodenShelvings1|" + SP + "StoreShelvings1/SM_WoodenShelvings2", fx=-1, fy=0, dx=2.3,
  dy=-1.0, lacet=-90, taille=2.0, ny=2, py=2.1)
for i, h in enumerate((0.6, 1.05, 1.5)):
    L(T, "PAINS_ART_%d" % i, "PRODUITS", PAINS, fx=-1, fy=0, dx=2.45, dy=-2.0, z=h + 0.25, lacet=-90, taille=0.45, ny=14, py=0.28,
      pz=0.45, collision=0)
L(T, "FOUR", "DECOR", SP + "KitchenFurniture/SM_Shelf|" + SP + "OfficeMediumProps/SM_Microwave", fx=-1, fy=0, dx=0.5, dy=-2.5,
  lacet=-90, taille=1.8, notes="fournil (four de boulangerie : demande d'asset)")
L(T, "PETRIN", "DECOR", SP + "StoreFurniture/SM_MetalTable", fx=-1, fy=0, dx=0.9, dy=2.2, taille=1.6)
L(T, "FARINE", "PRODUITS", G + "SM_Flour", fx=-1, fy=0, dx=0.6, dy=1.6, z=1.1, taille=0.3, ny=4, py=0.35, pz=0.5, collision=0)
L(T, "ENREGISTREUR", "ENREGISTREUR", SP + "MarketAssets/SM_PC", fx=-1, fy=1, dx=0.6, dy=-0.6, z=1.0, lacet=180)
L(T, "ENR_TABLE", "DECOR", SP + "OfficeFurniture/SM_OfficeTable", fx=-1, fy=1, dx=0.8, dy=-0.7, lacet=180, taille=1.2)
L(T, "COFFRE_HABIT", "HABIT_COFFRE_BUREAU", QA + "SM_Cabinet", lacet=0, taille=1.1)
L(T, "COFFRE_BUREAU", "COFFRE_BUREAU", fx=-1, fy=1, dx=0.5, dy=-2.0, lacet=0, collision=0)
L(T, "PORTE_SERVICE", "PORTE_SERVICE", fx=-1, fy=-1, dx=0.4, dy=0.5, lacet=180)
L(T, "BOUTON_ALARME", "BOUTON_ALARME", fx=0, fy=0, dx=-0.5, dy=2.0, z=0.8, lacet=180)
L(T, "ARME_GERANT", "ARME_GERANT", fx=0, fy=0, dx=-0.9, dy=2.7, z=1.0)
L(T, "PANNEAU", "PANNEAU", fx=1, fy=-1, dx=0.1, dy=1.2, z=1.7)
L(T, "PLANTE", "DECOR", PLANTES, fx=1, fy=1, dx=-0.5, dy=-0.5, taille=1.0, collision=0)

# ---------------------------------------------------------------------------------------------------------------------------
# SNACK (10 x 9) : comptoir et plancha au fond, frigo à boissons, tables (repas sur place : A2)
# ---------------------------------------------------------------------------------------------------------------------------
T = "SNACK"
L(T, "COMPTOIR_PLACE", "COMPTOIR", fx=-1, fy=0, dx=2.6, dy=0.0, lacet=0, notes="le vendeur derrière le comptoir, face à la salle")
L(T, "COMPTOIR", "DECOR", VC + "Cashier_Counter/StaticMesh_CashierCounter", fx=-1, fy=0, dx=3.4, dy=-1.2, lacet=-90, taille=1.8, ny=2, py=2.4)
L(T, "CAISSE_HABIT", "HABIT_CAISSE", SP + "MarketAssets/SM_CashRegister", lacet=-90, taille=0.45)
L(T, "CAISSE", "CAISSE", fx=-1, fy=0, dx=3.4, dy=0.9, z=1.0, lacet=180, collision=0)
L(T, "PRESENTOIR", "PRESENTOIR", fx=-1, fy=0, dx=3.5, dy=-1.6, z=1.2, aliment="SANDWICH")
L(T, "PRESENTOIR_2", "PRESENTOIR", fx=-1, fy=0, dx=3.5, dy=-0.7, z=1.2, aliment="PIZZA")
L(T, "PRESENTOIR_3", "PRESENTOIR", fx=-1, fy=0, dx=3.5, dy=0.0, z=1.2, aliment="ASSIETTE")
L(T, "PRESENTOIR_4", "PRESENTOIR", fx=1, fy=1, dx=-0.9, dy=-0.5, z=1.2, aliment="CANETTE")
L(T, "FRIGO", "DECOR", SP + "Refrigerators/SM_Refrigerator1|" + SP + "Refrigerators/SM_Refrigerator2", fx=1, fy=1, dx=-0.9, dy=-0.4,
  lacet=180, taille=1.9)
L(T, "PLANCHA", "DECOR", SP + "StoreFurniture/SM_MetalTable", fx=-1, fy=0, dx=0.6, dy=-1.0, lacet=-90, taille=1.8,
  notes="plancha et friteuse (demande d'asset : cuisine professionnelle)")
L(T, "PLANCHA_ART", "PRODUITS", VC + "Dishes/StaticMesh_FryingPan|" + VC + "Dishes/StaticMesh_BigPot_Full|" + G + "SM_Patty1|" + G + "SM_Patty2",
  fx=-1, fy=0, dx=0.6, dy=-1.6, z=1.2, taille=0.35, ny=4, py=0.45, pz=0.6, collision=0)
L(T, "TABLES", "DECOR", VC + "Furniture/StaticMesh_KitchenTable_Medium", fx=0, fy=0, dx=0.6, dy=-2.2, ny=3, py=2.2, taille=1.1)
L(T, "CHAISES", "DECOR", VC + "Furniture/StaticMesh_Chair", fx=0, fy=0, dx=1.3, dy=-2.2, lacet=180, ny=3, py=2.2, collision=0)
L(T, "CHAISES_B", "DECOR", VC + "Furniture/StaticMesh_Chair", fx=0, fy=0, dx=-0.1, dy=-2.2, lacet=0, ny=3, py=2.2, collision=0)
L(T, "ASSIETTES", "PRODUITS", VC + "Dishes/StaticMesh_Plate|" + VC + "Food/StaticMesh_Burger", fx=0, fy=0, dx=0.6, dy=-2.2, z=1.0, taille=0.25,
  ny=3, py=2.2, pz=0.4, collision=0)
L(T, "ENREGISTREUR", "ENREGISTREUR", SP + "MarketAssets/SM_PC", fx=-1, fy=1, dx=0.5, dy=-0.8, z=1.0, lacet=180)
L(T, "ENR_TABLE", "DECOR", SP + "KitchenFurniture/SM_Table1", fx=-1, fy=1, dx=0.6, dy=-0.8, lacet=180, taille=1.1)
L(T, "COFFRE_HABIT", "HABIT_COFFRE_BUREAU", QA + "SM_Cabinet", lacet=0, taille=1.1)
L(T, "COFFRE_BUREAU", "COFFRE_BUREAU", fx=-1, fy=1, dx=0.5, dy=-2.0, lacet=0, collision=0)
L(T, "PORTE_SERVICE", "PORTE_SERVICE", fx=-1, fy=-1, dx=0.4, dy=0.5, lacet=180)
L(T, "BOUTON_ALARME", "BOUTON_ALARME", fx=-1, fy=0, dx=3.0, dy=1.4, z=0.8, lacet=180)
L(T, "ARME_GERANT", "ARME_GERANT", fx=-1, fy=0, dx=2.3, dy=1.6, z=1.0)
L(T, "CAMERA", "CAMERA", SP + "MarketAssets/SM_CCTV_Camera", fx=1, fy=1, dx=-0.3, dy=-0.3, z=2.75, lacet=-150)
L(T, "PANNEAU", "PANNEAU", fx=1, fy=-1, dx=0.1, dy=1.2, z=1.7)

# ---------------------------------------------------------------------------------------------------------------------------
# PHARMACIE (13 x 10) : comptoir en long, rayons de soins, réserve fermée au fond
# ---------------------------------------------------------------------------------------------------------------------------
T = "PHARMACIE"
L(T, "COMPTOIR_PLACE", "COMPTOIR", fx=-1, fy=0, dx=3.0, dy=0.0, lacet=0, notes="le pharmacien en blouse, face à l'entrée")
L(T, "COMPTOIR", "DECOR", VC + "Cashier_Counter/StaticMesh_CashierCounter", fx=-1, fy=0, dx=3.8, dy=-1.4, lacet=-90, taille=1.8, ny=2, py=2.8)
L(T, "CAISSE_HABIT", "HABIT_CAISSE", SP + "MarketAssets/SM_CashRegister", lacet=180, taille=0.45)
L(T, "CAISSE", "CAISSE", fx=-1, fy=0, dx=3.8, dy=0.4, z=1.0, lacet=180, collision=0)
L(T, "RAYON_HABIT", "HABIT_RAYON", SP + "StoreShelvings2/SM_Shelving5", lacet=0, taille=1.9, notes="le rayon des soins (fouille : RAYON)")
L(T, "RAYON", "RAYON", fx=0, fy=-1, dx=0.0, dy=0.5, lacet=0, collision=0)
L(T, "RAYONS", "DECOR", GONDOLES, fx=0, fy=0, dx=-0.5, dy=-1.2, lacet=0, nx=4, px=1.0)
for i, h in enumerate((0.4, 0.85, 1.3)):
    L(T, "RAYONS_ART_%d" % i, "PRODUITS", "|".join(SP + "CleaningAssets/" + n for n in ("SM_Bleach1", "SM_Bleach2", "SM_Bleach3")) + "|" + QA + "SM_BottleWaterA|" + QA + "SM_BoxPortableA|" + QA + "SM_BoxPortableB",
      fx=0, fy=0, dx=-0.9, dy=-1.45, z=h + 0.25, nx=24, px=0.16, pz=0.45, collision=0, notes="boîtes de soins sans marque")
L(T, "PRESENTOIR", "PRESENTOIR", fx=-1, fy=0, dx=3.85, dy=-1.8, z=1.2, aliment="BARRE", notes="confiseries au comptoir")
L(T, "PRESENTOIR_2", "PRESENTOIR", fx=-1, fy=0, dx=3.85, dy=-0.9, z=1.2, aliment="CANETTE", notes="eau minérale")
L(T, "RESERVE_HABIT", "HABIT_RESERVE", SP + "WarehouseAssets/SM_WarehouseShelfDouble", lacet=0, taille=2.0)
L(T, "RESERVE", "RESERVE", fx=-1, fy=-1, dx=0.8, dy=1.0, lacet=0, collision=0, notes="la réserve fermée (porte à code au QG)")
L(T, "ENREGISTREUR", "ENREGISTREUR", SP + "MarketAssets/SM_PC", fx=-1, fy=1, dx=0.6, dy=-0.8, z=1.0, lacet=180)
L(T, "ENR_TABLE", "DECOR", SP + "OfficeFurniture/SM_OfficeTable", fx=-1, fy=1, dx=0.8, dy=-0.8, lacet=180, taille=1.3)
L(T, "PORTE_SERVICE", "PORTE_SERVICE", fx=-1, fy=1, dx=0.4, dy=-2.0, lacet=180)
L(T, "BOUTON_ALARME", "BOUTON_ALARME", fx=-1, fy=0, dx=3.4, dy=0.9, z=0.8, lacet=180)
L(T, "CAMERA", "CAMERA", SP + "MarketAssets/SM_CCTV_Camera", fx=1, fy=1, dx=-0.3, dy=-0.3, z=2.75, lacet=-140, notes="caméra tournante (QG)")
L(T, "PANNEAU", "PANNEAU", fx=1, fy=-1, dx=0.1, dy=1.2, z=1.7)
L(T, "PLANTES", "DECOR", PLANTES, fx=1, fy=1, dx=-0.6, dy=-0.6, taille=1.1, collision=0)

# ---------------------------------------------------------------------------------------------------------------------------
# ARMURERIE (10 x 6) : comptoir vitré, râtelier, dépôt (objectifs : CAISSE ; COFFRE ; RESERVE ; RATELIER)
# ---------------------------------------------------------------------------------------------------------------------------
T = "ARMURERIE"
L(T, "COMPTOIR_PLACE", "COMPTOIR", fx=1, fy=1, dx=-2.5, dy=-1.4, lacet=0)
L(T, "COMPTOIR", "DECOR", SP + "StoreShelvings2/SM_Counter_4|" + SP + "StoreShelvings2/SM_Counter_5", fx=1, fy=1, dx=-1.8, dy=-2.0,
  lacet=90, ny=2, py=1.0)
L(T, "CAISSE_HABIT", "HABIT_CAISSE", SP + "MarketAssets/SM_CashRegister", lacet=180, taille=0.45)
L(T, "CAISSE", "CAISSE", fx=1, fy=1, dx=-1.7, dy=-1.4, z=1.0, lacet=180, collision=0)
L(T, "RATELIER_HABIT", "HABIT_RATELIER", SP + "StoreShelvings1/SM_Cupboard_1", lacet=0, taille=2.0, notes="râtelier mural")
L(T, "COFFRE_HABIT", "HABIT_COFFRE", QA + "SM_Cabinet", lacet=0, taille=1.2)
L(T, "RESERVE_HABIT", "HABIT_RESERVE", SP + "WarehouseAssets/SM_WarehouseShelfSingle", lacet=0, taille=1.8)
L(T, "RATELIER", "RATELIER", fx=0, fy=-1, dx=-1.0, dy=0.45, lacet=90, collision=0, notes="objectif de la fouille : le râtelier mural")
L(T, "COFFRE", "COFFRE", fx=-1, fy=1, dx=0.6, dy=-1.8, lacet=0, collision=0, notes="objectif : le dépôt")
L(T, "RESERVE", "RESERVE", fx=-1, fy=0, dx=0.6, dy=0.4, lacet=0, collision=0, notes="objectif : le dépôt")
L(T, "CARTONS", "DECOR", CARTONS, fx=-1, fy=0, dx=0.8, dy=-1.6, lacet=15, taille=0.6, ny=3, py=0.7)
L(T, "ENREGISTREUR", "ENREGISTREUR", SP + "MarketAssets/SM_PC", fx=-1, fy=1, dx=0.6, dy=-0.7, z=1.0, lacet=180)
L(T, "ENR_TABLE", "DECOR", SP + "OfficeFurniture/SM_OfficeTable", fx=-1, fy=1, dx=0.8, dy=-0.7, lacet=180, taille=1.2)
L(T, "PORTE_SERVICE", "PORTE_SERVICE", fx=-1, fy=-1, dx=0.4, dy=0.6, lacet=180)
L(T, "BOUTON_ALARME", "BOUTON_ALARME", fx=1, fy=1, dx=-2.1, dy=-1.0, z=0.8, lacet=180)
L(T, "ARME_GERANT", "ARME_GERANT", fx=1, fy=1, dx=-2.6, dy=-0.5, z=1.0, notes="l'armurier : armé au départ (O11)")
L(T, "CAMERA", "CAMERA", SP + "MarketAssets/SM_CCTV_Camera", fx=1, fy=-1, dx=-0.3, dy=0.3, z=2.75, lacet=140)
L(T, "PANNEAU", "PANNEAU", fx=1, fy=-1, dx=0.1, dy=1.0, z=1.7)

# ---------------------------------------------------------------------------------------------------------------------------
# HYPERMARCHE (64 x 44) : ligne de caisses à l'entrée, 8 allées de gondoles, frigos au fond, accueil et coffre
# ---------------------------------------------------------------------------------------------------------------------------
T = "HYPERMARCHE"
L(T, "COMPTOIR_PLACE", "COMPTOIR", fx=1, fy=0, dx=-7.0, dy=-0.6, lacet=0, notes="caissière de la caisse 1 (la plus proche de l'accueil)")
L(T, "LIGNE_CAISSES", "DECOR", VC + "Cashier_Counter/StaticMesh_CashierCounter", fx=1, fy=0, dx=-7.0, dy=-8.0, lacet=180, taille=2.4, ny=6, py=3.2)
L(T, "CAISSE_HABIT", "HABIT_CAISSE", SP + "MarketAssets/SM_CashRegister", lacet=180, taille=0.45)
L(T, "CAISSE", "CAISSE", fx=1, fy=0, dx=-6.2, dy=-0.6, z=1.0, lacet=180, collision=0)
for i, y in enumerate((-3.8, 2.6, 5.8)):
    L(T, "CAISSE_%d" % (i + 2), "CAISSE", fx=1, fy=0, dx=-6.2, dy=y, z=1.0, lacet=180, collision=0,
      notes="caisses 2 à 4 (fiche T06a : une caisse par repère CAISSE, 4 prévues ; la caissière tient la 1re)")
L(T, "PRESENTOIR", "PRESENTOIR", fx=1, fy=0, dx=-6.0, dy=0.3, z=1.2, aliment="BARRE")
L(T, "PRESENTOIR_2", "PRESENTOIR", fx=1, fy=0, dx=-6.0, dy=3.5, z=1.2, aliment="CANETTE")
L(T, "PRESENTOIR_3", "PRESENTOIR", fx=1, fy=0, dx=-6.0, dy=6.7, z=1.2, aliment="SANDWICH")
L(T, "PRESENTOIR_4", "PRESENTOIR", fx=1, fy=0, dx=-6.0, dy=9.9, z=1.2, aliment="CROISSANT")
for a in range(8):
    rayon(T, "ALLEE_%d" % a, 0, 0, -16.0, -15.0 + a * 4.0, 0, 9, 2.0, EPICERIE if a % 3 else CONFISERIE + "|" + BOISSONS)
L(T, "FRIGOS_FOND", "DECOR", FRIGOS, fx=-1, fy=0, dx=0.6, dy=-18.0, lacet=-90, taille=2.0, ny=24, py=1.5)
for i, h in enumerate((0.5, 1.0, 1.5)):
    L(T, "FRIGOS_ART_%d" % i, "PRODUITS", BOISSONS + "|" + FRAIS, fx=-1, fy=0, dx=0.7, dy=-18.4, z=h + 0.25, lacet=-90, taille=0.18,
      ny=150, py=0.24, pz=0.45, collision=0)
L(T, "PRIMEURS", "DECOR", SP + "StoreFurniture/SM_CounterFreezer", fx=0, fy=0, dx=10.0, dy=-12.0, lacet=0, taille=2.4, nx=2, ny=3, px=3.0, py=3.0)
L(T, "PRIMEURS_ART", "PRODUITS", FRUITS, fx=0, fy=0, dx=9.2, dy=-12.4, z=1.1, taille=0.14, nx=14, ny=2, px=0.2, py=0.2, pz=0.9, collision=0)
L(T, "ACCUEIL", "DECOR", SP + "StoreShelvings2/SM_Counter_2|" + SP + "StoreShelvings2/SM_Counter_3", fx=1, fy=1, dx=-5.0, dy=-4.0, lacet=180, ny=3, py=1.0)
L(T, "COFFRE_HABIT", "HABIT_COFFRE_BUREAU", QA + "SM_Cabinet", lacet=180, taille=1.2)
L(T, "COFFRE_BUREAU", "COFFRE_BUREAU", fx=1, fy=1, dx=-4.0, dy=-1.2, lacet=180, collision=0, notes="le coffre de l'accueil (menace : A9)")
L(T, "ENREGISTREUR", "ENREGISTREUR", SP + "MarketAssets/SM_PC", fx=1, fy=1, dx=-5.0, dy=-3.0, z=1.0, lacet=180)
L(T, "RESERVE_CARTONS", "DECOR", CARTONS, fx=-1, fy=1, dx=2.0, dy=-3.0, lacet=10, taille=0.7, nx=3, ny=3, px=0.8, py=0.8)
L(T, "PORTE_SERVICE", "PORTE_SERVICE", fx=-1, fy=1, dx=0.4, dy=-1.0, lacet=180)
L(T, "BOUTON_ALARME", "BOUTON_ALARME", fx=1, fy=0, dx=-6.6, dy=-1.0, z=0.8, lacet=180)
L(T, "ARME_GERANT", "ARME_GERANT", fx=1, fy=1, dx=-5.6, dy=-3.6, z=1.0)
L(T, "CAMERA", "CAMERA", SP + "MarketAssets/SM_CCTV_Camera", fx=1, fy=1, dx=-1.0, dy=-1.0, z=4.5, lacet=-150)
L(T, "PANNEAU", "PANNEAU", fx=1, fy=-1, dx=0.1, dy=4.0, z=2.0)
L(T, "PLANTES", "DECOR", PLANTES, fx=1, fy=0, dx=-1.0, dy=-14.0, ny=4, py=9.0, taille=1.2, collision=0)


# la cloche d'alarme au-dessus de l'entrée (le son est calculé : HotPointSonnerie ; le pack n'a que le modèle)
CLOCHE = SP + "EengineeringCommunications1/SM_FireAlarm1|" + SP + "EengineeringCommunications1/SM_FireAlarm2"
for _t in ("SUPERETTE", "BAR", "BOULANGERIE", "SNACK", "PHARMACIE", "ARMURERIE", "HYPERMARCHE"):
    L(_t, "CLOCHE_ALARME", "DECOR", CLOCHE, fx=1, fy=1, dx=-0.15, dy=-0.6, z=2.55, lacet=180, collision=0, notes="cloche de l'alarme (O4)")
L("TABAC", "CLOCHE_ALARME", "DECOR", CLOCHE, dx=4.35, dy=-2.4, z=2.55, lacet=180, collision=0, notes="cloche de l'alarme (O4)")


# ===========================================================================================================================
# LA BANQUE (TB1 B19 ; Data/Banque_Mobilier.csv) : BANQUE_1, 45 x 42 m (x de -22,5 a +22,5 vers la facade, y de -21 a +21)
#   hall (x > 6) : files a cordons, sieges, plantes, ecrans ; mur des guichets a barreaux en x = 6 (SM_Lobby_Wall1, 300 x 22,5 x 301 cm ;
#   SM_LobbyWall2, 225 cm : Tailles_Objets.csv) ; zone privee (bureaux, directeur) de x = -11 a 6 ; salle des coffres derriere le mur de la
#   porte ronde (x < -11), fermee par des murs de coffres SM_Vault_Box (300 x 76 x 300 cm). Aucune lumiere du pack (regle C11 des interieurs).
#   Lingots, tableaux et logo du pack ecartes (TB1 B19 : reserves au yacht, a la villa ; logo a refaire).
# ===========================================================================================================================
MB = "/Game/ModularBank/Models/"
MBP = MB + "Props/"
BH = "/Game/BankHeistBundlePack/Meshes/"
banque = []


def B(nom, role, maillages="", dx=0, dy=0, z=0, lacet=0, nx=1, ny=1, nz=1, px=0, py=0, pz=0, collision=1, quand="", notes=""):
    banque.append({"Name": "BANQUE_" + nom, "type": "BANQUE", "role": role, "maillages": maillages, "fx": 0, "fy": 0, "dx_m": dx,
                   "dy_m": dy, "z_m": z, "lacet_deg": lacet, "taille_m": 0, "nx": nx, "ny": ny, "nz": nz, "pas_x_m": px,
                   "pas_y_m": py, "pas_z_m": pz, "collision": collision, "aliment": "", "quand": quand, "notes": notes})


# le hall
B("GUICHET_MUR", "DECOR", MB + "SM_Lobby_Wall1", dx=6.0, dy=-1.5, lacet=90, ny=2, py=3.0, notes="les guichets 1 et 2, a barreaux")
B("GUICHET_PAN_G", "DECOR", MB + "SM_LobbyWall2", dx=6.0, dy=-4.12, lacet=90)
B("GUICHET_PAN_D", "DECOR", MB + "SM_LobbyWall2", dx=6.0, dy=4.12, lacet=90)
B("MUR_HALL_G", "DECOR", MB + "SM_LobbyWall2", dx=6.0, dy=-6.37, lacet=90, ny=7, py=-2.25, notes="le mur entre le hall et la zone privee")
B("MUR_HALL_D1", "DECOR", MB + "SM_LobbyWall2", dx=6.0, dy=6.37, lacet=90, notes="a droite : la porte privee (passage en y = 8,6)")
B("MUR_HALL_D2", "DECOR", MB + "SM_LobbyWall2", dx=6.0, dy=10.87, lacet=90, ny=5, py=2.25)
B("RAMBARDES", "DECOR", MB + "SM_Lobby_Railing", dx=6.3, dy=-5.25, lacet=90, ny=2, py=10.5, collision=1)
B("FILE_CORDONS", "DECOR", MBP + "SM_Rope_Border|" + MBP + "SM_Rope_Border2", dx=9.5, dy=-2.2, lacet=0, nx=3, ny=2, px=1.6, py=4.4, collision=1, notes="files d'attente des guichets (B4)")
B("FILE_POTEAUX", "DECOR", MBP + "SM_Rope_Border_Post", dx=8.7, dy=-2.9, nx=4, ny=2, px=1.6, py=5.8, collision=0)
B("TAPIS", "DECOR", MBP + "SM_Carpet", dx=19.0, dy=0.0, lacet=90, collision=0)
B("SIEGES", "DECOR", MBP + "SM_Seats", dx=15.0, dy=-14.0, lacet=90, ny=2, py=28.0)
B("CANAPES", "DECOR", MBP + "SM_Sofa", dx=19.0, dy=-17.5, lacet=0, ny=2, py=35.0)
B("TABLES_BASSES", "DECOR", MBP + "SM_Coffee_Table", dx=17.5, dy=-17.5, ny=2, py=35.0)
B("PLANTES", "DECOR", MBP + "SM_Plant1|" + MBP + "SM_Plant2", dx=21.5, dy=-20.0, nx=2, ny=2, px=-14.0, py=40.0, collision=0)
B("VASES", "DECOR", MBP + "SM_Vase1|" + MBP + "SM_Vase2", dx=7.2, dy=-9.0, ny=2, py=18.0, collision=0)
B("ECRANS", "DECOR", MBP + "SM_Bank_Screen", dx=6.6, dy=-8.0, lacet=0, ny=2, py=16.0, notes="ecrans d'attente")
B("PRESENTOIRS", "DECOR", MBP + "SM_Display", dx=12.0, dy=-19.8, lacet=90, nx=2, px=5.0)
B("DISTRIB_BOISSONS", "DECOR", MBP + "SM_Soda_Machine|" + MBP + "SM_Snack_Machine", dx=21.6, dy=18.0, lacet=180, ny=2, py=1.3)
B("POUBELLES", "DECOR", MBP + "SM_Trashcan", dx=21.6, dy=-15.0, ny=2, py=30.0, collision=0)
B("CLOCHES_ALARME", "DECOR", SP + "EengineeringCommunications1/SM_FireAlarm1", dx=22.1, dy=-6.0, z=3.4, lacet=180, ny=2, py=12.0, collision=0, notes="cloches de l'alarme sonore (B7)")
B("EXTINCTEURS", "DECOR", MBP + "SM_fire_ex", dx=7.0, dy=-20.6, ny=2, py=41.2, collision=0)
# derriere les guichets
B("GUICHET_TABLES", "DECOR", MBP + "SM_Table", dx=4.8, dy=-1.5, lacet=90, ny=2, py=3.0)
B("GUICHET_CHAISES", "DECOR", MBP + "SM_Office_Chair", dx=4.2, dy=-1.5, lacet=0, ny=2, py=3.0, collision=0)
B("GUICHET_ECRANS", "PRODUITS", MBP + "SM_Monitor", dx=4.9, dy=-1.7, z=1.2, lacet=180, ny=2, py=3.0, pz=0.6, collision=0)
B("GUICHET_CLAVIERS", "PRODUITS", MBP + "SM_KeyBoard", dx=4.6, dy=-1.4, z=1.2, lacet=180, ny=2, py=3.0, pz=0.6, collision=0)
B("GUICHET_CALCULETTES", "PRODUITS", MBP + "SM_Calculator|" + MBP + "SM_paper_stack", dx=4.7, dy=-0.9, z=1.2, ny=2, py=3.0, pz=0.6, collision=0)
B("PLACE_GUICHETIER_1", "PLACE_GUICHETIER", dx=5.0, dy=-1.5, lacet=0, notes="le guichetier du guichet 1, face au hall (B3)")
B("PLACE_GUICHETIER_2", "PLACE_GUICHETIER", dx=5.0, dy=1.5, lacet=0)
B("HABIT_CAISSE", "HABIT_CAISSE", MBP + "SM_File_Cabinet", lacet=180, notes="la caisse du guichet (tiroir-caisse sous cle) : objectif CAISSE de la fouille (B5)")
B("CAISSE_1", "CAISSE", dx=4.2, dy=-3.0, lacet=180, collision=0)
B("CAISSE_2", "CAISSE", dx=4.2, dy=3.0, lacet=180, collision=0)
B("ZONE_PRIVEE", "ZONE_PRIVEE", dx=6.0, notes="la limite du hall et de la zone privee (B6)")
B("GARDE_1", "GARDE", dx=19.0, dy=-4.0, lacet=180, notes="policier IA poste (police IA, S10)")
B("GARDE_2", "GARDE", dx=19.0, dy=4.0, lacet=180)
B("GARDE_3", "GARDE", dx=8.0, dy=-7.0, lacet=0, notes="vigiles (B8) : voient les guichets et l'entree")
B("GARDE_4", "GARDE", dx=8.0, dy=7.0, lacet=0)
B("GARDE_5", "GARDE", dx=14.0, dy=-11.0, lacet=0)
B("GARDE_6", "GARDE", dx=14.0, dy=11.0, lacet=0)
B("CAMERA_HALL", "CAMERA_HALL", dx=21.8, dy=-20.4, z=4.0, lacet=150, notes="voit l'entree et les guichets (B9)")
# la zone privee : bureaux et directeur
B("BUREAUX_TABLES", "DECOR", MBP + "SM_Table", dx=0.0, dy=-16.0, nx=2, ny=2, px=-4.0, py=3.0)
B("BUREAUX_CHAISES", "DECOR", MBP + "SM_Office_Chair", dx=-0.8, dy=-16.0, lacet=0, nx=2, ny=2, px=-4.0, py=3.0, collision=0)
B("BUREAUX_ECRANS", "PRODUITS", MBP + "SM_Monitor|" + MBP + "SM_Screen1|" + MBP + "SM_Screen2", dx=0.2, dy=-16.0, z=1.2, lacet=180, nx=2, ny=2, px=-4.0, py=3.0, pz=0.6, collision=0)
B("BUREAUX_PAPIERS", "PRODUITS", MBP + "SM_paper_stack|" + MBP + "SM_notebook|" + MBP + "SM_phone|" + MBP + "SM_pen", dx=-0.3, dy=-15.4, z=1.2,
  nx=2, ny=2, px=-4.0, py=3.0, pz=0.6, collision=0)
B("CLASSEURS", "DECOR", MBP + "SM_File_Cabinet", dx=-10.4, dy=-20.4, lacet=90, nx=1, ny=6, py=0.6)
B("ETAGERES", "DECOR", MBP + "SM_shelves", dx=3.0, dy=-20.5, lacet=0, nx=2, px=-2.5)
B("CAFE", "DECOR", MBP + "SM_coffee_machine", dx=-9.0, dy=-12.0, z=0.0, lacet=90)
B("DIRECTEUR_TABLE", "DECOR", MBP + "SM_Large_Table1", dx=-4.0, dy=15.0, lacet=90, notes="le bureau du directeur (B11)")
B("DIRECTEUR_CHAISE", "DECOR", MBP + "SM_Office_Chair", dx=-5.4, dy=15.0, lacet=0, collision=0)
B("DIRECTEUR_FAUTEUILS", "DECOR", MBP + "SM_Wooden_Chair", dx=-2.4, dy=14.2, lacet=180, ny=2, py=1.6, collision=0)
B("DIRECTEUR_OBJETS", "PRODUITS", MBP + "SM_Lamp|" + MBP + "SM_phone|" + MBP + "SM_notebook|" + MBP + "SM_keys", dx=-4.2, dy=14.2, z=1.2,
  ny=4, py=0.5, pz=0.6, collision=0)
B("DIRECTEUR_PLANTE", "DECOR", MBP + "SM_Plant2", dx=-1.0, dy=19.8, collision=0)
B("BUREAU_DIRECTEUR", "BUREAU_DIRECTEUR", dx=-6.3, dy=19.6, lacet=0, notes="le classeur au tiroir a crocheter : le code du coffre")
B("COFFRET_ELECTRIQUE", "COFFRET_ELECTRIQUE", dx=-23.1, dy=12.0, z=0.0, lacet=180, notes="dehors, facade arriere (B9)")
B("PORTE_SERVICE", "PORTE_SERVICE", dx=-22.0, dy=18.0, lacet=180)
# la salle des coffres
B("PORTE_COFFRES", "PORTE_COFFRES", dx=-11.0, dy=0.0, lacet=0, notes="le mur et la porte ronde (poses par la porte elle-meme : SM_WallDoorVault, SM_VaultDoor)")
B("COFFRES_FACE", "DECOR", MBP + "SM_Vault_Box", dx=-11.3, dy=-4.25, lacet=90, ny=2, py=8.5, notes="de part et d'autre de la porte")
B("COFFRES_COTE_G", "DECOR", MBP + "SM_Vault_Box", dx=-13.4, dy=-5.75, lacet=0, nx=3, px=-3.0, notes="murs de coffres de la salle")
B("COFFRES_COTE_D", "DECOR", MBP + "SM_Vault_Box", dx=-13.4, dy=5.75, lacet=180, nx=3, px=-3.0)
B("COFFRES_FOND", "DECOR", MBP + "SM_Vault_Box", dx=-20.9, dy=-4.5, lacet=90, ny=4, py=3.0)
B("TABLE_COFFRES", "DECOR", MBP + "SM_VaultTable", dx=-16.5, dy=0.0, lacet=90)
B("LIASSES", "PRODUITS", MBP + "SM_Money|" + MBP + "SM_Money_Pack1|" + MBP + "SM_Money_Pack2", dx=-16.6, dy=-0.6, z=1.3, ny=6, py=0.25, nx=2, px=0.3,
  pz=0.8, collision=0, notes="liasses de ModularBank (photo du 07/11 : on prend celles-la)")
B("CHARIOT", "DECOR", BH + "SM_Cart", dx=-19.0, dy=3.5, lacet=30)
B("CHARIOT_LIASSES", "PRODUITS", BH + "SM_Money", dx=-19.0, dy=3.5, z=1.4, nx=3, px=0.2, pz=0.9, collision=0)
B("HABIT_COFFRE", "HABIT_COFFRE", MBP + "SM_Money_Pack2", lacet=0, notes="un coffre individuel ouvert (6 petites portes : a faire par nous, TB1 B14)")
for i, (x, y, l) in enumerate(((-13.0, -5.1, 0), (-16.0, -5.1, 0), (-19.0, -5.1, 0), (-13.0, 5.1, 180), (-16.0, 5.1, 180), (-19.0, 5.1, 180))):
    B("COFFRE_%d" % (i + 1), "COFFRE", dx=x, dy=y, z=0.9, lacet=l + 90, collision=0, notes="objectif de la fouille : un coffre individuel (B14)")
B("CAMERA_COFFRES", "CAMERA_COFFRES", dx=-11.8, dy=5.2, z=2.8, lacet=-140, notes="voit la porte et les coffres (B9)")


# les commerces où le 2e client attend à côté du premier (au zinc du bar), pas derrière lui (les tables de la salle)
FILE_DE_COTE = {"BAR"}


def places_clients():
    """Les places des clients PNJ de S11 (repères CLIENT_1, CLIENT_2 : UHotPointFoule les lit dans Reperes_Interieurs.csv) : CLIENT_1
    1,9 m devant l'employé du comptoir, tourné vers lui, CLIENT_2 derrière lui (la file) ; à la banque, un devant chaque guichet."""
    def devant(d, distance):
        a = math.radians(float(d["lacet_deg"]))
        return float(d["dx_m"]) + distance * math.cos(a), float(d["dy_m"]) + distance * math.sin(a), (float(d["lacet_deg"]) + 180.0 + 180.0) % 360.0 - 180.0
    def dedans(d, x, y):
        """Au moins 0,6 m à l'intérieur d'un bord de façade (fx, fy = ±1 : la place est comptée depuis ce bord)"""
        return all(not (int(f) == 1 and v > -0.6) and not (int(f) == -1 and v < 0.6) for f, v in ((d["fx"], x), (d["fy"], y)))
    for d in list(lignes):
        if d["role"] == "COMPTOIR" and d["Name"] == d["type"] + "_COMPTOIR_PLACE":
            for i, distance in ((1, 1.9), (2, 2.8)):
                x, y, l = devant(d, distance)
                if i == 2 and d["type"] in FILE_DE_COTE:
                    x, y = 99.0, 99.0  # le suivant à côté du premier (au zinc)
                if not dedans(d, x, y) or (x, y) == (99.0, 99.0):
                    # la file sortirait par la façade : le suivant attend à côté du premier
                    x, y, l = devant(d, 1.9)
                    a = math.radians(float(d["lacet_deg"]) + 90.0)
                    x, y = x + 0.9 * math.cos(a), y + 0.9 * math.sin(a)
                    if not dedans(d, x, y):
                        x, y = x - 1.8 * math.cos(a), y - 1.8 * math.sin(a)
                if not dedans(d, x, y):
                    raise SystemExit("ERREUR : place de client hors du lieu : %s CLIENT_%d" % (d["type"], i))
                L(d["type"], "CLIENT_%d" % i, "CLIENT", fx=d["fx"], fy=d["fy"], dx=round(x, 2), dy=round(y, 2), lacet=round(l, 1),
                  notes="client PNJ au comptoir (S11)" if i == 1 else "le suivant, dans la file")
    for i in (1, 2):
        d = next(g for g in banque if g["Name"] == "BANQUE_PLACE_GUICHETIER_%d" % i)
        x, y, l = devant(d, 1.8)
        B("CLIENT_%d" % i, "CLIENT", dx=round(x, 2), dy=round(y, 2), lacet=round(l, 1), notes="client PNJ au guichet %d (S11)" % i)


places_clients()


def verifier_maillages():
    """Chaque maillage cité existe dans Content/ (par son nom de fichier : on n'ouvre pas les packs)."""
    manquants = set()
    for ligne in lignes + banque:
        for chemin in [c for c in ligne["maillages"].split("|") if c.strip()]:
            fichier = os.path.join(RACINE, "Content", chemin.replace("/Game/", "", 1) + ".uasset")
            if not os.path.isfile(fichier):
                manquants.add(chemin)
    return sorted(manquants)


def ecrire(dossier):
    manquants = verifier_maillages()
    if manquants:
        raise SystemExit("ERREUR : maillages absents de Content/ : " + " ; ".join(manquants))
    sortie = io.StringIO()
    w = csv.DictWriter(sortie, fieldnames=COLONNES, lineterminator="\n")
    w.writeheader()
    noms = set()
    for ligne in lignes:
        if ligne["Name"] in noms:
            raise SystemExit("ERREUR : nom en double : " + ligne["Name"])
        noms.add(ligne["Name"])
        w.writerow(ligne)
    chemin = os.path.join(dossier, "Commerces_Mobilier.csv")
    with open(chemin, "w", encoding="utf-8", newline="") as f:
        f.write(sortie.getvalue())
    print("%s : %d lignes" % (chemin, len(lignes)))
    sortie = io.StringIO()
    w = csv.DictWriter(sortie, fieldnames=COLONNES, lineterminator="\n")
    w.writeheader()
    for ligne in banque:
        if ligne["Name"] in noms:
            raise SystemExit("ERREUR : nom en double : " + ligne["Name"])
        noms.add(ligne["Name"])
        w.writerow(ligne)
    chemin = os.path.join(dossier, "Banque_Mobilier.csv")
    with open(chemin, "w", encoding="utf-8", newline="") as f:
        f.write(sortie.getvalue())
    print("%s : %d lignes" % (chemin, len(banque)))


if __name__ == "__main__":
    ecrire(sys.argv[1] if len(sys.argv) > 1 else os.path.join(RACINE, "Data"))
