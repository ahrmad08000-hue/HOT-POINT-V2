"""Les formes de la ville neuve (fiche TASKS/TM3-ville-neuve.md, TM3b tâche 1) : rubans des routes, terre-pleins, marquages,
glissières, immeubles des îlots.

Python pur : lu par le constructeur dans Unreal (construire.py) et essayé hors d'Unreal (python -I -B Tools/ville_neuve/test_formes.py).
Repère et unités : ceux de plan.py (mètres, x nord, y est) ; un polygone est une liste de points (x, y), sans répéter le premier ;
lacet = lacet d'Unreal en degrés (de x vers y).
"""
import math
import random
from collections import namedtuple

import plan as P

# une boîte d'immeuble : centre au sol, lacet de la façade, longueur le long de la rue, profondeur vers l'intérieur de l'îlot
Boite = namedtuple("Boite", "x y lacet longueur profondeur hauteur")

TIRET_M, PAS_TIRET_M = 3.0, 9.0          # un tiret de 3 m tous les 9 m entre deux voies
LARGEUR_TRAIT_M = 0.15
TROUEE_TOUS_M, TROUEE_M = 200.0, 20.0     # une ouverture du terre-plein tous les 200 m (demi-tours en poursuite)
LOIN_CARREFOUR_TERRE_PLEIN_M = 25.0       # au moins, et la demi-largeur de la plus large route croisée + 10 m
MARGE_TERRE_PLEIN_M = 10.0
LOIN_CARREFOUR_MARQUAGE_M = 15.0          # au moins, et la demi-largeur de la plus large route du carrefour + 5 m
MARGE_MARQUAGE_M = 5.0
PIECE_GLISSIERE_M = 10.0
LOIN_GLISSIERE_M = 40.0                   # pas de glissière à moins de 40 m d'un carrefour ou d'une bretelle
DECALAGE_GLISSIERE_M = 0.5                # au-delà du bord de la chaussée
RECOUVREMENT_GLISSIERE_M = 0.5            # deux pièces voisines se recouvrent : aucun trou

# immeubles par quartier : façade (min, max) le long de la rue, profondeur (None : tour carrée), écart entre deux immeubles,
# recul depuis le bord de l'îlot, hauteurs par défaut (celles de Quartiers.csv les remplacent) ; None : aucun immeuble
STYLES = {
    "CENTRE": dict(facade=(15, 28), profondeur=15, ecart=0.1, recul=0, hauteurs=(20, 26)),
    "SUD": dict(facade=(15, 28), profondeur=15, ecart=0.1, recul=0, hauteurs=(18, 24)),
    "FAUBOURG": dict(facade=(15, 25), profondeur=12, ecart=2, recul=0, hauteurs=(12, 18)),
    "COLLINE": dict(facade=(12, 12), profondeur=10, ecart=4, recul=3, hauteurs=(8, 16)),
    "CITE": dict(facade=(60, 110), profondeur=12, ecart=25, recul=8, hauteurs=(30, 60)),
    "PAVILLONS": dict(facade=(10, 10), profondeur=10, ecart=6, recul=5, hauteurs=(6, 9)),
    "AFFAIRES": dict(facade=(25, 35), profondeur=None, ecart=30, recul=10, hauteurs=(80, 120)),
    "PORT": dict(facade=(40, 40), profondeur=25, ecart=10, recul=5, hauteurs=(10, 14)),
    "BOIS": None,
    "CHANTIER": None,
}


# ---------------------------------------------------------------- rubans

def ruban(points, largeur):
    """Le polygone d'une bande de `largeur` m centrée sur la ligne `points` (bouts coupés droit)."""
    gauche = P.decaler(points, largeur / 2)
    droite = P.decaler(points, -largeur / 2)
    return gauche + list(reversed(droite))


DEPASSEMENT_RUBAN_M = 1.0     # chaque ruban dépasse ses bouts : deux morceaux qui se suivent ne laissent aucun coin entre eux


