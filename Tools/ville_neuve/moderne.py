"""DA2 secteur 1, les Halles (28/12, TASKS/DA2-ville-par-secteurs.md) : des immeubles modernes tous différents.

Sans Blender ni Unreal : à partir d'un îlot, des parcelles (largeurs, angles à pan coupé) ; à partir d'une parcelle, des volumes
(niveaux, retraits, tours) et les pièces du kit `Tools/facades/kit_moderne.py` posées sur leurs faces.

Repère : celui de la ville (x = nord, y = est, en mètres). Les pièces sortent dans le repère d'Unreal (cm), même convention que
facades_kit.pieces_monde : X local le long du mur, Y local vers la rue.
"""
import math
import random

QUARTIERS = ("HALLES", "SQUARE_4")          # secteur 1 (DA2)
TRAVEE, ETAGE, RDC = 3.0, 3.1, 4.5          # les cotes du kit (immeuble.py)
NOYAU_M = 0.35                              # le noyau plein est en retrait des façades (tableaux de fenêtre : 30 cm)
LARGEURS = (9.0, 27.0)                      # largeur d'une parcelle (m)
NIVEAUX = ((2, 2), (3, 3), (4, 3), (5, 2), (6, 1), (7, 1))     # (étages sur le rez-de-chaussée, poids)
TOUR = (8, 14)                              # étages d'une tour sur son socle
CHANFREIN_M = 4.0

# style : (murs, accents) ; charte DA3 : murs peu saturés, ni bleu police, ni orange détenu, ni or du butin
TEINTES = {   # 28/12, images du créateur : pierre crème, brique claire, verre bleuté (saturation des murs <= 36 %, charte DA3)
    "VERRE": (("#8FA9BC", "#E4E0D6"), ("#9BB2BE", "#E4E0D6"), ("#86A4BA", "#55595E"), ("#94A8B4", "#E4E0D6")),
    "BETON": (("#E6DECD", "#55595E"), ("#EFECE4", "#3E5A48"), ("#D9C7A6", "#55595E"), ("#CFC8BB", "#B9B7B1")),
    "BRIQUE": (("#AD7E6E", "#E4DCCB"), ("#BC8F7C", "#E4DCCB"), ("#9C7264", "#E4DCCB"), ("#B59A86", "#55595E")),
    "METAL": (("#C3C4C0", "#4A4D52"), ("#DCD9D1", "#4A4D52"), ("#B3B9B4", "#E4E0D6"), ("#D2C3A9", "#55595E")),
}
POIDS = {"VERRE": 2, "BETON": 3, "BRIQUE": 3, "METAL": 2}
AUVENTS = ("#D8C7A6", "#CDB892", "#E3D5B8", "#BFA882", "#62393C")   # stores beiges (images du créateur, 28/12)
RDC_TEINTES = ("#CFC6B4", "#66696D", "#E4DED2", "#9A948A", "#BDAF97")   # rez-de-chaussée : pierre ou béton, neutres


# ---------------------------------------------------------------- géométrie

def _sub(a, b):
    return (a[0] - b[0], a[1] - b[1])


def _dist(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


def _lerp(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)


def aire_signee(poly):
    return 0.5 * sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(poly, poly[1:] + poly[:1]))


def normale(poly, i):
    """Normale vers dehors de l'arête i (poly[i] -> poly[i + 1])."""
    a, b = poly[i], poly[(i + 1) % len(poly)]
    L = _dist(a, b) or 1.0
    s = 1.0 if aire_signee(poly) > 0 else -1.0
    return (s * (b[1] - a[1]) / L, -s * (b[0] - a[0]) / L)


def retrait(poly, distances):
    """Le polygone dont l'arête i est rentrée de distances[i] m. None si le résultat se retourne ou devient trop petit."""
    n = len(poly)
    droites = []
    for i in range(n):
        a, b = poly[i], poly[(i + 1) % n]
        nx, ny = normale(poly, i)
        d = distances[i]
        droites.append(((a[0] - nx * d, a[1] - ny * d), _sub(b, a), (nx, ny), d))
    sortie = []
    for i in range(n):
        p0, u, _, d0 = droites[i - 1]
        p1, v, (nx, ny), d1 = droites[i]
        det = u[0] * v[1] - u[1] * v[0]
        if abs(det) < 1e-6 * (math.hypot(*u) * math.hypot(*v) or 1.0):
            sortie.append((poly[i][0] - nx * d1, poly[i][1] - ny * d1))
            continue
        w = _sub(p1, p0)
        t = (w[0] * v[1] - w[1] * v[0]) / det
        sortie.append((p0[0] + u[0] * t, p0[1] + u[1] * t))
    for i in range(n):                                   # aucune arête retournée, aucune pointe
        a, b = sortie[i], sortie[(i + 1) % n]
        u = _sub(poly[(i + 1) % n], poly[i])
        e = _sub(b, a)
        if u[0] * e[0] + u[1] * e[1] <= 0 or _dist(a, poly[i]) > 3.0 * max(distances) + 0.01:
            return None
    if aire_signee(sortie) * aire_signee(poly) <= 0 or abs(aire_signee(sortie)) < 20.0:
        return None
    return sortie


