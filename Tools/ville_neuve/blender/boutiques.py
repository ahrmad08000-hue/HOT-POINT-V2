"""DA2 (28/12, images du créateur) : derrière chaque vitrine du secteur, un intérieur chaud et éclairé qui correspond à
l'enseigne (étagères, comptoir, lampes suspendues), et des terrasses devant les cafés. Appelé par marche.py.

Entre le verre et le mur de l'immeuble il n'y a que 30 cm : tout l'intérieur tient entre v = -0,10 et v = -0,38 (v vers la
rue, compté depuis la façade)."""
import math

FOND_V, H = -0.375, 3.15
LIVRES = ("LIBRAIRIE", "PAPETERIE")
SOINS = ("PHARMACIE", "OPTIQUE", "LAVERIE")
BOUCHE = ("BOULANGERIE", "PÂTISSERIE", "TRAITEUR", "FROMAGERIE", "BOUCHERIE", "POISSONNERIE")
FLEURS = ("FLEURISTE",)
FRUITS = ("PRIMEURS", "ÉPICERIE")
BAR = ("CAFÉ", "BISTROT", "TABAC PRESSE")
TERRASSES = ("CAFÉ", "BISTROT", "PÂTISSERIE", "TRAITEUR")
TEINTES = ("VN_Int_Rouge", "VN_Int_Vert", "VN_Int_Bleu", "VN_Int_Ocre", "VN_Int_Clair", "VN_Int_Sombre")


def _rangee(piece, rep, rng, z, w, largeurs, hauteurs, teintes, v=-0.30, prof=0.10, vide=0.12):
    """Des boîtes (livres, flacons, paquets) posées en file sur une étagère."""
    u = -w / 2 + 0.05
    while True:
        lu = rng.uniform(*largeurs)
        if u + lu > w / 2 - 0.05:
            return
        if rng.random() > vide:
            rep.boite(piece, u + lu / 2, v, z, z + rng.uniform(*hauteurs), lu * 0.86, prof, rng.choice(teintes))
        u += lu


def _planches(piece, rep, z0, w, hauteurs):
    for z in hauteurs:
        rep.boite(piece, 0, -0.30, z0 + z, z0 + z + 0.035, w - 0.06, 0.13, "VN_Int_Bois", dessous=True)


def _comptoir(piece, rep, z0, u, lu):
    rep.boite(piece, u, -0.20, z0, z0 + 0.82, lu, 0.15, "VN_Int_Bois")
    rep.boite(piece, u, -0.19, z0 + 0.82, z0 + 0.87, lu + 0.05, 0.18, "VN_Int_Clair", dessous=True)