def prolonger(points, longueur):
    """La ligne prolongée de `longueur` m à ses deux bouts, dans l'axe de son premier et de son dernier segment."""
    (a, b), (c, d) = points[:2], points[-2:]
    n0, n1 = P.dist(a, b) or 1.0, P.dist(c, d) or 1.0
    debut = (a[0] - (b[0] - a[0]) / n0 * longueur, a[1] - (b[1] - a[1]) / n0 * longueur)
    fin = (d[0] + (d[0] - c[0]) / n1 * longueur, d[1] + (d[1] - c[1]) / n1 * longueur)
    return [debut] + list(points) + [fin]


def rubans_troncon(t, largeur):
    """Les rubans d'un tronçon ; une boucle est coupée en deux moitiés qui se recouvrent un peu (pas de polygone à trou) ; un
    tronçon ouvert dépasse ses bouts de DEPASSEMENT_RUBAN_M."""
    pts = t.points
    if t.boucle:
        m = len(pts) // 2
        return [ruban(pts[:m + 2], largeur), ruban(pts[m - 1:] + pts[1:3], largeur)]
    return [ruban(prolonger(pts, DEPASSEMENT_RUBAN_M), largeur)]


def largeur_de(t, quoi):
    if quoi == "chaussee":
        return t.type.chaussee
    if quoi == "emprise":
        return t.type.largeur
    if quoi == "batiable":
        return t.type.largeur + 2 * t.type.degagement
    raise ValueError(quoi)


def rubans(plan, quoi):
    """Tous les rubans du plan : « chaussee » (où roulent les voitures, terre-pleins compris), « emprise » (avec les trottoirs ou
    les accotements) ou « batiable » (l'emprise plus la zone dégagée des deux côtés : rien de solide dedans)."""
    sortie = []
    for t in plan.troncons:
        sortie += rubans_troncon(t, largeur_de(t, quoi))
    return sortie


# ---------------------------------------------------------------- terre-pleins, marquages, glissières

def _analyse(plan):
    if not hasattr(plan, "carrefours"):
        plan.analyser()


def zones_carrefours(plan, marge, minimum, sauf=None, plat=False):
    """(point, rayon) de chaque carrefour : la demi-largeur de la plus large route qui s'y croise (hors `sauf`) + marge.
    plat (maquette plate de TM3b) : les passages à deux hauteurs (avenue sous le périphérique, quai sous un pont) sont alors des
    croisements à niveau, et comptent aussi."""
    _analyse(plan)
    croisements = [(c[0], c[1]) for c in plan.carrefours]
    if plat:
        croisements += [(p, {haut, bas}) for p, haut, bas in plan.passages]
    zones = []
    for c, noms in croisements:
        autres = [plan.par_nom[n].type.largeur for n in noms if n != sauf] or [0.0]
        zones.append((c, max(minimum, max(autres) / 2 + marge)))
    return zones


def disques_carrefours(plan, rayon_bordure, plat=False, cotes=24):
    """Un disque (polygone à `cotes` côtés) par carrefour (et, en maquette plate, par passage à deux hauteurs) : rayon = la
    demi-largeur de la plus large route qui s'y croise + rayon_bordure + 10 m. L'arrondi des bordures ne se fait que dedans."""
    croisements = [(c[0], c[1]) for c in plan.carrefours]
    if plat:
        croisements += [(p, {haut, bas}) for p, haut, bas in plan.passages]
    disques = []
    for c, noms in croisements:
        r = max(plan.par_nom[n].type.largeur for n in noms) / 2 + rayon_bordure + 10
        disques.append([(c[0] + r * math.cos(2 * math.pi * k / cotes), c[1] + r * math.sin(2 * math.pi * k / cotes))
                        for k in range(cotes)])
    return disques


