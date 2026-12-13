"""Vérifie un intérieur avant toute construction (fiche TASKS/TM3i-interieurs.md, S1, S6, S8, S13) : pur Python.

  python -I -B Tools/interieurs/verifier.py [TABAC]

Contrôles (chiffres de l'étude, C1 à C15) :
  - plafond (C1) ; largeur des portes (C2) ;
  - chemin principal de 2,00 m (C3) : de l'entrée au comptoir, puis du passage à la porte de service ;
  - chaque repère atteignable par un agent de 34 cm de rayon (C15), depuis la rue ;
  - 1,5 m libres devant chaque objectif de la fouille (accord du 06/11) ;
  - au moins 2 couvertures d'au moins 1,05 m (S13, session commerces) ;
  - fuite du gérant : du comptoir à la porte de service sans quitter la zone du personnel (S13) ;
  - les repères du dedans sont dans l'emprise ; aucun meuble dans le débattement d'une porte.
Écrit Saved/Claude/TM3i/verif_<TYPE>.txt et un plan vu de dessus, verif_<TYPE>.svg. Code de sortie 1 si ROUGE.
"""
import math
import os
import sys
from collections import deque

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disposition as DP  # noqa: E402

SORTIE = os.path.join(DP.RACINE, "Saved", "Claude", "TM3i")
PAS = 0.05                     # taille d'une case de la grille (m)
COULOIR = 2.00                 # C3 : chemin principal
PORTE_ENTREE_MIN = 1.40        # C2
PORTE_SERVICE_MIN = 1.10       # C2
COUVERTURE_MIN = 1.05          # S13
DEVANT_OBJECTIF = 1.5          # accord avec la fouille (portée E 2 m, cône de 40°)
LARGEUR_OBJECTIF = 0.8         # objectif gris de la fouille : 0,8 x 0,6 x 1,0 m
OBJECTIFS = ("CAISSE", "COFFRE", "RESERVE", "COFFRE_BUREAU", "PORTE", "STOCK", "RAYON")   # RAYON : pharmacie (07/11)
DEHORS = ("RIDEAU", "PANNEAU", "TERRASSE_SORTIE")
JEU_OBJET = 0.10              # C19 : un objet de pack tient dans sa place à 10 cm près (07/11)
MENACE_PORTEE = 8.0            # menacer l'employé : 8 m au plus (GAME_DESIGN.md §4, décision du créateur du 07/11)
MARGE_RUE = 2.5                # bande de trottoir et de ruelle autour de l'emprise, pour les chemins vers dehors


