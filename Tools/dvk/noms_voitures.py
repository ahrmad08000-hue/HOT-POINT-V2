# -*- coding: utf-8 -*-
"""Noms des voitures du plugin de conduite : anciens noms (copie du 30/10) -> noms du PluginPackage du 01/11 (fiche T02s, decision 5).

Lancer avec : python -X utf8 -I Tools/dvk/noms_voitures.py [--renommer <csv>...] [--renommer-texte <fichier>...]

Sans option : ecrit Tools/dvk/noms_voitures.csv (colonnes ancien,nouveau) et le controle ligne a ligne :
  - la table = les entrees "renamed" de Tools/dvk/car_rename_map.json (copie du paquet) presentes dans notre ancienne geometrie,
    plus les 4 Akina_* -> Cotes_*, Nissan_Silvia_S15_Hideo -> car_046_Hideo et Nissan_350Z_Skorpion -> car_035_Skorpion ;
  - pour chaque ligne, l'ancien nom dans notre DVK_CarGeometry.csv du commit 1f0a317 (avant T02s) et le nouveau dans celui du paquet
    ont le meme rang et les memes chiffres de geometrie ; arret au premier ecart (code de sortie 1).
--renommer <csv>... : remplace la 1re colonne des fichiers donnes (une cle deja nouvelle reste telle quelle ; en-tete, encodage et
  fins de ligne gardes) et ecrit le nombre de cles changees.
--renommer-texte <fichier>... : remplace chaque ancien nom entier (non entoure de lettres, chiffres ou _ ; du plus long au plus court)
  par le nouveau.
Bibliotheque standard seulement.
"""

import json
import os
import re
import subprocess
import sys

RACINE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
DOSSIER = os.path.join(RACINE, "Tools", "dvk")
CARTE = os.path.join(DOSSIER, "car_rename_map.json")
TABLE = os.path.join(DOSSIER, "noms_voitures.csv")
COMMIT_AVANT = "1f0a317"
GEO_AVANT = "Plugins/DriftVehicleKit/DVK_CarGeometry.csv"
GEO_PAQUET = r"D:\ingenering\PACK_CONDUITE\PluginPackage\Projet\DVKGame_Host\Plugins\DriftVehicleKit\DVK_CarGeometry.csv"
GEO_PROJET = os.path.join(RACINE, "Plugins", "DriftVehicleKit", "DVK_CarGeometry.csv")
EN_PLUS = [
    ("Akina_Legend", "Cotes_Legend"),
    ("Akina_Phantom_Coupe", "Cotes_Phantom_Coupe"),
    ("Akina_Phantom_Coupe_Z", "Cotes_Phantom_Coupe_Z"),
    ("Akina_Phantom_Hachi", "Cotes_Phantom_Hachi"),
    ("Nissan_Silvia_S15_Hideo", "car_046_Hideo"),
    ("Nissan_350Z_Skorpion", "car_035_Skorpion"),
]


def arret(message):
    print("ARRET : " + message)
    sys.exit(1)


def lignes_csv(texte):
    """Les rangs d'un CSV simple (aucune virgule dans les cellules des tableaux de geometrie), sans l'en-tete ni les lignes vides"""
    texte = texte.lstrip("\ufeff")
    rangs = []
    for ligne in texte.splitlines()[1:]:
        if ligne.strip():
            rangs.append([cellule.strip() for cellule in ligne.split(",")])
    return rangs


def geometrie_avant():
    sortie = subprocess.run(["git", "-C", RACINE, "show", COMMIT_AVANT + ":" + GEO_AVANT], capture_output=True)
    if sortie.returncode != 0:
        arret("git show %s:%s : %s" % (COMMIT_AVANT, GEO_AVANT, sortie.stderr.decode("utf-8", "replace")))
    return lignes_csv(sortie.stdout.decode("utf-8"))


def geometrie_paquet():
    chemin = GEO_PAQUET if os.path.isfile(GEO_PAQUET) else GEO_PROJET
    with open(chemin, "r", encoding="utf-8", newline="") as fichier:
        return chemin, lignes_csv(fichier.read())


def motif_noms(anciens):
    noms = sorted(anciens, key=len, reverse=True)
    return re.compile(r"(?<![A-Za-z0-9_])(" + "|".join(re.escape(n) for n in noms) + r")(?![A-Za-z0-9_])")


def memes_chiffres(a, b, motif, anciens):
    """Memes chiffres ; une cellule de texte (MassSource : « borrowed from AE86 ») est comparee apres renommage des noms qu'elle cite"""
    if len(a) != len(b):
        return False
    for x, y in zip(a, b):
        if x == y:
            continue
        try:
            if abs(float(x) - float(y)) > 1e-9:
                return False
        except ValueError:
            if motif.sub(lambda m: anciens[m.group(1)], x) != y:
                return False
    return True


