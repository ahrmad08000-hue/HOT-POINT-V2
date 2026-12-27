"""Lit le dernier CSV du moteur ecrit par controle_vitesse_partie : temps moyen par essai, puis ce qui change sur la carte graphique.

  python -I -B Tools/joueur/bilan_vitesse_partie.py [essai_A essai_B]     (noms avec _ a la place des espaces)
"""
import csv
import glob
import os
import sys

csv.field_size_limit(10**9)
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
f = max(glob.glob(RACINE + "/Saved/Profiling/CSV/*.csv"), key=os.path.getmtime)
lignes = list(csv.reader(open(f, encoding="utf-8", errors="replace")))
tete = max((l for l in lignes if "FrameTime" in l), key=len)
place = {n: i for i, n in enumerate(tete)}
images = [l for l in lignes if "FrameTime" not in l and len(l) > 10]


def moyenne(a, b, nom):
    v = []
    for l in images[a:b]:
        try:
            v.append(float(l[place[nom]]))
        except (ValueError, IndexError):
            pass
    return sum(v) / len(v) if v else 0.0


essais = {}
for k, l in enumerate(images):
    for e in l[place["EVENTS"]].split(";"):
        if "CsvEvent depart_" in e:
            essais[e.split("CsvEvent ")[1].split("##")[0]] = (max(0, k - 130), k)
print(os.path.basename(f))
for n, (a, b) in essais.items():
    print("%-34s" % n, " ".join("%s %.2f" % (c, moyenne(a, b, c)) for c in ("FrameTime", "GameThreadTime", "RenderThreadTime", "RHIThreadTime", "GPUTime")))
if len(sys.argv) == 3:
    A, B = essais[sys.argv[1]], essais[sys.argv[2]]
    ecarts = sorted(((moyenne(*A, g) - moyenne(*B, g), moyenne(*A, g), g) for g in tete if g.startswith("GPU")), key=lambda x: -abs(x[0]))[:14]
    for e, v, g in ecarts:
        print("%+.2f ms (%.2f) %s" % (e, v, g))