def morceaux_terre_plein(points, largeur, zones, trouee_tous_m=TROUEE_TOUS_M, trouee_m=TROUEE_M):
    """Les morceaux du terre-plein d'une route : coupé dans les zones (point, rayon) et ouvert sur trouee_m tous les trouee_tous_m
    (0 : jamais d'ouverture)."""
    s = P.longueurs(points)
    garde = []
    for i, p in enumerate(points):
        dans_zone = any(P.dist(p, c) < r + largeur / 2 for c, r in zones)
        dans_trouee = trouee_tous_m > 0 and (s[i] % trouee_tous_m) >= trouee_tous_m - trouee_m
        garde.append(not dans_zone and not dans_trouee)
    morceaux, suite = [], []
    for i, ok in enumerate(garde):
        if ok:
            suite.append(points[i])
        if (not ok or i == len(points) - 1) and suite:
            if len(suite) >= 2:
                morceaux.append(ruban(suite, largeur))
            suite = []
    return morceaux


def terre_pleins(plan, plat=False):
    """Les terre-pleins de toutes les routes qui en ont (axe, boulevards : ouverts tous les 200 m ; périphérique : jamais)."""
    sortie = []
    for t in plan.troncons:
        if t.type.terre_plein <= 0:
            continue
        zones = zones_carrefours(plan, MARGE_TERRE_PLEIN_M, LOIN_CARREFOUR_TERRE_PLEIN_M, sauf=t.nom, plat=plat)
        tous = 0.0 if t.type.nom == "PERIPH" else TROUEE_TOUS_M
        sortie += morceaux_terre_plein(t.points, t.type.terre_plein, zones, trouee_tous_m=tous)
    return sortie


def _traits(ligne, zones, tirets):
    s = P.longueurs(ligne)
    traits = []

    def point_a(d):
        for i in range(1, len(s)):
            if s[i] >= d:
                u = (d - s[i - 1]) / ((s[i] - s[i - 1]) or 1.0)
                a, b = ligne[i - 1], ligne[i]
                return (a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u)
        return ligne[-1]

    if tirets:
        d = 0.0
        while d + TIRET_M <= s[-1]:
            traits.append((point_a(d), point_a(d + TIRET_M)))
            d += PAS_TIRET_M
    else:
        traits = list(zip(ligne, ligne[1:]))
    garde = []
    for a, b in traits:
        m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        if not any(P.dist(m, c) < r for c, r in zones):
            garde.append((a, b, LARGEUR_TRAIT_M))
    return garde


def marquages(plan, plat=False):
    """Les traits blancs : tirets entre les voies, lignes de rive et ligne du milieu continues ; rien dans les carrefours."""
    zones = zones_carrefours(plan, MARGE_MARQUAGE_M, LOIN_CARREFOUR_MARQUAGE_M, plat=plat)
    sortie = []
    for t in plan.troncons:
        ty = t.type
        if ty.nom == "RUELLE":
            continue
        continues, tirets = [], []
        if ty.sens_unique:
            w = ty.voies * ty.largeur_voie
            continues += [-w / 2, w / 2]
            tirets += [-w / 2 + k * ty.largeur_voie for k in range(1, ty.voies)]
        else:
            demi = ty.terre_plein / 2
            continues += [-demi, demi] if demi > 0 else [0.0]
            for cote in (1, -1):
                tirets += [cote * (demi + k * ty.largeur_voie) for k in range(1, ty.voies)]
                continues.append(cote * (demi + ty.voies * ty.largeur_voie))
        for d in continues:
            sortie += _traits(P.decaler(t.points, d), zones, tirets=False)
        for d in tirets:
            sortie += _traits(P.decaler(t.points, d), zones, tirets=True)
    return sortie


def _point_a(ligne, s, d):
    """Le point de la ligne à la distance d de son début (s : longueurs cumulées)."""
    for i in range(1, len(s)):
        if s[i] >= d:
            u = (d - s[i - 1]) / ((s[i] - s[i - 1]) or 1.0)
            return (ligne[i - 1][0] + (ligne[i][0] - ligne[i - 1][0]) * u, ligne[i - 1][1] + (ligne[i][1] - ligne[i - 1][1]) * u)
    return ligne[-1]


