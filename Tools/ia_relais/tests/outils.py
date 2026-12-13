"""Outils communs des essais du relais : aucun appel à l'API, journal des dépenses dans un dossier temporaire."""
import datetime
import os
import sys
import tempfile

ICI = os.path.dirname(os.path.abspath(__file__))
RELAIS = os.path.dirname(ICI)
sys.path.insert(0, RELAIS)

from ia.appel import AppelRejeu      # noqa: E402
from ia.compteur import Compteur     # noqa: E402
from ia.config import Reglages       # noqa: E402
from ia.service import Service       # noqa: E402

CASSETTES = os.path.join(RELAIS, "cassettes")


class Horloge:
    """Une horloge qu'on avance à la main (jour et heure des plafonds)."""

    def __init__(self, t=None):
        self.t = t or datetime.datetime(2026, 11, 6, 21, 0, 0, tzinfo=datetime.timezone(datetime.timedelta(hours=1)))

    def __call__(self):
        return self.t


def service(reglages=None, horloge=None, coupe=None):
    reglages = reglages or Reglages()
    dossier = tempfile.mkdtemp(prefix="ia_essai_")
    compteur = Compteur(reglages, os.path.join(dossier, "depenses.csv"), horloge or Horloge())
    return Service(reglages, compteur, AppelRejeu(CASSETTES), coupe)


def demande(cassette, **k):
    d = {"id": 1, "demande": "PARLER", "conversation": "pnj1", "echange": 1,
         "joueur": {"compte": "c-1", "pseudo": "Zed"}, "pseudos_presents": ["Zed", "Lou"],
         "pnj": {"role": "CIVIL", "etat": "AU_POSTE", "intentions_permises": ["RIEN", "PARTIR"],
                 "fiche": {"prenom": "Sami", "metier": "passant", "caractere": "calme, bavard", "registre": "courant"},
                 "sait": ["il est 21 h"]},
         "echanges": [], "phrase": "Salut, ça va ?", "heure_du_jeu": "21 h, nuit", "cassette": cassette}
    d.update(k)
    return d
