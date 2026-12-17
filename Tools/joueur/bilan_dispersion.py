# Session Joueur (TJ1, 16/11) : BILAN de l'essai « dispersion du modele d'arme » (hors d'Unreal).
#   python -I -B Tools\joueur\bilan_dispersion.py dedie_dispersion
# En jeu seul (controle_dispersion_seul.py) : ajouter les deux journaux : ... dispersion_seul journal_seul.log journal_seul.log
# Apparie, par leur numero, les tirs ecrits par le joueur (journal_client1.log) et par le serveur (journal_dedie.log) :
#   - meme direction des deux cotes (ecart en degres, et en centimetres sur un mur a 10 m) ; compteurs du modele chez le serveur
#     (acceptes, refus, traits corriges, etats corriges) ; tirs refuses par le modele chez le joueur ou par le tir de la base ;
#   - par phase : la dispersion donnee par le modele contre la table (Data/ModeleArme.csv), et le cone mesure : l'angle du trait
#     par rapport au regard, son maximum (rapporte a la dispersion) et le rayon correspondant sur un mur a 10 m ;
#   - l'ecart entre la camera et le regard (si la camera ne pointe pas ou le regard pointe, la balle ne part pas au centre du reticule).
import io
import math
import os
import re
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
dossier = sys.argv[1] if len(sys.argv) > 1 else "dedie_dispersion"
D = os.path.join(RACINE, "Saved", "Claude", "TJ1", dossier)
ALLURES = ["immobile", "marche", "course", "sprint", "accroupi", "en l'air", "glissade"]


def lire(nom):
    p = os.path.join(D, nom)
    return io.open(p, encoding="utf-8", errors="ignore").read() if os.path.exists(p) else ""


table = {}
lignes = io.open(os.path.join(RACINE, "Data", "ModeleArme.csv"), encoding="utf-8").read().splitlines()
noms = lignes[0].split(",")
for l in lignes[1:]:
    c = l.split(",")
    if len(c) >= len(noms):
        table[c[0]] = dict(zip(noms, c))

joueur, serveur = lire(sys.argv[2] if len(sys.argv) > 2 else "journal_client1.log"), lire(sys.argv[3] if len(sys.argv) > 3 else "journal_dedie.log")
J = re.compile(r"TJ1 RESEAU (?:joueur : TIR MODELE n (\d+) de \S+ \((\w+)\) : allure (\d+), visee (\d), dispersion ([0-9.]+) deg, trait a ([0-9.]+) deg du regard, direction \((-?[0-9.]+) (-?[0-9.]+) (-?[0-9.]+)\), "
               r"camera a ([0-9.]+) deg du regard, (?:la base visait|entree) a ([0-9.]+) deg du regard, recul \((-?[0-9.]+) (-?[0-9.]+)\)|\w+ : \[phase\] ([^\r\n]+)|joueur : TIR MODELE REFUSE CHEZ LE JOUEUR \(raison (\d+)\))")
phase, tirs, refus_joueur = "?", {}, []
for m in J.finditer(joueur):
    if m.group(14):
        phase = m.group(14).strip()
    elif m.group(15):
        refus_joueur.append((phase, int(m.group(15))))
    else:
        tirs[int(m.group(1))] = dict(phase=phase, arme=m.group(2), allure=int(m.group(3)), visee=int(m.group(4)), disp=float(m.group(5)), angle=float(m.group(6)),
                                     dir=(float(m.group(7)), float(m.group(8)), float(m.group(9))), camera=float(m.group(10)), base=float(m.group(11)), recul=(float(m.group(12)), float(m.group(13))))
S = re.compile(r"TJ1 RESEAU serveur : TIR MODELE n (\d+) de \S+ : (JUGE|REFUSE[^,]*), dispersion ([0-9.]+) deg, direction \((-?[0-9.]+) (-?[0-9.]+) (-?[0-9.]+)\), impact \((-?[0-9.]+) (-?[0-9.]+) (-?[0-9.]+)\) a ([0-9.]+) cm de l'oeil ; "
               r"modele : (-?\d+) acceptes, (-?\d+) refus, (-?\d+) traits corriges, (-?\d+) etats corriges(?:, (-?\d+) heures corrigees)?")
