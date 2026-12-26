"""Le sol de la ville neuve, construit dans Blender (fiche TASKS/TM3-ville-neuve.md, TM3d tâche 1).

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/sol.py -- [--sans-export]

Un seul découpage exact du plan en triangles (mathutils.geometry.delaunay_2d_cdt) : chaque triangle sait dans quelles formes il
est (chaussées, trottoirs, terre-pleins, lit du fleuve, lac, mer, plage, quartiers, tranchées du tunnel) ; il en tire sa classe
(et sa hauteur) et sa matière. Les marches naissent seules entre deux classes de hauteurs différentes (bordures, murs de quai,
berges, digue). Deux couches : le sol (qui continue sous les ponts) et les tabliers (ponts, voie rapide au-dessus de la tranchée).

Écrit : Saved/Claude/TM3/blender/sol.blend, sol/VN_Sol_XY.fbx (une tuile de 550 m par fichier : sol, tabliers, eau), sol.json
(bilan), ilots.json (les îlots bâtissables, pour batiments.py).
Repère et matières : commun.py.
"""
import bisect
import csv
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commun as C  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Vector  # noqa: E402
from mathutils.geometry import delaunay_2d_cdt  # noqa: E402

import formes as F  # noqa: E402
import plan as P  # noqa: E402

TUILE_M = P.TUILE_SOL_M
GRILLE_M = 10.0                 # points des fonds d'eau et de la plage
PAS_ROUTE_M = 2.5               # points sous les routes en pente (relevé du 05/11 : 6 cm sur la pente du bord nord)
GRILLE_RELIEF_M = 5.0           # points du relief (relevé du 05/11 : à 10 m, le pied des montagnes du bord s'écartait de 9 cm)
EPS = 1e-3
H_TROTTOIR = 0.12
H_TERRE_PLEIN = 0.15
H_TABLIER = 1.5                 # épaisseur des tabliers
H_GARDE_CORPS = 1.1
EP_GARDE_CORPS = 0.3
JUPE_M = 40.0                   # bord de la carte : jupe vers le bas (jamais vue d'en dedans)
COIN_MIN_DEG = 25.0             # un coin de l'union des chaussées plus vif que ça est arrondi
COIN_MAX_TANGENTE_M = 40.0
RAYON_BORDURE = {"AUTOROUTE": 30.0, "BOULEVARD": 15.0, "AVENUE": 12.0, "QUAI_HAUT": 10.0, "RUE": 9.0, "PETITE_RUE": 6.0, "RUELLE": 4.0,
                 "ROUTE": 12.0, "LACET": 8.0, "PISTE": 8.0}
ROUTES_DE_CAMPAGNE = None       # les types de route à bordure_m = 0 (TypesRoutes.csv) : accotements à niveau
URBAINS = {"CENTRE", "RESIDENTIEL", "AFFAIRES", "COMMERCES", "PORT", "CITE", "VILLAS", "VILLAGE", "ACTIVITES"}
# 13/11 soir (photo de la banque du chef : « toujours sur de l'herbe » ; images du créateur : centre pavé, arbres en fosse) :
# le sol des îlots du centre est dallé ; les jardins restent au résidentiel, aux villas et au village
MATIERE_ILOT = {"CENTRE": "VN_Dalle", "RESIDENTIEL": "VN_Jardin", "AFFAIRES": "VN_Dalle_Grise", "COMMERCES": "VN_Parking",
                "PORT": "VN_Beton_Industriel", "ACTIVITES": "VN_Beton_Industriel", "CITE": "VN_Herbe_Ville",
                "VILLAS": "VN_Jardin", "VILLAGE": "VN_Jardin"}
MATIERE_NATURE = {"FORET": "VN_Sol_Foret", "PARC": "VN_Herbe_Parc", "PLAGE": "VN_Sable"}
CHAMPS = ["VN_Champ_Ble", "VN_Champ_Lavande", "VN_Champ_Colza", "VN_Champ_Vigne", "VN_Champ_Vert"]   # tour 22 : lavande et vigne
PENTE_ROCHE = 0.55              # terrain plus raide : roche
BANDE_TALUS_M = 70.0            # sauf dans cette bande le long du bord de la carte (talus boisé, TM3g)
BANDE_FORET_M = 230.0           # (avant le 12/11) ; depuis l'étape 1 : le terrain libre hors de la zone de jeu est une forêt
BARRAGES = {"BARRAGE"}          # tronçons qui retiennent le lac : en amont, l'eau est au niveau du lac
EXT_FLEUVE_M = 65.0             # le lit remonte jusqu'au lac
HAUTEUR_TUNNEL = {"AUTOROUTE": 6.5}
HAUTEUR_TUNNEL_DEFAUT = 5.0
DALLE_TUNNEL = 1.2              # tube couvert si la terre au-dessus de la chaussée dépasse hauteur + dalle
TROTTOIR_TUNNEL_M = 1.0
PLAGE_LARGEUR_M = 60.0
Z_PLAGE_HAUT = 0.0              # haut de la plage, à niveau (relecture du 05/11 : une digue de 4 m en faisait un piège)
Z_PLAGE_BAS = -6.4
PENTE_MER = 0.06
FOND_MER_MAX = 14.0

# hauteurs : groupes de sommets qui partagent leur hauteur (et leurs sommets)
G_RELIEF, G_TROTTOIR, G_TP, G_PLAGE, G_QUAI, G_FLEUVE, G_ETANG, G_LAC, G_MER = range(9)


# ---------------------------------------------------------------- géométrie (repère du plan, sens direct = aire positive)

def aire(pts):
    return 0.5 * sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(pts, pts[1:] + pts[:1]))


def nettoyer(pts):
    sortie = []
    for p in pts:
        if not sortie or math.hypot(p[0] - sortie[-1][0], p[1] - sortie[-1][1]) > 0.01:
            sortie.append((float(p[0]), float(p[1])))
    if len(sortie) > 2 and math.hypot(sortie[0][0] - sortie[-1][0], sortie[0][1] - sortie[-1][1]) <= 0.01:
        sortie.pop()
    return sortie


def decaler_var(pts, ds):
    return [P.decaler(pts[max(0, i - 1):i + 2], ds[i])[min(i, 1)] for i in range(len(pts))]


def ellipse(centre, ns, eo, n=72):
    return [(centre[0] + ns * math.cos(2 * math.pi * k / n), centre[1] + eo * math.sin(2 * math.pi * k / n)) for k in range(n)]


def relief_np(plan, x, y):
    """La même hauteur que plan.Relief.hauteur, pour des tableaux de points."""
    z = np.zeros_like(x, dtype=np.float64)
    for f in plan.relief.formes:
        t = f["type"]
        if t == "COLLINE":
            cx, cy = P.lire_points(f["centre"])[0]
            r = np.hypot(x - cx, y - cy)
            rayon = P.nombre(f, "rayon_m")
            z += np.where(r < rayon, P.nombre(f, "hauteur_m") * 0.5 * (1 + np.cos(np.pi * np.minimum(r, rayon) / rayon)), 0.0)
        elif t == "TALUS":
            cotes = [c for c in (f.get("cotes") or "N|S|E|O").split("|") if c]
            bords = {"N": P.X_MAX - x, "S": x - P.X_MIN, "E": P.Y_MAX - y, "O": y - P.Y_MIN}
            bord = np.minimum.reduce([bords[c] for c in cotes]) if len(cotes) > 1 else bords[cotes[0]]
            largeur = P.nombre(f, "rayon_m")
            z += np.where(bord < largeur, P.nombre(f, "hauteur_m") * (1 - np.minimum(bord, largeur) / largeur) ** 2, 0.0) \
                * _loin_de_la_mer(plan, x, y)
    return z


def _loin_de_la_mer(plan, x, y):
    """La même chose que plan.Relief.loin_de_la_mer, pour des tableaux de points."""
    if not plan.relief.mers:
        return np.ones_like(x, dtype=np.float64)
    xy = np.column_stack([x, y])
    d = np.full(len(xy), np.inf)
    for m, _ in plan.relief.mers:
        segs = np.array([(a, b) for a, b in zip(m, m[1:] + m[:1])], dtype=np.float64)
        dm = dist_segments(xy, segs)
        dm[dans_poly_np(xy, m)] = 0.0
        d = np.minimum(d, dm)
    a, l = P.Relief.TALUS_MER_M
    t = np.clip((d - a) / l, 0.0, 1.0)
    return t * t * (3 - 2 * t)


