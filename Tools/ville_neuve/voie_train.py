"""DA8 (31/12) : le tracé du train (boucle autour de la ville et pont jusqu'à la gare centrale, plan E de TASKS/DA8-train.md).
Python pur, sans Unreal ni Blender.

  python -I -B -X utf8 Tools/ville_neuve/voie_train.py            écrit les tableaux Data/VilleNeuve/Train_*.csv et contrôle
  python -I -B -X utf8 Tools/ville_neuve/voie_train.py --essai    contrôle seulement

Train_Voie.csv     la voie, un point tous les 4 m : ligne (BOUCLE fermée, PONT ouverte), x, y, z (haut du rail), genre
                   (VIADUC, REMBLAI, SOL, TUNNEL)
Train_Gares.csv    les arrêts : ligne, s (distance le long de la voie du milieu de la rame à l'arrêt), quais
Train_Rames.csv    les rames : ligne, voitures, vitesse, accélération, durée d'arrêt, décalage en part du tour
Train_Piliers.csv  les appuis du viaduc : COLONNE (sous la voie) ou PORTIQUE (deux pieds hors de la chaussée)
Contrôles : hauteur libre au-dessus des rues, rayon mini, pente maxi, aucun appui sur une chaussée ni dans un bâtiment."""
import csv
import json
import math
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).parent))
import plan  # noqa: E402
import halles_donnees as H  # noqa: E402

DONNEES = Path(__file__).resolve().parents[2] / "Data" / "VilleNeuve"
RELIEF = plan.Relief(plan.lire_csv("Relief.csv"))
GRAPHE = json.load(open(DONNEES / "Graphe_VilleNeuve.json", encoding="utf-8"))
TYPES = {t["Name"]: t for t in plan.lire_csv("TypesRoutes.csv")}
BATIMENTS = plan.lire_csv("Batiments_VilleNeuve.csv")
FLEUVE = plan.Fleuve(plan.lire_csv("Fleuve.csv")[0])
ARCHES = [(546.0, 624.0), (911.0, 989.0)]       # le pont : une grande arche au-dessus de chaque bras du fleuve (s en mètres)

PAS = 4.0               # un point tous les 4 m
HAUT = 7.5              # haut du rail en viaduc [m]
HAUT_PONT = 9.0         # au milieu du pont
AU_SOL = 0.25           # sur le ballast, au sol
TABLIER = 0.9           # épaisseur du tablier sous le rail
LIBRE = 5.0             # hauteur libre mini au-dessus d'une chaussée
ENTRAXE_APPUIS = 24.0

# ------------------------------------------------------------------ la gare centrale (repère de GARE_1 : u le long, v vers la rue)
GARE = next(b for b in BATIMENTS if b["lieu"] == "GARE_1")
GX, GY, GL = float(GARE["x_m"]), float(GARE["y_m"]), math.radians(float(GARE["lacet_deg"]))
V_BOUCLE, V_PONT = -34.0, -43.6      # les deux voies derrière le bâtiment, un quai central entre elles


def gare_monde(u, v):
    return (GX + v * math.cos(GL) - u * math.sin(GL), GY + v * math.sin(GL) + u * math.cos(GL))


# ------------------------------------------------------------------ les points de passage (x nord, y est) ; « droit » = tronçon de quai
BOUCLE = [
    (30, -662), (-20, -672), (-66, -687), (-115, -692), (-205, -692), (-340, -690), (-440, -664), (-520, -585), (-600, -480), (-665, -350),
    (-700, -220), (-712, -80), (-715, 20), (-722, 150), (-735, 300), (-732, 450), (-735, 600), (-755, 690), (-786, 750),
    (-825, 840), (-800, 925), (-720, 962), (-600, 962), (-500, 960), (-350, 962), (-250, 958), (-170, 945), (-85, 918),
    (-30, 852), (-6, 765), gare_monde(55, V_BOUCLE), gare_monde(0, V_BOUCLE), gare_monde(-55, V_BOUCLE), (32, 470), (52, 418),
    (90, 368), (150, 328), (230, 306), (284, 298), (322, 276), (344, 232), (350, 100), (348, -150), (345, -320), (300, -430), (200, -520),
    (100, -610),
]
# le pont : de la halte ouest (perpendiculaire à la boucle) à la gare centrale, au-dessus des avenues
PONT_RUES = json.load(open(Path(__file__).parent / "train_pont.json", encoding="utf-8"))

