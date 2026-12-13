"""Mobilier de la salle du commissariat (fiche 08 (w), 10/12) : écrit les lignes DECOR de Data/PoliceCommissariat_Points.csv.

  python -I -B Tools/ville_neuve/commissariat_mobilier.py <boites.json>

<boites.json> : boîtes des maillages lues dans l'éditeur ({chemin: [xmin, ymin, zmin, xmax, ymax, zmax]} en cm, repère du
maillage). Chaque meuble est donné dans le repère de la carte (m) ; « mur » le colle par sa boîte contre la face intérieure
d'un mur (O, E, S, N), « sur » le pose sur un autre meuble (ou le comptoir), « plafond » le pend sous le plafond. Refus (et
rien n'est écrit) si une boîte sort de sa pièce, touche une zone gardée (chemins de l'essai HotPoint.Monde.Commissariat,
places de réapparition, portes) ou un autre meuble. Les lignes REAPPARITION, ARMOIRE et le décor de la cour sont gardés.
"""
import ast
import csv
import json
import math
import os
import sys

sys.stdout.reconfigure(encoding="utf-8")
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CSV = os.path.join(RACINE, "Data", "PoliceCommissariat_Points.csv")
P = "/Game/QAPoliceStation/Meshes/Props/"
MUR = (-143.4, 361.0, 0.12)            # repère COMMISSARIAT_1_COUR_MUR_BATIMENT (lacet 90)
SOL, PLAFOND, COMPTOIR = 0.14, 3.14, 1.24
JEU = 0.02
# faces intérieures (doublage de 0,3 m, cloisons de 0,2 m à x -142 et -133)
PIECES = {"ACCUEIL": (-149.1, -142.1, 331.3, 360.7), "SALLE": (-141.9, -133.1, 331.3, 360.7),
          "SERVICE": (-132.9, -129.7, 331.3, 360.7)}
