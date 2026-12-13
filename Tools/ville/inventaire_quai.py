"""Présélection statique du quai. Seul le registre Unreal confirme les dépendances."""
import argparse
import csv
from pathlib import Path
import re
import sys


def inventorier(pack, projet):
    racine = pack / "DVKGame_Host" / "Content"
    for nom in ("S_traffic_cone", "S_yellow_barrier_01", "S_fence_08", "S_Crate_02"):
        origine, = racine.rglob(nom + ".uasset")
        attente = [origine]
        vus = set()
        while attente:
            fichier = attente.pop()
            if fichier in vus:
                continue
            vus.add(fichier)
            relatif = fichier.relative_to(racine)
            cible = projet / "Content" / relatif
            if not fichier.is_file():
                etat = "absent au chemin cité"
            elif not cible.exists():
                etat = "présent dans le pack"
            elif cible.read_bytes() == fichier.read_bytes():
                etat = "identique dans le projet"
            else:
                etat = "conflit de chemin"
            yield nom, relatif.as_posix(), etat
            if fichier.is_file():
                for ref in sorted(set(re.findall(rb"/Game/([a-zA-Z0-9_/]+)", fichier.read_bytes()))):
                    chemin = racine / ref.decode("ascii")
                    if chemin.name.startswith(("M_", "MI_", "T_", "S_", "PhysicalMaterial_", "DVK_")) and chemin.is_relative_to(racine):
                        attente.append(chemin.with_suffix(".uasset"))


if __name__ == "__main__":
    analyse = argparse.ArgumentParser(description=__doc__)
    analyse.add_argument("--pack", type=Path, required=True)
    analyse.add_argument("--projet", type=Path, default=Path(__file__).resolve().parents[2])
    args = analyse.parse_args()
    if not (args.projet / "HotPoint.uproject").is_file():
        analyse.error("HotPoint.uproject introuvable")
    sortie = csv.writer(sys.stdout, lineterminator="\n")
    sortie.writerow(("objet", "chemin", "etat"))
    sortie.writerows(inventorier(args.pack, args.projet))

