"""Le faubourg du port habillé (TG1, 26/12) : les 89 barres grises du style RESIDENTIEL deviennent des maisons accolées à volets et
quelques immeubles à grandes baies, avec les pièces du kit de façades (Tools/facades), telles quelles. Python pur : lu par
poser_faubourg.py et par « python -B Tools/ville_neuve/faubourg.py » (contrôle).

  - rien du centre n'est touché : ni VN_Fac_Kit ni les frontons et couleurs de Codex (TJ8) ; son nuancier est seulement lu, pour que
    la ville garde les mêmes teintes ;
  - nos murs restent derrière : le kit est posé AVANT_M devant (nos balcons sortent de 1 m) et COTE_M sur les côtés ;
  - les immeubles sont isolés sur un terrain plat (relevé : 14 cm partout) : quatre façades, aucune marche à rattraper ;
  - aucune porte ne s'ouvre (règle des entrées : une porte de logement fermée, jamais une vitrine) ;
  - une allée de dalles va de chaque porte au trottoir, des hortensias au pied des fenêtres.
"""
import math
import random

import facades_kit as FK
from plan_frontons import NUANCIER, lineaire

AVANT_M, COTE_M = 1.4, 0.35
W, HE = 3.0, 3.1                    # travée et étage du kit (immeuble.TRAVEE, ETAGE)
H_TOIT = FK.IM.H_TOIT
PART_MODERNE = 0.10
PIERRE, CALME = lineaire("cdbfa6"), 0.28      # « moins coloré, plus naturel » (créateur, 26/12) : chaque enduit tire vers la pierre claire
ALLEE_MAX_M = 12.0
SOLIDES_NON = tuple(FK.SANS_COLLISION) + ("Lanterne_Mur", "Massif_Hortensias", "Bac_Fenetre", "Lierre", "Sol_Dalles")


def lots(table=None):
    return [r for r in (table or FK.lire()) if r["style"] == "RESIDENTIEL" and not r.get("lieu")]


def segments(longueur, rng, moderne):
    """Largeurs des maisons d'une barre : 9 à 16 m, jamais deux fois la même coupe."""
    if moderne or longueur < 18.0:
        return [longueur]
    n = max(2, int(round(longueur / 12.0)))
    parts = [1.0 + rng.uniform(-0.16, 0.16) for _ in range(n)]
    return [longueur * p / sum(parts) for p in parts]


def teintes(centre, deja, rng):
    """Une paire (enduit, boiserie) différente de celles des 6 maisons les plus proches."""
    proches = {k for _, k in sorted((math.dist(centre, c), k) for c, k in deja)[:6]}
    k = rng.choice([i for i in range(len(NUANCIER)) if i not in proches])
    deja.append((centre, k))
    mur, bois = map(lineaire, NUANCIER[k])
    return [round(a + (b - a) * CALME, 4) for a, b in zip(mur, PIERRE)] + bois


