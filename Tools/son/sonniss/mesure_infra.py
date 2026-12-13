"""Part d'energie sous 20 Hz et sous 40 Hz de chaque fichier produit (inaudible, mais prend de la place sous la crete)."""
import sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

res = {}
for dossier in ("courts", "candidats", "boucles", "passages"):
    for f in sorted(os.listdir(os.path.join(SONS, dossier))):
        x = decoder(os.path.join(SONS, dossier, f), 1)
        n = max(len(x), 4 * SR)
        X = np.abs(np.fft.rfft(x, n)) ** 2
        fr = np.fft.rfftfreq(n, 1.0 / SR)
        tot = X.sum() + 1e-30
        p20 = 100 * X[fr < 20].sum() / tot
        p40 = 100 * X[fr < 40].sum() / tot
        # crete apres retrait de tout ce qui est sous 20 Hz
        Xc = np.fft.rfft(x, n)
        Xc[fr < 20] = 0
        y = np.fft.irfft(Xc, n)[: len(x)]
        gagne = db(np.max(np.abs(x))) - db(np.max(np.abs(y)))
        res[f] = (p20, p40, gagne)
        if p20 > 10 or p40 > 40:
            print("%-42s sous 20 Hz : %4.0f %%   sous 40 Hz : %4.0f %%   crete liberee sans le < 20 Hz : %+.1f dB" % (f, p20, p40, gagne))
with open(os.path.join(TRAVAIL, "mesures", "infra.json"), "w", encoding="utf-8") as fo:
    json.dump(res, fo, indent=1)