juges, dernier = {}, None
for m in S.finditer(serveur):
    juges[int(m.group(1))] = dict(juge=m.group(2) == "JUGE", disp=float(m.group(3)), dir=(float(m.group(4)), float(m.group(5)), float(m.group(6))), portee=float(m.group(10)))
    dernier = tuple(int(m.group(k) or -1) for k in (11, 12, 13, 14, 15))
    juges[int(m.group(1))]["horloge"] = dernier[4]


def ecart_deg(a, b):
    n = math.sqrt(sum(x * x for x in a)) * math.sqrt(sum(x * x for x in b))
    return math.degrees(math.acos(max(-1.0, min(1.0, sum(x * y for x, y in zip(a, b)) / n)))) if n > 0 else 0.0


print("--- les tirs du joueur et ceux du serveur (%s)" % D)
print("tirs du modele ecrits par le joueur : %d ; juges par le serveur : %d ; refuses chez le joueur (ancienne annonce) : %d %s" % (
    len(tirs), len(juges), len(refus_joueur), sorted(set(refus_joueur)) if refus_joueur else ""))
communs = sorted(set(tirs) & set(juges))
pire = max((ecart_deg(tirs[n]["dir"], juges[n]["dir"]) for n in communs), default=0.0)
print("tirs apparies par leur numero : %d ; ecart de direction le plus grand : %.5f deg (%.2f cm sur un mur a 10 m) ; dispersion differente : %d" % (
    len(communs), pire, 1000.0 * math.tan(math.radians(pire)), sum(1 for n in communs if abs(tirs[n]["disp"] - juges[n]["disp"]) > 0.0015)))
print("tirs du joueur sans jugement du serveur : %s" % (sorted(set(tirs) - set(juges)) or "aucun"))
print("juges mais refuses par le tir de la base (cadence, chargeur) : %s" % ([n for n in communs if not juges[n]["juge"]] or "aucun"))
if dernier:
    print("compteurs du modele chez le serveur (dernier tir) : %d acceptes, %d refus, %d traits corriges, %d etats corriges, %d heures corrigees" % dernier)
for m in re.finditer(r"Mod.le d'arme : tir n. (\d+) de \S+ refus. \(([^)]*)\)", serveur):
    print("  REFUS du modele chez le serveur : tir n %s (%s)" % (m.group(1), m.group(2)))
anciens = len(re.findall(r"TJ1 RESEAU serveur : TIR de \S+ \(\w+\) ACCEPTE", serveur)) - sum(1 for n in juges if juges[n]["juge"])
print("tirs acceptes par l'ancien chemin (annonce de la base) : %d ; refus du tir de la base : %d" % (anciens, len(re.findall(r"TJ1 RESEAU serveur : TIR de \S+ REFUSE", serveur))))
for m in re.finditer(r"TJ1 RESEAU serveur : TIR de \S+ REFUSE : ([^\r\n]*)", serveur):
    print("  REFUS du tir de la base : " + m.group(1)[:150])

print("--- par phase : la dispersion du modele contre la table, et le cone mesure")
phases = []
for n in sorted(tirs):
    if tirs[n]["phase"] not in phases:
        phases.append(tirs[n]["phase"])
for ph in phases:
    groupe = [tirs[n] for n in sorted(tirs) if tirs[n]["phase"] == ph]
    sous = {}
    for t in groupe:
        sous.setdefault((t["arme"], t["allure"], t["visee"], round(t["disp"], 2)), []).append(t)
    print("%s : %d tirs" % (ph, len(groupe)))
    for (arme, allure, visee, disp), g in sorted(sous.items(), key=lambda x: -len(x[1])):
        L = table.get(arme, {})
        attendu = None
        if L and not visee:
            mult = {0: "mult_immobile", 1: "mult_marche", 2: "mult_course", 4: "mult_accroupi", 5: "mult_air", 6: "mult_glissade"}.get(allure)
            attendu = float(L["dispersion_hanche_deg"]) * float(L[mult]) if mult else None
        angles = [t["angle"] for t in g]
        ligne = "   %2d tirs | %s, %s, %s | dispersion du modele %.3f deg" % (len(g), arme, ALLURES[allure] if allure < len(ALLURES) else allure, "visee" if visee else "hanche", disp)
        if attendu is not None:
            ligne += " | table (hanche x allure, sans chaleur) %.3f deg : %s" % (attendu, "egal a %.1f %% pres" % (100.0 * abs(disp - attendu) / attendu) if attendu > 0 else "")
        if disp > 0:
            ligne += " | cone mesure : trait le plus ecarte %.3f deg = %.0f %% de la dispersion, moyenne %.0f %% ; rayon sur un mur a 10 m : %.1f cm (dispersion : %.1f cm)" % (
                max(angles), 100.0 * max(angles) / disp, 100.0 * sum(angles) / len(angles) / disp, 1000.0 * math.tan(math.radians(max(angles))), 1000.0 * math.tan(math.radians(disp)))
            ligne += " | hors du cone : %d" % sum(1 for a in angles if a > disp * 1.001 + 0.001)
        else:
            ligne += " | trait le plus ecarte du regard : %.4f deg" % max(angles)
        print(ligne)
