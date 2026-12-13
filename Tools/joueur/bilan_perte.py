# 02.22 (04/12, session Developpement) : BILAN de l'essai « perte » (essai_serveur_dedie.ps1 -Deroule perte).
#   python -I -B Tools\joueur\bilan_perte.py dedie_perte
# Vert si (regle du createur, B4 / M1) : le voleur tue perd tout ce qu'il porte (munitions, gilet, sac : au sol avec ses 800 $), garde sa
# poche sure, revient avec le kit de base (crochets, soins, munitions pleines, sans gilet) ; arrete : 100 % saisi (rien au sol, rien garde),
# poche sure gardee, kit de base ; le policier tue ne perd rien (armoire : gilet de service, munitions pleines) ; le contenu n'arrive qu'au
# proprietaire.
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_perte"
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
for l in re.findall(r"(?:PERTE deroule|PERD CE QU'IL PORTE|ARRESTATION CONFIRMEE|REVIENT|saisi)[^\r\n]*", serveur):
    print("    " + l[:220])
porte = r"palier (\d) taille (\d) argent (\d+) pansements (\d+) crochets (\d+) butin (\d+) ; balles (\d+) ; gilet (\S+) ; poche (\S+) ; mort (\d)"
motif = r"PERTE t\+([0-9.]+) \| voleur " + porte + r" \| policier " + porte + r" \| sacs au sol (\d+) \((\d+) \$\)"


def lot(m, d):
    return dict(argent=int(m[d + 2]), pans=int(m[d + 3]), croch=int(m[d + 4]), butin=int(m[d + 5]), balles=int(m[d + 6]), gilet=m[d + 7], poche=m[d + 8], mort=int(m[d + 9]))


rel = []
for m in re.findall(motif, serveur):
    rel.append(dict(t=float(m[0]), v=lot(m, 1), p=lot(m, 11), sols=int(m[21]), sols_argent=int(m[22])))
ok(len(rel) > 30, "le serveur ecrit ce que chacun porte (%d releves)" % len(rel))


def a(t0, t1):
    return [r for r in rel if t0 <= r["t"] < t1]


if rel:
    avant = a(9, 13)
    ok(avant and all(r["v"]["argent"] == 800 and r["v"]["butin"] > 0 and r["v"]["gilet"] == "GILET_CIVIL_2" and r["v"]["poche"] == "BADGE" for r in avant),
       "avant : le voleur porte 800 $, un lingot, un gilet et le BADGE en poche sure")
    plein = avant[0]["v"]["balles"] if avant else 0
    ok(plein > 0, "avant : %d balles" % plein)
    mort = a(37, 40)
    ok(mort and all(r["v"]["argent"] == 0 and r["v"]["butin"] == 0 for r in mort), "mort : plus d'argent ni de butin sur lui")
    ok(mort and all(r["v"]["gilet"] == "None" for r in mort), "mort : gilet perdu")
    ok(mort and all(r["v"]["poche"] == "BADGE" for r in mort), "mort : poche sure gardee (BADGE)")
    ok(mort and all(r["v"]["croch"] == 1 and r["v"]["pans"] == 2 for r in mort), "mort : revenu avec le kit de base (1 crochets, 2 pansements) : %s" % ([(r["v"]["croch"], r["v"]["pans"]) for r in mort[:1]]))
    ok(mort and all(r["v"]["balles"] == plein for r in mort), "mort : munitions du kit de base, pleines (%s)" % [r["v"]["balles"] for r in mort[:1]])
    ok(mort and all(r["sols"] >= 1 and r["sols_argent"] >= 800 for r in mort), "mort : son sac au sol avec les 800 $")
    arr = a(68, 70)
    ok(arr and all(r["v"]["argent"] == 0 and r["v"]["gilet"] == "None" and r["v"]["poche"] == "BADGE" for r in arr), "arrestation : tout saisi (argent 0, gilet perdu), poche sure gardee")
    ok(arr and all(r["sols_argent"] == mort[-1]["sols_argent"] for r in arr) if mort else False, "arrestation : rien au sol de plus (saisi, pas lache)")
    ok(arr and all(r["v"]["croch"] == 1 and r["v"]["pans"] == 2 and r["v"]["balles"] == plein for r in arr), "arrestation : kit de base au retour")
    ok(re.search(r"100 % du butin saisi|ARRESTATION_SAISI|ARRESTATION CONFIRMEE", serveur), "arrestation confirmee par le serveur")
    pol = a(84, 87)
    ok(any(r["p"]["mort"] == 1 for r in a(71, 80)), "le policier meurt a t+71")
    ok(pol and all(r["p"]["gilet"] == "GILET_SERVICE" and r["p"]["balles"] > 0 for r in pol), "policier revenu : armoire (gilet de service, munitions)")
for nom, c in (("client 1", c1), ("client 2", c2)):
    role = re.search(r"MON ROLE : (\w+)", c)
    role = role.group(1) if role else "?"
    ok("FINI" in c, "%s (%s) : sonde finie" % (nom, role))
    if role == "VOLEUR":
        ok(re.search(r"VU moi \S+ : palier \d taille \d argent 800", c), "%s : le voleur voit ses 800 $" % nom)
        ok(re.search(r"t\+3[7-9]\.\d VU moi \S+ : palier \d taille 0 argent 0 pansements 2 crochets 1", c), "%s : revenu, il voit son kit de base" % nom)
    if role == "POLICIER":
        vu = re.findall(r"l'autre \S+ : palier \d taille \d argent (\d+)", c)
        ok(vu and all(int(x) == 0 for x in vu), "%s : le contenu du voleur ne lui arrive pas" % nom)
print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
