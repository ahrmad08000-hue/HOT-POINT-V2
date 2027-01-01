"""DA11 : temps d'image médians (ms) de chaque relevé CsvProfile, dans l'ordre où ils ont été faits.

  python -I -B Tools/graphismes/essai_rendu/lire_csv.py [heure_unix]      (seulement les relevés faits après cette heure)
"""
import csv
import glob
import os
import statistics
import sys

csv.field_size_limit(10 ** 9)
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
COLONNES = ("FrameTime", "GameThreadTime", "RenderThreadTime", "GPUTime")

depuis = float(sys.argv[1]) if len(sys.argv) > 1 else 0
fichiers = glob.glob(os.path.join(RACINE, "Saved", "Profiling", "CSV", "*.csv"))
for fichier in sorted((f for f in fichiers if os.path.getmtime(f) > depuis), key=os.path.getmtime):
    with open(fichier, encoding="utf-8", errors="replace") as f:
        lignes = list(csv.reader(f))
    entete = [ligne for ligne in lignes if "FrameTime" in ligne][-1]
    rangs = {n: entete.index(n) for n in COLONNES if n in entete}
    valeurs = {n: [] for n in rangs}
    for ligne in lignes[1:]:
        try:
            for nom, i in rangs.items():
                valeurs[nom].append(float(ligne[i]))
        except (ValueError, IndexError):
            continue
    resume = " ".join("%s %.2f" % (n.replace("Time", "").replace("Thread", ""), statistics.median(v[5:] or v))
                      for n, v in valeurs.items() if v)
    print(os.path.basename(fichier), len(valeurs.get("FrameTime", [])), "images |", resume)
