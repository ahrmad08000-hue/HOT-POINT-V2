# 02.16 (30/11, session Developpement) : BILAN de l'essai « soins du joueur du pack » (essai_serveur_dedie.ps1 -Deroule soins).
#   python -I -B Tools\joueur\bilan_soins.py dedie_soins
# Vert si, chez le serveur (qui decide de tout) :
#   - H sante pleine : REFUSE (« sante pleine ») ; reserve vide : REFUSE (« aucun soin ») ;
#   - auto-injecteur FINI apres 3 s (a 0,3 s pres, +35) ; pansement FINI apres 2 s (+15) ;
#   - le soin commence avant la balle est COUPE (TOUCHE), sans rien rendre ;
#   - en tout : 3 soins finis (auto-injecteur, pansement, pansement) et pas plus (reserve du voleur : 2 pansements, 1 auto-injecteur) ;
# et chez les deux clients : la sante du client 1 vue d'ici suit celle du serveur ; pendant le soin, l'allure baisse (marche).
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_soins"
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


print("--- serveur")
lignes = re.findall(r"SOINS : (\S+) (REFUSE \([^)]*\)|commence \S+|: \S+ COUPE \(\S+\)|: \S+ FINI apres [0-9.]+ s \([^)]*\))", serveur)
for l in lignes:
    print("    %s %s" % l)
qui = re.search(r"TJ1 RESEAU client1 : DEPART : mon pion = (\S+)", c1)
refus = [l for l in lignes if l[1].startswith("REFUSE")]
ok(any("pleine" in l[1] for l in refus), "sante pleine : refuse")
ok(any("aucun soin" in l[1] for l in refus), "reserve vide : refuse")
fins = re.findall(r"SOINS : \S+ : (\S+) FINI apres ([0-9.]+) s \(\+([0-9]+), sante ([0-9]+)\)", serveur)
auto = [f for f in fins if f[0] == "AUTOINJECTEUR"]
pans = [f for f in fins if f[0] == "PANSEMENT"]
ok(len(auto) == 1 and abs(float(auto[0][1]) - 3.0) <= 0.3 and auto[0][2] == "35", "auto-injecteur : 3 s, +35 (%s)" % auto)
ok(len(pans) == 2 and all(abs(float(p[1]) - 2.0) <= 0.3 for p in pans), "pansements : 2 s chacun (%s)" % pans)
ok(len(fins) == 3, "3 soins finis en tout (reserve du voleur : 2 pansements, 1 auto-injecteur) : %d" % len(fins))
ok(re.search(r"SOINS : \S+ : \S+ COUPE \(TOUCHE\)", serveur), "le soin pris sous une balle est coupe (TOUCHE)")

print("--- clients")
for nom, texte, qui in (("client 1 (se soigne)", c1, "MOI"), ("client 2", c2, "L'AUTRE")):
    vus = [float(x) for x in re.findall(r"RELEVE %s \S+ : sante ([0-9.]+) ;" % re.escape(qui), texte)]
    ok(vus and max(vus) >= 99.0 and 50.0 in vus, "%s : sante du client 1 vue d'ici : %s" % (nom, sorted(set(int(v) for v in vus))))
    ok("FINI" in texte, "%s : sonde finie" % nom)
sans = [float(x) for x in re.findall(r"ALLURE SANS SOIN : ([0-9]+) cm/s", c1)]
avec = [float(x) for x in re.findall(r"ALLURE PENDANT LE SOIN : ([0-9]+) cm/s", c1)]
ok(sans and avec and max(avec) < 0.75 * max(sans), "allure pendant le soin (marche) : %s cm/s contre %s sans soin" % (avec, sans))

print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
sys.exit(0 if vert else 1)
