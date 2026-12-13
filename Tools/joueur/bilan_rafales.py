# Session Joueur (TJ1, 16/11) : BILAN de l'essai « rafales tenues » : la cadence jugee par le serveur (hors d'Unreal).
#   python -I -B Tools\joueur\bilan_rafales.py dedie_rafales [dedie_rafales_2 ...]
# Lit dans journal_dedie.log l'instant ou le serveur a juge chaque tir (accepte ou refuse) et pourquoi il a refuse.
#   - par rafale (un silence de plus d'une seconde separe deux rafales) : tirs arrives, acceptes, refuses pour « cadence », duree,
#     cadence moyenne d'arrivee, et le plus gros paquet de tirs arrives dans la meme image du serveur (moins de 5 ms d'ecart) ;
#   - la gigue : la repartition des ecarts entre deux arrivees ;
#   - le choix du seau : les memes arrivees rejouees (regle du jeu : FHotPointCadenceTirPack, jetons regagnes a cadence x (1 + marge),
#     seau de N tirs) pour plusieurs tailles de seau et marges : combien de tirs honnetes seraient refuses.
import io
import os
import re
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
dossiers = sys.argv[1:] or ["dedie_rafales"]
CADENCE = 9.0     # fusil d'assaut, Data/Armes.csv


def arrivees(dossier):
    p = os.path.join(RACINE, "Saved", "Claude", "TJ1", dossier, "journal_dedie.log")
    r = []
    if not os.path.exists(p):
        return r
    for l in io.open(p, encoding="utf-8", errors="ignore"):
        m = re.match(r"\[\d+\.\d+\.\d+-(\d+)\.(\d+)\.(\d+):(\d+)\]", l)
        x = re.search(r"TJ1 RESEAU serveur : TIR de \S+ (?:\(\w+\) )?(ACCEPTE|REFUSE) : ([^\r\n]*)", l)
        if m and x:
            t = int(m.group(1)) * 3600 + int(m.group(2)) * 60 + int(m.group(3)) + int(m.group(4)) / 1000.0
            raison = "" if x.group(1) == "ACCEPTE" else ("cadence" if "cadence" in x.group(2) else ("chargeur" if "chargeur" in x.group(2) or "recharge" in x.group(2) else x.group(2)[:30]))
            r.append((t, raison))
    return r


def rejouer(temps, seau, marge):
    """La regle du jeu : rend le nombre de tirs refuses pour cette suite d'arrivees."""
    jetons, dernier, refus = -1.0, 0.0, 0
    for t in temps:
        regain = max(0.0, t - dernier) * CADENCE * (1.0 + marge)
        jetons = float(seau) if jetons < 0.0 else min(float(seau), jetons + regain)
        dernier = t
        if jetons < 1.0:
            refus += 1
        else:
            jetons -= 1.0
    return refus


toutes = []
for d in dossiers:
    a = arrivees(d)
    rafales, courante = [], []
    for t, raison in a:
        if courante and t - courante[-1][0] > 1.0:
            rafales.append(courante)
            courante = []
        courante.append((t, raison))
    if courante:
        rafales.append(courante)
    rafales = [r for r in rafales if len(r) >= 10]
    print("--- %s : %d tirs juges, %d rafales de 10 tirs ou plus" % (d, len(a), len(rafales)))
    for k, r in enumerate(rafales, 1):
        temps = [t for t, _ in r]
        paquet, plus_gros = 1, 1
        for i in range(1, len(temps)):
            paquet = paquet + 1 if temps[i] - temps[i - 1] < 0.005 else 1
            plus_gros = max(plus_gros, paquet)
        ecarts = [temps[i] - temps[i - 1] for i in range(1, len(temps))]
        print("   rafale %d : %2d tirs arrives en %.2f s (%.1f par seconde) | acceptes %2d | refuses : cadence %d, chargeur %d, autre %d | plus long silence %.3f s | plus gros paquet dans une image : %d" % (
            k, len(r), temps[-1] - temps[0], (len(r) - 1) / max(0.001, temps[-1] - temps[0]), sum(1 for _, x in r if not x), sum(1 for _, x in r if x == "cadence"),
            sum(1 for _, x in r if x == "chargeur"), sum(1 for _, x in r if x and x not in ("cadence", "chargeur")), max(ecarts) if ecarts else 0.0, plus_gros))
        toutes.append(temps)

if toutes:
    ecarts = sorted(t[i] - t[i - 1] for t in toutes for i in range(1, len(t)))
    n = len(ecarts)
    print("--- la gigue : %d ecarts entre deux arrivees (attendu a 9 par seconde : 0,111 s)" % n)
    print("   meme image (moins de 5 ms) : %d ; de 5 a 80 ms : %d ; de 80 a 140 ms : %d ; de 140 a 250 ms : %d ; plus de 250 ms : %d ; le plus long : %.3f s" % (
        sum(1 for e in ecarts if e < 0.005), sum(1 for e in ecarts if 0.005 <= e < 0.08), sum(1 for e in ecarts if 0.08 <= e < 0.14),
        sum(1 for e in ecarts if 0.14 <= e < 0.25), sum(1 for e in ecarts if e >= 0.25), ecarts[-1]))
    print("--- le choix du seau : tirs honnetes refuses sur %d tirs (%d rafales), selon la taille du seau et la marge" % (sum(len(t) for t in toutes), len(toutes)))
    for marge in (0.05, 0.10):
        print("   marge %2.0f %% : " % (marge * 100) + " ; ".join("seau de %d : %d" % (seau, sum(rejouer(t, seau, marge) for t in toutes)) for seau in (1, 2, 3, 4, 5, 6, 8)))
    print("   REGLE RETENUE (chef, 16/11) : 0,5 s de reseau pardonnee, marge 5 %% : seau de 5 au fusil : %d refus sur %d tirs" % (sum(rejouer(t, 5, 0.05) for t in toutes), sum(len(t) for t in toutes)))
    # un tricheur a cadence doublee pendant 3 s : combien passent ?
    for seau in (3, 4, 5, 6):
        triche = [i / (2.0 * CADENCE) for i in range(int(3.0 * 2.0 * CADENCE))]
        passes = len(triche) - rejouer(triche, seau, 0.05)
        print("   tricheur a 18 par seconde pendant 3 s, seau de %d, marge 5 %% : %d tirs passent sur %d (cadence de la table + 5 %% sur 3 s : %.1f, plus le seau)" % (seau, passes, len(triche), 3.0 * CADENCE * 1.05))
