"""Les pièces de la ville des 8 images du créateur (13/11, `Saved/Claude/Style/references_createur_1311/`, `STYLE.md` §1,
consigne §17 et §18), d'abord celles de la rue en pente (`cible_3_rue_en_pente.png`) : maisons de pierre claire à blocs dessinés,
volets et portes bleus, soubassement et marches, mur de soutènement à grille, lanterne murale, lampadaire, bornes, pavés, dalles,
toit d'ardoise à la Mansart avec lucarne, plantes en grosses masses (pots, hortensias, lierre, arbre), silhouettes du lointain.
Même méthode que kit.py (une matière, couleur et ombre de contact dans les sommets). Chargé par kit.py : `pieces(K)`.

Zones de teinte : la pierre est teintée par l'instance (couleur du mur), chaque bloc ayant son ton ; volets et portes : accent.
Lumière : une face marquée « métal = 1 » éclaire (lanternes), la matière la rend émissive (importer.py).
"""
import math
import random

import immeuble as IM

W, H = IM.TRAVEE, IM.ETAGE
PX0, PX1 = IM.PORTE_X0, IM.PORTE_X1
# 14/11 (avis du chef et de S15 sur la capture de la vraie rue : « jeu de construction ») : pierre adoucie. Écart des tons de
# blocs resserré de 17 % à 8 % (chaque ton t devient 1 - 0,5 (1 - t)) ; joints fins et clairs ; blocs un tiers plus petits.
_TONS_DE_BASE = [(1.0, 1.0, 1.0), (0.95, 0.93, 0.90), (0.90, 0.90, 0.93), (1.0, 0.97, 0.90), (0.87, 0.85, 0.83), (0.97, 0.94, 0.96),
                 (0.93, 0.90, 0.84)]
TONS = [tuple(round(1.0 - 0.85 * (1.0 - v), 3) for v in t) for t in _TONS_DE_BASE]
JOINT, JOINT_GRIS = 0.007, 0.62          # demi-largeur du joint (m) et teinte de son fond (part de la couleur du mur)
ARDOISE = [(0.27, 0.31, 0.40), (0.23, 0.27, 0.36), (0.31, 0.35, 0.44)]
ZINC = (0.60, 0.64, 0.67)
PAVES = [(0.52, 0.48, 0.52), (0.60, 0.55, 0.52), (0.45, 0.42, 0.47), (0.66, 0.60, 0.55), (0.55, 0.50, 0.50)]
DALLES = [(0.78, 0.73, 0.66), (0.72, 0.68, 0.63), (0.82, 0.77, 0.69)]
VERT_BAS, VERT_HAUT = (0.11, 0.27, 0.10), (0.34, 0.55, 0.17)
LUMIERE = (1.0, 0.66, 0.30)


def blocs(K, p, x0, x1, z0, z1, trous=(), h=0.3875, saillie=0.015, graine=1, tons=TONS, teinte=1, fond=True, ch=0.010, y=0.0,
          longueurs=(0.60, 0.80, 1.00)):
    """Mur de pierre de taille : assises de `h` m, blocs de longueurs variées, chacun de son ton, joints creux ; `trous` :
    rectangles (x0, z0, x1, z1) laissés libres (fenêtre et son encadrement, porte). Par défaut : 8 assises par niveau de 3,1 m
    (0,3875 m), blocs de 0,6 à 1,0 m (deux fois plus longs que hauts, comme la pierre de taille), saillie de 1,5 cm."""
    rng = random.Random(graine)
    if fond:
        p.mur(x0, z0, x1, z1, trous=list(trous), c=K.gris(JOINT_GRIS), teinte=teinte, pas=0.5, y=y)
    n = max(1, int(round((z1 - z0) / h)))
    hh = (z1 - z0) / n
    for k in range(n):
        za, zb = z0 + k * hh, z0 + (k + 1) * hh
        xs, x = [x0], x0 + (0.0 if k % 2 == 0 else -0.5 * longueurs[1])
        while True:
            x += rng.choice(longueurs)
            if x > x1 - 0.35:
                break
            if x > x0 + 0.35:
                xs.append(x)
        xs.append(x1)
        for xa, xb in zip(xs, xs[1:]):
            morceaux = [(xa, xb)]
            for t in trous:
                if zb > t[1] + 0.02 and za < t[3] - 0.02:
                    suite = []
                    for a, b in morceaux:
                        if b <= t[0] or a >= t[2]:
                            suite.append((a, b))
                        else:
                            suite += [(a, min(b, t[0])), (max(a, t[2]), b)]
                    morceaux = suite
            for a, b in morceaux:
                if b - a > 0.10:
                    p.boite(a + JOINT, y - saillie, za + JOINT, b - JOINT, y + 0.02, zb - JOINT, rng.choice(tons), teinte=teinte, rug=0.85,
                            ch=ch, seg=1)
        for t in trous:                                       # TG1 : le reste d'assise au-dessus et au-dessous d'une fenêtre (il restait un creux sombre)
            for zc, zd in ((za, min(zb, t[1])), (max(za, t[3]), zb)):
                if za < t[3] and zb > t[1] and zd - zc > 0.03:
                    p.boite(t[0] + JOINT, y - saillie, zc + JOINT, t[2] - JOINT, y + 0.02, zd - JOINT, rng.choice(tons), teinte=teinte, rug=0.85,
                            ch=min(ch, 0.008), seg=1)


def blob(K, p, c, r, bas=VERT_BAS, haut=VERT_HAUT, sub=None, graine=0):
    """Masse de feuillage (ou fleur, fruit) : boule aux bosses douces, plus claire en haut (couleur peinte par sommet).
    Les bosses sont des ondes lentes, pas un hasard par sommet : la forme reste ronde, sans facettes. sub : finesse (1 : 20
    faces, 2 : 80, 3 : 320) ; par défaut selon la taille."""
    import bmesh
    from mathutils import Vector
    p.ponderer = False
    if sub is None:
        sub = 3 if max(r) >= 0.30 else 2
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1.0)
    rng = random.Random(graine)
    f1, f2, f3 = (rng.uniform(0, 6.28) for _ in range(3))
    force = 0.0 if sub == 1 else 0.11
    for v in bm.verts:
        n = v.co.normalized()
        k = 1.0 + force * (math.sin(3.1 * n.x + f1) * math.sin(2.7 * n.y + f2) + 0.7 * math.sin(4.3 * n.z + f3))
        v.co = Vector((c[0] + n.x * r[0] * k, c[1] + n.y * r[1] * k, c[2] + n.z * r[2] * k))
    bm.verts.index_update()
    verts = [tuple(v.co) for v in bm.verts]
    faces, attrs = [], []
    for f in bm.faces:
        idx = [v.index for v in f.verts]
        cols = []
        for i in idx:
            t = max(0.0, min(1.0, (verts[i][2] - (c[2] - r[2])) / (2 * r[2])))
            cols.append(tuple(bas[j] + (haut[j] - bas[j]) * t for j in range(3)))
        faces.append(idx)
        # rugosité 0,70 : sous le seuil des surfaces mates, donc ni grain d'enduit ni salissure sur les feuilles
        attrs.append(dict(c=cols, rug=0.70, metal=0.0, teinte=0, lisse=True, ao=False, coins=True))
    p._ajouter(verts, faces, attrs)
    bm.free()


