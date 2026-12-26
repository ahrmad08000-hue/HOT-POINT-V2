"""TG4. Cartes périodiques linéaires. RG = normale XY, B = variation de rugosité centrée sur 0,5."""
from pathlib import Path
import math
import random
import struct

N = 256
DOSSIER = Path(__file__).resolve().parents[2] / "Saved" / "Claude" / "TG4"


def bruit(rng, nx, ny):
    grille = [[rng.uniform(-1, 1) for _ in range(nx)] for _ in range(ny)]
    def axe(t):
        k = math.floor(t)
        a = t-k
        return k, a*a*(3-2*a)
    def lire(x, y):
        i, u = axe(x*nx)
        j, v = axe(y*ny)
        a, b = grille[j % ny], grille[(j+1) % ny]
        i, k = i % nx, (i+1) % nx
        return (a[i]*(1-u)+a[k]*u)*(1-v)+(b[i]*(1-u)+b[k]*u)*v
    return lire


def cuire(nom, seed, force):
    rng = random.Random(seed)
    fond, grain, pores, fibre = (bruit(rng, *p) for p in [(6,6), (39,39), (120,120), (34,5)])
    def point(x, y):
        a, b, c = fond(x,y), grain(x,y), pores(x,y)
        if nom == 'Ecorce':
            s = fibre(x+0.026*a+0.003*b, y)
            return 1.8*s + 0.26*b + 0.12*c, -0.5*s + 0.19*c + 0.15*a
        if nom == 'Vernis':
            return 0.9*b + 0.28*c, 0.3*a + 0.22*b + 0.21*c
        return 0.57*b + 0.55*c + 0.22*a, 0.26*a + 0.23*b - 0.29*c

    t = [[point(x/N,y/N) for x in range(N)] for y in range(N)]
    # TGA BGR, première ligne en haut. Dérivée centrée avec raccord aux bords.
    data = bytearray(struct.pack("<BBB9xHHBB", 0,0,2,N,N,24,32))
    for y, row in enumerate(t):
        for x, (_,rug) in enumerate(row):
            a = (row[x-1][0]-row[(x+1)%N][0])*force
            b = (t[y-1][x][0]-t[(y+1)%N][x][0])*force
            inv = 0.5 / math.sqrt(1+a*a+b*b)
            data.extend(round(255*min(1,max(0,c+0.5))) for c in (rug,b*inv,a*inv))
    (DOSSIER/f"T_HP_{nom}.tga").write_bytes(data)


if __name__ == "__main__":
    DOSSIER.mkdir(parents=True, exist_ok=True)
    for args in [('Enduit', 12, 0.58), ('Ecorce', 13, 0.76), ('Vernis', 14, 0.65)]:
        cuire(*args)
