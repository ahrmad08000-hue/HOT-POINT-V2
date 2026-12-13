"""Les rues de chaque quartier, tracées par programme d'après son motif (fiche TASKS/TM3-ville-neuve.md, TM3c tâche 1).

Python pur, sans dépendance au reste : lu par plan.py (et donc aussi par Unreal).

Un quartier = un polygone et un motif :
  GRILLE   deux familles de rues droites et parallèles, tous les `pas_m`, la première à `angle_deg`, l'autre à angle droit
  ANCIEN   comme GRILLE, mais chaque rue tourne au hasard de ± `ecart_deg`, la seconde famille est à 82° et une rue sur deux
           y est une ruelle (centre ancien)
  BOUCLES  le contour réduit à 70, 42 et 18 % autour de son centre (anneaux fermés), et une rue du petit anneau au milieu
           d'un côté sur deux (cités)
  COURBES  des anneaux autour d'un sommet (`centre`) tous les `pas_m`, et 7 rues qui montent en ondulant du premier anneau
           jusqu'au bord (collines : les anneaux suivent les courbes de niveau)
  AUCUN    pas de rue (parc, campagne)
Option `ruelles` (GRILLE, ANCIEN ; étape 1, 12/11) : liste des familles (0 : celle de `angle_deg`, 1 : l'autre) dont chaque pâté
est coupé en deux par une ruelle à mi-chemin entre deux rues (passages de poursuite : GAME_DESIGN §2 et §17).

Chaque morceau est coupé au contour du quartier, puis chaque bout est prolongé dans son sens jusqu'à l'axe d'une route
(une « cible », ou une rue déjà gardée), 60 m au plus, en y arrivant à 35° au moins ; s'il n'y en a pas devant, il est
recoupé sur la dernière cible qu'il a traversée ; sinon le morceau est retiré. Aucune rue ne finit donc dans le vide. Les
« obstacles » (voie rapide, ponts) ne sont jamais des cibles : une rue qui les touche est retirée. Sont retirés aussi : les
morceaux de moins de 40 m, ceux qui longent une route, un obstacle ou une rue déjà gardée (moins de 25° d'écart, à moins des
demi-largeurs + 8 m) sur plus de 40 m, et les anneaux qui ne touchent rien.

Points : (a, b) dans n'importe quel repère plan ; les angles sont comptés depuis le deuxième axe vers le premier, comme
dans le repère d'Unreal du plan (x nord, y est, angle depuis l'est dans le sens inverse des aiguilles d'une montre) :
direction d'angle a = (sin a, cos a).
"""
import math
import random

LARGEURS = {"RUE": 20.0, "RUELLE": 7.0}
PROLONGER_MAX_M = 60.0
LONGUEUR_MIN_M = 40.0
LONGE_MAX_M = 40.0
LONGE_ANGLE_DEG = 35.0
LONGE_MARGE_M = 8.0
BOUT_LIBRE_M = 15.0          # près de ses bouts, une rue s'approche forcément de la route où elle arrive
ARRIVEE_MIN_DEG = 35.0       # une rue arrive sur une route à 35° au moins (pas d'arrivée rasante)
PAS_M = 5.0
TOUCHE_M = 0.5
CASE_M = 40.0
ANNEAUX_BOUCLES = (0.7, 0.42, 0.18)
RAYON_ANNEAU_MIN_M = 55.0    # les anneaux des cités tournent au moins aussi large qu'une rue le permet (50 m) 
MONTEES = 7


# ---------------------------------------------------------------- géométrie

def _dist(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


def _longueur(points):
    return sum(_dist(a, b) for a, b in zip(points, points[1:]))


def _croisement(a, b, c, d):
    """(point, t, u) où le segment ab croise le segment cd, ou None."""
    r = (b[0] - a[0], b[1] - a[1])
    s = (d[0] - c[0], d[1] - c[1])
    den = r[0] * s[1] - r[1] * s[0]
    if abs(den) < 1e-12:
        return None
    t = ((c[0] - a[0]) * s[1] - (c[1] - a[1]) * s[0]) / den
    u = ((c[0] - a[0]) * r[1] - (c[1] - a[1]) * r[0]) / den
    if -1e-9 <= t <= 1 + 1e-9 and -1e-9 <= u <= 1 + 1e-9:
        return (a[0] + r[0] * t, a[1] + r[1] * t), t, u
    return None


def _distance_segment(p, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    l2 = dx * dx + dy * dy
    t = 0.0 if l2 == 0 else max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2))
    return math.hypot(p[0] - a[0] - dx * t, p[1] - a[1] - dy * t)