def _mel(a, b, t):
    return tuple(max(0.0, min(1.0, a[j] + (b[j] - a[j]) * t)) for j in range(3))


def feuille(p, base, axe, dehors, long, large, bas, haut, normale, pli=0.18, rug=0.62):
    """TG1 (25/12) : une feuille : deux moitiés pliées sur la nervure (4 triangles), pointe et bord plus clairs. `axe` : de la base
    vers la pointe ; `dehors` : le côté visible ; `normale` : celle de toute la masse (la lumière reste douce, sans facettes)."""
    from mathutils import Vector
    a, d = Vector(axe).normalized(), Vector(dehors)
    cote = a.cross(d)
    if cote.length < 1e-4:
        cote = a.orthogonal()
    cote.normalize()
    d = cote.cross(a).normalized()
    b = Vector(base)
    creux = b + a * long * 0.45 - d * large * pli
    pointe = b + a * long - d * long * 0.12
    g, r = b + a * long * 0.30 - cote * large * 0.5, b + a * long * 0.30 + cote * large * 0.5
    g2, r2 = b + a * long * 0.66 - cote * large * 0.36, b + a * long * 0.66 + cote * large * 0.36
    n = tuple(Vector(normale).normalized())
    sombre, bord, bout = _mel(bas, haut, 0.12), _mel(bas, haut, 0.72), _mel(bas, haut, 1.0)
    for pts, cols in (([b, creux, pointe, g2, g], [sombre, sombre, bout, bord, bord]),
                      ([b, r, r2, pointe, creux], [sombre, bord, bord, bout, sombre])):
        m = (Vector(pts[1]) - Vector(pts[0])).cross(Vector(pts[-1]) - Vector(pts[0]))
        if m.dot(d) < 0:
            pts, cols = pts[::-1], cols[::-1]
        p._ajouter(pts, [(0, 1, 2, 3, 4)], [dict(c=cols, rug=rug, metal=0.0, teinte=0, lisse=True, ao=False, coins=True, n=[n] * 5)])


def touffe(K, p, c, r, nb, taille, bas=VERT_BAS, haut=VERT_HAUT, graine=0, retombe=0.35, plancher=None):
    """TG1 : masse de feuillage en vraies feuilles : un coeur sombre et `nb` feuilles tournées vers le dehors. Remplace les boules
    lisses (`blob`) des plantes vues de près : cible_3 du créateur."""
    from mathutils import Vector
    rng = random.Random(graine * 7919 + 13)
    blob(K, p, c, tuple(v * 0.80 for v in r), bas=_mel((0, 0, 0), bas, 0.45), haut=_mel((0, 0, 0), bas, 0.95), sub=2, graine=graine)
    for k in range(nb):
        z = 1.0 - (k + 0.5) / nb * 1.75                       # peu de feuilles sous la masse
        a = k * 2.39996 + rng.uniform(-0.35, 0.35)
        q = math.sqrt(max(0.0, 1.0 - z * z))
        n = Vector((q * math.cos(a), q * math.sin(a), z))
        e = rng.uniform(0.78, 1.04)
        o = Vector((c[0] + n.x * r[0] * e, c[1] + n.y * r[1] * e, c[2] + n.z * r[2] * e))
        if plancher is not None and o.z < plancher:
            continue
        tour = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.4, 0.8)))
        axe = (tour - n * tour.dot(n)).normalized() + n * rng.uniform(0.15, 0.55) - Vector((0, 0, retombe * (1.0 - max(0.0, z))))
        dehors = n + Vector((0, 0, 0.45))
        t = taille * rng.uniform(0.75, 1.25)
        h = max(0.0, min(1.0, 0.5 + 0.5 * z + rng.uniform(-0.22, 0.22)))
        feuille(p, o - axe.normalized() * t * 0.35, axe, dehors, t, t * 0.62, _mel(bas, haut, h * 0.55), _mel(bas, haut, 0.25 + h * 0.85),
                n + Vector((0, 0, 0.35)))


def boule_fleurs(K, p, c, r, nb, taille, bas, haut, graine=0):
    """TG1 : tête d'hortensia ou de géranium : boule de petites fleurs à plat, plus claires en haut."""
    from mathutils import Vector
    rng = random.Random(graine * 104729 + 5)
    blob(K, p, c, (r * 0.84,) * 3, bas=_mel((0, 0, 0), bas, 0.62), haut=_mel((0, 0, 0), bas, 0.95), sub=1, graine=graine)
    for k in range(nb):
        z = 1.0 - (k + 0.5) / nb * 1.7
        a = k * 2.39996
        q = math.sqrt(max(0.0, 1.0 - z * z))
        n = Vector((q * math.cos(a), q * math.sin(a), z))
        o = Vector(c) + n * r * rng.uniform(0.92, 1.05)
        u = n.orthogonal().normalized()
        v = n.cross(u)
        an = rng.uniform(0, 1.57)
        u, v = u * math.cos(an) + v * math.sin(an), v * math.cos(an) - u * math.sin(an)
        t = taille * rng.uniform(0.85, 1.15)
        col = _mel(bas, haut, max(0.0, min(1.0, 0.45 + 0.5 * z + rng.uniform(-0.25, 0.25))))
        pts = [o + u * t, o + v * t, o - u * t, o - v * t]
        nn = tuple((n + Vector((0, 0, 0.25))).normalized())
        p._ajouter(pts, [(0, 1, 2, 3)], [dict(c=[col, _mel(col, (1, 1, 1), 0.18), col, _mel(col, (0, 0, 0), 0.10)], rug=0.65, metal=0.0,
                                              teinte=0, lisse=True, ao=False, coins=True, n=[nn] * 4)])


