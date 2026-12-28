"""Contrôle hors moteur des couleurs et des indices du garage, sans écriture.

Depuis la racine du jeu, exécuter python -X utf8 -I -B Tools/voitures_3d/controler_palettes.py
Ajouter --reference HEAD avant un commit pour contrôler les indices réseau par rapport à Git.
"""
import argparse
import colorsys
import csv
import io
import re
import subprocess
from collections import defaultdict
from pathlib import Path

RACINE = Path(__file__).resolve().parents[2]


def lire(nom):
    with (RACINE / "Data" / (nom + ".csv")).open(encoding="utf-8-sig", newline="") as fichier:
        return list(csv.DictReader(fichier))


def exiger(valide, message):
    if not valide:
        raise ValueError(message)


def reservee(code):
    # Même règle en sRGB que HotPointHabillage::CouleurInterditeHorsPolice.
    h, s, v = colorsys.rgb_to_hsv(*(c / 255 for c in bytes.fromhex(code[1:])))
    h *= 360
    return v >= 0.16 and ((180 <= h <= 255 and s > 0.35) or (15 <= h <= 40 and s > 0.5))


def indices(lignes):
    return [(p["voiture"], p["n"], p["sorte"], p["famille"]) for p in lignes]


def controler(reference):
    lignes = lire("Peintures")
    if reference:
        ancien = subprocess.check_output(
            ["git", "show", f"{reference}:Data/Peintures.csv"], cwd=RACINE
        ).decode("utf-8-sig")
        exiger(indices(lignes) == indices(csv.DictReader(io.StringIO(ancien))),
               f"Ordre, type ou famille modifié depuis {reference}")

    detaillees = {c["nom"] for c in lire("Carrosseries") + lire("CarrosseriesRares")}
    legeres = {c["nom"] for c in lire("CarrosseriesLegeres")}
    police = {c["nom"]: c["livree"] for c in lire("CarrosseriesPolice")}
    jouables = {c["id"]: c for c in lire("VoituresJouables")}
    palettes = defaultdict(list)
    finitions = set()
    for p in lignes:
        nom, srgb = p["voiture"], p["srgb"]
        cle = f"{nom} n°{p['n']}"
        exiger(int(p["n"]) == len(palettes[nom]) < 255, f"Indice discontinu ou hors plage sur {cle}")
        exiger(p["nom_couleur"].strip() and p["famille"].strip(), f"Nom ou famille manquante sur {cle}")
        exiger(re.fullmatch(r"#[0-9A-F]{6}", srgb), f"Code sRGB incorrect sur {cle}")
        exiger(p["sorte"] in ("usine", "livree"), f"Type inconnu sur {cle}")
        if p["sorte"] == "livree":
            exiger(nom in police, f"Livrée hors police sur {cle}")
        else:
            exiger(not reservee(srgb), f"Couleur réservée sur {cle}")
        finition = tuple(float(p[k]) for k in ("metal", "rugosite", "rugosite_vernis", "paillettes"))
        exiger(all(0 <= v <= 1 for v in finition), f"Finition hors plage sur {cle}")
        finitions.add(finition)
        palettes[nom].append(p)

    exiger(detaillees <= palettes.keys(), f"Palettes manquantes {detaillees - palettes.keys()}")
    inconnues = palettes.keys() - detaillees - legeres
    exiger(not inconnues, f"Modèles inconnus {inconnues}")
    for nom, choix in palettes.items():
        for colonne in ("srgb", "nom_couleur"):
            exiger(len({p[colonne] for p in choix}) == len(choix), f"Doublon {colonne} sur {nom}")
    for nom, categorie in police.items():
        choix = palettes[nom]
        exiger(choix and choix[0]["sorte"] == "livree", f"Livrée absente sur {nom}")
        if categorie != "banalisee":
            exiger([(p["sorte"], p["srgb"]) for p in choix[:2]] ==
                   [("livree", "#0E0E12"), ("livree", "#F2F2F0")], f"Livrée bicolore incorrecte sur {nom}")
    for c in jouables.values():
        exiger(len(palettes[c["nom"]]) == int(c["peintures"]), f"Nombre incorrect sur {c['nom']}")
    lobby = lire("Lobby/PeintureVoitures")
    for ligne in lobby:
        nom = jouables[ligne["Name"]]["nom"]
        exiger(0 <= int(ligne["peinture"]) < len(palettes[nom]), f"Choix de salon invalide pour {nom}")

    print(f"{len(detaillees)} modèles détaillés, {len(police)} polices, {len(lobby)} choix du salon")
    print(f"{len(lignes)} entrées, {len({p['srgb'] for p in lignes})} teintes et {len(finitions)} finitions distinctes")
    for nom in sorted(palettes.keys() - detaillees):
        print(f"{nom} est une légère. Son rendu en circulation a sa propre table de couleurs.")


if __name__ == "__main__":
    options = argparse.ArgumentParser(description=__doc__)
    options.add_argument("--reference", help="révision Git avant la modification des couleurs")
    controler(options.parse_args().reference)
