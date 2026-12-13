"""Bruits de Perlin en tableaux numpy (fiche TASKS/TM3-ville-neuve.md, TM3g) : relief du décor, textures procédurales.
Python pur (numpy) : essayé hors de Blender par test_bruit.py.
"""
import numpy as np


def lisse(a, b, t):
    """smoothstep : 0 avant a, 1 après b, en S entre les deux (a > b permis : la pente s'inverse)."""
    u = np.clip((np.asarray(t, dtype=np.float64) - a) / (b - a), 0.0, 1.0)
    return u * u * (3 - 2 * u)


class Perlin:
    """Bruit de gradient 2D, valeurs dans [-1, 1] environ ; `periode` (entier) : le bruit se répète tous les `periode` (textures
    sans couture)."""

    def __init__(self, graine, periode=256):
        rng = np.random.default_rng(graine)
        self.n = int(periode)
        self.p = rng.permutation(self.n)
        a = rng.random(self.n) * 2 * np.pi
        self.g = np.stack([np.cos(a), np.sin(a)], axis=1)

    def _grad(self, ix, iy, dx, dy):
        h = self.p[(self.p[ix % self.n] + iy) % self.n]
        g = self.g[h]
        return g[..., 0] * dx + g[..., 1] * dy

    def __call__(self, x, y):
        x = np.asarray(x, dtype=np.float64)
        y = np.asarray(y, dtype=np.float64)
        x0, y0 = np.floor(x), np.floor(y)
        fx, fy = x - x0, y - y0
        ix, iy = x0.astype(np.int64), y0.astype(np.int64)
        u = fx * fx * fx * (fx * (fx * 6 - 15) + 10)
        v = fy * fy * fy * (fy * (fy * 6 - 15) + 10)
        n00 = self._grad(ix, iy, fx, fy)
        n10 = self._grad(ix + 1, iy, fx - 1, fy)
        n01 = self._grad(ix, iy + 1, fx, fy - 1)
        n11 = self._grad(ix + 1, iy + 1, fx - 1, fy - 1)
        a = n00 + u * (n10 - n00)
        b = n01 + u * (n11 - n01)
        return 1.41421356 * (a + v * (b - a))

    def fbm(self, x, y, octaves=5, lacunarite=2.0, gain=0.5):
        """Somme d'octaves, ramenée dans [-1, 1] environ."""
        x = np.asarray(x, dtype=np.float64)
        y = np.asarray(y, dtype=np.float64)
        total, amp, f, norme = 0.0, 1.0, 1.0, 0.0
        for k in range(octaves):
            total = total + amp * self(x * f + 17.3 * k, y * f - 9.1 * k)
            norme += amp
            amp *= gain
            f *= lacunarite
        return total / norme

    def crete(self, x, y, octaves=6, lacunarite=2.1, gain=0.5, douceur=0.0):
        """Bruit « en crêtes » (montagnes : arêtes vives, vallées douces), valeurs dans [0, 1] ; douceur > 0 arrondit les arêtes
        (valeur absolue adoucie : plus de pics en dents de scie quand l'arête est plus fine que le maillage)."""
        x = np.asarray(x, dtype=np.float64)
        y = np.asarray(y, dtype=np.float64)
        total, amp, f, norme = 0.0, 1.0, 1.0, 0.0
        poids = np.ones_like(x)
        for k in range(octaves):
            v = self(x * f + 31.7 * k, y * f + 5.3 * k)
            n = 1.0 - (np.sqrt(v * v + douceur * douceur) - douceur if douceur else np.abs(v))
            n = n * n * poids
            poids = np.clip(n * 1.6, 0.0, 1.0)
            total = total + amp * n
            norme += amp
            amp *= gain
            f *= lacunarite
        return total / norme


def tuile(n, graine, cellules=8, octaves=5, gain=0.5):
    """Bruit fractal sans couture de n x n pixels (motif de `cellules` cellules de côté), valeurs dans [0, 1]."""
    t = np.arange(n) / n * cellules
    x, y = np.meshgrid(t, t)
    total, amp, norme = 0.0, 1.0, 0.0
    for k in range(octaves):
        p = Perlin(graine + 101 * k, periode=cellules * 2 ** k)
        total = total + amp * p(x * 2 ** k, y * 2 ** k)
        norme += amp
        amp *= gain
    return np.clip(0.5 + 0.5 * total / norme / 0.75, 0.0, 1.0)
