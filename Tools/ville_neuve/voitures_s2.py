"""Voitures garées au style (13/11, chef : « les voitures garées sont encore des boîtes à roues ») : nos 3 520 voitures garées
(12 types : CITADINE_1-4, BERLINE_1-4, BREAK_1-4, voitures.csv de la maquette) prennent la carrosserie légère et la roue des
voitures de S2 (`Data/CarrosseriesLegeres.csv`, colonne `type_garee`, contrat écrit pour la circulation : avant +X, sol z = 0,
milieu des essieux x = 0 ; la roue est l'avant gauche, flanc vers -Y, pivot au centre ; à droite, tournée de 180°). Python pur :
lu par construire.py (étape « instances »). Notre boîte reste en place, invisible, pour la collision (on ne traverse pas une
voiture garée) ; la carrosserie et les roues de S2 se dessinent par-dessus, sans collision.
"""
import csv
import math
import os

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
TABLE = os.path.join(RACINE, "Data", "CarrosseriesLegeres.csv")


def lire(chemin=TABLE):
    """{TYPE_GAREE: dict(caisse, roue, empattement, voie, rayon, nom)} (chemins d'Unreal sans « .objet »)."""
    sortie = {}
    if not os.path.exists(chemin):
        return sortie
    with open(chemin, newline="", encoding="utf-8") as f:
        for l in csv.DictReader(f):
            t = (l.get("type_garee") or "").strip().upper()
            if not t or not l.get("modele") or not l.get("roue_modele"):
                continue
            sortie[t] = dict(caisse=l["modele"].split(".")[0], roue=l["roue_modele"].split(".")[0],
                             empattement=float(l["empattement_m"]), voie=float(l["voie_m"]), rayon=float(l["rayon_roue_m"]),
                             nom=l["nom"])
    return sortie


def poses(lignes, v):
    """lignes : [(x, y, z, lacet, échelle)] (m, degrés) d'un type ; v : sa voiture -> (caisses, roues) :
    [(x_cm, y_cm, z_cm, lacet)] chacun (4 roues par voiture)."""
    caisses, roues = [], []
    for x, y, z, l, e in lignes:
        c, s = math.cos(math.radians(l)), math.sin(math.radians(l))
        caisses.append((x * 100, y * 100, z * 100, l))
        for ax, ay, tourne in ((v["empattement"] / 2, -v["voie"] / 2, 0.0), (-v["empattement"] / 2, -v["voie"] / 2, 0.0),
                               (v["empattement"] / 2, v["voie"] / 2, 180.0), (-v["empattement"] / 2, v["voie"] / 2, 180.0)):
            roues.append(((x + c * ax - s * ay) * 100, (y + s * ax + c * ay) * 100, (z + v["rayon"]) * 100, l + tourne))
    return caisses, roues
