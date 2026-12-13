"""Instant precis des premiers coups des trois cloches proches (enveloppe glissante de 4 ms, pas de 2 ms)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

ch = trouver("Church Bells", "Near Distance")
x = decoder(ch, 1)
for t0 in (1.62, 15.26, 23.28):
    ts = np.arange(t0 - 0.08, t0 + 0.04, 0.002)
    d = []
    for t in ts:
        s = x[int(t * SR): int((t + 0.004) * SR)]
        d.append(db(np.sqrt(np.mean(s ** 2))))
    d = np.array(d)
    ref = np.median(d[:15])
    k = None
    for i in range(len(d) - 5):
        if np.all(d[i:i + 5] > ref + 10.0):
            k = i
            break
    print("coup vers %.2f s : niveau avant %.1f dB ; hausse durable de 10 dB a partir de %.3f s" % (t0, ref, ts[k] if k is not None else -1))
    print("   " + " ".join("%d" % v for v in d))
