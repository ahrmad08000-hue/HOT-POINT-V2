# 08.10 et 08.35 (04/12, session Developpement) : BILAN de l'essai « vol » (essai_serveur_dedie.ps1 -Deroule vol).
#   python -I -B Tools\joueur\bilan_vol.py dedie_vol
# Vert si : le policier n'a aucune invite sur la voiture garee, ne la prend pas en tenant E, et son tricheur est refuse (camp) ; le voleur
# tricheur (sans tenir E) est refuse (maintien) ; le voleur qui tient E vole la voiture apres le maintien de Joueur.csv (le serveur l'a
# compte) ; la voiture n'est plus garee et son conducteur est le voleur.
import csv
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_vol"
projet = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
racine = os.path.join(projet, "Saved", "Claude", "TJ1", dossier)
duree = float(next(csv.DictReader(open(os.path.join(projet, "Data", "Joueur.csv"), encoding="utf-8")))["duree_vol_voiture_s"])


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


print("--- le serveur (%s) ; maintien du vol : %.1f s" % (racine, duree))
for l in re.findall(r"(?:VOL deroule|TJ1 VOITURE :)[^\r\n]*", serveur):
    print("    " + l[:200])
rel = re.findall(r"VOL t\+([0-9.]+) \| voiture (\S+) : garee (\d), police (\d), au volant (\S+) ; policier : au volant (\d), refus vol (-?\d+) ; voleur : au volant (\d), refus vol (-?\d+)", serveur)
ok(rel, "le serveur ecrit l'etat de la voiture (%d releves)" % len(rel))
ok(rel and rel[0][2] == "1" and rel[0][3] == "0", "une voiture garee civile")
ok(rel and all(r[5] == "0" for r in rel), "le policier n'est jamais au volant")
ok(re.search(r"TJ1 VOITURE : \S+ ne monte pas dans \S+ : un policier ne prend que des voitures de police", serveur), "tricheur policier : refuse (camp)")
ok(re.search(r"TJ1 VOITURE : \S+ ne monte pas dans \S+ : vol sans maintien", serveur), "tricheur voleur sans tenir E : refuse (maintien)")
ok(re.search(r"TJ1 VOITURE : \S+ est au volant de \S+ \(voiture garee : volee\)", serveur), "le voleur vole la voiture")
ok(rel and rel[-1][7] == "1" and rel[-1][2] == "0", "a la fin : voleur au volant, voiture plus garee")
for nom, c in (("client 1", c1), ("client 2", c2)):
    role = re.search(r"MON ROLE : (\w+)", c)
    role = role.group(1) if role else "?"
    ok("FINI" in c, "%s (%s) : sonde finie" % (nom, role))
    if role == "POLICIER":
        vus = re.findall(r"t\+(1[2-9]\.\d) VU moi \S+ : invite voiture '([^']*)'", c)
        ok(vus and all(i == "" for (t, i) in vus), "%s : aucune invite de voiture chez le policier (%d releves)" % (nom, len(vus)))
    if role == "VOLEUR":
        ok("Voler la voiture" in c, "%s : invite « E (maintenir) — Voler la voiture »" % nom)
        # 06/12 : chez le conducteur, la voiture volee reste posee (sans gaz : ni assiette, ni saut, ni vitesse)
        av = re.findall(r"t\+([0-9.]+) VOITURE vue par moi : \S+ assiette (-?[0-9.]+) roulis (-?[0-9.]+) deg, vitesse ([0-9.]+) km/h, z (-?[0-9.]+)", c)
        av = [tuple(map(float, x)) for x in av]
        avant = [x for x in av if 20.0 <= x[0] < 24.0]
        apres = [x for x in av if 28.0 <= x[0] < 33.0]  # avant le gaz de t+33
        z0 = avant[-1][4] if avant else 0.0
        pire = max([max(abs(x[1]), abs(x[2])) for x in apres] or [999])
        saut = max([abs(x[4] - z0) for x in apres] or [999])
        vmax = max([x[3] for x in apres] or [999])
        ok(apres and pire < 3.0 and saut < 20.0 and vmax < 5.0, "%s : au volant, la voiture reste posee chez lui (%d releves : angle %.1f deg, hauteur %.0f cm, %.0f km/h au pire)" % (nom, len(apres), pire, saut, vmax))
        m = re.search(r"AU VOLANT apres ([0-9.]+) s de maintien", c)
        ok(m and duree - 0.2 <= float(m.group(1)) <= duree + 0.8, "%s : volee apres %s s de maintien (table %.1f s)" % (nom, m.group(1) if m else "?", duree))
print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
