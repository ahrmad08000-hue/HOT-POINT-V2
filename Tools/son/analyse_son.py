"""Mesures simples d'un fichier son (sans l'ecouter) : niveau, equilibre grave/aigu, tempo, force du rythme.
Usage : python analyse_son.py fichier1.mp3 fichier2.mp3 ...
Demande ffmpeg dans le PATH et numpy (python de Blender)."""
import subprocess
import sys
import os
import numpy as np

SR = 11025


def lire(chemin):
    cmd = ["ffmpeg", "-v", "error", "-i", chemin, "-ac", "1", "-ar", str(SR), "-f", "s16le", "-"]
    brut = subprocess.run(cmd, capture_output=True).stdout
    x = np.frombuffer(brut, dtype=np.int16).astype(np.float32) / 32768.0
    return x


def db(v):
    return 20.0 * np.log10(max(float(v), 1e-9))


def mesurer(chemin):
    x = lire(chemin)
    n = len(x)
    duree = n / SR
    rms = np.sqrt(np.mean(x ** 2))
    crete = np.max(np.abs(x))
    # equilibre du spectre
    spec = np.abs(np.fft.rfft(x * np.hanning(n))) ** 2
    f = np.fft.rfftfreq(n, 1.0 / SR)
    tot = spec.sum() + 1e-12

    def part(a, b):
        return 100.0 * spec[(f >= a) & (f < b)].sum() / tot

    centre = float((f * spec).sum() / tot)
    # enveloppe d'attaques (pas de 512 echantillons)
    pas = 256
    trames = n // pas
    env = np.sqrt(np.mean(x[: trames * pas].reshape(trames, pas) ** 2, axis=1))
    att = np.maximum(0.0, np.diff(env))
    att = att - att.mean()
    fe = SR / pas
    # tempo par autocorrelation entre 60 et 180 battements par minute
    ac = np.correlate(att, att, mode="full")[len(att) - 1:]
    ac = ac / (ac[0] + 1e-12)
    mini, maxi = int(fe * 60 / 180), int(fe * 60 / 60)
    seg = ac[mini:maxi]
    k = int(np.argmax(seg)) + mini if len(seg) else 0
    bpm = 60.0 * fe / k if k else 0.0
    force = float(ac[k]) if k else 0.0
    # densite d'attaques (par seconde)
    seuil = att.std() * 1.5
    pics = np.sum((att[1:-1] > seuil) & (att[1:-1] > att[:-2]) & (att[1:-1] >= att[2:]))
    dens = pics / max(duree, 1e-6)
    # niveau par tranche de 5 s (forme du morceau)
    t5 = int(SR * 5)
    forme = [round(db(np.sqrt(np.mean(x[i:i + t5] ** 2))), 0) for i in range(0, n - t5 + 1, t5)]
    return {
        "nom": os.path.basename(chemin), "duree": duree, "niveau": db(rms), "crete": db(crete),
        "grave": part(20, 120), "bas": part(120, 500), "medium": part(500, 2000), "aigu": part(2000, 5512),
        "centre": centre, "bpm": bpm, "force": force, "dens": dens, "forme": forme,
    }


if __name__ == "__main__":
    print("%-28s %6s %7s %6s | %5s %5s %5s %5s %6s | %5s %5s %5s" % (
        "fichier", "duree", "niveau", "crete", "grave", "bas", "med", "aigu", "centre", "bpm", "force", "att/s"))
    for c in sys.argv[1:]:
        m = mesurer(c)
        print("%-28s %5.0fs %6.1f %6.1f | %4.0f%% %4.0f%% %4.0f%% %4.0f%% %5.0fHz | %5.0f %5.2f %5.1f" % (
            m["nom"][:28], m["duree"], m["niveau"], m["crete"], m["grave"], m["bas"], m["medium"], m["aigu"],
            m["centre"], m["bpm"], m["force"], m["dens"]))
        print("    niveau par tranche de 5 s :", " ".join("%d" % v for v in m["forme"]))
