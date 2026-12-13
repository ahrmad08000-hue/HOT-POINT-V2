"""Controle des coutures des boucles : saut entre le dernier et le premier echantillon, compare aux sauts ordinaires
du fichier ; niveau des 50 dernieres et 50 premieres ms ; ecart de niveau sur une demi-seconde."""
import sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

res = {}
for dossier in ("boucles", "candidats"):
    for f in sorted(os.listdir(os.path.join(SONS, dossier))):
        if "_boucle" not in f:
            continue
        x = decoder(os.path.join(SONS, dossier, f), 2)
        d = np.abs(np.diff(x, axis=0)).max(axis=1)
        saut = float(np.abs(x[0] - x[-1]).max())
        p999 = float(np.percentile(d, 99.9))
        med = float(np.median(d))
        m = x.mean(axis=1)
        n50, n500 = int(0.05 * SR), int(0.5 * SR)
        fin50, deb50 = db(np.sqrt(np.mean(m[-n50:] ** 2))), db(np.sqrt(np.mean(m[:n50] ** 2)))
        ec = db(np.sqrt(np.mean(m[-n500:] ** 2))) - db(np.sqrt(np.mean(m[:n500] ** 2)))
        # la boucle jouee deux fois : niveau par 50 ms autour de la couture, pointe la plus forte
        tour = np.concatenate([m[-n500:], m[:n500]])
        e = np.sqrt(np.mean(tour[: (len(tour) // n50) * n50].reshape(-1, n50) ** 2, axis=1))
        dbs = [db(v) for v in e]
        ok = saut <= p999
        # niveau de la zone du fondu (premiere seconde) compare aux deux secondes qui suivent et a la derniere seconde
        z1 = db(np.sqrt(np.mean(m[:SR] ** 2)))
        z2 = db(np.sqrt(np.mean(m[SR:3 * SR] ** 2))) if len(m) > 3 * SR else z1
        z3 = db(np.sqrt(np.mean(m[-SR:] ** 2)))
        print("      zone du fondu : 1re seconde %.1f dB ; les 2 s suivantes %.1f dB ; derniere seconde %.1f dB" % (z1, z2, z3))
        res[f] = dict(saut=saut, saut_ordinaire_999=p999, saut_median=med, ecart_demi_seconde=ec, fin_50ms=fin50, debut_50ms=deb50,
                      saut_ok=bool(ok), fondu_1s=z1, apres_2s=z2, derniere_1s=z3)
        print("%-40s saut %.4f (ordinaire : mediane %.4f, 99,9 %% %.4f) %s | 50 ms fin %.1f dB, debut %.1f dB | demi-seconde %+.2f dB"
              % (f, saut, med, p999, "OK" if ok else "A VOIR", fin50, deb50, ec))
        print("      niveau par 50 ms, 0,5 s avant et apres la couture : " + " ".join("%.0f" % v for v in dbs))
with open(os.path.join(TRAVAIL, "mesures", "coutures.json"), "w", encoding="utf-8") as fo:
    json.dump(res, fo, indent=1)