def lanterne(K, p, c, taille=1.0):
    """Lanterne de fonte à quatre pans, centrée en c (son milieu) : verre éclairé plus large en haut, chapeau pointu, culot,
    quatre montants. Les pans sont tournés d'un huitième de tour (un angle vers la rue)."""
    x, y, z = c
    t = taille
    f = dict(n=4, rug=0.4, metal=0.6, ao=False)
    p.cylindre((x, y, z), 0.095 * t, 0.34 * t, LUMIERE, rayon2=0.165 * t, n=4, rug=0.3, metal=1.0, ao=False)    # verre éclairé
    p.cylindre((x, y, z - 0.20 * t), 0.06 * t, 0.06 * t, K.FER, rayon2=0.115 * t, **f)                           # culot
    p.cylindre((x, y, z + 0.185 * t), 0.20 * t, 0.03 * t, K.FER, **f)                                            # rebord du chapeau
    p.cylindre((x, y, z + 0.275 * t), 0.19 * t, 0.15 * t, K.FER, rayon2=0.035 * t, **f)                          # chapeau
    p.cylindre((x, y, z + 0.385 * t), 0.022 * t, 0.07 * t, K.FER, n=6, rug=0.4, metal=0.6, ao=False)             # pointe
    for k in range(4):                                       # montants, sur les arêtes du verre
        ca, sa = math.cos(k * math.pi / 2), math.sin(k * math.pi / 2)
        p.boite(x + ca * 0.13 * t - 0.011, y + sa * 0.13 * t - 0.011, z - 0.17 * t, x + ca * 0.13 * t + 0.011,
                y + sa * 0.13 * t + 0.011, z + 0.17 * t, K.FER, rug=0.4, metal=0.6, ch=0, ao=False)


# -------------------------------------------------------------------- maisons de pierre

def pierre_fenetre(K, volets):
    p = K.Piece("Pierre_Fenetre_Volets" if volets else "Pierre_Fenetre")
    xa, xb, za, zb = 0.92, 2.08, 0.85, 2.72
    blocs(K, p, 0, W, 0, H, trous=[(xa - 0.17, za - 0.13, xb + 0.17, zb + 0.22)], graine=3 if volets else 5)
    K.tableaux(p, xa, za, xb, zb, 0.28)
    K.menuiserie(p, xa, za, xb, zb, 0.25, traverse=za + (zb - za) * 0.70, store_int=True)
    k = dict(rug=0.75, ch=0.03)
    p.boite(xa - 0.17, -0.07, za, xa, 0.03, zb, K.BLANC, **k)
    p.boite(xb, -0.07, za, xb + 0.17, 0.03, zb, K.BLANC, **k)
    p.boite(xa - 0.21, -0.09, zb, xb + 0.21, 0.03, zb + 0.22, K.BLANC, **k)
    p.boite(xa - 0.24, -0.18, za - 0.13, xb + 0.24, 0.28, za, K.BLANC, rug=0.75, ch=0.03)
    p.coulures.append((xa - 0.24, xb + 0.24, za - 0.13, 0.6, 0.12))
    if volets:
        K.volet(p, xa - 0.19, za + 0.03, zb - 0.02, -1)
        K.volet(p, xb + 0.19, za + 0.03, zb - 0.02, +1)
    return p


def pierre_plein(K):
    p = K.Piece("Pierre_Plein")
    blocs(K, p, 0, W, 0, H, graine=7)
    return p


def pierre_porte(K):
    """Travée de porte d'une maison de pierre : baie libre de 1,30 x 2,20 m, imposte vitrée, encadrement de pierre lisse."""
    p = K.Piece("Pierre_Porte")
    zl, zi = 2.20, 2.72
    blocs(K, p, 0, W, 0, H, trous=[(PX0 - 0.20, 0.0, PX1 + 0.20, zi + 0.24)], graine=9)
    K.tableaux(p, PX0, 0, PX1, zi, 0.26)
    k = dict(rug=0.75, ch=0.03)
    p.boite(PX0 - 0.20, -0.08, 0, PX0, 0.03, zi, K.BLANC, **k)
    p.boite(PX1, -0.08, 0, PX1 + 0.20, 0.03, zi, K.BLANC, **k)
    p.boite(PX0 - 0.25, -0.11, zi, PX1 + 0.25, 0.03, zi + 0.24, K.BLANC, **k)
    K.menuiserie(p, PX0, zl, PX1, zi, 0.20, c=K.gris(0.70), teinte=2, meneau=True, e=0.07)
    p.boite(PX0 - 0.05, -0.20, -0.04, PX1 + 0.05, 0.40, 0.03, K.SOCLE, rug=0.75, ch=0.02)
    p.boite(PX0 - 0.58, -0.055, 1.72, PX0 - 0.30, -0.03, 1.94, K.gris(0.80), teinte=2, rug=0.4, ch=0.01, seg=1)   # plaque du numéro
    p.boite(PX0 - 0.56, -0.045, 1.74, PX0 - 0.32, -0.035, 1.92, K.BLANC, rug=0.4, ch=0)
    p.boite(PX0 - 0.56, -0.058, 1.755, PX0 - 0.32, -0.04, 1.905, K.gris(0.80), teinte=2, rug=0.4, ch=0)
    n = len(p.v)
    p.texte("18", 0.125, K.BLANC, epaisseur=0.008)           # numéro inventé, le même sur chaque porte du témoin
    p.v[n:] = [(x + PX0 - 0.44, y - 0.058, z + 1.785) for x, y, z in p.v[n:]]
    p.boite(PX0 - 0.66, -0.16, 1.00, PX0 - 0.28, -0.03, 1.42, K.FER, rug=0.45, metal=0.5, ch=0.015, seg=1)       # boîte aux lettres
    p.boite(PX0 - 0.60, -0.168, 1.30, PX0 - 0.34, -0.158, 1.33, K.gris(0.05), rug=0.5, ch=0)
    return p


def pierre_socle(K):
    """Soubassement d'une maison sur une rue en pente : 1,8 m de gros blocs plus sombres (pivot en bas), tablette au sommet."""
    p = K.Piece("Pierre_Socle")
    sombres = [tuple(v * 0.86 for v in t) for t in TONS]
    blocs(K, p, 0, W, 0, 1.72, h=0.43, saillie=0.035, graine=11, tons=sombres, ch=0.016, longueurs=(0.75, 1.0, 1.25))
    p.boite(0, -0.10, 1.72, W, 0.02, 1.80, K.BLANC, rug=0.75, ch=0.02, axes="x")
    return p


def perron(K):
    """Marches de pierre le long du mur, jusqu'au seuil d'une porte : pivot au milieu du seuil, sur le mur ; le palier (1,7 x 1,05 m)
    est à la hauteur du seuil, cinq marches de 18 cm descendent vers -X (six hauteurs : 1,08 m) ; ouvert du côté du trottoir."""
    p = K.Piece("Perron")
    pierre = (0.80, 0.76, 0.69)
    p.boite(-0.85, -1.05, -1.9, 0.85, 0.0, 0.0, pierre, rug=0.8, ch=0.025)
    for i in range(5):
        p.boite(-0.85 - (i + 1) * 0.32, -1.05, -1.9, -0.85 - i * 0.32, 0.0, -(i + 1) * 0.18, pierre, rug=0.8, ch=0.02)
    return p


