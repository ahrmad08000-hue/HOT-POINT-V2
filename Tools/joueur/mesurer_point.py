# Session Joueur (TJ1) : OU EST LE POINT ROUGE SUR L'IMAGE ? (hors Unreal) Lit des captures du jeu (PNG) et cherche, autour du centre
# de l'ecran, la tache la plus lumineuse (le point rouge de la vitre du collimateur brille plus que le decor) ; ecrit son ecart au
# centre exact de l'ecran, en pixels (a droite, en bas). Sert a caler l'oeil sur l'axe optique du viseur et a prouver que le point
# marque la ligne de tir (les balles partent du centre de l'ecran).
#   python -I -B Tools/joueur/mesurer_point.py Saved/Claude/TJ1/<dossier>/ecran_1.png [autres captures...] [-rayon 40]
import struct
import sys
import zlib


def lire(p):
    b = open(p, "rb").read()
    i, idat, w, h, ct = 8, b"", 0, 0, 6
    while i < len(b):
        n, t = struct.unpack(">I4s", b[i:i + 8])
        d = b[i + 8:i + 8 + n]
        i += 12 + n
        if t == b"IHDR":
            w, h, _, ct = struct.unpack(">IIBB", d[:10])
        elif t == b"IDAT":
            idat += d
    raw = zlib.decompress(idat)
    bpp = 4 if ct == 6 else 3
    pas = w * bpp
    lignes, prec, k = [], bytearray(pas), 0
    for _ in range(h):
        f = raw[k]
        cur = bytearray(raw[k + 1:k + 1 + pas])
        k += 1 + pas
        if f:
            for x in range(pas):
                a = cur[x - bpp] if x >= bpp else 0
                bb = prec[x]
                c = prec[x - bpp] if x >= bpp else 0
                if f == 1:
                    cur[x] = (cur[x] + a) & 255
                elif f == 2:
                    cur[x] = (cur[x] + bb) & 255
                elif f == 3:
                    cur[x] = (cur[x] + (a + bb) // 2) & 255
                else:
                    pa, pb, pc = abs(bb - c), abs(a - c), abs(a + bb - 2 * c)
                    cur[x] = (cur[x] + (a if pa <= pb and pa <= pc else (bb if pb <= pc else c))) & 255
        lignes.append(cur)
        prec = cur
    return w, h, bpp, lignes


rayon = 40
fichiers = []
args = sys.argv[1:]
while args:
    a = args.pop(0)
    if a == "-rayon":
        rayon = int(args.pop(0))
    else:
        fichiers.append(a)
for p in fichiers:
    w, h, bpp, L = lire(p)
    cx, cy = (w - 1) / 2.0, (h - 1) / 2.0
    # le point rouge : rouge sature ET tres lumineux (son coeur tire sur le blanc rose) ; le decor rouge (voitures) est moins lumineux
    meilleurs = []
    for y in range(int(cy - rayon), int(cy + rayon) + 1):
        for x in range(int(cx - rayon), int(cx + rayon) + 1):
            r, g, b = L[y][x * bpp], L[y][x * bpp + 1], L[y][x * bpp + 2]
            if r >= 245 and r - b >= 15:
                meilleurs.append((r + g + b, x, y))
    if not meilleurs:
        print("%s : aucun point rouge lumineux a moins de %d px du centre" % (p, rayon))
        continue
    seuil = max(m[0] for m in meilleurs) - 60
    coeur = [(x, y) for s, x, y in meilleurs if s >= seuil]
    px = sum(x for x, _ in coeur) / len(coeur)
    py = sum(y for _, y in coeur) / len(coeur)
    large = max(x for x, _ in coeur) - min(x for x, _ in coeur) + 1
    haut = max(y for _, y in coeur) - min(y for _, y in coeur) + 1
    print("%s : image %d x %d ; point rouge a %+.1f px a droite et %+.1f px en bas du centre (ecart %.1f px) ; coeur de %d pixels, %d x %d" % (
        p.replace("\\", "/").split("/")[-1], w, h, px - cx, py - cy, ((px - cx) ** 2 + (py - cy) ** 2) ** 0.5, len(coeur), large, haut))