# ---------------------------------------------------------------- parcelles

def decoupe(longueur, rng):
    """Les coupes (0 à 1) d'un côté d'îlot : des parcelles de largeurs différentes."""
    largeurs = []
    while sum(largeurs) < longueur - LARGEURS[0] * 0.5:
        largeurs.append(rng.uniform(*LARGEURS))
    largeurs = largeurs or [longueur]
    total, t, sortie = sum(largeurs), 0.0, [0.0]
    for w in largeurs:
        t += w / total
        sortie.append(t)
    sortie[-1] = 1.0
    return sortie


def _angle(a, b, c):
    """Angle (degrés) en a entre a->b et a->c."""
    u, v = _sub(b, a), _sub(c, a)
    n = (math.hypot(*u) * math.hypot(*v)) or 1.0
    return math.degrees(math.acos(max(-1.0, min(1.0, (u[0] * v[0] + u[1] * v[1]) / n))))


def _tourne(p, q):
    """Vrai si la parcelle q suit la parcelle p en tournant le coin d'un îlot (façades sur rue de directions différentes)."""
    a, b, bi, _ = p
    c, d, _, ci = q
    return _dist(b, c) < 0.3 and _dist(bi, ci) < 0.6 and _angle(b, (2 * b[0] - a[0], 2 * b[1] - a[1]), d) > 30.0


def parcelles(pieces, rng):
    """Les pièces d'un îlot fermé ([a, b, bi, ai] : rue a -> b, cour derrière) en parcelles {poly, aretes} ; les deux moitiés d'un
    coin d'îlot (coupe en diagonale) deviennent un seul immeuble d'angle, souvent à pan coupé."""
    deux = []
    for i, (a, b, bi, ai) in enumerate(pieces):          # une parcelle qui fait à elle seule tout un côté : coupée en deux
        if _tourne(pieces[i - 1], pieces[i]) and _tourne(pieces[i], pieces[(i + 1) % len(pieces)]) and _dist(a, b) >= 12.0:
            m, mi = _lerp(a, b, 0.5), _lerp(ai, bi, 0.5)
            deux += [[a, m, mi, ai], [m, b, bi, mi]]
        else:
            deux.append([a, b, bi, ai])
    pieces = deux
    n = len(pieces)
    pris = [False] * n
    sortie = []
    for i in range(n):
        a, b, bi, ai = pieces[i]
        j = (i - 1) % n
        pa, pb, pbi, pai = pieces[j]
        coin = n > 2 and not pris[i] and not pris[j] and _tourne(pieces[j], pieces[i])
        if not coin:
            continue
        pris[i] = pris[j] = True
        poly, aretes = [pa], []
        c = min(CHANFREIN_M, 0.3 * _dist(a, b), 0.3 * _dist(a, pa), 0.45 * _dist(a, ai))
        if c >= 1.8 and rng.random() < 0.7:
            u1 = _lerp(a, pa, c / _dist(a, pa))
            u2 = _lerp(a, b, c / _dist(a, b))
            poly += [u1, u2]
            aretes += ["rue", "rue"]
        else:
            poly += [a]
            aretes += ["rue"]
        poly += [b, bi, ai, pai]
        aretes += ["rue", "cote", "cour", "cour", "cote"]
        sortie.append(dict(poly=poly, aretes=aretes, rang=i, angle=True))
    for i in range(n):
        if not pris[i]:
            sortie.append(dict(poly=list(pieces[i]), aretes=["rue", "cote", "cour", "cote"], rang=i, angle=False))
    sortie.sort(key=lambda p: p["rang"])
    return sortie


# ---------------------------------------------------------------- volumes

def _tirer(rng, choix):
    total = sum(p for _, p in choix)
    x = rng.uniform(0, total)
    for v, p in choix:
        x -= p
        if x <= 0:
            return v
    return choix[-1][0]