def mur_soutenement(K):
    """Mur de soutènement de pierre sur 3,0 m, 1,5 m de haut, couvert d'une dalle (on marche dessus, on s'y cache derrière)."""
    p = K.Piece("Mur_Soutenement")
    gris_pierre = [tuple(v * 0.86 for v in t) for t in TONS]
    blocs(K, p, 0, W, 0, 1.38, h=0.46, saillie=0.03, graine=13, tons=gris_pierre, ch=0.016, longueurs=(0.75, 1.0, 1.25))
    p.boite(0, -0.10, 1.38, W, 0.45, 1.50, (0.80, 0.76, 0.69), rug=0.8, ch=0.025, axes="x")
    p.boite(0, 0.02, 0, W, 0.40, 1.38, K.gris(0.6), teinte=1, rug=0.9, ch=0)
    return p


def grille_fer(K):
    """Grille de fer sur 3,0 m (0,95 m de haut), à poser sur un mur."""
    p = K.Piece("Grille_Fer")
    f = dict(rug=0.4, metal=0.6, ch=0, ao=False)
    for z in (0.08, 0.88):
        p.boite(0, 0.14, z, W, 0.18, z + 0.05, K.FER, **f)
    for i in range(22):
        x = 0.07 + i * (W - 0.14) / 21
        p.boite(x - 0.012, 0.148, 0.0, x + 0.012, 0.172, 0.95, K.FER, **f)
    for x in (0.0, W - 0.05):
        p.boite(x, 0.13, 0.0, x + 0.05, 0.19, 1.02, K.FER, **f)
    return p


def jardiniere(K):
    """Jardinière de pierre au pied d'une maison, sur 3,0 m : 1,05 m de large, 1,5 m de haut (pivot sur le mur, en bas),
    terre au sommet ; on s'y cache derrière, on monte dessus."""
    p = K.Piece("Jardiniere")
    gris_pierre = [tuple(v * 0.86 for v in t) for t in TONS]
    p.boite(0, -1.0, 0, W, 0.0, 1.36, K.gris(0.6), teinte=1, rug=0.9, ch=0)
    blocs(K, p, 0, W, 0, 1.38, h=0.46, saillie=0.03, graine=15, tons=gris_pierre, ch=0.016, y=-1.0, fond=False,
          longueurs=(0.75, 1.0, 1.25))
    p.boite(0, -1.09, 1.38, W, -0.72, 1.50, (0.80, 0.76, 0.69), rug=0.8, ch=0.025, axes="x")
    p.quad([(0, -0.72, 1.44), (W, -0.72, 1.44), (W, 0, 1.44), (0, 0, 1.44)], (0.30, 0.21, 0.15), (1.5, -0.4, 10), rug=0.95, ao=False)
    return p


def pierre_corniche(K):
    """Corniche de pierre sous le toit, sur une travée (0,24 m de haut)."""
    p = K.Piece("Pierre_Corniche")
    p.boite(0, -0.16, 0.0, W, 0.02, 0.10, K.BLANC, rug=0.75, ch=0.02, axes="x")
    p.boite(0, -0.28, 0.10, W, 0.02, 0.24, K.BLANC, rug=0.75, ch=0.03, axes="x")
    return p


def mur_uni(K):
    """Mur uni d'un mètre carré, étiré par l'instance (pignons et arrières, qu'on ne voit pas de la rue)."""
    p = K.Piece("Mur_Uni")
    p.quad([(0, 0, 0), (1, 0, 0), (1, 0, 1), (0, 0, 1)], K.gris(0.92), (0.5, -10, 0.5), teinte=1, rug=0.9, ao=False)
    return p


def mansart(K, lucarne):
    """Toit d'ardoise à la Mansart sur une travée : brisis raide de 2,2 m aux rangs d'ardoise peints, bande de zinc ; avec ou
    sans lucarne à fenêtre. Pivot en bas à gauche, sur le mur."""
    p = K.Piece("Mansart_Lucarne" if lucarne else "Mansart")
    n = 11
    for i in range(n):
        t0, t1 = i / n, (i + 1) / n
        y0, y1, z0, z1 = -0.10 + 0.65 * t0, -0.10 + 0.65 * t1, 2.2 * t0, 2.2 * t1
        p.quad([(0, y0, z0), (W, y0, z0), (W, y1, z1), (0, y1, z1)], ARDOISE[i % 3], (W / 2, -10.0, 5.0), rug=0.55, ao=False)
    p.boite(0, -0.16, -0.05, W, 0.02, 0.06, ZINC, rug=0.4, metal=0.5, ch=0.02, axes="x")
    p.boite(0, 0.50, 2.18, W, 0.66, 2.27, ZINC, rug=0.4, metal=0.5, ch=0.02, axes="x")
    if lucarne:
        xa, xb = 0.95, 2.05
        p.boite(xa, 0.02, 0.22, xb, 0.95, 1.78, K.BLANC, rug=0.75, ch=0.03)
        K.menuiserie(p, xa + 0.14, 0.42, xb - 0.14, 1.60, 0.02, traverse=1.22, store_int=True)
        p.boite(xa - 0.10, -0.10, 1.78, xb + 0.10, 1.00, 1.88, ZINC, rug=0.4, metal=0.5, ch=0.025)
        p.boite(xa - 0.04, -0.06, 1.88, xb + 0.04, 0.98, 2.05, ARDOISE[1], rug=0.55, ch=0.03, effile=(1.0, 0.25))
    return p


def toit_zinc(K):
    p = K.Piece("Toit_Zinc")
    p.quad([(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)], ZINC, (0.5, 0.5, 10), rug=0.45, metal=0.4, ao=False)
    return p


# -------------------------------------------------------------------- mobilier et plantes de la rue

def lanterne_mur(K):
    """Lanterne murale sur potence de fer : pivot sur le mur, la lanterne à 55 cm du mur."""
    p = K.Piece("Lanterne_Mur")
    f = dict(rug=0.4, metal=0.6, ch=0, ao=False)
    p.boite(-0.03, -0.60, 0.30, 0.03, 0.0, 0.35, K.FER, **f)
    p.boite(-0.03, -0.05, -0.10, 0.03, 0.0, 0.35, K.FER, **f)
    p.boite(-0.02, -0.34, 0.02, 0.02, -0.30, 0.34, K.FER, mat=None, **f)
    lanterne(K, p, (0.0, -0.58, 0.02), 1.1)
    return p


