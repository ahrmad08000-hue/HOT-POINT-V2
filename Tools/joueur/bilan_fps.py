"""Bilan de controle_dedie_fps.py, hors Unreal."""
from pathlib import Path
import math
import re
import sys

d = Path(__file__).resolve().parents[2] / "Saved/Claude/TJ1" / sys.argv[1]
serveur, temoin, local = [(d / f"journal_{r}.log").read_text(encoding="utf-8", errors="replace")
                         for r in ("dedie", "client1", "client2")]
echecs = []


def verifier(condition, nom):
    print(("OK " if condition else "ECHEC ") + nom)
    if not condition:
        echecs.append(nom)


verifier(serveur.count("Join succeeded") == 2 and serveur.count("FPS EQUIPE BP_BaseCharacter_C_") >= 3,
         "deux joueurs et changement d'arme")
verifier(all("would form a cycle" not in j and "Fatal error" not in j and "ABANDON" not in j
             for j in (serveur, temoin, local)), "aucune boucle, erreur fatale ou interruption")
for role, log in enumerate((temoin, local), 1):
    verifier(f"TJ1 RESEAU client{role} : FINI" in log, f"fin du client {role}")
    positions = {}
    for nom, x, y, z, vie in re.findall(r"FPS t=\d+ (\S+) pos=([-\d.]+),([-\d.]+),([-\d.]+) vitesse=\S+ vie=(\S+)", log):
        positions.setdefault(nom, []).append(tuple(map(float, (x, y, z, vie))))
    verifier(len(positions) == 2 and all(len(p) >= 15 and all(i[3] == 100 for i in p[1:]) for p in positions.values()),
             f"vie des deux personnages sur le client {role}")
    # Un saut de 0,7 s peut tenir entièrement entre deux relevés à 1 Hz.
    # Garder le même seuil et inclure les mesures de chaque image du même personnage.
    sommets = {nom: max(v[2] for v in p) for nom, p in positions.items()}
    for nom, z in re.findall(r"TJ1 IMAGES : image \d+ \| (\S+) \| [\d.]+ s \| hauteur ([-\d.]+) cm", log):
        if nom in sommets:
            sommets[nom] = max(sommets[nom], float(z))
    verifier(any(math.dist(p[1][:2], p[-1][:2]) > 400 and sommets[nom] > p[1][2] + 30
                 and p[-1][2] < p[1][2] + 20 for nom, p in positions.items() if len(p) > 2),
             f"marche, saut et retour au sol sur le client {role}")
for action in ("ROS_ApplyDamage", "ROS_SetWalkSpeed", "ROS_ActorOffset", "Load_Transform"):
    verifier(re.search(r"PORTE FERM.*" + action + r".*REFUS", serveur), "refus de " + action)
tirs = re.findall(r"TIR de \S+ \(FUSIL_ASSAUT\) ACCEPTE.*chargeur du serveur (\d+)", serveur)
verifier(3 <= len(tirs) <= 6 and list(map(int, tirs)) == list(range(29, 29-len(tirs), -1)), "une balle par coup")
verifier("recharge FUSIL_ASSAUT" in serveur and
         f"FUSIL_ASSAUT=30 PISTOLET=12 ; reserve LEGER=60 LOURD={120-len(tirs)} ; recharge aucune" in serveur and
         re.search(r"FPS compte t=12 chargeur=30 max=30 reserve=%d recharge=-1" % (120-len(tirs)), local),
         "recharge et reserve identiques cote joueur et serveur")
verifier(len(re.findall(r"TIR de \S+ \(PISTOLET\) ACCEPTE.*chargeur du serveur 11", serveur)) == 1
         and not re.search(r"TIR de \S+ REFUSE", serveur), "pistolet et aucun tir refuse")
print("BILAN", "ROUGE" if echecs else "VERT")
sys.exit(int(bool(echecs)))
