# -*- coding: utf-8 -*-
"""Plugins/DriftVehicleKit/DVK_CarPresets.csv = celui du PluginPackage du 01/11, avec deux lignes remises (fiche T02s, decision 5).

Lancer avec : python -X utf8 -I Tools/dvk/preglages_pack.py

Le fichier du paquet (84 colonnes) est recopie octet pour octet, sauf :
  - la ligne car_012, vide dans le paquet : remplacee par notre ligne Honda_Civic_VI_Tiger d'avant T02s, DisplayName vide comme dans
    le paquet ;
  - la ligne car_059 (la voiture de police), absente du paquet alors que son README_FR.md l'annonce : ajoutee a la fin, depuis notre
    ligne Toyota_Crown_Police d'avant T02s (DisplayName « Police »).
Notre ancienne version est lue par « git show 1f0a317:Plugins/DriftVehicleKit/DVK_CarPresets.csv » (78 colonnes) ; les colonnes sont
mises en face par le nom de l'en-tete (l'ordre a change) ; les colonnes nouvelles du paquet restent vides pour ces deux lignes.
Encodage et fins de ligne du fichier du paquet gardes. Bibliotheque standard seulement.
"""

import csv
import io
import os
import subprocess
import sys

RACINE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
PAQUET = r"D:\ingenering\PACK_CONDUITE\PluginPackage\Projet\DVKGame_Host\Plugins\DriftVehicleKit\DVK_CarPresets.csv"
SORTIE = os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarPresets.csv")
COMMIT_AVANT = "1f0a317"
AVANT = "Plugins/DriftVehicleKit/DVK_CarPresets.csv"
# (ligne du paquet, notre ancienne ligne, DisplayName ecrit, remplacer (True) ou ajouter a la fin (False))
REMISES = [
    ("car_012", "Honda_Civic_VI_Tiger", "", True),
    ("car_059", "Toyota_Crown_Police", "Police", False),
]


def arret(message):
    print("ARRET : " + message)
    sys.exit(1)


def rangs(texte):
    return list(csv.reader(io.StringIO(texte, newline="")))


def main():
    with open(PAQUET, "rb") as fichier:
        brut = fichier.read()
    bom = brut.startswith(b"\xef\xbb\xbf")
    texte = (brut[3:] if bom else brut).decode("utf-8")
    fin = "\r\n" if "\r\n" in texte else "\n"
    lignes = texte.splitlines(keepends=True)
    entete = rangs(lignes[0])[0]

    sortie = subprocess.run(["git", "-C", RACINE, "show", COMMIT_AVANT + ":" + AVANT], capture_output=True)
    if sortie.returncode != 0:
        arret("git show : " + sortie.stderr.decode("utf-8", "replace"))
    avant = rangs(sortie.stdout.decode("utf-8").lstrip("\ufeff"))
    entete_avant = avant[0]
    par_nom = {rang[0]: rang for rang in avant[1:] if rang}
    inconnues = [c for c in entete_avant if c not in entete]
    if inconnues:
        arret("colonnes de notre ancienne version absentes du paquet : " + ", ".join(inconnues))
    nouvelles = [c for c in entete if c not in entete_avant]
    print("%d colonnes dans le paquet, %d dans notre ancienne version ; nouvelles (vides pour les lignes remises) : %s"
          % (len(entete), len(entete_avant), ", ".join(nouvelles)))

    def ligne_remise(nom, ancien, affiche):
        if ancien not in par_nom:
            arret("%s absente de notre ancienne version" % ancien)
        valeurs = dict(zip(entete_avant, par_nom[ancien]))
        valeurs[entete[0]] = nom
        valeurs["DisplayName"] = affiche
        tampon = io.StringIO(newline="")
        csv.writer(tampon, lineterminator=fin).writerow([valeurs.get(c, "") for c in entete])
        return tampon.getvalue()

    noms = [rangs(l)[0][0] if l.strip() else "" for l in lignes]
    for nom, ancien, affiche, remplacer in REMISES:
        if remplacer:
            if nom not in noms:
                arret("%s absente du paquet" % nom)
            lignes[noms.index(nom)] = ligne_remise(nom, ancien, affiche)
            print("%s remplacee par notre ligne %s" % (nom, ancien))
        else:
            if nom in noms:
                arret("%s deja presente dans le paquet : rien a ajouter" % nom)
            if not lignes[-1].endswith(("\n", "\r")):
                lignes[-1] += fin
            lignes.append(ligne_remise(nom, ancien, affiche))
            print("%s ajoutee a la fin depuis notre ligne %s" % (nom, ancien))

    with open(SORTIE, "wb") as fichier:
        fichier.write((b"\xef\xbb\xbf" if bom else b"") + "".join(lignes).encode("utf-8"))
    print("%s : %d lignes (en-tete compris)" % (SORTIE, len(lignes)))


if __name__ == "__main__":
    main()
