"""Vérification légère des banques Hot Point, sans dépendance (hors écoute et raccords)."""
import argparse
import csv
import math
from pathlib import Path
import struct
import sys


def verifier(fichier):
    taille = fichier.stat().st_size
    with fichier.open("rb") as flux:
        def lire(fmt):
            return struct.unpack(fmt, flux.read(struct.calcsize(fmt)))

        def chaine():
            longueur, = lire("<H")
            valeur = flux.read(longueur)
            if len(valeur) != longueur:
                raise ValueError("chaîne tronquée")
            return valeur.decode("utf-8")

        magie, version, taux, nombre = lire("<4sIII")
        if (magie, version, taux) != (b"HPSB", 1, 44100) or not nombre:
            raise ValueError("en-tête invalide ou banque vide")
        requis = set() if fichier.name == "Commun.hpbank" else {"MOTEUR", "ECHAPPEMENT"}
        for index in range(nombre):
            genre = chaine()
            _, regime = lire("<Bf")
            nom = chaine()
            n, = lire("<I")
            if not genre or not nom or not math.isfinite(regime) or not n or flux.tell() + 2*n > taille:
                raise ValueError(f"segment {index} invalide ou tronqué")
            flux.seek(2*n, 1)
            if regime > 0:
                requis.discard(genre)
        if flux.tell() != taille or requis:
            raise ValueError(f"octets restants {taille - flux.tell()}, voix manquantes {sorted(requis)}")
        return nombre


def main(projet):
    dossier = projet / "Content/Sons/Voitures/Banques"
    with (projet / "Data/VoituresJouables.csv").open(encoding="utf-8-sig", newline="") as flux:
        ids = {ligne["id"] for ligne in csv.DictReader(flux)}
    if not ids or "" in ids:
        raise ValueError("liste des voitures vide ou identifiant absent")
    fichiers = set(dossier.glob("*.hpbank")) | {dossier / (i + ".hpbank") for i in ids | {"Commun"}}
    erreurs = segments = 0
    for fichier in sorted(fichiers):
        try:
            segments += verifier(fichier)
        except (OSError, ValueError, struct.error) as exc:
            print(f"{fichier.name} : {exc}", file=sys.stderr)
            erreurs += 1
    print(f"{len(ids)} voitures, {len(fichiers)} banques, {segments} segments valides, {erreurs} erreurs")
    return int(bool(erreurs))


if __name__ == "__main__":
    analyse = argparse.ArgumentParser(description=__doc__)
    analyse.add_argument("--projet", type=Path, default=Path(__file__).resolve().parents[2])
    sys.exit(main(analyse.parse_args().projet))
