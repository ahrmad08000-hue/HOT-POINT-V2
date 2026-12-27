"""Inventaire en lecture seule. La sortie JSON décrit les fichiers, pas leur chargement en jeu."""

import argparse
from collections import Counter
import csv
import json
import math
from pathlib import Path
import re


def lignes(fichier, cle):
    with fichier.open(encoding="utf-8-sig", newline="") as flux:
        resultat = {}
        for ligne in csv.DictReader(flux):
            nom = ligne[cle]
            if not nom or nom in resultat:
                raise ValueError(f"{fichier.name} : clé vide ou dupliquée {nom!r}")
            resultat[nom] = ligne
        return resultat


def parc(jeu):
    donnees = jeu / "Data"
    plugin = jeu / "Plugins/DriftVehicleKit"
    jouables = lignes(donnees / "VoituresJouables.csv", "id")
    tables = {
        "sons": lignes(donnees / "SonsVoitures.csv", "Name"),
        "moteurs": lignes(donnees / "VoitureDVK_Moteurs.csv", "Name"),
        "geometrie": lignes(plugin / "DVK_CarGeometry.csv", "---"),
        "profils": lignes(plugin / "DVK_CarPresets.csv", "---"),
    }
    erreurs = []
    roues = 0
    for identifiant, voiture in jouables.items():
        nom = voiture["nom"]
        modele = jeu / "Content/Vehicules/Modeles3D" / nom
        for table, fiches in tables.items():
            if identifiant not in fiches:
                erreurs.append([identifiant, table])
        son = tables["sons"].get(identifiant)
        if son and (son["camp"] != voiture["camp"] or not son["carrosserie"].endswith("_" + nom)):
            erreurs.append([identifiant, "camp ou carrosserie sonore"])
        attendus = [modele / f"DA_{nom}.uasset",
                   *(modele / f"{nom}_UE/StaticMeshes/ROUE_{coin}.uasset"
                     for coin in ("AVG", "AVD", "ARG", "ARD"))]
        for fichier in attendus:
            if not fichier.is_file() or fichier.stat().st_size < 250:
                erreurs.append([identifiant, fichier.relative_to(jeu).as_posix()])
            elif fichier.stem.startswith("ROUE_"):
                roues += 1
    if not jouables:
        erreurs.append(["parc", "vide"])
    return {"jouables": len(jouables), "roues": roues, "anomalies": erreurs}


def comparer(source, destination):
    def fichiers(racine):
        return {p.relative_to(racine) for p in racine.rglob("*") if p.is_file()}

    def contenu(p):
        return p.read_bytes().replace(b"\r\n", b"\n")

    avant, apres = fichiers(source), fichiers(destination)
    if not avant or not apres:
        raise ValueError(f"Dossier de sources incomplet pour {source.parent.name}")
    adaptes = [p.as_posix() for p in sorted(avant & apres)
               if contenu(source / p) != contenu(destination / p)]
    return {"pack": len(avant), "jeu": len(apres), "differents": adaptes,
            "absents": sorted(p.as_posix() for p in avant - apres)}


def classes(dossier):
    # Indices de classe seulement. Le registre d'Unreal confirmera après chargement.
    marqueur = re.compile(rb"/Script/Engine\.(StaticMesh|Texture2D|MaterialInstanceConstant|Material)\x00")
    compte = Counter()
    for fichier in dossier.rglob("*.uasset"):
        with fichier.open("rb") as flux:
            trouves = set(marqueur.findall(flux.read(131072)))
        compte[trouves.pop().decode() if len(trouves) == 1 else "indetermine"] += 1
    return compte


def distance_segment(x, y, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    d2 = dx * dx + dy * dy
    u = ((x - a[0]) * dx + (y - a[1]) * dy) / d2 if d2 else 0
    u = min(1, max(0, u))
    return math.hypot(x - a[0] - u * dx, y - a[1] - u * dy)


def quai(jeu):
    donnees = jeu / "Data/VilleNeuve"
    graphe = json.loads((donnees / "Graphe_VilleNeuve.json").read_text(encoding="utf-8-sig"))
    rue, = [t for t in graphe["troncons"] if t["nom"] == "QUAI_PORT"]
    points = rue["points"]
    chaussee, = {a["chaussee"] for a in graphe["aretes"] if a["troncon"] == rue["nom"]}
    largeur, = {a["largeur"] for a in graphe["aretes"] if a["troncon"] == rue["nom"]}
    mobilier = lignes(donnees / "Mobilier_VilleNeuve.csv", "Name")
    types = Counter()
    a_voir = []
    for nom, ligne in mobilier.items():
        x, y = float(ligne["x_m"]), float(ligne["y_m"])
        distance = min(distance_segment(x, y, a, b) for a, b in zip(points, points[1:]))
        if distance <= largeur / 2:
            types[ligne["type"]] += 1
        if distance < chaussee / 2:
            a_voir.append([nom, x, y, round(distance, 2)])
    return {"carte": graphe["carte"], "rue": rue["nom"], "debut_m": points[0],
            "fin_m": points[-1], "chaussee_m": chaussee, "largeur_m": largeur,
            "mobilier_dans_emprise_2d": types, "centres_sur_chaussee_2d": a_voir}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jeu", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--pack", type=Path, required=True)
    args = parser.parse_args()
    jeu = args.jeu
    hote = args.pack / "PluginPackage/Projet/DVKGame_Host"
    contenu = hote / "Content"
    version = json.loads((jeu / "HotPoint.uproject").read_text(encoding="utf-8-sig"))["EngineAssociation"]
    plugins = {}
    for nom in ("DriftVehicleKit", "DVKPresentation"):
        chemin = Path("Plugins") / nom / "Source"
        plugins[nom] = comparer(hote / chemin, jeu / chemin)
    cartes = {}
    for nom in ("District", "RaceTrackComplex"):
        chemins = [p.relative_to(contenu) for p in (contenu / "Maps" / nom).rglob("*.umap")]
        cartes[nom] = {"pack": len(chemins), "meme_chemin_jeu": sum(
            (jeu / "Content" / p).is_file() for p in chemins)}
    voitures = parc(jeu)
    rapport = {
        "association": version, "plugins": plugins, "parc": voitures, "cartes": cartes,
        "classes_probables": {nom: classes(contenu / nom) for nom in ("Environment", "Maps/RaceTrackComplex")},
        "rue_temoin": quai(jeu),
    }
    print(json.dumps(rapport, ensure_ascii=False, indent=2, sort_keys=True))
    return int(version != "5.9" or bool(voitures["anomalies"]) or any(p["absents"] for p in plugins.values())
               or any(not c["pack"] for c in cartes.values()) or not rapport["classes_probables"]["Environment"])


if __name__ == "__main__":
    raise SystemExit(main())
