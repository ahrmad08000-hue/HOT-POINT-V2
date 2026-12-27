"""T101 : applique les prix de Docs/GDD-COMPLET/20-PRIX.md aux tables de Data/ (ou les compare).

  python -I -B Tools/economie/appliquer_prix.py            compare, code 1 si un prix diffère
  python -I -B Tools/economie/appliquer_prix.py --ecrire   écrit les prix neufs

Seule la colonne du prix change ; tout le reste du fichier est gardé à l'octet près.
"""
import csv
import io
import os
import re
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DOC = os.path.join(RACINE, "Docs", "GDD-COMPLET", "20-PRIX.md")
SECTIONS = {"Installations (planque et commissariat)": ("Planque/Niveaux.csv", "prix"),
            "Logements": ("Planque/Logements.csv", "prix_propre"),
            "Signatures": ("Signatures.csv", "cout")}
REPAS = {"PETIT": 5, "MOYEN": 10, "REPAS": 20}


def nombre(texte):
    return int(re.sub(r"[^0-9]", "", texte))


def lire_doc():
    prix, section = {}, None
    with open(DOC, encoding="utf-8") as f:
        for ligne in f:
            if ligne.startswith("## "):
                section = ligne[3:].strip()
            m = re.match(r"\| `([^`]+)` \|", ligne)
            if m:
                fichier, colonne = SECTIONS.get(section, ("Boutique.csv", "prix"))
                prix.setdefault((fichier, colonne), {})[m.group(1)] = nombre(ligne.strip().strip("|").split("|")[-1])
    return prix


def decouper(ligne):
    """Champs bruts d'une ligne CSV, guillemets gardés."""
    champs, debut, dans = [], 0, False
    for i, c in enumerate(ligne):
        if c == '"':
            dans = not dans
        elif c == "," and not dans:
            champs.append(ligne[debut:i])
            debut = i + 1
    return champs + [ligne[debut:]]


def traiter(fichier, colonne, voulu, ecrire):
    """voulu : {ligne: valeur} ou fonction(champs) -> valeur ou None."""
    chemin = os.path.join(RACINE, "Data", fichier)
    with open(chemin, encoding="utf-8", newline="") as f:
        lignes = f.read().splitlines(keepends=True)
    entete = next(csv.reader(io.StringIO(lignes[0].lstrip("\ufeff"))))
    col, vus, ecarts = entete.index(colonne), set(), []
    for i, ligne in enumerate(lignes[1:], 1):
        corps = ligne.rstrip("\r\n")
        if not corps:
            continue
        champs = decouper(corps)
        vus.add(champs[0])
        v = voulu(dict(zip(entete, champs))) if callable(voulu) else voulu.get(champs[0])
        if v is None:
            if not callable(voulu):
                ecarts.append(f"{fichier} : {champs[0]} absent du document (prix {champs[col]} gardé)")
            continue
        if champs[col] != str(v):
            ecarts.append(f"{fichier} : {champs[0]} {champs[col]} -> {v}")
            champs[col] = str(v)
            lignes[i] = ",".join(champs) + ligne[len(corps):]
    if not callable(voulu):
        ecarts += [f"{fichier} : {n} du document absent de la table" for n in voulu if n not in vus]
    if ecrire:
        with open(chemin, "w", encoding="utf-8", newline="") as f:
            f.write("".join(lignes))
    return ecarts


def main():
    ecrire = "--ecrire" in sys.argv
    ecarts = []
    for (fichier, colonne), voulu in lire_doc().items():
        ecarts += traiter(fichier, colonne, voulu, ecrire)
    ecarts += traiter("Nourriture.csv", "prix", lambda c: REPAS[c["taille"]], ecrire)
    un = lambda nom, v: (lambda c: v if c["Name"] == nom else None)
    ecarts += traiter("Carriere.csv", "valeur", un("mobile_change_cout_propre", 1500), ecrire)
    ecarts += traiter("Planque/Reglages.csv", "valeur", un("blanchir_pct", 30), ecrire)
    ecarts += traiter("Planque/Reglages.csv", "valeur", un("blanchir_min_pct", 15), ecrire)
    niveaux = {"BLANCHIMENT_1": 4, "BLANCHIMENT_2": 7, "BLANCHIMENT_3": 10}  # T102 : la compétence Blanchisseur sert encore
    ecarts += traiter("Planque/Niveaux.csv", "valeur", lambda c: niveaux.get(c["Name"]), ecrire)
    print("\n".join(ecarts))
    print(f"{len(ecarts)} écart(s)" + (" avant écriture" if ecrire else ""))
    return 0 if ecrire or not ecarts else 1


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main())