def lampadaire(K):
    """Lampadaire de fonte à lanterne (4,6 m), pivot au pied."""
    p = K.Piece("Lampadaire")
    f = dict(rug=0.4, metal=0.6, ao=False)
    # TG1 : fût de fonte mouluré (socle, bagues, cannelures), 24 côtés : il se voit de très près
    for z, h, r0, r1 in ((0.05, 0.10, 0.21, 0.21), (0.13, 0.06, 0.21, 0.17), (0.40, 0.48, 0.155, 0.135), (0.67, 0.06, 0.165, 0.165),
                         (0.74, 0.08, 0.165, 0.10), (0.98, 0.40, 0.095, 0.085), (1.20, 0.05, 0.12, 0.12), (2.55, 2.66, 0.062, 0.050),
                         (3.88, 0.05, 0.10, 0.10), (3.96, 0.10, 0.10, 0.055), (4.03, 0.04, 0.085, 0.085)):
        p.cylindre((0, 0, z), r0, h, K.FER, rayon2=r1, n=24, **f)
    for k in range(8):
        a = k * math.pi / 4
        p.cylindre((0.148 * math.cos(a), 0.148 * math.sin(a), 0.40), 0.016, 0.42, K.FER, n=6, **f)
        p.cylindre((0.056 * math.cos(a), 0.056 * math.sin(a), 2.50), 0.009, 2.50, K.FER, n=5, **f)
    lanterne(K, p, (0.0, 0.0, 4.30), 1.7)
    return p


def borne(K):
    """Borne de fonte à boule (0,95 m), pivot au pied."""
    p = K.Piece("Borne")
    f = dict(rug=0.4, metal=0.6, ao=False)
    for z, h, r0, r1 in ((0.05, 0.10, 0.12, 0.12), (0.12, 0.05, 0.12, 0.085), (0.42, 0.56, 0.080, 0.066), (0.66, 0.04, 0.085, 0.085),
                         (0.75, 0.14, 0.066, 0.062), (0.83, 0.04, 0.088, 0.088)):      # TG1 : 20 côtés, bagues
        p.cylindre((0, 0, z), r0, h, K.FER, rayon2=r1, n=20, **f)
    blob(K, p, (0, 0, 0.92), (0.085, 0.085, 0.085), bas=K.FER, haut=tuple(v * 1.6 for v in K.FER), sub=3)
    return p


def pot_fleurs(K):
    p = K.Piece("Pot_Fleurs")
    p.ponderer = False
    p.cylindre((0, 0, 0.24), 0.17, 0.48, K.TERRE_CUITE, rayon2=0.26, n=24, rug=0.8)
    p.cylindre((0, 0, 0.50), 0.285, 0.08, K.TERRE_CUITE, n=24, rug=0.8)
    p.cylindre((0, 0, 0.545), 0.24, 0.02, (0.20, 0.14, 0.10), n=16, rug=0.95)
    for k, (dx, dy, dz, r) in enumerate(((0, 0, 0.86, 0.33), (0.16, 0.08, 0.72, 0.23), (-0.15, -0.10, 0.74, 0.24), (0.02, 0.10, 1.10, 0.22))):
        touffe(K, p, (dx, dy, dz), (r, r, r * 1.05), 110 if r > 0.3 else 60, 0.15, graine=k, plancher=0.52)
    return p


def massif_hortensias(K):
    """Massif d'hortensias (2,0 m de long) : masse verte et grosses fleurs roses, à poser sur un muret ou au pied d'un mur."""
    p = K.Piece("Massif_Hortensias")
    p.ponderer = False
    rng = random.Random(4)
    for k in range(6):                                        # TG1 : grandes feuilles, puis 15 têtes de fleurs
        touffe(K, p, (0.2 + k * 0.32, rng.uniform(-0.08, 0.06), 0.33), (0.40, 0.38, 0.36), 75, 0.21, graine=k, plancher=0.0)
    roses = [((0.93, 0.45, 0.66), (1.0, 0.72, 0.84)), ((0.86, 0.38, 0.62), (0.98, 0.62, 0.80)), ((0.78, 0.50, 0.80), (0.93, 0.74, 0.93))]
    for k in range(15):
        bas, haut = roses[k % 3]
        x, t = 0.12 + 1.76 * (k + rng.uniform(-0.3, 0.3)) / 14.0, (k * 0.618) % 1.0
        boule_fleurs(K, p, (x, -0.36 + 0.42 * t, 0.42 + 0.34 * t + rng.uniform(-0.03, 0.05)), rng.uniform(0.125, 0.165), 80, 0.031, bas, haut,
                     graine=20 + k)
    return p


def lierre(K):
    """Lierre plaqué sur un mur (1,6 x 2,6 m) : pivot en bas à gauche, sur le mur."""
    p = K.Piece("Lierre")
    p.ponderer = False                                        # TG1 : tiges qui grimpent et vraies feuilles
    from mathutils import Vector
    rng = random.Random(6)
    tige, bas, haut = (0.30, 0.22, 0.15), (0.07, 0.21, 0.07), (0.44, 0.66, 0.17)
    feuilles = []
    for k in range(13):
        x, z, a = rng.uniform(0.25, 1.35), 0.0, rng.uniform(1.15, 2.0)
        but = rng.uniform(1.1, 2.6)
        while z < but and 0.02 < x < 1.58:
            pas = 0.11
            a += rng.uniform(-0.30, 0.30) + (1.57 - a) * 0.12
            x2, z2 = x + math.cos(a) * pas, z + math.sin(a) * pas
            u = Vector((-(z2 - z), 0, x2 - x)).normalized() * 0.008
            p.quad([(x - u.x, -0.02, z - u.z), (x + u.x, -0.02, z + u.z), (x2 + u.x, -0.02, z2 + u.z), (x2 - u.x, -0.02, z2 - u.z)], tige,
                   (x, -9.0, z), rug=0.8, ao=False)
            x, z = x2, z2
            for m in range(6 if z < but * 0.75 else 4):
                feuilles.append((x + rng.gauss(0, 0.10), z + rng.gauss(0, 0.09)))
    for x, z in feuilles:
        if not (0.0 < x < 1.6 and 0.02 < z < 2.65):
            continue
        t, e = rng.uniform(0.085, 0.15), rng.uniform(0.03, 0.13)
        axe = Vector((rng.uniform(-0.8, 0.8), -0.35, rng.uniform(-1.0, 0.15)))
        h = max(0.0, min(1.0, 0.25 + 0.30 * z / 2.6 + 3.2 * e * 0.8 + rng.uniform(-0.25, 0.25)))
        feuille(p, (x, -e, z), axe, (0, -1, 0.35), t, t * 0.95, _mel(bas, haut, h * 0.6), _mel(bas, haut, 0.2 + h * 0.8),
                (rng.uniform(-0.45, 0.45), -1.0, 0.45))
    return p


