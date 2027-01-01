"""DA10 (01/01/2027). Où poser les pièces de voirie, d'après les triangles d'Unreal (relevé de poser_voirie_details.py) : bordures
(faces VN_Bordure) et passages piétons (bandes de 50 cm x 3 m) tels qu'ils sont dans le jeu. Hors ligne (numpy, shapely) :

  python -I -B Tools/ville_neuve/calculer_voirie_details.py      -> Saved/Claude/DA10/voirie/poses.json (cm, lacet, échelles)"""
import csv
import json
import math
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
D = ROOT / "Saved/Claude/DA10/voirie"
sys.path.insert(0, str(ROOT / "Saved/Claude/TM6/deps"))
sys.path.insert(0, str(ROOT / "Tools/ville_neuve"))
import numpy as np
import shapely as sh
from shapely import LineString, Point, STRtree

import plan as P

PIETON = ("Trottoir", "Dalle", "Dalle_Grise")
PAS_GRILLE_M, PAS_PLAQUE_M = 22.0, 28.0
ROUTES_VILLE = {"RUE", "PETITE_RUE", "AVENUE", "BOULEVARD", "QUAI_HAUT"}
AVEC_ARRET_DEJA = {"AVENUE", "BOULEVARD"}          # ouvrages.profil_avenue les peint déjà


class Surface:
    """Les triangles d'une famille de matières : hauteur au point."""

    def __init__(self, tris):
        t = tris[np.abs(np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])[:, 2]) > 1e-6]
        self.t, self.arbre = t, STRtree(sh.polygons(t[:, :, :2]))

    def hauteur(self, p, pres=None):
        """Hauteur au point ; pres : la surface attendue (on ignore un pont ou un tunnel au-dessus ou au-dessous)."""
        meilleur = None
        for i in self.arbre.query(Point(p[0], p[1]), "intersects"):
            a, b, c = self.t[i]
            n = np.cross(b - a, c - a)
            z = a[2] - ((p[0] - a[0]) * n[0] + (p[1] - a[1]) * n[1]) / n[2]
            if pres is None:
                return z
            if abs(z - pres) < 0.4 and (meilleur is None or abs(z - pres) < abs(meilleur - pres)):
                meilleur = z
        return meilleur


def lire():
    sol = json.loads((D / "sol.json").read_text())
    fam = {}
    for sections in sol.values():
        for mat, v, tri in sections:
            if tri:
                fam.setdefault(mat[6:] if mat.startswith("MI_VN_") else mat, []).append(np.array(v)[np.array(tri).reshape(-1, 3)] / 100)
    return {m: np.concatenate(ts) for m, ts in fam.items()}


def unite(v):
    n = math.hypot(v[0], v[1]) or 1.0
    return np.array((v[0] / n, v[1] / n))


def lacet(u):
    return round(math.degrees(math.atan2(u[1], u[0])), 3)


def pose(x, y, z, yaw, sx=1.0, sy=1.0, sz=1.0):
    return [round(x * 100, 2), round(y * 100, 2), round(z * 100, 2), yaw, round(sx, 4), sy, sz]


def bordures(fam, chaussee):
    """Les arêtes hautes des marches le long de la chaussée : (a, b, z du dessus, normale vers le trottoir)."""
    b = fam["Bordure"]
    b = b[np.ptp(b[:, :, 2], axis=1) > 0.08]
    # un sommet est « du haut » s'il est le plus élevé à son aplomb (sinon une diagonale de face passe pour l'arête)
    sommets = b.reshape(-1, 3)
    _, ou = np.unique(np.round(sommets[:, :2], 3), axis=0, return_inverse=True)
    ou = ou.reshape(-1)
    plus_haut = np.full(ou.max() + 1, -1e9)
    np.maximum.at(plus_haut, ou, sommets[:, 2])
    du_haut = (sommets[:, 2] > plus_haut[ou] - 0.02).reshape(-1, 3)
    vues, sortie = set(), []
    for i, j in ((0, 1), (1, 2), (2, 0)):
        p, q = b[:, i], b[:, j]
        masque = (np.linalg.norm(p[:, :2] - q[:, :2], axis=1) > 0.05) & du_haut[:, i] & du_haut[:, j]
        for a, c in zip(p[masque], q[masque]):
            cle = tuple(sorted((tuple(np.round(a[:2], 3)), tuple(np.round(c[:2], 3)))))
            if cle in vues:
                continue
            vues.add(cle)
            m, u = (a[:2] + c[:2]) / 2, unite(c[:2] - a[:2])
            n = np.array((-u[1], u[0]))
            z = (a[2] + c[2]) / 2
            for sens in (1, -1):
                h = chaussee.hauteur(m + n * sens * 0.12, z - 0.12)
                if h is not None and z - h > 0.06:
                    sortie.append((a[:2], c[:2], z, -n * sens, h))
                    break
    return sortie


