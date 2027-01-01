"""Vérifie après fermeture du jeu les preuves serveur du parcours court PC30."""
from pathlib import Path
import re
import sys


def verifier(chemin):
    lignes = chemin.read_text(encoding="utf-8", errors="replace").splitlines()
    etapes = [
        r"Partie : POLICE à 0:00",
        r"Partie : GROS_COUPS à 8:00",
        r"BANQUE cameras=True tiroir=True code=True",
        r"DECOMPTE Ouverture dans .+Reculez",
        r"PASSAGE distance signee -\d{2,}\.\d+ cm",
        r"coffre avant .*Crocheter",
        r"DELIT .*ButinPorte, auteur BP_BaseCharacter_C_\d+, victime aucune, acte CAMBRIOLAGE_DISCRET",
        r"coffre apres",
        r"Partie : SWAT à 20:00",
        r"Partie : CONVOI à 24:30",
        r"Partie : ARMEE à 27:00",
        r"Partie : BOUCLAGE à 29:00",
        r"Partie : BILAN à 30:00",
        r"Compteur : bilan : voleurs 0 \$, police 0 \$ .*la police gagne",
        r"Partie : ATTENTE à 0:00",
        r"Partie : MISE_EN_PLACE à -0:20",
        r"Partie : POLICE à 0:00",
        r"PHOTO \d+ deuxieme manche",
        r"Partie : POLICE à 0:\d+ .*1 joueurs inscrits",
        r"FIN PARCOURS",
    ]
    if sum("Compteur : bilan :" in ligne for ligne in lignes) != 1:
        raise SystemExit("Bilan absent ou multiple")
    suite = iter(enumerate(lignes, 1))
    for motif in etapes:
        preuve = next((numero for numero, ligne in suite if re.search(motif, ligne)), None)
        if preuve is None:
            raise SystemExit("Preuve manquante ou dans le mauvais ordre : " + motif)
    photos = sum(bool(re.search(r"PC30 [0-9.]+ PHOTO ", ligne)) for ligne in lignes)
    if not photos or any(not (chemin.parent / f"ecran_{n}.png").is_file() for n in range(1, photos+1)):
        raise SystemExit("Captures manquantes")
    print(f"PC30 : {len(etapes)} étapes dans l'ordre, un bilan et {photos} captures.")


if __name__ == "__main__":
    verifier(Path(sys.argv[1]))
