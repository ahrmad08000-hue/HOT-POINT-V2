"""24/12 : des fenêtres sur les côtés aveugles et dégagés des immeubles du kit (acteur VN_Pignons).
Le kit (facades_kit.py) laisse toujours ses côtés droit et gauche pleins (« mitoyens ») ; aux angles de rue et sur les cours, on
voyait de grands murs nus. Premier essai du 24/12 rejeté : il partait de nos anciens murs cuits, que le kit recouvre déjà.

  python -I -B Tools/ville_neuve/pignons.py   puis, dans l'éditeur ouvert : import pignons ; pignons.appliquer()"""
import collections
import json
import math
import os

ICI = os.path.dirname(os.path.abspath(__file__))
DOSSIER = os.path.join(os.path.dirname(os.path.dirname(ICI)), "Saved", "Claude", "TM6")
ETAGE = 3.1


def murs(sections, matieres=None):
    """{(xa, ya, xb, yb, nx, ny): [(z bas, z haut, matière)]} en m ; n vers l'extérieur (sens des triangles cuits)."""
    vus = collections.defaultdict(set)
    for nom, secs in sections.items():
        if "Batiments" not in nom:
            continue
        for mat, v, t in secs:
            if matieres and mat not in matieres:
                continue
            for i in range(0, len(t), 3):
                p = [v[k] for k in t[i:i + 3]]
                xy = sorted({(round(q[0] / 100, 2), round(q[1] / 100, 2)) for q in p})
                if len(xy) != 2 or math.dist(*xy) < 0.3:
                    continue
                a, b = [p[1][k] - p[0][k] for k in range(3)], [p[2][k] - p[0][k] for k in range(3)]
                nx, ny = b[1] * a[2] - b[2] * a[1], b[2] * a[0] - b[0] * a[2]
                l = math.hypot(nx, ny)
                if l < 1:
                    continue
                z = [q[2] / 100 for q in p]
                vus[(*xy[0], *xy[1], round(nx / l, 3), round(ny / l, 3))].add((round(min(z), 2), round(max(z), 2), mat))
    return vus