def _cotes(plan, t, point, autres):
    """De quel(s) côté(s) du tronçon t (+1 gauche, -1 droite) partent les routes `autres` près de `point`."""
    i = min(range(len(t.points)), key=lambda k: P.dist(point, t.points[k]))
    a, b = t.points[max(0, i - 1)], t.points[min(len(t.points) - 1, i + 1)]
    n = P.dist(a, b) or 1.0
    gauche = ((b[1] - a[1]) / n, -(b[0] - a[0]) / n)
    cotes = set()
    for nom in autres:
        for q in plan.par_nom[nom].points:
            d = P.dist(q, point)
            if 3.0 < d < 2 * LOIN_GLISSIERE_M:
                cotes.add(1 if (q[0] - point[0]) * gauche[0] + (q[1] - point[1]) * gauche[1] > 0 else -1)
    return cotes or {1, -1}


def glissieres(plan, plat=False):
    """Les pièces de glissière (x, y, lacet, longueur) des deux bords du périphérique : PIECE_GLISSIERE_M pile, recouvrement de
    RECOUVREMENT_GLISSIERE_M (aucun trou) ; coupées à moins de LOIN_GLISSIERE_M d'un carrefour, d'un raccord avec une autre route
    (et, en maquette plate, d'un passage à deux hauteurs), seulement du côté où part la route croisée."""
    _analyse(plan)
    sortie = []
    for t in plan.troncons:
        if t.type.nom != "PERIPH":
            continue
        jonctions = [(c, [n for n in noms if n != t.nom]) for c, noms, *_ in plan.carrefours if t.nom in noms]
        jonctions += [(p, [b if a == t.nom else a]) for p, a, _, b, _ in plan.liaisons
                      if t.nom in (a, b) and plan.par_nom[a].route != plan.par_nom[b].route]
        if plat:
            jonctions += [(p, [bas if haut == t.nom else haut]) for p, haut, bas in plan.passages if t.nom in (haut, bas)]
        coupes = [(c, _cotes(plan, t, c, autres)) for c, autres in jonctions]
        for cote in (1, -1):
            ligne = P.decaler(t.points, cote * (t.type.chaussee / 2 + DECALAGE_GLISSIERE_M))
            s = P.longueurs(ligne)
            d = 0.0
            while d < s[-1] - 0.05:
                longueur = min(PIECE_GLISSIERE_M, s[-1] - d)
                a, b = _point_a(ligne, s, d), _point_a(ligne, s, d + longueur)
                centre = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
                if not any(cote in cotes and P.dist(centre, c) < LOIN_GLISSIERE_M for c, cotes in coupes):
                    lacet = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
                    sortie.append((centre[0], centre[1], lacet, P.dist(a, b) + RECOUVREMENT_GLISSIERE_M))
                d += longueur
    return sortie


# ---------------------------------------------------------------- fleuve

def lit(plan):
    """Le lit du fleuve, d'un mur de quai haut à l'autre (eau, quais bas et île)."""
    fl = plan.fleuve
    return fl.berge(1) + list(reversed(fl.berge(-1)))


def eau(plan):
    """L'eau : un polygone par bras (au nord et au sud du milieu du fleuve, de l'île jusqu'au pied du quai bas)."""
    fl = plan.fleuve
    bras = []
    for cote in (1, -1):
        dehors = fl.berge(cote, -fl.quai)
        dedans = [P.decaler(fl.ligne[max(0, i - 1):i + 2], cote * fl.ile(fl.s[i]) / 2)[min(i, 1)] for i in range(len(fl.ligne))]
        bras.append(dehors + list(reversed(dedans)))
    return bras


# ---------------------------------------------------------------- immeubles

def quartier_de(plan, point):
    for q in plan.quartiers:
        if P.dans_polygone(point, q["poly"]):
            return q["type"]
    return "FAUBOURG"


