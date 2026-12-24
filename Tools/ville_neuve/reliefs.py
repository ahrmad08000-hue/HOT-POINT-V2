"""Façades en relief (13/11, consigne §13 avec S15 : « les façades restent plates sur la planche de style ») : corniches sous les
toits et bandeaux au-dessus des rez-de-chaussée, pris dans le pack City du créateur (kits de bâtiments MM00249-MM00257 : « Roof_Trim »),
posés le long de la façade côté rue de chaque immeuble de Data/VilleNeuve/Batiments_VilleNeuve.csv. Python pur : lu par construire.py
(étape « reliefs », une poignée de composants à instances) et par les essais.

Règles (budget de S15 : +1 ms de carte graphique, +50 appels de dessin, fin d'affichage 150 m) : la corniche porte une ombre (c'est
elle qui donne le relief au soleil, comme les immeubles haussmanniens de *The Division* ou de *Hitman* « Paris ») ; le bandeau n'en
porte pas. Repère d'un immeuble (comme batiments.noter_batiment) : n = lacet, vers la rue ; la façade passe par le centre + n x
profondeur / 2 ; elle mesure `longueur_m` le long de u (n tourné de +90°) ; haut du mur = z + rdc + (niveaux - 1) x étage.
"""
import csv
import math
import os

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
TABLE = os.path.join(RACINE, "Data", "VilleNeuve", "Batiments_VilleNeuve.csv")
B = "/Game/City/Assets/Buildings"
# boîte des maillages (cm) relevée par inspecter_corniches_1311.py : axe long, étendues (long, travers, hauteur) ; « avant » : signe
# du travers vers la rue (+1 : la moulure saille vers +travers)
MODULES = {
    # corniche sous le toit : 2 m x 48 cm de saillie x 81 cm, enduit gris (Nanite, 36 triangles) ; pivot au dos (x = 0, côté mur)
    "corniche": dict(chemin=f"{B}/MM00249-Building_02/SM_MM00249_Building_02_Roof_Trim_Tall", axe="y", mn=-200.0, mx=0.0,
                     cmn=0.0, cmx=48.0, zmn=0.0, zmx=81.0, avant=1, ombre=True),
    # bandeau au-dessus du rez-de-chaussée : moulure de 2 m x 11 cm x 23 cm, béton (Nanite, 36 triangles), sans ombre
    "bandeau": dict(chemin=f"{B}/MM00251-Building_04/SM_MM00251-Building_04_Roof_Trim", axe="y", mn=-200.0, mx=0.0,
                    cmn=0.0, cmx=11.0, zmn=0.0, zmx=23.0, avant=1, ombre=False),
}
MODULES["corniche_plate"] = dict(MODULES["bandeau"])        # toits plats des immeubles résidentiels : la même moulure, en haut
# hauteurs des étages par style (batiments.PROFILS) et reliefs posés
STYLES = {"CENTRE_ILOT_FERME": (4.5, 3.1, ("corniche", "bandeau")), "CENTRE": (4.5, 3.1, ("corniche", "bandeau")),
          "RESIDENTIEL": (3.2, 2.9, ("corniche_plate",))}
# zone : d'abord la rue témoin du centre (vue 18, 11 h 23) ; mesure A/B de S15 (12 h 05) : corniches et bandeaux ≈ 0 en carte
# graphique → toute la carte (None) ; TM3_RELIEFS="x,y,r" remet une zone
_ZONE_ENV = os.environ.get("TM3_RELIEFS", "carte")
ZONE = tuple(float(v) for v in _ZONE_ENV.split(",")) if _ZONE_ENV.count(",") == 2 else None