def volumes(parcelle, rng, avant=None, tour_permise=False):
    """{style, mur, accent, niveaux (étages sur le rdc), etages: [(polygone, arêtes, z0_etage, z1_etage)], tour}.
    avant : le voisin précédent (style et niveaux différents)."""
    poly, aretes = parcelle["poly"], parcelle["aretes"]
    rue = [1.0 if t == "rue" else 0.0 for t in aretes]
    # recul sur rue (casse l'alignement) et cour plus ou moins profonde
    recul = rng.choice((0.0, 0.0, 0.0, 0.6, 1.0, 1.5))
    fond = rng.choice((0.0, 0.0, 1.0, 2.5))
    base = retrait(poly, [recul * r + (fond if t == "cour" else 0.0) for r, t in zip(rue, aretes)]) or list(poly)
    frontage = sum(_dist(poly[i], poly[(i + 1) % len(poly)]) for i in range(len(poly)) if aretes[i] == "rue")
    tour = None
    if tour_permise and frontage >= 14.0:
        tour = retrait(base, [2.5 if t != "cote" else 1.0 for t in aretes])
    styles = [(s, p) for s, p in POIDS.items() if avant is None or s != avant["style"]]
    if tour:
        styles = [(s, p) for s, p in styles if s != "BRIQUE"]
    style = _tirer(rng, styles)
    mur, accent = rng.choice(TEINTES[style])
    if tour:
        niveaux = rng.randint(*TOUR)
        etages = [(base, aretes, 0, 1), (tour, ["rue"] * len(tour), 1, niveaux)]
    else:
        choix = [(v, p) for v, p in NIVEAUX if avant is None or abs(v - avant["niveaux"]) >= 1]
        niveaux = _tirer(rng, choix)
        etages = [(base, aretes, 0, niveaux)]
        if niveaux >= 4 and rng.random() < 0.55:
            k = 1 if niveaux < 6 or rng.random() < 0.5 else 2
            haut = retrait(base, [2.0 * r for r in rue])
            if haut:
                etages = [(base, aretes, 0, niveaux - k), (haut, aretes, niveaux - k, niveaux)]
    return dict(style=style, mur=mur, accent=accent, niveaux=niveaux, etages=etages, tour=tour is not None,
                salissure=round(rng.uniform(0.15, 0.45), 2))


def hauteur(v):
    return RDC + v["niveaux"] * ETAGE


# ---------------------------------------------------------------- pièces

def _face(poly, i):
    """(départ, direction X locale, longueur, lacet en degrés, normale) de l'arête i, pour poser des pièces du kit."""
    a, b = poly[i], poly[(i + 1) % len(poly)]
    nx, ny = normale(poly, i)
    ex = (ny, -nx)
    depart = a if (b[0] - a[0]) * ex[0] + (b[1] - a[1]) * ex[1] > 0 else b
    return depart, ex, _dist(a, b), math.degrees(math.atan2(ex[1], ex[0])), (nx, ny)


def dedans(p, poly):
    x, y, c = p[0], p[1], False
    for a, b in zip(poly, poly[1:] + poly[:1]):
        if (a[1] > y) != (b[1] > y) and x < a[0] + (y - a[1]) * (b[0] - a[0]) / (b[1] - a[1]):
            c = not c
    return c


def expose(poly, i, voisins):
    """Ce côté ne touche aucun autre immeuble : le mur se voit d'en bas, il lui faut des fenêtres."""
    a, b = poly[i], poly[(i + 1) % len(poly)]
    nx, ny = normale(poly, i)
    for t in (0.2, 0.5, 0.8):
        p = (a[0] + (b[0] - a[0]) * t + nx * 1.2, a[1] + (b[1] - a[1]) * t + ny * 1.2)
        if any(dedans(p, list(q)) for q in voisins):
            return False
    return True