COMPTOIR_XY = (-145.4, -144.6, 340.0, 352.0)
GARDEES = {
    "couloir derrière le comptoir (chemin COUR)": (-144.6, -142.1, 331.3, 360.7),
    "passage public": (-148.3, -146.7, 337.0, 348.0),
    "porte avant": (-149.1, -146.7, 344.0, 348.0),
    "chicane": (-144.6, -140.5, 332.8, 335.2),
    "places de réapparition": (-141.0, -134.0, 338.3, 343.7),
    "des places vers la chicane (le pupitre y bouchait AVANT et COUR, 10/12)": (-140.5, -134.0, 335.2, 338.3),
    "vers le passage de service": (-135.0, -133.0, 345.0, 347.0),
    "couloir de service": (-133.0, -129.7, 336.5, 347.4),
    "porte de la cour": (-145.4, -143.4, 357.5, 360.7),
}
# Name, maillage, pièce, x, y, lacet monde (deg), pose : ("mur", côté) | ("sur", support) | ("plafond",) | ("sol",) | ("haut", z)
MEUBLES = [
    ("CHAISE_1", "SM_Chair", "ACCUEIL", -148.6, 350.6, 0, ("mur", "O")),
    ("CHAISE_2", "SM_Chair", "ACCUEIL", -148.6, 351.5, 0, ("mur", "O")),
    ("CHAISE_3", "SM_Chair", "ACCUEIL", -148.6, 352.4, 0, ("mur", "O")),
    ("FONTAINE", "SM_WaterCooler", "ACCUEIL", -148.6, 357.5, 0, ("mur", "O")),
    ("POUBELLE_ACCUEIL", "SM_TrashCanA", "ACCUEIL", -148.6, 359.6, 0, ("mur", "O")),
    ("ECRAN_COMPTOIR_1", "SM_PC1", "ACCUEIL", -145.0, 343.0, 0, ("sur", "COMPTOIR")),
    ("ECRAN_COMPTOIR_2", "SM_PC1", "ACCUEIL", -145.0, 349.0, 0, ("sur", "COMPTOIR")),
    ("TELEPHONE", "SM_Phone", "ACCUEIL", -145.0, 346.4, 0, ("sur", "COMPTOIR")),
    ("BANNETTE", "SM_PaperTrayA", "ACCUEIL", -145.0, 341.0, 0, ("sur", "COMPTOIR")),
    ("CLASSEUR_1", "SM_FileCabinetA", "SALLE", -138.6, 332.0, 90, ("mur", "S")),
    ("CLASSEUR_2", "SM_FileCabinetA", "SALLE", -137.4, 332.0, 90, ("mur", "S")),
    ("CLASSEUR_3", "SM_FileCabinetA", "SALLE", -136.2, 332.0, 90, ("mur", "S")),
    ("BUREAU_1", "SM_Desk", "SALLE", -139.6, 351.0, 90, ("sol",)),
    ("BUREAU_2", "SM_Desk", "SALLE", -135.6, 351.0, 90, ("sol",)),
    ("FAUTEUIL_1", "SM_ChairOffice", "SALLE", -139.6, 349.4, 90, ("sol",)),
    ("FAUTEUIL_2", "SM_ChairOffice", "SALLE", -135.6, 349.4, 90, ("sol",)),
    ("ECRAN_BUREAU_1", "SM_PC1", "SALLE", -139.6, 351.2, -90, ("sur", "BUREAU_1")),
    ("ECRAN_BUREAU_2", "SM_PC1", "SALLE", -135.6, 351.2, -90, ("sur", "BUREAU_2")),
    ("TABLE_REUNION", "SM_MeetingTable", "SALLE", -137.5, 357.0, 0, ("sol",)),
    ("HORLOGE", "SM_Clock", "SALLE", -137.5, 360.5, -90, ("mur", "N", 2.4)),
    ("RATELIER_1", "SM_StorageShelvingWeapon", "SERVICE", -130.2, 351.5, 180, ("mur", "E")),
    ("RATELIER_2", "SM_StorageShelvingWeapon", "SERVICE", -130.2, 354.5, 180, ("mur", "E")),
    ("CASIERS_SALLE", "SM_LockerRooms", "SERVICE", -130.2, 358.5, 180, ("mur", "E")),
    ("TABLE_CAFE", "SM_Table", "SERVICE", -130.5, 333.0, 180, ("mur", "E")),
    ("CAFE", "SM_CoffeeMaker", "SERVICE", -130.5, 333.0, 180, ("sur", "TABLE_CAFE")),
    # 10/12 soir (verdict du chef : salle presque vide) : bancs, panneaux de liège, plantes, télévision, casiers, extincteurs
    ("CHAISE_REUNION_1", "SM_Chair", "SALLE", -138.5, 356.6, 0, ("sol",)),
    ("CHAISE_REUNION_2", "SM_Chair", "SALLE", -138.5, 357.4, 0, ("sol",)),
    ("CHAISE_REUNION_3", "SM_Chair", "SALLE", -136.5, 356.6, 180, ("sol",)),
    ("CHAISE_REUNION_4", "SM_Chair", "SALLE", -136.5, 357.4, 180, ("sol",)),
    ("CLASSEUR_4", "SM_FileCabinetB", "SALLE", -133.3, 353.0, 90, ("mur", "E")),
    ("CLASSEUR_5", "SM_FileCabinetB", "SALLE", -133.3, 354.0, 90, ("mur", "E")),
    ("PANNEAU_SALLE_1", "SM_InformationBoard_02", "SALLE", -141.9, 342.5, 0, ("mur", "O", 1.5)),
    ("PANNEAU_SALLE_2", "SM_InformationBoard_02", "SALLE", -133.1, 342.5, 180, ("mur", "E", 1.5)),
    ("BANC_SALLE_1", "SM_LockerRoomBench", "SALLE", -133.3, 335.0, 0, ("mur", "E")),
    ("BANC_SALLE_2", "SM_LockerRoomBench", "SALLE", -141.7, 337.0, 0, ("mur", "O")),
    ("TELE_SALLE", "SM_TV_for_wal", "SALLE", -140.0, 360.6, -90, ("mur", "N", 1.8)),
    ("CASIERS_BUREAUX", "SM_LockerRooms", "SALLE", -141.7, 355.0, 0, ("mur", "O")),
    ("PLANTE_SALLE_1", "/Game/HQ_ResidentialHouse/Meshes/SM_PlantB.SM_PlantB", "SALLE", -141.5, 360.3, 0, ("sol",)),
    ("PLANTE_SALLE_2", "/Game/HQ_ResidentialHouse/Meshes/SM_PlantB.SM_PlantB", "SALLE", -133.5, 360.3, 0, ("sol",)),
    ("CANAPE_ACCUEIL", "SM_Sofa", "ACCUEIL", -147.3, 331.8, 90, ("mur", "S")),
    ("PLANTE_ACCUEIL_1", "/Game/HQ_ResidentialHouse/Meshes/SM_PlantB.SM_PlantB", "ACCUEIL", -148.8, 331.6, 0, ("sol",)),
    ("PLANTE_ACCUEIL_2", "/Game/HQ_ResidentialHouse/Meshes/SM_PlantB.SM_PlantB", "ACCUEIL", -148.8, 349.3, 0, ("sol",)),
    ("PANNEAU_ACCUEIL", "SM_InformationBoard_02", "ACCUEIL", -149.1, 334.5, 0, ("mur", "O", 1.5)),
    ("BANC_ACCUEIL", "SM_LockerRoomBench", "ACCUEIL", -148.9, 354.6, 0, ("mur", "O")),
    ("EXTINCTEUR_ACCUEIL", "SM_Extinguisher_Extinguisher_LOD0", "ACCUEIL", -149.0, 343.0, 0, ("mur", "O")),
    ("PLANTE_SERVICE", "/Game/HQ_ResidentialHouse/Meshes/SM_PlantB.SM_PlantB", "SERVICE", -130.0, 348.0, 0, ("sol",)),
    # 11/12 (centre de la salle, sans l'îlot d'Objets 3D refusé par le créateur) : un coin de briefing devant les places, meubles du pack
    ("BRIEFING_TABLE", "SM_MeetingTable", "SALLE", -140.1, 344.9, 90, ("sol",)),
    ("BRIEFING_PANNEAU", "SM_InformationBoard_01", "SALLE", -140.1, 346.6, 90, ("sol",)),
    ("EXTINCTEUR_SERVICE", "SM_Extinguisher_Extinguisher_LOD0", "SERVICE", -129.8, 349.2, 180, ("mur", "E")),
]
NEONS_XY = None  # rempli depuis Tools/ville_neuve/commissariat_unreal.py (mêmes places que les 8 néons)


