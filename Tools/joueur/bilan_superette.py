"""Verdict du déroulé 60. Une fin de processus seule ne vaut pas réussite."""
from pathlib import Path
import re
import sys


def verifier(dossier):
    def lire(nom):
        return (dossier / ("journal_" + nom + ".log")).read_text(encoding="utf-8", errors="replace")

    serveur = lire("dedie")
    clients = [lire("client1"), lire("client2")]
    etats = {}
    motif = (r"04.5 RESEAU t=(\d+) SUPERETTE_\d porte=(\d) menace=(\d) bouton=(\d+) "
             r"alerte=(\d) visite=(\d) argent=(-?\d+)")
    for resultat in re.findall(motif, serveur):
        t, *valeurs = map(int, resultat)
        etats[t] = valeurs
    erreurs = []

    def exiger(condition, message):
        if not condition:
            erreurs.append(message)

    exiger(serveur.count("Join succeeded") == 2, "nombre de joueurs")
    for i, client in enumerate(clients, 1):
        exiger(f"TJ1 RESEAU client{i} : FINI" in client and "04.5 erreur" not in client, f"sonde {i}")
    exiger(all("04.5 SUPERETTE_%d : contact 1 camera 1 points 3" % i in serveur for i in (1, 2, 3)),
           "trois magasins équipés")
    exiger(all(f"04.5 refus CAISSE camp={i}" in serveur for i in (1, 2)), "refus police et distance")
    exiger(any(7 <= t < 12 and v[0] and not v[3] for t, v in etats.items()), "entrée ordinaire sans alerte")
    for i in (1, 2, 3):
        for sens in (-1, 1):
            exiger(f"04.5 PASSAGE SUPERETTE_{i} {sens} libre=1" in serveur, f"seuil {i} sens {sens}")
    entree = re.search(r"04.5 RESEAU t=13 SUPERETTE_1 .*position=X=([-0-9.]+)", serveur)
    exiger(entree and float(entree[1]) < 355, "franchissement à pied")
    exiger(any(14 <= t < 22 and v[1] and not v[2] for t, v in etats.items()), "menace sans bouton")
    exiger(any(25 <= t < 36 and v[2:5] == [1, 1, 1] for t, v in etats.items()), "bouton et visite")
    exiger(serveur.count("alerte au lieu exact Supérette de nuit") == 1, "une alerte dans le premier magasin")
    exiger("(CAMERA_FIXE)" in serveur, "alerte caméra")
    exiger("(CONTACT_PORTE)" in serveur and "04.5 termine SUPERETTE_2 PORTE" in serveur, "contact forcé")
    exiger(serveur.count("04.5 termine SUPERETTE_1 CAISSE") == 1, "une seule fouille de la caisse")
    if all(t in etats for t in (6, 23, 35)):
        initial, coffre, caisse = (etats[t][5] for t in (6, 23, 35))
        exiger(40 <= coffre - initial <= 120 and 40 <= caisse - coffre <= 120, "remise coffre puis caisse")
        exiger(any(re.search(rf"04.5 t=35 VOLEUR .*argent {caisse}\b", c) for c in clients), "sac du voleur répliqué")
        exiger(any("04.5 t=35 POLICE " in c for c in clients), "deux camps distincts")
        print(f"Argent du voleur {initial} puis {coffre} puis {caisse}")
    else:
        erreurs.append("mesures du sac manquantes")
    if erreurs:
        raise SystemExit("ÉCHEC — " + ", ".join(erreurs))
    print("VERT — 04.5, deux clients, trois adresses, deux refus, une alerte par lieu et deux remises vérifiées")


if __name__ == "__main__":
    verifier(Path(sys.argv[1]))