def dist_segments(xy, segs):
    """Distance de chaque point (N, 2) au plus proche des segments (M, 2, 2)."""
    if len(segs) == 0:
        return np.full(len(xy), np.inf)
    a, b = segs[:, 0], segs[:, 1]
    ab = b - a
    l2 = (ab ** 2).sum(1) + 1e-12
    sortie = np.empty(len(xy))
    for k in range(0, len(xy), 4000):
        p = xy[k:k + 4000][:, None, :]
        t = np.clip(((p - a) * ab).sum(2) / l2, 0, 1)
        q = a + t[..., None] * ab
        sortie[k:k + 4000] = np.sqrt(((p - q) ** 2).sum(2)).min(1)
    return sortie


def dans_poly_np(xy, poly):
    x, y = xy[:, 0], xy[:, 1]
    dedans = np.zeros(len(xy), dtype=bool)
    px = np.array([p[0] for p in poly])
    py = np.array([p[1] for p in poly])
    j = len(poly) - 1
    for i in range(len(poly)):
        coupe = ((py[i] > y) != (py[j] > y))
        with np.errstate(divide="ignore", invalid="ignore"):
            xc = (px[j] - px[i]) * (y - py[i]) / (py[j] - py[i]) + px[i]
        dedans ^= coupe & (x < xc)
        j = i
    return dedans


def projeter(t, p):
    """(abscisse, hauteur de la chaussée, direction) du point le plus proche sur l'axe du tronçon t."""
    meilleur = (float("inf"), 0, 0.0)
    for i in range(len(t.points) - 1):
        d, _, u = P.distance_segment(p, t.points[i], t.points[i + 1])
        if d < meilleur[0]:
            meilleur = (d, i, u)
    _, i, u = meilleur
    s = t.s[i] + u * (t.s[i + 1] - t.s[i])
    z = t.z[i] + u * (t.z[i + 1] - t.z[i])
    a, b = t.points[i], t.points[i + 1]
    n = math.hypot(b[0] - a[0], b[1] - a[1]) or 1.0
    return s, z, ((b[0] - a[0]) / n, (b[1] - a[1]) / n)


def hauteur_tunnel(t):
    return HAUTEUR_TUNNEL.get(t.type.nom, HAUTEUR_TUNNEL_DEFAUT)


# ---------------------------------------------------------------- découpage exact

COTE_MAX_M = 6.0        # aucun bord de forme plus long : sinon un long triangle traverse la pente (relevé du 05/11 : 16 cm)


