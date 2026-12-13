# 08.5 a 08.8 (03/12, session Developpement) : BILAN de l'essai « degats des voitures » (essai_serveur_dedie.ps1 -Deroule degats).
#   python -I -B Tools\joueur\bilan_degats.py dedie_degats
# Vert si le serveur : compte les chocs selon la courbe (40/70/110 km/h -> 30/120/450 points), les balles du policier sur la voiture du
# recherche (5 points chacune), casse le moteur a 0 ; la voiture en panne n'avance plus sous le gaz ; l'epave est refusee au tricheur ; et
# si les deux clients lisent les memes degats visibles que le serveur (vie, etat).
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_degats"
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
for l in re.findall(r"DEGATS VOITURE : [^\r\n]*", serveur):
    print("    " + l)
chocs = [(float(k), float(p)) for (k, p) in re.findall(r"DEGATS VOITURE : \S+ CHOC a ([0-9.]+) km/h contre \S+ : ([0-9.]+) points", serveur)]
ok([p for (k, p) in chocs[:3]] == [30.0, 120.0, 450.0], "chocs a 40, 70, 110 km/h : 30, 120, 450 points : %s" % chocs)
balles = [float(p) for p in re.findall(r"DEGATS VOITURE : \S+ BALLE de \S+ : ([0-9.]+) points", serveur)]
ok(len(balles) >= 5 and all(b == 5.0 for b in balles), "balles du policier sur la voiture du recherche : %d de 5 points" % len(balles))
ok(re.search(r"DEGATS VOITURE : \S+ MOTEUR CASSE", serveur), "moteur casse a 0")
lignes = [(float(t), float(vie), int(vv), int(e), int(c), float(k), cond) for (t, vie, vv, e, c, k, cond) in
          re.findall(r"DEGATS t\+([0-9.]+) \| \S+ : vie ([0-9.]+), visibles \d+ \d+ \d+ \d+ vie (\d+) etat (\d+), turbo coupe \d, moteur casse (\d), vitesse ([0-9.]+) km/h, conducteur (\S+)", serveur)]
roule = [k for (t, vie, vv, e, c, k, cond) in lignes if 31.0 <= t <= 34.0]
ok(roule and max(roule) >= 3.0, "avant la panne, le gaz fait avancer (%.1f km/h au plus)" % (max(roule) if roule else -1))
# en panne, gaz tenu de t+40 a t+43 : la voiture roule sur sa lancee (B7) mais ne reprend jamais de vitesse, et finit arretee
panne = [k for (t, vie, vv, e, c, k, cond) in lignes if 40.0 <= t <= 44.5]
ok(panne and all(b <= a + 0.5 for a, b in zip(panne, panne[1:])) and panne[-1] <= 1.0,
   "en panne, gaz tenu 3 s : jamais plus vite, puis arretee : %s km/h" % [round(x, 1) for x in panne])
ok(re.search(r"ne monte pas dans \S+ : moteur casse", serveur), "tricheur : montee dans l'epave refusee par le serveur")
fin_serveur = [(vv, e) for (t, vie, vv, e, c, k, cond) in lignes if t >= 46.0]
for nom, c in (("client 1", c1), ("client 2", c2)):
    vus = re.findall(r"t\+([0-9.]+) VU voiture \S+ : visibles '(\d+) (\d+) (\d+) (\d+) (\d+) (\d+) (\d+) (\d+)'", c)
    fin = [(int(x[5]), int(x[6])) for x in vus if float(x[0]) >= 46.0]
    ok(fin and fin_serveur and fin[-1] == fin_serveur[-1], "%s : degats visibles a la fin = serveur (vie, etat) : %s / %s" % (nom, fin[-1:] , fin_serveur[-1:]))
    milieu = set(int(x[5]) for x in vus if 30.0 <= float(x[0]) <= 36.0)
    ok(milieu and all(0 < m < 255 for m in milieu), "%s : vie visible entre deux (abimee) : %s" % (nom, sorted(milieu)))
    ok("FINI" in c, "%s : sonde finie" % nom)
print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
