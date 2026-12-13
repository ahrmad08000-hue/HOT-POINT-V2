"""Recherche d'un sifflet (son etroit et fort entre 1,5 et 6 kHz) dans l'ambiance de quai de gare, et detail du papier journal."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

ch = trouver("Transit Tunes", "Whistle")
x = decoder(ch, 1)
N = 2400
nb = len(x) // N
f = np.fft.rfftfreq(N, 1.0 / SR)
sel = (f >= 1500) & (f <= 6000)
lignes = []
for k in range(nb):
    s = np.abs(np.fft.rfft(x[k * N:(k + 1) * N] * np.hanning(N))) ** 2
    sb = s[sel]
    i = int(np.argmax(sb))
    pic = sb[max(0, i - 2): i + 3].sum()
    med = np.median(sb) * 5 + 1e-20
    lignes.append((k * N / SR, 10 * np.log10(pic + 1e-20), 10 * np.log10(pic / med), f[sel][i],
                   10 * np.log10(sb.sum() / (s[f >= 100].sum() + 1e-20))))
lignes = np.array(lignes)
print("niveau du pic 1,5-6 kHz par seconde (max), rapport pic/mediane (dB), frequence :")
for t in range(0, int(len(x) / SR)):
    blk = lignes[(lignes[:, 0] >= t) & (lignes[:, 0] < t + 1)]
    j = int(np.argmax(blk[:, 1]))
    if blk[j, 2] > 25:
        print("  %3d s : pic %.1f dB  rapport %.0f dB  %.0f Hz  part de la bande %.0f dB" % (t, blk[j, 1], blk[j, 2], blk[j, 3], blk[j, 4]))
print("les 15 tranches aux pics les plus forts :")
for j in np.argsort(lignes[:, 1])[::-1][:15]:
    print("  %.2f s : pic %.1f dB  rapport %.0f dB  %.0f Hz" % tuple(lignes[j, :4]))
# spectre du passage fort 90-93 s
seg = x[int(90.5 * SR): int(93 * SR)]
print("passage fort 90,5-93 s : parts", ["%.0f" % v for v in parts_spectre(seg)])

ch = trouver("Paper Foley", "Newspaper")
x = decoder(ch, 1)
for seuil in (-44.0, -40.0):
    evts, _ = silencedetect(ch, seuil, 0.05)
    print("journal, seuil %.0f dB :" % seuil, " ".join("%.2f-%.2f" % e for e in evts))