def construire_table():
    with open(CARTE, "r", encoding="utf-8") as fichier:
        renommes = json.load(fichier)["renamed"]
    avant = geometrie_avant()
    chemin_paquet, paquet = geometrie_paquet()
    if len(avant) != len(paquet):
        arret("pas le meme nombre de voitures dans les deux geometries : %d (avant) et %d (%s)" % (len(avant), len(paquet), chemin_paquet))
    rang_avant = {r[0]: i for i, r in enumerate(avant)}
    rang_paquet = {r[0]: i for i, r in enumerate(paquet)}
    paires = dict((ancien, nouveau) for ancien, nouveau in renommes.items() if ancien in rang_avant)
    absents = [ancien for ancien in renommes if ancien not in rang_avant]
    for ancien, nouveau in EN_PLUS:
        paires[ancien] = nouveau
    table = sorted(paires.items(), key=lambda p: rang_avant.get(p[0], 1 << 30))
    motif = motif_noms(paires)
    for ancien, nouveau in table:
        if ancien not in rang_avant:
            arret("%s absent de notre ancienne geometrie" % ancien)
        if nouveau not in rang_paquet:
            arret("%s absent de la geometrie du paquet (%s)" % (nouveau, chemin_paquet))
        i, j = rang_avant[ancien], rang_paquet[nouveau]
        if i != j:
            arret("%s (rang %d) et %s (rang %d) : rangs differents" % (ancien, i + 1, nouveau, j + 1))
        if not memes_chiffres(avant[i][1:], paquet[j][1:], motif, paires):
            arret("%s et %s : chiffres de geometrie differents\n  avant  : %s\n  paquet : %s" % (ancien, nouveau, avant[i][1:], paquet[j][1:]))
    # les noms qui ne changent pas doivent etre a la meme place des deux cotes
    anciens = dict(table)
    for i, rang in enumerate(avant):
        attendu = anciens.get(rang[0], rang[0])
        if paquet[i][0] != attendu:
            arret("rang %d : %s devrait devenir %s, le paquet a %s" % (i + 1, rang[0], attendu, paquet[i][0]))
    return table, absents, chemin_paquet


def ecrire_table(table):
    with open(TABLE, "w", encoding="utf-8", newline="\n") as fichier:
        fichier.write("ancien,nouveau\n")
        for ancien, nouveau in table:
            fichier.write("%s,%s\n" % (ancien, nouveau))


def lire(chemin):
    with open(chemin, "rb") as fichier:
        brut = fichier.read()
    bom = brut.startswith(b"\xef\xbb\xbf")
    return bom, brut[3:].decode("utf-8") if bom else brut.decode("utf-8")


def ecrire(chemin, bom, texte):
    with open(chemin, "wb") as fichier:
        fichier.write((b"\xef\xbb\xbf" if bom else b"") + texte.encode("utf-8"))


def renommer_csv(chemins, table):
    anciens = dict(table)
    for chemin in chemins:
        bom, texte = lire(chemin)
        lignes = texte.splitlines(keepends=True)
        changees = 0
        for index in range(1, len(lignes)):
            ligne = lignes[index]
            virgule = ligne.find(",")
            cle = ligne[:virgule] if virgule >= 0 else ligne.rstrip("\r\n")
            if cle in anciens:
                lignes[index] = anciens[cle] + ligne[len(cle):]
                changees += 1
        ecrire(chemin, bom, "".join(lignes))
        print("%s : %d cle(s) changee(s)" % (chemin, changees))


def renommer_texte(chemins, table):
    anciens = dict(table)
    motif = motif_noms(anciens)
    for chemin in chemins:
        bom, texte = lire(chemin)
        nouveau, nombre = motif.subn(lambda m: anciens[m.group(1)], texte)
        ecrire(chemin, bom, nouveau)
        print("%s : %d nom(s) remplace(s)" % (chemin, nombre))


def main(arguments):
    table, absents, chemin_paquet = construire_table()
    ecrire_table(table)
    print("%s : %d lignes, controlees contre %s:%s et %s (meme rang, memes chiffres)" % (TABLE, len(table), COMMIT_AVANT, GEO_AVANT, chemin_paquet))
    if absents:
        print("absents de la geometrie (laisses de cote) : " + ", ".join(absents))
    mode = None
    fichiers = {"--renommer": [], "--renommer-texte": []}
    for argument in arguments:
        if argument in fichiers:
            mode = argument
        elif mode:
            fichiers[mode].append(argument)
        else:
            arret("argument inconnu : %s" % argument)
    if fichiers["--renommer"]:
        renommer_csv(fichiers["--renommer"], table)
    if fichiers["--renommer-texte"]:
        renommer_texte(fichiers["--renommer-texte"], table)


if __name__ == "__main__":
    main(sys.argv[1:])
