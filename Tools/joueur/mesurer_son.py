# Session Joueur (TJ1) : mesure un enregistrement du son du jeu (WAV ecrit par controle_pack.py), hors Unreal.
# La preuve « sans oreille » que les tirs s'entendent : le niveau pendant les tirs compare au niveau juste avant.
#   python -I -B Tools/joueur/mesurer_son.py <fichier.wav> <seconde du premier tir>
import math
import struct
import sys
import wave


def niveaux(chemin, pas=0.1):
    w = wave.open(chemin, "rb")
    voies, octets, cadence, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
    brut = w.readframes(n)
    w.close()
    if octets != 2:
        raise RuntimeError("echantillons de %d octets : format non prevu" % octets)
    ech = struct.unpack("<%dh" % (len(brut) // 2), brut)
    bloc = int(cadence * pas) * voies
    sortie = []
    for i in range(0, len(ech) - bloc + 1, bloc):
        m = ech[i:i + bloc]
        sortie.append((i / voies / cadence, math.sqrt(sum(v * v for v in m) / len(m)) / 32768.0, max(abs(v) for v in m) / 32768.0))
    return sortie, n / cadence, cadence, voies


def db(v):
    return 20 * math.log10(v) if v > 1e-6 else -120.0


if __name__ == "__main__":
    chemin, t_tir = sys.argv[1], float(sys.argv[2])
    blocs, duree, cadence, voies = niveaux(chemin)
    avant = [b for b in blocs if 0.3 <= b[0] < t_tir - 0.3]
    pendant = [b for b in blocs if t_tir - 0.1 <= b[0]]
    print("enregistrement : %.1f s, %d Hz, %d voies" % (duree, cadence, voies))
    if not avant or not pendant:
        print("fenetres vides : rien a comparer")
        sys.exit(2)
    ma = sum(b[1] for b in avant) / len(avant)
    pa = max(b[2] for b in avant)
    mp = sum(b[1] for b in pendant) / len(pendant)
    pp = max(b[2] for b in pendant)
    print("avant les tirs   : niveau moyen %.1f dB, crete %.1f dB" % (db(ma), db(pa)))
    print("pendant les tirs : niveau moyen %.1f dB, crete %.1f dB" % (db(mp), db(pp)))
    seuil = max(2 * pa, 0.05)       # un coup net : une crete au moins 6 dB au-dessus de la plus forte crete d'avant les tirs
    debuts = [b[0] for a, b in zip([(0, 0, 0)] + pendant, pendant) if b[2] > seuil and a[2] <= seuil]
    print("coups nets (cretes a plus de %.1f dB) : %d, aux secondes %s" % (db(seuil), len(debuts), ", ".join("%.1f" % t for t in debuts)))
    print("VERDICT : " + ("les tirs s'entendent (au moins 10 dB au-dessus du fond)" if db(pp) - db(pa) >= 10 and pp > 0.05 else "PAS DE SON DE TIR NET"))
