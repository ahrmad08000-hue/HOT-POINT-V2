"""TG7 (27/12) : les morceaux d'anciens murs peints à plat restés visibles entre les façades du kit (angles d'îlots, pans coupés) reçoivent
eux aussi de vraies façades (acteur VN_Fac_Raccords). Python pur ; pose par poser_raccords.py.

  python -I -B Tools/ville_neuve/raccords.py      # lit Saved/Claude/TV5/sol.json et obj.json (relever_quartiers.py)

Chaque côté d'immeuble du centre est parcouru tous les 40 cm : un ancien mur est « visible » si rien ne passe devant à moins de 2,6 m, ni une
façade du kit, ni un autre bâtiment. (Le relevé donne des noms de matières décalés : seule la géométrie sert.) Les façades neuves sont posées dans le même plan que celles du kit (0,9 m devant l'ancien mur) et se rejoignent aux
angles. Couleur : celle de la façade du kit la plus proche, pour que l'angle fasse partie de l'immeuble."""
import collections
import csv
import json
import math
import os
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(os.path.dirname(ICI))
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import facades_kit as FK  # noqa: E402
import pignons as PG  # noqa: E402
import plan as P  # noqa: E402
import vues_rues as PV  # noqa: E402

DEC, RDC, ET = FK.DECALAGE_M, 4.5, 3.1
GR = 10.0


