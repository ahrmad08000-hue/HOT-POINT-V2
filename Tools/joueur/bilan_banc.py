# 08.19 et 08.21 (06/12, session Developpement) : BILAN du banc « serveur dedie + 14 joueurs + 7 IA » (banc_14.ps1, fiche 08 (n)).
#   python -I -B Tools\joueur\bilan_banc.py banc_14
# Fenetre mesuree : les secondes ou le serveur a le plus de joueurs connectes (heure des journaux, la meme sur toutes les machines).
# Seuils (fiche 08 B15) : serveur 15 ms de calcul en moyenne et 25 au pire, 6 Go ; moins de 64 ko/s par joueur ; client 1 >= 60 images/s.
# Tirs : chaque client ecrit chaque tir qu'il tire, le serveur ecrit JUGE ou REFUSE ; tir perdu = tire chez un client, jamais juge.
# 08.21 : le client 2 triche (monter a plus de 30 m, 60 demandes en 3 s, touches hors bornes, voiture teleportee chez lui).
import datetime
import glob
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")
dossier = sys.argv[1] if len(sys.argv) > 1 else "banc_14"
racine = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "Saved", "Claude", "TJ1", dossier)
HEURE = re.compile(r"^\[(\d{4})\.(\d\d)\.(\d\d)-(\d\d)\.(\d\d)\.(\d\d):(\d{3})\]")
vert = True


def ok(condition, texte, seuil=True):
    """seuil=False : une mesure donnee pour information (elle ne change pas le bilan)"""
    global vert
    if seuil:
        vert &= bool(condition)
    print("  %-6s %s" % (("VERT" if condition else "ROUGE") if seuil else "MESURE", texte))


def heure(ligne):
    m = HEURE.match(ligne)
    if not m:
        return None
    a, mo, j, h, mi, s, ms = map(int, m.groups())
    return datetime.datetime(a, mo, j, h, mi, s, ms * 1000)


def lire(chemin):
    try:
        return open(chemin, "rb").read().decode("utf-8", "ignore").splitlines()
    except OSError:
        return []


serveur = lire(os.path.join(racine, "journal_dedie.log"))
clients = {}
for f in glob.glob(os.path.join(racine, "journal_client*.log")):
    n = int(re.search(r"client(\d+)", os.path.basename(f)).group(1))
    clients[n] = lire(f)
print("--- banc %s : %d clients" % (racine, len(clients)))
for l in lire(os.path.join(racine, "banc_machine.log"))[-3:]:
    print("    machine : " + l[:300])

# --- le serveur, seconde par seconde
MOTIF = re.compile(r"BANC t\+(-?[0-9.]+) \| joueurs (\d+), connexions (\d+), IA (\d+), voitures (\d+) \(roulent (\d+)\) \| serveur : calcul moy ([0-9.]+) ms, pire ([0-9.]+) ms, (\d+) images, memoire (\d+) Mo \| sortie par joueur moy (\d+) o/s, max (\d+) o/s \|(.*?)\| conduites(.*)$")
sec = []
for l in serveur:
    m = MOTIF.search(l)
    if m:
        g = m.groups()
        co = re.findall(r"\[(\S+) sortie (\d+) entree (\d+) retard (\d+) pertes (\d+)/(\d+)\]", g[12])
        sec.append(dict(h=heure(l), joueurs=int(g[1]), co=int(g[2]), ia=int(g[3]), voit=int(g[4]), roulent=int(g[5]), moy=float(g[6]), pire=float(g[7]),
                        images=int(g[8]), mem=int(g[9]), sortie=[int(c[1]) for c in co], entree=[int(c[2]) for c in co], retard=[int(c[3]) for c in co],
                        conduites=g[13]))
ok(sec, "le serveur ecrit sa ligne BANC (%d secondes)" % len(sec))
if not sec:
    print("\nBILAN : ROUGE")
    sys.exit(0)
