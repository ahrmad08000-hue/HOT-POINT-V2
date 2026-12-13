"""Le relais IA de POINT CHAUD (fiche TASKS/TIA-ia-du-jeu.md). Lancé par le serveur du jeu, sur la même machine.

  python -I -B Tools/ia_relais/relais.py                      vrai mode (clé dans ANTHROPIC_API_KEY ; accord du créateur)
  python -I -B Tools/ia_relais/relais.py --rejeu DOSSIER       réponses enregistrées seulement : aucun appel, aucun coût
  options : --port N (0 = un port libre), --journal CHEMIN (dépenses), --donnees DOSSIER (réglages)

Première ligne écrite : « JETON <hex> PORT <n> » (lue par le serveur du jeu ; le jeton n'est jamais répliqué aux clients).
Sans clé ou sans le SDK `anthropic`, le relais démarre « coupé » : chaque demande reçoit « secours » (IA4).
"""
import argparse
import os
import secrets
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from ia.appel import AppelReel, AppelRejeu          # noqa: E402
from ia.compteur import Compteur                    # noqa: E402
from ia.config import RACINE, Reglages              # noqa: E402
from ia.service import Service                      # noqa: E402
from ia.websocket import Serveur                    # noqa: E402


def preparer(args):
    reglages = Reglages(args.donnees)
    journal = args.journal or os.path.join(RACINE, "Saved", "IA", "depenses.csv")
    compteur = Compteur(reglages, journal)
    coupe = None
    if args.rejeu:
        appel = AppelRejeu(args.rejeu)
    elif not os.environ.get("ANTHROPIC_API_KEY"):
        appel, coupe = None, "IA coupée (pas de clé sur cette machine)"
    else:
        try:
            appel = AppelReel(int(reglages.relais["reprises_replique"]))
        except ImportError:
            appel, coupe = None, "IA coupée (SDK anthropic absent)"
    return Service(reglages, compteur, appel, coupe), reglages


def main():
    sys.stdout.reconfigure(encoding="utf-8")       # le serveur du jeu lit cette sortie en UTF-8, quelle que soit la console
    p = argparse.ArgumentParser(description="Relais IA de POINT CHAUD")
    p.add_argument("--rejeu")
    p.add_argument("--port", type=int)
    p.add_argument("--journal")
    p.add_argument("--donnees")
    args = p.parse_args()
    service, reglages = preparer(args)
    jeton = secrets.token_hex(int(reglages.relais["jeton_octets"]))
    serveur = Serveur(service, jeton, reglages.relais["port"] if args.port is None else args.port)
    port = serveur.demarrer()
    print(f"JETON {jeton} PORT {port}", flush=True)
    print(f"IA : {'coupée : ' + service.coupe if service.coupe else ('rejeu' if args.rejeu else 'active')}", flush=True)
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        serveur.arreter()


if __name__ == "__main__":
    main()