def passages(fam):
    """(centre, sens de la route, demi-largeur, z) des passages piétons peints."""
    z = fam["Peinture"]
    cotes = np.sort(np.linalg.norm(z[:, :, :2] - np.roll(z[:, :, :2], 1, axis=1), axis=2))
    bandes = z[(abs(cotes[:, 0] - 0.5) < 0.015) & (abs(cotes[:, 1] - 3) < 0.03)]
    formes = sh.get_parts(sh.union_all(sh.set_precision(sh.polygons(bandes[:, :, :2]), 0.002)))
    infos = []
    for f in formes:
        if abs(f.area - 1.5) > 0.1:
            continue
        r = np.array(f.minimum_rotated_rectangle.exterior.coords)[:4]
        e1, e2 = r[1] - r[0], r[2] - r[1]
        u = unite(e1 if np.linalg.norm(e1) > np.linalg.norm(e2) else e2)
        c = np.array((f.centroid.x, f.centroid.y))
        hz = float(np.median(bandes[np.argmin(np.linalg.norm(bandes.mean(axis=1)[:, :2] - c, axis=1))][:, 2]))
        infos.append((c, u, hz))
    arbre = STRtree([Point(*i[0]) for i in infos])
    pris, sortie = set(), []
    for k, (c, u, _) in enumerate(infos):
        if k in pris:
            continue
        groupe, a_voir = [], [k]
        pris.add(k)
        while a_voir:
            i = a_voir.pop()
            groupe.append(i)
            for j in arbre.query(Point(*infos[i][0]).buffer(1.25), "intersects"):
                if j not in pris and abs(float(np.dot(infos[j][1], u))) > 0.98:
                    pris.add(int(j))
                    a_voir.append(int(j))
        if len(groupe) < 3:
            continue
        cs = np.array([infos[i][0] for i in groupe])
        n = np.array((-u[1], u[0]))
        lat = (cs - cs.mean(axis=0)) @ n
        centre = cs.mean(axis=0) + n * (lat.max() + lat.min()) / 2
        sortie.append((centre, u, (lat.max() - lat.min()) / 2 + 0.25, float(np.median([infos[i][2] for i in groupe]))))
    return sortie


