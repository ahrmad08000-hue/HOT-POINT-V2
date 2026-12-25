"""TM6. Calage hors ligne en mètres sur les triangles d'Unreal (numpy, shapely >= 2.1)."""

import csv
import json
import math
import re
import shutil
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
D = ROOT / "Saved/Claude/TM6"
DATA = ROOT / "Data/VilleNeuve"
sys.path.insert(0, str(D / "deps"))
import numpy as np
import shapely as sh
from shapely import Point, Polygon, STRtree


def rect(t, x0, y0, x1, y1):
    x, y, _, yaw, sx, sy, _ = t
    a = math.radians(yaw)
    c, s = math.cos(a), math.sin(a)
    return Polygon(
        [
            (x / 100 + c * u * sx - s * v * sy, y / 100 + s * u * sx + c * v * sy)
            for u, v in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))
        ]
    )


def xyz(t):
    return np.array(t[:3]) / 100


def elements(obj):
    for n, comps in sorted(obj.items()):
        for sm, lo, hi, count, poses in comps:
            yield n, sm, lo, hi, poses


class Terrain:
    def __init__(self, obj, sol):
        categories = defaultdict(list)
        for n, ss in sol.items():
            for m, v, tri in ss:
                if n.startswith("SM_VN_Batiments"):
                    continue
                t = np.array(v)[np.array(tri).reshape(-1, 3)] / 100
                categories[m[6:]].append(t)
        tri = {m: np.concatenate(ts) for m, ts in categories.items()}

        def faces(*noms):
            ts = np.concatenate([tri[m] for m in noms])
            return ts[np.abs(np.cross(ts[:, 1] - ts[:, 0], ts[:, 2] - ts[:, 0])[:, 2]) > 1e-6]

        self.rue = STRtree(sh.polygons(faces("Asphalte", "Paves")[:, :, :2]))
        self.ts = faces(
            "Trottoir", "Dalle", "Beton_Industriel", "Jardin", "Herbe_Parc", "Herbe", "Terre", "Sable", "Sol_Foret"
        )
        self.pieton = STRtree(sh.polygons(self.ts[:, :, :2]))
        self.trot = STRtree(sh.polygons(faces("Trottoir")[:, :, :2]))
        # Les triangles verticaux de la marche ont une seule arête haute.
        b = tri["Bordure"]
        b = b[(np.ptp(b[:, :, 2], axis=1) > 0.08)]
        lines = []
        for i, j in [(0, 1), (1, 2), (2, 0)]:
            p, q, r = b[:, i], b[:, j], b[:, 3 - i - j]
            mask = (np.linalg.norm(p[:, :2] - q[:, :2], axis=1) > 0.01) & (
                r[:, 2] < np.maximum(p[:, 2], q[:, 2]) - 0.06
            )
            lines.extend(b[mask][:, [i, j], :2])
        # Une bordure le long d'un jardin n'est pas le bord de la chaussée.
        ls = sh.linestrings(np.unique(np.round(lines, 5), axis=0))
        mid = sh.centroid(ls)
        self.bord = STRtree(ls[sh.distance(mid, self.rue.geometries[self.rue.nearest(mid)]) < 0.02])
        # Une bande de passage piéton fait 0,50 m sur 3 m.
        z = tri["Peinture"]
        lens = np.sort(np.linalg.norm(z[:, :, :2] - np.roll(z[:, :, :2], 1, axis=1), axis=2))
        zebra = z[(abs(lens[:, 0] - 0.5) < 0.015) & (abs(lens[:, 1] - 3) < 0.03)]
        self.zebra = STRtree(sh.polygons(zebra[:, :, :2]))
        self.fac = {sm[7:]: ts for n, sm, lo, hi, ts in elements(obj) if n == "VN_Fac_Kit"}
        self.toits = [rect(t, 0, -1, 1, 0) for t in self.fac["Toit_Dalle"]]
        self.bats = list(self.toits)
        self.portes = [
            rect(t, 0.65, -0.3, 2.35, 2.6)
            for sm, ts in self.fac.items()
            if sm.startswith(("RDC_Porte", "Pierre_Porte", "Pierre_Devanture_Porte"))
            for t in ts
        ]
        with open(DATA / "Batiments_VilleNeuve.csv", encoding="utf8") as f:
            for r in csv.DictReader(f):
                x, y, z, l, h, w = (
                    float(r[k]) for k in ("x_m", "y_m", "z_m", "lacet_deg", "profondeur_m", "longueur_m")
                )
                self.bats.append(rect([100 * x, 100 * y, 0, l, 1, 1, 1], -h / 2, -w / 2, h / 2, w / 2))
                self.portes.append(
                    rect(
                        [
                            100 * float(r["porte_x_m"]),
                            100 * float(r["porte_y_m"]),
                            0,
                            float(r["porte_lacet_deg"]),
                            1,
                            1,
                            1,
                        ],
                        -0.2,
                        -1.15,
                        3.8,
                        1.15,
                    )
                )
        self.bati = STRtree(self.bats)
        self.entree = STRtree(self.portes)

    def hauteur(self, p):
        for i in self.pieton.query(p, "intersects"):
            a, b, c = self.ts[i]
            n = np.cross(b - a, c - a)
            return a[2] - ((p.x - a[0]) * n[0] + (p.y - a[1]) * n[1]) / n[2]


