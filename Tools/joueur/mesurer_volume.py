# Session Joueur (TJ1) : niveau des trois enregistrements de controle_volume.py (hors Unreal) et rapports entre eux.
#   python -I -B Tools/joueur/mesurer_volume.py [dossier]      (defaut : Saved/Claude/TJ1/volume)
# Un volume regle a 20 % doit donner un niveau d'environ 0,2 fois (-14 dB) celui a 100 %.
import math
import os
import struct
import sys
import wave

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
dossier = sys.argv[1] if len(sys.argv) > 1 else os.path.join(RACINE, "Saved", "Claude", "TJ1", "volume")


def niveau(nom):
    chemin = os.path.join(dossier, nom + ".wav")
    if not os.path.exists(chemin):
        return None
    w = wave.open(chemin, "rb")
    voies, octets, n = w.getnchannels(), w.getsampwidth(), w.getnframes()
    brut = w.readframes(n)
    w.close()
    if octets != 2 or n == 0:
        return None
    v = struct.unpack("<%dh" % (len(brut) // 2), brut)
    # niveau efficace et crete, sur tout l'enregistrement
    eff = math.sqrt(sum(x * x for x in v) / len(v)) / 32768.0
    crete = max(abs(x) for x in v) / 32768.0
    return eff, crete, n / float(w.getframerate() if False else 48000)


ref = niveau("volumes_100")
for nom in ("volumes_100", "general_20", "retour_100"):
    r = niveau(nom)
    if r is None:
        print("%s : enregistrement absent ou illisible" % nom)
        continue
    rapport = (r[0] / ref[0]) if ref and ref[0] > 0 else float("nan")
    db = 20 * math.log10(rapport) if rapport > 0 else float("-inf")
    print("%s : niveau efficace %.5f, crete %.3f, rapport a 100 %% = %.3f (%.1f dB)" % (nom, r[0], r[1], rapport, db))
