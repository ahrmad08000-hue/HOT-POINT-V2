"""TG1F : les textures de la cathédrale. Pierre appareillée, pierre lisse, ardoises, dallage, bois : peintes par programme, sans raccord ;
vitraux, rose, médaillon, tentures : images d'ElevenLabs (Saved/Claude/TG1/monument/tex_*.png). Python avec PIL et numpy.
Écrit Saved/Claude/TG1/cathedrale/textures/T_CAT_*.png (couleur) et T_CAT_*_N.png (relief)."""
import os

import numpy as np
from PIL import Image, ImageFilter

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
E, S = os.path.join(R, "Saved", "Claude", "TG1", "monument"), os.path.join(R, "Saved", "Claude", "TG1", "cathedrale", "textures")
os.makedirs(S, exist_ok=True)
N = 2048
rng = np.random.default_rng(25)


def bruit(bas, haut, p=1.0, n=N, etire=(1, 1)):
    f = np.fft.fftfreq(n) * n
    r = np.hypot(*np.meshgrid(f * etire[0], f * etire[1]))
    s = np.fft.fft2(rng.standard_normal((n, n))) * ((r >= bas) & (r <= haut)) / np.maximum(r, 1) ** p
    b = np.real(np.fft.ifft2(s))
    return (b - b.mean()) / (b.std() + 1e-9)


def relief(h, force):
    dx, dy = np.roll(h, -1, 1) - np.roll(h, 1, 1), np.roll(h, -1, 0) - np.roll(h, 1, 0)
    n = np.dstack([-dx * force, -dy * force, np.ones_like(h)])          # vert vers le bas : convention d'Unreal (DirectX)
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    return n * 0.5 + 0.5


def ecrire(nom, rgb, h=None, force=3.0):
    Image.fromarray((np.clip(rgb, 0, 1) * 255).astype(np.uint8)).save(os.path.join(S, f"T_CAT_{nom}.png"))
    if h is not None:
        Image.fromarray((relief(h, force) * 255).astype(np.uint8)).save(os.path.join(S, f"T_CAT_{nom}_N.png"))


def coups(k=1.0):
    """Touches de pinceau : bruit étiré dans deux sens, en paliers doux."""
    b = 0.6 * bruit(6, 60, 1.0, etire=(1, 2.6)) + 0.5 * bruit(10, 90, 1.0, etire=(2.4, 1)) + 0.5 * bruit(1, 6)
    return np.tanh(b * 0.8) * k


def blocs(rangs, larg, joint, arrondi, decal=0.5, variation=0.0):
    """Assises de blocs : renvoie numéro, distance au joint (px), place dans le bloc (u, v)."""
    num, dist = np.zeros((N, N), int), np.full((N, N), 1e9)
    U, V = np.zeros((N, N)), np.zeros((N, N))
    h = N / rangs
    X, k = np.arange(N), 0
    ond = bruit(2, 14, 1.2) * 2.2
    for r in range(rangs):
        y0, y1 = int(round(r * h)), int(round((r + 1) * h))
        xs, x = [], (decal * larg * N if r % 2 else 0.0)
        reste = 1.0
        while reste > 1e-6:
            w = larg * (1 + variation * (rng.random() * 2 - 1))
            if reste - w < larg * 0.6:
                w = reste
            xs.append((x, w * N))
            x += w * N
            reste -= w
        for x0, w in xs:
            u = (X - x0) % N
            m = u < w
            yy = np.arange(y0, y1)[:, None]
            du = np.minimum(u[m], w - u[m])[None, :]
            dv = np.minimum(yy - y0, y1 - yy)
            a = arrondi
            q = np.where((du < a) & (dv < a), a - np.hypot(a - du, a - dv), np.minimum(du, dv))
            sel = np.ix_(np.arange(y0, y1), np.nonzero(m)[0])
            num[sel], dist[sel] = k, q + ond[sel]
            U[sel], V[sel] = np.broadcast_to(u[m][None, :] / w, q.shape), np.broadcast_to((yy - y0) / (y1 - y0), q.shape)
            k += 1
    return num, dist - joint, U, V, k


def pierre():
    """Mur de pierre de taille, 4,8 × 4,8 m : 12 assises de 40 cm. Moyenne proche du blanc : la teinte vient des sommets."""
    num, d, U, V, k = blocs(12, 0.19, 3.0, 9, 0.5, 0.35)
    ton = rng.normal(0, 1, (k, 3))
    g = 0.90 + 0.045 * ton[num, 0] + 0.045 * coups()
    chaud = 0.014 * ton[num, 1] + 0.008
    c = np.dstack([g + chaud + 0.01, g, g - chaud * 1.6 - 0.02])
    bord = np.exp(-np.maximum(d, 0) / 7.0)
    haut, gauche = np.clip(1 - V * 9, 0, 1), np.clip(1 - U * 16, 0, 1)
    bas, droite = np.clip((V - 0.86) * 7, 0, 1), np.clip((U - 0.93) * 14, 0, 1)
    c += (np.maximum(haut, gauche) * 0.09 * bord ** 0.5)[..., None] * np.array([1.0, 0.95, 0.8])
    c -= (np.maximum(bas, droite) * 0.13)[..., None] * np.array([0.8, 1.0, 1.05])
    c *= (0.96 + 0.05 * bruit(1, 4))[..., None]
    trait = np.clip(1 - np.abs(bruit(8, 40, 1.4)) * 26, 0, 1) * (bruit(2, 6) > 0.9)      # quelques fissures peintes
    c -= trait[..., None] * 0.16
    j = np.clip(-d / 2.0 + 0.6, 0, 1)[..., None]
    c = c * (1 - j) + np.array([0.60, 0.53, 0.47]) * j
    h = np.clip(d / 9.0, 0, 1) * 1.0 + 0.10 * coups() + 0.10 * ton[num, 2]
    ecrire("Pierre", c, h, 5.0)