def arbre_rue(K):
    """Arbre de rue (6,5 m) : tronc un peu penché, feuillage en grosses masses claires au sommet. Pour la rue témoin : les
    arbres de la carte restent l'affaire de la carte."""
    p = K.Piece("Arbre_Rue")
    tronc = (0.40, 0.27, 0.18)
    p.cylindre((0.05, 0, 1.5), 0.17, 3.0, tronc, rayon2=0.12, n=8, rug=0.9)
    p.cylindre((0.20, 0, 3.6), 0.12, 1.5, tronc, rayon2=0.08, n=8, rug=0.9)
    for k, (x, y, z, r) in enumerate(((0.2, 0, 5.0, 1.5), (1.2, 0.5, 4.5, 1.2), (-0.9, -0.4, 4.6, 1.25), (0.4, -1.0, 4.9, 1.1),
                                      (0.1, 1.0, 5.2, 1.1), (0.5, 0.1, 5.9, 1.15), (-0.6, 0.7, 5.5, 0.95))):
        blob(K, p, (x, y, z), (r, r, r * 0.85), bas=(0.20, 0.42, 0.13), haut=(0.66, 0.82, 0.24), graine=60 + k)
    return p


def bac_fenetre(K):
    """Jardinière de fenêtre (1,1 m) pleine de fleurs, à poser sur un appui : pivot au milieu, contre le mur."""
    p = K.Piece("Bac_Fenetre")
    p.boite(-0.55, -0.24, 0.0, 0.55, -0.02, 0.17, K.TERRE_CUITE, rug=0.8, ch=0.02)
    rng = random.Random(21)
    p.ponderer = False
    for k in range(6):
        touffe(K, p, (-0.45 + k * 0.18, -0.14, 0.23), (0.14, 0.14, 0.13), 26, 0.085, graine=k, plancher=0.12, retombe=0.8)
    fleurs = [((0.80, 0.16, 0.20), (1.0, 0.45, 0.42)), ((0.93, 0.45, 0.66), (1.0, 0.72, 0.84)), ((0.95, 0.70, 0.15), (1.0, 0.90, 0.45))]
    for k in range(9):
        bas, haut = fleurs[k % 3]
        boule_fleurs(K, p, (-0.46 + 0.115 * k, rng.uniform(-0.26, -0.10), 0.33 + rng.uniform(0, 0.09)), 0.055, 22, 0.021, bas, haut,
                     graine=30 + k)
    return p


def feuilles_mortes(K):
    """Feuilles mortes éparses sur 3,0 x 1,5 m de sol (36 petits carrés orangés, à plat) : presque gratuites, et l'image du
    créateur en a partout."""
    p = K.Piece("Feuilles_Mortes")
    rng = random.Random(23)
    tons = [(0.90, 0.48, 0.10), (0.96, 0.66, 0.16), (0.72, 0.34, 0.10), (0.85, 0.58, 0.20)]
    p.ponderer = False                                        # TG1 : vraies feuilles recourbées, plus nombreuses au bord du mur
    for k in range(60):
        x, y, a = rng.uniform(0.05, 2.95), rng.uniform(0.0, 1.0) ** 1.8 * 1.45 + 0.03, rng.uniform(0, 6.28)
        t, c = rng.uniform(0.075, 0.125), rng.choice(tons)
        feuille(p, (x, y, 0.022 + rng.uniform(0, 0.012)), (math.cos(a), math.sin(a), rng.uniform(0.0, 0.16)), (0, 0, 1), t, t * 0.72,
                _mel(c, (0.30, 0.12, 0.04), 0.35), _mel(c, (1.0, 0.85, 0.35), 0.30), (0, 0, 1), pli=0.10)
    return p


# -------------------------------------------------------------------- commerces de la rue, marché

Z_BANDEAU = (2.50, 3.02)          # le bandeau de bois peint qui porte l'enseigne, au-dessus de la devanture
CREME = (0.97, 0.92, 0.80)
PRODUITS = [((0.62, 0.10, 0.08), (0.92, 0.22, 0.14)), ((0.80, 0.40, 0.06), (1.0, 0.66, 0.16)), ((0.36, 0.56, 0.12), (0.66, 0.86, 0.28)),
            ((0.85, 0.70, 0.12), (1.0, 0.92, 0.36)), ((0.26, 0.10, 0.30), (0.50, 0.24, 0.56)), ((0.30, 0.52, 0.16), (0.58, 0.80, 0.32))]


def pierre_devanture(K, porte):
    """Rez-de-chaussée de commerce d'une maison de pierre : devanture de bois peint (couleur d'accent) plaquée sur la pierre,
    vitrine sur une allège à panneau, bandeau pour l'enseigne ; avec `porte`, baie libre de 1,30 x 2,20 m et imposte."""
    p = K.Piece("Pierre_Devanture_Porte" if porte else "Pierre_Devanture")
    zf0, zf1 = Z_BANDEAU
    x0, x1 = 0.10, W - 0.10
    blocs(K, p, 0, W, 0, H, trous=[(x0, 0.0, x1, zf1 + 0.04)], graine=17 if porte else 19)
    K.tableaux(p, x0, 0, x1, zf1 + 0.04, 0.22)
    k = dict(teinte=2, rug=0.45, ch=0.015, seg=1)
    c, clair = K.gris(0.78), K.gris(0.92)
    for xa in (x0, x1 - 0.20):                                # pilastres de bois
        p.boite(xa, -0.07, 0, xa + 0.20, 0.06, zf0, c, **k)
        p.boite(xa + 0.04, -0.085, 0.70, xa + 0.16, -0.06, zf0 - 0.12, clair, **k)
    p.boite(x0 - 0.04, -0.10, zf0, x1 + 0.04, 0.06, zf1, c, **k)                    # bandeau de l'enseigne
    p.boite(x0 - 0.08, -0.17, zf1, x1 + 0.08, 0.06, zf1 + 0.07, clair, **k)         # petite corniche
    p.coulures.append((x0, x1, zf1, 0.3, 0.10))
    if porte:
        for xa, xb in ((x0 + 0.20, PX0 - 0.06), (PX1 + 0.06, x1 - 0.20)):
            p.boite(xa, -0.05, 0, xb, 0.05, 0.60, c, **k)
            K.menuiserie(p, xa, 0.60, xb, zf0, 0.02, c=c, teinte=2, meneau=False, e=0.06)
        p.boite(PX0 - 0.06, -0.06, 0, PX0, 0.06, zf0, c, **k)
        p.boite(PX1, -0.06, 0, PX1 + 0.06, 0.06, zf0, c, **k)
        K.menuiserie(p, PX0, 2.20, PX1, zf0, 0.02, c=c, teinte=2, meneau=False, e=0.06)
        p.boite(PX0 - 0.05, -0.20, -0.04, PX1 + 0.05, 0.30, 0.03, K.SOCLE, rug=0.75, ch=0.02)
    else:
        p.boite(x0 + 0.20, -0.06, 0, x1 - 0.20, 0.05, 0.60, c, **k)
        p.boite(x0 + 0.30, -0.078, 0.10, x1 - 0.30, -0.05, 0.50, clair, **k)
        K.menuiserie(p, x0 + 0.20, 0.60, x1 - 0.20, zf0, 0.02, c=c, teinte=2, meneau=True, traverse=2.05, e=0.06)
    return p


