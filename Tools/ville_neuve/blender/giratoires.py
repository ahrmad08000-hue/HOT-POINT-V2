"""Les ronds-points (fiche TASKS/TM3-ville-neuve.md, TM3g ; image d'ambiance 3 : rond-point fleuri de la zone commerciale) : butte
de gazon au centre, massifs de fleurs, rochers, un arbre. Les îlots au centre d'un rond-point n'ont ni immeuble ni parking
(batiments.py, voitures.py appellent au_centre()).
"""
import math
import os
import random

import commun as C
import plan as P
import sol as S

C.MATIERES.update({"VN_Fleur_Jaune": ("#E8C23A", 0.8, 0.0)})
ARC = (-310.0, 700.0)        # 13/11 soir : centre de la place de l'Arc (Routes.csv, PLACE_ARC) ; l'Arc remplace l'arbre du milieu


def centres(plan):
    """(centre, rayon de l'anneau, demi-largeur de la chaussée) de chaque rond-point (routes de type GIRATOIRE)."""
    sortie = []
    for t in plan.troncons:
        if t.type.nom != "GIRATOIRE":
            continue
        pts = t.points
        cx = sum(p[0] for p in pts) / len(pts)
        cy = sum(p[1] for p in pts) / len(pts)
        r = sum(math.hypot(p[0] - cx, p[1] - cy) for p in pts) / len(pts)
        sortie.append(((cx, cy), r, t.type.chaussee / 2))
    return sortie


def au_centre(plan, p):
    """Vrai si p est dans l'île centrale d'un rond-point."""
    return any(math.hypot(p[0] - c[0], p[1] - c[1]) < r - demi for c, r, demi in centres(plan))


def arbres_rue_temoin(plan, rue="VIEILLE_VILLE_004", ecart_min=5.0):
    """14/11 (chef, image 3 : « un grand arbre qui déborde sur la rue ») : dans la rue témoin, un platane (arbre du pack City du
    créateur, Packs.csv) dans chacun des deux plus grands trous entre les façades, de chaque côté, en retrait du trottoir."""
    import batiments as B
    t = plan.par_nom.get(rue)
    if t is None:
        return []
    pts = t.points
    s = P.longueurs(pts)

    def projeter(q):
        meilleur = None
        for i in range(len(pts) - 1):
            a, b = pts[i], pts[i + 1]
            dx, dy = b[0] - a[0], b[1] - a[1]
            L2 = dx * dx + dy * dy or 1e-9
            u = max(0.0, min(1.0, ((q[0] - a[0]) * dx + (q[1] - a[1]) * dy) / L2))
            px, py = a[0] + dx * u, a[1] + dy * u
            d = math.hypot(q[0] - px, q[1] - py)
            if meilleur is None or d < meilleur[0]:
                cote = 1 if (dx * (q[1] - a[1]) - dy * (q[0] - a[0])) > 0 else -1
                meilleur = (d, s[i] + u * math.sqrt(L2), cote)
        return meilleur
    occupe = {1: [], -1: []}
    for b in B.DERNIER.get("batiments", []):
        l = math.radians(b["lacet"])
        n = (math.cos(l), math.sin(l))
        u = (-n[1], n[0])
        c = (b["x"] + n[0] * b["profondeur"] / 2, b["y"] + n[1] * b["profondeur"] / 2)
        ends = [projeter((c[0] + u[0] * k * b["longueur"] / 2, c[1] + u[1] * k * b["longueur"] / 2)) for k in (-1, 1)]
        if max(e[0] for e in ends) < 12.0 and ends[0][2] == ends[1][2]:
            occupe[ends[0][2]].append(tuple(sorted((ends[0][1], ends[1][1]))))
    sortie = []
    retrait = t.type.chaussee / 2 + t.type.bord + 1.8
    for cote in (1, -1):
        iv = sorted(occupe[cote])
        trous, k = [], 6.0
        for a_, b_ in iv:
            if a_ - k >= ecart_min:
                trous.append((a_ - k, k, a_))
            k = max(k, b_)
        if s[-1] - 6.0 - k >= ecart_min:
            trous.append((s[-1] - 6.0 - k, k, s[-1] - 6.0))
        for _, a_, b_ in sorted(trous, reverse=True)[:2]:
            km = (a_ + b_) / 2
            p = F_point(pts, s, km)
            q = F_point(pts, s, min(s[-1], km + 1.0))
            ux, uy = q[0] - p[0], q[1] - p[1]
            nn = math.hypot(ux, uy) or 1.0
            gx, gy = -uy / nn, ux / nn                     # même côté que projeter() (signe du produit vectoriel)
            x, y = p[0] + cote * gx * retrait, p[1] + cote * gy * retrait
            sortie.append(("PLATANE", x, y, plan.relief.hauteur((x, y)) + S.H_TROTTOIR, (km * 37.0) % 360.0, 1.25))
    return sortie


