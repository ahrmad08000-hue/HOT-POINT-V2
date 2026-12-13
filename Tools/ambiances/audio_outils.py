# Outils audio communs de S12 ambiances (fiche TASKS/TS-ambiances.md) : lecture et écriture des WAV, sonie UIT-R BS.1770-4,
# boucle sans coupure (fondu à puissance constante), filtres par FFT. Seulement numpy (py -3.14 -I).
import math
import struct
import wave

import numpy as np


def lire_wav(chemin):
    """(signal float32 [n, canaux] dans -1..1, fréquence). PCM 16, 24 ou 32 bits, ou flottant 32 bits."""
    with open(chemin, "rb") as f:
        d = f.read()
    if d[:4] != b"RIFF" or d[8:12] != b"WAVE":
        raise ValueError(f"pas un WAV : {chemin}")
    i, fmt, donnees = 12, None, None
    while i + 8 <= len(d):
        cid, taille = d[i:i + 4], struct.unpack("<I", d[i + 4:i + 8])[0]
        corps = d[i + 8:i + 8 + taille]
        if cid == b"fmt ":
            tag, can, fe, _, _, bits = struct.unpack("<HHIIHH", corps[:16])
            if tag == 0xFFFE and len(corps) >= 26:      # WAVE_FORMAT_EXTENSIBLE : le vrai format est dans le sous-type
                tag = struct.unpack("<H", corps[24:26])[0]
            fmt = (tag, can, fe, bits)
        elif cid == b"data":
            donnees = corps
        i += 8 + taille + (taille & 1)
    tag, can, fe, bits = fmt
    if tag == 3 and bits == 32:
        x = np.frombuffer(donnees, dtype="<f4").astype(np.float32)
    elif tag == 1 and bits == 16:
        x = np.frombuffer(donnees, dtype="<i2").astype(np.float32) / 32768.0
    elif tag == 1 and bits == 24:
        b = np.frombuffer(donnees[:len(donnees) // 3 * 3], dtype=np.uint8).reshape(-1, 3)
        v = (b[:, 0].astype(np.int32) | (b[:, 1].astype(np.int32) << 8) | (b[:, 2].astype(np.int32) << 16))
        v = np.where(v >= 1 << 23, v - (1 << 24), v)
        x = v.astype(np.float32) / float(1 << 23)
    elif tag == 1 and bits == 32:
        x = np.frombuffer(donnees, dtype="<i4").astype(np.float32) / 2147483648.0
    else:
        raise ValueError(f"format non lu ({tag}, {bits} bits) : {chemin}")
    x = x[: len(x) // can * can].reshape(-1, can)
    return x, fe


def ecrire_wav(chemin, x, fe):
    """PCM 16 bits avec un léger tremblement triangulaire (dither) avant l'arrondi."""
    x = np.asarray(x, dtype=np.float64)
    if x.ndim == 1:
        x = x[:, None]
    rng = np.random.default_rng(12345)
    tpdf = (rng.random(x.shape) - rng.random(x.shape)) / 32768.0
    v = np.clip(np.round((x + tpdf) * 32767.0), -32768, 32767).astype("<i2")
    with wave.open(str(chemin), "wb") as w:
        w.setnchannels(x.shape[1])
        w.setsampwidth(2)
        w.setframerate(int(fe))
        w.writeframes(v.tobytes())


# ---- filtres : réponse impulsionnelle d'un biquad (formules RBJ), puis convolution par FFT (blocs qui se chevauchent)

def biquad_rbj(genre, fc, fe, q=0.7071, gain_db=0.0):
    w0 = 2 * math.pi * fc / fe
    c, s = math.cos(w0), math.sin(w0)
    alpha = s / (2 * q)
    if genre == "passe_haut":
        b = [(1 + c) / 2, -(1 + c), (1 + c) / 2]
        a = [1 + alpha, -2 * c, 1 - alpha]
    elif genre == "passe_bas":
        b = [(1 - c) / 2, 1 - c, (1 - c) / 2]
        a = [1 + alpha, -2 * c, 1 - alpha]
    elif genre == "plateau_haut":
        A = 10 ** (gain_db / 40)
        r = 2 * math.sqrt(A) * alpha
        b = [A * ((A + 1) + (A - 1) * c + r), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - r)]
        a = [(A + 1) - (A - 1) * c + r, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - r]
    else:
        raise ValueError(genre)
    return [v / a[0] for v in b], [1.0, a[1] / a[0], a[2] / a[0]]


def reponse_impulsionnelle(filtres, n=16384):
    """Réponse impulsionnelle (n échantillons) d'une suite de biquads (b, a)."""
    h = np.zeros(n)
    h[0] = 1.0
    for b, a in filtres:
        y = np.zeros(n)
        x1 = x2 = y1 = y2 = 0.0
        for i in range(n):
            x0 = h[i]
            y0 = b[0] * x0 + b[1] * x1 + b[2] * x2 - a[1] * y1 - a[2] * y2
            y[i] = y0
            x2, x1, y2, y1 = x1, x0, y1, y0
        h = y
    return h


def convoluer(x, h, bloc=1 << 16):
    """Convolution (overlap-add par FFT) de chaque canal de x [n, c] par h ; même longueur que x."""
    n, c = x.shape
    m = len(h)
    taille = 1
    while taille < bloc + m - 1:
        taille <<= 1
    H = np.fft.rfft(h, taille)
    y = np.zeros((n + m - 1, c))
    for debut in range(0, n, bloc):
        morceau = x[debut:debut + bloc]
        X = np.fft.rfft(morceau, taille, axis=0)
        r = np.fft.irfft(X * H[:, None], taille, axis=0)[: len(morceau) + m - 1]
        y[debut:debut + len(r)] += r
    return y[:n]


_RI_K = {}


def sonie_lufs(x, fe):
    """Sonie intégrée UIT-R BS.1770-4 (pondération K, blocs de 400 ms tous les 100 ms, portes -70 LUFS et -10 LU).
    Canaux gauche et droite de poids 1. Renvoie -inf pour un silence."""
    if fe not in _RI_K:
        _RI_K[fe] = reponse_impulsionnelle([biquad_rbj("plateau_haut", 1500.0, fe, 1 / math.sqrt(2), 4.0),
                                             biquad_rbj("passe_haut", 38.0, fe, 0.5)], 16384)
    y = convoluer(np.asarray(x, dtype=np.float64), _RI_K[fe])
    n_bloc, pas = int(0.4 * fe), int(0.1 * fe)
    if len(y) < n_bloc:
        return float("-inf")
    carre = np.cumsum(np.vstack([np.zeros((1, y.shape[1])), y * y]), axis=0)
    debuts = np.arange(0, len(y) - n_bloc + 1, pas)
    z = (carre[debuts + n_bloc] - carre[debuts]) / n_bloc          # [blocs, canaux]
    l_bloc = -0.691 + 10 * np.log10(np.maximum(z.sum(axis=1), 1e-20))
    garde = l_bloc > -70.0
    if not garde.any():
        return float("-inf")
    l_rel = -0.691 + 10 * np.log10(z[garde].sum(axis=1).mean()) - 10.0
    garde &= l_bloc > l_rel
    return float(-0.691 + 10 * np.log10(z[garde].sum(axis=1).mean()))


def crete_db(x):
    p = float(np.max(np.abs(x))) if len(x) else 0.0
    return 20 * math.log10(max(p, 1e-9))


def boucle_sans_coupure(x, fe, fondu_s):
    """Boucle continue : les fondu_s dernières secondes passent, à puissance constante, dans les fondu_s premières, et le
    début est retiré ; la fin du résultat rejoint donc son début sans saut (méthode classique des boucles d'ambiance)."""
    f = int(fondu_s * fe)
    f = max(1, min(f, len(x) // 3))
    t = np.linspace(0.0, math.pi / 2, f)[:, None]
    sortie = x[f:].copy()
    sortie[-f:] = x[-f:] * np.cos(t) + x[:f] * np.sin(t)
    return sortie


def fondus(x, fe, entree_s=0.02, sortie_s=0.2):
    x = x.copy()
    a, b = int(entree_s * fe), int(sortie_s * fe)
    if a > 0:
        x[:a] *= np.linspace(0, 1, a)[:, None]
    if b > 0:
        x[-b:] *= np.linspace(1, 0, b)[:, None] ** 2
    return x


def couper_silence(x, fe, seuil_db=-50.0):
    """Retire le silence du début et de la fin (au-dessous de seuil_db sous la crête), en gardant 20 ms."""
    env = np.max(np.abs(x), axis=1)
    seuil = np.max(env) * 10 ** (seuil_db / 20)
    idx = np.nonzero(env > seuil)[0]
    if len(idx) == 0:
        return x
    marge = int(0.02 * fe)
    return x[max(0, idx[0] - marge): min(len(x), idx[-1] + marge)]


def filtre_spectral(x, fe, gain_freq):
    """Applique un gain par fréquence (fonction de la fréquence en Hz, renvoie un gain linéaire) à tout le signal, par une
    seule FFT (phase nulle) ; pour un passe-bande « télévision » ou un adoucissement des aigus."""
    n = len(x)
    taille = 1
    while taille < n:
        taille <<= 1
    X = np.fft.rfft(x, taille, axis=0)
    f = np.fft.rfftfreq(taille, 1.0 / fe)
    X *= gain_freq(f)[:, None]
    return np.fft.irfft(X, taille, axis=0)[:n]