def pieces(v, z_sol, rng, voisins=()):
    """(instances, vitres) d'un immeuble. instance : (pièce, (x, y, z) cm, lacet, (ex, ey, ez), mur, accent, salissure) ;
    vitre : (x, y, z, nx, ny, largeur, hauteur) en mètres (vitrines cassables)."""
    sortie, vitres = [], []
    mur, accent, sal, style = v["mur"], v["accent"], v["salissure"], v["style"]
    nom = style.capitalize()
    auvent = rng.choice(AUVENTS)
    pied = rng.choice(RDC_TEINTES)

    def poser(piece, x, y, z, lacet=0.0, ex=1.0, ey=1.0, ez=1.0, acc=None):
        teinte = pied if piece.startswith("M_RDC") else mur
        sortie.append((piece, (round(x * 100, 1), round(y * 100, 1), round(z * 100, 1)), round(lacet, 3),
                       (round(ex, 4), round(ey, 4), round(ez, 4)), teinte, acc or accent, sal))

    for numero, (poly, aretes, e0, e1) in enumerate(v["etages"]):
        z_bas = z_sol + (0.0 if e0 == 0 else RDC + e0 * ETAGE)
        z_haut = z_sol + RDC + e1 * ETAGE
        for i in range(len(poly)):
            (dx, dy), (ux, uy), L, lacet, (nx, ny) = _face(poly, i)
            if L < 0.3:
                continue
            genre = aretes[i]
            if genre == "cote" and voisins and expose(poly, i, voisins):
                genre = "cour"
            n = max(1, int(round(L / TRAVEE)))
            pas = L / n
            ex = pas / TRAVEE
            ouvert = genre != "cote" and L >= 1.6
            porte = rng.randrange(n) if (genre == "rue" and e0 == 0 and n >= 3) else -1
            for k in range(n):
                x, y = dx + ux * k * pas, dy + uy * k * pas
                if e0 == 0:
                    if genre == "rue" and ouvert:
                        if k == porte:
                            poser("M_RDC_Entree", x, y, z_sol, lacet, ex)
                        else:
                            poser("M_RDC_Vitrine", x, y, z_sol, lacet, ex)
                            g0, g1, h0, h1 = 0.14 * ex, pas - 0.14 * ex, 0.3, 3.45
                            poser("Vitre", x + ux * g0 - nx * 0.08, y + uy * g0 - ny * 0.08, z_sol + h0, lacet, g1 - g0, 1.0, h1 - h0)
                            vitres.append((x + ux * pas / 2 + nx * 0.02, y + uy * pas / 2 + ny * 0.02, z_sol + (h0 + h1) / 2,
                                           nx, ny, g1 - g0, h1 - h0))
                            if rng.random() < 0.45:
                                poser("M_Auvent", x, y, z_sol + 3.05, lacet, ex, acc=auvent)      # sous l'enseigne
                    elif genre == "cour" and ouvert and k % 4 != 1:       # une porte toutes les quatre travées, des fenêtres entre
                        poser(f"M_{nom}", x, y, z_sol, lacet, ex, ez=RDC / ETAGE)
                    elif genre == "cote":                                 # mur mitoyen : aveugle
                        poser("M_Mur", x, y, z_sol, lacet, ex, ez=RDC / ETAGE)
                    else:
                        poser("M_RDC_Mur", x, y, z_sol, lacet, ex)
                for e in range(e0, e1):
                    z = z_sol + RDC + e * ETAGE
                    poser(f"M_{nom}" if ouvert else "M_Mur", x, y, z, lacet, ex)
                poser("M_Acrotere", x, y, z_haut, lacet, ex)
                if e0 == 0 and genre == "rue":
                    poser("M_Corniche", x, y, z_sol + RDC, lacet, ex)
        # un poteau d'angle cache le raccord entre deux faces
        for p in poly:
            poser("M_Angle", p[0], p[1], z_bas, 0.0, 1.0, 1.0, z_haut + 0.95 - z_bas)
        if e0 == 0:                                       # la boutique derrière les vitrines (on voit dedans)
            for i in range(len(poly)):
                (dx, dy), (ux, uy), L, lacet, (nx, ny) = _face(poly, i)
                if aretes[i] == "rue" and L >= 4.0:
                    poser("RDC_Coque", dx + ux * 0.5 - nx * 0.45, dy + uy * 0.5 - ny * 0.45, z_sol, lacet, L - 1.0, 2.2, 3.55)
    # toit occupé, sur le dernier volume
    poly, _, _, e1 = v["etages"][-1]
    z = z_sol + RDC + e1 * ETAGE
    cx, cy = sum(p[0] for p in poly) / len(poly), sum(p[1] for p in poly) / len(poly)
    (_, (ux, uy), _, lacet, _) = _face(poly, 0)
    poser("M_Edicule", cx + rng.uniform(-1.0, 1.0), cy + rng.uniform(-1.0, 1.0), z, lacet)
    if abs(aire_signee(list(poly))) > 130.0:
        poser("M_Reservoir" if rng.random() < 0.55 else "M_Antenne", cx + ux * 3.6, cy + uy * 3.6, z, lacet)
        poser("Toit_Clim", cx - ux * 3.4, cy - uy * 3.4, z, lacet)
        poser("Toit_Clim", cx - ux * 4.8, cy - uy * 4.8, z, lacet)
    return sortie, vitres


def ilot(pieces_ilot, rng):
    """Les immeubles d'un îlot fermé : [(parcelle, volumes)] ; au plus une tour par îlot."""
    liste = parcelles(pieces_ilot, rng)
    larges = [k for k, p in enumerate(liste)
              if sum(_dist(p["poly"][i], p["poly"][(i + 1) % len(p["poly"])])
                     for i, t in enumerate(p["aretes"]) if t == "rue") >= 14.0]
    tour_a = rng.choice(larges) if larges and rng.random() < 0.55 else -1
    sortie, avant = [], None
    for k, p in enumerate(liste):
        v = volumes(p, rng, avant, tour_permise=(k == tour_a))
        sortie.append((p, v))
        avant = v
    return sortie
