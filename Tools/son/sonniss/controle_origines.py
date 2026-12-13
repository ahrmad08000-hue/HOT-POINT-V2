"""Deux controles sur les passages retenus des fichiers d'origine (lus a leur frequence d'origine, sans rien changer) :
1. saturation : nombre d'echantillons colles au maximum (>= 99,9 % de la pleine echelle) ;
2. perte au passage en mono : niveau de (G+D)/2 compare a la moyenne des puissances de G et D (0 dB = identiques,
   3 dB = sans rapport, plus = canaux en opposition)."""
import sys, os, json, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

with open(os.path.join(TRAVAIL, "mesures", "tableau.json"), encoding="utf-8") as f:
    lignes = json.load(f)
inv = {}
with open(os.path.join(TRAVAIL, "mesures", "inventaire.csv"), encoding="utf-8-sig") as f:
    next(f)
    for l in f:
        c = l.rstrip("\n").split(";")
        inv[(c[0], c[1])] = (int(c[3]), int(c[5]))
res = {}
for l in lignes:
    if l["canaux"] != "mono" and l["genre"] != "courts":
        continue
    can, fe = inv[(l["bibli"], l["origine"])]
    ch = os.path.join(BANQUE, l["bibli"], l["origine"])
    debut = float(l.get("debut", 0.0))
    duree = float(l.get("longueur", l["duree"])) if l["genre"] == "boucles" else float(l["duree"])
    r = subprocess.run(["ffmpeg", "-v", "error", "-threads", "1", "-ss", "%.4f" % debut, "-t", "%.4f" % duree, "-i", ch,
                        "-f", "f32le", "-"], capture_output=True)
    x = np.frombuffer(r.stdout, dtype=np.float32).astype(np.float64).reshape(-1, can)
    colles = int(np.sum(np.abs(x) >= 0.999))
    pk = db(np.max(np.abs(x)))
    perte = None
    if can == 2:
        p_lr = np.mean(x[:, 0] ** 2 + x[:, 1] ** 2) / 2.0
        p_m = np.mean(((x[:, 0] + x[:, 1]) / 2.0) ** 2)
        perte = 10 * np.log10(p_lr / (p_m + 1e-30))
    res[l["fichier"]] = dict(colles=colles, crete_origine=pk, perte_mono=perte, canaux_origine=can, frequence_origine=fe)
    if colles > 0 or (perte is not None and perte > 4.0):
        print("%-40s origine %d canal(aux) %d Hz | crete %.2f dB | echantillons colles au maximum : %d | perte en mono : %s" % (
            l["fichier"], can, fe, pk, colles, "%.1f dB" % perte if perte is not None else "-"))
with open(os.path.join(TRAVAIL, "mesures", "origines.json"), "w", encoding="utf-8") as f:
    json.dump(res, f, indent=1)
pertes = [v["perte_mono"] for v in res.values() if v["perte_mono"] is not None]
print("perte en mono : mediane %.1f dB, max %.1f dB sur %d fichiers" % (np.median(pertes), max(pertes), len(pertes)))