def F_point(pts, s, k):
    """Le point à l'abscisse k d'une ligne (s : abscisses cumulées)."""
    for i in range(len(pts) - 1):
        if s[i + 1] >= k:
            u = (k - s[i]) / ((s[i + 1] - s[i]) or 1e-9)
            return (pts[i][0] + (pts[i + 1][0] - pts[i][0]) * u, pts[i][1] + (pts[i + 1][1] - pts[i][1]) * u)
    return tuple(pts[-1][:2])


def construire(plan, coll):
    from marine import Maille
    rng = random.Random(33)
    arbres = []
    nb = 0
    for c, r, demi in centres(plan):
        ri = r - demi - 2.2                                 # l'anneau est fait de cordes : marge (relevé du 06/11)
        z0 = plan.relief.hauteur(c) + S.H_TROTTOIR
        # butte : anneaux concentriques, 1 m au centre
        butte = Maille()
        n, anneaux = 36, 6
        def pt(k, a):
            rr = ri * k / anneaux
            return (c[0] + rr * math.cos(2 * math.pi * a / n), c[1] + rr * math.sin(2 * math.pi * a / n),
                    z0 + 0.05 + 1.0 * (1 - (k / anneaux) ** 2))
        for k in range(anneaux):
            for a in range(n):
                if k == 0:
                    butte.face([pt(0, 0), pt(1, a), pt(1, a + 1)], "VN_Herbe_Parc")
                else:
                    butte.face([pt(k, a), pt(k + 1, a), pt(k + 1, a + 1), pt(k, a + 1)], "VN_Herbe_Parc")
        butte.objet(f"VN_Ouvrages_Giratoire_{nb + 1}", coll)
        # massifs de fleurs (sans collision) et rochers
        fleurs = Maille()
        for _ in range(420):
            rr = ri * math.sqrt(rng.uniform(0.25, 0.85))
            a = rng.uniform(0, 2 * math.pi)
            x, y = c[0] + rr * math.cos(a), c[1] + rr * math.sin(a)
            z = z0 + 0.05 + 1.0 * (1 - (rr / ri) ** 2) + rng.uniform(0.15, 0.4)
            s = rng.uniform(0.09, 0.16)
            nom = rng.choice(["VN_Fleur_Rose", "VN_Fleur_Fuchsia", "VN_Fleur_Blanche", "VN_Fleur_Jaune", "VN_Feuille_Bac"])
            fleurs.boite_xy(x, y, s, z - s, z + s, nom)
        for k in range(4):
            a = 2 * math.pi * k / 4 + rng.uniform(-0.3, 0.3)
            rr = ri * 0.55
            fleurs.rocher((c[0] + rr * math.cos(a), c[1] + rr * math.sin(a)), rng.uniform(0.8, 1.4),
                          z0 + 0.05 + 1.0 * (1 - 0.3) + 0.2, "VN_Roche", rng)
        fleurs.objet(f"VN_Decor_Fleurs_Giratoire_{nb + 1}", coll)
        lacet_arbre = rng.uniform(0, 360)
        if math.hypot(c[0] - ARC[0], c[1] - ARC[1]) > 5.0:  # 13/11 soir : au centre de la place de l'Arc, l'Arc (batiments.monuments)
            arbres.append(("FEUILLU", c[0], c[1], z0 + 1.0, lacet_arbre, 1.1))
        nb += 1
    arbres += arbres_rue_temoin(plan)
    with open(os.path.join(C.SORTIE, "arbres.csv"), "a", newline="", encoding="utf-8") as f:
        for g, x, y, z, l, e in arbres:
            f.write(f"{g},{round(x, 2)},{round(y, 2)},{round(z, 2)},{round(l, 1)},{round(e, 2)}\n")
    return {"ronds_points": nb}
