# 02.6 a 02.9 (30/11 soir, session Developpement) : BILAN de l'essai « a terre » (essai_serveur_dedie.ps1 -Deroule aterre).
#   python -I -B Tools\joueur\bilan_aterre.py dedie_aterre
# Vert si, au journal du serveur : a terre ; il rampe a la borne (30 cm/s sur le ventre, jamais plus de 35) ; son tir REFUSE ; abandon
# tricheur trop tot REFUSE ; releve coupee a la touche lachee puis REUSSIE a 5 s (50 de sante) ; releve par l'ennemi (tricheur) REFUSEE ;
# abandon pres du policier REFUSE ; abandon loin REUSSI : mort (cause abandon), cache, puis retour ; et, vu des DEUX clients : la chute
# et le ramper joues (gestes 1 et 3), le corps laisse a la mort, la victime de nouveau debout ; les invites chez la victime et le sauveteur.
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_aterre"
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
m = re.search(r"ATERRE deroule : (\S+) VICTIME et (\S+) SAUVETEUR", serveur)
ok(m, "roles : %s" % (m.group(0) if m else "absents"))
vic, sau = (m.group(1), m.group(2)) if m else ("?", "?")
ok(re.search(r"1re fois : le serveur met \S+ A TERRE \(a terre", serveur), "1re mise a terre")
# a terre, le tir est bloque chez le joueur (etiquette de la base) et refuse par le serveur s'il arrivait quand meme
acceptes = re.findall(r"TIR de %s \(\S+\) ACCEPTE" % re.escape(vic), serveur)
ok(not acceptes, "aucun tir de la victime accepte (%d ; refuses au serveur : %d)" % (len(acceptes), len(re.findall(r"TIR de %s REFUSE : tireur a terre" % re.escape(vic), serveur))))
ok(re.search(r"ATERRE : abandon de %s REFUSE : trop tot" % re.escape(vic), serveur), "abandon tricheur trop tot : refuse")
# le ramper : la place de la victime entre t+17 et t+21,5 (journal du serveur, toutes les 0,5 s)
places = [(float(t), float(x), float(y), float(v), float(b)) for t, x, y, v, b in
          re.findall(r"ATERRE t\+([0-9.]+) \| victime \S+ : place \((-?[0-9.]+) ; (-?[0-9.]+)\), vitesse ([0-9.]+) cm/s, borne (-?[0-9.]+)", serveur)]
ramper = [p for p in places if 17.0 <= p[0] <= 21.6]
if len(ramper) >= 2:
    a, b = ramper[0], ramper[-1]
    v = ((b[1] - a[1]) ** 2 + (b[2] - a[2]) ** 2) ** 0.5 / max(0.1, b[0] - a[0])
    vmax = max(p[3] for p in ramper)
    ok(20.0 <= v <= 33.0 and vmax <= 35.0, "ramper : %.1f cm/s en moyenne (t+%.1f a t+%.1f), %.0f au plus, borne %s" % (v, a[0], b[0], vmax, sorted(set(p[4] for p in ramper))))
else:
    ok(False, "ramper : places absentes")
