"""Mesures musicales d'un fichier (sans l'ecouter) : tempo fin, tonalite, volume ressenti (LUFS), crete vraie,
et, avec --notes, la note de chaque coup d'un signal court (pour relever un motif).
Usage : python analyse_musique.py [--notes] fichier1.mp3 fichier2.mp3 ...
Demande ffmpeg dans le PATH et numpy (python de Blender). Complete analyse_son.py (niveau et equilibre)."""
import os
import re
import subprocess
import sys

import numpy as np

SR = 11025
NOMS = ["do", "do#", "re", "re#", "mi", "fa", "fa#", "sol", "sol#", "la", "la#", "si"]
# profils de Krumhansl et Kessler (poids de chaque note dans une tonalite majeure / mineure)
MAJEUR = np.array([6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88])
MINEUR = np.array([6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17])


def lire(chemin):
    cmd = ["ffmpeg", "-v", "error", "-i", chemin, "-ac", "1", "-ar", str(SR), "-f", "s16le", "-"]
    brut = subprocess.run(cmd, capture_output=True).stdout
    return np.frombuffer(brut, dtype=np.int16).astype(np.float32) / 32768.0


def lufs(chemin):
    """Volume ressenti integre (LUFS) et crete vraie (dBTP), par le filtre ebur128 de ffmpeg (norme EBU R128)."""
    cmd = ["ffmpeg", "-nostats", "-hide_banner", "-i", chemin, "-filter_complex", "ebur128=peak=true", "-f", "null", "-"]
    err = subprocess.run(cmd, capture_output=True).stderr.decode("utf-8", "replace")
    fin = err[err.rfind("Summary:"):] if "Summary:" in err else ""
    i = re.search(r"I:\s*(-?[\d.]+)\s*LUFS", fin)
    p = re.search(r"Peak:\s*(-?[\d.]+)\s*dBFS", fin)
    return (float(i.group(1)) if i else float("nan")), (float(p.group(1)) if p else float("nan"))


def enveloppe(x, pas=64):
    trames = len(x) // pas
    env = np.sqrt(np.mean(x[: trames * pas].reshape(trames, pas) ** 2, axis=1))
    att = np.maximum(0.0, np.diff(env))
    return att, SR / pas


def tempo(x):
    """Tempo par autocorrelation de l'enveloppe d'attaques, entre 60 et 180, affine par parabole."""
    att, fe = enveloppe(x)
    att = att - att.mean()
    n = len(att)
    if n < int(fe * 4):
        return 0.0, 0.0
    spec = np.fft.rfft(att, 2 * n)
    ac = np.fft.irfft(np.abs(spec) ** 2)[:n]
    ac = ac / (ac[0] + 1e-12)
    mini, maxi = int(fe * 60 / 180), min(int(fe * 60 / 60), n - 2)
    k = int(np.argmax(ac[mini:maxi])) + mini
    a, b, c = ac[k - 1], ac[k], ac[k + 1]
    d = 0.5 * (a - c) / (a - 2 * b + c) if (a - 2 * b + c) != 0 else 0.0
    return 60.0 * fe / (k + d), float(b)


def chroma(x, fen=8192, saut=2048, fmin=65.0, fmax=2000.0):
    """Energie par note (12 classes), la4 = 440 Hz."""
    f = np.fft.rfftfreq(fen, 1.0 / SR)
    ok = (f >= fmin) & (f <= fmax)
    classe = (np.round(69 + 12 * np.log2(f[ok] / 440.0)).astype(int)) % 12
    w = np.hanning(fen)
    c = np.zeros(12)
    for i in range(0, max(1, len(x) - fen), saut):
        mag = np.abs(np.fft.rfft(x[i:i + fen] * w))[ok] if len(x) >= i + fen else None
        if mag is None:
            break
        np.add.at(c, classe, np.sqrt(mag))
    return c


def tonalite(x):
    c = chroma(x)
    if c.sum() <= 0:
        return []
    res = []
    for t in range(12):
        res.append((float(np.corrcoef(np.roll(MAJEUR, t), c)[0, 1]), NOMS[t] + " majeur"))
        res.append((float(np.corrcoef(np.roll(MINEUR, t), c)[0, 1]), NOMS[t] + " mineur"))
    res.sort(reverse=True)
    return res[:3], c


def note_de(seg):
    """Note la plus probable d'un court extrait : somme des 5 premiers harmoniques, de sol1 a do6."""
    fen = 4096
    if len(seg) < fen:
        seg = np.concatenate([seg, np.zeros(fen - len(seg), dtype=seg.dtype)])
    mag = np.abs(np.fft.rfft(seg[:fen] * np.hanning(fen)))
    res = []
    for midi in range(43, 85):
        f0 = 440.0 * 2 ** ((midi - 69) / 12.0)
        s = 0.0
        for hmc in range(1, 6):
            k = int(round(hmc * f0 * fen / SR))
            if k + 1 < len(mag):
                s += max(mag[k - 1], mag[k], mag[k + 1]) / hmc
        res.append((s, midi, f0))
    res.sort(reverse=True)
    return res[:2]


def notes_des_coups(x):
    """Reperer les coups (attaques fortes) et donner la note de chacun."""
    att, fe = enveloppe(x, 128)
    seuil = att.max() * 0.25
    coups, dernier = [], -1e9
    for i in range(1, len(att) - 1):
        if att[i] > seuil and att[i] >= att[i - 1] and att[i] >= att[i + 1] and (i - dernier) / fe > 0.18:
            coups.append(i)
            dernier = i
    lignes = []
    for i in coups:
        deb = int((i + 2) * 128 + 0.03 * SR)
        meilleurs = note_de(x[deb:deb + 4096])
        txt = " ou ".join("%s%d (%.0f Hz)" % (NOMS[m % 12], m // 12 - 1, f0) for _, m, f0 in meilleurs)
        lignes.append("      coup a %.2f s : %s" % (i * 128 / SR, txt))
    return lignes


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if a != "--notes"]
    avec_notes = "--notes" in sys.argv
    print("%-30s %6s %7s %7s | %6s %5s | %s" % ("fichier", "duree", "LUFS", "crete", "tempo", "force", "tonalite (3 plus probables)"))
    for ch in args:
        x = lire(ch)
        i, p = lufs(ch)
        bpm, force = tempo(x)
        ton, c = tonalite(x)
        print("%-30s %5.1fs %7.1f %7.1f | %6.1f %5.2f | %s" % (
            os.path.basename(ch)[:30], len(x) / SR, i, p, bpm, force,
            ", ".join("%s (%.2f)" % (n, s) for s, n in ton)))
        fort = np.argsort(c)[::-1][:5]
        print("      notes les plus presentes : " + " ".join(NOMS[k] for k in fort))
        if avec_notes:
            for ligne in notes_des_coups(x):
                print(ligne)
