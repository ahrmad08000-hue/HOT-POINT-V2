# 02.17 (30/11, session Developpement) : BILAN de l'essai « tirs a la tete » (essai_serveur_dedie.ps1 -Deroule tete).
#   python -I -B Tools\joueur\bilan_tete.py dedie_tete
# Vert si, chez le serveur : les balles visees a la tete sont en majorite jugees TETE (la dispersion de l'arme peut en ecarter), chaque
# balle TETE fait les degats de la table x 1,25 (fusil d'assaut 25 -> 31,25), aucune balle visee au torse n'est jugee TETE, et les balles
# du torse font 10.
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_tete"
racine = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "Saved", "Claude", "TJ1", dossier)


def lire(nom):
    try:
        return open(os.path.join(racine, nom), "rb").read().decode("utf-8", "ignore")
    except OSError:
        return ""


serveur, c1 = lire("journal_dedie.log"), lire("journal_client1.log")
vert = True


def ok(condition, texte):
    global vert
    vert &= bool(condition)
    print("  %-6s %s" % ("VERT" if condition else "ROUGE", texte))


visees = re.findall(r"BALLE (\d+) visee (\w+)", c1)
tirs = re.findall(r"TIR de \S+ \((\w+)\) ACCEPTE : (.*?) ; regard", serveur)
touches = [(arme, r) for arme, r in tirs if r.startswith("touche")]
print("  %d balles visees, %d tirs acceptes par le serveur, %d au but" % (len(visees), len(tirs), len(touches)))
ok(len(visees) == 16 and len(tirs) >= 16, "16 balles tirees et acceptees")
# les tirs du serveur dans l'ordre : les 8 premiers acceptes = tete, les 8 suivants = torse
tete, torse = tirs[:8], tirs[8:16]
def degats(r):
    m = re.search(r"([0-9.]+) de degats", r)
    return float(m.group(1)) if m else None
t_tete = [r for _, r in tete if "TETE" in r]
ok(len(t_tete) >= 6, "visees a la tete (en visee) : %d sur 8 jugees TETE par le serveur" % len(t_tete))
ok(all(degats(r) == 31.25 for r in t_tete), "chaque balle TETE : 31,25 (25 x 1,25) : %s" % [degats(r) for r in t_tete])
ok(not any("TETE" in r for _, r in torse), "visees au torse : aucune jugee TETE")
corps = [degats(r) for _, r in torse if r.startswith("touche")]
ok(corps and all(d == 25.0 for d in corps), "balles au torse : 25 chacune : %s" % corps)
for _, r in tirs[:16]:
    print("    %s" % r.strip())
print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
sys.exit(0 if vert else 1)