def _densifier_ferme(pts):
    if len(pts) < 3:
        return pts
    sortie = []
    for a, b in zip(pts, pts[1:] + pts[:1]):
        sortie.append(a)
        n = int(math.hypot(b[0] - a[0], b[1] - a[1]) // COTE_MAX_M)
        for k in range(1, n + 1):
            t = k / (n + 1)
            sortie.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
    return sortie


def cdt(polys, aretes=(), points=()):
    """Triangule ; rend (sommets (N, 2), triangles [(a, b, c)] en sens direct, formes d'origine par triangle, arêtes d'origine)."""
    verts, faces, edges, decalages = [], [], [], []
    rang = 0
    for poly in polys:
        pts = _densifier_ferme(nettoyer(poly))
        if len(pts) < 3:
            pts = [(0.0, 0.0)] * 3          # forme vide gardée pour garder les numéros (aucun triangle dedans)
        elif aire(pts) < 0:
            pts = pts[::-1]
        base = len(verts)
        verts += [Vector(p) for p in pts]
        faces.append(list(range(base, base + len(pts))))
        decalages.append(rang)
        rang += len(pts)
    for a, b in aretes:
        base = len(verts)
        verts += [Vector(a), Vector(b)]
        edges.append((base, base + 1))
    verts += [Vector(p) for p in points]
    v, e, f, _, oe, of = delaunay_2d_cdt(verts, edges, faces, 0, EPS, True)
    xy = np.array([(p.x, p.y) for p in v], dtype=np.float64)
    tris, origines = [], []
    for face, o in zip(f, of):
        if len(face) != 3:
            raise RuntimeError("le découpage a rendu une face qui n'est pas un triangle")
        a, b, c = face
        if (xy[b, 0] - xy[a, 0]) * (xy[c, 1] - xy[a, 1]) - (xy[b, 1] - xy[a, 1]) * (xy[c, 0] - xy[a, 0]) < 0:
            a, b = b, a
        tris.append((a, b, c))
        origines.append(list(o))
    cdt.refaites = verifier_appartenance(polys, xy, tris, origines)
    # arête du découpage -> formes d'origine (les arêtes des faces sont numérotées après les arêtes données)
    ar = {}
    for (a, b), o in zip(e, oe):
        faces_o = []
        for k in o:
            k -= len(edges)
            if k >= 0:
                faces_o.append(bisect.bisect_right(decalages, k) - 1)
        ar[(min(a, b), max(a, b))] = faces_o
    return xy, tris, origines, ar


def verifier_appartenance(polys, xy, tris, origines, tolerance=0.02):
    """Le découpage peut « fuir » : une forme dont le bord est mal fermé (points presque confondus) se retrouve dans des
    triangles hors d'elle. Pour chaque forme, l'aire des triangles qui la citent est comparée à son aire ; si elles diffèrent, ses
    triangles sont refaits par le test du point dans le polygone (centre de chaque triangle de sa boîte). Rend le nombre de formes
    refaites."""
    n = len(polys)
    aires_t = np.abs((xy[[b for _, b, _ in tris], 0] - xy[[a for a, _, _ in tris], 0]) *
                     (xy[[c for _, _, c in tris], 1] - xy[[a for a, _, _ in tris], 1]) -
                     (xy[[b for _, b, _ in tris], 1] - xy[[a for a, _, _ in tris], 1]) *
                     (xy[[c for _, _, c in tris], 0] - xy[[a for a, _, _ in tris], 0])) / 2
    somme = np.zeros(n)
    for k, o in enumerate(origines):
        for f in o:
            somme[f] += aires_t[k]
    centres = np.array([((xy[a] + xy[b] + xy[c]) / 3) for a, b, c in tris])
    refaites = 0
    for f in range(n):
        pts = nettoyer(polys[f])
        if len(pts) < 3:
            continue
        vraie = abs(aire(pts))
        if abs(somme[f] - vraie) <= tolerance * vraie + 1.0:
            continue
        refaites += 1
        xs, ys = [p[0] for p in pts], [p[1] for p in pts]
        boite = np.where((centres[:, 0] >= min(xs)) & (centres[:, 0] <= max(xs)) &
                         (centres[:, 1] >= min(ys)) & (centres[:, 1] <= max(ys)))[0]
        dedans = set(boite[dans_poly_np(centres[boite], pts)].tolist()) if len(boite) else set()
        for k, o in enumerate(origines):
            if f in o and k not in dedans:
                o.remove(f)
        for k in dedans:
            if f not in origines[k]:
                origines[k].append(f)
    return refaites


def boucles_de_bord(xy, tris, dedans):
    """Les bords de la région des triangles « dedans » : boucles de sommets, la région à gauche (sens direct)."""
    orientees = {}
    for k, (a, b, c) in enumerate(tris):
        for p, q in ((a, b), (b, c), (c, a)):
            orientees[(p, q)] = k
    suivant = {}
    for (p, q), k in orientees.items():
        if dedans[k] and not ((q, p) in orientees and dedans[orientees[(q, p)]]):
            suivant.setdefault(p, []).append(q)
    boucles = []
    while suivant:
        depart = next(iter(suivant))
        boucle = [depart]
        p = depart
        while True:
            qs = suivant.get(p)
            if not qs:
                break
            q = qs.pop()
            if not qs:
                del suivant[p]
            if q == depart:
                break
            boucle.append(q)
            p = q
        if len(boucle) >= 3:
            boucles.append(boucle)
    return boucles


# ---------------------------------------------------------------- coins arrondis des carrefours

def _point_le_long(pts, s, d):
    """Point à l'abscisse d (bornée) d'une ligne de points pts d'abscisses s."""
    d = max(s[0], min(s[-1], d))
    i = max(1, bisect.bisect_left(s, d))
    i = min(i, len(s) - 1)
    u = (d - s[i - 1]) / ((s[i] - s[i - 1]) or 1.0)
    return (pts[i - 1][0] + (pts[i][0] - pts[i - 1][0]) * u, pts[i - 1][1] + (pts[i][1] - pts[i - 1][1]) * u)


def arrondis(plan, rubans_ch, types_ch):
    """Les morceaux qui arrondissent les coins rentrants de l'union des chaussées : [polygone]. rubans_ch : polygones des
    chaussées ; types_ch : le type de route de chacun."""
    xy, tris, origines, ar = cdt(rubans_ch)
    dedans = [bool(o) for o in origines]
    morceaux = []
    for boucle in boucles_de_bord(xy, tris, dedans):
        n = len(boucle)
        pts = [tuple(xy[i]) for i in boucle]
        # rayon de chaque arête du bord (le plus petit des types de route dont elle vient)
        rayons = []
        for i in range(n):
            a, b = boucle[i], boucle[(i + 1) % n]
            fs = ar.get((min(a, b), max(a, b)), [])
            rayons.append(min([RAYON_BORDURE.get(types_ch[f], 10.0) for f in fs] or [10.0]))
        tour = pts + pts[:1]
        s = P.longueurs(tour)
        total = s[-1]
        if total < 5:
            continue

        def le_long(d):
            return _point_le_long(tour, s, d % total)

        coins = []
        for i in range(n):
            avant, apres = le_long(s[i] - 2.5), le_long(s[i] + 2.5)
            d1 = (pts[i][0] - avant[0], pts[i][1] - avant[1])
            d2 = (apres[0] - pts[i][0], apres[1] - pts[i][1])
            ang = math.degrees(math.atan2(d1[0] * d2[1] - d1[1] * d2[0], d1[0] * d2[0] + d1[1] * d2[1]))
            if ang < -COIN_MIN_DEG:                  # la chaussée est à gauche : un coin rentrant tourne à droite
                coins.append((i, -ang))
        # un coin par grappe (les points à moins de 3 m l'un de l'autre)
        gardes = []
        for i, ang in coins:
            if gardes and s[i] - s[gardes[-1][0]] < 3.0:
                if ang > gardes[-1][1]:
                    gardes[-1] = (i, ang)
                continue
            gardes.append((i, ang))
        if len(gardes) > 1 and total - s[gardes[-1][0]] + s[gardes[0][0]] < 3.0:
            gardes.pop()
        for k, (i, ang) in enumerate(gardes):
            r = min(rayons[(i - 1) % n], rayons[i])
            L = r * math.tan(math.radians(min(ang, 150.0)) / 2)
            ecart_avant = (s[i] - s[gardes[k - 1][0]]) % total if len(gardes) > 1 else total
            ecart_apres = (s[gardes[(k + 1) % len(gardes)][0]] - s[i]) % total if len(gardes) > 1 else total
            L = min(L, 0.45 * ecart_avant, 0.45 * ecart_apres, COIN_MAX_TANGENTE_M)
            if L < 0.5:
                continue
            a, c, b = le_long(s[i] - L), pts[i], le_long(s[i] + L)
            # le coin, ses deux points de tangence et la courbe (dans le triangle a-c-b : le polygone est toujours simple)
            courbe = [((1 - u) ** 2 * a[0] + 2 * u * (1 - u) * c[0] + u * u * b[0],
                       (1 - u) ** 2 * a[1] + 2 * u * (1 - u) * c[1] + u * u * b[1]) for u in (k2 / 10 for k2 in range(9, 0, -1))]
            # 26/12 : le long d'une rue courbe, la corde a-c ou c-b laissait entre elle et la chaussée une lamelle de trottoir : une
            # bordure dressée en pleine rue (4,9 km dans la ville D). Le morceau suit donc le vrai bord et mord de 30 cm sur la chaussée
            sur = [(-L, a)] + sorted((((s[j] - s[i] + total / 2) % total) - total / 2, pts[j]) for j in range(n)
                                     if 0.01 < abs(((s[j] - s[i] + total / 2) % total) - total / 2) < L - 0.01) + [(0.0, c), (L, b)]
            sur = [q for _, q in sorted(sur)]
            mord = []
            for j, q in enumerate(sur):
                u0, u1 = sur[max(j - 1, 0)], sur[min(j + 1, len(sur) - 1)]
                dx, dy = u1[0] - u0[0], u1[1] - u0[1]
                nd = math.hypot(dx, dy) or 1.0
                mord.append((q[0] - dy / nd * 0.3, q[1] + dx / nd * 0.3))      # la chaussée est à gauche du bord
            morceau = mord + [b] + courbe + [a]
            if abs(aire(morceau)) > 0.5:
                dedans_rue = (mord[0], mord[len(mord) // 2], mord[-1])
                proches = {t for t, poly in zip(types_ch, rubans_ch) if any(P.dans_polygone(q, poly) for q in dedans_rue)}
                morceaux.append((morceau, any(plan.types[t].revetement == "paves" for t in proches)))
    return morceaux


# ---------------------------------------------------------------- les formes du plan

class Formes:
    """Toutes les formes du découpage : polys[k], cat[k] (nom de la sorte), info[k]."""

    def __init__(self):
        self.polys, self.cat, self.info = [], [], []

    def ajouter(self, poly, cat, info=None):
        self.polys.append(poly)
        self.cat.append(cat)
        self.info.append(info)


CHAUSSEES = []            # les contours des chaussées du dernier découpage (bateaux)
BATEAU_LONG_M = 1.4       # longueur de la pente


def bateaux():
    """26/12 : les sorties de véhicules où le trottoir s'abaisse au niveau de la rue : la cour du commissariat (batiments.cour_commissariat).
    Rend [(origine, vers la rue, le long)] ; 30 m le long. Avant : sept plaques inclinées, bancales dès que le bord était courbe."""
    chemin, sortie = os.path.join(P.DATA, "Batiments_VilleNeuve.csv"), []
    if os.path.exists(chemin):
        for l in csv.DictReader(open(chemin, encoding="utf-8-sig")):
            if l["lieu"].startswith("COMMISSARIAT"):
                a, dp, dl = math.radians(float(l["lacet_deg"])), float(l["profondeur_m"]) / 2, float(l["longueur_m"]) / 2
                fx, fy = math.cos(a), math.sin(a)
                sx, sy = fy, -fx
                sortie.append(((float(l["x_m"]) + fx * dp + sx * dl, float(l["y_m"]) + fy * dp + sy * dl), (fx, fy), (sx, sy)))
    return sortie


def abaisser(xy, haut):
    """Hauteur du trottoir au-dessus du relief : 0 au bord de la chaussée devant une sortie de véhicules, pleine à BATEAU_LONG_M."""
    segs = None
    for (ox, oy), f, s_ in bateaux():
        n = (xy[:, 0] - ox) * f[0] + (xy[:, 1] - oy) * f[1]
        t = (xy[:, 0] - ox) * s_[0] + (xy[:, 1] - oy) * s_[1]
        ids = np.where((n > -1.0) & (n < 16.0) & (t > 0.5) & (t < 29.5))[0]
        if not len(ids):
            continue
        if segs is None:
            segs = np.array([(a, b) for poly in CHAUSSEES for a, b in zip(poly, poly[1:] + poly[:1])], dtype=np.float64)
        proches = segs[(np.hypot(segs[:, 0, 0] - ox, segs[:, 0, 1] - oy) < 80.0)]
        d = dist_segments(xy[ids], proches)
        cotes = np.minimum(t[ids] - 0.5, 29.5 - t[ids]) / 1.2                 # les deux joues, en pente douce
        k = np.clip(np.maximum(d / BATEAU_LONG_M, 1.0 - np.clip(cotes, 0.0, 1.0)), 0.0, 1.0)
        haut[ids] = np.minimum(haut[ids], H_TROTTOIR * k)
    return haut


PARVIS_M = 2.6            # trottoir devant et autour d'un immeuble à boutiques posé dans l'herbe


def parvis(plan):
    """26/12 (tour de la ville rue par rue) : des boutiques donnaient sur la pelouse d'un square ou sur un bas-côté de terre. Un trottoir
    entoure ces immeubles, jusqu'à la chaussée d'une route sans trottoir. Lu dans Batiments_VilleNeuve.csv (la ville posée) : absent, rien."""
    chemin = os.path.join(P.DATA, "Batiments_VilleNeuve.csv")
    if not os.path.exists(chemin):
        return []
    routes = [t for t in plan.troncons if t.niveau == "SOL"]
    sortie = []
    for l in csv.DictReader(open(chemin, encoding="utf-8-sig")):
        if not l["style"].startswith(("CENTRE", "COMMERCES", "SUPERETTE")):
            continue
        x, y, a = float(l["x_m"]), float(l["y_m"]), math.radians(float(l["lacet_deg"]))
        dp, dl = float(l["profondeur_m"]) / 2, float(l["longueur_m"]) / 2
        cx, sx = math.cos(a), math.sin(a)

        def au_sol(u, v):
            return (x + cx * u - sx * v, y + sx * u + cx * v)
        # chaque face va jusqu'au trottoir de sa rue si elle est proche (14 m devant, 8 m sur les côtés), sinon 2,6 m
        ext = []
        for u, v, portee in ((dp, 0.0, 14.0), (-dp, 0.0, 8.0), (0.0, dl, 8.0), (0.0, -dl, 8.0)):
            face = au_sol(u, v)
            recul = min((P.distance_segment(face, p, q)[0] - (t.type.chaussee if t.type.bordure <= 0 else t.type.largeur) / 2
                         for t in routes for p, q in zip(t.points, t.points[1:])), default=99.0)
            ext.append(max(PARVIS_M, recul + 0.6) if recul < portee else PARVIS_M)
        av, ar_, pl, mo = ext
        tour = [au_sol(-dp - ar_, -dl - mo), au_sol(dp + av, -dl - mo), au_sol(dp + av, dl + pl), au_sol(-dp - ar_, dl + pl)]
        # partout : dans un îlot dallé, le parvis ne change rien (classer ne remplace que l'herbe et la terre)
        sortie.append(tour)
    return sortie


def formes_du_plan(plan):
    if not hasattr(plan, "carrefours"):
        plan.analyser()
    fo = Formes()
    au_sol = [t for t in plan.troncons if t.niveau in ("SOL", "PONT")]
    # un ruban dépasse ses bouts d'1 m (formes.DEPASSEMENT_RUBAN_M), sauf au bout qui touche un tunnel : il mordrait sur la
    # tranchée et y ferait un bout de tablier (relevé du 05/11 : marche de 20 cm à l'entrée du tunnel)
    bouts_tunnel = [p for t in plan.troncons if t.niveau == "TUNNEL" for p in (t.points[0], t.points[-1])]

    def rubans(t, largeur):
        if t.boucle:
            return F.rubans_troncon(t, largeur)
        pts = F.prolonger(t.points, F.DEPASSEMENT_RUBAN_M)
        if any(P.dist(t.points[0], b) < 0.5 for b in bouts_tunnel):
            pts = pts[1:]
        if any(P.dist(t.points[-1], b) < 0.5 for b in bouts_tunnel):
            pts = pts[:-1]
        return [F.ruban(pts, largeur)]

    # chaussées (et leurs coins arrondis), emprises, terre-pleins
    rubans_ch, types_ch = [], []
    for t in au_sol:
        for r in rubans(t, t.type.chaussee):
            fo.ajouter(r, "CH", t)
            rubans_ch.append(r)
            types_ch.append(t.type.nom)
    C.note(f"chaussées : {len(rubans_ch)} rubans")
    for m, paves in arrondis(plan, rubans_ch, types_ch):
        fo.ajouter(m, "ARRONDI", paves)         # un coin de ruelle pavée est pavé (avant : un éclat d'asphalte dans les pavés)
    CHAUSSEES[:] = [p for p, k in zip(fo.polys, fo.cat) if k in ("CH", "ARRONDI")]
    C.note(f"coins arrondis : {fo.cat.count('ARRONDI')}")
    for t in au_sol:
        for r in rubans(t, t.type.largeur):
            fo.ajouter(r, "EM", t)
    for t in au_sol:
        if t.type.terre_plein <= 0:
            continue
        zones = F.zones_carrefours(plan, F.MARGE_TERRE_PLEIN_M, F.LOIN_CARREFOUR_TERRE_PLEIN_M, sauf=t.nom)
        tous = 0.0 if t.type.nom == "AUTOROUTE" else F.TROUEE_TOUS_M
        for r in F.morceaux_terre_plein(t.points, t.type.terre_plein, zones, trouee_tous_m=tous):
            fo.ajouter(r, "TP", t)
    # le fleuve (remonté jusqu'au lac), ses bras et son île
    fl = plan.fleuve
    lig = fl.ligne
    u = (lig[0][0] - lig[1][0], lig[0][1] - lig[1][1])
    nu = math.hypot(*u) or 1.0
    ext = [(lig[0][0] + u[0] / nu * EXT_FLEUVE_M, lig[0][1] + u[1] / nu * EXT_FLEUVE_M)] + list(lig)
    s_ext = [v - EXT_FLEUVE_M for v in P.longueurs(ext)]
    iles = [fl.ile(v) for v in s_ext]
    demi = [fl.eau / 2 + fl.quai + i / 2 for i in iles]
    fo.ajouter(decaler_var(ext, demi) + list(reversed(decaler_var(ext, [-d for d in demi]))), "LIT")
    for cote in (1, -1):
        dehors = decaler_var(ext, [cote * (i / 2 + fl.eau / 2) for i in iles])
        dedans = decaler_var(ext, [cote * i / 2 for i in iles])
        fo.ajouter(dehors + list(reversed(dedans)), "BRAS")
    avec_ile = [k for k, i in enumerate(iles) if i > 0]
    if avec_ile:                                    # un fleuve peut ne pas avoir d'île
        k0, k1 = max(0, avec_ile[0] - 1), min(len(ext) - 1, avec_ile[-1] + 1)
        morceau = ext[k0:k1 + 1]
        di = iles[k0:k1 + 1]
        fo.ajouter(decaler_var(morceau, [i / 2 for i in di]) + list(reversed(decaler_var(morceau, [-i / 2 for i in di]))), "ILE")
    for c, ns, eo, _ in plan.relief.lacs():
        fo.ajouter(ellipse(c, ns, eo), "LAC")
    for m, _ in plan.relief.mers:
        fo.ajouter(m, "MER")
    for k, q in enumerate(plan.quartiers):
        fo.ajouter(q["poly"], "Q", k)
    for poly in parvis(plan):
        fo.ajouter(poly, "PARVIS")
    # tranchées : les parties des tunnels trop peu couvertes
    tranchees = []
    for t in plan.troncons:
        if t.niveau != "TUNNEL":
            continue
        h = hauteur_tunnel(t)
        ouvert = [plan.relief.hauteur(p) - z < h + DALLE_TUNNEL for p, z in zip(t.points, t.z)]
        i = 0
        while i < len(ouvert):
            if not ouvert[i]:
                i += 1
                continue
            j = i
            while j + 1 < len(ouvert) and ouvert[j + 1]:
                j += 1
            if j > i:
                info = {"t": t, "i0": i, "i1": j, "portail_debut": i > 0, "portail_fin": j < len(ouvert) - 1,
                        "largeur": t.type.chaussee + 2 * TROTTOIR_TUNNEL_M}
                fo.ajouter(F.ruban(t.points[i:j + 1], info["largeur"]), "TR", info)
                tranchees.append(info)
            i = j + 1
    fo.ajouter(list(P.RECTANGLE), "CARTE")
    # le barrage : son axe partage l'eau du lac de celle du fleuve
    aretes = []
    for t in plan.troncons:
        if t.nom in BARRAGES:
            aretes += list(zip(t.points, t.points[1:]))
    return fo, aretes, tranchees


def points_du_relief(plan, fo):
    """Points isolés du découpage : tous les GRILLE_RELIEF_M là où le relief monte (et 2 cases autour : sinon un long triangle relie
    le plat au pied d'une colline), tous les GRILLE_M dans l'eau (fonds) et la plage."""
    sortie = []
    g_x = np.arange(P.X_MIN + GRILLE_RELIEF_M / 2, P.X_MAX, GRILLE_RELIEF_M)
    g_y = np.arange(P.Y_MIN + GRILLE_RELIEF_M / 2, P.Y_MAX, GRILLE_RELIEF_M)
    gx, gy = np.meshgrid(g_x, g_y, indexing="ij")
    xy = np.column_stack([gx.ravel(), gy.ravel()])
    z = relief_np(plan, xy[:, 0], xy[:, 1])
    garde = (z > 0.02).reshape(len(g_x), len(g_y))
    for _ in range(4):
        garde = garde | np.roll(garde, 1, 0) | np.roll(garde, -1, 0) | np.roll(garde, 1, 1) | np.roll(garde, -1, 1)
    sortie += [tuple(p) for p in xy[garde.ravel()]]
    # sous les routes en pente : des lignes de points tous les PAS_ROUTE_M, parallèles à l'axe (la chaussée suit le relief au cm)
    for t in plan.troncons:
        if t.niveau not in ("SOL", "PONT"):
            continue
        ligne = P.densifier(t.points, PAS_ROUTE_M)
        a = np.array(ligne)
        if not (relief_np(plan, a[:, 0], a[:, 1]) > 0.02).any():
            continue
        demi = t.type.chaussee / 2
        for k in range(1, int(demi // PAS_ROUTE_M) + 1):
            for cote in (1, -1):
                for q in P.decaler(ligne, cote * (k * PAS_ROUTE_M - 0.3)):
                    sortie.append(q)
        sortie += ligne
    gx, gy = np.meshgrid(np.arange(P.X_MIN + GRILLE_M / 2, P.X_MAX, GRILLE_M), np.arange(P.Y_MIN + GRILLE_M / 2, P.Y_MAX, GRILLE_M),
                         indexing="ij")
    xy = np.column_stack([gx.ravel(), gy.ravel()])
    garde = np.zeros(len(xy), dtype=bool)
    for poly, cat in zip(fo.polys, fo.cat):
        if cat in ("LIT", "LAC", "MER"):
            garde |= dans_poly_np(xy, poly)
    for q in plan.quartiers:
        if q["type"] == "PLAGE":
            garde |= dans_poly_np(xy, q["poly"])
    sortie += [tuple(p) for p in xy[garde]]
    for (ox, oy), f, s_ in bateaux():            # assez de points pour la pente
        sortie += [(ox + f[0] * n + s_[0] * t, oy + f[1] * n + s_[1] * t) for n in np.arange(0.3, 14.0, 0.7) for t in np.arange(0.5, 29.6, 0.7)]
    return sortie


# ---------------------------------------------------------------- classes des triangles

class Sol:
    """Le résultat du découpage : sommets, triangles, et pour chaque triangle sa classe au sol (ou None : trou de tranchée) et
    au tablier (ou None)."""


def campagne(plan):
    """Les types de route sans bordure (bordure_m = 0 dans TypesRoutes.csv) : accotements à niveau, aucun trottoir surélevé."""
    return {n for n, ty in plan.types.items() if ty.bordure <= 0}


def classer(plan, fo, xy, tris, origines, tranchees):
    quart = plan.quartiers
    routes_de_campagne = campagne(plan)
    barrages = [t for t in plan.troncons if t.nom in BARRAGES]
    # les routes qui prolongent un tunnel bout à bout : leur ruban mord un peu sur la tranchée (petite cassure au raccord) ;
    # là, c'est la tranchée qui gagne (sinon un bout de tablier et son garde-corps barrent la route : relevé du 05/11)
    raccordes = {}
    for tun in plan.troncons:
        if tun.niveau == "TUNNEL":
            raccordes[tun.nom] = {t.nom for t in plan.troncons if t is not tun and any(
                P.dist(a, b) < 0.5 for a in (t.points[0], t.points[-1]) for b in (tun.points[0], tun.points[-1]))}
    sol_g, sol_m, tab_g, tab_m, trou = [], [], [], [], []
    tri_tranchee = []
    for k, (a, b, c) in enumerate(tris):
        cats = {}
        for o in origines[k]:
            cats.setdefault(fo.cat[o], []).append(o)
        if "CARTE" not in cats:
            sol_g.append(None); sol_m.append(None); tab_g.append(None); tab_m.append(None); tri_tranchee.append(None)
            continue
        centre = ((xy[a, 0] + xy[b, 0] + xy[c, 0]) / 3, (xy[a, 1] + xy[b, 1] + xy[c, 1]) / 3)
        q = quart[min(fo.info[o] for o in cats["Q"])] if "Q" in cats else None      # le premier de Quartiers.csv gagne
        qtype = q["type"] if q else None
        lit = "LIT" in cats and "ILE" not in cats
        sur_eau = "MER" in cats or "LAC" in cats or lit
        tranchee = "TR" in cats
        tri_tranchee.append(fo.info[cats["TR"][0]] if tranchee else None)
        route = "CH" in cats or "ARRONDI" in cats or "EM" in cats or "TP" in cats

        def classe_route():
            if "CH" in cats or "ARRONDI" in cats:
                revs = {fo.info[o].type.revetement for o in cats.get("CH", [])}
                if not revs and any(fo.info[o] for o in cats["ARRONDI"]):
                    return G_RELIEF, "VN_Paves"
                if "asphalte" in revs or not revs:
                    return G_RELIEF, "VN_Asphalte"
                return G_RELIEF, ("VN_Paves" if "paves" in revs else "VN_Terre")
            if "TP" in cats:
                autoroute = any(fo.info[o].type.nom == "AUTOROUTE" for o in cats["TP"])
                return G_TP, ("VN_Beton_Sol" if autoroute else "VN_Herbe_Ville")
            types = {fo.info[o].type.nom for o in cats["EM"]}
            if types - routes_de_campagne:
                return G_TROTTOIR, "VN_Trottoir"
            return G_RELIEF, ("VN_Asphalte" if sur_eau or tranchee else "VN_Terre")

        # au sol
        if "MER" in cats:
            g, m = G_MER, "VN_Fond_Mer"
        elif "LAC" in cats:
            g, m = G_LAC, "VN_Vase"
        elif lit:
            amont = any(_cote_lac(t, centre) for t in barrages)
            if amont:
                g, m = G_ETANG, "VN_Vase"
            elif "BRAS" in cats:
                g, m = G_FLEUVE, "VN_Vase"
            else:
                g, m = G_QUAI, "VN_Pierre_Quai"
        elif tranchee:
            g, m = None, None
        elif route:
            g, m = classe_route()
        elif qtype == "PLAGE":
            g, m = G_PLAGE, "VN_Sable"
        elif qtype in URBAINS:
            g, m = G_TROTTOIR, MATIERE_ILOT[qtype]
        elif qtype == "CHAMPS":
            g, m = G_RELIEF, CHAMPS[int(P.nombre(q, "graine")) % len(CHAMPS)]
        else:
            g, m = G_RELIEF, MATIERE_NATURE.get(qtype, "VN_Herbe")
        if "PARVIS" in cats and "CH" not in cats and "ARRONDI" not in cats and m in ("VN_Terre", "VN_Herbe", "VN_Herbe_Parc", "VN_Sol_Foret"):
            g, m = G_TROTTOIR, "VN_Trottoir"
        sol_g.append(g)
        sol_m.append(m)
        if tranchee and route and not sur_eau:
            tun = fo.info[cats["TR"][0]]["t"].nom
            noms = {fo.info[o].nom for cle in ("CH", "EM", "TP") for o in cats.get(cle, [])}
            if noms and noms <= raccordes.get(tun, set()):
                route = False                       # le prolongement du tunnel : pas un pont au-dessus de la tranchée
        if (sur_eau or tranchee) and route:
            tg, tm = classe_route()
        else:
            tg, tm = None, None
        tab_g.append(tg)
        tab_m.append(tm)
    return sol_g, sol_m, tab_g, tab_m, tri_tranchee


def _cote_lac(t, p):
    """Vrai si le point est du côté du lac de l'arc du barrage (le lac est au centre de l'arc)."""
    l = _LIGNES_BARRAGE.get(t.nom)
    if l is None or l.get("forme") not in ("ARC", "ELLIPSE"):
        return False
    (cx, cy), ns, eo = P.lire_points(l["centre"])[0], P.nombre(l, "demi_ns_m"), P.nombre(l, "demi_eo_m")
    return ((p[0] - cx) / ns) ** 2 + ((p[1] - cy) / eo) ** 2 < 1.0


_LIGNES_BARRAGE = {}


# ---------------------------------------------------------------- hauteurs

def hauteurs(plan, xy):
    """Hauteur de chaque sommet pour chaque groupe : tableau (9, N)."""
    x, y = xy[:, 0], xy[:, 1]
    r = relief_np(plan, x, y)
    fl = plan.fleuve
    cotes = []
    for m, _ in plan.relief.mers:
        for a, b in zip(m, m[1:] + m[:1]):
            if not P.sur_bord_sol(a, b):
                cotes.append((a, b))
    dc = dist_segments(xy, np.array(cotes, dtype=np.float64)) if cotes else np.full(len(xy), 1e9)
    plage = Z_PLAGE_BAS + (Z_PLAGE_HAUT - Z_PLAGE_BAS) * _lisse(np.clip(dc / PLAGE_LARGEUR_M, 0, 1))
    mer = Z_PLAGE_BAS - np.minimum(FOND_MER_MAX, PENTE_MER * dc)
    lac = np.full(len(xy), -3.0)
    for (cx, cy), ns, eo, z_eau in plan.relief.lacs():
        q = np.clip(((x - cx) / ns) ** 2 + ((y - cy) / eo) ** 2, 0, 1)
        lac = np.minimum(lac, z_eau - 0.3 - 5.0 * (1 - q))
    z_lac = plan.relief.lacs()[0][3] if plan.relief.lacs() else -1.0
    sortie = np.zeros((9, len(xy)))
    sortie[G_RELIEF] = r
    sortie[G_TROTTOIR] = r + abaisser(xy, np.full(len(xy), H_TROTTOIR))
    sortie[G_TP] = r + H_TERRE_PLEIN
    sortie[G_PLAGE] = plage
    sortie[G_QUAI] = fl.z_quai
    sortie[G_FLEUVE] = fl.z_eau - 3.0
    sortie[G_ETANG] = z_lac - 2.5
    sortie[G_LAC] = lac
    sortie[G_MER] = mer
    return sortie


def _lisse(t):
    return t * t * (3 - 2 * t)


# ---------------------------------------------------------------- maillages

class Morceau:
    """Les faces d'une couche, rangées par tuile."""

    def __init__(self):
        self.tuiles = {}

    def face(self, pts, matiere, uv=None, couleur=None):
        """pts : sommets (x, y, z) du plan, en sens direct vu du côté visible ; uv : (u, v) par sommet (sinon x, y en mètres) ;
        couleur : (r, g, b) linéaire de la face (sinon blanc), multipliée par la texture."""
        cx = sum(p[0] for p in pts) / len(pts)
        cy = sum(p[1] for p in pts) / len(pts)
        nx, ny = P.TUILES_SOL
        i = min(nx - 1, max(0, int((cx - P.X_MIN) // TUILE_M)))
        j = min(ny - 1, max(0, int((cy - P.Y_MIN) // TUILE_M)))
        t = self.tuiles.setdefault((i, j), {"sommets": {}, "liste": [], "faces": [], "mats": [], "vues": set(), "uv": [],
                                            "couleurs": []})
        idx = []
        for p in pts:
            cle = (round(p[0], 3), round(p[1], 3), round(p[2], 3))
            if cle not in t["sommets"]:
                t["sommets"][cle] = len(t["liste"])
                t["liste"].append(cle)
            idx.append(t["sommets"][cle])
        if len(set(idx)) < len(idx):
            garde = [k for k, v in enumerate(idx) if v not in idx[:k]]
            idx = [idx[k] for k in garde]
            uv = [uv[k] for k in garde] if uv else None
            pts = [pts[k] for k in garde]
        if len(idx) < 3:
            return
        cle_face = tuple(sorted(idx))
        if cle_face in t["vues"]:
            return                          # deux fois la même face (Blender la refuserait)
        t["vues"].add(cle_face)
        t["faces"].append(idx)
        t["mats"].append(matiere)
        t["uv"].append(uv if uv else [(p[0], p[1]) for p in pts])
        t["couleurs"].append(couleur or (1.0, 1.0, 1.0))


def _normale_vers(a, b, c, cible):
    """Vrai si la face (a, b, c) regarde vers le point cible (x, y)."""
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    nx, ny = uy * vz - uz * vy, uz * vx - ux * vz
    mx, my = (a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3
    return nx * (cible[0] - mx) + ny * (cible[1] - my) > 0


EAU_LARGE = (0.24, 0.30, 0.52)     # multiplie le turquoise de VN_Eau : bleu profond au large (tour 22 : moins indigo, « taches violettes »)
EAU_FLEUVE = (0.42, 0.40, 0.46)    # tour 21 : le fleuve et les canaux vert-de-gris profond (juges : « canaux moins bleu roi »)
_COTE = {}


def _teinte_mer(plan, pa, pb, pc):
    """Turquoise à moins de 15 m du rivage, bleu profond au-delà de 90 m (juges du 06/11 : « dégradé turquoise près du bord »)."""
    if id(plan) not in _COTE:
        segs = []
        for m, _ in plan.relief.mers:
            for a, b in zip(m, m[1:] + m[:1]):
                if not P.sur_bord_sol(a, b):
                    segs.append((a, b))
        _COTE[id(plan)] = segs
    c = ((pa[0] + pb[0] + pc[0]) / 3, (pa[1] + pb[1] + pc[1]) / 3)
    dc = min(P.distance_segment(c, a, b)[0] for a, b in _COTE[id(plan)]) if _COTE[id(plan)] else 1e9
    t = min(1.0, max(0.0, (dc - 8.0) / 110.0))            # dégradé large : pas de marches sur les grands triangles
    t = t * t * (3 - 2 * t)
    return tuple(1.0 + (e - 1.0) * t for e in EAU_LARGE)


def mur(morceau, a, b, za_haut, zb_haut, za_bas, zb_bas, vers, matiere):
    """Un mur vertical sur l'arête ab, du bas au haut, qui regarde vers le point `vers`."""
    p = [(a[0], a[1], za_haut), (b[0], b[1], zb_haut), (b[0], b[1], zb_bas), (a[0], a[1], za_bas)]
    # TM3g (comparaison du 05/11 : murs rayés) : u le long du mur (l'axe principal, pour que deux morceaux se suivent), v = z
    axe = 0 if abs(b[0] - a[0]) >= abs(b[1] - a[1]) else 1
    uv = [(a[axe], za_haut), (b[axe], zb_haut), (b[axe], zb_bas), (a[axe], za_bas)]
    if not _normale_vers(p[0], p[1], p[2], vers):
        p, uv = p[::-1], uv[::-1]
    morceau.face(p, matiere, uv=uv)


LAMELLE_M = 0.08          # un triangle de trottoir plus mince que cela, pris entre deux bouts de chaussée, n'existe pas


def absorber_lamelles(xy, tris, sol_g, sol_m):
    """Les triangles très minces d'une classe, coincés entre deux triangles d'une autre, prennent la classe des voisins (26/12)."""
    voisins = {}
    for k, (a, b, c) in enumerate(tris):
        for p, q in ((a, b), (b, c), (c, a)):
            voisins.setdefault((min(p, q), max(p, q)), []).append(k)
    minces = []
    for k, t in enumerate(tris):
        cotes = sorted(((math.hypot(xy[p, 0] - xy[q, 0], xy[p, 1] - xy[q, 1]), min(p, q), max(p, q))
                        for p, q in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0]))), reverse=True)
        surface = abs((xy[t[1], 0] - xy[t[0], 0]) * (xy[t[2], 1] - xy[t[0], 1]) - (xy[t[1], 1] - xy[t[0], 1]) * (xy[t[2], 0] - xy[t[0], 0]))
        if cotes[0][0] > 0 and surface / cotes[0][0] < LAMELLE_M:
            minces.append((k, [e[1:] for e in cotes[:2]]))
    n = 0
    for _ in range(6):
        change = 0
        for k, bords in minces:
            if sol_g[k] != G_TROTTOIR:
                continue
            autres = [next((v for v in voisins[e] if v != k), None) for e in bords]
            if None in autres or any(sol_g[v] != G_RELIEF for v in autres):
                continue
            sol_g[k], sol_m[k] = sol_g[autres[0]], sol_m[autres[0]]
            change += 1
        n += change
        if not change:
            break
    return n


def route_uv(fo, origines_k, pts):
    """TG1 (26/12) : la chaussée connaît sa rue. u : distance signée à l'axe [m] ; v : demi-largeur de la chaussée [m], 0 à un carrefour ou
    un arrondi (plusieurs rues). La matière du bitume en tire traces de roulement et caniveau (Tools/graphismes/sols_textures.py)."""
    rues = [fo.info[o] for o in origines_k if fo.cat[o] == "CH"]
    if len(rues) != 1:
        return [(0.0, 0.0)] * 3
    t, uv = rues[0], []
    for p in pts:
        k = min(range(len(t.points)), key=lambda i: (t.points[i][0] - p[0]) ** 2 + (t.points[i][1] - p[1]) ** 2)
        mieux = (1e9, 0.0)
        for i in (k - 1, k):
            if 0 <= i < len(t.points) - 1:
                a, b = t.points[i], t.points[i + 1]
                dx, dy = b[0] - a[0], b[1] - a[1]
                n = math.hypot(dx, dy) or 1.0
                f = max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / (n * n)))
                d = math.hypot(p[0] - a[0] - dx * f, p[1] - a[1] - dy * f)
                mieux = min(mieux, (d, ((p[1] - a[1]) * dx - (p[0] - a[0]) * dy) / n))
        uv.append((round(mieux[1], 3), t.type.chaussee / 2))
    return uv


def batir(plan, fo, aretes_barrage, tranchees):
    C.note("points du relief")
    pts_relief = points_du_relief(plan, fo)
    C.note(f"découpage : {len(fo.polys)} formes, {len(pts_relief)} points du relief")
    xy, tris, origines, _ = cdt(fo.polys, aretes_barrage, pts_relief)
    C.note(f"découpage fait : {len(xy)} sommets, {len(tris)} triangles ; formes refaites (fuite du découpage) : {cdt.refaites}")
    sol_g, sol_m, tab_g, tab_m, tri_tr = classer(plan, fo, xy, tris, origines, tranchees)
    C.note(f"lamelles absorbées : {absorber_lamelles(xy, tris, sol_g, sol_m)}")
    H = hauteurs(plan, xy)
    C.note("classes et hauteurs faites")
    sol, tab, eau = Morceau(), Morceau(), Morceau()
    # pente : roche sur le terrain raide
    for k, (a, b, c) in enumerate(tris):
        g = sol_g[k]
        if g is None:
            continue
        pa, pb, pc = [(xy[i, 0], xy[i, 1], H[g, i]) for i in (a, b, c)]
        m = sol_m[k]
        if g == G_RELIEF and m == "VN_Herbe" and \
                not P.dans_polygone(((pa[0] + pb[0] + pc[0]) / 3, (pa[1] + pb[1] + pc[1]) / 3), P.CONTOUR):
            m = "VN_Sol_Foret"                  # TM3g : bande boisée au bord (étape 1 : tout ce qui est hors de la zone de jeu)
        if g == G_RELIEF and m in ("VN_Herbe", "VN_Sol_Foret"):
            ux, uy, uz = pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2]
            vx, vy, vz = pc[0] - pa[0], pc[1] - pa[1], pc[2] - pa[2]
            nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
            if nz > 0 and math.hypot(nx, ny) / nz > PENTE_ROCHE:
                # TM3g : le talus du bord de la carte est le pied boisé des montagnes du décor, pas un rempart de roche
                bord = min(P.bord_sol(pa[0], pa[1]), P.bord_sol(pb[0], pb[1]))
                m = "VN_Sol_Foret" if bord < BANDE_TALUS_M else "VN_Roche"
        sol.face([pa, pb, pc], m, uv=route_uv(fo, origines[k], (pa, pb, pc)) if m == "VN_Asphalte" else None)
        z_mer = plan.relief.mers[0][1] if plan.relief.mers else plan.fleuve.z_eau
        if g == G_FLEUVE:
            eau.face([(p[0], p[1], plan.fleuve.z_eau) for p in (pa, pb, pc)], "VN_Eau", couleur=EAU_FLEUVE)
        elif g == G_MER or (g == G_PLAGE and min(pa[2], pb[2], pc[2]) < z_mer + 0.05):
            eau.face([(p[0], p[1], z_mer) for p in (pa, pb, pc)], "VN_Eau", couleur=_teinte_mer(plan, pa, pb, pc))
        elif g in (G_ETANG, G_LAC):
            z_lac = plan.relief.lacs()[0][3] if plan.relief.lacs() else -1.0
            eau.face([(p[0], p[1], z_lac) for p in (pa, pb, pc)], "VN_Eau_Lac")
    for k, (a, b, c) in enumerate(tris):
        g = tab_g[k]
        if g is None:
            continue
        pa, pb, pc = [(xy[i, 0], xy[i, 1], H[g, i]) for i in (a, b, c)]
        tab.face([pa, pb, pc], tab_m[k], uv=route_uv(fo, origines[k], (pa, pb, pc)) if tab_m[k] == "VN_Asphalte" else None)
        tab.face([(p[0], p[1], p[2] - H_TABLIER) for p in (pa, pc, pb)], "VN_Beton")
    # arêtes : marches, murs, jupes, tabliers
    voisins = {}
    for k, (a, b, c) in enumerate(tris):
        for p, q in ((a, b), (b, c), (c, a)):
            voisins.setdefault((min(p, q), max(p, q)), []).append(k)
    bilan = {"fentes": 0, "murs": 0, "jupes": 0, "parois_tranchee": 0, "tetes_tunnel": 0, "rives_tablier": 0, "garde_corps_m": 0.0}

    def centre(k):
        a, b, c = tris[k]
        return ((xy[a, 0] + xy[b, 0] + xy[c, 0]) / 3, (xy[a, 1] + xy[b, 1] + xy[c, 1]) / 3)

    for (p, q), ks in voisins.items():
        A, B = (xy[p, 0], xy[p, 1]), (xy[q, 0], xy[q, 1])
        dans = [k for k in ks if sol_g[k] is not None]
        sur_bord = P.sur_bord_sol(A, B, 0.01)
        hors_carte = [k for k in ks if sol_g[k] is None and tri_tr[k] is None]
        # --- le sol
        if len(dans) == 2 and sol_g[dans[0]] != sol_g[dans[1]]:
            g1, g2 = sol_g[dans[0]], sol_g[dans[1]]
            za1, zb1, za2, zb2 = H[g1, p], H[g1, q], H[g2, p], H[g2, q]
            if max(abs(za1 - za2), abs(zb1 - zb2)) > 0.005:
                haut, bas = (dans[0], dans[1]) if za1 + zb1 > za2 + zb2 else (dans[1], dans[0])
                gh, gb = sol_g[haut], sol_g[bas]
                eau_ou_quai = {gh, gb} & {G_QUAI, G_FLEUVE, G_ETANG, G_LAC, G_MER, G_PLAGE}
                _mur_croise(sol, A, B, H[gh, p], H[gh, q], H[gb, p], H[gb, q], centre(bas), centre(haut),
                            "VN_Pierre_Quai" if eau_ou_quai else "VN_Bordure")
                bilan["murs"] += 1
        elif len(dans) == 1:
            k = dans[0]
            g = sol_g[k]
            za, zb = H[g, p], H[g, q]
            dehors = _miroir(centre(k), A, B)
            trous = [kk for kk in ks if kk != k and tri_tr[kk] is not None]
            if sur_bord or (hors_carte and not trous):
                mur(sol, A, B, za, zb, za - JUPE_M, zb - JUPE_M, dehors, "VN_Roche")
                bilan["jupes"] += 1
            elif trous:
                info = tri_tr[trous[0]]
                t = info["t"]
                m = ((A[0] + B[0]) / 2, (A[1] + B[1]) / 2)
                s, _, direction = projeter(t, m)
                ab = (B[0] - A[0], B[1] - A[1])
                nab = math.hypot(*ab) or 1.0
                travers = abs(ab[0] / nab * direction[0] + ab[1] / nab * direction[1]) < 0.5
                h = 0.0
                if travers and info["portail_debut"] and abs(s - t.s[info["i0"]]) < 2.0:
                    h = hauteur_tunnel(t)
                if travers and info["portail_fin"] and abs(s - t.s[info["i1"]]) < 2.0:
                    h = hauteur_tunnel(t)
                zfa, zfb = t.z_au_point(A, plan.relief), t.z_au_point(B, plan.relief)
                mur(sol, A, B, za, zb, zfa + h, zfb + h, dehors, "VN_Beton")
                bilan["tetes_tunnel" if h else "parois_tranchee"] += 1
            else:
                bilan["fentes"] += 1
        elif len(dans) == 0:
            pass
        # --- les tabliers
        sur_tab = [k for k in ks if tab_g[k] is not None]
        if len(sur_tab) == 2 and tab_g[sur_tab[0]] != tab_g[sur_tab[1]]:
            k1, k2 = sur_tab
            g1, g2 = tab_g[k1], tab_g[k2]
            haut, bas = (k1, k2) if H[g1, p] + H[g1, q] > H[g2, p] + H[g2, q] else (k2, k1)
            _mur_croise(tab, A, B, H[tab_g[haut], p], H[tab_g[haut], q], H[tab_g[bas], p], H[tab_g[bas], q],
                        centre(bas), centre(haut), "VN_Bordure")
        elif len(sur_tab) == 1:
            k = sur_tab[0]
            g = tab_g[k]
            za, zb = H[g, p], H[g, q]
            autres = [kk for kk in ks if kk != k]
            raccord = False
            for kk in autres:
                gs = sol_g[kk]
                if gs is not None and abs(H[gs, p] - za) < 0.02 and abs(H[gs, q] - zb) < 0.02:
                    raccord = True          # le pont rejoint la route au sol : rien à poser
            if not raccord:
                dehors = _miroir(centre(k), A, B)
                mur(tab, A, B, za, zb, za - H_TABLIER, zb - H_TABLIER, dehors, "VN_Beton")
                bilan["rives_tablier"] += 1
                # garde-corps : un muret de pierre claire (26/12 ; avant : une lame gris foncé), posé sur le bord
                ab = (B[0] - A[0], B[1] - A[1])
                nab = math.hypot(*ab) or 1.0
                cx, cy = centre(k)
                nx, ny = -ab[1] / nab, ab[0] / nab
                if nx * (cx - A[0]) + ny * (cy - A[1]) < 0:
                    nx, ny = -nx, -ny             # vers le tablier
                Ai = (A[0] + nx * EP_GARDE_CORPS, A[1] + ny * EP_GARDE_CORPS)
                Bi = (B[0] + nx * EP_GARDE_CORPS, B[1] + ny * EP_GARDE_CORPS)
                h = H_GARDE_CORPS
                mur(tab, A, B, za + h, zb + h, za, zb, dehors, "VN_Pierre_Quai")
                mur(tab, Ai, Bi, za + h, zb + h, za, zb, (cx, cy), "VN_Pierre_Quai")
                haut = [(A[0], A[1], za + h), (B[0], B[1], zb + h), (Bi[0], Bi[1], zb + h), (Ai[0], Ai[1], za + h)]
                if not _vers_haut(haut):
                    haut = haut[::-1]
                tab.face(haut, "VN_Pierre_Quai")
                bilan["garde_corps_m"] += nab
    C.note(f"arêtes faites : {bilan}")
    return xy, tris, origines, sol_g, sol_m, tab_g, tab_m, H, sol, tab, eau, bilan


def _vers_haut(pts):
    a, b, c = pts[0], pts[1], pts[2]
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]) > 0


def _miroir(c, a, b):
    """Le symétrique du point c par rapport à la droite ab (un point de l'autre côté de l'arête)."""
    dx, dy = b[0] - a[0], b[1] - a[1]
    n2 = dx * dx + dy * dy or 1.0
    t = ((c[0] - a[0]) * dx + (c[1] - a[1]) * dy) / n2
    px, py = a[0] + t * dx, a[1] + t * dy
    return (2 * px - c[0], 2 * py - c[1])


def _mur_croise(morceau, A, B, zah, zbh, zab, zbb, vers_bas, vers_haut, matiere):
    """Mur entre deux classes ; s'il change de côté le long de l'arête (le haut devient le bas), coupé en deux triangles."""
    da, db = zah - zab, zbh - zbb
    if da >= -0.005 and db >= -0.005:
        mur(morceau, A, B, zah, zbh, zab, zbb, vers_bas, matiere)
        return
    t = da / (da - db)
    M = (A[0] + (B[0] - A[0]) * t, A[1] + (B[1] - A[1]) * t)
    zm = zah + (zbh - zah) * t
    for p, zh, zl, vers in ((A, zah, zab, vers_bas if da > 0 else vers_haut), (B, zbh, zbb, vers_bas if db > 0 else vers_haut)):
        tri = [(p[0], p[1], max(zh, zl)), (M[0], M[1], zm), (p[0], p[1], min(zh, zl))]
        if not _normale_vers(tri[0], tri[1], tri[2], vers):
            tri = tri[::-1]
        morceau.face(tri, matiere)


class Localisateur:
    """Le triangle du sol sous un point (grille de cases de 20 m)."""

    def __init__(self, r, case=20.0):
        self.xy, self.tris, self.sol_m, self.tab_m = r["xy"], r["tris"], r["sol_m"], r.get("tab_m")
        self.case = case
        self.cases = {}
        for k, (a, b, c) in enumerate(self.tris):
            xs = (self.xy[a, 0], self.xy[b, 0], self.xy[c, 0])
            ys = (self.xy[a, 1], self.xy[b, 1], self.xy[c, 1])
            for i in range(int(min(xs) // case), int(max(xs) // case) + 1):
                for j in range(int(min(ys) // case), int(max(ys) // case) + 1):
                    self.cases.setdefault((i, j), []).append(k)

    def triangle(self, p):
        for k in self.cases.get((int(p[0] // self.case), int(p[1] // self.case)), ()):
            a, b, c = self.tris[k]
            A, B, C_ = self.xy[a], self.xy[b], self.xy[c]
            d1 = (p[0] - B[0]) * (A[1] - B[1]) - (A[0] - B[0]) * (p[1] - B[1])
            d2 = (p[0] - C_[0]) * (B[1] - C_[1]) - (B[0] - C_[0]) * (p[1] - C_[1])
            d3 = (p[0] - A[0]) * (C_[1] - A[1]) - (C_[0] - A[0]) * (p[1] - A[1])
            if not ((d1 < 0 or d2 < 0 or d3 < 0) and (d1 > 0 or d2 > 0 or d3 > 0)):
                return k
        return None

    def sur_chaussee(self, p):
        """Vrai si le point est sur une chaussée (sol ou tablier) ou hors du sol."""
        k = self.triangle(p)
        if k is None:
            return True
        roulants = ("VN_Asphalte", "VN_Paves", "VN_Terre", "VN_Beton_Sol")
        return self.sol_m[k] in roulants or (self.tab_m is not None and self.tab_m[k] in roulants)


# ---------------------------------------------------------------- îlots (pour les bâtiments)

def ilots(plan, xy, tris, sol_g, sol_m, fo, origines):
    """Les îlots bâtissables : triangles d'îlot urbain, regroupés par quartier, en polygones (bord extérieur et trous)."""
    sortie = []
    par_quartier = {}
    for k in range(len(tris)):
        if sol_g[k] == G_TROTTOIR and sol_m[k] in MATIERE_ILOT.values():
            qs = [fo.info[o] for o in origines[k] if fo.cat[o] == "Q"]
            if qs:
                par_quartier.setdefault(min(qs), set()).add(k)
    for qk, ks in par_quartier.items():
        dedans = [k in ks for k in range(len(tris))]
        for boucle in boucles_de_bord(xy, tris, dedans):
            pts = [(round(float(xy[i, 0]), 3), round(float(xy[i, 1]), 3)) for i in boucle]
            sortie.append({"quartier": plan.quartiers[qk]["Name"], "type": plan.quartiers[qk]["type"],
                           "aire": aire(pts), "points": pts})
    return sortie


# ---------------------------------------------------------------- tout

def construire(plan, exporter=True):
    global _LIGNES_BARRAGE
    _LIGNES_BARRAGE = {l["Name"]: l for l in plan.lignes_routes if l["Name"] in BARRAGES}
    fo, aretes, tranchees = formes_du_plan(plan)
    xy, tris, origines, sol_g, sol_m, tab_g, tab_m, H, sol, tab, eau, bilan = batir(plan, fo, aretes, tranchees)
    return {"formes": fo, "xy": xy, "tris": tris, "origines": origines, "sol_g": sol_g, "sol_m": sol_m, "tab_g": tab_g,
            "tab_m": tab_m, "H": H, "sol": sol, "tab": tab, "eau": eau, "bilan": bilan, "tranchees": tranchees}


def objets(r, coll):
    sortie = []
    for nom, morceau, lisse in (("VN_Sol", r["sol"], True), ("VN_Tablier", r["tab"], False), ("VN_Eau", r["eau"], False)):
        for (i, j), t in sorted(morceau.tuiles.items()):
            if not t["faces"]:
                continue
            noms = sorted(set(t["mats"]))
            rang = {n: k for k, n in enumerate(noms)}
            ob = C.maillage(f"{nom}_{i}{j}", t["liste"], t["faces"], [rang[m] for m in t["mats"]], noms, coll, lisse=lisse, uv=t["uv"], couleurs=t["couleurs"])
            sortie.append(ob)
    return sortie


def main():
    args = C.arguments()
    C.scene_vide()
    plan = P.Plan()
    plan.analyser()
    r = construire(plan)
    coll = C.collection("Sol")
    obs = objets(r, coll)
    nb_tri = sum(len(ob.data.polygons) for ob in obs)
    C.note(f"{len(obs)} objets, {nb_tri} faces")
    os.makedirs(C.SORTIE, exist_ok=True)
    il = ilots(plan, r["xy"], r["tris"], r["sol_g"], r["sol_m"], r["formes"], r["origines"])
    with open(os.path.join(C.SORTIE, "ilots.json"), "w", encoding="utf-8") as f:
        json.dump(il, f)
    bilan = dict(r["bilan"], objets=len(obs), faces=nb_tri, ilots=len(il),
                 tranchees=[{"troncon": i["t"].nom, "de_m": round(i["t"].s[i["i0"]]), "a_m": round(i["t"].s[i["i1"]])}
                            for i in r["tranchees"]])
    with open(os.path.join(C.SORTIE, "sol.json"), "w", encoding="utf-8") as f:
        json.dump(bilan, f, indent=1, ensure_ascii=False)
    C.enregistrer_blend(os.path.join(C.SORTIE, "sol.blend"))
    if "--sans-export" not in args:
        for ob in obs:
            C.exporter_fbx([ob], os.path.join(C.SORTIE, "sol", ob.name + ".fbx"))
    C.note(f"fini : {json.dumps(bilan, ensure_ascii=False)}")


if __name__ == "__main__":
    main()