def main():
    fam = lire()
    chaussee = Surface(np.concatenate([fam[m] for m in ("Asphalte", "Paves") if m in fam]))
    pieton = Surface(np.concatenate([fam[m] for m in PIETON if m in fam]))
    bords = bordures(fam, chaussee)
    zebras = passages(fam)
    plan = P.Plan()
    plan.analyser()
    carrefours = np.array([c[0] for c in plan.carrefours])
    axes, qui = [], []
    for t in plan.troncons:
        if t.niveau == "SOL" and len(t.points) > 1:
            axes.append(LineString(t.points))
            qui.append(t)
    arbre_axes = STRtree(axes)
    arbre_bords = STRtree([LineString((a, b)) for a, b, *_ in bords])
    poses = {k: [] for k in ("BordurePeinte", "Podotactile", "Arret", "Grille", "Plaque")}
    bilan = Counter(bords=len(bords), passages=len(zebras))

    peintes = set()
    for centre, u, demi, hz in zebras:
        n = np.array((-u[1], u[0]))
        loin = demi + 3.5
        for i in arbre_bords.query(Point(*centre).buffer(loin + 6.5), "intersects"):
            a, b, z, vers, _ = bords[i]
            if abs(z - hz) > 0.6:
                continue
            sa, sb = float(np.dot(a - centre, u)), float(np.dot(b - centre, u))
            lat = float(np.dot((a + b) / 2 - centre, n))
            if not demi - 0.6 < abs(lat) < loin or abs(sb - sa) < 0.1 or abs(float(np.dot(unite(b - a), u))) < 0.85:
                continue
            for lo, hi in ((-6.0, -1.55), (1.55, 6.0)):
                t0, t1 = sorted(((lo - sa) / (sb - sa), (hi - sa) / (sb - sa)))
                t0, t1 = max(t0, 0.0), min(t1, 1.0)
                if (t1 - t0) * np.linalg.norm(b - a) < 0.25:
                    continue
                cle = (int(i), round(float(t0), 2), round(float(t1), 2))
                if cle in peintes:
                    continue
                peintes.add(cle)
                p, q = a + (b - a) * t0, a + (b - a) * t1
                m = (p + q) / 2 + vers * 0.105
                poses["BordurePeinte"].append(pose(m[0], m[1], z - 0.049, lacet(unite(q - p)), np.linalg.norm(q - p) / 0.99))
        # la bande à picots, au bord du trottoir de chaque côté, sur les 3 m du passage
        for sens in (1, -1):
            rayon = LineString((centre + n * sens * max(0.0, demi - 1.0), centre + n * sens * loin))
            touches = []
            for i in arbre_bords.query(rayon, "intersects"):
                a, b, z, vers, _ = bords[i]
                x = rayon.intersection(LineString((a, b)))
                if x.geom_type == "Point" and abs(z - hz) < 0.6:
                    p = np.array((x.x, x.y))
                    touches.append((np.linalg.norm(p - centre), p, z, vers, unite(b - a)))
            if not touches:
                bilan["passage_sans_bordure"] += 1
                continue
            _, p, z, vers, le_long = min(touches, key=lambda x: x[0])
            if abs(float(np.dot(le_long, u))) < 0.85:
                continue
            for d in (-1.0, 0.0, 1.0):
                m = p + le_long * d + vers * 0.55
                h = pieton.hauteur(m, z)
                if h is None or abs(h - z) > 0.05:
                    bilan["picot_hors_trottoir"] += 1
                    continue
                poses["Podotactile"].append(pose(m[0], m[1], h + 0.001, lacet(le_long)))
        # la ligne d'arrêt, un mètre avant le passage, du côté où l'on arrive
        k = int(arbre_axes.nearest(Point(*centre)))
        t = qui[k]
        if t.type.nom not in ROUTES_VILLE - AVEC_ARRET_DEJA or not len(carrefours):
            continue
        c = carrefours[np.argmin(np.linalg.norm(carrefours - centre, axis=1))]
        if np.linalg.norm(c - centre) > 30.0:
            continue
        h_ = u if float(np.dot(c - centre, u)) > 0 else -u          # vers le carrefour
        droite = np.array((-h_[1], h_[0]))                          # repère d'Unreal : à droite de celui qui arrive
        demi_ch = t.type.chaussee / 2
        s = axes[k].project(Point(*centre))
        a, b = axes[k].interpolate(max(0.0, s - 1.0)), axes[k].interpolate(min(axes[k].length, s + 1.0))
        axe = unite((b.x - a.x, b.y - a.y))
        pa = axes[k].interpolate(s)
        milieu = np.array((pa.x, pa.y)) - h_ * 2.75
        if t.type.sens_unique:
            if float(np.dot(h_, axe)) < 0:
                continue
            m, longueur = milieu, 2 * demi_ch - 0.7
        else:
            m, longueur = milieu + droite * (0.15 + demi_ch - 0.35) / 2, demi_ch - 0.5
        h = chaussee.hauteur(m, hz - 0.02)
        if h is None or any(chaussee.hauteur(m + droite * e, h) is None for e in (-longueur / 2, longueur / 2)):
            bilan["arret_hors_chaussee"] += 1
            continue
        poses["Arret"].append(pose(m[0], m[1], h + 0.022, lacet(droite), longueur))

    # les grilles d'avaloir, tous les 22 m au pied des bordures, hors des passages
    segments = [LineString((np.round(a, 2), np.round(b, 2))) for a, b, *_ in bords]
    lignes = sh.get_parts(sh.line_merge(sh.multilinestrings(segments)))
    centres = STRtree([Point(*z[0]) for z in zebras])
    posees = []
    for ligne in lignes:
        d = 7.0
        while d < ligne.length - 2.0:
            p, q = ligne.interpolate(d - 0.3), ligne.interpolate(d + 0.3)
            d += PAS_GRILLE_M
            m = np.array(((p.x + q.x) / 2, (p.y + q.y) / 2))
            i = int(arbre_bords.nearest(Point(*m)))
            _, _, z, vers, bas = bords[i]
            le_long = unite((q.x - p.x, q.y - p.y))
            g = m - vers * 0.19
            h = chaussee.hauteur(g, bas)
            if h is None or len(centres.query(Point(*m).buffer(7.0), "intersects")) or any(math.dist(g, o) < 6.0 for o in posees):
                continue
            posees.append(g)
            poses["Grille"].append(pose(g[0], g[1], h + 0.001, lacet(le_long)))

    # des plaques d'égout en plus là où il n'y en a pas (même pièce que celles de la ville)
    deja = []
    with open(ROOT / "Saved/Claude/TM3/blender/details.csv", newline="", encoding="utf-8") as f:
        deja = [Point(float(l["x_m"]), float(l["y_m"])) for l in csv.DictReader(f) if l["type"] == "PLAQUE"]
    arbre_deja = STRtree(deja)
    for k, t in enumerate(qui):
        if t.type.nom not in ROUTES_VILLE:
            continue
        d, cote = 11.0, 1
        while d < axes[k].length - 6.0:
            p, q = axes[k].interpolate(d - 0.5), axes[k].interpolate(d + 0.5)
            u = unite((q.x - p.x, q.y - p.y))
            m = np.array(((p.x + q.x) / 2, (p.y + q.y) / 2)) + np.array((-u[1], u[0])) * cote * min(2.0, t.type.chaussee * 0.22)
            d, cote = d + PAS_PLAQUE_M, -cote
            h = chaussee.hauteur(m)
            if h is None or len(arbre_deja.query(Point(*m).buffer(12.0), "intersects")) or len(centres.query(Point(*m).buffer(4.0), "intersects")):
                continue
            poses["Plaque"].append(pose(m[0], m[1], h + 0.008, lacet(u)))
    bilan.update({k: len(v) for k, v in poses.items()})
    (D / "poses.json").write_text(json.dumps(poses), encoding="utf-8")
    print(dict(bilan))


main()
