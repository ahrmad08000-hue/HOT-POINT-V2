"""Detail des deux sons etroits trouves dans l'ambiance de quai (60,7 s a 2,56 kHz ; 35-36 s a 3,46 kHz)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

ch = trouver("Transit Tunes", "Whistle")
x = decoder(ch, 1)


def bande(x, f0, f1):
    X = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1.0 / SR)
    X[(f < f0) | (f > f1)] = 0
    return np.fft.irfft(X, len(x))


for (t0, t1, f0, f1) in [(58.0, 64.0, 2200, 3000), (33.0, 39.0, 3200, 3700), (58.0, 64.0, 1000, 12000), (33.0, 39.0, 1000, 12000)]:
    seg = x[int(t0 * SR): int(t1 * SR)]
    xb = bande(seg, f0, f1)
    e = enveloppe(xb, 0.05)
    print("bande %d-%d Hz, de %.0f a %.0f s, par 50 ms :" % (f0, f1, t0, t1))
    d = [int(round(db(v))) for v in e]
    for k in range(0, len(d), 40):
        print("   %6.2f : %s" % (t0 + k * 0.05, " ".join("%d" % v for v in d[k:k + 40])))
# harmoniques du son a 60,7 s
seg = x[int(60.6 * SR): int(60.95 * SR)]
s = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2
f = np.fft.rfftfreq(len(seg), 1.0 / SR)
ordre = np.argsort(s)[::-1]
pics = []
for i in ordre:
    if f[i] < 300:
        continue
    if all(abs(f[i] - p[0]) > 40 for p in pics):
        pics.append((f[i], 10 * np.log10(s[i])))
    if len(pics) >= 8:
        break
print("pics au-dessus de 300 Hz a 60,6-60,95 s :", "  ".join("%.0f Hz (%.0f dB)" % p for p in pics))