DROITS = [  # (x, y) des bouts de chaque tronçon rectiligne : la courbe n'y est jamais adoucie
    ("BOUCLE", (-205, -692), (-115, -692)),                                  # halte ouest
    ("BOUCLE", (-700, 962), (-600, 962)),                                    # halte du port
    ("BOUCLE", gare_monde(-48, V_BOUCLE), gare_monde(48, V_BOUCLE)),         # gare centrale
    ("PONT", (-160, -685.5), (-160, -636)),                                  # halte ouest, terminus du pont
    ("PONT", gare_monde(-48, V_PONT), gare_monde(25, V_PONT)),               # gare centrale, terminus du pont
]

# (nom, ligne, milieu du quai, longueur du quai)
GARES = [
    ("GARE_CENTRALE", "BOUCLE", gare_monde(0, V_BOUCLE), 88.0),
    ("HALTE_PORT", "BOUCLE", (-650, 962), 82.0),
    ("HALTE_OUEST", "BOUCLE", (-160, -692), 84.0),
    ("HALTE_OUEST_PONT", "PONT", (-160, -660), 49.0),
    ("GARE_CENTRALE_PONT", "PONT", gare_monde(0, V_PONT), 49.0),
]
# (nom, ligne, voitures, vitesse km/h, accélération m/s², arrêt s, décalage en part du tour)
RAMES = [
    ("RAME_BOUCLE_1", "BOUCLE", "MOTRICE|VOITURE|VOITURE|VOITURE|ARGENT", 60, 0.8, 25, 0.0),
    ("RAME_BOUCLE_2", "BOUCLE", "MOTRICE|VOITURE|VOITURE|VOITURE|ARGENT", 60, 0.8, 25, 0.5),
    ("RAME_PONT", "PONT", "CABINE|VOITURE|CABINE_ARRIERE", 55, 0.8, 25, 0.0),
]


def catmull(pts, ferme, pas=1.0, droits=()):
    """Courbe par les points de passage. Un côté qui porte un tronçon de quai (`droits`) reste une droite, et ses voisins le
    quittent dans son axe."""
    n = len(pts)
    out = []

    def point(i):
        return pts[i % n] if ferme else pts[max(0, min(n - 1, i))]

    def droit(i):
        a, b = point(i), point(i + 1)
        milieu = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        return any(sur_segment(milieu, c, d) < 0.5 for c, d in droits)

    def tangente(i):
        a, b = point(i - 1), point(i + 1)
        m = ((b[0] - a[0]) / 2, (b[1] - a[1]) / 2)
        for k in (i - 1, i):
            if droit(k):
                c, d = point(k), point(k + 1)
                long_ = math.dist(c, d) or 1.0
                taille = math.hypot(*m)
                return ((d[0] - c[0]) / long_ * taille, (d[1] - c[1]) / long_ * taille)
        return m

    for i in range(n if ferme else n - 1):
        p1, p2 = point(i), point(i + 1)
        m1, m2 = tangente(i), tangente(i + 1)
        if droit(i):
            m1 = m2 = (p2[0] - p1[0], p2[1] - p1[1])
        m = max(2, int(math.dist(p1, p2) / pas))
        for j in range(m):
            t = j / m
            t2, t3 = t * t, t * t * t
            out.append(tuple((2 * t3 - 3 * t2 + 1) * p1[d] + (t3 - 2 * t2 + t) * m1[d] + (-2 * t3 + 3 * t2) * p2[d]
                             + (t3 - t2) * m2[d] for d in (0, 1)))
    if not ferme:
        out.append(tuple(pts[-1]))
    return out


