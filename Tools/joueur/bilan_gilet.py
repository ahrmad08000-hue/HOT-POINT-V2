# 02.5 (30/11, session Developpement) : BILAN de l'essai « prise du gilet de police » (essai_serveur_dedie.ps1 -Deroule gilet).
#   python -I -B Tools\joueur\bilan_gilet.py dedie_gilet
# Vert si :
#   - le serveur a fait un policier (gilet de service) et un voleur ;
#   - le policier n'a aucune invite et sa demande (envoyee par lui-meme) est REFUSEE : « pas un voleur » ;
#   - le voleur tricheur est REFUSE sur un policier debout (« pas a terre ») et de loin (« trop loin ») ;
#   - E tenue 2 s puis lachee : prise COUPEE, rien donne ; E tenue jusqu'au bout : REUSSIE apres 4 s (a 0,3 s pres), compte par le serveur ;
#   - apres : le voleur porte GILET_POLICE_RECUP (bouclier 50) et le policier plus aucun gilet, vus par les deux clients.
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_gilet"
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
m = re.search(r"GILET deroule : (\S+) POLICIER \(gilet de service (\w+)\), (\S+) VOLEUR", serveur)
ok(m and m.group(2) == "mis", "camps poses : %s" % (m.group(0) if m else "absent"))
flic, voleur = (m.group(1), m.group(3)) if m else ("?", "?")
ok(re.search(r"le serveur met le voleur \S+ A TERRE \(a terre\)", serveur), "voleur mis a terre par le serveur")
refus = re.findall(r"GILET : prise de (\S+) sur (\S+) REFUSEE : ([^\n]*)", serveur)
for r in refus:
    print("    refus : %s sur %s : %s" % (r[0], r[1], r[2].strip()))
ok(any(r[0] == flic and "pas un voleur" in r[2] for r in refus), "policier : demande refusee (pas un voleur)")
ok(any(r[0] == voleur and "pas a terre" in r[2] for r in refus), "voleur tricheur sur un policier debout : refuse")
ok(any(r[0] == voleur and "trop loin" in r[2] for r in refus), "voleur tricheur de loin : refuse")
coupees = re.findall(r"GILET : prise de %s sur %s COUPEE apres ([0-9.]+) s : ([^\n]*)" % (re.escape(voleur), re.escape(flic)), serveur)
ok(any("relachee" in c[1] and float(c[0]) < 3.5 for c in coupees), "E lachee avant la fin : prise coupee (%s)" % "; ".join("%s s, %s" % (c[0], c[1].strip()) for c in coupees))
reussie = re.findall(r"GILET : prise de %s sur %s REUSSIE apres ([0-9.]+) s : ([^\n]*)" % (re.escape(voleur), re.escape(flic)), serveur)
ok(len(reussie) == 1 and abs(float(reussie[0][0]) - 4.0) <= 0.3, "une seule prise reussie, apres %s s (4 s attendues)" % (reussie[0][0] if reussie else "-"))
ok(reussie and "GILET_POLICE_RECUP (50)" in reussie[0][1], "voleur : gilet de police recupere, 50 (%s)" % (reussie[0][1].strip() if reussie else "-"))
ok(not re.search(r"GILET : prise de %s \S+ REUSSIE" % re.escape(flic), serveur), "aucune prise reussie par le policier")
avant = serveur.split("REUSSIE")[0] if reussie else serveur
ok("COUPEE" in avant and avant.count("REUSSIE") == 0, "rien de donne avant la prise complete")

for nom, texte in (("client 1", c1), ("client 2", c2)):
    print("--- %s" % nom)
    role = re.search(r"MON ROLE : (\w+)", texte)
    ok(role, "role : %s" % (role.group(1) if role else "absent"))
    vu = re.search(r"GILET PRIS VU : voleur '([^']*)', policier '([^']*)'", texte)
    ok(vu and vu.group(1) == "GILET_POLICE_RECUP" and vu.group(2) == "", "apres la prise, vu d'ici : %s" % (vu.group(0) if vu else "jamais vu"))
    if role and role.group(1) == "POLICIER":
        inv = re.search(r"POLICIER : invite chez moi : ([^\n]*)", texte)
        ok(inv and "AUCUNE" in inv.group(1), "policier : aucune invite devant le voleur a terre (%s)" % (inv.group(1).strip() if inv else "-"))
    if role and role.group(1) == "VOLEUR":
        inv = re.search(r"VOLEUR : a \d+ cm du policier a terre ; invite : ([^\n]*)", texte)
        ok(inv and "Prendre le gilet" in inv.group(1), "voleur : invite affichee (%s)" % (inv.group(1).strip() if inv else "-"))
        bou = re.findall(r"RELEVE MOI \S+ : camp 2 ; [^\n]*gilet 'GILET_POLICE_RECUP' ; bouclier ([0-9.]+)", texte)
        ok(bou and float(bou[-1]) == 50.0, "voleur : bouclier 50 vu chez lui (%s)" % (bou[-1] if bou else "-"))
    ok("FINI" in texte, "sonde finie")

print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
sys.exit(0 if vert else 1)