def dist(tree, p):
    return tree.geometries[tree.nearest(p)].distance(p)


def caler_facades(g):
    import facades_kit as fk

    regles = {}
    axe = fk.RC.troncon(fk.RC.RUE)
    for r, a, b in fk.choisir():
        if fk.RC.borde(r, axe):
            continue
        x, y, _, _, w, _ = fk._rect(r)
        t = [x * 100, y * 100, 0, float(r["lacet_deg"]), 1, 1, 1]

        def libre(d, i, j, t=t, w=w):
            return dist(g.rue, rect(t, -w - d, i, w + d, j))

        if libre(0.9, a, b) >= 1.65:
            continue
        # Le nez des angles est en saillie. Rentrer la peau, puis raccourcir
        # seulement le côté du bâtiment qui mord sur un virage.
        dec = 0.27
        while libre(dec, a, b) < 0.46 and b - a > 6.25:
            if libre(dec, a, b - 0.2) > libre(dec, a + 0.2, b) + 1e-5:
                b -= 0.2
            elif libre(dec, a + 0.2, b) > libre(dec, a, b) + 1e-5:
                a += 0.2
            else:
                if libre(dec, a + 0.2, b - 0.2) <= libre(dec, a, b) + 1e-5 and libre(dec, a, b) > 0.005:
                    break
                a, b = a + 0.2, b - 0.2
        regles[r["Name"]] = a, b, dec
    print("Alignements", len(regles))
    pp, _ = fk.poses(implantations=regles)
    fac = {k: [[*p, yaw, *e] for p, yaw, e, data in rows] for k, rows in pp.items()}
    for k in ("Borne", "Lampadaire"):
        fac[k] = g.fac[k]
    # Limiter la saillie des auvents à la largeur réellement disponible.
    # Les vantaux voisins sont attachés au même dormant.
    bois = STRtree(sh.points(np.array(fac["Porte_Bois"])[:, :2] / 100))
    for t in fac["RDC_Porte"]:
        marge = dist(g.rue, rect(t, 0.25, 0, 2.75, 0.001))
        if marge >= 1.02:
            continue
        k = max(0.38, (marge - 0.07) / 0.95)
        t[5] = k
        for i in bois.query(rect(t, 0.65, -0.26, 2.35, -0.14), "intersects"):
            u = fac["Porte_Bois"][i]
            u[:2] = np.array(u[:2]) + vecteur(t[3] + 90) * 20 * (1 - k)
    # Couper les stores qui dépassent la bordure ou pénètrent le mur voisin.
    toits = [rect(t, 0, -1, 1, 0) for t in fac["Toit_Dalle"]]
    blocs = STRtree(toits)
    for i, t in enumerate(fac["Store"]):
        face = rect(t, 0.04, 0.05, 2.96, 1.28)
        if dist(g.rue, face) < 0.35 or len(blocs.query(face, "intersects")):
            fac["Store"][i] = None
    # Soubassement sous le nu des murs. Le seuil reste à la cote d'origine.
    socles = []
    for k in ("RDC_Plein", "RDC_Vitrine", "RDC_Porte", "RDC_Porte_Commerce"):
        for t in fac[k]:
            if t[2] <= 16:
                continue
            edge = rect(t, 0, 0, 3, 0.001)
            zs = [g.hauteur(Point(p)) for p in list(edge.exterior.coords)[:2]]
            gap = t[2] / 100 - min([z for z in zs if z is not None] or [t[2] / 100])
            if 0.055 < gap < 4:
                h = gap + 0.11
                socles.append([t[0], t[1], t[2] - h * 100, t[3], t[4], 1.0, h / 1.8])
    print("Socles", len(socles), "Stores retirés", fac["Store"].count(None))
    # Les pièces du kit d'origine portent huit valeurs de couleur.
    # Les deux familles de mobilier seront traitées avec le reste de la rue.
    fac["Pierre_Socle"].extend(socles)
    couleurs = {k: [v[3] for v in rows] for k, rows in pp.items()}
    couleurs["Pierre_Socle"].extend([couleurs["Pierre_Socle"][0]] * len(socles))
    # Lierre sur les pignons habités qui donnent sur une place.
    for i, t in enumerate(fac["RDC_Plein"]):
        if i % 3 or t[4] < 0.75:
            continue
        pan = rect(t, 0.15, 0.16, 2.85, 3.8)
        if dist(blocs, pan) < 0.05 or dist(g.rue, pan) < 0.1:
            continue
        if dist(g.trot, pan) > 0.05:
            continue
        origine = np.array(t[:2]) + vecteur(t[3]) * 40 + vecteur(t[3] + 90) * 10
        fac["Lierre"].append([*origine, t[2] + 55, t[3], 1.22, 1.0, 1.55])
        couleurs["Lierre"].append(couleurs["Lierre"][0])
    return fac, couleurs, regles


