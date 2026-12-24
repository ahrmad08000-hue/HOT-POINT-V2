"""Des rues qui ont l'air d'avoir poussé, pas d'avoir été tirées à la règle (fiche TASKS/TM6-rues-naturelles.md, 24/12).

  python -I -B Tools/ville_neuve/rues_naturelles.py [dossier]     écrit RuesTracees.csv (et Places.csv) dans le dossier de données

Python pur. Méthode : la ville se découpe comme une vraie ville a grandi, des grandes voies vers les petites.
  1. Les routes de Routes.csv (boulevards, quais, vieux chemins) forment une carte de faces : chaque face est un grand pâté.
  2. Chaque grand pâté d'un quartier au motif NATUREL est coupé en deux par une rue courbe, qui part d'une voie et arrive sur une
     autre à peu près d'équerre ; puis chaque moitié est coupée à son tour, jusqu'à la taille de pâté du quartier (`pas_m`,
     plus petite près du `centre` s'il est donné, et tirée au hasard d'un pâté à l'autre).
  3. Les premières coupes sont les rues les plus larges, les dernières les plus étroites (hiérarchie des voies).
Donc : aucune impasse (chaque rue relie deux voies), surtout des carrefours en T, des angles et des pâtés tous différents.

Colonnes de Quartiers.csv lues ici : motif = NATUREL, pas_m (côté moyen d'un pâté), ecart_deg (courbure et désordre : 5 sage, 25
tortueux), centre (cœur du quartier : pâtés plus petits autour), allonge (0 pâtés ramassés ; 1 rangées longues), croix (0 à 1 :
envie de prolonger une rue d'en face, donc de faire un vrai carrefour), types_rues (type des coupes, de la plus grande à la plus
petite, séparés par |), reserves (points x:y dont le pâté garde au moins 11 000 m² : marché, gare), places (nombre de placettes).
"""
import csv
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

PAS = 5.0
ENTRE_CARREFOURS_M = 32.0       # deux carrefours d'une même voie : au moins ça (plan.py en fond deux en un sous 25 m)
PATE_MIN_M = 27.0               # profondeur minimale d'un pâté, entre les trottoirs (deux rangs d'immeubles, ou un)
RESERVE_M2 = 11000.0
ESSAIS = 260


def _d(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


def _seg(p, a, b):
    """(distance, point le plus proche, part de ab)"""
    dx, dy = b[0] - a[0], b[1] - a[1]
    l2 = dx * dx + dy * dy
    t = 0.0 if l2 == 0 else max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2))
    q = (a[0] + dx * t, a[1] + dy * t)
    return _d(p, q), q, t


def _aire(poly):
    return 0.5 * sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(poly, poly[1:] + poly[:1]))


def _dedans(p, poly):
    r = False
    for a, b in zip(poly, poly[1:] + poly[:1]):
        if (a[1] > p[1]) != (b[1] > p[1]) and p[0] < a[0] + (p[1] - a[1]) * (b[0] - a[0]) / (b[1] - a[1]):
            r = not r
    return r


def _centre(poly):
    s, x, y = 0.0, 0.0, 0.0
    for a, b in zip(poly, poly[1:] + poly[:1]):
        k = a[0] * b[1] - b[0] * a[1]
        s, x, y = s + k, x + (a[0] + b[0]) * k, y + (a[1] + b[1]) * k
    return (x / (3 * s), y / (3 * s)) if abs(s) > 1e-9 else poly[0]


# ---------------------------------------------------------------- 1. les faces du réseau des grandes voies

