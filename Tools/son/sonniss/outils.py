"""Outils communs du tri Sonniss (16/11). Lecture seule sur la banque ; ecrit seulement dans le dossier de travail.
Un seul ffmpeg a la fois, un fil chacun (consigne : 2 coeurs au plus)."""
import os
os.environ.setdefault("OMP_NUM_THREADS", "1")
os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")
os.environ.setdefault("MKL_NUM_THREADS", "1")
import re
import subprocess
import wave
import numpy as np

SR = 48000
BANQUE = r"D:\Hot Point\A_trier\Sonniss\Sonniss.com-GDC2026-GameAudioBundle"
TRAVAIL = r"D:\Hot Point\HotPoint\Saved\Claude\Sons_Sonniss_1611"
SONS = os.path.join(TRAVAIL, "sons")


def db(v):
    return 20.0 * np.log10(max(float(v), 1e-10))


def trouver(bibli, mot):
    """Chemin d'un .wav de la banque : dossier dont le nom contient `bibli`, fichier dont le nom contient `mot`."""
    res = []
    for d in sorted(os.listdir(BANQUE)):
        p = os.path.join(BANQUE, d)
        if not os.path.isdir(p) or bibli.lower() not in d.lower():
            continue
        for f in sorted(os.listdir(p)):
            if f.lower().endswith(".wav") and mot.lower() in f.lower():
                res.append(os.path.join(p, f))
    if len(res) != 1:
        raise SystemExit("trouver(%r, %r) : %d fichiers %s" % (bibli, mot, len(res), res))
    return res[0]


def decoder(chemin, canaux=1, pan=None, debut=None, duree=None):
    """Decode en 48 kHz flottant. canaux=1 : moyenne des canaux ; canaux=2 : stereo (pan = filtre de reduction eventuel)."""
    cmd = ["ffmpeg", "-v", "error", "-threads", "1"]
    if debut is not None:
        cmd += ["-ss", "%.6f" % debut]
    if duree is not None:
        cmd += ["-t", "%.6f" % duree]
    cmd += ["-i", chemin]
    filtres = []
    if pan:
        filtres.append(pan)
    filtres.append("aresample=%d:resampler=soxr:precision=28" % SR)
    cmd += ["-af", ",".join(filtres), "-ac", str(canaux), "-f", "f32le", "-"]
    r = subprocess.run(cmd, capture_output=True)
    if r.returncode != 0:
        raise SystemExit("ffmpeg : " + r.stderr.decode("utf-8", "replace")[-400:])
    x = np.frombuffer(r.stdout, dtype=np.float32).astype(np.float64)
    if canaux > 1:
        x = x.reshape(-1, canaux)
    return x


def ecrire_wav(chemin, x):
    """WAV 48 kHz 16 bits. x : (n,) mono ou (n, 2) stereo, flottant entre -1 et 1."""
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    y = np.clip(np.round(x * 32767.0), -32768, 32767).astype("<i2")
    with wave.open(chemin, "wb") as w:
        w.setnchannels(1 if y.ndim == 1 else y.shape[1])
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(y.tobytes())


def _ffmpeg_null(chemin, filtre):
    r = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-threads", "1", "-i", chemin, "-af", filtre,
                        "-f", "null", "-"], capture_output=True)
    return r.stderr.decode("utf-8", "replace")


def volumedetect(chemin):
    """(niveau moyen dB, crete dB) a la frequence du fichier, par le filtre volumedetect de ffmpeg."""
    s = _ffmpeg_null(chemin, "volumedetect")
    moy = re.search(r"mean_volume:\s*(-?[\d.]+|-inf) dB", s)
    cre = re.search(r"max_volume:\s*(-?[\d.]+|-inf) dB", s)
    return float(moy.group(1)), float(cre.group(1))


def ebur128(chemin):
    """(LUFS integre, LRA, crete vraie dBTP) par le filtre ebur128 de ffmpeg."""
    s = _ffmpeg_null(chemin, "ebur128=peak=true")
    s = s[s.rfind("Summary:"):]
    i = re.search(r"I:\s*(-?[\d.]+|-inf|nan) LUFS", s)
    lra = re.search(r"LRA:\s*(-?[\d.]+|-inf|nan) LU", s)
    pk = re.search(r"Peak:\s*(-?[\d.]+|-inf|nan) dBFS", s)
    f = lambda m: float(m.group(1)) if m else float("nan")
    return f(i), f(lra), f(pk)


def silencedetect(chemin, seuil_db, duree_min):
    """Liste des evenements (debut, fin) en secondes = ce qui n'est pas silence, d'apres silencedetect de ffmpeg."""
    s = _ffmpeg_null(chemin, "silencedetect=noise=%.1fdB:d=%.3f" % (seuil_db, duree_min))
    total = None
    m = re.search(r"Duration: (\d+):(\d+):([\d.]+)", s)
    if m:
        total = int(m.group(1)) * 3600 + int(m.group(2)) * 60 + float(m.group(3))
    debuts = [float(v) for v in re.findall(r"silence_start: (-?[\d.]+)", s)]
    fins = [float(v) for v in re.findall(r"silence_end: (-?[\d.]+)", s)]
    silences = []
    for k, d in enumerate(debuts):
        f = fins[k] if k < len(fins) else total
        silences.append((max(0.0, d), f))
    evts, t = [], 0.0
    for d, f in silences:
        if d - t > 0.003:
            evts.append((t, d))
        t = f
    if total is not None and total - t > 0.003:
        evts.append((t, total))
    return evts, total


def enveloppe(x, pas_s=0.005):
    """Niveau efficace par tranche (lineaire). x mono."""
    pas = int(SR * pas_s)
    n = len(x) // pas
    if n == 0:
        return np.zeros(1)
    return np.sqrt(np.mean(x[: n * pas].reshape(n, pas) ** 2, axis=1))


def parts_spectre(x):
    """Parts d'energie (%) : grave 20-120, bas 120-500, medium 500-2000, aigu 2000-8000, tres aigu > 8000 Hz. x mono 48 kHz."""
    n = len(x)
    if n < 64:
        return [0, 0, 0, 0, 0]
    spec = np.abs(np.fft.rfft(x * np.hanning(n))) ** 2
    f = np.fft.rfftfreq(n, 1.0 / SR)
    tot = spec[(f >= 20)].sum() + 1e-20
    bornes = [(20, 120), (120, 500), (500, 2000), (2000, 8000), (8000, 24001)]
    return [100.0 * spec[(f >= a) & (f < b)].sum() / tot for a, b in bornes]


def mono(x):
    return x if x.ndim == 1 else x.mean(axis=1)