def recalculer_bati(g, fac):
    nb = len(g.toits)
    g.toits = [rect(t, 0, -1, 1, 0) for t in fac["Toit_Dalle"]]
    g.bati = STRtree(g.toits + g.bats[nb:])
    g.entree = STRtree(
        [
            rect(t, 0.55, -0.3, 2.45, 2.6)
            for sm, ts in fac.items()
            if sm.startswith(("RDC_Porte", "Pierre_Porte", "Pierre_Devanture_Porte"))
            for t in ts
        ]
        + g.portes[-(len(g.bats) - nb) :]
    )
    print("Emprises du kit sur chaussée", sum(dist(g.rue, p) < 0.01 for p in g.toits))


def vecteur(a):
    return np.array([math.cos(math.radians(a)), math.sin(math.radians(a))])


def angle(v):
    return math.degrees(math.atan2(v[1], v[0]))


def bordure(g, p):
    ligne = g.bord.geometries[g.bord.nearest(p)]
    q = ligne.interpolate(ligne.project(p))
    v = np.array([p.x - q.x, p.y - q.y])
    d = math.hypot(*v)
    return np.array([q.x, q.y]), v / max(0.0001, d), d


def forme(t, lo, hi):
    return rect(t, lo[0] / 100, lo[1] / 100, hi[0] / 100, hi[1] / 100)