def _dedans(p, poly):
    dedans = False
    for a, b in zip(poly, poly[1:] + poly[:1]):
        if (a[1] > p[1]) != (b[1] > p[1]):
            x = a[0] + (p[1] - a[1]) * (b[0] - a[0]) / (b[1] - a[1])
            if p[0] < x:
                dedans = not dedans
    return dedans


def _centre(poly):
    """Centre de gravité de la surface du polygone."""
    aire, cx, cy = 0.0, 0.0, 0.0
    for a, b in zip(poly, poly[1:] + poly[:1]):
        k = a[0] * b[1] - b[0] * a[1]
        aire += k
        cx += (a[0] + b[0]) * k
        cy += (a[1] + b[1]) * k
    if abs(aire) < 1e-9:
        return (sum(p[0] for p in poly) / len(poly), sum(p[1] for p in poly) / len(poly))
    return (cx / (3 * aire), cy / (3 * aire))


def _densifier(points, pas=PAS_M):
    sortie = [points[0]]
    for a, b in zip(points, points[1:]):
        n = max(1, int(math.ceil(_dist(a, b) / pas)))
        for k in range(1, n + 1):
            sortie.append((a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n))
    return sortie


def _direction(angle_deg):
    a = math.radians(angle_deg)
    return (math.sin(a), math.cos(a))


def couper(points, poly):
    """Les morceaux de la ligne brisée `points` qui sont dans le polygone `poly` ; leurs bouts sont exactement sur le bord."""
    morceaux, courant = [], None
    bords = list(zip(poly, poly[1:] + poly[:1]))
    for a, b in zip(points, points[1:]):
        ts = [0.0, 1.0]
        for c, d in bords:
            x = _croisement(a, b, c, d)
            if x and 1e-9 < x[1] < 1 - 1e-9:
                ts.append(x[1])
        ts = sorted(set(ts))
        for t0, t1 in zip(ts, ts[1:]):
            if t1 - t0 < 1e-9:
                continue
            p0 = (a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0)
            p1 = (a[0] + (b[0] - a[0]) * t1, a[1] + (b[1] - a[1]) * t1)
            milieu = ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2)
            if _dedans(milieu, poly):
                if courant is None:
                    courant = [p0]
                courant.append(p1)
            elif courant is not None:
                morceaux.append(courant)
                courant = None
    if courant is not None:
        morceaux.append(courant)
    return [m for m in morceaux if _longueur(m) > 1e-6]


# ---------------------------------------------------------------- les routes autour (grille de cases)

class _Reseau:
    """Les segments des routes cibles et des rues déjà gardées, rangés par cases pour aller vite."""

    def __init__(self):
        self.cases = {}

    def _case(self, x, y):
        return (int(math.floor(x / CASE_M)), int(math.floor(y / CASE_M)))

    def ajouter(self, points, largeur, ferme=False, cible=True):
        """Les segments d'une ligne ; `cible` : une rue peut y arriver (sinon c'est un obstacle)."""
        pts = list(points) + ([points[0]] if ferme else [])
        for a, b in zip(pts, pts[1:]):
            i0, j0 = self._case(min(a[0], b[0]), min(a[1], b[1]))
            i1, j1 = self._case(max(a[0], b[0]), max(a[1], b[1]))
            for i in range(i0, i1 + 1):
                for j in range(j0, j1 + 1):
                    self.cases.setdefault((i, j), []).append((a, b, largeur, cible))

    def autour(self, x0, y0, x1, y1):
        i0, j0 = self._case(min(x0, x1), min(y0, y1))
        i1, j1 = self._case(max(x0, x1), max(y0, y1))
        vus = set()
        for i in range(i0, i1 + 1):
            for j in range(j0, j1 + 1):
                for s in self.cases.get((i, j), ()):
                    if id(s) not in vus:
                        vus.add(id(s))
                        yield s

    def touche(self, p, direction=None):
        """Le point est-il sur une cible (et, si la direction est donnée, y arrive-t-on à 35° au moins) ?"""
        for a, b, _, cible in self.autour(p[0] - 1, p[1] - 1, p[0] + 1, p[1] + 1):
            if cible and _distance_segment(p, a, b) < TOUCHE_M and (direction is None or _assez_droit(direction, a, b)):
                return True
        return False

    def premier_croisement(self, a, b):
        """Le premier segment du réseau touché par le segment ab, compté depuis a : (distance, point, cible, c, d) ou None."""
        meilleur = None
        for c, d, _, cible in self.autour(a[0], a[1], b[0], b[1]):
            x = _croisement(a, b, c, d)
            if x:
                l = _dist(a, x[0])
                if meilleur is None or l < meilleur[0]:
                    meilleur = (l, x[0], cible, c, d)
        return meilleur

    def coupe_un_obstacle(self, points):
        for a, b in zip(points, points[1:]):
            for c, d, _, cible in self.autour(a[0], a[1], b[0], b[1]):
                if not cible and _croisement(a, b, c, d):
                    return True
        return False

    def longe(self, points, largeur):
        """Longueur (m) sur laquelle la ligne longe une route ou une rue du réseau, hors des 30 m de chaque bout."""
        pts = _densifier(points)
        s = [0.0]
        for a, b in zip(pts, pts[1:]):
            s.append(s[-1] + _dist(a, b))
        total, longe = s[-1], 0.0
        sin_max = math.sin(math.radians(LONGE_ANGLE_DEG))
        for i in range(1, len(pts) - 1):
            if s[i] < BOUT_LIBRE_M or s[i] > total - BOUT_LIBRE_M:
                continue
            p = pts[i]
            u = (pts[i + 1][0] - pts[i - 1][0], pts[i + 1][1] - pts[i - 1][1])
            nu = math.hypot(*u) or 1.0
            r = 50.0
            for a, b, l, _ in self.autour(p[0] - r, p[1] - r, p[0] + r, p[1] + r):
                if _distance_segment(p, a, b) < (l + largeur) / 2 + LONGE_MARGE_M:
                    v = (b[0] - a[0], b[1] - a[1])
                    nv = math.hypot(*v) or 1.0
                    if abs(u[0] * v[1] - u[1] * v[0]) / (nu * nv) < sin_max:
                        longe += s[i + 1] - s[i]
                        break
        return longe


