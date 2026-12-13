"""Lecture des réglages de Data/IA (étape 3 de la fiche TIA). Aucun réglage n'est écrit dans le code."""
import csv
import io
import os

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
DOSSIER_DONNEES = os.path.join(RACINE, "Data", "IA")


def _nombre(valeur):
    if valeur is None or valeur == "":
        return valeur
    try:
        return int(valeur)
    except ValueError:
        try:
            return float(valeur)
        except ValueError:
            return valeur


def lire_table(nom, dossier=None):
    """Une table CSV : {Name: {colonne: valeur}} ; les nombres sont convertis."""
    chemin = os.path.join(dossier or DOSSIER_DONNEES, nom)
    with io.open(chemin, encoding="utf-8", newline="") as f:
        lignes = list(csv.DictReader(f))
    table = {}
    for ligne in lignes:
        nom_ligne = ligne.pop("Name")
        if nom_ligne in table:
            raise ValueError(f"{nom} : la ligne {nom_ligne} est en double")
        table[nom_ligne] = {k: _nombre(v) for k, v in ligne.items()}
    return table


def lire_liste(nom, dossier=None):
    """Une liste simple (un mot ou une expression par ligne, # pour un commentaire) ; vide si le fichier n'existe pas encore."""
    chemin = os.path.join(dossier or DOSSIER_DONNEES, nom)
    if not os.path.exists(chemin):
        return []
    with io.open(chemin, encoding="utf-8") as f:
        return [l.strip() for l in f if l.strip() and not l.startswith("#")]


class Reglages:
    """Tous les réglages du relais, lus une fois au lancement."""

    def __init__(self, dossier=None):
        self.dossier = dossier or DOSSIER_DONNEES
        self.relais = lire_table("Relais.csv", self.dossier)["RELAIS"]
        self.aiguillage = lire_table("Aiguillage.csv", self.dossier)
        self.prix = lire_table("Prix.csv", self.dossier)
        self.budget = lire_table("Budget.csv", self.dossier)["BUDGET"]
        self.parler = lire_table("Parler.csv", self.dossier)["PARLER"]
        self.roles = lire_table("Roles.csv", self.dossier)
        self.intentions = {k: [i for i in str(v["permises"] or "").split("|") if i]
                           for k, v in lire_table("Intentions.csv", self.dossier).items()}
        self.groupes_age = lire_table("GroupesAge.csv", self.dossier)
        self.mesure = lire_table("Mesure.csv", self.dossier)["MESURE"]
        self.mots_refuses = lire_liste("MotsRefuses.csv", self.dossier)