def lisse():
    g = 0.92 + 0.05 * coups() + 0.02 * bruit(30, 160, 0.5)
    c = np.dstack([g + 0.012, g, g - 0.03])
    ecrire("Lisse", c, 0.35 * coups(), 2.0)


def ardoise():
    """2,4 × 2,4 m : 16 rangs d'ardoises, bas arrondi, bleu nuit à reflets violets."""
    num, d, U, V, k = blocs(16, 0.0625, 1.0, 26, 0.5, 0.0)
    base = np.array([[0.24, 0.31, 0.44], [0.29, 0.36, 0.50], [0.21, 0.27, 0.40], [0.33, 0.37, 0.52], [0.25, 0.34, 0.45]])
    t = base[rng.integers(0, 5, k)] * (1 + 0.10 * rng.normal(0, 1, (k, 1)))
    c = t[num] * (1 + 0.10 * coups())[..., None]
    c *= (0.72 + 0.42 * V)[..., None]                                   # ombre du rang du dessus (haut), bas éclairé
    c += (np.clip((V - 0.90) * 9, 0, 1) * np.clip(d / 4, 0, 1) * 0.14)[..., None]
    j = np.clip(-d / 2.0 + 0.5, 0, 1)[..., None]
    c = c * (1 - j) + np.array([0.09, 0.11, 0.18]) * j
    ecrire("Ardoise", c, np.clip(d / 6, 0, 1) * (0.35 + 0.65 * V) + 0.05 * coups(), 5.0)


def sol():
    """Dallage 4 × 4 m : carreaux d'un mètre posés en damier, crème et bleu ardoise."""
    y, x = np.mgrid[0:N, 0:N]
    q = N // 8
    a, b = (x // q), (y // q)
    pair = (a + b) % 2 == 0
    du, dv = np.minimum(x % q, q - x % q), np.minimum(y % q, q - y % q)
    d = np.minimum(du, dv) - 2.0
    ton = rng.normal(0, 1, (8, 8))[b, a]
    veine = np.clip(1 - np.abs(bruit(3, 40, 1.3)) * 9, 0, 1)
    cr = np.array([0.88, 0.80, 0.68]) * (1 + 0.035 * ton + 0.045 * coups())[..., None] - veine[..., None] * np.array([0.10, 0.11, 0.13])
    bl = np.array([0.30, 0.34, 0.43]) * (1 + 0.07 * ton + 0.10 * coups())[..., None] + veine[..., None] * 0.15
    c = np.where(pair[..., None], cr, bl)
    c += (np.exp(-np.maximum(d, 0) / 5) * 0.05)[..., None]
    j = np.clip(-d / 1.5 + 0.4, 0, 1)[..., None]
    ecrire("Sol", c * (1 - j) + np.array([0.33, 0.28, 0.25]) * j, np.clip(d / 5, 0, 1) + 0.03 * coups(), 3.0)


def bois():
    num, d, U, V, k = blocs(10, 0.5, 1.5, 4, 0.37, 0.3)
    fil = bruit(8, 260, 0.8, etire=(9.0, 1.0))
    noeud = bruit(2, 14, 1.0, etire=(3.0, 1.0))
    g = 0.88 + 0.07 * np.tanh(fil) + 0.05 * noeud + 0.08 * rng.normal(0, 1, k)[num]
    c = np.dstack([g + 0.03, g, g - 0.04])
    c += (np.exp(-np.maximum(d, 0) / 4) * 0.07)[..., None]
    j = np.clip(-d / 1.5 + 0.5, 0, 1)[..., None]
    ecrire("Bois", c * (1 - j) + 0.30 * j, np.clip(d / 5, 0, 1) + 0.12 * np.tanh(fil), 3.0)


def images():
    im = Image.open(os.path.join(E, "tex_lancettes.png")).convert("RGB")
    a = np.asarray(im).astype(float).mean(axis=(0, 2))
    w = im.width
    bords = [0] + [int(w * k / 4 - 30 + np.argmin(np.convolve(a, np.ones(5) / 5, "same")[int(w * k / 4 - 30):int(w * k / 4 + 30)])) for k in (1, 2, 3)] + [w]
    out = Image.new("RGB", (N, N))
    for k in range(4):
        x0, x1 = bords[k] + (6 if k else 5), bords[k + 1] - (6 if k < 3 else 5)
        out.paste(im.crop((x0, 5, x1, w - 5)).resize((N // 4, N), Image.LANCZOS).filter(ImageFilter.UnsharpMask(2, 60, 2)), (k * N // 4, 0))
    out.save(os.path.join(S, "T_CAT_Vitrail.png"))
    print("panneaux", bords)
    for src, nom in (("rose", "Rose"), ("medaillon", "Medaillon"), ("tentures", "Tenture")):
        Image.open(os.path.join(E, f"tex_{src}.png")).convert("RGB").resize((N, N), Image.LANCZOS).filter(ImageFilter.UnsharpMask(2, 60, 2)).save(os.path.join(S, f"T_CAT_{nom}.png"))


for f in (pierre, lisse, ardoise, sol, bois, images):
    f()
P = Image.new("RGB", (1500, 1000))
for i, n in enumerate(("Pierre", "Lisse", "Ardoise", "Sol", "Bois", "Vitrail")):
    P.paste(Image.open(os.path.join(S, f"T_CAT_{n}.png")).resize((500, 500), Image.LANCZOS), (i % 3 * 500, i // 3 * 500))
P.save(os.path.join(S, "planche.jpg"), quality=90)
