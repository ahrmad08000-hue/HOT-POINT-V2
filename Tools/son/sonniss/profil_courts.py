"""Profil des sons courts candidats : crete, bruit de fond, evenements trouves par silencedetect.
Usage : python -I profil_courts.py [filtre]"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

CANDIDATS = [
    ("Cinematic Fight", "4 x Punch"),
    ("Foley T-Shirt", "ClothMovement24"), ("Foley T-Shirt", "ClothMovement29"), ("Foley T-Shirt", "SinglePats04"),
    ("InMotionAudio - Velcro", "VelcroRip29"), ("InMotionAudio - Velcro", "VelcroSqueeze01"),
    ("Instrument Case", "CaseDown_Concrete12"), ("Instrument Case", "Case_Closed06"), ("Instrument Case", "Handle_Movement15"),
    ("Antique Luggage", "Rumaging"), ("Antique Luggage", "Being Locked"), ("Antique Luggage", "Opening and Closing"),
    ("Climbing Gear", "Screwing Lock"), ("Climbing Gear", "Flicking Carabiner"),
    ("Antique Small Metals", "Tinkering Antique Lock"), ("Antique Small Metals", "Measuring Tape"), ("Antique Small Metals", "Blowtorch"),
    ("HD Lock And Mechanism", "Click Deep Mechanism Latch"), ("HD Lock And Mechanism", "Counting Machine"),
    ("HD Lock And Mechanism", "Tape Measure"), ("HD Lock And Mechanism", "Spring Wire"),
    ("Paper Foley", "A4 Printing"), ("Paper Foley", "Encyclopedia"), ("Paper Foley", "Newspaper"),
    ("HD Game Materials", "Metal Old File"),
    ("Fantasy Game 2", "Canvas Bag"),
    ("Car Foley", "FAN SPEED DIAL"), ("Car Foley", "CUP HOLDER"), ("Car Foley", "LIGHTING CONTROL"),
    ("USA Hotel", "StairWellDoor"), ("USA Hotel", "LightSwitch"),
    ("Mad Mustang", "Car Door Open and Close"),
    ("Motorcycles - Kawasaki", "Keys In Out"), ("Motorcycles - Kawasaki", "Horn Single"), ("Motorcycles - Honda", "Horn Long"),
    ("Medical Thermometer", "Thermometer_Beep11"), ("Medical Thermometer", "ButtonPress_Beep03"),
    ("Board Game", "UIClick"),
    ("Antique Typewriter", "Carriage Movement"), ("Antique Telephone", "Rotary Dial"),
    ("Melee Weapons", "METAL SWING HIT"), ("Melee Weapons", "SWING IMPACTS"),
    ("Sinister Textures 5", "Concrete_MetalPipe"),
    ("Antique Books", "Falling Over"),
    ("Casino Cards", "Pick Up Multiple"), ("Casino Cards", "Dealing"),
    ("Vintage Radio", "Power Button"), ("Vintage Radio", "Mode Select"),
    ("Designed Ice", "surface cracking"), ("Designed Ice", "ice block snapping"), ("Designed Ice", "crushed"),
    ("Elemental Mutation", "GLASMvmt"),
    ("Barbershop Vol. 1", "Foot Pump"),
    ("Vox Hominis", "Whistle Male"),
]

filtre = sys.argv[1].lower() if len(sys.argv) > 1 else ""
for bibli, mot in CANDIDATS:
    if filtre and filtre not in (bibli + " " + mot).lower():
        continue
    ch = trouver(bibli, mot)
    x = decoder(ch, 1)
    env = enveloppe(x, 0.005)
    crete = db(np.max(np.abs(x)))
    fond = db(np.percentile(env, 10))
    seuil = max(fond + 12.0, crete - 45.0)
    evts, total = silencedetect(ch, seuil, 0.06)
    g, b, m, a, ta = parts_spectre(x)
    print("== %s | %s" % (bibli, os.path.basename(ch)[:70]))
    print("   duree %.2f s  crete %.1f dB  fond(10%%) %.1f dB  seuil %.1f dB  grave %.0f bas %.0f med %.0f aigu %.0f t.aigu %.0f"
          % (len(x) / SR, crete, fond, seuil, g, b, m, a, ta))
    for d, f in evts[:40]:
        seg = x[int(d * SR): int(f * SR)]
        if len(seg) == 0:
            continue
        print("     evt %7.3f -> %7.3f  (%.3f s)  crete %.1f dB  moyen %.1f dB"
              % (d, f, f - d, db(np.max(np.abs(seg))), db(np.sqrt(np.mean(seg ** 2)))))
    if len(evts) > 40:
        print("     ... %d evenements" % len(evts))