def enseigne_rue(K, nom, mot):
    """Enseigne peinte sur le bandeau d'une devanture : lettres crème, centrées sur le pivot (noms inventés, en français)."""
    p = K.Piece(nom)
    p.texte(mot, 0.27, CREME, epaisseur=0.02)
    return p


def _toile(K, p, x0, x1, y0, z0, y1, z1, n, lambrequin=0.18):
    """Toile rayée (accent et crème), vue des deux côtés, du bord (y0, z0) au bord (y1, z1), avec son lambrequin au bord y0."""
    for k in range(n):
        xa, xb = x0 + (x1 - x0) * k / n, x0 + (x1 - x0) * (k + 1) / n
        c, t = (K.TEINTE, 2) if k % 2 == 0 else (CREME, 0)
        pts = [(xa, y0, z0), (xb, y0, z0), (xb, y1, z1), (xa, y1, z1)]
        p.quad(pts, c, (0, 0, 50), teinte=t, rug=0.85, ao=False)
        p.quad(pts, tuple(v * 0.72 for v in c), (0, 0, -50), teinte=t, rug=0.85, ao=False)
        bas = [(xa, y0, z0), (xb, y0, z0), (xb - 0.04, y0, z0 - lambrequin), (xa + 0.04, y0, z0 - lambrequin)]
        p.quad(bas, c, (0, y0 - 50, 0), teinte=t, rug=0.85, ao=False)
        p.quad(bas, tuple(v * 0.72 for v in c), (0, y0 + 50, 0), teinte=t, rug=0.85, ao=False)