def interieur(piece, rep, z0, la, metier, rng, boule):
    w = la - 0.04
    fond = rng.choice(("VN_Int_Mur", "VN_Int_Mur", "VN_Int_Mur_Bis"))
    rep.boite(piece, 0, FOND_V, z0, z0 + H, w, 0.02, fond, dessous=True)
    rep.boite(piece, 0, -0.27, z0 + H - 0.14, z0 + H - 0.02, w, 0.18, "VN_Int_Lumiere", dessous=True)   # la corniche allumée
    for u in (-w / 4, w / 4):                                                                              # deux suspensions
        u += rng.uniform(-0.12, 0.12)
        z = z0 + rng.uniform(2.20, 2.45)
        rep.boite(piece, u, -0.21, z, z0 + H - 0.14, 0.012, 0.012, "VN_Metal_Fonce")
        x, y = rep.xy(u, -0.21)
        boule(piece, x, y, z, 0.07, "VN_Lampe", 0.06)
    if metier in LIVRES:
        _planches(piece, rep, z0, w, (0.25, 0.70, 1.15, 1.60))
        for z in (0.285, 0.735, 1.185, 1.635):
            _rangee(piece, rep, rng, z0 + z, w, (0.05, 0.11), (0.20, 0.34), TEINTES)
    elif metier in SOINS:
        _planches(piece, rep, z0, w, (0.95, 1.35, 1.75))
        for z in (0.985, 1.385, 1.785):
            _rangee(piece, rep, rng, z0 + z, w, (0.09, 0.17), (0.12, 0.27),
                    ("VN_Int_Clair", "VN_Int_Clair", "VN_Int_Vert", "VN_Int_Bleu"), vide=0.2)
        _comptoir(piece, rep, z0, rng.choice((-1, 1)) * w * 0.18, w * 0.45)
        if metier == "PHARMACIE":
            rep.boite(piece, 0, -0.34, z0 + 2.28, z0 + 2.46, 0.56, 0.04, "VN_Int_Croix", dessous=True)
            rep.boite(piece, 0, -0.34, z0 + 2.09, z0 + 2.65, 0.18, 0.042, "VN_Int_Croix", dessous=True)
    elif metier in BOUCHE:
        _planches(piece, rep, z0, w, (1.15, 1.55, 1.95))
        for z in (1.185, 1.585, 1.985):
            u = -w / 2 + 0.18
            while u < w / 2 - 0.15:
                x, y = rep.xy(u, -0.29)
                boule(piece, x, y, z0 + z + 0.065, rng.uniform(0.075, 0.11),
                      rng.choice(("VN_Int_Pain", "VN_Int_Pain", "VN_Int_Ocre", "VN_Int_Clair")), rng.uniform(0.055, 0.08))
                u += rng.uniform(0.22, 0.30)
        _comptoir(piece, rep, z0, 0.0, w * 0.82)
        u = -w * 0.34
        while u < w * 0.36:                                                                                # la devanture du comptoir
            x, y = rep.xy(u, -0.17)
            boule(piece, x, y, z0 + 0.93, 0.07, rng.choice(("VN_Int_Pain", "VN_Int_Ocre", "VN_Int_Rouge")), 0.05)
            u += rng.uniform(0.17, 0.24)
    elif metier in FLEURS:
        for z, pas in ((0.0, 0.36), (0.85, 0.34), (1.55, 0.40)):
            if z:
                _planches(piece, rep, z0, w, (z,))
            u = -w / 2 + 0.2
            while u < w / 2 - 0.15:
                base = z0 + z + (0.035 if z else 0.0)
                rep.boite(piece, u, -0.25, base, base + 0.17, 0.17, 0.14, "VN_Int_Ocre")
                x, y = rep.xy(u, -0.24)
                boule(piece, x, y, base + 0.29, rng.uniform(0.12, 0.15), "VN_Int_Feuillage", 0.13)
                for _ in range(3):
                    x, y = rep.xy(u + rng.uniform(-0.09, 0.09), rng.uniform(-0.20, -0.14))
                    boule(piece, x, y, base + rng.uniform(0.30, 0.44), 0.038, rng.choice(("VN_Int_Rouge", "VN_Int_Ocre", "VN_Int_Clair")))
                u += pas
    elif metier in FRUITS:                                             # des cagettes de fruits, puis des bocaux
        for k in range(3):
            z = z0 + 0.12 + k * 0.45
            u = -w / 2 + 0.33
            while u < w / 2 - 0.3:
                teinte = rng.choice(("VN_Int_Rouge", "VN_Int_Ocre", "VN_Int_Vert", "VN_Int_Pain"))
                rep.boite(piece, u, -0.24, z, z + 0.16, 0.50, 0.16, "VN_Int_Bois")
                for i in range(5):
                    x, y = rep.xy(u - 0.19 + i * 0.095, -0.20)
                    boule(piece, x, y, z + 0.19 + rng.uniform(-0.01, 0.015), 0.05, teinte, 0.045)
                u += 0.56
        _planches(piece, rep, z0, w, (1.65,))
        _rangee(piece, rep, rng, z0 + 1.685, w, (0.09, 0.15), (0.14, 0.24),
                ("VN_Int_Ocre", "VN_Int_Clair", "VN_Int_Rouge", "VN_Int_Sombre"), vide=0.15)
    elif metier == "COIFFEUR":                                         # les miroirs et les fauteuils
        for u in (-w / 4, w / 4):
            rep.boite(piece, u, -0.355, z0 + 0.95, z0 + 1.95, 0.72, 0.02, "VN_Int_Bois", dessous=True)
            rep.boite(piece, u, -0.34, z0 + 1.01, z0 + 1.89, 0.60, 0.012, "VN_Int_Miroir", dessous=True)
            rep.boite(piece, u, -0.24, z0, z0 + 0.34, 0.10, 0.08, "VN_Metal_Fonce")
            rep.boite(piece, u, -0.20, z0 + 0.34, z0 + 0.50, 0.46, 0.16, "VN_Int_Sombre", dessous=True)
            rep.boite(piece, u, -0.28, z0 + 0.50, z0 + 1.02, 0.42, 0.06, "VN_Int_Sombre")
        _planches(piece, rep, z0, w, (2.05,))
        _rangee(piece, rep, rng, z0 + 2.085, w, (0.07, 0.11), (0.10, 0.22),
                ("VN_Int_Clair", "VN_Int_Ocre", "VN_Int_Sombre"), vide=0.3)
    elif metier in BAR:
        _comptoir(piece, rep, z0, 0.0, w * 0.86)
        _planches(piece, rep, z0, w, (1.35, 1.80))
        for z in (1.385, 1.835):
            _rangee(piece, rep, rng, z0 + z, w, (0.08, 0.13), (0.22, 0.34),
                    ("VN_Int_Vert", "VN_Int_Ocre", "VN_Int_Rouge", "VN_Int_Sombre"), v=-0.31, prof=0.07, vide=0.08)
        rep.boite(piece, -w * 0.25, -0.20, z0 + 0.87, z0 + 1.20, 0.34, 0.12, "VN_Metal_Fonce")              # la machine à café
    elif metier == "CORDONNERIE":                                      # des paires de souliers
        _planches(piece, rep, z0, w, (0.35, 0.80, 1.25, 1.70))
        for z in (0.385, 0.835, 1.285, 1.735):
            u = -w / 2 + 0.18
            while u < w / 2 - 0.22:
                t = rng.choice(("VN_Int_Sombre", "VN_Int_Bois", "VN_Int_Rouge", "VN_Int_Ocre"))
                for du in (0.0, 0.10):
                    rep.boite(piece, u + du, -0.25, z0 + z, z0 + z + 0.055, 0.075, 0.13, t)
                    rep.boite(piece, u + du, -0.29, z0 + z + 0.055, z0 + z + 0.11, 0.07, 0.05, t)
                u += 0.34
        _comptoir(piece, rep, z0, rng.choice((-1, 1)) * w * 0.2, w * 0.4)
    elif metier == "QUINCAILLERIE":                                    # des rayons de boîtes et de pots
        _planches(piece, rep, z0, w, (0.25, 0.65, 1.05, 1.45, 1.85))
        for z in (0.285, 0.685, 1.085, 1.485, 1.885):
            _rangee(piece, rep, rng, z0 + z, w, (0.08, 0.20), (0.09, 0.22),
                    ("VN_Int_Sombre", "VN_Int_Clair", "VN_Int_Ocre", "VN_Int_Bleu", "VN_Metal_Fonce"), vide=0.1)
    else:                                                                                                  # mode, bazar, etc.
        rep.boite(piece, 0, -0.25, z0 + 1.72, z0 + 1.745, w - 0.2, 0.02, "VN_Metal_Fonce", dessous=True)   # la penderie
        u = -w / 2 + 0.2
        while u < w / 2 - 0.18:
            bas = rng.uniform(0.75, 1.05)
            rep.boite(piece, u, -0.25, z0 + bas, z0 + 1.62, rng.uniform(0.07, 0.11), 0.17, rng.choice(TEINTES), dessous=True)
            rep.boite(piece, u, -0.25, z0 + 1.62, z0 + 1.72, 0.012, 0.012, "VN_Metal_Fonce")
            u += rng.uniform(0.13, 0.19)
        _planches(piece, rep, z0, w, (0.30, 2.05))
        _rangee(piece, rep, rng, z0 + 0.335, w, (0.20, 0.32), (0.12, 0.24), TEINTES, vide=0.3)
        _rangee(piece, rep, rng, z0 + 2.085, w, (0.16, 0.30), (0.14, 0.26), TEINTES, vide=0.35)