class Grille:
    def __init__(self, p):
        self.p = p
        self.x0, self.y0 = -p.D / 2 - MARGE_RUE, -p.W / 2 - MARGE_RUE
        self.nx = int(round((p.D + 2 * MARGE_RUE) / PAS))
        self.ny = int(round((p.W + 2 * MARGE_RUE) / PAS))
        self.bloque = bytearray(self.nx * self.ny)
        # dehors, autour de l'emprise : les murs extérieurs de la carte sont les nôtres (MUR d'épaisseur) ; rien d'autre
        for b in p.boites:
            if b.role in DP.BLOQUANTS and b.z0 < 1.0:
                self._remplir(b.x0, b.y0, b.x1, b.y1, self.bloque, 1)

    def case(self, x, y):
        return int((x - self.x0) / PAS), int((y - self.y0) / PAS)

    def centre(self, i, j):
        return self.x0 + (i + 0.5) * PAS, self.y0 + (j + 0.5) * PAS

    def _remplir(self, xa, ya, xb, yb, tab, v):
        i0, j0 = self.case(xa, ya)
        i1, j1 = self.case(xb - 1e-9, yb - 1e-9)
        for i in range(max(0, i0), min(self.nx, i1 + 1)):
            base = i * self.ny
            for j in range(max(0, j0), min(self.ny, j1 + 1)):
                tab[base + j] = v

    def gonfle(self, rayon):
        """Les cases où un disque de ce rayon ne passe pas (obstacles grossis du rayon) ; gardées par rayon."""
        if not hasattr(self, "_gonfles"):
            self._gonfles = {}
        if rayon not in self._gonfles:
            self._gonfles[rayon] = self._gonfle(rayon)
        return self._gonfles[rayon]

    def libre(self, x, y, rayon):
        i, j = self.case(x, y)
        return 0 <= i < self.nx and 0 <= j < self.ny and not self.gonfle(rayon)[i * self.ny + j]

    def _gonfle(self, rayon):
        r = int(math.ceil(rayon / PAS))
        g = bytearray(self.bloque)
        pleines = [(i, j) for i in range(self.nx) for j in range(self.ny) if self.bloque[i * self.ny + j]]
        disque = [(di, dj) for di in range(-r, r + 1) for dj in range(-r, r + 1) if (di * di + dj * dj) * PAS * PAS <= rayon * rayon]
        for i, j in pleines:
            # seulement les bords : une case pleine entourée de pleines n'ajoute rien
            if all(0 <= i + a < self.nx and 0 <= j + b < self.ny and self.bloque[(i + a) * self.ny + j + b]
                   for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                continue
            for di, dj in disque:
                a, b = i + di, j + dj
                if 0 <= a < self.nx and 0 <= b < self.ny:
                    g[a * self.ny + b] = 1
        return g

    def chemin(self, depart, arrivee, rayon, interdit=None):
        """Chemin (liste de cases) d'un disque de ce rayon, ou None. `interdit(x, y)` : cases refusées en plus."""
        g = self.gonfle(rayon)
        a, b = self.case(*depart), self.case(*arrivee)
        for c in (a, b):
            if not (0 <= c[0] < self.nx and 0 <= c[1] < self.ny):
                return None
        libre = lambda i, j: not g[i * self.ny + j] and (interdit is None or not interdit(*self.centre(i, j)))   # noqa: E731
        if not libre(*a) or not libre(*b):
            return None
        prec = {a: None}
        file = deque([a])
        while file:
            c = file.popleft()
            if c == b:
                ch = []
                while c:
                    ch.append(c)
                    c = prec[c]
                return ch[::-1]
            for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                n = (c[0] + di, c[1] + dj)
                if 0 <= n[0] < self.nx and 0 <= n[1] < self.ny and n not in prec and libre(*n):
                    prec[n] = c
                    file.append(n)
        return None


def _rep(p, nom):
    for r in p.reperes:
        if r.nom == nom:
            return r
    raise KeyError(nom)


def _devant(r, dist):
    a = math.radians(r.lacet)
    return r.x + dist * math.cos(a), r.y + dist * math.sin(a)


def _sortie_des_meubles(p, x, y, lacet):
    """Distance, le long du lacet, jusqu'à sortir des meubles qui bloquent (objet posé sur un comptoir, un coffre...)."""
    a = math.radians(lacet)
    for k in range(0, 41):
        d = k * 0.05
        px, py = x + d * math.cos(a), y + d * math.sin(a)
        if not any(b.role in DP.BLOQUANTS and b.z0 < 1.0 and b.x0 < px < b.x1 and b.y0 < py < b.y1 for b in p.boites):
            return d
    return 2.0


def _place_devant(gr, r, rayon):
    """Le premier point, devant le repère, où l'agent tient debout (on atteint l'objet en s'y tenant)."""
    a = math.radians(r.lacet)
    for k in range(0, 31):
        d = k * 0.05
        px, py = r.x + d * math.cos(a), r.y + d * math.sin(a)
        if gr.libre(px, py, rayon):
            return px, py
    return r.x, r.y


def _tailles_objets():
    """Tailles réelles des objets des packs (m), relevées dans Unreal (Tools/interieurs/unreal/lire_packs.py)."""
    chemin = os.path.join(DP.DATA, "Tailles_Objets.csv")
    if not os.path.exists(chemin):
        return {}
    import csv
    with open(chemin, newline="", encoding="utf-8") as f:
        return {l["maillage"]: (float(l["taille_x_cm"]) / 100, float(l["taille_y_cm"]) / 100, float(l["taille_z_cm"]) / 100)
                for l in csv.DictReader(f)}


def _vue_libre(p, a, b, pas=0.02):
    """Rien entre deux points (murs, meubles, décor), sauf le sol et le plafond."""
    n = int(math.dist(a, b) / pas)
    for k in range(1, n):
        x, y, z = (a[i] + (b[i] - a[i]) * k / n for i in range(3))
        for bx in p.boites:
            if bx.role in ("SOL", "PLAFOND"):
                continue
            if bx.x0 < x < bx.x1 and bx.y0 < y < bx.y1 and bx.z0 < z < bx.z1:
                return False
    return True


def _proche_libre(gr, x, y, rayon, rmax=0.6):
    """Le point le plus proche de (x, y), à rmax au plus, où un disque de ce rayon tient (bout d'un couloir près d'une porte,
    plus étroite que le couloir)."""
    meilleur = None
    n = int(rmax / PAS)
    for di in range(-n, n + 1):
        for dj in range(-n, n + 1):
            d2 = (di * di + dj * dj) * PAS * PAS
            if d2 <= rmax * rmax and gr.libre(x + di * PAS, y + dj * PAS, rayon) and (meilleur is None or d2 < meilleur[0]):
                meilleur = (d2, x + di * PAS, y + dj * PAS)
    return (meilleur[1], meilleur[2]) if meilleur else (x, y)


def verifier(p):
    """Liste de (ok, texte) ; et les chemins trouvés, pour le dessin."""
    res, chemins = [], {}
    gr = Grille(p)
    x0, y0, x1, y1 = p.interieur()
    res.append((abs(p.H - float(DP.gabarits()[p.type]["hauteur_sous_plafond_m"])) < 1e-6, f"plafond {p.H:.2f} m (C1)"))
    for o in p.ouvertures:
        if o.genre == "PORTE_AVANT":
            res.append((o.largeur >= PORTE_ENTREE_MIN - 1e-6, f"{o.nom} : {o.largeur:.2f} m (C2 : {PORTE_ENTREE_MIN} m au moins)"))
        elif o.genre == "PORTE_SERVICE":
            res.append((o.largeur >= PORTE_SERVICE_MIN - 1e-6, f"{o.nom} : {o.largeur:.2f} m (C2 : {PORTE_SERVICE_MIN} m au moins)"))
    # points de départ dehors : devant l'entrée (trottoir) et devant la porte de service (ruelle)
    entree, service = _rep(p, "PORTE_ENTREE"), _rep(p, "PORTE_SERVICE")
    rue = _devant(entree, 1.2)
    ruelle = _devant(service, 1.2)
    dedans_entree = _devant(entree, -0.9)
    dedans_service = _devant(service, -1.05)
    # 1. chemin principal de 2,00 m : entrée -> file d'attente devant la caisse -> passage -> 1 m avant la porte de service
    file_ = _rep(p, "FILE_1")
    r_couloir = COULOIR / 2 - PAS
    dedans_service = _proche_libre(gr, *dedans_service, r_couloir)
    for nom, a, b in (("entrée -> FILE_1", dedans_entree, (file_.x, file_.y)),
                      ("FILE_1 -> porte de service", (file_.x, file_.y), dedans_service)):
        ch = gr.chemin(a, b, r_couloir)
        chemins[nom] = ch
        res.append((ch is not None, f"chemin principal {nom} : largeur {COULOIR:.2f} m (C3)"))
    # 2. chaque repère du dedans est dans l'emprise et atteignable par l'agent (C15) depuis la rue
    for r in p.reperes:
        if r.nom in DEHORS:
            continue
        dans = x0 - 1e-6 <= r.x <= x1 + 1e-6 and y0 - 1e-6 <= r.y <= y1 + 1e-6
        if r.nom in ("PORTE_ENTREE", "PORTE_SERVICE", "PORTE"):
            dans = True                                     # au milieu du mur, dans l'ouverture
        res.append((dans, f"{r.nom} dans l'emprise"))
        cible = _place_devant(gr, r, DP.RAYON_AGENT)          # on atteint l'objet en se tenant devant lui
        if r.nom in ("PORTE_SERVICE", "PORTE"):
            cible = ruelle
        if r.nom == "PORTE_ENTREE":
            cible = dedans_entree
        if r.nom.startswith(("LUMIERE_", "CAMERA")):
            continue
        ch = gr.chemin(rue, cible, DP.RAYON_AGENT)
        res.append((ch is not None, f"{r.nom} atteignable depuis la rue (agent de {DP.RAYON_AGENT} m)"))
    # 3. 1,5 m libres devant chaque objectif
    for r in p.reperes:
        if r.nom not in OBJECTIFS:
            continue
        a = math.radians(r.lacet)
        ux, uy, vx, vy = math.cos(a), math.sin(a), -math.sin(a), math.cos(a)
        d0 = _sortie_des_meubles(p, r.x, r.y, r.lacet)        # la zone commence devant le meuble qui porte l'objectif
        gene = []
        for b in p.boites:
            if b.role not in DP.BLOQUANTS or b.z0 >= 1.0:
                continue
            # échantillonne la zone devant l'objectif
            for k in range(1, 16):
                for s in (-0.4, -0.2, 0.0, 0.2, 0.4):
                    px = r.x + ux * (d0 + DEVANT_OBJECTIF * k / 15) + vx * s * LARGEUR_OBJECTIF / 0.8
                    py = r.y + uy * (d0 + DEVANT_OBJECTIF * k / 15) + vy * s * LARGEUR_OBJECTIF / 0.8
                    if b.x0 < px < b.x1 and b.y0 < py < b.y1:
                        gene.append(b.nom)
                        break
                else:
                    continue
                break
        res.append((not gene, f"{r.nom} : {DEVANT_OBJECTIF} m libres devant" + (f" (gêné par {', '.join(sorted(set(gene)))})" if gene else "")))
    # 4. couvertures
    couv = [b for b in p.boites if b.role == "COUVERTURE"]
    hautes = {b.nom for b in couv if b.z1 >= COUVERTURE_MIN - 1e-6}
    reps = [r for r in p.reperes if r.nom.startswith("COUVERTURE_")]
    res.append((len(reps) >= 2, f"{len(reps)} repères de couverture (S13 : 2 au moins)"))
    res.append((len(hautes) >= 2, f"{len(hautes)} meubles de couverture d'au moins {COUVERTURE_MIN} m (S13)"))
    # 5. fuite du gérant : du comptoir à la porte de service sans quitter la zone du personnel
    zone = [(DP.Plan.pc(p, X0, Y0), DP.Plan.pc(p, X1, Y1)) for (X0, Y0, X1, Y1) in p.zone_personnel]
    if p.miroir:
        zone = [((a[0], -a[1]), (b[0], -b[1])) for a, b in zone]

    def hors_zone(x, y):
        dedans = any(min(a[0], b[0]) <= x <= max(a[0], b[0]) and min(a[1], b[1]) <= y <= max(a[1], b[1]) for a, b in zone)
        dans_emprise = x0 <= x <= x1 and y0 <= y <= y1
        return dans_emprise and not dedans
    g = _rep(p, "COMPTOIR")
    ch = gr.chemin((g.x, g.y), ruelle, DP.RAYON_AGENT, interdit=hors_zone)
    chemins["fuite du gérant"] = ch
    res.append((ch is not None, "fuite du gérant : COMPTOIR -> PORTE_SERVICE -> dehors sans passer devant la caisse (S13)"))
    # 6. l'arme du gérant (étui) se voit depuis l'entrée, à hauteur d'yeux (session commerces, T06c O11)
    arme = [r for r in p.reperes if r.nom == "ARME_GERANT"]
    if arme:
        a_ = arme[0]
        oeil = (dedans_entree[0], dedans_entree[1], DP.HAUTEUR_YEUX)
        res.append((_vue_libre(p, oeil, (a_.x, a_.y, a_.z + 0.1)), "ARME_GERANT visible depuis l'entrée, à hauteur d'yeux"))
    # 6 bis. menacer l'employé (GAME_DESIGN.md §4, décision du créateur du 07/11) : depuis l'entrée, le bandit tient en joue
    # l'employé du comptoir, à 8 m au plus, sans rien entre eux (yeux du bandit à 1,65 m, torse de l'employé à 1,40 m)
    g = _rep(p, "COMPTOIR")
    d = math.dist(dedans_entree, (g.x, g.y))
    vu = _vue_libre(p, (dedans_entree[0], dedans_entree[1], DP.HAUTEUR_YEUX), (g.x, g.y, 1.4))
    res.append((d <= MENACE_PORTEE + 1e-6 and vu,
                f"employé au COMPTOIR tenu en joue depuis l'entrée : {d:.1f} m (8 m au plus), " + ("vu" if vu else "caché")))
    # 6 ter. chaque objet de pack a son maillage dans Content (fiche §2 bis, packs du 07/11)
    tailles = _tailles_objets()
    for m in DP.mobilier(p):
        res.append((os.path.exists(DP.chemin_uasset(m.maillage)), f"mobilier {m.nom} : {m.maillage} présent dans Content"))
        t = tailles.get(m.maillage)
        if t and m.dx > 0:
            # C19 : l'objet (taille réelle relevée dans Unreal, Data/Interieurs/Tailles_Objets.csv) tient dans sa place à 10 cm près,
            # tourné au lacet de la place (au mieux d'un quart de tour : la face avant d'un pack n'est pas connue d'avance)
            a = math.radians(m.lacet)
            ecarts = []
            for ex, ey in ((t[0], t[1]), (t[1], t[0])):
                lx = abs(math.cos(a)) * ex + abs(math.sin(a)) * ey
                ly = abs(math.sin(a)) * ex + abs(math.cos(a)) * ey
                ecarts.append(max(abs(lx - m.dx), abs(ly - m.dy), abs(t[2] - m.dz)))
            e = min(ecarts)
            res.append((e <= JEU_OBJET + 1e-6, f"mobilier {m.nom} : tient dans sa place à {e * 100:.0f} cm près (C19 : 10 cm)"))
    # 7. aucun meuble dans le débattement des portes
    for bt in p.battants:
        gene = []
        for b in p.boites:
            if b.role not in ("MEUBLE", "COUVERTURE") or b.z0 >= 2.0:
                continue
            for k in range(0, 91, 10):
                ang = math.radians(bt.lacet + DP.ecart_angle(bt.lacet, bt.lacet_ouvert) * k / 90.0)
                for f in (0.3, 0.6, 1.0):
                    px, py = bt.x + bt.largeur * f * math.cos(ang), bt.y + bt.largeur * f * math.sin(ang)
                    if b.x0 < px < b.x1 and b.y0 < py < b.y1:
                        gene.append(b.nom)
        res.append((not gene, f"{bt.nom} : débattement libre" + (f" (gêné par {', '.join(sorted(set(gene)))})" if gene else "")))
    return res, chemins, gr


def dessin(p, chemins, gr, chemin_svg):
    """Plan vu de dessus en SVG : rue en bas (façade avant), comme le croquis."""
    k = 60.0                                                # pixels par mètre
    m = MARGE_RUE

    def P(x, y):                                            # repère commun -> image (façade en bas, ruelle à gauche)
        return ((p.W / 2 + m - y) * k, (x + p.D / 2 + m) * k)
    w, h = (p.W + 2 * m) * k, (p.D + 2 * m) * k
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w:.0f} {h:.0f}" width="{w:.0f}" height="{h:.0f}" '
           'font-family="Arial" font-size="11">', f'<rect width="{w:.0f}" height="{h:.0f}" fill="#e7e1d4"/>']
    couleurs = {"SOL": "#fbf7ee", "MUR": "#3a3633", "MEUBLE": "#b48d63", "COUVERTURE": "#7a5a3a", "DECOR": "#d9c7a6"}
    for role in ("SOL", "DECOR", "MEUBLE", "COUVERTURE", "MUR"):
        for b in p.boites:
            if b.role != role:
                continue
            (ax, ay), (bx, by) = P(b.x0, b.y1), P(b.x1, b.y0)
            out.append(f'<rect x="{min(ax, bx):.1f}" y="{min(ay, by):.1f}" width="{abs(bx - ax):.1f}" height="{abs(by - ay):.1f}" '
                       f'fill="{couleurs[role]}" opacity="{0.9 if role != "SOL" else 1}"/>')
    for o in p.ouvertures:
        if o.genre == "RIDEAU":
            continue
        if o.face in ("AVANT", "ARRIERE"):
            x = p.D / 2 if o.face == "AVANT" else -p.D / 2
            a, b = P(x, o.centre - o.largeur / 2), P(x, o.centre + o.largeur / 2)
        else:
            y = p.W / 2 if o.face == "DROITE" else -p.W / 2
            a, b = P(o.centre - o.largeur / 2, y), P(o.centre + o.largeur / 2, y)
        c = "#9fd0e6" if o.verre and o.genre == "VITRINE" else "#f26a1b"
        out.append(f'<line x1="{a[0]:.1f}" y1="{a[1]:.1f}" x2="{b[0]:.1f}" y2="{b[1]:.1f}" stroke="{c}" stroke-width="6"/>')
    teintes = {"entrée -> FILE_1": "#1f4fb8", "FILE_1 -> porte de service": "#1f4fb8",
               "fuite du gérant": "#c0392b"}
    for nom, ch in chemins.items():
        if not ch:
            continue
        pts = " ".join("{:.1f},{:.1f}".format(*P(*gr.centre(i, j))) for i, j in ch[::4])
        out.append(f'<polyline points="{pts}" fill="none" stroke="{teintes.get(nom, "#333")}" stroke-width="3" '
                   f'stroke-dasharray="8 5" opacity="0.8"/>')
    for r in p.reperes:
        x, y = P(r.x, r.y)
        a = math.radians(r.lacet)
        dx, dy = P(r.x + 0.35 * math.cos(a), r.y + 0.35 * math.sin(a))
        out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="4" fill="#1f4fb8"/><line x1="{x:.1f}" y1="{y:.1f}" x2="{dx:.1f}" '
                   f'y2="{dy:.1f}" stroke="#1f4fb8" stroke-width="1.5"/>'
                   f'<text x="{x + 6:.1f}" y="{y - 4:.1f}" fill="#22252b">{r.nom}</text>')
    out.append("</svg>")
    os.makedirs(os.path.dirname(chemin_svg), exist_ok=True)
    with open(chemin_svg, "w", encoding="utf-8") as f:
        f.write("\n".join(out))


def main():
    types = [a for a in sys.argv[1:] if not a.startswith("-")] or list(DP.PLANS)
    rouge = False
    for t in types:
        for variante, p in (("base", DP.PLANS[t]()), ("miroir", DP.miroir(DP.PLANS[t]()))):
            res, chemins, gr = verifier(p)
            ko = [txt for ok, txt in res if not ok]
            lignes = [("OK    " if ok else "ROUGE ") + txt for ok, txt in res]
            verdict = "VERT" if not ko else "ROUGE"
            rouge |= bool(ko)
            os.makedirs(SORTIE, exist_ok=True)
            with open(os.path.join(SORTIE, f"verif_{t}_{variante}.txt"), "w", encoding="utf-8") as f:
                f.write("\n".join(lignes + [f"{t} ({variante}) : {verdict} ({len(res) - len(ko)}/{len(res)})"]) + "\n")
            dessin(p, chemins, gr, os.path.join(SORTIE, f"verif_{t}_{variante}.svg"))
            for txt in ko:
                print("ROUGE", t, variante, txt)
            print(f"{t} ({variante}) : {verdict} ({len(res) - len(ko)}/{len(res)})")
    return 1 if rouge else 0


if __name__ == "__main__":
    sys.exit(main())