tous = list(tirs.values())
if tous:
    print("--- camera et regard")
    print("ecart entre la camera et le regard au moment du tir : au plus %.3f deg, en moyenne %.3f deg ; direction initiale a %.3f deg du regard en moyenne" % (
        max(t["camera"] for t in tous), sum(t["camera"] for t in tous) / len(tous), sum(t["base"] for t in tous) / len(tous)))
    print("recul rendu par le modele : vertical de %.3f a %.3f deg" % (min(t["recul"][0] for t in tous), max(t["recul"][0] for t in tous)))

if dossier.endswith(("_sol", "_air")):
    attendus = {"en l air": 30} if dossier.endswith("_air") else {
        "hanche immobile": 30, "visee immobile": 60, "hanche en avancant": 40}
    nombre = sum(attendus.values())
    vert = (dernier is not None and dernier[:4] == (nombre, 0, 0, 0)
            and len(tirs) == len(juges) == len(communs) == nombre
            and not refus_joueur and not anciens
            and len(re.findall(r"0 oeils corriges ; attente en file", serveur)) == nombre
            and "TJ1 RESEAU client1 : FINI" in joueur
            and "TJ1 RESEAU client2 : FINI" in lire("journal_client2.log"))
    for ph, n in attendus.items():
        groupe = [t for t in tous if t["phase"] == ph]
        vert &= len(groupe) == n
        if ph == "en l air":
            vert &= all(t["allure"] == 5 for t in groupe)
        if ph == "hanche en avancant":
            vert &= all(t["allure"] in (1, 2) for t in groupe)
    # Deux mesures distinctes. Conserver le diagnostic de concordance stricte.
    # Dans les paires en visée, le serveur recalcule la chaleur si l'heure
    # de l'un des deux tirs a été bornée. TJ1 exige la table à 5 % près.
    # HotPointTirModele.cpp compare la direction à 0,01 degré.
    strict = True
    visee = [n for n in sorted(tirs) if tirs[n]["phase"] == "visee immobile"]
    for n in communs:
        t, j = tirs[n], juges[n]
        angle = ecart_deg(t["dir"], j["dir"])
        identiques = angle <= 0.001 and abs(t["disp"] - j["disp"]) <= 0.0015
        strict &= identiques
        vert &= j["juge"] and angle <= 0.01
        vert &= t["angle"] <= t["disp"] * 1.001 + 0.001 and t["camera"] <= 0.001
        vert &= bool(t["visee"]) == (t["phase"] == "visee immobile")
        ligne = table.get(t["arme"], {})
        if n in visee and ligne:
            second = visee.index(n) % 2 == 1
            attendu = float(ligne["dispersion_visee_deg"]) + float(ligne["chaleur_tir_visee_deg"]) if second else 0
            vert &= all(abs(valeur - attendu) <= attendu * 0.05 for valeur in (t["disp"], j["disp"]))
            if not identiques:
                avant = juges.get(n - 2, {}).get("horloge", -1)
                recale = second and 0 <= avant < j["horloge"]
                print("Tir %d : paire recalee=%s, joueur %.3f, serveur %.3f, table %.3f, direction %.5f deg" %
                      (n, recale, t["disp"], j["disp"], attendu, angle))
                vert &= recale
        else:
            vert &= identiques and not t["visee"]
            facteur = {0: "mult_immobile", 1: "mult_marche", 2: "mult_course", 5: "mult_air"}.get(t["allure"])
            vert &= bool(facteur and ligne) and abs(t["disp"] - float(ligne["dispersion_hanche_deg"]) * float(ligne[facteur])) <= 0.0015
    print("Concordance stricte joueur / serveur :", "OUI" if strict else "NON")
    print("BILAN :", "VERT" if vert else "ROUGE")
    sys.exit(0 if vert else 1)