def cotes_du_kit(FK):
    """[(immeuble, pierre ?, coin gauche vu du dehors (x, y), X du mur, vers dehors, longueur, z bas, z du 1er étage, étages,
    hauteur d'étage, données de couleur)] : les murs aveugles du kit (côtés « droite » et « gauche », pièces Etage_Plein ou Mur_Uni)."""
    sortie = []
    axe = FK.RC.troncon(FK.RC.RUE)
    for r, t0, t1 in FK.choisir():
        pierre = bool(axe and FK.RC.borde(r, axe))
        pieces = FK.RC.pieces_monde(r, t0, t1, axe) if pierre else FK.pieces_monde(r, t0, t1)
        par = collections.defaultdict(list)
        for piece, pos, lacet, ech, mur, accent, sal in pieces:
            if piece == ("Mur_Uni" if pierre else "Etage_Plein"):
                par[round(lacet % 360, 1)].append((pos, ech, FK.lineaire(mur) + FK.lineaire(accent) + [sal]))
        for lacet, q in par.items():
            a = math.radians(lacet)
            x_ = (math.cos(a), math.sin(a))
            n = (-x_[1], x_[0])         # +Y de la pièce dans Unreal = dehors (rayon du 24/12 : -Y rentrait dans le mur)
            if not pierre:
                zs = sorted({round(p[0][2], 1) for p in q})
                rang = [p for p in q if abs(p[0][2] - zs[0]) < 1]
                # au fond de l'immeuble, une travée sur deux a déjà sa fenêtre : ce n'est pas un côté aveugle
                n_fen = sum(1 for p in pieces if p[0] == "Etage_Fenetre" and abs((p[2] - lacet + 180) % 360 - 180) < 1)
                if n_fen:
                    continue
                largeur = rang[0][1][0] * 3.0
                g = min(rang, key=lambda p: p[0][0] * x_[0] + p[0][1] * x_[1])
                h = (zs[1] - zs[0]) / 100 if len(zs) > 1 else ETAGE
                sortie.append((r["Name"], False, (g[0][0] / 100, g[0][1] / 100), x_, n, largeur * len(rang), zs[0] / 100 - 4.5,
                               zs[0] / 100, len(zs), h, g[2]))
            else:
                for pos, ech, d in q:
                    import pierre as PI
                    k = int((ech[2] - 0.3) // PI.H)            # le mur monte jusqu'au toit : seulement les étages droits
                    k = min(k, int((ech[2] - PI.H_CORNICHE - PI.H_MANSART + 0.05) // PI.H))
                    haut = pos[2] / 100 + ech[2] - PI.H_CORNICHE - PI.H_MANSART
                    if k >= 2:
                        sortie.append((r["Name"], True, (pos[0] / 100, pos[1] / 100), x_, n, ech[0], pos[2] / 100, haut - (k - 1) * PI.H,
                                       k - 1, PI.H, d))
    return sortie


def degage(tous_cuits, rects, nom, p, n, z):
    """Rien devant ce point du mur, à la hauteur z, sur 2 m : ni mur bâti (rayon), ni emprise d'un autre immeuble."""
    for (i, j) in {(int((p[0] + n[0] * d) // 10), int((p[1] + n[1] * d) // 10)) for d in (0.1, 2.0)}:
        for q, a, b in tous_cuits.get((i, j), ()):
            if not a <= z <= b:
                continue
            ex, ey = q[2] - q[0], q[3] - q[1]
            det = n[0] * -ey + n[1] * ex
            if abs(det) < 1e-6:
                continue
            wx, wy = q[0] - p[0], q[1] - p[1]
            t, s = (wx * -ey + wy * ex) / det, (n[0] * wy - n[1] * wx) / det
            if 0.05 < t < 2.0 and 0 <= s <= 1:
                return False
        for autre, (cx, cy, nx, ny, hp, hl), haut in rects.get((i, j), ()):
            if autre == nom or haut < z:
                continue
            for d in (0.5, 1.2):
                dx, dy = p[0] + n[0] * d - cx, p[1] + n[1] * d - cy
                if abs(dx * nx + dy * ny) < hp + 0.9 and abs(-dx * ny + dy * nx) < hl:
                    return False
    return True


DEVANT_M = 0.37             # les fenêtres du kit rentrent de 30 cm dans leur mur : l'habillage passe devant le mur aveugle
BORD_M = 0.7                # l'habillage laisse voir les pierres d'angle : un léger avant-corps
COURT_M = 5.0
ACTEUR = "VN_Pignons"


def calculer(sections):
    """{pièce du kit: [[x, y, z cm, lacet, ex, ey, ez, 8 nombres]]} : un avant-corps à fenêtres, aux couleurs de l'immeuble, sur chaque
    côté aveugle dégagé (à partir de l'étage où le voisin s'arrête) ; en bas, un mur plein : aucune fausse porte."""
    import sys
    sys.path.insert(0, ICI)
    import facades_kit as FK
    grille = collections.defaultdict(list)
    for k, zs in murs(sections).items():
        for i in range(int(min(k[0], k[2]) // 10), int(max(k[0], k[2]) // 10) + 1):
            for j in range(int(min(k[1], k[3]) // 10), int(max(k[1], k[3]) // 10) + 1):
                grille[i, j].append((k, min(z[0] for z in zs), max(z[1] for z in zs)))
    rects = collections.defaultdict(list)
    for r in FK.lire():
        q = FK._rect(r)
        R = math.hypot(q[4], q[5]) + 1
        for i in range(int((q[0] - R) // 10), int((q[0] + R) // 10) + 1):
            for j in range(int((q[1] - R) // 10), int((q[1] + R) // 10) + 1):
                rects[i, j].append((r["Name"], q, float(r["z_m"]) + float(r["hauteur_m"])))
    poses, bilan = collections.defaultdict(list), collections.Counter()

    def poser(piece, x, y, z, lacet, ech, donnees):
        h = math.modf(abs(math.sin(x * 1.27 + y * 3.11 + z * 4.73) * 43758.5453))[0]
        poses[piece].append([round(v, 3) for v in (x * 100, y * 100, z * 100, lacet, *ech, *donnees, h)])

    for nom, pierre, g, x_, n, long_, sol, z1er, etages, h, d in cotes_du_kit(FK):
        bilan["côtés"] += 1
        L = long_ - 2 * BORD_M
        if L < 4:
            continue
        g = (g[0] + x_[0] * BORD_M, g[1] + x_[1] * BORD_M)
        # le plus grand morceau dégagé jusqu'en haut (rues en escalier : souvent les premiers mètres seulement), 2,2 m au moins
        nc = int(L / 0.5) + 1
        colonnes = [(g[0] + x_[0] * t * L / (nc - 1), g[1] + x_[1] * t * L / (nc - 1)) for t in range(nc)]
        libre = [[degage(grille, rects, nom, p, n, z1er + e * h + 0.4) for p in colonnes] for e in range(etages)]
        choix = (0, 0, 0, 0)                                   # surface, étage, première et dernière colonne
        for e in range(etages):
            a = None
            for t in range(nc + 1):
                ok = t < nc and all(libre[f][t] for f in range(e, etages))
                if ok and a is None:
                    a = t
                elif not ok and a is not None:
                    if (t - 1 - a) * L / (nc - 1) >= 2.2:
                        choix = max(choix, ((t - 1 - a) * (etages - e), e, a, t - 1))
                    a = None
        if not choix[0]:
            bilan["cachés"] += 1
            continue
        _, debut, a, b = choix
        g, L = colonnes[a], (b - a) * L / (nc - 1)
        au_sol = debut == 0 and all(degage(grille, rects, nom, p, n, sol + 1.5) for p in colonnes[a:b + 1])
        if L < COURT_M:                                        # l'habillage mordrait sur la façade voisine (photo 50) : du lierre, plat
            if au_sol:
                la = math.degrees(math.atan2(x_[1], x_[0]))
                for k in range(int(L // 2.1)):
                    c = (g[0] + x_[0] * (2.1 * k + 0.1) + n[0] * 0.06, g[1] + x_[1] * (2.1 * k + 0.1) + n[1] * 0.06)
                    poser("Lierre", *c, sol - 0.05, la, (1, 1, 1), d)
                    poser("Lierre", c[0] + x_[0] * 0.25, c[1] + x_[1] * 0.25, sol + 2.2, la, (0.8, 1, 0.8), d)
                bilan["lierre"] += 1
            continue
        lacet = math.degrees(math.atan2(x_[1], x_[0]))
        o = (g[0] + n[0] * DEVANT_M, g[1] + n[1] * DEVANT_M)
        nb = max(1, round(L / 3.0))
        ex = L / nb / 3.0
        plein, fen = ("Pierre_Plein", "Pierre_Fenetre") if pierre else ("Etage_Plein", "Etage_Fenetre")
        for e in range(debut, etages):
            for i in range(nb):
                p = (o[0] + x_[0] * i * L / nb, o[1] + x_[1] * i * L / nb)
                poser(fen if i % 2 == (0 if nb % 2 else e % 2) or nb == 1 else plein, *p, z1er + e * h, lacet, (ex, 1, 1), d)
        bas, haut = z1er + debut * h, z1er + etages * h
        if au_sol:
            poser("Mur_Uni", *o, sol, lacet, (L, 1, bas - sol), d)
        pied = sol if au_sol else bas
        # retours : pas de jour entre l'habillage et le mur
        fin = (o[0] + x_[0] * L, o[1] + x_[1] * L)
        poser("Mur_Uni", g[0], g[1], pied, math.degrees(math.atan2(n[1], n[0])), (DEVANT_M, 1, haut - pied), d)
        poser("Mur_Uni", *fin, pied, math.degrees(math.atan2(-n[1], -n[0])), (DEVANT_M, 1, haut - pied), d)
        poser("Bandeau", *o, bas, lacet, (L / 3.0, 1, 1), d)
        if pierre:
            poser("Bandeau", *o, haut, lacet, (L / 3.0, 1, 1), d)
        bilan["habillés jusqu'au sol" if au_sol else "habillés en haut"] += 1
    return poses, bilan


def appliquer():
    import unreal as u
    import instances
    with open(os.path.join(DOSSIER, "pignons.json")) as f:
        poses = json.load(f)
    return instances.appliquer(u, ACTEUR, {k: dict(maillage="/Game/VilleNeuve/Facades/Pieces/SM_FAC_" + k, collision=k != "Lierre",
                                                   ombre=False, fin=0, poses=v) for k, v in poses.items()})


if __name__ == "__main__":
    poses, bilan = calculer(json.load(open(os.path.join(DOSSIER, "sol.json"))))
    with open(os.path.join(DOSSIER, "pignons.json"), "w") as f:
        json.dump(poses, f)
    print(dict(bilan), {k: len(v) for k, v in poses.items()})