def faces(lignes):
    """lignes : [(points, demi-largeur, accès)] ; -> [[(x, y, demi-largeur, accès), ...]] : les faces intérieures (sens direct),
    chaque sommet porte la voie du côté qui part de lui. `accès` faux : aucune rue n'y arrive (pont, giratoire)."""
    # chaque bout posé près de l'axe d'une autre voie est prolongé jusqu'à cet axe
    lignes = [(list(p), h, a) for p, h, a in lignes]
    for i, (pts, h, _) in enumerate(lignes):
        if _d(pts[0], pts[-1]) < 1.0:
            continue
        for bout in (0, -1):
            p, mieux = pts[bout], None
            for j, (autre, ho, _) in enumerate(lignes):
                if i != j:
                    for a, b in zip(autre, autre[1:]):
                        d, q, _ = _seg(p, a, b)
                        if d < ho + 3.0 and (mieux is None or d < mieux[0]):
                            mieux = (d, q)
            if mieux and mieux[0] > 0.05:
                pts.insert(0, mieux[1]) if bout == 0 else pts.append(mieux[1])
    # tout couper aux croisements
    segs = [(a, b, h, acc) for pts, h, acc in lignes for a, b in zip(pts, pts[1:]) if _d(a, b) > 1e-6]
    case, cases = 30.0, {}
    for k, (a, b, _, _) in enumerate(segs):
        for i in range(int(min(a[0], b[0]) // case), int(max(a[0], b[0]) // case) + 1):
            for j in range(int(min(a[1], b[1]) // case), int(max(a[1], b[1]) // case) + 1):
                cases.setdefault((i, j), []).append(k)
    coupes = [{0.0, 1.0} for _ in segs]
    faits = set()
    for liste in cases.values():
        for m, k in enumerate(liste):
            for n in liste[m + 1:]:
                if (k, n) in faits:
                    continue
                faits.add((k, n))
                a, b, c, d = segs[k][0], segs[k][1], segs[n][0], segs[n][1]
                r, s = (b[0] - a[0], b[1] - a[1]), (d[0] - c[0], d[1] - c[1])
                den = r[0] * s[1] - r[1] * s[0]
                if abs(den) < 1e-9:
                    continue
                t = ((c[0] - a[0]) * s[1] - (c[1] - a[1]) * s[0]) / den
                u = ((c[0] - a[0]) * r[1] - (c[1] - a[1]) * r[0]) / den
                if -0.02 <= t <= 1.02 and -0.02 <= u <= 1.02:
                    coupes[k].add(min(1.0, max(0.0, t)))
                    coupes[n].add(min(1.0, max(0.0, u)))
    noeuds, rang = [], {}

    def noeud(p):
        i, j = int(p[0] // 1.5), int(p[1] // 1.5)
        for a in (i - 1, i, i + 1):
            for b in (j - 1, j, j + 1):
                for n in rang.get((a, b), ()):
                    if _d(noeuds[n], p) < 0.8:
                        return n
        noeuds.append(p)
        rang.setdefault((i, j), []).append(len(noeuds) - 1)
        return len(noeuds) - 1

    aretes = {}
    for (a, b, h, acc), ts in zip(segs, coupes):
        ts = sorted(ts)
        for t0, t1 in zip(ts, ts[1:]):
            n0 = noeud((a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0))
            n1 = noeud((a[0] + (b[0] - a[0]) * t1, a[1] + (b[1] - a[1]) * t1))
            if n0 != n1:
                for cle in ((n0, n1), (n1, n0)):
                    if cle not in aretes or aretes[cle][0] < h:
                        aretes[cle] = (h, acc)
    voisins = {}
    for a, b in aretes:
        voisins.setdefault(a, set()).add(b)
    pile = [n for n, v in voisins.items() if len(v) == 1]
    while pile:                                     # les bouts qui dépassent ne ferment aucune face
        n = pile.pop()
        for v in voisins.pop(n, set()):
            voisins[v].discard(n)
            if len(voisins[v]) == 1:
                pile.append(v)
    tri = {n: sorted(v, key=lambda m: math.atan2(noeuds[m][1] - noeuds[n][1], noeuds[m][0] - noeuds[n][0])) for n, v in voisins.items()}
    vues, sortie = set(), []
    for n in tri:
        for m in tri[n]:
            if (n, m) in vues:
                continue
            tour, a, b = [], n, m
            while (a, b) not in vues:
                vues.add((a, b))
                tour.append((*noeuds[a], *aretes[(a, b)]))
                l = tri[b]
                a, b = b, l[(l.index(a) - 1) % len(l)]
            if len(tour) > 3 and _aire(tour) > 400:
                sortie.append(tour)
    carrefours = [noeuds[n] for n, v in tri.items() if len(v) > 2]
    return sortie, carrefours


# ---------------------------------------------------------------- 2. couper un pâté en deux par une rue courbe

def _aire_nette(poly):
    """La surface entre les trottoirs (à peu près)."""
    return abs(_aire(poly)) - sum(_d(a, b) * a[2] for a, b in zip(poly, poly[1:] + poly[:1]))


def _courbe(a, ta, b, tb, force):
    """De a (sens ta) à b (arrivée dans le sens tb), courbe d'Hermite, un point tous les 5 m."""
    l = _d(a, b)
    m = l * force
    n = max(3, int(l / PAS))
    pts = []
    for k in range(n + 1):
        t = k / n
        h1, h2, h3, h4 = 2 * t**3 - 3 * t * t + 1, t**3 - 2 * t * t + t, -2 * t**3 + 3 * t * t, t**3 - t * t
        pts.append((h1 * a[0] + h2 * m * ta[0] + h3 * b[0] + h4 * m * tb[0], h1 * a[1] + h2 * m * ta[1] + h3 * b[1] + h4 * m * tb[1]))
    return pts


def _rayon_min(pts):
    r = float("inf")
    for a, b, c in zip(pts, pts[2:], pts[4:]):
        k = abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]))
        if k > 1e-9:
            r = min(r, _d(a, b) * _d(b, c) * _d(c, a) / (2 * k))
    return r


def _tourner(v, deg):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    return (v[0] * c - v[1] * s, v[0] * s + v[1] * c)


class Decoupe:
    def __init__(self, alea, types, carrefours):
        self.alea = alea
        self.types = types                  # nom -> (demi-largeur, rayon minimum)
        self.carrefours = list(carrefours)  # tous les carrefours déjà faits
        self.traverses = {}                 # carrefour en T -> sens dans lequel la rue y arrive (une rue d'en face peut le continuer)

    def _bords(self, poly):
        s, l = [0.0], 0.0
        for a, b in zip(poly, poly[1:] + poly[:1]):
            l += _d(a, b)
            s.append(l)
        return s

    def _point(self, poly, s, x):
        for i in range(len(poly)):
            if s[i + 1] >= x:
                a, b = poly[i], poly[(i + 1) % len(poly)]
                l = (s[i + 1] - s[i]) or 1.0
                t = (x - s[i]) / l
                u = ((b[0] - a[0]) / l, (b[1] - a[1]) / l)
                return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t), i, (-u[1], u[0]), a[2], a[3]
        raise ValueError(x)

    def meilleure(self, poly, sorte, q, essais=ESSAIS, profondeur=PATE_MIN_M):
        """La meilleure coupe du pâté, ou None : (note, courbe, i, j)."""
        s, demi, rayon = self._bords(poly), self.types[sorte][0], self.types[sorte][1]
        total = s[-1]
        pres = [c for c in self.carrefours if any(_d(c, p) < 60 for p in poly)]
        departs = []                        # les carrefours du bord où une rue d'en face peut être prolongée
        for c, sens in self.traverses.items():
            for i, (a, b) in enumerate(zip(poly, poly[1:] + poly[:1])):
                if _seg(c, a, b)[0] < 0.6:
                    n = (-(b[1] - a[1]), b[0] - a[0])
                    if n[0] * sens[0] + n[1] * sens[1] > 0:
                        departs.append((s[i] + _d(a, c), c, sens))
                    break
        mieux = None
        for _ in range(essais):
            croix = None
            if departs and self.alea.random() < 0.15 + 0.6 * q["croix"]:
                x0, croix, sens = self.alea.choice(departs)
            else:
                x0 = self.alea.random() * total
            x1 = (x0 + total * self.alea.uniform(0.3, 0.7)) % total
            a, i, na, ha, oka = self._point(poly, s, min(x0, total - 1e-6))
            b, j, nb, hb, okb = self._point(poly, s, x1)
            if i == j or not oka or not okb:
                continue
            l = _d(a, b)
            if l < 45:
                continue
            if croix:
                a, na = croix, sens
            if any((not croix and _d(a, c) < ENTRE_CARREFOURS_M + ha * 0.4) or _d(b, c) < ENTRE_CARREFOURS_M + hb * 0.4 for c in pres):
                continue
            e = q["ecart"]
            ta = na if croix else _tourner(na, self.alea.gauss(0, e * 0.8))
            tb = _tourner((-nb[0], -nb[1]), self.alea.gauss(0, e * 0.8))
            corde = ((b[0] - a[0]) / l, (b[1] - a[1]) / l)
            ca, cb = corde[0] * ta[0] + corde[1] * ta[1], corde[0] * tb[0] + corde[1] * tb[1]
            if ca < 0.55 or cb < 0.55:      # la rue devrait tourner de plus de 57° entre son départ et sa corde
                continue
            pts = _courbe(a, ta, b, tb, 0.6 + 0.35 * self.alea.random())
            if _rayon_min(pts) < rayon * 1.05:
                continue
            # dans le pâté, et assez loin de ses bords sur tout le milieu de la rue
            bon, n = True, len(pts)
            for k in range(2, n - 2, 2):
                p = pts[k]
                loin = min(k, n - 1 - k) * PAS
                besoin = demi + profondeur
                for u, (c, d) in enumerate(zip(poly, poly[1:] + poly[:1])):
                    m = _seg(p, c, d)[0]
                    if m < min(c[2] + besoin, loin * 0.75):
                        bon = False
                        break
                if not bon:
                    break
            if not bon or not _dedans(pts[n // 2], poly):
                continue
            p1, p2 = self.separer(poly, pts, i, j, demi)
            n1, n2 = _aire_nette(p1), _aire_nette(p2)
            petit, grand = min(n1, n2), max(n1, n2)
            if petit < 0.28 * q["cible"] or petit < 900:
                continue
            compact = [4 * math.pi * abs(_aire(p)) / sum(_d(u, v) for u, v in zip(p, p[1:] + p[:1])) ** 2 for p in (p1, p2)]
            droit = 1.0 if e < 8 else 0.6
            note = (1.1 * petit / grand + (1 - q["allonge"]) * 1.6 * min(compact) + q["allonge"] * 0.9 * min(1.0, l / 170)
                    + droit * (ca + cb - 1.2) + (0.9 * q["croix"] if croix else 0) + self.alea.random() * 0.45)
            if mieux is None or note > mieux[0]:
                mieux = (note, pts, i, j, croix is not None, tb)
        return mieux

    @staticmethod
    def separer(poly, pts, i, j, demi):
        """Les deux moitiés du pâté de part et d'autre de la rue `pts` (de l'arête i à l'arête j)."""
        n = len(poly)

        def tour(depuis, vers):
            sortie, k = [], (depuis + 1) % n
            while True:
                sortie.append(poly[k])
                if k == vers:
                    return sortie
                k = (k + 1) % n
        aller = [(p[0], p[1], demi, True) for p in pts]
        retour = [(p[0], p[1], demi, True) for p in reversed(pts)]
        # le côté qui part du bout de la rue garde la voie de l'arête où elle arrive
        p1 = aller[:-1] + [(pts[-1][0], pts[-1][1], poly[j][2], poly[j][3])] + tour(j, i)
        p2 = retour[:-1] + [(pts[0][0], pts[0][1], poly[i][2], poly[i][3])] + tour(i, j)
        return p1, p2


def decouper(face, quartier, types, carrefours, alea, traverses):
    """-> (rues, pâtés) : rues = [(type, points)] ; pâtés = polygones finis."""
    dec = Decoupe(alea, types, carrefours)
    dec.traverses = traverses
    pas = float(quartier.get("pas_m") or 70)
    sortes = [t for t in (quartier.get("types_rues") or "RUE|PETITE_RUE|RUELLE").split("|") if t]
    lire = lambda c: [tuple(float(v) for v in p.split(":")) for p in (quartier.get(c) or "").split("|") if p.strip()]
    coeur, reserves = lire("centre"), lire("reserves")
    q = {"ecart": float(quartier.get("ecart_deg") or 12), "allonge": float(quartier.get("allonge") or 0),
         "croix": float(quartier.get("croix") or 0.3)}
    rues, finis, pile = [], [], [face]
    while pile:
        pile.sort(key=lambda p: abs(_aire(p)))
        poly = pile.pop()                    # toujours le plus grand pâté d'abord : les grandes rues avant les petites
        c = _centre(poly)
        cible = pas * pas * 10 ** (0.32 * math.sin(c[0] * 0.021 + 1.3) * math.cos(c[1] * 0.017 - 0.7))
        if coeur:
            cible *= min(1.6, 0.55 + min(_d(c, k) for k in coeur) / 260.0)
        if any(_dedans(r, poly) for r in reserves):
            cible = max(cible, RESERVE_M2)
        net = _aire_nette(poly)
        if net < 1.45 * cible:
            finis.append(poly)
            continue
        rang = min(len(sortes) - 1, 0 if net > 7 * cible else 1 if net > 2.6 * cible else 2)
        q["cible"] = cible
        coupe = None
        for k in range(rang, len(sortes)):   # si la rue large ne passe pas, une plus étroite
            coupe = dec.meilleure(poly, sortes[k], q)
            if coupe:
                break
        if not coupe and net > 1.7 * cible:  # un pâté encore trop grand : chercher plus longtemps, avec des rues plus libres
            q["ecart"] += 10
            coupe, k = dec.meilleure(poly, sortes[-1], q, 6 * ESSAIS, 18.0), len(sortes) - 1
            q["ecart"] -= 10
        if not coupe:
            finis.append(poly)
            continue
        _, pts, i, j, croix, tb = coupe
        rues.append((sortes[k], pts))
        pile.extend(dec.separer(poly, pts, i, j, types[sortes[k]][0]))
        if croix:
            traverses.pop(pts[0], None)
        else:
            u = (pts[0][0] - pts[1][0], pts[0][1] - pts[1][1])
            l = math.hypot(*u) or 1.0
            traverses[pts[0]] = (u[0] / l, u[1] / l)
        traverses[pts[-1]] = tb
        dec.carrefours += [pts[0], pts[-1]]
        carrefours += [pts[0], pts[-1]]
    return rues, finis


# ---------------------------------------------------------------- le plan entier

def tracer(plan):
    """Toutes les rues des quartiers NATUREL d'un Plan : {quartier: (rues, pâtés)}, et toutes les faces du réseau."""
    lignes = []
    for t in plan.troncons:
        if t.tracee or t.niveau not in ("SOL", "PONT"):
            continue
        acces = t.niveau == "SOL" and t.type.nom not in ("GIRATOIRE", "AUTOROUTE")
        lignes.append((t.points, t.type.largeur / 2, acces))
    toutes, carrefours = faces(lignes)
    types = {n: (t.largeur / 2, t.rayon_min) for n, t in plan.types.items()}
    resultat, prises, traverses = {}, set(), {}
    for q in plan.quartiers:
        if (q.get("motif") or "").upper() != "NATUREL":
            continue
        alea = random.Random(int(float(q.get("graine") or 1)))
        rues, pates = [], []
        for k, f in enumerate(toutes):
            c = _centre(f)
            if k in prises or not _dedans(c if _dedans(c, f) else f[0][:2], q["poly"]) or plan.fleuve.degagement(c) < 12:
                continue
            prises.add(k)
            r, p = decouper(f, q, types, carrefours, alea, traverses)
            rues += r
            pates += p
        resultat[q["Name"]] = (rues, pates)
    return resultat, [f for k, f in enumerate(toutes) if k not in prises]


def places(resultat, plan):
    """Les placettes : dans chaque quartier, `places` petits pâtés bien ramassés restent vides (arbres, terrasses, fontaine)."""
    sortie = []
    for q in plan.quartiers:
        n = int(float(q.get("places") or 0))
        if not n or q["Name"] not in resultat:
            continue
        choix = []
        for p in resultat[q["Name"]][1]:
            net = _aire_nette(p)
            if 700 < net < 3200:
                rond = 4 * math.pi * abs(_aire(p)) / sum(_d(a, b) for a, b in zip(p, p[1:] + p[:1])) ** 2
                choix.append((rond, p))
        choix.sort(key=lambda c: -c[0])
        gardees = []
        for _, p in choix:
            if len(gardees) < n and all(_d(_centre(p), _centre(g)) > 130 for g in gardees):
                gardees.append(p)
        sortie += [(q["Name"], p) for p in gardees]
    return sortie


def ecrire(dossier):
    import plan as P
    plan = P.Plan(dossier)
    resultat, _ = tracer(plan)
    with open(os.path.join(dossier, "RuesTracees.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "quartier", "type", "points"])
        for nom, (rues, _) in resultat.items():
            for k, (sorte, pts) in enumerate(rues):
                w.writerow([f"{nom}_{100 + k}", nom, sorte, "|".join(f"{x:.2f}:{y:.2f}" for x, y in pts)])
    with open(os.path.join(dossier, "Places.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "quartier", "polygone"])
        for k, (nom, p) in enumerate(places(resultat, plan)):
            w.writerow([f"PLACE_{k:02d}", nom, "|".join(f"{v[0]:.1f}:{v[1]:.1f}" for v in p)])
    return resultat


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    import plan as P
    r = ecrire(sys.argv[1] if len(sys.argv) > 1 else P.DATA)
    for nom, (rues, pates) in r.items():
        print(f"{nom:<16} {len(rues):3d} rues, {len(pates):3d} pâtés, {sum(_aire_nette(p) for p in pates) / max(1, len(pates)):6.0f} m² en moyenne")
