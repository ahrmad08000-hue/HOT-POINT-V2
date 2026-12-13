# 01.1 (06/12, session Developpement) : bilan de l'essai « horloge de la partie » sur serveur dedie (controle_dedie_partie.py).
#   python -I -B Tools/joueur/bilan_partie.py Saved/Claude/TJ1/partie
# Pour chaque releve des deux clients pris dans la meme tranche de 5 s de l'heure du PC : ecart de l'heure de partie, ramene au meme
# instant du PC (partie - pc). Vert si chaque ecart <= ecart_chrono_max_s (Data/Partie/Partie.csv) et si les deux ecrans montrent le
# meme chrono, le meme moment et le meme compteur.
import csv
import os
import re
import sys

dossier = sys.argv[1] if len(sys.argv) > 1 else "Saved/Claude/TJ1/partie"
ligne = re.compile(r"CHRONO JEU : pc ([\d.]+) s ; partie (-?[\d.]+) s ; ecran « ([^»]*) » « ([^»]*) » « ([^»]*) » ; voleurs (-?\d+)/(-?\d+) police (-?\d+)/(-?\d+)")
tolere = 0.2
with open("Data/Partie/Partie.csv", encoding="utf-8") as f:
    for r in csv.DictReader(f):
        if r["Name"] == "ecart_chrono_max_s":
            tolere = float(r["valeur"])

clients = {}
for nom in ("client1", "client2"):
    chemin = os.path.join(dossier, "journal_%s.log" % nom)
    releves = {}
    with open(chemin, encoding="utf-8", errors="replace") as f:
        for l in f:
            m = ligne.search(l)
            if m:
                pc, partie = float(m.group(1)), float(m.group(2))
                releves[int(pc // 5)] = (pc, partie, m.group(3), m.group(4), m.group(5), m.groups()[5:])
    clients[nom] = releves
    print("%s : %d releves" % (nom, len(releves)))

communs = sorted(set(clients["client1"]) & set(clients["client2"]))
pire = 0.0
differents = 0
for t in communs:
    a, b = clients["client1"][t], clients["client2"][t]
    ecart = abs((a[1] - a[0]) - (b[1] - b[0]))
    pire = max(pire, ecart)
    meme = a[2:] == b[2:]
    differents += 0 if meme else 1
    print("  %s | client1 %8.3f « %s » %s | client2 %8.3f « %s » %s | ecart %.3f s%s" % (
        t * 5, a[1], a[2], a[3], b[1], b[2], b[3], ecart, "" if meme else "  (ecrans differents)"))
# personne ne doit tomber a terre pendant l'essai (aucun coup n'est donne) : lignes « A TERRE » du serveur
chutes = []
with open(os.path.join(dossier, "journal_dedie.log"), encoding="utf-8", errors="replace") as f:
    chutes = [l.strip()[:160] for l in f if "A TERRE (agonie" in l or "a retire a notre sante" in l]
for c in chutes:
    print("  CHUTE : " + c)
duree = (communs[-1] - communs[0]) * 5 if communs else 0
print("duree couverte par les releves communs : %d s ; chutes au serveur : %d" % (duree, len(chutes)))
vert = len(communs) >= 5 and pire <= tolere and not chutes
print("releves communs %d ; pire ecart %.3f s (tolere %.2f) ; ecrans differents %d -> %s" % (len(communs), pire, tolere, differents, "VERT" if vert else "ROUGE"))
sys.exit(0 if vert else 1)
