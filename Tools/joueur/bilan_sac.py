# 05.3 et 05.5 (04/12, session Developpement) : BILAN de l'essai « sac » (essai_serveur_dedie.ps1 -Deroule sac).
#   python -I -B Tools\joueur\bilan_sac.py dedie_sac
# Vert si : chaque joueur du pack a notre sac, avec le kit de son camp et ses soins de depart ; le palier suit la charge (leger, lourd,
# tres lourd) et la vitesse du voleur reste sous la borne du palier ; tres lourd : ni course ni saut ; le butin pose part du sac ; le
# serveur refuse la pose du policier et les demandes repetees du tricheur ; le contenu n'arrive qu'a son proprietaire (l'autre client voit
# la taille du butin, pas l'argent).
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_sac"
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
for l in re.findall(r"(?:SAC deroule|Sac : G refus)[^\r\n]*", serveur):
    print("    " + l)
motif = (r"SAC t\+([0-9.]+) \| \S+ \((voleur|policier)\) : palier (\d) taille (\d) argent (\d+) pansements (\d+) crochets (\d+) butin (\d+) ; "
         r"recherche (\d) ; vitesse ([0-9.]+) cm/s ; peut courir (\d) ; saut (\d) ; pas bornes (-?\d+)")
rel = [dict(t=float(m[0]), qui=m[1], palier=int(m[2]), taille=int(m[3]), argent=int(m[4]), pans=int(m[5]), croch=int(m[6]), butin=int(m[7]),
            rech=int(m[8]), v=float(m[9]), course=int(m[10]), saut=int(m[11]), bornes=int(m[12])) for m in re.findall(motif, serveur)]
vol = [r for r in rel if r["qui"] == "voleur"]
pol = [r for r in rel if r["qui"] == "policier"]
ok(vol and pol, "le serveur ecrit le sac des deux joueurs (%d et %d releves)" % (len(vol), len(pol)))
if vol and pol:
    ok(vol[0]["croch"] == 1 and vol[0]["pans"] == 2, "voleur : kit (1 crochets, 2 pansements) : %d, %d" % (vol[0]["croch"], vol[0]["pans"]))
    ok(pol[0]["pans"] == 4 and pol[0]["croch"] == 0, "policier : soins de son camp (4 pansements), pas de crochets : %d, %d" % (pol[0]["pans"], pol[0]["croch"]))
    leger = [r for r in vol if 14.0 <= r["t"] < 22.0]
    ok(leger and all(r["palier"] == 0 and r["taille"] > 0 for r in leger), "300 $ : palier leger, sac de butin visible")
    lourd = [r for r in vol if 24.0 <= r["t"] < 34.0]
    ok(lourd and all(r["palier"] == 2 for r in lourd), "3 000 $ + 2 lingots : palier lourd")
    tres = [r for r in vol if 36.0 <= r["t"] < 46.0]
    ok(tres and all(r["palier"] == 3 and r["course"] == 0 and r["saut"] == 0 for r in tres), "+ 2 lingots : tres lourd, ni course ni saut")
    v0 = max([r["v"] for r in leger] or [0])
    v2 = max([r["v"] for r in lourd] or [0])
    v3 = max([r["v"] for r in tres] or [0])
    ok(v0 > 300, "leger : il marche vraiment (%.0f cm/s au plus)" % v0)
    ok(0 < v2 <= 500 * 0.92 + 5, "lourd : %.0f cm/s au plus (borne 460)" % v2)
    ok(0 < v3 <= 500 * 0.8 + 5, "tres lourd : %.0f cm/s au plus (borne 400)" % v3)
    ok(max(r["bornes"] for r in vol) > 0, "le serveur a borne des pas (%d)" % max(r["bornes"] for r in vol))
    apres = [r for r in vol if r["t"] >= 49.0]
    ok(apres and all(r["taille"] == 0 and r["butin"] == 0 and r["croch"] == 1 for r in apres), "butin pose : plus de butin sur lui, le kit reste")
    ok(re.search(r"Sac : G refus\S* pour \S+ : policier", serveur), "tricheur : le policier ne pose rien (refuse)")
    ok(re.search(r"Sac : G refus\S* pour \S+ : (?:trop t\S+t|aucun butin|un sac d\S+j\S+ pos\S+)", serveur), "tricheur : demandes repetees refusees")
for nom, c in (("client 1", c1), ("client 2", c2)):
    role = re.search(r"MON ROLE : (\w+)", c)
    role = role.group(1) if role else "?"
    ok("FINI" in c, "%s (%s) : sonde finie" % (nom, role))
    if role == "VOLEUR":
        ok(re.search(r"VU moi \S+ : palier \d taille [1-4] argent [1-9]", c), "%s : le voleur voit son argent et son butin" % nom)
    if role == "POLICIER":
        vu = re.findall(r"l'autre \S+ : palier (\d) taille (\d) argent (\d+)", c)
        ok([1 for (p, t, a) in vu if int(t) > 0], "%s : le policier voit le sac de butin du voleur (taille)" % nom)
        ok(vu and all(int(a) == 0 for (p, t, a) in vu), "%s : le contenu ne lui arrive pas (argent 0 chez lui)" % nom)
print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