def _coins(b, marge=0.0):
    c, s = math.cos(math.radians(b.lacet)), math.sin(math.radians(b.lacet))
    lu, lv = b.longueur / 2 + marge, b.profondeur / 2 + marge
    return [(b.x + c * u - s * v, b.y + s * u + c * v) for u, v in ((-lu, -lv), (lu, -lv), (lu, lv), (-lu, lv))]


def se_chevauchent(a, b, marge=0.0):
    """Vrai si les deux boîtes sont à moins de `marge` m l'une de l'autre (axes séparateurs)."""
    ca, cb = _coins(a, marge / 2), _coins(b, marge / 2)
    for coins in (ca, cb):
        for i in range(2):
            p, q = coins[i], coins[i + 1]
            axe = (-(q[1] - p[1]), q[0] - p[0])
            pa = [axe[0] * x + axe[1] * y for x, y in ca]
            pb = [axe[0] * x + axe[1] * y for x, y in cb]
            if max(pa) <= min(pb) or max(pb) <= min(pa):
                return False
    return True


PAS_ESSAI_M = 2.0       # quand un immeuble ne tient pas (coin, bord trop courbe), on réessaie 2 m plus loin


def lots(polygone, style, graine, hauteurs=None, regle=None):
    """Les immeubles d'un îlot : des boîtes posées en marchant le long du tour de l'îlot (ses bords peuvent être faits de petits
    segments : routes courbes), chacune alignée sur la corde de sa façade, tournée vers la rue, sans déborder ni se toucher.
    regle (TM3d) : la règle du style donnée directement (mêmes clés que STYLES), à la place de STYLES[style]."""
    regle = regle or STYLES.get(style, STYLES["FAUBOURG"])
    if regle is None:
        return []
    hmin, hmax = hauteurs or regle["hauteurs"]
    poly = list(polygone)
    aire = 0.5 * sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(poly, poly[1:] + poly[:1]))
    if aire < 0:
        poly.reverse()          # l'intérieur à gauche du sens de marche
    tour = poly + [poly[0]]
    s = P.longueurs(tour)
    perimetre = s[-1]

    def point(d):
        for i in range(1, len(s)):
            if s[i] >= d:
                u = (d - s[i - 1]) / ((s[i] - s[i - 1]) or 1.0)
                return (tour[i - 1][0] + (tour[i][0] - tour[i - 1][0]) * u, tour[i - 1][1] + (tour[i][1] - tour[i - 1][1]) * u)
        return tour[-1]

    alea = random.Random(graine)
    boites = []
    d = 0.0
    facade = alea.uniform(*regle["facade"])
    while d + facade <= perimetre:
        a, b = point(d), point(d + facade)
        corde = P.dist(a, b)
        if corde < 0.8 * facade:            # le tour tourne trop ici (coin de l'îlot)
            d += PAS_ESSAI_M
            continue
        u = ((b[0] - a[0]) / corde, (b[1] - a[1]) / corde)
        dedans = (-u[1], u[0])
        profondeur = regle["profondeur"] or corde
        v = regle["recul"] + profondeur / 2
        boite = Boite((a[0] + b[0]) / 2 + dedans[0] * v, (a[1] + b[1]) / 2 + dedans[1] * v, math.degrees(math.atan2(u[1], u[0])),
                      corde, profondeur, round(alea.uniform(hmin, hmax) * 2) / 2)
        portee = math.hypot(corde, profondeur) + regle["ecart"]
        libre = not any(math.hypot(o.x - boite.x, o.y - boite.y) < portee + math.hypot(o.longueur, o.profondeur)
                        and se_chevauchent(boite, o, regle["ecart"]) for o in boites)
        if libre and all(P.dans_polygone(c, poly) for c in _coins(boite, -0.1)):
            boites.append(boite)
            d += facade + regle["ecart"]
            facade = alea.uniform(*regle["facade"])
        else:
            d += PAS_ESSAI_M
    return boites