def boite_monde(b, x, y, lacet):
    """Boîte du maillage tournée de lacet puis posée à (x, y) : rend (xmin, xmax, ymin, ymax) en m."""
    c, s = math.cos(math.radians(lacet)), math.sin(math.radians(lacet))
    xs, ys = [], []
    for u in (b[0], b[3]):
        for v in (b[1], b[4]):
            xs.append(x + (u * c - v * s) / 100)
            ys.append(y + (u * s + v * c) / 100)
    return min(xs), max(xs), min(ys), max(ys)


def touche(a, b):
    return a[0] < b[1] and b[0] < a[1] and a[2] < b[3] and b[2] < a[3]


def main(chemin_boites):
    boites = json.load(open(chemin_boites, encoding="utf-8"))
    global NEONS_XY
    src = open(os.path.join(RACINE, "Tools", "ville_neuve", "commissariat_unreal.py"), encoding="utf-8").read()
    NEONS_XY = next(ast.literal_eval(n.value) for n in ast.parse(src).body
                    if isinstance(n, ast.Assign) and getattr(n.targets[0], "id", "") == "NEONS")
    meubles = list(MEUBLES) + [("PLAFONNIER_%d" % (i + 1), "SM_CeilingLampA", None, x, y, 0, ("plafond",))
                               for i, (x, y) in enumerate(NEONS_XY)]
    poses, hauts, defauts, lignes_ecrites = {}, {"COMPTOIR": COMPTOIR}, [], []
    for nom, m, piece, x, y, lacet, pose in meubles:
        chemin = m if m.startswith("/Game/") else "%s%s.%s" % (P, m, m)
        b = boites[chemin]
        bx = boite_monde(b, x, y, lacet)
        if pose[0] == "mur":
            xmin, xmax, ymin, ymax = PIECES[piece]
            cote = pose[1]
            if cote == "O": x += xmin + JEU - bx[0]
            if cote == "E": x += xmax - JEU - bx[1]
            if cote == "S": y += ymin + JEU - bx[2]
            if cote == "N": y += ymax - JEU - bx[3]
            bx = boite_monde(b, x, y, lacet)
        z = {"sol": SOL, "mur": SOL, "plafond": PLAFOND - b[5] / 100, "sur": None}[pose[0]]
        if pose[0] == "mur" and len(pose) > 2:
            z = SOL + pose[2] - (b[2] + b[5]) / 200
        elif pose[0] == "sur":
            z = hauts[pose[1]]
        if pose[0] != "plafond":
            z -= b[2] / 100
        hauts[nom] = z + b[5] / 100
        if pose[0] != "plafond":
            if piece and not (PIECES[piece][0] - 1e-3 <= bx[0] and bx[1] <= PIECES[piece][1] + 1e-3
                              and PIECES[piece][2] - 1e-3 <= bx[2] and bx[3] <= PIECES[piece][3] + 1e-3):
                defauts.append("%s sort de %s : %s" % (nom, piece, ["%.2f" % v for v in bx]))
            if pose == ("sur", "COMPTOIR") and not (COMPTOIR_XY[0] <= bx[0] and bx[1] <= COMPTOIR_XY[1]
                                                     and COMPTOIR_XY[2] <= bx[2] and bx[3] <= COMPTOIR_XY[3]):
                defauts.append("%s déborde du comptoir : %s" % (nom, ["%.2f" % v for v in bx]))
            for zone, r in GARDEES.items():
                if touche(bx, r):
                    defauts.append("%s touche « %s » : %s" % (nom, zone, ["%.2f" % v for v in bx]))
            for autre, (ab, pose_autre) in poses.items():
                # un objet posé sur un meuble ne compte pas contre lui ; deux objets posés ne se comparent pas au sol
                if pose_autre[0] == "plafond" or (pose[0] == "sur" and autre == pose[1]) or (pose[0] == "sur" and pose_autre[0] == "sur" and pose[1] != pose_autre[1]):
                    continue
                if pose[0] == "sur" and pose_autre[0] != "sur":
                    continue
                if touche(bx, ab):
                    defauts.append("%s touche %s" % (nom, autre))
        poses[nom] = (bx, pose)
        # repère du mur de la cour : x = -143,4 - dy ; y = 361 + dx ; lacet monde = lacet + 90
        lignes_ecrites.append((nom, "DECOR", y - MUR[1], MUR[0] - x, z - MUR[2], lacet - 90, chemin))
    if defauts:
        print("ROUGE : %d défauts, rien n'est écrit" % len(defauts))
        for d in defauts:
            print("  " + d)
        return 1
    with open(CSV, encoding="utf-8") as f:
        lignes = list(csv.reader(f))
    noms = {l[0] for l in lignes_ecrites}
    def dedans(l):  # une ligne DECOR posée dans le bâtiment (repère du mur de la cour) : refaite à chaque fois
        try:
            x, y = MUR[0] - float(l[3]), MUR[1] + float(l[2])
        except (ValueError, IndexError):
            return False
        return l[1] == "DECOR" and -149.4 <= x <= -129.4 and 331.0 <= y <= 361.0
    # 10/12 : un meuble retiré de la liste disparaît aussi du CSV (le pupitre restait et bouchait deux chemins)
    garde = [l for l in lignes if l and l[0] not in noms and not dedans(l)]
    with open(CSV, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerows(garde)
        for l in lignes_ecrites:
            w.writerow([l[0], l[1], "%.2f" % l[2], "%.2f" % l[3], "%.2f" % l[4], "%.0f" % (((l[5] + 180) % 360) - 180), l[6]])
    print("VERT : %d meubles écrits dans %s" % (len(lignes_ecrites), os.path.relpath(CSV, RACINE)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
