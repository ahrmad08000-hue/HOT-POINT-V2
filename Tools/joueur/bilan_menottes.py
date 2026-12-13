# 02.12 a 02.14 (03/12, session Developpement) : BILAN de l'essai « menottes » (essai_serveur_dedie.ps1 -Deroule menottes).
#   python -I -B Tools\joueur\bilan_menottes.py dedie_menottes
# Vert si le serveur : refuse chaque demande du tricheur (menottes par un voleur ou sur un voleur debout, se rendre trop tot, delivrance
# par un policier) ; coupe les menottes a la touche lachee ; menotte a 8 s (deux fois) ; delivre a 5 s (sante 50) ; accepte « se rendre »
# apres 30 s (3 s tenues) : arrestation confirmee, vie perdue (cause : se rendre), retour ; la victime menottee ne bouge pas ; et si les
# deux clients voient la victime menottee puis emmenee.
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_menottes"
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


def lignes(motif, texte=None):
    return re.findall(motif, serveur if texte is None else texte)


print("--- le serveur (%s)" % racine)
for l in lignes(r"ATERRE : (?:menottes|delivrance|se rendre|releve)[^\r\n]*"):
    print("    " + l)
ok(lignes(r"menottes de \S+ par \S+ REFUSEE : (?:pas un policier|la cible n'est pas a terre)"), "tricheur : menottes sur un voleur debout, ou par un voleur : refusees")
ok(lignes(r"se rendre de \S+ REFUSE : trop tot"), "tricheur : se rendre apres 3 s : refuse (trop tot)")
ok(len(lignes(r"menottes de \S+ par \S+ REFUSEE : pas un policier")) >= 1, "tricheur : menottes par un voleur : refusees")
ok(lignes(r"delivrance de \S+ par \S+ REFUSEE : pas un voleur"), "tricheur : delivrance par un policier : refusee")
coupees = [float(x) for x in lignes(r"menottes de \S+ par \S+ COUPEE apres ([0-9.]+) s : touche relachee")]
ok(coupees and 1.5 <= coupees[0] <= 2.6, "menottes coupees a la touche lachee : %s s" % coupees)
reussies = [float(x) for x in lignes(r"menottes de \S+ par \S+ REUSSIES : menotte apres ([0-9.]+) s")]
ok(len(reussies) >= 2 and all(7.9 <= x <= 8.4 for x in reussies), "menottes reussies a 8 s, deux fois : %s" % reussies)
deliv = lignes(r"delivrance de \S+ par \S+ REUSSIE apres ([0-9.]+) s : sante ([0-9]+)")
ok(deliv and 4.9 <= float(deliv[0][0]) <= 5.4 and deliv[0][1] == "50", "delivrance a 5 s, sante 50 : %s" % deliv)
rendu = [float(x) for x in lignes(r"se rendre de \S+ REUSSI apres ([0-9.]+) s")]
ok(rendu and 2.9 <= rendu[0] <= 3.4, "se rendre tenu 3 s : %s" % rendu)
ok(lignes(r"TJ1 VIE : \S+ ARRESTATION CONFIRMEE \(s'est rendu"), "arrestation confirmee, cause « se rendre »")
ok(lignes(r"TJ1 VIE : \S+ MORT \(se rendre\)"), "vie perdue (se rendre)")
ok(lignes(r"TJ1 VIE : \S+ REVIENT"), "retour apres l'arrestation")
etats = [(float(t), int(a), float(v)) for (t, a, v) in lignes(r"MENOTTES t\+([0-9.]+) \| victime \S+ : arrestation (-?\d+), sante [-0-9.]+, a terre -?\d+, cache \d+, vitesse ([0-9.]+)")]
vit = [v for (t, a, v) in etats if a == 2]
ok(vit and max(vit) <= 5.0, "menottee, la victime ne bouge pas (vitesse au plus %.1f cm/s sur %d releves)" % (max(vit) if vit else -1, len(vit)))
ok([1 for (t, a, v) in etats if a == 0 and t > 90], "libre de nouveau apres le retour")
for nom, c in (("client 1", c1), ("client 2", c2)):
    vus = set(int(x) for x in re.findall(r"VU victime \S+ : arrestation (-?\d+)", c))
    ok(2 in vus and 3 in vus, "%s : la victime vue menottee (2) puis emmenee (3) : %s" % (nom, sorted(vus)))
    ok("FINI" in c, "%s : sonde finie" % nom)
print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