class Reservations:
    """Réservation locale du volume au sol, y compris les modèles à pivot décentré."""

    def __init__(self):
        self.cases = defaultdict(list)

    def ajouter(self, p, fam, forme):
        self.cases[(int(p.x // 8), int(p.y // 8))].append((fam, p, forme))

    def libre(self, p, fam, forme):
        x, y = int(p.x // 8), int(p.y // 8)
        for a in range(x - 1, x + 2):
            for b in range(y - 1, y + 2):
                for autre, q, boite in self.cases.get((a, b), ()):
                    seuil = 0.42
                    if fam == autre == "arbre":
                        seuil = 3.8
                    if fam == "arbre" and autre == "lampe":
                        seuil = 2.8
                    if fam == autre == "lampe":
                        seuil = 8.0
                    dechets = ("poubelle_metal", "conteneur", "corbeille", "corbeille_moderne")
                    if fam in dechets and autre in dechets:
                        seuil = 7.0
                    if fam == "potelet":
                        seuil = 4.8 if autre == "potelet" else 1.15
                    if p.distance(q) < seuil or forme.distance(boite) < 0.22:
                        return False
        return True


def caler_objets(g, obj, fac):
    from plan import CONTOUR

    limite = Polygon(CONTOUR).buffer(4)
    sh.prepare(limite)
    occ = Reservations()
    edit = {}
    fosses = []
    csv_map = {}
    files = []
    for n, sm, lo, hi, ts in elements(obj):
        if sm in ("SM_FAC_Borne", "SM_FAC_Lampadaire"):
            genre = "kit_" + sm[7:].lower()
        elif n.startswith("VN_Arbre_Platane_pack"):
            genre = "platane"
        elif n.startswith("VN_Mob_"):
            genre = n[7:].lower().split("_v2")[0]
        else:
            continue
        if genre == "feu":
            for t in ts:
                p = Point(*xyz(t)[:2])
                occ.ajouter(p, "feu", p.buffer(0.36))
            continue
        if genre in ("lampadaire", "lampadaire_moderne", "kit_lampadaire", "lampadaire_double"):
            prio, fam = 1, "lampe"
        elif genre.startswith("panneau"):
            prio, fam = 2, "panneau"
        elif genre == "abribus":
            prio, fam = 3, "abri"
        elif genre == "platane":
            prio, fam = 4, "arbre"
        elif genre in ("banc", "banc_square", "terrasse", "jardiniere"):
            prio, fam = 5, genre
        elif genre in (
            "borne",
            "scooter",
            "corbeille",
            "corbeille_moderne",
            "conteneur",
            "poubelle_metal",
            "arceau_velo",
        ):
            prio, fam = 6, genre
        elif genre in ("potelet", "kit_borne"):
            prio, fam = 7, "potelet"
        else:
            continue
        files.append((prio, n, sm, genre, fam, lo, hi, ts))
    for _, n, sm, genre, fam, lo, hi, ts in sorted(files):
        kit = genre.startswith("kit_")
        ret = []
        for t in ts:
            arbre = fam == "arbre"
            x, y, z = xyz(t)
            p0 = Point(x, y)
            q, v, d = bordure(g, p0)
            along = np.array([-v[1], v[0]])
            trot = dist(g.trot, p0) < 0.01
            if fam == "arbre" and not limite.contains(p0):
                ret.append(t)
                continue
            if not trot and fam in ("arbre", "banc", "jardiniere") and dist(g.rue, p0) > 3.5:
                # Jardin ou promenade, y compris les bancs sur le sable.
                a = g.hauteur(p0)
                u = t.copy()
                if a is not None and abs(a - z) < 0.45:
                    u[2] = round(a * 100, 2)
                if not arbre:
                    csv_map[genre.upper(), round(x * 100), round(y * 100)] = u
                ret.append(u)
                occ.ajouter(p0, fam, p0.buffer(0.6))
                continue
            if genre == "lampadaire_double":
                # Sur les boulevards, déplacer le mât vers la rive la plus proche.
                # Son axe Y devient parallèle au trottoir.
                v = -v
                cible = 1.05
            elif arbre:
                # Même bande de service que l'éclairage, passage libre côté vitrines.
                cible = 1.42 if d < 4.2 else d
            elif fam == "potelet":
                cible = 0.48
            elif fam == "terrasse":
                cible = min(d, 3.55)
            else:
                cible = d
            essai = [(cible, 0)]
            if genre == "lampadaire_double":
                essai += [(cible, k) for k in (6, -6, 9, -9, 12, -12, 15, -15)]
            if fam != "potelet":
                pas = 1.6 if arbre or fam in ("abri", "terrasse") else 1.1
                essai += [(cible, k * pas) for k in (1, -1, 2, -2, 3, -3)]
                if not arbre and d < 6:
                    essai += [(a, k) for a in (1.05, 1.7, 2.45, 3.15) for k in (0, 1.6, -1.6)]
            choisi = None
            for ecart, shift in essai:
                xy = q + v * ecart + along * shift
                p = Point(xy)
                if dist(g.trot, p) > 0.005 or dist(g.rue, p) < 0.3:
                    continue
                sol = g.hauteur(p)
                if sol is None or abs(sol - z) > 1.5:
                    continue
                u = [round(xy[0] * 100, 1), round(xy[1] * 100, 1), round(sol * 100, 2), *t[3:]]
                if genre == "lampadaire_double":
                    u[3] = angle(v)
                if arbre:
                    marge = dist(g.bati, p)
                    if marge < 2.35 or abs(dist(g.rue, p) - ecart) > 0.28:
                        continue
                    rayon = max(abs(lo[0]), abs(lo[1]), hi[0], hi[1]) / 100
                    k = max(0.68, min(u[4], (marge + 0.45) / rayon))
                    u[4:] = [round(k, 3)] * 3
                    forme_obj = p.buffer(0.79)
                elif fam in ("potelet", "panneau", "lampe"):
                    forme_obj = p.buffer(0.24 if fam == "lampe" else 0.14)
                else:
                    forme_obj = forme(u, lo, hi)
                if dist(g.rue, forme_obj) < 0.14 or dist(g.bati, forme_obj) < 0.22:
                    continue
                if dist(g.entree, forme_obj) < 0.08 or dist(g.zebra, forme_obj) < (2.15 if arbre else 1.85):
                    continue
                if not occ.libre(p, fam, forme_obj):
                    continue
                if fam == "terrasse" and dist(g.rue, forme_obj) < 1.55:
                    continue
                if fam == "potelet" and abs(dist(g.rue, p) - cible) > 0.09:
                    continue
                if arbre and abs(sol - 0.12) < 0.001 and dist(g.rue, p) > 1.12:
                    fosses.append([*u[:3], angle(v)])
                choisi = u
                occ.ajouter(p, fam, forme_obj)
                break
            ret.append(choisi)
            if not kit and not arbre:
                csv_map[genre.upper(), round(x * 100), round(y * 100)] = choisi
        if kit:
            fac[sm[7:]] = ret
        else:
            edit[n] = ret
        print(n, sm, len(ts), "-", ret.count(None), "déplacés", sum(a != b and b is not None for a, b in zip(ts, ret)))
    return edit, fosses, csv_map


def halos(obj, edit):
    halo = "VN_Halo_Sol"
    ts = obj[halo][0][4]
    ret = ts.copy()
    pts = STRtree(sh.points(np.array(ts)[:, :2] / 100))
    for n, bras in [("VN_Mob_Lampadaire", 4.4), ("VN_Mob_Lampadaire_moderne", 1.4)]:
        for t, u in zip(obj[n][0][4], edit[n]):
            xy = xyz(t)[:2] + bras * vecteur(t[3] - (90 if bras == 1.4 else 0))
            i = pts.nearest(Point(xy))
            if pts.geometries[i].distance(Point(xy)) > 0.04:
                raise ValueError((n, t, xy))
            ret[i] = [*(xyz(u) * 100 + np.array(ts[i][:3]) - np.array(t[:3])), *ts[i][3:]] if u else None
    n = "VN_Mob_Lampadaire_double"
    for t, u in zip(obj[n][0][4], edit[n]):
        for sens in (-1, 1):
            ancien = xyz(t)[:2] + sens * 4.4 * vecteur(t[3] - 90)
            i = pts.nearest(Point(ancien))
            assert pts.geometries[i].distance(Point(ancien)) < 0.04
            if not u:                                       # 25/12 : lampadaire sans place dans la nouvelle ville : ses halos partent aussi
                ret[i] = None
                continue
            nouveau = xyz(u)[:2] + sens * 4.4 * vecteur(u[3] - 90)
            ret[i] = [*(nouveau * 100), u[2] + 3, u[3] - 90, 1, 1, 1]
    edit[halo] = ret


def mobilier(csv_map):
    lignes = []
    traites = {k[0] for k in csv_map}
    for l in (D / "original.csv").read_text(encoding="utf8").splitlines():
        c = l.split(",")
        if c[0] != "Name":
            key = c[1], round(float(c[2]) * 100), round(float(c[3]) * 100)
            if c[1] in traites and key not in csv_map:
                continue
            if key in csv_map:
                t = csv_map.pop(key)
                if not t:
                    continue
                for j in range(3):
                    if abs(float(c[j + 2]) * 100 - t[j]) > 0.001:
                        c[j + 2] = str(round(t[j] / 100, 4))
                if c[1] == "LAMPADAIRE_DOUBLE":
                    c[5] = str(round((t[3] - 90) % 360, 3))
                l = ",".join(c)
        lignes.append(l)
    assert not csv_map, list(csv_map)[:5]
    (D / "mobilier.csv").write_text("\n".join(lignes) + "\n", encoding="utf8", newline="\n")


def details(g, fosses):
    """Joints de rive et fosses en fonte, posés seulement sur les dalles planes."""
    groupes = defaultdict(list)
    for x, y, z, yaw in fosses:
        groupes["Terreau"].append([x, y, z - 0.7, yaw, 1.34, 1.34, 0.03])
        for signe in (-1, 1):
            for a in (yaw, yaw + 90):
                dx, dy = vecteur(a) * signe * 69
                groupes["Fonte"].append([x + dx, y + dy, z + 0.25, a, 0.07, 1.45, 0.036])
    # Axe X au long de la bordure, rive à 1 cm de la chaussée.
    vus = set()
    for ligne in g.bord.geometries:
        a, b = sorted(ligne.coords)
        cle = (tuple(round(v, 3) for v in a), tuple(round(v, 3) for v in b))
        if cle in vus or ligne.length < 0.23:
            continue
        vus.add(cle)
        ux, uy = (np.array(b) - a) / ligne.length
        centre = (np.array(a) + b) / 2
        for sens in (-1, 1):
            m = centre + np.array([-uy, ux]) * sens * 0.105
            p = Point(m)
            if dist(g.trot, p) > 0.001:
                continue
            h = g.hauteur(p)
            if h is None or abs(h - 0.12) > 0.0005:
                continue
            u = [*(m * 100), 10.3, angle((ux, uy)), ligne.length - 0.016, 0.19, 0.05]
            if dist(g.rue, rect(u, -0.495, -0.46, 0.495, 0.46)) < 0.001:
                continue
            groupes["Bordure"].append(u)
            break
    print({k: len(v) for k, v in groupes.items()})
    return groupes


def lister_acteurs(noms):
    # Le nom lisible de chaque acteur est stocké dans son paquet externe.
    paths = {}
    for f in (ROOT / "Content/__ExternalActors__/VilleNeuve/L_VilleNeuve").rglob("*.uasset"):
        labels = {m.decode("ascii") for m in re.findall(rb"VN_[A-Za-z0-9_]+", f.read_bytes())}
        for nom in noms.intersection(labels):
            if nom in paths:
                raise ValueError(nom)
            paths[nom] = f.relative_to(ROOT).as_posix()
    assert noms == set(paths), noms - set(paths)
    (D / "paths.json").write_text(json.dumps(paths, indent=2))


def preparer():
    obj = json.loads((D / "original.json").read_text())
    g = Terrain(obj, json.loads((D / "sol.json").read_text()))
    fac, couleurs, regles = caler_facades(g)
    recalculer_bati(g, fac)
    edit, fosses, csv_map = caler_objets(g, obj, fac)
    print("Fosses", len(fosses))
    halos(obj, edit)
    mobilier(csv_map)
    edit = {n: ts for n, ts in edit.items() if ts != obj[n][0][4]}
    lister_acteurs(set(edit) | {"VN_Fac_Kit", "VN_Arbres_et_mobilier"})
    (D / "poses.json").write_text(
        json.dumps(
            {
                "details": details(g, fosses),
                "edit": edit,
                "fac": fac,
                "couleurs": couleurs,
                "fosses": fosses,
                "regles": regles,
            }
        )
    )


if __name__ == "__main__":
    if "--initialiser" in sys.argv:
        if json.loads((D / "obj.json").read_text()).get("VN_Arbres_et_mobilier"):
            raise RuntimeError("Carte déjà traitée, utiliser controler_voirie.py")
        for src, nom in ((D / "obj.json", "original.json"), (DATA / "Mobilier_VilleNeuve.csv", "original.csv")):
            if (D / nom).exists():
                raise FileExistsError(nom)
            shutil.copyfile(src, D / nom)
    preparer()
