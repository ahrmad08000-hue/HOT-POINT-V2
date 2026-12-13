# Session Joueur (TJ1, 16/11) : BILAN de l'essai « chargeur vide et recharge vue par le serveur » (hors d'Unreal).
#   python -I -B Tools\joueur\bilan_chargeur.py dedie_chargeur
# Remet dans l'ordre du temps, pour chaque cas : ce que le joueur dit (munitions, etats), les recharges que le serveur a vues
# (duree, acceptee ou trop courte, son compte du chargeur) et le sort de ses tirs (acceptes, refuses et pourquoi).
import io
import os
import re
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
D = os.path.join(RACINE, "Saved", "Claude", "TJ1", sys.argv[1] if len(sys.argv) > 1 else "dedie_chargeur")


def lignes(nom, motif):
    p = os.path.join(D, nom)
    if not os.path.exists(p):
        return []
    r = []
    for l in io.open(p, encoding="utf-8", errors="ignore"):
        m = re.match(r"\[(\d+)\.(\d+)\.(\d+)-(\d+)\.(\d+)\.(\d+):(\d+)\]", l)
        x = re.search(motif, l)
        if m and x:
            t = int(m.group(4)) * 3600 + int(m.group(5)) * 60 + int(m.group(6)) + int(m.group(7)) / 1000.0
            r.append((t, x))
    return r


evenements = []
for t, x in lignes("journal_client1.log", r"TJ1 RESEAU client1 : (\[cas[^\r\n]*)"):
    evenements.append((t, "joueur  : " + x.group(1).strip()[:230]))
for t, x in lignes("journal_client1.log", r"Joueur de la base : (recharge de [^\r\n]*)"):
    evenements.append((t, "joueur  : accord de la " + x.group(1).strip()[:120]))
for t, x in lignes("journal_dedie.log", r"TJ1 RESEAU serveur : (RECHARGE de \S+ \(\w+\) vue pendant [^\r\n]*)"):
    evenements.append((t, "SERVEUR : " + x.group(1).strip()[:200]))
for t, x in lignes("journal_dedie.log", r"TJ1 RESEAU serveur : ((?:DEBUT DE RECHARGE|FIN DE L.ETAT DE RECHARGE) de [^\r\n]*)"):
    evenements.append((t, "SERVEUR : " + x.group(1).strip()[:200]))
# registre du serveur (atelier B, HotPoint.JoueurPack.Munitions 1, 29/11) : refus et etats ou une recharge commence ou finit
for t, x in lignes("journal_dedie.log", r"TJ1 RESEAU serveur : (REGISTRE de \S+ : demande REFUSEE[^\r\n]*)"):
    evenements.append((t, "SERVEUR : " + x.group(1).strip()[:200]))
registre = lignes("journal_dedie.log", r"TJ1 RESEAU serveur : REGISTRE de \S+ version \d+ : chargeurs ([^;]*); reserve ([^;]*); recharge (\S+)")
_avant = None
for t, x in registre:
    if _avant is None or x.group(3) != _avant:
        evenements.append((t, "SERVEUR : registre : recharge %s, chargeurs %s, reserve %s" % (x.group(3), x.group(1).strip(), x.group(2).strip())))
    _avant = x.group(3)
tirs = lignes("journal_dedie.log", r"TJ1 RESEAU serveur : TIR de \S+ (?:\(\w+\) )?(ACCEPTE|REFUSE) : ([^\r\n]*)")
evenements.sort(key=lambda e: e[0])
t0 = evenements[0][0] if evenements else 0.0
k = 0
print("--- chronologie (%s)" % D)


def vider(jusqu_a):
    global k
    acc, ref, raisons = 0, 0, {}
    while k < len(tirs) and tirs[k][0] <= jusqu_a:
        if tirs[k][1].group(1) == "ACCEPTE":
            acc += 1
            m = re.search(r"chargeur du serveur (\d+)", tirs[k][1].group(2))
            dernier = m.group(1) if m else "?"
            raisons["dernier chargeur du serveur"] = dernier
        else:
            ref += 1
            raison = re.sub(r"[0-9.]+ s", "X s", tirs[k][1].group(2))[:70]
            raisons[raison] = raisons.get(raison, 0) + 1
        k += 1
    if acc or ref:
        print("            tirs juges par le serveur depuis la ligne d'avant : %d acceptes, %d REFUSES %s" % (acc, ref, raisons if raisons else ""))


for t, texte in evenements:
    vider(t)
    print("%7.2f s  %s" % (t - t0, texte))