# ---------------------------------------------------------------- les terrasses devant les cafés

def _disque(piece, x, y, z0, z1, r, mat, n=10):
    piece.prisme([(x + r * math.cos(2 * math.pi * k / n), y + r * math.sin(2 * math.pi * k / n)) for k in range(n)],
                 z0, z1, mat, dessous=True)


def table(piece, rep, u, v, z):
    x, y = rep.xy(u, v)
    _disque(piece, x, y, z, z + 0.03, 0.22, "VN_Metal_Fonce")
    rep.boite(piece, u, v, z + 0.03, z + 0.72, 0.06, 0.06, "VN_Metal_Fonce")
    _disque(piece, x, y, z + 0.72, z + 0.755, 0.33, "VN_Bois_Pont")


def chaise(piece, rep, u, v, z, sens):
    """sens : +1 le dossier vers les u croissants."""
    for du in (-0.17, 0.17):
        for dv in (-0.17, 0.17):
            rep.boite(piece, u + du, v + dv, z, z + 0.45, 0.035, 0.035, "VN_Metal_Fonce")
    rep.boite(piece, u, v, z + 0.45, z + 0.49, 0.42, 0.42, "VN_Bois_Pont", dessous=True)
    for dv in (-0.17, 0.17):
        rep.boite(piece, u + sens * 0.19, v + dv, z + 0.49, z + 0.90, 0.035, 0.035, "VN_Metal_Fonce")
    for h in (0.66, 0.80):
        rep.boite(piece, u + sens * 0.19, v, z + h, z + h + 0.08, 0.03, 0.40, "VN_Bois_Pont", dessous=True)


def parasol(piece, rep, u, v, z):
    x, y = rep.xy(u, v)
    _disque(piece, x, y, z, z + 0.08, 0.24, "VN_Metal_Fonce")
    rep.boite(piece, u, v, z + 0.08, z + 2.55, 0.05, 0.05, "VN_Metal_Fonce")
    n, r = 8, 1.15
    bord = [(x + r * math.cos(2 * math.pi * k / n), y + r * math.sin(2 * math.pi * k / n)) for k in range(n)]
    for a, b in zip(bord, bord[1:] + bord[:1]):
        dehors = ((a[0] + b[0]) / 2 - x, (a[1] + b[1]) / 2 - y, 1.0)
        piece.face([(a[0], a[1], z + 2.20), (b[0], b[1], z + 2.20), (x, y, z + 2.60)], "VN_Toile_Parasol", dehors)
        piece.face([(a[0], a[1], z + 2.199), (b[0], b[1], z + 2.199), (x, y, z + 2.58)], "VN_Toile_Parasol",
                   (-dehors[0], -dehors[1], -1.0))
        piece.face([(a[0], a[1], z + 2.08), (b[0], b[1], z + 2.08), (b[0], b[1], z + 2.20), (a[0], a[1], z + 2.20)],
                   "VN_Toile_Parasol", dehors)
