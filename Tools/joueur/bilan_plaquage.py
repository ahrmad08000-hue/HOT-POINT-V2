# 02.11 (04/12, session Developpement) : BILAN de l'essai « plaquage » (essai_serveur_dedie.ps1 -Deroule plaquage).
#   python -I -B Tools\joueur\bilan_plaquage.py dedie_plaquage
# Vert si : le serveur plaque le voleur recherche au contact (2 fois) ; plaque, il ne bouge pas ; il se releve a 10 s (+/- 1) ; le serveur
# refuse le tricheur (de trop loin, par un voleur, pendant le plaquage, pendant la protection) ; menotte depuis le 2e plaquage ; les deux
# clients voient le plaquage ; le policier a vu « E — Plaquer », le voleur « PLAQUE ».
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_plaquage"
racine = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "Saved", "Claude", "TJ1", dossier)


def lire(nom):
    try:
        return open(os.path.join(racine, nom), "rb").read().decode("utf-8", "ignore")
    except OSError:
        return ""


serveur, c1, c2 = lire("journal_dedie.log"), lire("journal_client1.log"), lire("journal_client2.log")
vert = True


def ok(condition, texte):
    global vert
    vert &= bool(condition)
    print("  %-6s %s" % ("VERT" if condition else "ROUGE", texte))


print("--- le serveur (%s)" % racine)
for l in re.findall(r"(?:PLAQUAGE deroule|ATERRE : plaquage|ATERRE : menottes)[^\r\n]*", serveur):
    print("    " + l)
rel = [dict(t=float(m[0]), arr=int(m[1]), prot=int(m[2]), v=float(m[3]), d=float(m[4]), ok=int(m[5]), non=int(m[6])) for m in re.findall(
    r"PLAQUAGE t\+([0-9.]+) \| victime \S+ : arrestation (-?\d+), protege (\d), vitesse ([0-9.]+), distance ([0-9.]+) ; policier : plaquages (-?\d+) reussis (-?\d+) refuses", serveur)]
ok(rel, "le serveur ecrit l'etat de la victime (%d releves)" % len(rel))
reussis = re.findall(r"ATERRE : plaquage de \S+ par \S+ REUSSI \(([0-9]+) cm", serveur)
ok(len(reussis) >= 2, "plaquages reussis : %d (a %s cm)" % (len(reussis), ", ".join(reussis)))
ok(all(int(d) <= 200 for d in reussis), "chaque plaquage au contact (<= 150 cm + 50 de marge)")
refus = re.findall(r"ATERRE : plaquage de \S+ par \S+ REFUSE : ([^\r\n]*)", serveur)
for motif, texte in (("trop loin", "tricheur : de trop loin"), ("pas un policier", "tricheur : par un voleur"),
                     ("pas debout", "tricheur : pendant le plaquage"), ("protegee", "tricheur : pendant la protection")):
    ok(any(motif in r for r in refus), "%s : refuse" % texte)
plaque = [r for r in rel if r["arr"] == 1]
ok(plaque and max(r["v"] for r in plaque) < 10.0, "plaque : immobile (%.0f cm/s au plus)" % max([r["v"] for r in plaque] or [-1]))
# duree du 1er plaquage, lue sur les releves du serveur
debut = next((r["t"] for r in rel if r["arr"] == 1), None)
fin = next((r["t"] for r in rel if debut is not None and r["t"] > debut and r["arr"] == 0), None)
ok(debut is not None and fin is not None and 9.0 <= fin - debut <= 11.0, "releve apres 10 s (mesure %.1f s, a 0,5 s pres)" % ((fin - debut) if fin and debut else -1))
apres = [r for r in rel if fin is not None and fin <= r["t"] < fin + 4.0]
ok(apres and all(r["prot"] == 1 for r in apres), "releve : protege")
ok(any(r["arr"] == 2 for r in rel), "menotte depuis le 2e plaquage")
for nom, c in (("client 1", c1), ("client 2", c2)):
    role = re.search(r"MON ROLE : (\w+)", c)
    role = role.group(1) if role else "?"
    ok("FINI" in c, "%s (%s) : sonde finie" % (nom, role))
    ok(re.search(r"la victime est PLAQUEE \(2e fois\)", c), "%s : voit les deux plaquages" % nom)
    if role == "POLICIER":
        ok("E — Plaquer" in c, "%s : invite « E — Plaquer »" % nom)
    if role == "VOLEUR":
        ok("PLAQUÉ" in c, "%s : bandeau « PLAQUÉ »" % nom)
print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
