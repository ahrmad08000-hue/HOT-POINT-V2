# -*- coding: utf-8 -*-
"""Lignes de données des voitures de CitySampleVehicles (fiche TC1 E25, S2, 13/11) : pour chaque voiture assemblée (Saved/Claude/TC1/legers/<Nom>/<Nom>.json),
une ligne de physique clonée d'une ligne existante (Plugins/DriftVehicleKit/DVK_CarPresets.csv, DVK_CarGeometry.csv avec les essieux et la voie mesurés sur le
modèle, Data/VoitureDVK_Moteurs.csv), la ligne de Data/Carrosseries.csv, de CarrosseriesPolice.csv pour la police, et des peintures de Data/Peintures.csv.
Rejouable : une ligne qui existe déjà est remplacée.   python -I Tools/voitures_3d/lignes_city.py"""
import csv
import io
import json
import os

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LEG = os.path.join(RACINE, "Saved", "Claude", "TC1", "legers")
# ligne, nom, camp, ligne de physique clonée
LIGNES = [("car_060", "Kestrane_Rempart", "police", "car_058"), ("car_061", "Volute_Fanal", "civil", "car_038"), ("car_062", "Embrun_Ambassade", "civil", "car_058"),
          ("car_063", "Garrick_Alcove", "civil", "car_038"), ("car_064", "Violane_Sprint", "civil", "car_043"), ("car_065", "Kestrane_Mirador", "civil", "car_058"),
          ("car_066", "Embrun_Horizon", "civil", "car_058")]
PEINTURES = [("Rouge Vif", "rouge", "#D11A1A"), ("Jaune Vif", "jaune", "#F2C40D"), ("Vert Vif", "verte", "#1FAF3A"), ("Bleu Vif", "bleue", "#0D59E6")]


def lire(p):
    b = open(p, "rb").read().decode("utf-8")
    return b.split("\r\n" if "\r\n" in b else "\n"), ("\r\n" if "\r\n" in b else "\n")


def ecrire(p, lignes, nl):
    lignes = [l for l in lignes if l.strip() != ""]
    open(p, "wb").write((nl.join(lignes) + nl).encode("utf-8"))


def remplacer(p, cle, nouvelle, colonne=0):
    L, nl = lire(p)
    L = [l for l in L if l.strip() != "" and not l.startswith(cle + ",")]
    L.append(nouvelle)
    ecrire(p, L, nl)


def ligne_de(p, cle):
    L, _ = lire(p)
    return next(l for l in L if l.startswith(cle + ","))


for l, nom, camp, src in LIGNES:
    f = json.load(open(os.path.join(LEG, nom, nom + ".json"), encoding="utf-8"))
    m = f["morceaux"]
    av, ar = m["ROUE_AVG"]["pivot_m"], m["ROUE_ARG"]["pivot_m"]
    ea, er, voie, z = round(av[0] * 100, 3), round(ar[0] * 100, 3), round(abs(av[1]) * 200, 1), round(av[2] * 100, 3)
    # physique : le clone
    remplacer(os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarPresets.csv"), l, l + ligne_de(os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarPresets.csv"), src)[len(src):])
    g = ligne_de(os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarGeometry.csv"), src).split(",")
    g[0], g[1], g[2], g[3], g[4], g[5] = l, str(ea), str(er), str(voie), str(voie), str(z)
    remplacer(os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarGeometry.csv"), l, ",".join(g))
    remplacer(os.path.join(RACINE, "Data", "VoitureDVK_Moteurs.csv"), l, f'{l},4,"clone de la ligne {src} pour {nom} (pack CitySampleVehicles) : pas de fichier de physique, valeur par défaut du jeu"')
    remplacer(os.path.join(RACINE, "Data", "Carrosseries.csv"), l,
              f"{l},,{camp},{ea},{er},{voie},{z},{nom},/Game/Vehicules/Modeles3D/{nom}/DA_{nom}.DA_{nom}")
    if camp == "police":
        remplacer(os.path.join(RACINE, "Data", "CarrosseriesPolice.csv"), l, f"{l},{nom},patrouille,barre,quadruple flash,wail,yelp")
    P, nl = lire(os.path.join(RACINE, "Data", "Peintures.csv"))
    P = [x for x in P if not x.startswith(nom + ",")]
    if camp == "police":
        rangs = [("Noir Police", "noire", "#0E0E12", "livree"), ("Blanc Police", "blanche", "#F2F2F0", "livree")] + [(a, b, c, "usine") for a, b, c in PEINTURES[:1]]
    else:
        rangs = ([("Jaune Taxi", "jaune", "#F2A81A", "usine")] if nom == "Embrun_Horizon" else []) + [(a, b, c, "usine") for a, b, c in PEINTURES]
    for i, (a, b, c, s) in enumerate(rangs):
        P.append(f"{nom},{i},{a},{b},{c},{0.1 if b == 'blanche' else 0.3},{0.3 if b == 'blanche' else 0.25},0.02,0,{s}")
    ecrire(os.path.join(RACINE, "Data", "Peintures.csv"), P, nl)
    print(l, nom, camp, "essieux", ea, er, "voie", voie, "z", z)
