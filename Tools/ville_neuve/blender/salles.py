"""DA2 (28/12, demande du créateur) : la vraie pièce derrière chaque vitrine (boutiques_plan.py) : sol en bandes, plafond à
rampes lumineuses, murs, rayonnages du métier et lampes suspendues. Les boutiques ouvertes gardent le milieu libre (le comptoir,
la caisse et le vendeur sont posés par le jeu) ; les fermées ont un présentoir au milieu. Appelé par marche.py."""
import math

from boutiques import BAR, BOUCHE, FLEURS, FRUITS, LIVRES, SOINS, TEINTES

H = 3.45                                                               # sous l'enseigne, comme la devanture
MURS = {"soins": "VN_Int_Clair", "bar": "VN_Int_Mur_Bis", "livres": "VN_Int_Mur", "autre": "VN_Int_Mur"}


def _mur(metier):
    return MURS["soins" if metier in SOINS or metier == "COIFFEUR" else "bar" if metier in BAR
                else "livres" if metier in LIVRES else "autre"]


def _file(piece, rep, rng, z, L, largeurs, hauteurs, teintes, v, prof, vide=0.12):
    u = -L / 2
    while True:
        lu = rng.uniform(*largeurs)
        if u + lu > L / 2:
            return
        if rng.random() > vide:
            rep.boite(piece, u + lu / 2, v, z, z + rng.uniform(*hauteurs), lu * 0.88, prof, rng.choice(teintes))
        u += lu


def fruit(piece, x, y, z, r, mat):
    """Une petite boule à huit triangles."""
    autour = [(x + r, y, z), (x, y + r, z), (x - r, y, z), (x, y - r, z)]
    for a, b in zip(autour, autour[1:] + autour[:1]):
        m = ((a[0] + b[0]) / 2 - x, (a[1] + b[1]) / 2 - y)
        piece.face([a, b, (x, y, z + r)], mat, (m[0], m[1], r))
        piece.face([a, b, (x, y, z - r)], mat, (m[0], m[1], -r))


def _etageres(piece, rep, z0, L, hauteurs, prof=0.34):
    """piece : le maillage solide (les planches arrêtent le joueur)."""
    for z in hauteurs:
        rep.boite(piece, 0, prof / 2 + 0.04, z0 + z, z0 + z + 0.04, L, prof, "VN_Int_Bois", dessous=True)
    n = max(2, int(L / 1.6) + 1)
    for k in range(n):                                                  # les montants
        u = -L / 2 + L * k / (n - 1)
        rep.boite(piece, u, prof + 0.02, z0, z0 + max(hauteurs) + 0.30, 0.04, 0.04, "VN_Metal_Fonce")


