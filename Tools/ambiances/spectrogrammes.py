# S12 ambiances : contrôle des sons FABRIQUÉS par synthese.py (notre code, pas les sons du créateur) : un spectrogramme PNG par
# son (20 premières secondes, 0-12 kHz, échelle logarithmique), dans Saved/Claude/S12/spectrogrammes/.
#   py -3.14 -I -B Tools/ambiances/spectrogrammes.py
import os
import struct
import sys
import zlib

import numpy as np

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import audio_outils as A  # noqa: E402

RACINE = os.path.normpath(os.path.join(ICI, "..", ".."))
ENTREE = os.path.join(RACINE, "Saved", "Claude", "S12", "prets", "Synthese")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S12", "spectrogrammes")


def png(chemin, image):
    """Image [hauteur, largeur, 3] uint8 -> PNG (sans bibliothèque)."""
    h, w, _ = image.shape
    brut = b"".join(b"\x00" + image[y].tobytes() for y in range(h))

    def bloc(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    with open(chemin, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + bloc(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                + bloc(b"IDAT", zlib.compress(brut, 9)) + bloc(b"IEND", b""))


def spectrogramme(x, fe, secondes=20.0, n=1024, pas=256, fmax=12000.0):
    m = x[: int(secondes * fe)].mean(axis=1)
    fen = np.hanning(n)
    trames = np.array([np.abs(np.fft.rfft(m[i:i + n] * fen)) for i in range(0, len(m) - n, pas)])
    f = np.fft.rfftfreq(n, 1 / fe)
    trames = trames[:, f <= fmax]
    db = 20 * np.log10(trames + 1e-9)
    db = np.clip((db - (db.max() - 70)) / 70, 0, 1)
    img = db.T[::-1] * 255.0
    # palette simple : noir -> rouge -> jaune -> blanc
    r = np.clip(img * 3, 0, 255)
    g = np.clip(img * 3 - 255, 0, 255)
    b = np.clip(img * 3 - 510, 0, 255)
    rgb = np.stack([r, g, b], axis=2).astype(np.uint8)
    # enveloppe (sonie à court terme) sous l'image
    env = np.sqrt(np.convolve(m * m, np.ones(int(0.05 * fe)) / int(0.05 * fe), mode="same"))[::pas][: rgb.shape[1]]
    env = env / (env.max() + 1e-9)
    bande = np.zeros((80, rgb.shape[1], 3), np.uint8)
    for i, v in enumerate(env):
        bande[80 - int(v * 79) - 1:, i] = (90, 170, 255)
    return np.concatenate([rgb, bande], axis=0)


def main():
    os.makedirs(SORTIE, exist_ok=True)
    for f in sorted(os.listdir(ENTREE)):
        x, fe = A.lire_wav(os.path.join(ENTREE, f))
        png(os.path.join(SORTIE, f.replace(".wav", ".png")), spectrogramme(x.astype(np.float64), fe))
        print(f)


if __name__ == "__main__":
    main()