vider(1e18)

# ---- le resume : recharges vues par le serveur, etats retombes trop tot, tirs refuses faute de balles
vues = lignes("journal_dedie.log", r"TJ1 RESEAU serveur : RECHARGE de \S+ \(\w+\) vue pendant ([0-9.]+) s \(table [0-9.]+ s\) : (ACCEPTEE|ETAT RETOMBE|TROP COURTE)")
doubles, avant = 0, None
for t, x in lignes("journal_dedie.log", r"Play Reload Montage - ALL"):
    image = int(t * 1000)
    if avant is not None and 5 < image - avant < 80:
        doubles += 1
    avant = image
refus = {}
for t, x in tirs:
    if x.group(1) == "REFUSE":
        cle = "chargeur vide" if "chargeur vide" in x.group(2) else ("recharge en cours" if "recharge en cours" in x.group(2) else ("cadence" if "cadence" in x.group(2) else x.group(2)[:40]))
        refus[cle] = refus.get(cle, 0) + 1
print("--- resume")
print("recharges par l'ancien chemin : %d (acceptees : %d ; etat retombe trop tot, gardees en cours : %d ; trop courtes, coupees : %d)" % (
    len(vues), sum(1 for _, x in vues if x.group(2) == "ACCEPTEE"), sum(1 for _, x in vues if x.group(2) == "ETAT RETOMBE"), sum(1 for _, x in vues if x.group(2) == "TROP COURTE")))
print("demandes de recharge traitees deux fois par le serveur a moins de 0,08 s d'ecart : %d" % doubles)
if registre:
    # le joueur contre le serveur : a chaque point de la sonde, le chargeur du fusil chez le joueur et dans le registre du serveur
    ecarts, points, versions = 0, 0, 0
    etats = {}
    for heure, r in registre:
        version = int(re.search(r"version (\d+)", r.group()).group(1))
        etats.setdefault(version, []).append((heure, r))
    print("recharges du registre : %d" % sum(r.group(3) == "FUSIL_ASSAUT" for _, r in registre))
    for t, x in lignes("journal_client1.log", r"TJ1 RESEAU client1 : \[(cas \d[^\]]*)\] ([^:]*): munitions du joueur [^\r\n]*(?:AMMOQuantity|chargeur)=(\d+)"):
        # Le client ne peut pas avoir reçu un état que le serveur publiera plus tard.
        # Comparer la même version répliquée, incluant la réserve et la recharge.
        v = re.search(r"reserve=(\d+) recharge=(-?[0-9.]+) version=(-?\d+)", x.string)
        if v:
            versions += 1
            points += 1
            candidats = etats.get(int(v[3]), [])
            if len(candidats) != 1:
                ecarts += 1
                print("ECART version absente ou ambigue", v[3])
                continue
            heure, r = candidats[0]
            joueur = (int(x[3]), int(v[1]), float(v[2]) >= 0)
            serveur = (int(re.search(r"FUSIL_ASSAUT=(\d+)", r[1])[1]),
                       int(re.search(r"LOURD=(\d+)", r[2])[1]), r[3] == "FUSIL_ASSAUT")
            if joueur != serveur or heure > t or any(heure < h < t - 0.6 for h, _ in registre):
                ecarts += 1
                print("ECART", x[1], x[2], "version", v[3], joueur, serveur, "ou version périmée")
            continue
        avant_t = [r for r in registre if r[0] <= t + 0.3]
        if not avant_t:
            continue
        m = re.search(r"FUSIL_ASSAUT=(\d+)", avant_t[-1][1].group(1))
        if m:
            points += 1
            if int(m.group(1)) != int(x.group(3)):
                ecarts += 1
                print("ECART %s %s: joueur %s, registre du serveur %s" % (x.group(1), x.group(2).strip(), x.group(3), m.group(1)))
    print("registre du serveur : %d etats publies, %d refus de demande ; chargeur du fusil joueur = serveur a %d points sur %d" % (
        len(registre), len(lignes("journal_dedie.log", r"REGISTRE de \S+ : demande REFUSEE")), points - ecarts, points))
print("tirs juges : %d acceptes, %d refuses %s" % (sum(1 for _, x in tirs if x.group(1) == "ACCEPTE"), sum(1 for _, x in tirs if x.group(1) == "REFUSE"), refus if refus else ""))
if registre and versions:
    vert = versions == points == 20 and not ecarts and len(tirs) == 145 and not refus and not doubles
    print("BILAN :", "VERT" if vert else "ROUGE")
    sys.exit(0 if vert else 1)