def reechantillonner(pts, ferme, pas=PAS):
    """Des points également espacés (le pas est ajusté pour tomber juste)."""
    chaine = list(pts) + ([pts[0]] if ferme else [])
    cumul = [0.0]
    for a, b in zip(chaine, chaine[1:]):
        cumul.append(cumul[-1] + math.dist(a, b))
    total = cumul[-1]
    n = round(total / pas)
    out, i = [], 0
    for k in range(n if ferme else n + 1):
        s = total * k / n
        while i < len(chaine) - 2 and cumul[i + 1] < s:
            i += 1
        t = (s - cumul[i]) / max(cumul[i + 1] - cumul[i], 1e-9)
        out.append(tuple(chaine[i][d] + (chaine[i + 1][d] - chaine[i][d]) * t for d in (0, 1)))
    return out


def sur_segment(p, a, b):
    return plan.distance_segment(p, a, b)[0]


def rayons(pts, ferme, k=4):
    """Rayon de courbe en chaque point (cordes de k points)."""
    n = len(pts)
    out = []
    for i in range(n):
        if not ferme and (i < k or i >= n - k):
            out.append(1e9)
            continue
        a, b, c = pts[(i - k) % n], pts[i], pts[(i + k) % n]
        aire = abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) / 2
        out.append(math.dist(a, b) * math.dist(b, c) * math.dist(c, a) / (4 * aire) if aire > 1e-6 else 1e9)
    return out