def rayonnage(piece, dur, rep, z0, L, metier, rng, boule):
    """Le mobilier mural d'un métier, contre un mur : u le long, v vers le milieu de la pièce (0,45 m au plus)."""
    if L < 0.8:
        return
    if metier in LIVRES:
        _etageres(dur, rep, z0, L, (0.10, 0.55, 1.00, 1.45, 1.90))
        for z in (0.14, 0.59, 1.04, 1.49, 1.94):
            _file(piece, rep, rng, z0 + z, L - 0.1, (0.11, 0.24), (0.22, 0.34), TEINTES, 0.22, 0.24)
    elif metier in SOINS:
        if metier == "LAVERIE":                                        # les machines à hublot
            u = -L / 2 + 0.36
            while u <= L / 2 - 0.34:
                rep.boite(dur, u, 0.34, z0, z0 + 0.90, 0.64, 0.56, "VN_Int_Clair")
                x, y = rep.xy(u, 0.63)
                boule(piece, x, y, z0 + 0.45, 0.20, "VN_Int_Sombre", 0.20)
                u += 0.70
            _etageres(dur, rep, z0, L, (1.45, 1.90), 0.30)
            _file(piece, rep, rng, z0 + 1.49, L - 0.1, (0.12, 0.2), (0.16, 0.3), ("VN_Int_Bleu", "VN_Int_Vert", "VN_Int_Ocre"), 0.20, 0.18, 0.3)
        else:
            _etageres(dur, rep, z0, L, (0.55, 0.95, 1.35, 1.75, 2.15))
            for z in (0.59, 0.99, 1.39, 1.79, 2.19):
                _file(piece, rep, rng, z0 + z, L - 0.1, (0.16, 0.30), (0.12, 0.26),
                      ("VN_Int_Clair", "VN_Int_Clair", "VN_Int_Vert", "VN_Int_Bleu"), 0.22, 0.20, 0.18)
            rep.boite(dur, 0, 0.22, z0, z0 + 0.52, L, 0.36, "VN_Int_Clair")
    elif metier in BOUCHE:
        rep.boite(dur, 0, 0.24, z0, z0 + 0.84, L, 0.44, "VN_Int_Bois")
        rep.boite(piece, 0, 0.25, z0 + 0.84, z0 + 0.88, L, 0.48, "VN_Int_Clair", dessous=True)
        _etageres(dur, rep, z0, L, (1.25, 1.65, 2.05), 0.30)
        for z in (0.88, 1.29, 1.69, 2.09):
            u = -L / 2 + 0.16
            while u < L / 2 - 0.14:
                x, y = rep.xy(u, 0.20 + rng.uniform(-0.04, 0.10))
                boule(piece, x, y, z0 + z + 0.07, rng.uniform(0.08, 0.12),
                      rng.choice(("VN_Int_Pain", "VN_Int_Pain", "VN_Int_Ocre", "VN_Int_Clair")), rng.uniform(0.06, 0.085))
                u += rng.uniform(0.21, 0.30)
    elif metier in FLEURS:
        for marche, (v, z) in enumerate(((0.52, 0.0), (0.32, 0.45), (0.14, 0.95))):
            if marche:
                rep.boite(dur, 0, v / 2 + 0.09, z0, z0 + z, L, v - 0.02, "VN_Int_Bois")
            u = -L / 2 + 0.2
            while u < L / 2 - 0.15:
                rep.boite(piece, u, v, z0 + z, z0 + z + 0.18, 0.17, 0.16, "VN_Int_Ocre")
                x, y = rep.xy(u, v)
                boule(piece, x, y, z0 + z + 0.30, rng.uniform(0.12, 0.15), "VN_Int_Feuillage", 0.13)
                for _ in range(3):
                    x, y = rep.xy(u + rng.uniform(-0.09, 0.09), v + rng.uniform(-0.05, 0.05))
                    fruit(piece, x, y, z0 + z + rng.uniform(0.32, 0.46), 0.05, rng.choice(("VN_Int_Rouge", "VN_Int_Ocre", "VN_Int_Clair")))
                u += 0.36
    elif metier in FRUITS:
        for v, z in ((0.50, 0.30), (0.26, 0.68)):
            u = -L / 2 + 0.3
            while u < L / 2 - 0.26:
                teinte = rng.choice(("VN_Int_Rouge", "VN_Int_Ocre", "VN_Int_Vert", "VN_Int_Pain"))
                rep.boite(dur, u, v, z0, z0 + z + 0.14, 0.52, 0.28, "VN_Int_Bois")
                rep.boite(piece, u, v, z0 + z + 0.14, z0 + z + 0.17, 0.46, 0.22, teinte)       # le tas
                for i in range(6):
                    x, y = rep.xy(u - 0.16 + (i % 3) * 0.16, v - 0.06 + (i // 3) * 0.11)
                    fruit(piece, x, y, z0 + z + 0.20 + rng.uniform(-0.01, 0.015), 0.062, teinte)
                u += 0.58
        _etageres(dur, rep, z0, L, (1.45, 1.90), 0.28)
        for z in (1.49, 1.94):
            _file(piece, rep, rng, z0 + z, L - 0.1, (0.09, 0.15), (0.14, 0.24),
                  ("VN_Int_Ocre", "VN_Int_Clair", "VN_Int_Rouge", "VN_Int_Sombre"), 0.18, 0.16, 0.15)
    elif metier == "COIFFEUR":
        n = max(1, int(L / 1.4))
        for k in range(n):
            u = -L / 2 + L * (k + 0.5) / n
            rep.boite(piece, u, 0.05, z0 + 0.95, z0 + 2.05, 0.78, 0.04, "VN_Int_Bois", dessous=True)
            rep.boite(piece, u, 0.075, z0 + 1.01, z0 + 1.99, 0.66, 0.012, "VN_Int_Miroir", dessous=True)
            rep.boite(piece, u, 0.20, z0 + 0.82, z0 + 0.87, 0.80, 0.30, "VN_Int_Clair", dessous=True)
            rep.boite(piece, u, 0.62, z0, z0 + 0.36, 0.12, 0.12, "VN_Metal_Fonce")
            rep.boite(dur, u, 0.62, z0 + 0.36, z0 + 0.52, 0.52, 0.44, "VN_Int_Sombre", dessous=True)
            rep.boite(piece, u, 0.82, z0 + 0.52, z0 + 1.10, 0.48, 0.08, "VN_Int_Sombre", dessous=True)
    elif metier in BAR:
        rep.boite(dur, 0, 0.22, z0, z0 + 0.95, L, 0.40, "VN_Int_Bois")
        rep.boite(piece, 0, 0.23, z0 + 0.95, z0 + 1.0, L, 0.44, "VN_Int_Clair", dessous=True)
        _etageres(dur, rep, z0, L, (1.40, 1.85, 2.30), 0.24)
        for z in (1.44, 1.89, 2.34):                                   # des bouteilles : un corps et un goulot
            u = -L / 2 + 0.12
            while u < L / 2 - 0.1:
                if rng.random() > 0.08:
                    mat = rng.choice(("VN_Int_Vert", "VN_Int_Ocre", "VN_Int_Rouge", "VN_Int_Sombre"))
                    h = rng.uniform(0.17, 0.23)
                    rep.boite(piece, u, 0.14, z0 + z, z0 + z + h, 0.075, 0.075, mat)
                    rep.boite(piece, u, 0.14, z0 + z + h, z0 + z + h + 0.09, 0.028, 0.028, mat)
                u += rng.uniform(0.11, 0.15)
    elif metier == "CORDONNERIE":
        _etageres(dur, rep, z0, L, (0.30, 0.75, 1.20, 1.65, 2.10))
        for z in (0.34, 0.79, 1.24, 1.69, 2.14):
            u = -L / 2 + 0.16
            while u < L / 2 - 0.2:
                t = rng.choice(("VN_Int_Sombre", "VN_Int_Bois", "VN_Int_Rouge", "VN_Int_Ocre"))
                for du in (0.0, 0.10):
                    rep.boite(piece, u + du, 0.24, z0 + z, z0 + z + 0.06, 0.08, 0.24, t)
                    rep.boite(piece, u + du, 0.16, z0 + z + 0.06, z0 + z + 0.12, 0.075, 0.08, t)
                u += 0.34
    elif metier == "QUINCAILLERIE":
        _etageres(dur, rep, z0, L, (0.10, 0.50, 0.90, 1.30, 1.70, 2.10))
        for z in (0.14, 0.54, 0.94, 1.34, 1.74, 2.14):
            _file(piece, rep, rng, z0 + z, L - 0.1, (0.16, 0.34), (0.09, 0.28),
                  ("VN_Int_Sombre", "VN_Int_Clair", "VN_Int_Ocre", "VN_Int_Bleu", "VN_Metal_Fonce"), 0.22, 0.24, 0.1)
    else:                                                              # mode, bazar : penderie et boîtes
        rep.boite(piece, 0, 0.26, z0 + 1.72, z0 + 1.75, L, 0.03, "VN_Metal_Fonce", dessous=True)
        u = -L / 2 + 0.1
        while u < L / 2 - 0.08:
            rep.boite(piece, u, 0.26, z0 + rng.uniform(0.70, 1.0), z0 + 1.62, rng.uniform(0.06, 0.11), 0.38, rng.choice(TEINTES), dessous=True)
            rep.boite(piece, u, 0.26, z0 + 1.62, z0 + 1.72, 0.012, 0.012, "VN_Metal_Fonce")
            u += rng.uniform(0.11, 0.17)
        _etageres(dur, rep, z0, L, (0.25, 2.10))
        _file(piece, rep, rng, z0 + 0.29, L - 0.1, (0.20, 0.32), (0.12, 0.24), TEINTES, 0.22, 0.26, 0.3)
        _file(piece, rep, rng, z0 + 2.14, L - 0.1, (0.16, 0.30), (0.14, 0.26), TEINTES, 0.22, 0.26, 0.35)


def salle(piece, dur, b, rng, boule, Repere):
    """La pièce d'une boutique (ou d'un hall d'immeuble : metier absent). dur : ce qui arrête le joueur et les balles."""
    p0, p1, q0, q1 = b["p0"], b["p1"], b["q0"], b["q1"]
    z0, n, metier, prof = b["z"], b["n"], b.get("metier"), b["prof"]
    ouverte = bool(b.get("ouverte"))
    mur = _mur(metier) if metier else "VN_Int_Mur_Bis"

    def mel(a, c, t):
        return (a[0] + (c[0] - a[0]) * t, a[1] + (c[1] - a[1]) * t)

    # le sol en bandes et le plafond : les lignes qui fuient donnent la profondeur
    bandes = max(1, int(round(prof / 0.6)))
    for k in range(bandes):
        t0, t1 = k / bandes, (k + 1) / bandes
        coins = [mel(p0, q0, t0), mel(p1, q1, t0), mel(p1, q1, t1), mel(p0, q0, t1)]
        dur.face([(x, y, z0 + 0.02) for x, y in coins], "VN_Int_Sol" if k % 2 else "VN_Int_Sol_Bis", (0, 0, 1))
    piece.face([(x, y, z0 + H) for x, y in (p0, p1, q1, q0)], "VN_Int_Clair", (0, 0, -1))

    def mur_de(a, c, epais=0.06):
        """Le mur de a à c ; rend (repère tourné vers l'intérieur, longueur)."""
        L = math.dist(a, c)
        if L < 0.05:
            return None, 0.0
        d = ((c[0] - a[0]) / L, (c[1] - a[1]) / L)
        m = (-d[1], d[0])
        centre = ((p0[0] + p1[0] + q0[0] + q1[0]) / 4, (p0[1] + p1[1] + q0[1] + q1[1]) / 4)
        milieu = mel(a, c, 0.5)
        if (centre[0] - milieu[0]) * m[0] + (centre[1] - milieu[1]) * m[1] < 0:
            m = (-m[0], -m[1])
        rep = Repere(milieu[0], milieu[1], math.degrees(math.atan2(m[1], m[0])))
        rep.boite(dur, 0, epais / 2 - 0.02, z0, z0 + H, L, epais, mur)
        return rep, L

    fond, lf = mur_de(q0, q1)
    cotes = [mur_de(p0, q0), mur_de(p1, q1)]

    # les rampes lumineuses, du devant vers le fond, et une corniche sur le mur du fond
    for t in (0.28, 0.72):
        a, c = mel(mel(p0, p1, t), mel(q0, q1, t), 0.10), mel(mel(p0, p1, t), mel(q0, q1, t), 0.90)
        L = math.dist(a, c)
        if L > 0.3:
            m = mel(a, c, 0.5)
            r = Repere(m[0], m[1], math.degrees(math.atan2(n[1], n[0])))
            r.boite(piece, 0, 0, z0 + H - 0.05, z0 + H - 0.002, 0.16, L, "VN_Int_Lumiere", dessous=True)
    if fond:
        fond.boite(piece, 0, 0.14, z0 + H - 0.22, z0 + H - 0.08, lf - 0.1, 0.10, "VN_Int_Lumiere", dessous=True)
    for t in (0.35, 0.70):                                             # les suspensions
        m = mel(mel(p0, p1, 0.5), mel(q0, q1, 0.5), t)
        if prof > 2.0:
            r = Repere(m[0], m[1], 0.0)
            r.boite(piece, 0, 0, z0 + 2.55, z0 + H, 0.014, 0.014, "VN_Metal_Fonce")
            boule(piece, m[0], m[1], z0 + 2.48, 0.11, "VN_Lampe", 0.09)

    if metier is None:                                                 # un hall : boîtes aux lettres et une porte au fond
        if fond and lf > 1.6:
            for i in range(min(8, int((lf - 1.4) / 0.32))):
                for j in range(3):
                    fond.boite(piece, -lf / 2 + 0.3 + i * 0.32, 0.09, z0 + 1.0 + j * 0.24, z0 + 1.21 + j * 0.24, 0.29, 0.14, "VN_Metal_Fonce", dessous=True)
            fond.boite(piece, lf / 2 - 0.6, 0.06, z0, z0 + 2.2, 0.90, 0.06, "VN_Int_Bois")
        return

    # les rayonnages : le fond, puis les côtés quand la pièce est assez profonde
    if fond:
        rayonnage(piece, dur, fond, z0, lf - 0.35, metier, rng, boule)
    if prof >= 2.2:
        for rep, L in cotes:
            if rep and L > 1.6:
                rayonnage(piece, dur, rep, z0, L - 1.1, metier, rng, boule)   # on laisse l'entrée et le coin du fond

    if ouverte:
        # le comptoir de la boutique, à 1,65 m du mur du fond, à la place de l'objectif CAISSE (boutiques_donnees.py) ; la caisse et
        # le vendeur sont posés par le jeu, l'objectif arrête déjà le joueur : décor seulement
        m = mel(q0, q1, 0.5)
        r = Repere(m[0] + n[0] * 1.65, m[1] + n[1] * 1.65, math.degrees(math.atan2(n[1], n[0])))
        r.boite(piece, 0, -0.03, z0, z0 + 0.10, 1.44, 0.50, "VN_Int_Sombre")                     # la plinthe en retrait
        r.boite(piece, 0, 0, z0 + 0.10, z0 + 0.94, 1.50, 0.58, "VN_Int_Bois")
        for k in range(9):                                                                         # les tasseaux de la face
            r.boite(piece, -0.66 + k * 0.165, 0.30, z0 + 0.16, z0 + 0.88, 0.055, 0.025, "VN_Int_Bois")
        r.boite(piece, 0, 0, z0 + 0.94, z0 + 0.98, 1.58, 0.66, "VN_Int_Clair", dessous=True)      # le plateau
    elif prof >= 3.0:                                                  # fermée : un présentoir au milieu
        m = mel(mel(p0, p1, 0.5), mel(q0, q1, 0.5), 0.45)
        r = Repere(m[0], m[1], math.degrees(math.atan2(n[1], n[0])))
        large = max(0.8, min(2.2, math.dist(p0, p1) * 0.4))
        r.boite(dur, 0, 0, z0, z0 + 0.80, large, 0.60, "VN_Int_Bois")
        r.boite(piece, 0, 0, z0 + 0.80, z0 + 0.85, large + 0.08, 0.68, "VN_Int_Clair", dessous=True)
        u = -large / 2 + 0.14
        while u < large / 2 - 0.1:
            x, y = r.xy(u, rng.uniform(-0.15, 0.15))
            if metier in BOUCHE or metier in FRUITS or metier in FLEURS:
                boule(piece, x, y, z0 + 0.93, rng.uniform(0.07, 0.10), rng.choice(("VN_Int_Pain", "VN_Int_Rouge", "VN_Int_Ocre")), 0.07)
            else:
                r.boite(piece, u, rng.uniform(-0.15, 0.15), z0 + 0.85, z0 + 0.85 + rng.uniform(0.08, 0.28), 0.14, 0.18, rng.choice(TEINTES))
            u += rng.uniform(0.22, 0.32)
    if metier == "PHARMACIE" and fond:
        fond.boite(piece, 0, 0.40, z0 + 2.45, z0 + 2.63, 0.56, 0.05, "VN_Int_Croix", dessous=True)
        fond.boite(piece, 0, 0.40, z0 + 2.26, z0 + 2.82, 0.18, 0.052, "VN_Int_Croix", dessous=True)
