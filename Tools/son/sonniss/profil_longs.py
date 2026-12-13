"""Profil des fichiers longs candidats : niveau par seconde (dB, mono), spectre, canaux.
Usage : python -I profil_longs.py [filtre]"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

CANDIDATS = [
    ("Church Bells", "Near Distance"), ("Church Bells", "Far Distance"),
    ("Vox Hominis", "Panting"),
    ("City Rain", "RAINConc"), ("Interior Wind Rain", "Heavy Rain on Window"),
    ("Urban Life Exteriors", "City Courtyard"), ("Urban Life Exteriors", "City Nightlife"), ("Urban Life Exteriors", "Baltimore"),
    ("Sonik Sound Library - Urban Life", "Valdemoro"), ("Sonik Sound Library - Urban Life", "Madrid"),
    ("Basic Transportation", "AMBTraf_Downtown"), ("Basic Transportation", "BOATMotr"),
    ("Storms Lakes", "AMBPark_Berlin"), ("Storms Lakes", "WATRLap"),
    ("Rocky Coast", "Pebble Beach"), ("Rocky Coast", "Soft Waves"),
    ("Bars & Restaurants", "Bar E"), ("Bars & Restaurants", "Food Court"),
    ("Ship Repair", "Crane"), ("Ship Repair", "Factory Hall"),
    ("East Coast America", "Electricity Hum"), ("Fridge Hums", "Deep Fridge"), ("InMotionAudio - Arc", "Buzz27"),
    ("Pass-By", "Multiple Cars"), ("Pass-By", "Pass By Train"), ("Pass-By", "Tram"), ("Pass-By", "Freight Truck"),
    ("Motorcycles - Kawasaki", "Pass By Fast"), ("Motorcycles - Kawasaki", "Engine Start Leave"),
    ("Motorcycles - Honda", "Approach Fast"), ("Motorcycles - Honda", "Engine Start Tires"),
    ("Transit Tunes", "Whistle"),
    ("Flip Flops", "FFG002"), ("Flip Flops", "FFW003"),
    ("Haunting Ambiences Vol. 3", "Metal Bangs"), ("Haunting Ambiences Vol. 3", "Wooden Hit"),
    ("Fireworks FX", "powerful explosions"), ("Fireworks Ambience", "Distant Fireworks"),
    ("Melee Weapons", "WHIP"),
]

filtre = sys.argv[1].lower() if len(sys.argv) > 1 else ""
for bibli, mot in CANDIDATS:
    if filtre and filtre not in (bibli + " " + mot).lower():
        continue
    ch = trouver(bibli, mot)
    x = decoder(ch, 1)
    n = len(x)
    env1 = enveloppe(x, 1.0)
    env01 = enveloppe(x, 0.1)
    g, b, m, a, ta = parts_spectre(x[: min(n, SR * 120)])
    print("== %s | %s" % (bibli, os.path.basename(ch)[:80]))
    print("   duree %.1f s  crete %.1f dB  moyen %.1f dB  | grave %.0f bas %.0f med %.0f aigu %.0f t.aigu %.0f"
          % (n / SR, db(np.max(np.abs(x))), db(np.sqrt(np.mean(x ** 2))), g, b, m, a, ta))
    niv = [int(round(db(v))) for v in env1]
    for k in range(0, len(niv), 30):
        print("   %4d s : %s" % (k, " ".join("%d" % v for v in niv[k:k + 30])))
    d01 = np.array([db(v) for v in env01])
    print("   tranches de 0,1 s : mediane %.1f  10%% %.1f  90%% %.1f  max %.1f" % (
        np.median(d01), np.percentile(d01, 10), np.percentile(d01, 90), d01.max()))