def adoucir(pts, ferme, ligne, rayon_voulu=62.0, ecart_max=12.0):
    """Arrondit les seuls virages trop serrés (et leurs abords), sans s'éloigner de plus de `ecart_max`, les tronçons de quai
    restant droits. Lissage « à la latte » (différence quatrième) : la courbe rejoint un quai dans son axe, sans cassure."""
    base = list(pts)
    n = len(base)
    fige = [False] * n
    for i, p in enumerate(base):
        for lg, a, b in DROITS:
            if lg == ligne and sur_segment(p, a, b) < 2.5:
                L2 = (b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2
                t = ((p[0] - a[0]) * (b[0] - a[0]) + (p[1] - a[1]) * (b[1] - a[1])) / L2
                base[i] = (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
                fige[i] = True
                break
    pts, actifs = list(base), []
    for tour in range(60000):
        if tour % 200 == 0:
            r = rayons(pts, ferme)
            serres = [i for i in range(n) if r[i] < rayon_voulu]
            if not serres:
                break
            zone = {(i + d) % n if ferme else min(max(i + d, 0), n - 1) for i in serres for d in range(-9, 10)}
            actifs = sorted(set(actifs) | {i for i in zone if not fige[i] and (ferme or 1 < i < n - 2)})
        neuf = {}
        for i in actifs:
            a, b, c, d, e = (pts[(i + k) % n] for k in (-2, -1, 0, 1, 2))
            m = tuple(c[k] - 0.11 * (a[k] - 4 * b[k] + 6 * c[k] - 4 * d[k] + e[k]) for k in (0, 1))
            ec = math.dist(m, base[i])
            if ec > ecart_max:
                m = tuple(base[i][k] + (m[k] - base[i][k]) * ecart_max / ec for k in (0, 1))
            neuf[i] = m
        for i, m in neuf.items():
            pts[i] = m
    return pts


def cumul_de(pts, ferme):
    c = [0.0]
    for a, b in zip(pts, pts[1:]):
        c.append(c[-1] + math.dist(a, b))
    return c, c[-1] + (math.dist(pts[-1], pts[0]) if ferme else 0.0)


def s_de(pts, cumul, p):
    i = min(range(len(pts)), key=lambda k: math.dist(pts[k], p))
    return cumul[i]


def doux(t):
    t = min(1.0, max(0.0, t))
    return t * t * (3 - 2 * t)


def hauteurs_boucle(pts, cumul, total):
    """7,5 m partout, sauf au bord est : descente avant la halte du port, plat au sol, remontée avant le quartier de la gare."""
    s_bas, s_haut = s_de(pts, cumul, (-712, 962)), s_de(pts, cumul, (-340, 961))
    descente, montee = 190.0, 160.0
    zs = []
    for s in cumul:
        if s_bas - descente < s < s_bas:
            z = HAUT - (HAUT - AU_SOL) * doux((s - (s_bas - descente)) / descente)
        elif s_bas <= s <= s_haut:
            z = AU_SOL
        elif s_haut < s < s_haut + montee:
            z = AU_SOL + (HAUT - AU_SOL) * doux((s - s_haut) / montee)
        else:
            z = HAUT
        zs.append(z)
    return zs


def hauteurs_pont(cumul, total):
    return [HAUT + (HAUT_PONT - HAUT) * doux((s - 60) / 120) * doux((total - 70 - s) / 120) for s in cumul]


def genres(ligne, pts, zs, cumul):
    """TUNNEL : entre les deux bouches (là où la colline couvre la voie à l'ouest, au-delà de la zone de jeu à l'est)."""
    est = ouest = None
    if ligne == "BOUCLE":
        est = s_de(pts, cumul, (306, 289))                                       # bouche est
        for k in range(len(pts)):                                                # bouche ouest : le premier point, en venant
            if pts[k][0] < 90 and pts[k][1] < -600 and RELIEF.hauteur(pts[k]) < zs[k] - 1.0 and cumul[k] < 400:   # du tunnel,
                ouest = cumul[k]                                                 # où la colline passe sous la voie
                break
        assert ouest is not None, "bouche ouest introuvable"
    out = []
    for p, z, s in zip(pts, zs, cumul):
        if est is not None and (s >= est or s < ouest):
            out.append("TUNNEL")
        elif z <= 1.0:
            out.append("SOL")
        elif z < 4.6:
            out.append("REMBLAI")
        else:
            out.append("VIADUC")
    return out


# ------------------------------------------------------------------ les rues
def routes():
    largeur = {}
    for a in GRAPHE["aretes"]:
        largeur[a["troncon"]] = max(largeur.get(a["troncon"], 0.0), a["chaussee"])
    out = []
    for t in GRAPHE["troncons"]:
        pts = [(p[0], p[1]) for p in t["points"]]
        demi = largeur.get(t["nom"], 8.0) / 2
        milieu = float(TYPES[t["type"]]["terre_plein_m"]) / 2
        boite = (min(p[0] for p in pts) - 40, min(p[1] for p in pts) - 40, max(p[0] for p in pts) + 40, max(p[1] for p in pts) + 40)
        out.append((t["nom"], pts, demi, milieu, boite))
    return out


ROUTES = routes()


def chaussee(p, marge):
    """Le nom de la rue dont la chaussée est à moins de `marge` de p (le terre-plein n'en est pas), sinon None."""
    for nom, pts, demi, milieu, b in ROUTES:
        if not (b[0] < p[0] < b[2] and b[1] < p[1] < b[3]):
            continue
        d = min(plan.distance_segment(p, a, c)[0] for a, c in zip(pts, pts[1:]))
        if d < demi + marge and not (milieu > marge and d < milieu - marge):
            return nom
    return None


def ecart_rect(p, b):
    c, s = math.cos(math.radians(float(b["lacet_deg"]))), math.sin(math.radians(float(b["lacet_deg"])))
    x, y = p[0] - float(b["x_m"]), p[1] - float(b["y_m"])
    v, u = x * c + y * s, -x * s + y * c
    return math.hypot(max(abs(u) - float(b["longueur_m"]) / 2, 0), max(abs(v) - float(b["profondeur_m"]) / 2, 0))


PROCHES = [b for b in BATIMENTS]


def batiments_pres(p, marge):
    return [b for b in PROCHES if abs(float(b["x_m"]) - p[0]) < 90 and abs(float(b["y_m"]) - p[1]) < 90 and ecart_rect(p, b) < marge]


# ------------------------------------------------------------------ les appuis
def a_la_distance(pts, cumul, total, ferme, s):
    s = s % total if ferme else min(max(s, 0.0), total)
    n = len(pts)
    i = 0
    lo, hi = 0, n - 1
    while lo < hi:
        m = (lo + hi + 1) // 2
        if cumul[m] <= s:
            lo = m
        else:
            hi = m - 1
    i = lo
    j = (i + 1) % n if ferme else min(i + 1, n - 1)
    long_ = math.dist(pts[i], pts[j]) or 1.0
    t = (s - cumul[i]) / long_
    p = tuple(pts[i][d] + (pts[j][d] - pts[i][d]) * t for d in (0, 1))
    tx, ty = ((pts[j][d] - pts[i][d]) / long_ for d in (0, 1))
    return p, (tx, ty)


FEUX = [(float(m["x_m"]), float(m["y_m"])) for m in plan.lire_csv("Mobilier_VilleNeuve.csv") if m["type"] == "FEU"]


def feu_pres(p, marge):
    return any(math.dist(p, f) < marge for f in FEUX)


def appui(nom, d, s, garder):
    """L'appui au plus près de s : colonne sous la voie si la place est libre, sinon portique ; None si rien ne passe."""
    pts, cumul, total, ferme = d["pts"], d["cumul"], d["total"], d["ferme"]
    for dec in [0] + [signe * k for k in range(1, 17) for signe in (-1, 1)]:
        p, t = a_la_distance(pts, cumul, total, ferme, s + dec)
        if not chaussee(p, 1.3) and not batiments_pres(p, 1.2) and not feu_pres(p, 2.0) and garder(nom, p):
            return "COLONNE", p, t, 0.0, 0.0, s + dec
    for dec in [0] + [signe * 1.5 * k for k in range(1, 13) for signe in (-1, 1)]:
        p, t = a_la_distance(pts, cumul, total, ferme, s + dec)
        cotes = []
        for signe in (1, -1):
            for ecart in [e * 0.5 for e in range(5, 45)]:
                q = (p[0] - t[1] * ecart * signe, p[1] + t[0] * ecart * signe)
                if not chaussee(q, 1.0) and not batiments_pres(q, 0.9) and not feu_pres(q, 1.6) and garder(nom, q):
                    cotes.append(ecart)
                    break
        if len(cotes) == 2:
            return "PORTIQUE", p, t, cotes[0], cotes[1], s + dec
    return None


def piliers(lignes, garder):
    """Un appui tous les 24 m sous le viaduc, et un à chaque bout des arches."""
    out, rates = [], []
    for nom, d in lignes.items():
        pts, gen, cumul, total, ferme = d["pts"], d["genre"], d["cumul"], d["total"], d["ferme"]
        voulus = []
        s = 6.0
        while s < total - 4.0:
            i = min(int(s / total * len(pts)), len(pts) - 1)
            if gen[i] == "VIADUC" and not (nom == "PONT" and any(a - 14 < s < b + 14 for a, b in ARCHES)):
                voulus.append(s)
            s += ENTRAXE_APPUIS
        if nom == "PONT":
            voulus = sorted(voulus + [x for ab in ARCHES for x in ab])
        poses = []
        manques = []
        for s in voulus:
            if not garder(nom, a_la_distance(pts, cumul, total, ferme, s)[0]):     # sous un quai : les appuis sont ceux de la gare
                continue
            trouve = appui(nom, d, s, garder)
            if not trouve:
                manques.append((s, a_la_distance(pts, cumul, total, ferme, s)[0]))
                continue
            genre, p, t, g, dr, sp = trouve
            if any(abs(sp - x) < 6 for x in poses):      # déjà un appui là
                continue
            poses.append(sp)
            z = a_z(d, sp)
            sol = -9.0 if FLEUVE.sur_lit(p) else RELIEF.hauteur(p)
            if z - TABLIER - sol > 1.5:
                out.append(dict(Name=f"APPUI_{len(out):03d}", ligne=nom, genre=genre, x_m=round(p[0], 2), y_m=round(p[1], 2),
                                z_m=round(z, 2), sol_m=round(sol, 2), lacet_deg=round(math.degrees(math.atan2(t[1], t[0])), 2),
                                gauche_m=g, droite_m=dr))
        # une rue en travers : le tablier l'enjambe d'un trait, tant que les appuis de part et d'autre sont à moins de 27 m
        rates += [(nom, round(s), p) for s, p in manques
                  if not (any(0 < s - x < 27 for x in poses) and any(0 < x - s < 27 for x in poses))]
    return out, rates


def a_z(d, s):
    i = min(range(len(d["cumul"])), key=lambda k: abs(d["cumul"][k] - s))
    return d["z"][i]


def construire():
    lignes = {}
    for nom, ferme, pts in (("BOUCLE", True, catmull(BOUCLE, True, droits=[(a, b) for l, a, b in DROITS if l == "BOUCLE"])), ("PONT", False, [tuple(p) for p in PONT_RUES])):
        pts = adoucir(reechantillonner(pts, ferme), ferme, nom)
        pts = reechantillonner(pts, ferme)
        cumul, total = cumul_de(pts, ferme)
        zs = hauteurs_boucle(pts, cumul, total) if ferme else hauteurs_pont(cumul, total)
        lignes[nom] = dict(pts=pts, cumul=cumul, total=total, ferme=ferme, z=zs, genre=genres(nom, pts, zs, cumul))
        if nom == "PONT":
            lignes[nom]["genre"] = ["ARCHE" if any(a <= s <= b for a, b in ARCHES) else g
                                    for s, g in zip(cumul, lignes[nom]["genre"])]
    gares = []
    for nom, ligne, milieu, longueur in GARES:
        d = lignes[ligne]
        s = s_de(d["pts"], d["cumul"], milieu)
        p, t = a_la_distance(d["pts"], d["cumul"], d["total"], d["ferme"], s)
        gares.append(dict(Name=nom, ligne=ligne, s_m=round(s, 2), x_m=round(p[0], 2), y_m=round(p[1], 2),
                          z_m=round(a_z(d, s), 2), lacet_deg=round(math.degrees(math.atan2(t[1], t[0])), 2), longueur_m=longueur))
    return lignes, gares


def sous_un_quai(gares):
    """Vrai si p n'est pas sous l'emprise des escaliers d'une gare (les appuis des quais sont modélisés avec la gare)."""
    def garder(ligne, p):
        for g in gares:
            if math.dist(p, (g["x_m"], g["y_m"])) < g["longueur_m"] / 2 + 3:
                return False
        return True
    return garder


def controler(lignes, gares, appuis, rates):
    ok = True
    for nom, d in lignes.items():
        r = rayons(d["pts"], d["ferme"])
        pentes = [abs(d["z"][i + 1] - d["z"][i]) / PAS for i in range(len(d["z"]) - 1)]
        basses = set()
        for p, z, g in zip(d["pts"], d["z"], d["genre"]):
            if g == "TUNNEL":
                continue
            rue = chaussee(p, 0.5)
            if rue and z - TABLIER - RELIEF.hauteur(p) < LIBRE:
                basses.add((rue, round(z, 1), round(p[0]), round(p[1])))
        n = {k: round(d["genre"].count(k) * PAS) for k in ("VIADUC", "REMBLAI", "SOL", "TUNNEL")}
        print(f"{nom} : {d['total']:.0f} m ; {n} ; rayon mini {min(r):.0f} m ; pente maxi {max(pentes) * 100:.1f} %")
        if basses:
            ok = False
            print(f"   RUES SOUS {LIBRE} m : {len(basses)} {sorted(basses)[:12]}")
    ote = {}
    for d in lignes.values():
        for p, g in zip(d["pts"], d["genre"]):
            if g == "TUNNEL":
                continue
            for b in batiments_pres(p, 5.0):
                ote[b["Name"]] = (b["quartier"], b["usage"], b["rdc"], b["lieu"])
    print(f"bâtiments dans le couloir : {len(ote)} ; lieux utiles : {sorted(v[3] for v in ote.values() if v[3])}")
    for k, v in sorted(ote.items()):
        print("  ", k, v[:3])
    print(f"appuis : {len(appuis)} dont {sum(a['genre'] == 'PORTIQUE' for a in appuis)} portiques ; ratés : {len(rates)} {rates[:8]}")
    for g in gares:        # le quai est droit : la voie doit l'être aussi, sinon les voitures mordent dedans
        a = math.radians(g["lacet_deg"])
        ecart = 0.0
        for p in lignes[g["ligne"]]["pts"]:
            dx, dy = p[0] - g["x_m"], p[1] - g["y_m"]
            u, w = dx * math.cos(a) + dy * math.sin(a), -dx * math.sin(a) + dy * math.cos(a)
            if abs(u) <= g["longueur_m"] / 2 and abs(w) < 8:
                ecart = max(ecart, abs(w))
        if ecart > 0.1:
            ok = False
            print(f"   QUAI TORDU : {g['Name']}, la voie s'écarte de {ecart:.2f} m")
    for g in gares:
        print(f"arrêt {g['Name']} : s = {g['s_m']} m, ({g['x_m']} ; {g['y_m']}), z {g['z_m']}, cap {g['lacet_deg']}")
    return ok and not rates, ote


def oter_vitres(noms):
    """Les vitres cassables des immeubles ôtés quittent Vitres.csv (sinon elles flotteraient). Sans effet la seconde fois."""
    ote = [H.emprise(b) for b in BATIMENTS if b["Name"] in noms]
    autres = [H.emprise(b) for b in BATIMENTS if b["Name"] not in noms]
    chemin = DONNEES / "Vitres.csv"
    lignes = chemin.read_bytes().splitlines(keepends=True)
    tete = lignes[0].decode("utf-8-sig").strip().split(",")
    ix, iy = tete.index("x_cm"), tete.index("y_cm")

    def sienne(ligne):
        cases = ligne.decode("utf-8").split(",")
        x, y = float(cases[ix]) / 100, float(cases[iy]) / 100
        return any(H.dans(e, x, y, 0.6) for e in ote) and not any(H.dans(e, x, y, 0.1) for e in autres)

    garde = [lignes[0]] + [x for x in lignes[1:] if not x.strip() or not sienne(x)]
    if len(garde) != len(lignes):
        chemin.write_bytes(b"".join(garde))
    print(f"vitres ôtées avec les immeubles : {len(lignes) - len(garde)}")


def ecrire(nom, lignes):
    with open(DONNEES / nom, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(lignes[0].keys()), lineterminator="\r\n")
        w.writeheader()
        w.writerows(lignes)


def main():
    lignes, gares = construire()
    appuis, rates = piliers(lignes, sous_un_quai(gares))
    ok, ote = controler(lignes, gares, appuis, rates)
    if "--essai" in sys.argv:
        return
    voie = []
    for nom, d in lignes.items():
        for i, (p, z, g) in enumerate(zip(d["pts"], d["z"], d["genre"])):
            voie.append(dict(Name=f"{nom}_{i:04d}", ligne=nom, x_m=round(p[0], 3), y_m=round(p[1], 3), z_m=round(z, 3), genre=g))
    ecrire("Train_Voie.csv", voie)
    ecrire("Train_Gares.csv", gares)
    ecrire("Train_Piliers.csv", appuis)
    ecrire("Train_Rames.csv", [dict(Name=n, ligne=l, voitures=v, vitesse_kmh=k, acceleration_ms2=a, arret_s=s, decalage=dc)
                               for n, l, v, k, a, s, dc in RAMES])
    ecrire("Train_Demolitions.csv", [dict(Name=k, quartier=v[0], usage=v[1]) for k, v in sorted(ote.items())])
    oter_vitres(set(ote))
    print("TABLEAUX ÉCRITS" + ("" if ok else " (avec des contrôles en échec)"))


if __name__ == "__main__":
    main()