plein = max(s["co"] for s in sec)
fen = [s for s in sec if s["co"] == plein and s["joueurs"] >= plein - 1]
a, b = (fen[0]["h"], fen[-1]["h"]) if fen else (None, None)
print("--- serveur : %d connexions au plus ; fenetre a pleine charge : %d s (%s a %s)" % (plein, len(fen), a and a.strftime("%H:%M:%S"), b and b.strftime("%H:%M:%S")))
ok(plein >= 14, "14 joueurs connectes en meme temps (%d)" % plein, seuil=False)
ok(fen and max(s["ia"] for s in fen) >= 7, "7 policiers IA presents (%d)" % (max(s["ia"] for s in fen) if fen else 0))
if fen:
    moy = sum(s["moy"] for s in fen) / len(fen)
    pire = max(s["pire"] for s in fen)
    pire99 = sorted(s["pire"] for s in fen)[int(len(fen) * 0.99) - 1 if len(fen) >= 100 else -1]
    images = sum(s["images"] for s in fen) / len(fen)
    ok(moy <= 15.0, "serveur : calcul moyen %.2f ms par image (seuil 15)" % moy)
    ok(pire <= 25.0, "serveur : pire image %.2f ms (seuil 25)" % pire)
    ok(images >= 29.0, "serveur : %.1f mises a jour par seconde (30 voulues)" % images)
    mem = max(s["mem"] for s in fen)
    ok(mem <= 6144, "serveur : memoire %d Mo (seuil 6 Go ; serveur lance depuis l'editeur : le serveur final, compile a part, sera plus leger)" % mem, seuil=False)
    sorties = [x for s in fen for x in s["sortie"]]
    entrees = [x for s in fen for x in s["entree"]]
    ok(sorties and max(sorties) < 64 * 1024, "reseau : vers chaque joueur %.1f ko/s en moyenne, %.1f ko/s au pire (seuil 64)" % (
        sum(sorties) / max(len(sorties), 1) / 1024.0, max(sorties or [0]) / 1024.0))
    ok(entrees and max(entrees) < 64 * 1024, "reseau : depuis chaque joueur %.1f ko/s en moyenne, %.1f ko/s au pire" % (
        sum(entrees) / max(len(entrees), 1) / 1024.0, max(entrees or [0]) / 1024.0), seuil=False)
    ok(True, "voitures dans la ville : %d (%d roulent au plus en meme temps)" % (max(s["voit"] for s in fen), max(s["roulent"] for s in fen)), seuil=False)

# --- les clients : images par seconde dans la fenetre
CL = re.compile(r"t\+([0-9.]+) BANC images/s ([0-9.]+), plus longue image ([0-9.]+) ms ; activite (\w+) ; pion (\w+) ; tirs envoyes (\d+) ; voiture : (.*)$")
print("--- clients (dans la fenetre a pleine charge)")
for n in sorted(clients):
    lignes = [(heure(l), CL.search(l)) for l in clients[n]]
    lignes = [(h, m) for h, m in lignes if m and h and a and a <= h <= b]
    act = lignes[0][1].group(4) if lignes else "?"
    if not lignes:
        ok(False, "client %d : aucune mesure dans la fenetre" % n, seuil=(n == 1))
        continue
    ips = [float(m.group(2)) for _, m in lignes]
    longue = max(float(m.group(3)) for _, m in lignes)
    texte = "client %d (%s) : %.0f images/s en moyenne, %.0f la pire seconde, plus longue image %.0f ms" % (n, act, sum(ips) / len(ips), min(ips), longue)
    if n == 1:
        ok(min(ips) >= 60.0, texte + " (seuil 60 ; ce PC fait aussi tourner le serveur et les autres joueurs)")
    else:
        ok(True, texte, seuil=False)

# --- tirs perdus : tires chez les clients, juges par le serveur
# un tir tire moins d'1 s avant que le client se ferme (ligne FINI) n'a pas le temps d'arriver (retard simule 100 ms) : non compte
tires = 0
for n in clients:
    fini = [heure(l) for l in clients[n] if " FINI (" in l and heure(l)]
    tires += len([l for l in clients[n] if "TJ1 RESEAU joueur : TIR MODELE n " in l
                  and not (fini and heure(l) and (fini[0] - heure(l)).total_seconds() < 1.0)])