def etal(K):
    """Étal de marché : 2,4 x 1,2 m, toile rayée à 2,1 m ; pivot au milieu, au sol, le client du côté -Y. Table de bois, six
    cagettes de fruits et de légumes. On se cache derrière, on saute dessus (0,84 m)."""
    p = K.Piece("Etal")
    bois, sombre = (0.66, 0.48, 0.30), (0.45, 0.31, 0.19)
    k = dict(rug=0.8, ch=0.012, seg=1)
    p.boite(-1.2, -0.6, 0.76, 1.2, 0.6, 0.84, bois, **k)
    p.boite(-1.15, -0.55, 0.0, 1.15, 0.55, 0.76, sombre, rug=0.85, ch=0)              # jupe de toile sombre sous la table
    for x in (-1.2, 1.13):
        p.boite(x, -0.60, 0.0, x + 0.07, -0.53, 2.06, bois, **k)
        p.boite(x, 0.53, 0.0, x + 0.07, 0.60, 2.40, bois, **k)
    _toile(K, p, -1.35, 1.35, -0.92, 2.04, 0.70, 2.42, 9)
    rng = random.Random(31)
    for n in range(6):
        cx, rang = -0.80 + (n % 3) * 0.80, n // 3
        cy, cz = (-0.30, 0.84) if rang == 0 else (0.28, 0.98)
        if rang:
            p.boite(cx - 0.36, cy - 0.24, 0.84, cx + 0.36, cy + 0.24, 0.98, sombre, rug=0.85, ch=0)
        p.boite(cx - 0.34, cy - 0.22, cz, cx + 0.34, cy + 0.22, cz + 0.13, bois, **k)
        bas, haut = PRODUITS[n]
        for m in range(6):
            r = rng.uniform(0.075, 0.095)
            blob(K, p, (cx - 0.22 + (m % 3) * 0.22, cy - 0.10 + (m // 3) * 0.20, cz + 0.15 + rng.uniform(0, 0.03)), (r, r, r),
                 bas=bas, haut=haut, sub=1, graine=n * 10 + m)
    return p


def ardoise(K):
    """Ardoise de trottoir (chevalet, 0,6 x 0,95 m) : deux panneaux noirs à cadre de bois, quelques traits de craie."""
    from mathutils import Matrix
    p = K.Piece("Ardoise")
    bois = (0.66, 0.48, 0.30)
    for sens in (-1, 1):
        m = Matrix.Translation((0, sens * 0.22, 0)) @ Matrix.Rotation(math.radians(13.0 * sens), 4, "X")
        p.boite(-0.30, -0.02, 0.0, 0.30, 0.02, 0.97, bois, rug=0.8, ch=0.008, seg=1, mat=m)
        y = -0.024 if sens < 0 else 0.024
        p.boite(-0.25, min(y, 0), 0.10, 0.25, max(y, 0), 0.90, (0.09, 0.10, 0.11), rug=0.6, ch=0, mat=m)
        for z, l in ((0.76, 0.30), (0.62, 0.38), (0.50, 0.24), (0.36, 0.34)):
            p.boite(-l / 2, min(y * 1.2, 0), z, l / 2, max(y * 1.2, 0), z + 0.035, CREME, rug=0.7, ch=0, mat=m, ao=False)
    return p


def bac_plantes(K):
    """Bac de bois peint (1,2 x 0,5 m) : arbuste taillé et fleurs. Pivot au milieu, au sol."""
    p = K.Piece("Bac_Plantes")
    c = K.gris(0.72)
    p.boite(-0.60, -0.25, 0.04, 0.60, 0.25, 0.48, c, teinte=2, rug=0.6, ch=0.015, seg=1)
    p.boite(-0.63, -0.28, 0.42, 0.63, 0.28, 0.50, K.gris(0.86), teinte=2, rug=0.6, ch=0.012, seg=1)
    for x in (-0.56, 0.48):
        for y in (-0.22, 0.14):
            p.boite(x, y, 0.0, x + 0.08, y + 0.08, 0.05, K.FER, rug=0.5, ch=0)
    p.ponderer = False
    for k, (x, r) in enumerate(((-0.30, 0.30), (0.05, 0.36), (0.36, 0.27))):
        touffe(K, p, (x, 0.0, 0.50 + r * 0.8), (r, r * 0.8, r), 80, 0.14, graine=70 + k, plancher=0.45)
    rng = random.Random(33)
    for k in range(8):
        bas, haut = (((0.80, 0.16, 0.20), (1.0, 0.45, 0.42)), ((0.95, 0.70, 0.15), (1.0, 0.90, 0.45)))[k % 2]
        boule_fleurs(K, p, (rng.uniform(-0.52, 0.52), rng.choice((-0.2, 0.2)), 0.56 + rng.uniform(0, 0.06)), 0.07, 30, 0.024, bas, haut,
                     graine=80 + k)
    return p


# -------------------------------------------------------------------- sols

def sol_paves(K):
    """Chaussée pavée, 3,0 x 3,0 m, la rue le long de X : rangs de pavés en travers, de tons variés, joints sombres."""
    p = K.Piece("Sol_Paves")
    p.quad([(0, 0, 0), (W, 0, 0), (W, W, 0), (0, W, 0)], (0.27, 0.25, 0.27), (1.5, 1.5, 10), rug=0.8, ao=False)
    rng = random.Random(8)
    nx, j = 15, 0.012
    for r in range(nx):
        xa, xb = W * r / nx, W * (r + 1) / nx
        y = -0.15 if r % 2 else 0.0
        while y < W - 0.01:
            l = rng.choice((0.26, 0.30, 0.34))
            ya, yb = max(0.0, y), min(W, y + l)
            if yb - ya > 0.05:
                c = rng.choice(PAVES)
                p.quad([(xa + j, ya + j, 0.014), (xb - j, ya + j, 0.014), (xb - j, yb - j, 0.014), (xa + j, yb - j, 0.014)], c,
                       (1.5, 1.5, 10), rug=rng.choice((0.38, 0.45, 0.52)), ao=False)
            y += l
    return p


def sol_dalles(K):
    """Trottoir de dalles de pierre, 3,0 x 1,8 m (pivot au coin, épaisseur 14 cm), bordure comprise du côté -Y."""
    p = K.Piece("Sol_Dalles")
    rng = random.Random(9)
    p.boite(0, 0, -0.5, W, 1.8, 0.126, (0.40, 0.37, 0.36), rug=0.8, ch=0)
    for r in range(3):
        ya, yb = 0.20 + 1.6 * r / 3, 0.20 + 1.6 * (r + 1) / 3
        x = -0.4 if r % 2 else 0.0
        while x < W - 0.01:
            xa, xb = max(0.0, x), min(W, x + 0.8)
            if xb - xa > 0.05:
                p.quad([(xa + 0.01, ya + 0.01, 0.14), (xb - 0.01, ya + 0.01, 0.14), (xb - 0.01, yb - 0.01, 0.14),
                        (xa + 0.01, yb - 0.01, 0.14)], rng.choice(DALLES), (1.5, 1.0, 10), rug=0.6, ao=False)
            x += 0.8
    for k in range(3):                                       # bordure de pierre
        p.boite(k * 1.0 + 0.008, 0.0, -0.3, (k + 1) * 1.0 - 0.008, 0.19, 0.145, (0.66, 0.62, 0.58), rug=0.7, ch=0.02)
    return p


# -------------------------------------------------------------------- lointain

def silhouette(K, nom):
    """Silhouettes du lointain, très simples (elles ne se voient qu'à 150 m et plus) : « Loin_Ville » : un quartier de maisons
    claires à toits d'ardoise sur 120 m ; « Loin_Colline » : la colline boisée et son grand édifice à quatre tours."""
    p = K.Piece(nom)
    rng = random.Random(12)
    if nom == "Loin_Ville":
        for k in range(46):
            x, y = rng.uniform(0, 120), rng.uniform(0, 60)
            l, d, hh = rng.uniform(7, 14), rng.uniform(7, 11), rng.uniform(7, 14)
            ton = rng.choice(TONS)
            p.boite(x, y, -10.0, x + l, y + d, hh, tuple(v * 0.93 for v in ton), teinte=1, rug=0.9, ch=0, ao=False)
            p.boite(x - 0.3, y - 0.3, hh, x + l + 0.3, y + d + 0.3, hh + 2.4, ARDOISE[k % 3], rug=0.6, ch=0, ao=False,
                    effile=(1.0, 0.78))
        for k in range(26):
            blob(K, p, (rng.uniform(0, 120), rng.uniform(0, 60), 5.0), (4.5, 4.5, 5.0), bas=(0.12, 0.28, 0.11), haut=(0.36, 0.56, 0.20),
                 sub=1, graine=k)
    else:
        for k in range(22):
            a = rng.uniform(0, 6.28)
            d = rng.uniform(0, 1)
            blob(K, p, (math.cos(a) * 70 * d, math.sin(a) * 45 * d, 12 + 26 * (1 - d)), (34, 30, 20), bas=(0.13, 0.29, 0.12),
                 haut=(0.36, 0.55, 0.22), sub=2, graine=100 + k)
        pierre = (0.86, 0.80, 0.70)
        p.boite(-22, -9, 40, 22, 9, 62, pierre, rug=0.9, ch=0, ao=False)
        p.boite(-23, -10, 62, 23, 10, 68, ARDOISE[0], rug=0.6, ch=0, ao=False, effile=(1.0, 0.75))
        for x in (-20, 20):
            for y in (-8, 8):
                p.boite(x - 3.5, y - 3.5, 40, x + 3.5, y + 3.5, 78, pierre, rug=0.9, ch=0, ao=False)
                p.boite(x - 3.8, y - 3.8, 78, x + 3.8, y + 3.8, 86, pierre, rug=0.9, ch=0, ao=False, effile=(1.0, 0.25))
    return p


def pieces(K):
    return [lambda: pierre_fenetre(K, True), lambda: pierre_fenetre(K, False), lambda: pierre_plein(K), lambda: pierre_porte(K),
            lambda: pierre_socle(K), lambda: perron(K), lambda: mur_soutenement(K), lambda: grille_fer(K),
            lambda: jardiniere(K), lambda: pierre_corniche(K), lambda: mur_uni(K),
            lambda: K.sol("Sol_Herbe", K.hexa("#557F38")), lambda: K.sol("Sol_Terre", K.hexa("#8C7A5E")),
            lambda: mansart(K, True), lambda: mansart(K, False), lambda: toit_zinc(K),
            lambda: lanterne_mur(K), lambda: lampadaire(K), lambda: borne(K), lambda: pot_fleurs(K),
            lambda: massif_hortensias(K), lambda: lierre(K), lambda: arbre_rue(K), lambda: sol_paves(K), lambda: sol_dalles(K),
            lambda: bac_fenetre(K), lambda: feuilles_mortes(K),
            lambda: pierre_devanture(K, False), lambda: pierre_devanture(K, True), lambda: etal(K), lambda: ardoise(K),
            lambda: bac_plantes(K),
            lambda: enseigne_rue(K, "Enseigne_Boulangerie", "BOULANGERIE"), lambda: enseigne_rue(K, "Enseigne_Fromagerie", "FROMAGERIE"),
            lambda: enseigne_rue(K, "Enseigne_Fleurs", "FLEURS"), lambda: enseigne_rue(K, "Enseigne_Cafe", "CAFÉ DU PONT"),
            lambda: silhouette(K, "Loin_Ville"), lambda: silhouette(K, "Loin_Colline")]