chute = [p for p in places if 14.0 <= p[0] <= 14.6]
ok(any(p[4] == 0.0 for p in chute) or not chute, "pendant la chute : borne 0 (%s)" % [p[4] for p in chute])
coupee = re.search(r"ATERRE : releve de %s par %s COUPEE apres ([0-9.]+) s : touche relachee" % (re.escape(vic), re.escape(sau)), serveur)
ok(coupee and 1.5 <= float(coupee.group(1)) <= 2.6, "releve coupee a la touche lachee : %s" % (coupee.group(1) + " s" if coupee else "absente"))
reussie = re.search(r"ATERRE : releve de %s par %s REUSSIE apres ([0-9.]+) s : sante ([0-9.]+)" % (re.escape(vic), re.escape(sau)), serveur)
ok(reussie and 4.95 <= float(reussie.group(1)) <= 5.3 and reussie.group(2) == "50", "releve reussie : %s" % (reussie.group(0) if reussie else "absente"))
ok(re.search(r"2e fois : le serveur met \S+ A TERRE \(a terre", serveur), "2e mise a terre (le sauveteur devenu policier)")
ok(re.search(r"ATERRE : releve de %s par %s REFUSEE : la cible n'est pas du meme camp" % (re.escape(vic), re.escape(sau)), serveur), "releve par l'ennemi (tricheur) : refusee")
ok(re.search(r"ATERRE : abandon de %s REFUSE : un policier a" % re.escape(vic), serveur), "abandon pres du policier (tricheur) : refuse")
ab = re.search(r"ATERRE : abandon de %s REUSSI : mort apres ([0-9.]+) s" % re.escape(vic), serveur)
ok(ab and 2.95 <= float(ab.group(1)) <= 3.3, "abandon loin du policier : %s" % (ab.group(0) if ab else "absent"))
ok(re.search(r"TJ1 VIE : %s MORT \(abandon\)" % re.escape(vic), serveur), "mort comptee avec la cause « abandon »")
ok(re.search(r"TJ1 VIE : %s REVIENT (?:au depart|au point des regles de partie) : notre sante 100" % re.escape(vic), serveur), "retour apres la mort")
caches = [int(c) for c in re.findall(r"ATERRE t\+[0-9.]+ \| victime \S+ : .*?, cache (\d)", serveur)]
ok(1 in caches and caches[-1] == 0, "mort : cachee pour tous, puis visible au retour")
ok("MORT DE LA BASE" not in serveur, "jamais de mort de la base")

for nom, c in (("client1", c1), ("client2", c2)):
    role = re.search(r"MON ROLE : (\w+)", c)
    role = role.group(1) if role else "?"
    print("--- %s (%s)" % (nom, role))
    ok("TJ1 RESEAU %s : FINI" % nom in c and "TJ1 RESEAU %s : ABANDON" % nom not in c, "mesure terminee")
    vus = re.findall(r"t\+([0-9.]+) VU victime \S+ : place \([^)]*\) ; etat (\S+) ; sante (\S+) ; geste '(\d+) ([^']*)' ; borne (\S+) ; pas bornes \S+ ; corps (\w+) ; cachee (\w+) ; camp moi (\S+) ; invite chez moi '([^']*)'", c)
    ok(vus, "releves de la victime : %d" % len(vus))
    ok(any(g == "1" for _, _, _, g, _, _, _, _, _, _ in vus), "la chute est jouee (geste 1 : %s)" % sorted(set(a for _, _, _, g, a, _, _, _, _, _ in vus if g == "1")))
    ok(any(g == "3" for _, _, _, g, _, _, _, _, _, _ in vus), "le ramper est joue (geste 3 : %s)" % sorted(set(a for _, _, _, g, a, _, _, _, _, _ in vus if g == "3")))
    ok(any(co == "True" for _, _, _, _, _, _, co, _, _, _ in vus), "le corps laisse a la mort est vu")
    ok(vus and float(vus[-1][0]) >= 96 and vus[-1][1] == "0" and float(vus[-1][2]) == 100
       and vus[-1][7] == "False", "a la fin : la victime debout, visible et a 100 de sante")
    invites = set(i for *_, i in vus if i)
    if role == "VICTIME":
        ok(any(i.startswith("À TERRE") for i in invites), "bandeau a terre : %s" % next((i for i in invites if i.startswith("À TERRE")), "absent"))
        ok(any("X (maintenir) : abandonner" in i for i in invites), "invite d'abandon quand c'est permis")
        ok("HORS DE COMBAT" in invites, "« HORS DE COMBAT » a la mort")
        ok(any(i.startswith("Un allié te relève") for i in invites), "« Un allie te releve » pendant la releve")
    elif role == "SAUVETEUR":
        ok(any(i.startswith("E (maintenir) — Relever") for i in invites), "invite de releve chez le sauveteur")
    ok(len(re.findall(r"CAPTURE", c)) > 0, "captures : %d" % len(re.findall(r"CAPTURE", c)))

print("ESSAI A TERRE : %s" % ("VERT" if vert else "ROUGE"))