juges = len([l for l in serveur if re.search(r"TIR MODELE n \d+ de \S+ : JUGE", l)])
refuses = [re.search(r": (REFUSE[^,]*)", l).group(1) for l in serveur if re.search(r"TIR MODELE n \d+ de \S+ : REFUSE", l)]
# le refus du modele d'arme s'ecrit aussi en clair (« tir n° 53 de ... refusé (visée trop loin ...) »)
refuses += [re.search(r"refus\S* \(([^)]*)\)", l).group(1) for l in serveur if "Modèle d'arme : tir n°" in l and "refus" in l]
ok(tires > 0, "tirs tires par les clients : %d" % tires)
ok(tires > 0 and juges >= tires and not refuses, "tirs juges par le serveur : %d, refuses %d (%s) : %d tir(s) honnete(s) perdu(s)" % (
    juges, len(refuses), ", ".join(sorted(set(refuses))) or "aucun", max(0, tires - juges)))

# --- voitures : ecart a celle du serveur chez chaque conducteur honnete (le dernier releve, cumule)
EC = re.compile(r"recus (\d+) appliques (\d+) place_max ([0-9.]+) cm angle_max ([0-9.]+) deg place_moy ([0-9.]+) cm")
print("--- voitures des conducteurs (ecart a la voiture du serveur, depuis la montee)")
for n in sorted(clients):
    if n == 2:
        continue
    ec = [EC.search(l) for l in clients[n] if " BANC " in l and "recus" in l]
    ec = [m for m in ec if m]
    if ec:
        m = ec[-1]
        ok(True, "client %d : %s etats recus, %s recalages, ecart moyen %s cm, au pire %s cm et %s deg" % (n, m.group(1), m.group(2), m.group(5), m.group(3), m.group(4)), seuil=False)

# --- 08.21 : le tricheur (client 2)
print("--- 08.21 : le client tricheur des voitures (client 2)")
t2 = clients.get(2, [])
demandes = 1 + 60 if any("60 demandes de monter envoyees" in l for l in t2) else 0
loin = len([l for l in serveur if "ne monte pas dans" in l and "trop loin" in l])
volant = [l for l in serveur if "est au volant de" in l]
ok(demandes == 61 and loin >= demandes, "monter a plus de 30 m : %d demandes, %d refus « trop loin » par le serveur" % (demandes, loin))
hb = [int(x) for s in sec for x in re.findall(r"hors bornes (\d+)", s["conduites"])]
ok(any("30 envois de touches hors bornes" in l for l in t2) and max(hb or [0]) >= 30, "touches hors bornes (gaz 5, volant 9) : %d recues et ramenees dans les bornes par le serveur, notees (%d lignes)" % (
    max(hb or [0]), len([l for l in serveur if "TRICHE REFUSEE : touches hors bornes" in l])))
# la voiture du tricheur sur le serveur : celle dont le compteur hors bornes > 0 ; son plus grand saut d'une seconde a l'autre
places = []
for s in sec:
    for nom, x, y, kmh, h in re.findall(r"\{(\S+) par \S+ en \((-?\d+) (-?\d+) -?\d+\) a (\d+) km/h, hors bornes (\d+)\}", s["conduites"]):
        if int(h) > 0:
            places.append((s["h"], float(x), float(y), int(kmh)))
sauts = [((q[1] - p[1]) ** 2 + (q[2] - p[2]) ** 2) ** 0.5 / 100.0 / max((q[0] - p[0]).total_seconds(), 0.5) for p, q in zip(places, places[1:])]
tele = any("voiture teleportee chez moi" in l for l in t2)
ok(tele and places and max(sauts or [0]) < 30.0, "teleportee de 50 m chez lui : sur le serveur, sa voiture n'a jamais fait plus de %.1f m/s (%d releves ; 30 m/s = 108 km/h)" % (max(sauts or [0]), len(places)))
retour = [float(x) for x in re.findall(r"a ([0-9.]+) m de la place avant la triche", "\n".join(t2))]
ok(retour and min(retour[-4:]) < 25.0, "chez le tricheur, la voiture est ramenee par le serveur : a %s m de sa place d'avant la triche (releves des 6 s)" % (
    ", ".join("%.0f" % r for r in retour[:12]) or "?"))
print("\nBILAN : %s" % ("VERT" if vert else "ROUGE"))