def immeuble(r, deja, trottoir=None):
    """[(pièce, x, y, z, lacet, ex, ey, ez, 8 nombres)] dans le repère d'Unreal (cm, degrés). trottoir(point, normale) : distance [m] au
    trottoir devant la porte, ou None."""
    cx, cy, nx, ny, hp, hl = FK._rect(r)
    ux, uy = -ny, nx
    rng = random.Random(round(cx * 10) * 73856093 ^ round(cy * 10) * 19349663)
    total, prof = 2 * hl + 2 * COTE_M, 2 * hp + 2 * AVANT_M
    ox0, oy0 = cx + nx * (hp + AVANT_M) + ux * (hl + COTE_M), cy + ny * (hp + AVANT_M) + uy * (hl + COTE_M)
    lacet0, z0 = math.degrees(math.atan2(-uy, -ux)), float(r["z_m"])
    sortie = []

    def monde(x, y):                                            # repère du kit : x le long de la rue, y vers le fond
        return ox0 - ux * x - nx * y, oy0 - uy * x - ny * y

    moderne = rng.random() < PART_MODERNE
    largeurs = segments(total, rng, moderne)
    base = int(r["niveaux"])
    # hauteurs : jamais moins que nos murs ; une maison sur trois monte d'un étage, deux voisines rarement égales
    niveaux, x0 = [], 0.0
    for _ in largeurs:
        niveaux.append(base + (1 if rng.random() < 0.36 and base < 6 else 0))
    for s, (L, niv) in enumerate(zip(largeurs, niveaux)):
        donnees = teintes(monde(x0 + L / 2, prof / 2), deja, rng) + [round(rng.uniform(0.25, 0.6), 3)]

        def poser(piece, x, y, z, lacet=0.0, ex=1.0, ey=1.0, ez=1.0):
            a, b = monde(x0 + x, y)
            sortie.append((piece, a * 100, b * 100, (z0 + z) * 100, lacet0 - lacet, ex, ey, ez, donnees + [round(rng.random(), 3)]))

        haut = niv * HE
        cotes = [(0.0, 0.0, 0.0, L, "rue"), (L, 0.0, 90.0, prof, "droite"), (L, prof, 180.0, L, "fond"), (0.0, prof, 270.0, prof, "gauche")]
        n_rue = max(1, int(round(L / W)))
        porte = rng.choice([i for i in range(n_rue) if 0 < i < n_rue - 1] or [n_rue // 2])
        for ox, oy, lacet, long_, nom in cotes:
            voisin = s + 1 if nom == "droite" else s - 1 if nom == "gauche" else None
            depuis = niveaux[voisin] if voisin is not None and 0 <= voisin < len(niveaux) else 0     # mur mitoyen : seulement au-dessus du voisin
            n = max(1, int(round(long_ / W)))
            ex = long_ / (n * W)
            a = math.radians(lacet)
            pt = lambda d, dedans=0.0: (ox + math.cos(a) * d - math.sin(a) * dedans, oy + math.sin(a) * d + math.cos(a) * dedans)  # noqa: E731
            for i in range(n):
                x, y = pt(i * W * ex)
                for e in range(depuis, niv):
                    z = e * HE
                    if nom == "rue" and e == 0 and i == porte:
                        poser("Cite_Hall", x, y, 0.0, lacet, ex, 1.0, HE / 3.0)
                        for k, tour in ((FK.IM.PORTE_X0, 0.0), (FK.IM.PORTE_X1, 180.0)):
                            poser("Porte_Bois", *pt((i * W + k) * ex, 0.18), 0.0, lacet + tour, ex, 1.0, 1.07)
                        poser("Lanterne_Mur", *pt((i * W + 0.35) * ex), 2.35, lacet)
                        continue
                    if depuis or (nom in ("droite", "gauche") and i % 2 == (e if moderne else 0) % 2):
                        piece = "Mod_Etage_Plein" if moderne else "Etage_Plein"
                    elif moderne:
                        piece = "Mod_Etage_Lames" if nom == "rue" and i == 0 and n > 2 else "Mod_Etage_Baie"
                    else:       # volets de couleur une travée sur deux, jamais contre un angle (ils déborderaient sur le voisin)
                        piece = "Etage_Fenetre_Volets" if nom in ("rue", "fond") and i % 2 == porte % 2 and 0 < i < n - 1 else "Etage_Fenetre"
                    poser(piece, x, y, z, lacet, ex)
                    if piece.startswith("Etage_Fenetre") and nom == "rue" and e and rng.random() < 0.22:
                        poser("Bac_Fenetre", *pt((i * W + 1.5) * ex, -0.16), z + 0.85, lacet)
                    if nom in ("rue", "fond") and e == 0 and piece != "Etage_Plein" and rng.random() < 0.62:
                        poser("Massif_Hortensias", *pt((i * W + 0.55) * ex, -0.45), 0.0, lacet)
                if not moderne and not depuis and niv > 1:
                    poser("Bandeau", x, y, HE, lacet, ex)
                poser("Mod_Couronnement" if moderne else "Couronnement", x, y, haut, lacet, ex)
            if nom in ("droite", "gauche") and not depuis and rng.random() < 0.35:
                poser("Lierre", *pt(rng.uniform(0.6, long_ - 2.4)), 0.0, lacet)
        for k, (ox, oy, lacet, _, nom) in enumerate(cotes):       # angles : l'origine du mur k, sauf entre deux maisons
            entre = (k in (0, 3) and s > 0) or (k in (1, 2) and s < len(largeurs) - 1)
            bas = 0
            if entre:
                bas = niveaux[s - 1] if k in (0, 3) else niveaux[s + 1]
            if not moderne:
                for e in range(bas, niv):
                    poser("Angle_Etage", ox, oy, e * HE, lacet)
            if bas < niv:
                poser("Mod_Couronnement_Angle" if moderne else "Couronnement_Angle", ox, oy, haut, lacet)
        poser("Toit_Dalle", 0.0, 0.0, haut + H_TOIT, 0.0, L, prof)
        if rng.random() < 0.7:
            poser("Toit_Souche", rng.uniform(1.2, L - 1.8), prof * rng.uniform(0.25, 0.7), haut + H_TOIT, rng.choice((0.0, 90.0)))
        if rng.random() < 0.45:
            poser("Toit_Clim", rng.uniform(1.2, L - 2.0), prof * rng.uniform(0.2, 0.75), haut + H_TOIT, rng.choice((0.0, 90.0)))
        # l'allée de dalles, de la porte au trottoir
        xp = (porte + 0.5) * L / n_rue
        d = trottoir(monde(x0 + xp, 0.0), (nx, ny)) if trottoir else None
        if d and 0.8 < d < ALLEE_MAX_M:
            n = max(1, int(round(d / W)))                       # la dalle du kit : 3,0 x 1,8 m, dessus à 14 cm : enterrée, à fleur de pelouse
            for i in range(n):
                poser("Sol_Dalles", xp - 0.9, -i * d / n, -0.145, 270.0, d / (n * W))
        x0 += L
    return sortie


def distance_trottoir(plan):
    """Fonction (point, direction) -> distance [m] jusqu'au bord du trottoir le plus proche dans cette direction."""
    axes = [(t.points[i], t.points[i + 1], t.type.largeur / 2) for t in plan.troncons for i in range(len(t.points) - 1)]

    def seg(p, a, b):
        dx, dy = b[0] - a[0], b[1] - a[1]
        f = max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / ((dx * dx + dy * dy) or 1.0)))
        return math.hypot(p[0] - a[0] - f * dx, p[1] - a[1] - f * dy)

    def mesurer(p, n):
        proches = [s for s in axes if seg(p, s[0], s[1]) < s[2] + ALLEE_MAX_M + 1]
        for k in range(int(ALLEE_MAX_M * 5)):
            q = (p[0] + n[0] * k / 5, p[1] + n[1] * k / 5)
            if any(seg(q, a, b) <= demi for a, b, demi in proches):
                return k / 5
        return None
    return mesurer


def tout():
    import plan as P
    pl = P.Plan()
    pl.analyser()
    mesurer, deja, pieces = distance_trottoir(pl), [], []
    for r in sorted(lots(), key=lambda r: r["Name"]):
        pieces += immeuble(r, deja, mesurer)
    return pieces


if __name__ == "__main__":
    import collections
    p = tout()
    print(len(lots()), "immeubles,", len(p), "pièces")
    print(collections.Counter(x[0] for x in p).most_common())
    print("portes", sum(x[0] == "Cite_Hall" for x in p), "dalles", sum(x[0] == "Sol_Dalles" for x in p))
