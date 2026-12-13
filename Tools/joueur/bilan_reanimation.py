# 02.30 (10/12, session Aligner Data) : BILAN de l'essai « reanimation » (essai_serveur_dedie.ps1 -Deroule reanimation).
#   python -I -B Tools/joueur/bilan_reanimation.py dedie_reanimation
# Vert si (GD 9 bis) : le voleur tue (une seule vie) attend une reanimation et regarde l'autre voleur ; le vivant tient E chez le medecin :
# la demande part de son ecran, le serveur commence ; 10 de degats la coupent sans rien payer ; reprise, 15 s plus tard il est reanime :
# 750 $ payes, prix suivant 1 500 $, le mort revient a cote du medecin, en jeu, sante 50, chaleur 0 ; sa vue revient a son personnage.
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_reanimation"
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
for l in re.findall(r"(?:REANIMATION deroule|Réanimation :|Réapparition :|Vies :|REVIENT)[^\r\n]*", serveur):
    print("    " + l[:220])
motif = (r"REANIMATION t\+([0-9.]+) \| payeur etat (-?\d+) argent (-?\d+) en_cours (\d) \| mort etat (-?\d+) vies (-?\d+) sante (-?[0-9.]+) "
         r"agonie (\d) chaleur (-?[0-9.]+) prix (-?\d+) \| distance ([0-9.]+)")
rel = [dict(t=float(m[0]), petat=int(m[1]), argent=int(m[2]), cours=int(m[3]), metat=int(m[4]), vies=int(m[5]), sante=float(m[6]),
            agonie=int(m[7]), chaleur=float(m[8]), prix=int(m[9]), dist=float(m[10])) for m in re.findall(motif, serveur)]
ok(len(rel) > 40, "le serveur ecrit l'etat chaque seconde (%d releves)" % len(rel))
EN_JEU, ATTENTE = 0, 5


def a(t0, t1):
    return [r for r in rel if t0 <= r["t"] < t1]


if rel:
    avant = a(8, 13)
    ok(avant and all(r["argent"] == 1000 and r["metat"] == EN_JEU for r in avant), "avant : deux voleurs en jeu, le payeur porte 1 000 $")
    attente = a(17, 30)
    ok(attente and all(r["metat"] == ATTENTE and r["vies"] == 0 for r in attente), "mort : sa seule vie perdue, en attente de reanimation")
    ok(attente and all(r["prix"] == 750 for r in attente), "prix de la 1re reanimation : 750 $")
    en_cours = [r for r in rel if r["cours"] == 1]
    ok(len(en_cours) >= 12, "le serveur tient une reanimation en cours (%d s vues)" % len(en_cours))
    apres = [r for r in rel if r["metat"] == EN_JEU and r["t"] > 30]
    ok(apres, "le mort revient en jeu")
    if apres:
        r = apres[0]
        print("    premier releve apres : %s" % r)
        ok(r["argent"] == 250, "750 $ payes a la fin (reste %d $)" % r["argent"])
        ok(r["prix"] == 1500, "le prix suivant double : %d $" % r["prix"])
        # (« agonie » = la regle de l'agonie s'applique a ce personnage, 1 pour tous ; debout = sante > 0)
        ok(abs(r["sante"] - 50.0) < 0.5, "reanime debout a 50 de sante (%.0f)" % r["sante"])
        ok(r["chaleur"] == 0.0, "chaleur a 0")
        ok(r["dist"] < 400.0, "revenu a cote du medecin et du payeur (%.0f cm)" % r["dist"])
    coupe = [r for r in a(26, 32) if r["argent"] == 1000]
    ok(coupe, "rien paye pendant la coupure")

ok(len(re.findall(r"Réanimation : \S+ commence à réanimer", serveur)) >= 2, "deux debuts de reanimation (avant et apres la coupure)")
ok(re.search(r"Réanimation : \S+ coupée \(payeur touché\)", serveur), "coupee par les 10 de degats, rien paye")
ok(re.search(r"Réanimation : \S+ réanime \S+ chez \S+ pour 750 \$", serveur), "reussie pour 750 $, lieu ferme")
ok(re.search(r"Réapparition : \S+ .*réanimé chez le médecin", serveur), "retour par la reapparition des regles, sur place")
ok(re.search(r"REVIENT au point des regles de partie : notre sante 50", serveur), "le personnage remis sur pied a 50")

print("--- les clients")
for nom, c in (("client1", c1), ("client2", c2)):
    for l in re.findall(r"(?:REANIMATION ECRAN|SPECTATEUR ECRAN|TOUCHE E|CAPTURE|FINI)[^\r\n]*", c):
        print("    %s : %s" % (nom, l[:200]))
deux = c1 + c2
ok(re.search(r"REANIMATION ECRAN : E tenu, demande envoyee", deux), "la demande part de l'ecran du vivant (E tenu pres du medecin)")
ok(re.search(r"SPECTATEUR ECRAN : je regarde", deux), "le mort regarde l'autre voleur")
if "BP_BaseCharacter_C_" in deux:
    # Le serveur peut avoir déjà rendu la vue avant le contrôle de l'interface.
    # Vérifier la cible effective de la caméra sur le poste du spectateur.
    observateurs = [c for c in (c1, c2) if "SPECTATEUR ECRAN : je regarde" in c]
    ok(len(observateurs) == 1, "un seul spectateur")
    retour = next((r["t"] for r in rel if r["metat"] == EN_JEU and r["t"] > 30), None)
    for client in observateurs:
        vues = re.findall(r"t\+([\d.]+) VU moi (\S+) : vue sur (\S+) ; l'autre (\S+)", client)
        attente_vue = [(m, v, p) for t, m, v, p in vues if 17 <= float(t) < 30]
        apres_vue = [(m, v) for t, m, v, _ in vues if retour is not None and float(t) >= retour + 2]
        ok(len(attente_vue) >= 3 and all(m != p and v == p for m, v, p in attente_vue),
           "camera sur l'autre voleur pendant l'attente")
        ok(len(apres_vue) >= 3 and all(m == v for m, v in apres_vue),
           "reanime : camera sur son personnage (%d releves)" % len(apres_vue))
else:
    ok(re.search(r"SPECTATEUR ECRAN : vue rendue a mon personnage", deux), "reanime : sa vue revient a son personnage")
ok("FINI" in c1 and "FINI" in c2, "les deux sondes vont au bout")
print("VERDICT : %s" % ("VERT" if vert else "ROUGE"))
