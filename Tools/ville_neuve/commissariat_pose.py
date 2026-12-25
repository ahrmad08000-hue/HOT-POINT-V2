"""25/12 (rues naturelles) : du DESSIN du commissariat (fiche 08 (t) : centre -139,4 ; 346, lacet 180) à sa place dans la ville
d'aujourd'hui (Lieux_VilleNeuve.csv). Tous les repères écrits pour ce bâtiment (portes, néons, chemins de la police) passent par ici.
"""
import csv
import math
import os

ICI = os.path.dirname(os.path.abspath(__file__))
LIEUX = os.path.join(os.path.dirname(os.path.dirname(ICI)), "Data", "VilleNeuve", "Lieux_VilleNeuve.csv")
DESSIN = (-139.4, 346.0, 180.0)


def pose():
    """(x, y, tour) : centre du bâtiment en m et rotation depuis le dessin, en degrés."""
    with open(LIEUX, newline="", encoding="utf-8-sig") as f:
        l = next(l for l in csv.DictReader(f) if l["type"] == "COMMISSARIAT")
    return float(l["x_m"]), float(l["y_m"]), float(l["lacet_deg"]) - DESSIN[2]


def monde(x, y, direction=False):
    """Un point (ou une direction) du dessin -> la ville, en m."""
    cx, cy, tour = pose()
    c, s = math.cos(math.radians(tour)), math.sin(math.radians(tour))
    dx, dy = (x, y) if direction else (x - DESSIN[0], y - DESSIN[1])
    return (0 if direction else cx) + dx * c - dy * s, (0 if direction else cy) + dx * s + dy * c
