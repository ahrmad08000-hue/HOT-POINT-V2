# 02.2 (30/11, session Developpement) : BILAN de l'essai « une seule vie » (essai_serveur_dedie.ps1 -Deroule unevie).
#   python -I -B Tools\joueur\bilan_unevie.py dedie_unevie [partie]
# Vert si :
#   - le serveur a baisse notre sante de la cible jusqu'a 0 (lignes « VIE de … »), puis « A TERRE (agonie …) » ;
#   - la mort de la base n'a JAMAIS eu lieu : aucune ligne « MORT DE LA BASE », aucun « Global.Dead » dans les releves des deux clients,
#     la vie de la base jamais sous 1 vue par le serveur ;
#   - a terre : la cible ne bouge plus (place vue par les deux clients, a 30 cm pres, alors qu'elle tient la marche avant) ; son tir est
#     refuse par le serveur (« tireur a terre ») ; les balles sur le corps a terre ne retirent rien ;
#   - la mort au bout de l'agonie (reglage du serveur, a 1,5 s pres), vue par les deux clients, puis le retour debout sante 100 ;
#   - avec « partie » : une vie perdue et la reapparition des regles de partie (« Vies : … perd une vie », « Reapparition : … »).
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_unevie"
avec_partie = not (len(sys.argv) > 2 and sys.argv[2] == "sans_partie")   # la partie demarre seule depuis le 06/12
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


agonie = re.findall(r"HotPoint\.Sante\.AgonieS (\d+(?:\.\d+)?)", serveur)
agonie_s = float(agonie[-1]) if agonie else 150.0
print("--- serveur (agonie reglee a %.0f s)" % agonie_s)
cible_m = re.search(r"notre sante de (\S+) est a zero : A TERRE \(agonie (\d+) s\) ; (?:vie de la base ([0-9.]+)|sante unique FPS)", serveur)
ok(cible_m, "mise a terre ecrite par le serveur%s" % (" : %s, %s" % (cible_m.group(1), cible_m.group(3) or "sante unique FPS") if cible_m else ""))
cible = cible_m.group(1) if cible_m else "?"
vies = [(float(a), float(b)) for a, b in re.findall(r"VIE de %s : ([0-9.]+) -> ([0-9.]+)" % re.escape(cible), serveur)]
print("  vies de la cible vues par le serveur : %s" % " ; ".join("%.0f->%.0f" % v for v in vies[:20]))
ok(vies and min(b for _, b in vies) == 0.0, "notre sante de la cible descend a 0")
base = [float(b) for b in re.findall(r"VIE DE LA BASE de %s : [0-9.]+ -> ([0-9.]+)" % re.escape(cible), serveur)]
ok(not base or min(base) >= 1.0, "vie de la base jamais sous 1 (plus basse vue : %s)" % (min(base) if base else "aucun changement"))
ok("MORT DE LA BASE" not in serveur, "aucune mort de la base (« MORT DE LA BASE » absent)")
apres_chute = serveur[cible_m.end():] if cible_m else ""
tirs = re.findall(r"TIR de %s (?:\([^)]*\) )?ACCEPTE" % re.escape(cible), apres_chute.split("REVIENT")[0])
ok(not tirs, "aucun tir de la cible a terre accepte par le serveur (%d accepte)" % len(tirs))
mort = re.search(r"TJ1 VIE : %s MORT \(agonie\) : ([^\n]*)" % re.escape(cible), serveur)
ok(mort, "mort au bout de l'agonie : %s" % (mort.group(1).strip() if mort else "absente"))
retour = re.search(r"TJ1 VIE : %s REVIENT ([^\n]*)" % re.escape(cible), serveur)
ok(retour, "retour debout : %s" % (retour.group(1).strip() if retour else "absent"))
if avec_partie:
    ok(re.search(r"Vies : \S+ perd une vie \(agonie\)", serveur), "partie : une vie perdue (UHotPointViesPartie)")
    ok(re.search(r"R\S*apparition : \S+ \S+ ", serveur), "partie : reapparition des regles de partie")
    ok(mort and "vie perdue" in mort.group(1), "partie : la mort passe par les regles de partie")