def _assez_droit(direction, a, b):
    """Vrai si la direction coupe le segment ab à ARRIVEE_MIN_DEG au moins."""
    v = (b[0] - a[0], b[1] - a[1])
    nu, nv = math.hypot(*direction), math.hypot(*v)
    if nu < 1e-9 or nv < 1e-9:
        return False
    return abs(direction[0] * v[1] - direction[1] * v[0]) / (nu * nv) >= math.sin(math.radians(ARRIVEE_MIN_DEG))


def _prolonger(morceau, reseau, max_m=PROLONGER_MAX_M):
    pts = list(morceau)
    for bout in (0, -1):
        p = pts[bout]
        q = pts[1] if bout == 0 else pts[-2]
        d = (p[0] - q[0], p[1] - q[1])
        n = math.hypot(*d)
        if n < 1e-9:
            return None
        if reseau.touche(p, d):
            continue
        loin = (p[0] + d[0] / n * max_m, p[1] + d[1] / n * max_m)
        devant = reseau.premier_croisement(p, loin)
        if devant and devant[2] and _assez_droit(d, devant[3], devant[4]):
            if bout == 0:
                pts.insert(0, devant[1])
            else:
                pts.append(devant[1])
            continue
        # rien de bon devant : recouper sur la dernière cible traversée (à moins de max_m du bout), si on la coupe assez droit
        chemin = pts if bout == -1 else list(reversed(pts))
        parcouru, coupe = 0.0, None
        for k in range(len(chemin) - 1, 0, -1):
            a, b = chemin[k], chemin[k - 1]
            x = reseau.premier_croisement(a, b)
            if x and parcouru + x[0] <= max_m and x[0] > TOUCHE_M:
                if x[2] and _assez_droit((a[0] - b[0], a[1] - b[1]), x[3], x[4]):
                    coupe = (k, x[1])
                break
            parcouru += _dist(a, b)
            if parcouru > max_m:
                break
        if coupe is None:
            return None
        k, point = coupe
        chemin = chemin[:k] + [point]
        pts = chemin if bout == -1 else list(reversed(chemin))
    # deux points confondus après un prolongement exactement sur le bout : on les fond
    propre = [pts[0]]
    for p in pts[1:]:
        if _dist(p, propre[-1]) > 1e-6:
            propre.append(p)
    return propre if len(propre) >= 2 else None


def prolonger(morceau, cibles, max_m=PROLONGER_MAX_M):
    """Chaque bout du morceau, prolongé dans son sens jusqu'au premier axe de `cibles` (lignes brisées) à moins de max_m,
    ou recoupé sur la dernière cible traversée ; None si un bout ne trouve rien."""
    reseau = _Reseau()
    for c in cibles:
        reseau.ajouter(c, 0.0)
    return _prolonger(morceau, reseau, max_m)


# ---------------------------------------------------------------- les motifs