def lire(chemin=TABLE):
    with open(chemin, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def poser(module, a, b, z_cm, n):
    """Modules de `module` de a à b (cm, au sol), à la hauteur z_cm (bas du module), saillants vers n (unitaire)."""
    m = MODULES.get(module)
    if not m:
        return []
    L = math.hypot(b[0] - a[0], b[1] - a[1])
    long_cm = m["mx"] - m["mn"]
    if L < 0.5 * long_cm:
        return []
    k_n = max(1, int(round(L / long_cm)))
    s = L / (k_n * long_cm)
    ux, uy = (b[0] - a[0]) / L, (b[1] - a[1]) / L
    # le travers du maillage doit regarder n : axe long x -> travers y local = (-uy, ux) après le lacet ; on retourne de 180° si
    # cela met l'avant du maillage du côté du mur
    lacet = math.degrees(math.atan2(uy, ux)) - (90.0 if m["axe"] == "y" else 0.0)
    tx, ty = (-uy, ux) if m["axe"] == "x" else (uy, -ux)          # où va le +travers local
    signe = m["avant"] * (1 if tx * n[0] + ty * n[1] > 0 else -1)
    if signe < 0:                                                   # retourné : on parcourt de b vers a
        lacet += 180.0
        a, b = b, a
        ux, uy = -ux, -uy
        tx, ty = -tx, -ty
    # le dos de la moulure (côté mur) sur le plan du mur
    dos = m["cmn"] if m["avant"] > 0 else m["cmx"]
    sortie = []
    for k in range(k_n):
        d = k * long_cm * s - m["mn"] * s
        x = a[0] + ux * d - tx * dos
        y = a[1] + uy * d - ty * dos
        ech = (s, 1.0, 1.0) if m["axe"] == "x" else (1.0, s, 1.0)
        sortie.append((x, y, z_cm - m["zmn"], lacet, ech))
    return sortie


def dans_zone(x, y, zone=None):
    zone = ZONE if zone is None else zone
    return zone is None or (x - zone[0]) ** 2 + (y - zone[1]) ** 2 <= zone[2] ** 2


PAS_M = 0.5


def morceaux_libres(m, u, n, L, nom, rects):
    """Les morceaux de la façade (milieu m, sens u, vers la rue n, longueur L) qui ne sont PAS dans un autre immeuble : 13/11, photo
    de la vue 35 : dans un îlot fermé, les emprises de deux voisins se chevauchent le long de la rue ; là, le mur visible est celui
    du voisin, et une corniche posée sur toute la longueur dépassait en l'air au-dessus du voisin plus bas. Rend [(t0, t1)] en m."""
    proches = [r for r in rects if r[0] != nom and (r[1] - m[0]) ** 2 + (r[2] - m[1]) ** 2 < (L + 60.0) ** 2]
    k = max(2, int(L / PAS_M) + 1)
    libres = []
    for i in range(k):
        t = -L / 2 + L * i / (k - 1)
        p = (m[0] + u[0] * t - n[0] * 0.3, m[1] + u[1] * t - n[1] * 0.3)      # 30 cm derrière la façade, dans le mur
        libres.append((t, not _dans_batiment(p, proches, nom, marge=-0.05)))
    morceaux, debut = [], None
    for t, libre in libres + [(L / 2 + 1.0, False)]:
        if libre and debut is None:
            debut = t
        elif not libre and debut is not None:
            if t - debut >= 1.0:
                morceaux.append((debut, min(t, L / 2)))
            debut = None
    return morceaux


def calculer(table=None, zone="defaut"):
    """{module: [(x_cm, y_cm, z_cm, lacet, (ex, ey, ez))]} pour tous les immeubles des STYLES (dans la zone)."""
    zone = ZONE if zone == "defaut" else zone
    sortie = {}
    table = table if table is not None else lire()
    rects = _rectangles(table)
    for r in table:
        if r["style"] not in STYLES:
            continue
        x, y = float(r["x_m"]), float(r["y_m"])
        if zone is not None and not dans_zone(x, y, zone):
            continue
        rdc, etage, reliefs = STYLES[r["style"]]
        l = math.radians(float(r["lacet_deg"]))
        n = (math.cos(l), math.sin(l))
        u = (-n[1], n[0])
        L, prof = float(r["longueur_m"]), float(r["profondeur_m"])
        mx, my = x + n[0] * prof / 2, y + n[1] * prof / 2
        segments = [(((mx + u[0] * t0) * 100, (my + u[1] * t0) * 100), ((mx + u[0] * t1) * 100, (my + u[1] * t1) * 100))
                    for t0, t1 in morceaux_libres((mx, my), u, n, L, r["Name"], rects)]
        z = float(r["z_m"])
        haut = z + rdc + (int(r["niveaux"]) - 1) * etage
        for relief in reliefs:
            m = MODULES.get(relief)
            if not m:
                continue
            if relief.startswith("corniche"):
                bas = haut * 100 - (m["zmx"] - m["zmn"]) * 0.5         # à cheval sur le haut du mur (joint mur-toit couvert)
            else:
                bas = (z + rdc) * 100 - (m["zmx"] - m["zmn"]) * 0.5    # bandeau : au-dessus du rez-de-chaussée
            for a, b in segments:
                sortie.setdefault(relief, []).extend(poser(relief, a, b, bas, n))
    return sortie


def avec_mur(poses, murs, module):
    """24/12 (vues 50 et 34) : les poses de `module` qui ont vraiment un mur derrière elles. Sur les lots en pointe, le rectangle de
    Batiments_VilleNeuve.csv n'est pas le vrai mur : 50 moulures du centre flottaient en l'air. murs : [(x0, y0, x1, y1, z bas,
    z haut)] en m, relevés dans les maillages cuits (construire.murs_des_batiments). Rend (gardées, ôtées)."""
    m = MODULES[module]
    demi = (m["mn"] + m["mx"]) / 200.0                      # milieu du module le long de son axe y (m)
    dz = 0.05 if module == "bandeau" else 0.1               # juste au-dessus du bas du module : dans le mur qu'il doit toucher
    cases = {}
    for g in murs:
        for i in range(int(min(g[0], g[2]) // 10), int(max(g[0], g[2]) // 10) + 1):
            for j in range(int(min(g[1], g[3]) // 10), int(max(g[1], g[3]) // 10) + 1):
                cases.setdefault((i, j), []).append(g)
    gardees, otees = [], []
    for p in poses:
        l = math.radians(p[3])
        nx, ny = math.cos(l), math.sin(l)                   # travers du module (vers la rue) ; son long : (-ny, nx)
        cx, cy = p[0] / 100 - ny * demi * p[4][1], p[1] / 100 + nx * demi * p[4][1]
        z = p[2] / 100 + dz
        tenu = False
        for i in (int((cx - 1) // 10), int((cx + 1) // 10)):
            for j in (int((cy - 1) // 10), int((cy + 1) // 10)):
                for g in cases.get((i, j), ()):
                    if not g[4] - 0.3 <= z <= g[5] + 0.3:
                        continue
                    if max(abs((g[k] - cx) * nx + (g[k + 1] - cy) * ny) for k in (0, 2)) > 0.6:
                        continue
                    t = sorted(-(g[k] - cx) * ny + (g[k + 1] - cy) * nx for k in (0, 2))
                    if t[0] <= 0.3 and t[1] >= -0.3:
                        tenu = True
        (gardees if tenu else otees).append(p)
    return gardees, otees


# 13/11 (chef : « pose aussi le vrai grillage de CityStreets là où il a du sens : port, entrepôt, parkings, terrains, arrière des
# commerces ») : grillage de 4 m x 3 m (kits.MODULES_CLOTURE["grillage"]) autour de la cour des bâtiments du port et derrière ceux de
# la zone commerciale, à 3 m du mur, côté rue ouvert ; un module qui toucherait une rue (trottoir compris) ou un autre bâtiment
# n'est pas posé (Plan : axes des tronçons et largeur de leur type).
GRILLAGES = {"PORT": ("droite", "arriere", "gauche"), "ENTREPOT": ("droite", "arriere", "gauche"),
             "COMMERCES": ("arriere",), "HYPERMARCHE": ("arriere",), "SUPERETTE": ("arriere",)}
GRILLAGE_MARGE_M = 3.0


def _rectangles(table):
    sortie = []
    for r in table:
        l = math.radians(float(r["lacet_deg"]))
        sortie.append((r["Name"], float(r["x_m"]), float(r["y_m"]), math.cos(l), math.sin(l), float(r["profondeur_m"]) / 2,
                       float(r["longueur_m"]) / 2))
    return sortie


def _dans_batiment(p, rects, sauf, marge=0.3):
    for nom, cx, cy, nx, ny, hp, hl in rects:
        if nom == sauf:
            continue
        dx, dy = p[0] - cx, p[1] - cy
        if abs(dx * nx + dy * ny) < hp + marge and abs(-dx * ny + dy * nx) < hl + marge:
            return True
    return False


def _sur_rue(p, troncons, P):
    for t in troncons:
        for j in range(len(t.points) - 1):
            d, _, _ = P.distance_segment(p, t.points[j], t.points[j + 1])
            if d < t.type.largeur / 2 + 0.3:
                return True
    return False


def grillages(table=None, plan=None):
    """[(x_cm, y_cm, z_cm, lacet, (ex, ey, ez))] du grillage autour des cours (repère de la carte) ; (posés, écartés)."""
    import kits as K
    import plan as P
    table = table if table is not None else lire()
    plan = plan or P.Plan()
    troncons = [t for t in plan.troncons if t.niveau == "SOL"]
    rects = _rectangles(table)
    m = K.MODULES_CLOTURE["grillage"]
    sortie, ecartes = [], 0
    for r in table:
        cotes = GRILLAGES.get(r["style"])
        if not cotes or r.get("lieu"):                       # les lieux des packs ont leur propre clôture (kits.CLOTURES)
            continue
        elems = K.cloture(float(r["longueur_m"]), float(r["profondeur_m"]), "grillage", 0.0, -GRILLAGE_MARGE_M, cotes)
        for chemin, genre, x, y, z, lacet, t_, r_, e in K.placer(elems, float(r["x_m"]), float(r["y_m"]), float(r["z_m"]),
                                                                  float(r["lacet_deg"])):
            long_cm = (m["mx"] - m["mn"]) * (e[0] if m["axe"] == "x" else e[1])
            l = math.radians(lacet + (90.0 if m["axe"] == "y" else 0.0))
            a = (x / 100, y / 100)
            b = ((x + math.cos(l) * long_cm) / 100, (y + math.sin(l) * long_cm) / 100)
            milieu = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
            if any(_sur_rue(p, troncons, P) or _dans_batiment(p, rects, r["Name"]) for p in (a, milieu, b)):
                ecartes += 1
                continue
            sortie.append((x, y, z, lacet, e))
    return sortie, ecartes