def cases(x0, y0, x1, y1, m=0.0):
    for i in range(int((min(x0, x1) - m) // GR), int((max(x0, x1) + m) // GR) + 1):
        for j in range(int((min(y0, y1) - m) // GR), int((max(y0, y1) + m) // GR) + 1):
            yield i, j


def croise(p, n, seg, portee):
    ex, ey = seg[2] - seg[0], seg[3] - seg[1]
    det = n[0] * -ey + n[1] * ex
    if abs(det) < 1e-6:
        return None
    wx, wy = seg[0] - p[0], seg[1] - p[1]
    t, s = (wx * -ey + wy * ex) / det, (n[0] * wy - n[1] * wx) / det
    return t if 0.05 < t < portee and -0.02 <= s <= 1.02 else None


def main():
    sol = json.load(open(os.path.join(R, "Saved/Claude/TV5/sol.json")))
    obj = json.load(open(os.path.join(R, "Saved/Claude/TV5/obj.json")))["VN_Fac_Kit"]
    tous = PG.murs(sol)
    grille = collections.defaultdict(list)                       # obstacles : murs cuits et façades du kit
    for k, zs in tous.items():
        e = (k[:4], min(z[0] for z in zs), max(z[1] for z in zs), None)
        for c in cases(*k[:4]):
            grille[c].append(e)
    kit = []
    for nom, _, _, _, liste in obj:
        n = nom[7:]
        if not n.startswith(("Etage_", "RDC_V", "RDC_P", "RDC_F", "Pierre_", "Mur_Uni")) or n in ("RDC_Pilastre",):
            continue
        for x, y, z, lacet, sx, sy, sz in liste:
            a, L = math.radians(lacet), (1.0 if n == "Mur_Uni" else 3.0) * sx
            q = (x / 100, y / 100, x / 100 + math.cos(a) * L, y / 100 + math.sin(a) * L)
            h = sz if n == "Mur_Uni" else (RDC if n.startswith("RDC") else ET) * sz
            e = (q, z / 100, z / 100 + h, n)
            kit.append(e)
            for c in cases(*q):
                grille[c].append(e)
    # les couleurs du kit, et les lieux de jeu à ne pas toucher
    teintes, table = [], FK.lire()
    axe = FK.RC.troncon(FK.RC.RUE)
    for r, t0, t1 in FK.choisir(table):
        if axe and FK.RC.borde(r, axe):
            continue
        for piece, pos, lacet, ech, mur, accent, sal in FK.pieces_monde(r, t0, t1):
            if piece.startswith("RDC_"):
                teintes.append((pos[0] / 100, pos[1] / 100, mur, accent, sal))
    lieux = [(float(l["x_m"]), float(l["y_m"])) for l in csv.DictReader(open(os.path.join(R, "Data/VilleNeuve/Lieux_VilleNeuve.csv"), encoding="utf-8-sig"))]
    lieux += [(float(l["x_m"]), float(l["y_m"])) for l in csv.DictReader(open(os.path.join(R, "Data/VilleNeuve/PointsApparition.csv"), encoding="utf-8-sig"))]
    ville = P.Plan()
    axes = [(p, q, t.type.chaussee / 2) for t in ville.troncons for p, q in zip(t.points, t.points[1:])]
    compte, segs = collections.Counter(), []
    # à quel immeuble du centre appartient un point de mur
    rects = [(r, FK._rect(r)) for r in table]
    parcase = collections.defaultdict(list)
    for r, q in rects:
        m_ = math.hypot(q[4], q[5]) + 9
        for c in cases(q[0] - m_, q[1] - m_, q[0] + m_, q[1] + m_):
            parcase[c].append((r, q))

    def immeuble(p, n):
        # aux angles des îlots, l'immeuble bâti dépasse de 5 à 8 m le rectangle de la table : le plus proche, de préférence de même orientation
        mieux = None
        for r, (cx, cy, nx, ny, hp, hl) in parcase.get((int(p[0] // GR), int(p[1] // GR)), ()):
            dx, dy = p[0] - cx, p[1] - cy
            e = max(abs(dx * nx + dy * ny) - hp, abs(-dx * ny + dy * nx) - hl)
            e = max(e, 0.0) + (0.0 if max(abs(n[0] * nx + n[1] * ny), abs(n[1] * nx - n[0] * ny)) > 0.97 else 3.0)
            if e < 8.5 and (mieux is None or e < mieux[0]):
                mieux = (e, r)
        return mieux[1] if mieux else None

    # regarder depuis les rues : tous les 7 m, 120 directions, à la hauteur du premier étage ; le premier mur touché est celui que voit le joueur
    touches = collections.defaultdict(lambda: collections.defaultdict(int))
    for t in ville.troncons:
        if t.type.nom in ("AUTOROUTE", "PISTE", "LACET", "ROUTE"):
            continue
        s_ = P.longueurs(t.points)
        for i in range(int(s_[-1] // 7) + 1):
            o = PV._au(t, min(0.999, i * 7 / max(s_[-1], 1)))
            z = ville.relief.hauteur(o) + 6.3
            for d in range(120):
                v = (math.cos(d * math.pi / 60), math.sin(d * math.pi / 60))
                proche = None
                for pas in range(0, 6):
                    p0 = (o[0] + v[0] * 9 * pas, o[1] + v[1] * 9 * pas)
                    vus_ = {(int((p0[0] + v[0] * w) // GR), int((p0[1] + v[1] * w) // GR)) for w in (0, 3, 6, 9)}
                    for c in vus_:
                        for e in grille.get(c, ()):
                            if e[1] <= z <= e[2]:
                                h = croise(o, v, e[0], 60)
                                if h is not None and (proche is None or h < proche[0]):
                                    proche = (h, e)
                    if proche and proche[0] <= 9 * (pas + 1):
                        break
                if proche and proche[1][3] is None:
                    e, h = proche[1], proche[0]
                    x_, y_ = o[0] + v[0] * h, o[1] + v[1] * h
                    touches[e[0]][round(math.dist((x_, y_), e[0][:2]) / 0.5)] += 1
    # réunir les morceaux d'un même plan
    lignes = collections.defaultdict(list)
    for q, coups in touches.items():
        ex, ey = q[2] - q[0], q[3] - q[1]
        l = math.hypot(ex, ey)
        n = next((k[4:] for k in tous if k[:4] == q), None)
        if l < 0.25 or n is None:
            continue
        x_ = (n[1], -n[0])
        t0, t1 = sorted((q[0] * x_[0] + q[1] * x_[1], q[2] * x_[0] + q[3] * x_[1]))
        lignes[(round(math.degrees(math.atan2(n[1], n[0])) / 2), round((q[0] * n[0] + q[1] * n[1]) / 0.3))].append((t0, t1, n, q, sum(coups.values())))
    for cle, liste in lignes.items():
        liste.sort(key=lambda e: e[0])
        paquets = []
        for e in liste:
            if paquets and e[0] - paquets[-1][1] < 0.6:
                paquets[-1][1] = max(paquets[-1][1], e[1])
                paquets[-1][2].append(e)
            else:
                paquets.append([e[0], e[1], [e]])
        for t0, t1, morceaux in paquets:
            coups = sum(e[4] for e in morceaux)
            n = morceaux[0][2]
            x_, off = (n[1], -n[0]), morceaux[0][3][0] * n[0] + morceaux[0][3][1] * n[1]
            # le mur est souvent long mais couvert en partie par le kit : ne garder que ce qui est à découvert
            nb, d = max(2, int((t1 - t0) / 0.25)), None
            for i in range(nb + 1):
                t = t0 + (t1 - t0) * (i + 0.5) / nb
                p = (x_[0] * t + n[0] * off, x_[1] * t + n[1] * off)
                r = immeuble((p[0] - n[0] * 0.2, p[1] - n[1] * 0.2), n) if i < nb else None
                ok = False
                if r is not None and r["style"] in FK.STYLES and not r.get("lieu"):
                    z = float(r["z_m"]) + 6.2
                    ok = not any(e[3] is not None and e[1] <= z <= e[2] and (croise(p, n, e[0], 2.2) is not None or croise((p[0] - n[0] * 0.6, p[1] - n[1] * 0.6), n, e[0], 0.7) is not None)
                                 for c in cases(p[0] - n[0], p[1] - n[1], p[0] + n[0] * 2.3, p[1] + n[1] * 2.3) for e in grille.get(c, ()))
                    qui = r
                if ok and d is None:
                    d, chez = t - (t1 - t0) / nb / 2, qui
                elif not ok and d is not None:
                    fin = min(t1, t - (t1 - t0) / nb / 2)
                    if fin - d >= 0.7 and coups >= 2:
                        z0 = float(chez["z_m"])
                        reel = max(z[1] for e in morceaux for z in tous.get(next((k for k in tous if k[:4] == e[3]), None), [(0, 0, 0)]))
                        niv = min(int(chez["niveaux"]) - 1, int((reel - z0 - RDC + 0.9) // ET))      # le mur bâti est parfois plus bas que la table
                        if niv < 1:
                            d = None
                            continue
                        segs.append(dict(nom=chez["Name"], g=(x_[0] * d + n[0] * off, x_[1] * d + n[1] * off), x=x_, n=n, L=fin - d, z=z0,
                                         etages=niv, haut=z0 + RDC + ET * niv, coups=coups))
                    d = None
    print("murs vus des rues :", len(touches), "; à couvrir :", len(segs), round(sum(s["L"] for s in segs)), "m")
    # sur la chaussée ou devant un lieu : on n'avance pas
    garde, boutiques = [], [e for e in kit if e[3].startswith(("RDC_V", "RDC_Porte", "Pierre_"))]
    segs.sort(key=lambda s: -s["L"])
    fiches = {r["Name"]: r for r in table}
    for s in segs:
        if axe and FK.RC.borde(fiches[s["nom"]], axe):        # la rue modèle a ses propres maisons, sur la pente
            compte["rue modèle"] += 1
            continue
        c = (s["g"][0] + s["x"][0] * s["L"] / 2 + s["n"][0] * DEC, s["g"][1] + s["x"][1] * s["L"] / 2 + s["n"][1] * DEC)
        s["dec"] = DEC
        # dans une ruelle ou près d'un lieu de jeu : au ras de l'ancien mur (36 cm : juste de quoi cacher ses fenêtres peintes)
        if any(math.dist(c, l) < 7.0 for l in lieux) or any(_seg(c, a, b) < demi + 0.7 for a, b, demi in axes):
            s["dec"] = 0.36
            c = (c[0] - s["n"][0] * (DEC - 0.36), c[1] - s["n"][1] * (DEC - 0.36))
            compte["au ras"] += 1
            if any(math.dist(c, l) < 2.5 for l in lieux) or any(_seg(c, a, b) < demi + 0.1 for a, b, demi in axes):
                compte["laissé"] += 1
                continue
        mi = (s["g"][0] + s["x"][0] * s["L"] / 2, s["g"][1] + s["x"][1] * s["L"] / 2)
        # jamais devant une vraie devanture du kit, ni deux fois le même mur (l'ancien plan en a parfois deux à 30 cm l'un de l'autre)
        points = [(s["g"][0] + s["x"][0] * s["L"] * u + s["n"][0] * s["dec"], s["g"][1] + s["x"][1] * s["L"] * u + s["n"][1] * s["dec"]) for u in (0.08, 0.35, 0.65, 0.92)]
        if any(e[1] <= s["z"] + 1.5 <= e[2] and any(croise(q, (-s["n"][0], -s["n"][1]), e[0], 3.4) is not None for q in points) for e in boutiques
               if math.dist(e[0][:2], mi) < s["L"] + 9):
            compte["devant une boutique"] += 1
            continue
        if any(abs(o_["n"][0] * s["n"][0] + o_["n"][1] * s["n"][1] - 1) < 0.02 and abs((mi[0] - o_["g"][0]) * s["n"][0] + (mi[1] - o_["g"][1]) * s["n"][1]) < 1.3
               and -0.2 < (mi[0] - o_["g"][0]) * o_["x"][0] + (mi[1] - o_["g"][1]) * o_["x"][1] < o_["L"] + 0.2 for o_ in garde):
            compte["double"] += 1
            continue
        garde.append(s)
    # les bouts se rejoignent dans le plan des façades : on prolonge ou raccourcit jusqu'au plan voisin
    plans = [((e[0][0], e[0][1]), (e[0][2], e[0][3])) for e in kit]
    for s in garde:
        o = (s["g"][0] + s["n"][0] * s["dec"], s["g"][1] + s["n"][1] * s["dec"])
        s["plan"] = (o, (o[0] + s["x"][0] * s["L"], o[1] + s["x"][1] * s["L"]))
    plans += [s["plan"] for s in garde]
    for s in garde:
        o, f_ = s["plan"]
        bornes = [0.0, s["L"]]
        for k, bout in ((0, o), (1, f_)):
            mieux = None
            for a, b in plans:
                if (a, b) == s["plan"] or min(math.dist(a, bout), math.dist(b, bout)) > 1.7:
                    continue
                ex, ey = b[0] - a[0], b[1] - a[1]
                det = s["x"][0] * -ey + s["x"][1] * ex
                if abs(det) < 0.25 * math.hypot(ex, ey):
                    continue
                wx, wy = a[0] - o[0], a[1] - o[1]
                t = (wx * -ey + wy * ex) / det
                u = (s["x"][0] * wy - s["x"][1] * wx) / det
                if abs(t - bornes[k]) < 1.3 and -1.3 < u * math.hypot(ex, ey) < math.hypot(ex, ey) + 1.3 and (mieux is None or abs(t - bornes[k]) < abs(mieux - bornes[k])):
                    mieux = t
            if mieux is not None:
                s["b%d" % k] = mieux
        s["t0"], s["t1"] = s.get("b0", 0.0), s.get("b1", s["L"])
    poses = collections.defaultdict(list)
    for s in garde:
        L = s["t1"] - s["t0"]
        if L < 0.8:
            compte["ferme par le voisin"] += 1
            continue
        o = (s["plan"][0][0] + s["x"][0] * s["t0"], s["plan"][0][1] + s["x"][1] * s["t0"])
        mur, accent, sal = min(teintes, key=lambda q: math.dist(q[:2], o))[2:]
        lacet = math.degrees(math.atan2(s["x"][1], s["x"][0]))
        nb = max(1, round(L / 3.0))
        ex = L / nb / 3.0

        def poser(piece, t, z, e=(1.0, 1.0, 1.0), recul=0.0):
            x, y = o[0] + s["x"][0] * t - s["n"][0] * recul, o[1] + s["x"][1] * t - s["n"][1] * recul
            h = math.modf(abs(math.sin(x * 1.27 + y * 3.11 + z * 4.73) * 43758.5453))[0]
            poses[piece].append([round(v, 4) for v in (x * 100, y * 100, z * 100, lacet, *e, *FK.lineaire(mur), *FK.lineaire(accent), sal, h)])
        fen = ex * 3.0 >= 1.75
        for i in range(nb):
            t = i * L / nb
            poser("RDC_Fenetre" if fen and (nb == 1 or i % 2 == (nb % 2 == 0)) else "RDC_Plein", t, s["z"], (ex, 1, 1))
            poser("Bandeau", t, s["z"] + RDC, (ex, 1, 1))
            poser("Couronnement", t, s["haut"], (ex, 1, 1))
            for e in range(s["etages"]):
                nom = "Etage_Plein" if not fen else "Etage_Noble" if e == 0 and s["etages"] >= 2 else "Etage_Attique" if e == s["etages"] - 1 and s["etages"] >= 3 else "Etage_Fenetre"
                poser(nom, t, s["z"] + RDC + ET * e, (ex, 1, 1))
        # rue en pente : un soubassement descend jusqu'au trottoir, sinon la façade flotte
        bas = min(ville.relief.hauteur((o[0] + s["x"][0] * L * u, o[1] + s["x"][1] * L * u)) for u in (0.0, 0.5, 1.0)) - 0.12
        if bas < s["z"] - 0.42:
            poser("Mur_Uni", 0.0, bas, (L, 1, s["z"] - bas + 0.02), recul=0.02)
            compte["soubassements"] += 1
        poser("Toit_Dalle", 0.0, s["haut"] + 0.30, (L, s["dec"] + 0.4, 1))
        for t, sens in ((0.0, 0), (L, 1)):                        # retour plein à un bout qui ne touche aucun voisin : jamais de jour derrière
            if ("b%d" % sens) not in s:
                q = (o[0] + s["x"][0] * t, o[1] + s["x"][1] * t)
                la = math.degrees(math.atan2(-s["n"][1], -s["n"][0])) if sens else math.degrees(math.atan2(s["n"][1], s["n"][0]))
                g = q if sens else (q[0] - s["n"][0] * s["dec"], q[1] - s["n"][1] * s["dec"])
                ch = [round(v, 6) for v in (*FK.lineaire(mur), *FK.lineaire(accent), sal, 0.5)]

                def libre(piece, p, z, lac, e=(1.0, 1.0, 1.0)):
                    poses[piece].append([round(v, 4) for v in (p[0] * 100, p[1] * 100, z * 100, lac, *e)] + ch)
                # le côté : de vrais étages pleins, resserrés (un seul mur étiré sur 15 m avait l'air d'une planche), et la chaîne d'angle
                k_ = s["dec"] / 3.0
                libre("RDC_Plein", g, s["z"], la, (k_, 1, 1))
                libre("Couronnement", g, s["haut"], la, (k_, 1, 1))
                for e in range(s["etages"]):
                    libre("Etage_Plein", g, s["z"] + RDC + ET * e, la, (k_, 1, 1))
                if s["dec"] > 0.5:
                    lac = la if sens else lacet
                    libre("Angle_RDC", q, s["z"], lac)
                    libre("Bandeau_Angle", q, s["z"] + RDC, lac)
                    libre("Couronnement_Angle", q, s["haut"], lac)
                    for e in range(s["etages"]):
                        libre("Angle_Etage", q, s["z"] + RDC + ET * e, lac)
        compte["poses"] += 1
        compte["metres"] += round(L)
    print(dict(compte), {k: len(v) for k, v in poses.items()})
    json.dump(poses, open(os.path.join(R, "Saved/Claude/TG7/raccords.json"), "w"))
    json.dump([dict(nom=s["nom"], c=s["plan"], z=s["z"], t0=s["t0"], t1=s["t1"]) for s in garde], open(os.path.join(R, "Saved/Claude/TG7/raccords_liste.json"), "w"))


def _seg(p, a, b):
    l2 = (b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2 or 1e-9
    k = max(0, min(1, ((p[0] - a[0]) * (b[0] - a[0]) + (p[1] - a[1]) * (b[1] - a[1])) / l2))
    return math.dist(p, (a[0] + k * (b[0] - a[0]), a[1] + k * (b[1] - a[1])))


if __name__ == "__main__":
    main()