def _lignes(centre, rayon, pas, angle, ecart, alea):
    """Les deux familles de lignes droites d'une grille, centrées sur `centre`, assez longues pour tout couvrir."""
    familles = []
    for famille, tourne in ((0, 0.0), (1, 82.0 if ecart else 90.0)):
        a = angle + tourne
        d = _direction(a)
        n = (-d[1], d[0])
        k_max = int(rayon // pas)
        lignes = []
        for k in range(-k_max, k_max + 1):
            aj = (alea.random() - 0.5) * 2 * ecart if ecart else 0.0
            dk = _direction(a + aj)
            o = (centre[0] + n[0] * k * pas, centre[1] + n[1] * k * pas)
            lignes.append(([(o[0] - dk[0] * 2 * rayon, o[1] - dk[1] * 2 * rayon),
                            (o[0] + dk[0] * 2 * rayon, o[1] + dk[1] * 2 * rayon)], famille, k))
        familles.append(lignes)
    return familles


def _mi_lignes(centre, rayon, pas, angle, famille):
    """Les lignes à mi-chemin entre deux lignes de la famille `famille` d'une grille sans écart (ruelles à mi-pâté)."""
    a = angle + (90.0 if famille else 0.0)
    d = _direction(a)
    n = (-d[1], d[0])
    k_max = int(rayon // pas) + 1
    lignes = []
    for k in range(-k_max, k_max):
        o = (centre[0] + n[0] * (k + 0.5) * pas, centre[1] + n[1] * (k + 0.5) * pas)
        lignes.append([(o[0] - d[0] * 2 * rayon, o[1] - d[1] * 2 * rayon), (o[0] + d[0] * 2 * rayon, o[1] + d[1] * 2 * rayon)])
    return lignes


def _chaikin(points, tours=4):
    """Ligne fermée adoucie (coins coupés au quart, `tours` fois)."""
    pts = list(points)
    for _ in range(tours):
        neufs = []
        for a, b in zip(pts, pts[1:] + pts[:1]):
            neufs.append((0.75 * a[0] + 0.25 * b[0], 0.75 * a[1] + 0.25 * b[1]))
            neufs.append((0.25 * a[0] + 0.75 * b[0], 0.25 * a[1] + 0.75 * b[1]))
        pts = neufs
    return pts


def _rayon_min(points):
    """Plus petit rayon de virage d'une ligne fermée, mesuré tous les 10 m environ."""
    pts = _densifier(points + points[:1])[:-1]
    k = 2
    rmin = float("inf")
    for i in range(len(pts)):
        a, b, c = pts[i - k], pts[i], pts[(i + k) % len(pts)]
        ab, bc, ca = _dist(a, b), _dist(b, c), _dist(c, a)
        aire2 = abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]))
        if aire2 > 1e-9:
            rmin = min(rmin, ab * bc * ca / (2 * aire2))
    return rmin


def _anneau_doux(points, centre, rayon_min):
    """Le contour réduit, adouci ; s'il tourne encore trop serré, un cercle de même taille moyenne."""
    doux = _chaikin(points)
    if _rayon_min(doux) >= rayon_min:
        return doux
    r = max(rayon_min * 1.2, sum(_dist(centre, p) for p in doux) / len(doux))
    return _cercle(centre, r)


def _cercle(c, r, pas=PAS_M):
    n = max(12, int(2 * math.pi * r / pas))
    return [(c[0] + r * math.cos(2 * math.pi * k / n), c[1] + r * math.sin(2 * math.pi * k / n)) for k in range(n)]