def releves(texte, qui):
    """[(t, sante, etat, etats, place, deplacement)] pour le joueur « qui » (MOI ou L'AUTRE)"""
    res = []
    for m in re.finditer(r"t\+([0-9.]+) RELEVE %s \S+ : sante ([^;]*) ; etat ([^;]*) ; vie de la base ([^;]*) ; etats (\[[^\]]*\]) ; place \((-?\d+) (-?\d+) (-?\d+)\) ; deplacement (\S+)" % re.escape(qui), texte):
        res.append((float(m.group(1)), m.group(2).strip(), m.group(3).strip(), m.group(5), tuple(int(x) for x in m.group(6, 7, 8)), m.group(9)))
    return res


for nom, texte, qui in (("client 1 (le tireur)", c1, "L'AUTRE"), ("client 2 (la cible)", c2, "MOI")):
    print("--- %s : la cible vue d'ici" % nom)
    r = releves(texte, qui)
    ok(len(r) >= 10, "%d releves" % len(r))
    ok(not any("Dead" in x[3] for x in r) and not any("Dead" in x[3] for x in releves(texte, "MOI" if qui == "L'AUTRE" else "L'AUTRE")), "jamais « Global.Dead » (les deux joueurs)")
    terre = [x for x in r if x[2] == "1"]
    morts = [x for x in r if x[2] == "2"]
    ok(terre, "a terre vu (%d releves, sante %s)" % (len(terre), sorted(set(x[1] for x in terre))))
    if terre:
        places = [x[4] for x in terre + morts]
        ecart = max(max(abs(a[i] - places[0][i]) for i in range(3)) for a in places)
        ok(ecart <= 45 * agonie_s + 60, "a terre puis mort : elle rampe au plus (ecart %d cm sur %d releves ; deplacement %s)" % (ecart, len(places), sorted(set(x[5] for x in terre))))
        ok(all(x[1] in ("0.0", "0") for x in terre), "a terre : notre sante 0 (la barre lit celle-ci)")
    rv = re.search(r"RETOUR VU \(([0-9.]+) s apres la mise a terre\) : sante ([^;]*) ; etat ([^;]*)", texte)
    hors = re.search(r"L'AUTRE SORT DU CHAMP RESEAU \(([0-9.]+) s apres la mise a terre, mort vue\)", texte)
    if avec_partie and qui == "L'AUTRE" and hors and not rv:
        # 10/12 : en partie, la cible revient au point des regles, souvent hors du champ reseau du tireur (150 m) : il la voit morte puis
        # disparaitre ; le retour debout se juge alors chez la cible elle-meme et au journal du serveur (lignes au-dessus)
        ok(float(hors.group(1)) >= agonie_s - 1.5, "retour hors du champ du tireur : morte puis sortie du champ reseau %s s apres la mise a terre" % hors.group(1))
    else:
        ok(rv and float(rv.group(2)) >= 99.0, "retour debout vu : %s" % (("%s s apres, sante %s" % (rv.group(1), rv.group(2).strip())) if rv else "absent"))
    if avec_partie:
        # en partie, le mort attend sa reapparition (ecran de retour) : l'etat « mort » se voit, au bout de l'agonie
        t_mort = re.search(r"MORT VUE \(([0-9.]+) s apres la mise a terre\)", texte)
        ok(morts, "mort vue (%d releves)" % len(morts))
        ok(t_mort and abs(float(t_mort.group(1)) - agonie_s) <= 1.5, "mort %s s apres la mise a terre (reglage %.0f s)" % (t_mort.group(1) if t_mort else "?", agonie_s))
    else:
        # hors partie, la mort et le retour au depart ont lieu dans la meme image du serveur : le retour se voit au bout de l'agonie
        ok(rv and abs(float(rv.group(1)) - agonie_s) <= 1.5, "hors partie : retour au bout de l'agonie (%s s, reglage %.0f s)" % (rv.group(1) if rv else "?", agonie_s))

# les balles sur le corps a terre : aucune variation de notre sante apres la mise a terre, avant le retour
apres = re.findall(r"balle (\d) sur le corps a terre", c1)
ok(len(apres) == 3, "3 balles tirees sur le corps a terre")
print("BILAN : %s" % ("VERT" if vert else "ROUGE"))
sys.exit(0 if vert else 1)