def rues(quartier, cibles, graine=0, obstacles=()):
    """Les rues du quartier : [{"points": [...], "type": "RUE" | "RUELLE", "boucle": bool}].

    quartier : {"poly", "motif", "pas_m", "angle_deg", "ecart_deg", "centre"} ; cibles : [(points, largeur)] des routes
    où les rues peuvent arriver ; obstacles : [(points, largeur)] des routes qu'elles ne doivent ni toucher ni longer (voie
    rapide, ponts)."""
    motif = (quartier.get("motif") or "AUCUN").upper()
    if motif == "AUCUN":
        return []
    poly = [tuple(p) for p in quartier["poly"]]
    pas = float(quartier.get("pas_m") or 100.0)
    angle = float(quartier.get("angle_deg") or 0.0)
    ecart = float(quartier.get("ecart_deg") or 0.0)
    alea = random.Random(graine)
    c = _centre(poly)
    rayon = max(_dist(c, p) for p in poly)
    reseau = _Reseau()
    for pts, largeur in cibles:
        reseau.ajouter(pts, largeur)
    for pts, largeur in obstacles:
        reseau.ajouter(pts, largeur, cible=False)
    gardees = []

    def garder(points, sorte, boucle=False):
        largeur = LARGEURS[sorte]
        if boucle:
            if reseau.longe(points + points[:1], largeur) > LONGE_MAX_M or reseau.coupe_un_obstacle(points + points[:1]):
                return False
            gardees.append({"points": points, "type": sorte, "boucle": True})
            reseau.ajouter(points, largeur, ferme=True)
            return True
        m = _prolonger(points, reseau)
        if m is None or _longueur(m) < LONGUEUR_MIN_M or reseau.longe(m, largeur) > LONGE_MAX_M or reseau.coupe_un_obstacle(m):
            return False
        gardees.append({"points": m, "type": sorte, "boucle": False})
        reseau.ajouter(m, largeur)
        return True

    def morceaux_ferme(points):
        """Une ligne fermée coupée au contour : [(points, boucle)]."""
        tour = points + points[:1]
        coupes = couper(tour, poly)
        if len(coupes) == 1 and _dist(coupes[0][0], tour[0]) < 1e-6 and _dist(coupes[0][-1], tour[-1]) < 1e-6:
            return [(points, True)]
        # le tour commence peut-être dedans : on recolle le dernier et le premier morceau
        if len(coupes) >= 2 and _dist(coupes[0][0], tour[0]) < 1e-6 and _dist(coupes[-1][-1], tour[-1]) < 1e-6:
            coupes = [coupes[-1] + coupes[0][1:]] + coupes[1:-1]
        return [(m, False) for m in coupes]

    if motif in ("GRILLE", "ANCIEN"):
        for lignes in _lignes(c, rayon, pas, angle, ecart, alea):
            for ligne, famille, k in lignes:
                sorte = "RUELLE" if motif == "ANCIEN" and famille == 1 and k % 2 else "RUE"
                for m in couper(ligne, poly):
                    garder(m, sorte)
        for famille in quartier.get("ruelles") or ():
            for ligne in _mi_lignes(c, rayon, pas, angle, famille):
                for m in couper(ligne, poly):
                    garder(m, "RUELLE")
    elif motif == "BOUCLES":
        anneaux = []
        for f in ANNEAUX_BOUCLES:
            anneau = _anneau_doux([(c[0] + (p[0] - c[0]) * f, c[1] + (p[1] - c[1]) * f) for p in poly], c, RAYON_ANNEAU_MIN_M)
            anneaux.append(anneau)
            for m, ferme in morceaux_ferme(anneau):
                garder(m, "RUE", ferme)
        petit = anneaux[-1] + anneaux[-1][:1]
        for i, (a, b) in enumerate(zip(poly, poly[1:] + poly[:1])):
            if i % 2:
                continue
            milieu = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
            # la rue part du petit anneau (là où elle le croise) et va au milieu du côté
            depart = c
            for e, f in zip(petit, petit[1:]):
                x = _croisement(c, milieu, e, f)
                if x:
                    depart = x[0]
                    break
            for m in couper([depart, milieu], poly):
                garder(m, "RUE")
    elif motif == "COURBES":
        sommet = tuple(quartier["centre"])
        loin = max(_dist(sommet, p) for p in poly)
        r = pas
        while r <= loin:
            for m, ferme in morceaux_ferme(_cercle(sommet, r)):
                garder(m, "RUE", ferme)
            r += pas
        for j in range(MONTEES):
            b = 2 * math.pi * j / MONTEES + math.radians(angle)
            pts, u, rj = [], 0, pas
            while True:
                w = math.sin(u * 1.3) * 0.25 * (pas / rj)
                pts.append((sommet[0] + rj * math.cos(b + w), sommet[1] + rj * math.sin(b + w)))
                if rj > loin + pas:
                    break
                u += 1
                rj += 60.0
            for m in couper(pts, poly):
                garder(m, "RUE")
    else:
        raise ValueError(f"motif inconnu : {motif}")
    # un anneau qui ne croise rien et où rien n'arrive serait une boucle isolée
    autres = [g for g in gardees if not g["boucle"]]
    gardees = [g for g in gardees if not g["boucle"] or _touche_quelque_chose(g["points"], autres, cibles)]
    return gardees


def _touche_quelque_chose(anneau, rues_gardees, cibles):
    tour = anneau + anneau[:1]
    lignes = [r["points"] for r in rues_gardees] + [c[0] for c in cibles]
    for pts in lignes:
        for p in (pts[0], pts[-1]):
            if any(_distance_segment(p, a, b) < TOUCHE_M for a, b in zip(tour, tour[1:])):
                return True
        for c, d in zip(pts, pts[1:]):
            if any(_croisement(a, b, c, d) for a, b in zip(tour, tour[1:])):
                return True
    return False
