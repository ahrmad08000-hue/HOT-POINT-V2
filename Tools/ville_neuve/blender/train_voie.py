"""DA8 (31/12) : la voie du train, le viaduc, le pont, les trois gares et la galerie (fiche TASKS/DA8-train.md). Tout vient des
tableaux Data/VilleNeuve/Train_*.csv (voie_train.py), en repère du plan (x nord, y est, mètres ; posé dans Blender en (x, -y, z)).

  BLENDER_USER_EXTENSIONS=<dossier vide> blender -b --factory-startup --python Tools/ville_neuve/blender/train_voie.py -- [options]
  --fbx <dossier>    VN_Train_<morceau>.fbx (vu), VN_Train_<morceau>_Collision.fbx (coque), VN_Train_Murs.fbx (murs invisibles)
  --fbx écrit aussi emprises.json : ce que poser_train.py doit dégager (quais, escaliers, pieds des appuis)
  --rendu <dossier>  images de contrôle

Charte DA3 : formes épaisses, arêtes arrondies, pierre claire, brique sombre, métal vert pétrole, verre."""
import csv
import json
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).parent))
import commun as C  # noqa: E402
import gare as G  # noqa: E402
import voie_train as V  # noqa: E402

DONNEES = Path(C.RACINE) / "Data" / "VilleNeuve"
G.MATIERES.update({
    "VN_Train_Beton": ("#B3AFA6", 0.85, 0.0, 0.0),
    "VN_Train_Pierre": ("#CFC8B8", 0.8, 0.0, 0.0),
    "VN_Train_Brique": ("#8A4B3A", 0.85, 0.0, 0.0),
    "VN_Train_Ballast": ("#77716A", 0.95, 0.0, 0.0),
    "VN_Train_Traverse": ("#55453A", 0.9, 0.0, 0.0),
    "VN_Train_Rail": ("#6E7377", 0.35, 0.8, 0.0),
    "VN_Train_Vert": ("#2F6459", 0.4, 0.45, 0.0),
    "VN_Train_Noir": ("#26282B", 0.5, 0.0, 0.0),
    "VN_Train_Bois": ("#8A6242", 0.6, 0.0, 0.0),
    "VN_Train_Dalle": ("#B9B2A4", 0.85, 0.0, 0.0),
    "VN_Train_Bande": ("#E7DCC3", 0.7, 0.0, 0.0),
    "VN_Train_Lampe": ("#FFD59A", 0.6, 0.0, 3.0),
    "VN_Train_Nuit": ("#08080B", 1.0, 0.0, 0.0),
    "VN_Train_Verre": ("#8FB6CC", 0.08, 0.3, 0.0),
})
P = "VN_Train_"
QUAI = 1.05             # dessus du quai au-dessus du rail : le plancher des voitures
MORCEAU = 300.0         # longueur d'un morceau de voie [m]


def lire(nom):
    with open(DONNEES / nom, encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def sol(x, y):
    return -9.0 if V.FLEUVE.sur_lit((x, y)) else V.RELIEF.hauteur((x, y))


class Morceau:
    """Un bout de la ville : ce qu'on voit (chanfreiné), les détails fins (sans chanfrein) et la coque de collision."""

    def __init__(self):
        self.vu, self.fin, self.dur = G.Atelier(), G.Atelier(), G.Atelier()


MORCEAUX = {}
MURS = G.Atelier()      # murs invisibles : arrêtent les gens, pas les balles


def morceau(nom):
    if nom not in MORCEAUX:
        MORCEAUX[nom] = Morceau()
    return MORCEAUX[nom]


# ---------------------------------------------------------------- outils de volumes
def solide(a, pts, faces, mat):
    """Sommets en repère du plan ; les normales sont remises vers l'extérieur."""
    bm = a._bm(P + mat)
    vs = [bm.verts.new((x, -y, z)) for x, y, z in pts]
    neuves = [bm.faces.new([vs[i] for i in f]) for f in faces]
    bmesh.ops.recalc_face_normals(bm, faces=neuves)


def ruban(a, cadres, profil, mat):
    """profil [(l, h)] (ou une fonction du cadre) balayé le long de cadres [(x, y, z, nx, ny)], bouché aux deux bouts."""
    if len(cadres) < 2:
        return
    pts, n = [], None
    for x, y, z, nx, ny in cadres:
        pr = profil((x, y, z, nx, ny)) if callable(profil) else profil
        n = len(pr)
        pts += [(x + nx * l, y + ny * l, z + h) for l, h in pr]
    faces = []
    for i in range(len(cadres) - 1):
        a0, b0 = i * n, (i + 1) * n
        faces += [(a0 + k, a0 + (k + 1) % n, b0 + (k + 1) % n, b0 + k) for k in range(n)]
    faces.append(tuple(range(n)))
    faces.append(tuple(range(len(pts) - 1, len(pts) - n - 1, -1)))
    solide(a, pts, faces, mat)


class Repere:
    """Un repère posé : u le long de la voie, w à gauche (les mêmes signes que voie_train.py)."""

    def __init__(self, x, y, lacet_deg, z=0.0):
        t = math.radians(lacet_deg)
        self.x, self.y, self.z = x, y, z
        self.t = (math.cos(t), math.sin(t))
        self.n = (-math.sin(t), math.cos(t))

    def p(self, u, w):
        return (self.x + self.t[0] * u + self.n[0] * w, self.y + self.t[1] * u + self.n[1] * w)

    def boite(self, a, u0, u1, w0, w1, z0, z1, mat):
        u0, u1 = sorted((u0, u1))
        w0, w1 = sorted((w0, w1))
        if u1 - u0 < 0.005 or w1 - w0 < 0.005 or z1 - z0 < 0.005:
            return
        c = [self.p(u0, w0), self.p(u1, w0), self.p(u1, w1), self.p(u0, w1)]
        pts = [(x, y, z0) for x, y in c] + [(x, y, z1) for x, y in c]
        solide(a, pts, [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], mat)

    def extrude_u(self, a, profil, u0, u1, mat):
        """profil [(w, z)] extrudé le long de u."""
        n = len(profil)
        pts = [(*self.p(u0, w), z) for w, z in profil] + [(*self.p(u1, w), z) for w, z in profil]
        faces = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))]
        faces += [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)]
        solide(a, pts, faces, mat)

    def extrude_w(self, a, profil, w0, w1, mat):
        """profil [(u, z)] extrudé le long de w."""
        n = len(profil)
        pts = [(*self.p(u, w0), z) for u, z in profil] + [(*self.p(u, w1), z) for u, z in profil]
        faces = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))]
        faces += [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)]
        solide(a, pts, faces, mat)

    def prisme(self, a, u, w, r, z0, z1, mat, cotes=10, r1=None):
        r1 = r if r1 is None else r1
        cx, cy = self.p(u, w)
        angles = [2 * math.pi * (i + 0.5) / cotes for i in range(cotes)]
        pts = [(cx + r * math.cos(t), cy + r * math.sin(t), z0) for t in angles]
        pts += [(cx + r1 * math.cos(t), cy + r1 * math.sin(t), z1) for t in angles]
        faces = [tuple(range(cotes)), tuple(range(2 * cotes - 1, cotes - 1, -1))]
        faces += [(i, (i + 1) % cotes, (i + 1) % cotes + cotes, i + cotes) for i in range(cotes)]
        solide(a, pts, faces, mat)


# ---------------------------------------------------------------- les emprises des quais et des escaliers
EMPRISES = []       # (Repere, u0, u1, w0, w1) : ni parapet ni clôture là-dedans
ESCALIERS = []      # les mêmes rectangles, pour les volées : rien ne doit y rester
PIEDS = []          # (x, y, rayon) de tout ce qui touche le sol


def dans_une_emprise(x, y):
    for r, u0, u1, w0, w1 in EMPRISES:
        dx, dy = x - r.x, y - r.y
        u, w = dx * r.t[0] + dy * r.t[1], dx * r.n[0] + dy * r.n[1]
        if u0 < u < u1 and w0 < w < w1:
            return True
    return False


# ---------------------------------------------------------------- la voie
def lignes():
    out = {}
    for r in lire("Train_Voie.csv"):
        out.setdefault(r["ligne"], []).append((float(r["x_m"]), float(r["y_m"]), float(r["z_m"]), r["genre"]))
    return out


class Ligne:
    def __init__(self, nom, pts):
        self.nom, self.pts, self.n = nom, pts, len(pts)
        self.ferme = nom == "BOUCLE"
        self.cumul = [0.0]
        for a, b in zip(pts, pts[1:]):
            self.cumul.append(self.cumul[-1] + math.dist(a[:2], b[:2]))

    def cadre(self, i):
        x, y, z, _ = self.pts[i % self.n]
        a = self.pts[(i - 1) % self.n] if self.ferme or i > 0 else self.pts[0]
        b = self.pts[(i + 1) % self.n] if self.ferme or i < self.n - 1 else self.pts[-1]
        tx, ty = b[0] - a[0], b[1] - a[1]
        d = math.hypot(tx, ty) or 1.0
        return (x, y, z, -ty / d, tx / d)

    def repere(self, s):
        """Le repère de la voie à la distance s (z = haut du rail)."""
        i = max(k for k in range(self.n) if self.cumul[k] <= max(s, 0.0))
        a, b = self.pts[i], self.pts[min(i + 1, self.n - 1)]
        t = (s - self.cumul[i]) / (math.dist(a[:2], b[:2]) or 1.0)
        return Repere(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])),
                      a[2] + (b[2] - a[2]) * t)


def paquets(ligne, garder):
    """Les suites de tronçons (i, i+1) voulus : des listes d'indices de points."""
    suite = []
    for i in range(ligne.n - 1):
        if garder(i):
            if not suite:
                suite = [i]
            suite.append(i + 1)
        elif suite:
            yield suite
            suite = []
    if suite:
        yield suite


def bord(ligne, suite, l):
    """Les sous-suites dont le côté l n'est pas dans l'emprise d'un quai ou d'un escalier."""
    out = []
    for i, j in zip(suite, suite[1:]):
        a, b = ligne.cadre(i), ligne.cadre(j)
        libre = not (dans_une_emprise(a[0] + a[3] * l, a[1] + a[4] * l) or dans_une_emprise(b[0] + b[3] * l, b[1] + b[4] * l))
        if libre:
            if out and out[-1][-1] == i:
                out[-1].append(j)
            else:
                out.append([i, j])
    return out


def chemin(ligne, suite, pas):
    """Des repères tous les `pas` mètres le long d'une suite."""
    s = ligne.cumul[suite[0]] + pas / 2
    while s < ligne.cumul[suite[-1]]:
        yield ligne.repere(s)
        s += pas


def rails(m, ligne, suite):
    cadres = [ligne.cadre(i) for i in suite]
    for l in (-0.72, 0.72):
        ruban(m.fin, cadres, [(l - 0.04, -0.08), (l + 0.04, -0.08), (l + 0.04, 0.0), (l - 0.04, 0.0)], "Rail")
    for r in chemin(ligne, suite, 0.8):
        r.boite(m.fin, -0.13, 0.13, -1.25, 1.25, r.z - 0.17, r.z - 0.07, "Traverse")


def parapets(m, ligne, suite, mur="Brique"):
    for c in (-1, 1):
        for bout in bord(ligne, suite, c * 2.36):
            cadres = [ligne.cadre(i) for i in bout]
            ruban(m.vu, cadres, [(c * 2.22, -0.36), (c * 2.5, -0.36), (c * 2.5, 0.55), (c * 2.22, 0.55)], mur)
            ruban(m.vu, cadres, [(c * 2.16, 0.55), (c * 2.57, 0.55), (c * 2.57, 0.7), (c * 2.16, 0.7)], "Pierre")
            ruban(m.dur, cadres, [(c * 2.2, -0.36), (c * 2.52, -0.36), (c * 2.52, 0.7), (c * 2.2, 0.7)], mur)
            for r in chemin(ligne, bout, 8.0):
                r.boite(m.vu, -0.22, 0.22, c * 2.14, c * 2.6, r.z - 0.36, r.z + 0.92, "Pierre")


def voie():
    for nom, pts in lignes().items():
        ligne = Ligne(nom, pts)
        genre = [p[3] for p in pts]

        def cle(i):
            return int(ligne.cumul[i] // MORCEAU)

        for k in range(int(ligne.cumul[-1] // MORCEAU) + 1):
            m = morceau(f"{nom}_{k:02d}")
            for suite in paquets(ligne, lambda i: cle(i) == k and genre[i] in ("VIADUC", "ARCHE")):
                cadres = [ligne.cadre(i) for i in suite]
                ruban(m.vu, cadres, [(-2.5, -0.35), (2.5, -0.35), (2.5, -0.62), (1.7, -0.95), (-1.7, -0.95), (-2.5, -0.62)], "Pierre")
                ruban(m.fin, cadres, [(-1.75, -0.35), (1.75, -0.35), (1.45, -0.15), (-1.45, -0.15)], "Ballast")
                ruban(m.dur, cadres, [(-2.5, -0.15), (2.5, -0.15), (2.5, -0.95), (-2.5, -0.95)], "Pierre")
                rails(m, ligne, suite)
                parapets(m, ligne, suite)
            for suite in paquets(ligne, lambda i: cle(i) == k and genre[i] == "REMBLAI"):
                cadres = [ligne.cadre(i) for i in suite]

                def mur(c):
                    g = sol(c[0], c[1]) - c[2] - 0.3
                    return [(-2.5, g), (2.5, g), (2.5, -0.35), (-2.5, -0.35)]

                ruban(m.vu, cadres, mur, "Brique")
                ruban(m.dur, cadres, mur, "Brique")
                ruban(m.fin, cadres, [(-1.75, -0.35), (1.75, -0.35), (1.45, -0.15), (-1.45, -0.15)], "Ballast")
                rails(m, ligne, suite)
                parapets(m, ligne, suite, "Pierre")
            for suite in paquets(ligne, lambda i: cle(i) == k and genre[i] == "SOL"):
                cadres = [ligne.cadre(i) for i in suite]

                def lit(c):
                    g = sol(c[0], c[1]) - c[2] - 0.15
                    return [(-2.1, g), (2.1, g), (1.45, -0.15), (-1.45, -0.15)]

                ruban(m.fin, cadres, lit, "Ballast")
                ruban(m.dur, cadres, lit, "Ballast")
                rails(m, ligne, suite)
                for c in (-1, 1):
                    for bout in bord(ligne, suite, c * 2.7):
                        cs = [ligne.cadre(i) for i in bout]
                        for h in (0.55, 1.1):
                            def lisse(cd, h=h, c=c):
                                g = sol(cd[0], cd[1]) - cd[2]
                                return [(c * 2.66, g + h), (c * 2.74, g + h), (c * 2.74, g + h + 0.09), (c * 2.66, g + h + 0.09)]

                            ruban(m.fin, cs, lisse, "Vert")

                        def haie(cd, c=c):
                            g = sol(cd[0], cd[1]) - cd[2]
                            return [(c * 2.66, g - 0.2), (c * 2.74, g - 0.2), (c * 2.74, g + 2.6), (c * 2.66, g + 2.6)]

                        ruban(MURS, cs, haie, "Noir")
                        for r in chemin(ligne, bout, 2.5):
                            x, y = r.p(0, c * 2.7)
                            r.boite(m.fin, -0.06, 0.06, c * 2.62, c * 2.78, sol(x, y) - 0.2, sol(x, y) + 1.3, "Noir")


# ---------------------------------------------------------------- la galerie et les bouches du tunnel
def galerie():
    for nom, pts in lignes().items():
        if nom != "BOUCLE":
            continue
        ligne = Ligne(nom, pts)
        genre = [p[3] for p in pts]
        bouches = [(i, 1) for i in range(1, ligne.n) if genre[i] == "TUNNEL" and genre[i - 1] != "TUNNEL"]
        bouches += [(i, -1) for i in range(ligne.n - 1) if genre[i] != "TUNNEL" and genre[i - 1] == "TUNNEL"]
        for k, (i, sens) in enumerate(sorted(bouches)):
            m = morceau(f"BOUCHE_{k}")
            j = i
            while 0 <= j + sens < ligne.n and genre[j + sens] == "TUNNEL" and sol(*pts[j][:2]) < pts[j][2] + 3.0:
                j += sens
            suite = list(range(min(i, j), max(i, j) + 1))
            if len(suite) >= 2:
                cadres = [ligne.cadre(q) for q in suite]
                ruban(m.vu, cadres, [(-2.6, -0.35), (2.6, -0.35), (2.6, -0.95), (-2.6, -0.95)], "Pierre")
                ruban(m.fin, cadres, [(-1.75, -0.35), (1.75, -0.35), (1.45, -0.15), (-1.45, -0.15)], "Ballast")
                rails(m, ligne, suite)
                for c in (-1, 1):
                    def flanc(cd, c=c):
                        g = min(sol(cd[0] + cd[3] * c * 3.2, cd[1] + cd[4] * c * 3.2) - cd[2] - 0.5, -0.9)
                        return [(c * 2.75, g), (c * 3.6, g), (c * 3.6, 4.6), (c * 2.75, 4.6)]

                    for a in (m.vu, m.dur):
                        ruban(a, cadres, flanc, "Pierre")
                    ruban(m.fin, cadres, [(c * 2.72, -0.36), (c * 2.75, -0.36), (c * 2.75, 4.6), (c * 2.72, 4.6)], "Nuit")
                    for r in chemin(ligne, suite, 8.0):
                        x, y = r.p(0, c * 4.0)
                        r.boite(m.vu, -0.5, 0.5, c * 3.55, c * 4.2, min(sol(x, y) - 0.5, r.z - 0.9), r.z + 4.3, "Brique")
                for a in (m.vu, m.dur):
                    ruban(a, cadres, [(-3.8, 4.6), (3.8, 4.6), (3.8, 5.25), (2.0, 5.95), (-2.0, 5.95), (-3.8, 5.25)], "Beton")
                ruban(m.fin, cadres, [(-2.72, 4.57), (2.72, 4.57), (2.72, 4.6), (-2.72, 4.6)], "Nuit")
            # la façade de la bouche, à son ouverture ; u entre dans le tunnel
            x, y, z, nx, ny = ligne.cadre(i)
            r = Repere(x, y, math.degrees(math.atan2(-nx * sens, ny * sens)), z)
            bas = min(sol(*r.p(0, -4.5)), sol(*r.p(0, 4.5)), z - 0.9) - 0.5
            for c in (-1, 1):
                for a in (m.vu, m.dur):
                    r.boite(a, -0.5, 0.5, c * 2.7, c * 4.9, bas, z + 6.3, "Pierre")
                r.extrude_u(m.vu, [(c * 2.72, z + 2.9), (c * 2.72, z + 4.6), (c * 1.0, z + 4.6), (c * 1.75, z + 4.3),
                                   (c * 2.35, z + 3.75)], -0.45, 0.45, "Pierre")
                r.boite(m.vu, -0.65, 0.65, c * 4.3, c * 5.2, bas, z + 7.0, "Brique")
            for a in (m.vu, m.dur):
                r.boite(a, -0.5, 0.5, -2.7, 2.7, z + 4.55, z + 6.3, "Pierre")
            r.boite(m.vu, -0.7, 0.7, -5.0, 5.0, z + 6.3, z + 6.75, "Pierre")
            r.boite(m.vu, -0.62, -0.45, -1.6, 1.6, z + 5.0, z + 5.9, "Vert")
            r.boite(m.fin, 10.0, 10.2, -2.8, 2.8, z - 1.0, z + 4.7, "Nuit")


# ---------------------------------------------------------------- les appuis et les arches
def appuis():
    voies = {nom: Ligne(nom, pts) for nom, pts in lignes().items()}
    bouts = [voies["PONT"].repere(s) for ab in V.ARCHES for s in ab]
    for a in lire("Train_Piliers.csv"):
        x, y, z, base = float(a["x_m"]), float(a["y_m"]), float(a["z_m"]), float(a["sol_m"])
        ligne = voies[a["ligne"]]
        i = min(range(ligne.n), key=lambda q: math.dist(ligne.pts[q][:2], (x, y)))
        m = morceau(f"{a['ligne']}_{int(ligne.cumul[i] // MORCEAU):02d}")
        r = Repere(x, y, float(a["lacet_deg"]))
        dessous = z - 0.95
        massive = any(math.dist((x, y), (b.x, b.y)) < 10.0 for b in bouts)     # pile massive au bout d'une arche,
        if massive and not any(V.chaussee(r.p(du, dw), 0.3) for du in (-2.0, 0.0, 2.0) for dw in (-3.7, 0.0, 3.7)):   # hors des rues
            for at in (m.vu, m.dur):
                r.boite(at, -1.6, 1.6, -3.3, 3.3, base - 0.6, dessous - 0.7, "Pierre")
            r.boite(m.vu, -2.0, 2.0, -3.7, 3.7, dessous - 0.7, dessous, "Beton")
            r.boite(m.vu, -1.9, 1.9, -3.6, 3.6, base - 0.6, max(base, -5.0) + 1.2, "Beton")
            PIEDS.append((x, y, 3.8))
            continue
        if a["genre"] == "COLONNE":
            PIEDS.append((x, y, 1.2))
            for at in (m.vu, m.dur):
                r.prisme(at, 0, 0, 0.72, base - 0.4, dessous - 0.9, "Beton")
            r.prisme(m.vu, 0, 0, 1.05, base - 0.4, base + 0.55, "Pierre")
            r.prisme(m.vu, 0, 0, 0.72, dessous - 0.9, dessous - 0.35, "Pierre", r1=1.45)
            r.boite(m.vu, -0.95, 0.95, -1.95, 1.95, dessous - 0.35, dessous, "Pierre")
        else:
            gauche, droite = float(a["gauche_m"]), float(a["droite_m"])
            for w in (gauche, -droite):
                px, py = r.p(0, w)
                PIEDS.append((px, py, 0.9))
                pied = min(sol(px, py), base)
                for at in (m.vu, m.dur):
                    r.boite(at, -0.55, 0.55, w - 0.55, w + 0.55, pied - 0.4, dessous - 0.9, "Vert")
                r.boite(m.vu, -0.8, 0.8, w - 0.8, w + 0.8, pied - 0.4, pied + 0.6, "Pierre")
            for at in (m.vu, m.dur):
                r.boite(at, -0.6, 0.6, -droite - 0.7, gauche + 0.7, dessous - 0.9, dessous, "Vert")


def arches():
    ligne = Ligne("PONT", lignes()["PONT"])
    for k, (s0, s1) in enumerate(V.ARCHES):
        m = morceau(f"ARCHE_{k}")
        n = 26
        reps = [ligne.repere(s0 + (s1 - s0) * i / n) for i in range(n + 1)]
        haut = [r.z - 0.6 + 10.6 * 4 * (i / n) * (1 - i / n) for i, r in enumerate(reps)]
        for c in (-1, 1):
            cadres = [(r.x, r.y, h, r.n[0], r.n[1]) for r, h in zip(reps, haut)]
            for a in (m.vu, m.dur):
                ruban(a, cadres, [(c * 2.66, -0.42), (c * 3.26, -0.42), (c * 3.26, 0.42), (c * 2.66, 0.42)], "Vert")
            ruban(m.vu, [(r.x, r.y, r.z, r.n[0], r.n[1]) for r in reps],
                  [(c * 2.56, -0.85), (c * 3.2, -0.85), (c * 3.2, -0.3), (c * 2.56, -0.3)], "Vert")
            for i in range(2, n - 1, 2):
                r = reps[i]
                if haut[i] > r.z + 0.6:
                    r.boite(m.vu, -0.09, 0.09, c * 2.87, c * 3.05, r.z - 0.4, haut[i] - 0.3, "Vert")
        for i in range(3, n - 2, 4):
            r = reps[i]
            if haut[i] > r.z + 5.6:
                r.boite(m.vu, -0.18, 0.18, -2.96, 2.96, haut[i] - 0.2, haut[i] + 0.2, "Vert")


# ---------------------------------------------------------------- les gares
def dalle(m, r, u0, u1, w0, w1, z, bords=()):
    """Un plateau de quai : dessus à z ; une bande claire du côté des voies."""
    for a in (m.vu, m.dur):
        r.boite(a, u0, u1, w0, w1, z - 0.3, z, "Dalle")
    for w in bords:
        sens = 1 if w <= (w0 + w1) / 2 else -1
        r.boite(m.fin, u0, u1, w + sens * 0.12, w + sens * 0.47, z - 0.02, z + 0.012, "Bande")


def mur(r, u0, u1, w0, w1, z, h=2.3):
    r.boite(MURS, u0, u1, w0, w1, z, z + h, "Noir")


def colonne(m, r, u, w, haut):
    x, y = r.p(u, w)
    if V.chaussee((x, y), 1.2) or V.batiments_pres((x, y), 0.8):
        return
    base = sol(x, y)
    if haut - base < 1.0:
        return
    PIEDS.append((x, y, 0.8))
    for a in (m.vu, m.dur):
        r.prisme(a, u, w, 0.5, base - 0.4, haut, "Beton")
    r.prisme(m.vu, u, w, 0.75, base - 0.4, base + 0.45, "Pierre")
    r.prisme(m.vu, u, w, 0.5, haut - 0.5, haut, "Pierre", r1=0.85)


def volee(m, haut, sens, largeur, z0, z1):
    """Un escalier qui descend : haut = (x, y) du milieu de sa première marche, sens = direction, de z0 à z1."""
    r = Repere(haut[0], haut[1], math.degrees(math.atan2(sens[1], sens[0])))
    demi = largeur / 2
    n = max(2, math.ceil((z0 - z1) / 0.175))
    contremarche, giron = (z0 - z1) / n, 0.29
    palier = 1.6 if z0 - z1 > 4.0 else 0.0
    coupe = n // 2 if palier else n
    profil, u = [(0.0, z0)], 0.0
    for k in range(1, n + 1):
        z = z0 - k * contremarche
        r.boite(m.vu, u, u + giron + 0.04, -demi, demi, z - 0.32, z, "Dalle")
        u += giron
        if k == coupe and palier:
            r.boite(m.vu, u, u + palier, -demi, demi, z - 0.32, z, "Dalle")
            profil.append((u, z))
            u += palier
            profil.append((u, z))
    profil.append((u, z1))
    EMPRISES.append((r, 0.0, u + 0.5, -demi - 0.2, demi + 0.2))
    ESCALIERS.append((r, 0.0, u + 0.8, -demi - 0.3, demi + 0.3))
    rampe = profil + [(q, z - 0.35) for q, z in reversed(profil)]
    r.extrude_w(m.dur, rampe, -demi, demi, "Dalle")
    for c in (-1, 1):
        r.extrude_w(m.vu, [(q, z + 0.05) for q, z in profil] + [(q, z - 0.55) for q, z in reversed(profil)],
                    c * demi, c * (demi + 0.14), "Brique")
        r.extrude_w(m.fin, [(q, z + 1.05) for q, z in profil] + [(q, z + 0.96) for q, z in reversed(profil)],
                    c * (demi + 0.03), c * (demi + 0.11), "Vert")
        q = 0.3
        while q < u:
            z = next(za + (zb - za) * (q - a) / ((b - a) or 1.0) for (a, za), (b, zb) in zip(profil, profil[1:]) if a <= q <= b)
            r.boite(m.fin, q - 0.04, q + 0.04, c * (demi + 0.03), c * (demi + 0.11), z - 0.1, z + 0.99, "Vert")
            q += 1.6
        r.extrude_w(MURS, [(q, z + 2.2) for q, z in profil] + [(q, z - 0.3) for q, z in reversed(profil)],
                    c * (demi + 0.06), c * (demi + 0.12), "Noir")
    if palier:
        for q in (profil[1][0], profil[2][0]):
            for c in (-1, 1):
                colonne(m, r, q, c * (demi - 0.3), profil[1][1] - 0.3)
    return u


def banc(m, r, u, w, z):
    r.boite(m.fin, u - 0.9, u + 0.9, w - 0.28, w + 0.28, z + 0.42, z + 0.5, "Bois")
    r.boite(m.fin, u - 0.9, u + 0.9, w - 0.04, w + 0.06, z + 0.5, z + 0.98, "Bois")
    for du in (-0.75, 0.7):
        r.boite(m.fin, u + du, u + du + 0.07, w - 0.24, w + 0.24, z, z + 0.42, "Noir")
    r.boite(m.dur, u - 0.9, u + 0.9, w - 0.28, w + 0.28, z, z + 0.6, "Bois")


def lampadaire(m, r, u, w, z):
    r.boite(m.fin, u - 0.05, u + 0.05, w - 0.05, w + 0.05, z, z + 3.3, "Vert")
    r.boite(m.vu, u - 0.22, u + 0.22, w - 0.22, w + 0.22, z + 3.3, z + 3.42, "Vert")
    r.boite(m.fin, u - 0.16, u + 0.16, w - 0.16, w + 0.16, z + 3.14, z + 3.3, "Lampe")


def abri(m, r, u0, u1, w0, w1, z):
    """Un auvent sur poteaux (le long du côté w0, l'extérieur)."""
    for k in range(int((u1 - u0) // 6) + 1):
        u = u0 + k * 6.0
        r.boite(m.vu, u - 0.1, u + 0.1, w0 + 0.3, w0 + 0.5, z, z + 3.1, "Vert")
        r.boite(m.dur, u - 0.1, u + 0.1, w0 + 0.3, w0 + 0.5, z, z + 3.1, "Vert")
        r.boite(m.vu, u - 0.08, u + 0.08, w0 + 0.3, w1 - 0.35, z + 2.95, z + 3.1, "Vert")
    for a in (m.vu, m.dur):
        r.boite(a, u0 - 0.6, u1 + 0.6, w0 + 0.05, w1 - 0.1, z + 3.1, z + 3.3, "Brique")
    r.boite(m.vu, u0 - 0.7, u1 + 0.7, w0 - 0.03, w0 + 0.12, z + 3.0, z + 3.34, "Pierre")
    r.boite(m.vu, u0 - 0.7, u1 + 0.7, w1 - 0.17, w1 - 0.02, z + 3.0, z + 3.34, "Pierre")


def gare_centrale(g):
    """Un quai central entre la boucle (w = 0) et le terminus du pont (w = -9,6), sous une grande verrière."""
    m = morceau("GARE_CENTRALE")
    r = Repere(float(g["x_m"]), float(g["y_m"]), float(g["lacet_deg"]))
    z = float(g["z_m"])
    q = z + QUAI
    EMPRISES.append((r, -44.0, 44.0, -8.0, -1.6))
    dalle(m, r, -44, 44, -8.0, -1.6, q, bords=(-8.0, -1.6))
    for w0 in (-1.98, -7.86):
        r.boite(m.vu, -44, 44, w0, w0 + 0.24, z - 0.36, q - 0.28, "Brique")
    for a in (m.vu, m.dur):
        r.boite(a, -44, 44, -7.1, -2.5, z - 0.95, z - 0.36, "Pierre")
    for k in range(8):
        u = -42.0 + 12.0 * k
        colonne(m, r, u, 0.0, z - 0.95)
        colonne(m, r, u, -9.6, z - 0.95)
        r.boite(m.vu, u - 0.4, u + 0.4, -10.4, 0.8, z - 1.45, z - 0.95, "Beton")
    for c in (-1, 1):
        volee(m, r.p(c * 44.0, -4.8), (c * r.t[0], c * r.t[1]), 2.9, q, sol(*r.p(c * 58.0, -4.8)))
        for w0, w1 in ((-8.0, -6.4), (-3.2, -1.6)):
            r.boite(m.vu, c * 43.75, c * 44.0, w0, w1, q, q + 1.05, "Brique")
            r.boite(m.dur, c * 43.75, c * 44.0, w0, w1, q, q + 1.05, "Brique")
            mur(r, c * 43.8, c * 43.95, w0, w1, q)
    for w in (-7.98, -1.72):
        mur(r, -44, 44, w, w + 0.1, q)
    for k in range(5):
        lampadaire(m, r, -32.0 + 16.0 * k, -4.8, q)
    for k in range(4):
        for dw in (-0.45, 0.45):
            banc(m, r, -24.0 + 16.0 * k, -4.8 + dw, q)
    # la verrière : des fermes en arc de 8 en 8 m, poteaux au bord des tabliers
    milieu, demi, naissance, fleche = -4.8, 7.55, z + 5.7, 3.2
    arc = [(milieu + demi * math.cos(math.pi * i / 14), naissance + fleche * math.sin(math.pi * i / 14)) for i in range(15)]
    for k in range(11):
        u = -40.0 + 8.0 * k
        for w in (milieu - demi, milieu + demi):
            for a in (m.vu, m.dur):
                r.boite(a, u - 0.17, u + 0.17, w - 0.17, w + 0.17, z - 0.36, naissance, "Vert")
            r.boite(m.vu, u - 0.28, u + 0.28, w - 0.28, w + 0.28, z - 0.36, z + 0.25, "Pierre")
        r.extrude_u(m.vu, arc + [(w, h - 0.34) for w, h in reversed(arc)], u - 0.13, u + 0.13, "Vert")
        r.boite(m.fin, u - 0.04, u + 0.04, milieu - demi, milieu + demi, naissance - 0.06, naissance + 0.02, "Vert")
    for w, h in (arc[0], arc[3], arc[7], arc[11], arc[14]):
        r.boite(m.vu, -40.2, 40.2, w - 0.1, w + 0.1, h - 0.14, h + 0.08, "Vert")
    for (w0, h0), (w1, h1) in zip(arc, arc[1:]):
        r.extrude_u(m.fin, [(w0, h0 + 0.09), (w1, h1 + 0.09), (w1, h1 + 0.12), (w0, h0 + 0.12)], -40.4, 40.4, "Verre")


def halte_ouest(loop, pont):
    """En L : un quai à l'est de la boucle, un quai au nord du terminus du pont, qui se rejoignent au niveau du quai."""
    m = morceau("HALTE_OUEST")
    a = Repere(float(loop["x_m"]), float(loop["y_m"]), float(loop["lacet_deg"]))
    b = Repere(float(pont["x_m"]), float(pont["y_m"]), float(pont["lacet_deg"]))
    z = float(loop["z_m"])
    q = z + QUAI
    jonction = [(pont_u, -5.6) for pont_u in (-24.9,)]
    bx, by = b.p(*jonction[0])
    uj = (bx - a.x) * a.t[0] + (by - a.y) * a.t[1]        # où le quai du pont touche celui de la boucle (u de la boucle)
    bx2, by2 = b.p(-24.9, -1.6)
    uj2 = (bx2 - a.x) * a.t[0] + (by2 - a.y) * a.t[1]
    j0, j1 = sorted((uj, uj2))
    EMPRISES.append((a, -42.0, 42.0, -5.6, -1.6))
    EMPRISES.append((b, -25.4, 24.5, -5.6, -1.75))
    for c in (-1, 1):
        EMPRISES.append((a, min(c * 41.0, c * 58.0), max(c * 41.0, c * 58.0), -4.8, -1.4))
    dalle(m, a, -42, 42, -5.6, -1.6, q, bords=(-1.6,))
    dalle(m, b, -24.9, 24.5, -5.6, -1.75, q, bords=(-1.75,))   # 15 cm en retrait : la courbe commence au bout
    for r, u0, u1, bord in ((a, -42, 42, -1.6), (b, -24.9, 24.5, -1.75)):
        r.boite(m.vu, u0, u1, bord - 0.38, bord - 0.14, z - 0.36, q - 0.28, "Brique")
        r.boite(m.vu, u0, u1, -5.55, -5.3, q - 0.75, q - 0.28, "Brique")
    for k in range(7):
        u = -36.0 + 12.0 * k
        colonne(m, a, u, -4.7, q - 0.75)
        colonne(m, a, u, 0.0, z - 0.95)
        a.boite(m.vu, u - 0.35, u + 0.35, -5.5, 0.7, q - 1.2, q - 0.75, "Beton")
    for u in (-18.0, -6.0, 6.0, 18.0):
        colonne(m, b, u, -4.7, q - 0.75)
        colonne(m, b, u, 0.0, z - 0.95)
        b.boite(m.vu, u - 0.35, u + 0.35, -5.5, 0.7, q - 1.2, q - 0.75, "Beton")
    for c in (-1, 1):
        volee(m, a.p(c * 42.0, -3.1), (c * a.t[0], c * a.t[1]), 2.8, q, sol(*a.p(c * 56.0, -3.1)))
        mur(a, c * 41.85, c * 41.97, -5.6, -4.65, q)
    volee(m, b.p(8.0, -5.6), (-b.n[0], -b.n[1]), 2.8, q, sol(*b.p(8.0, -20.0)))     # plus loin, une rue passe dessous
    # les murs invisibles : côté voies et côtés vides, avec les passages des escaliers et de la jonction
    mur(a, -42, 42, -1.72, -1.62, q)
    mur(a, -42, j0, -5.58, -5.48, q)
    mur(a, j1, 42, -5.58, -5.48, q)
    mur(b, -24.9, 24.5, -1.87, -1.77, q)
    mur(b, -24.9, 6.5, -5.58, -5.48, q)
    mur(b, 9.5, 24.5, -5.58, -5.48, q)
    mur(b, 24.4, 24.5, -5.6, -1.75, q)
    abri(m, a, -30, -12, -5.55, -2.2, q)
    abri(m, a, 8, 32, -5.55, -2.2, q)
    abri(m, b, -16, 2, -5.55, -2.2, q)
    for u in (-24.0, -4.0, 18.0):
        lampadaire(m, a, u, -5.1, q)
    for u in (-20.0, 16.0):
        banc(m, a, u, -4.6, q)
    banc(m, b, 0.0, -4.6, q)


def halte_port(g):
    """Un quai bas à l'ouest de la voie, au sol, avec ses marches sur toute la longueur et un abri."""
    m = morceau("HALTE_PORT")
    r = Repere(float(g["x_m"]), float(g["y_m"]), float(g["lacet_deg"]))
    z = float(g["z_m"])
    q = z + QUAI
    bas = min(sol(*r.p(u, -6.0)) for u in (-41, -20, 0, 20, 41))
    EMPRISES.append((r, -43.0, 43.0, -8.2, -1.6))
    for a in (m.vu, m.dur):
        r.boite(a, -41, 41, -5.6, -1.6, bas - 0.3, q, "Dalle")
    r.boite(m.fin, -41, 41, -2.07, -1.72, q - 0.02, q + 0.012, "Bande")
    r.boite(m.vu, -41.05, 41.05, -1.72, -1.55, bas - 0.3, q - 0.06, "Brique")
    n = max(1, math.ceil((q - bas) / 0.17))
    h = (q - bas) / n
    for k in range(1, n):
        r.boite(m.vu, -41, 41, -5.6 - 0.3 * k, -5.6 - 0.3 * (k - 1), bas - 0.3, q - h * k, "Pierre")
    r.extrude_u(m.dur, [(-5.6, q), (-5.6 - 0.3 * n, bas), (-5.6, bas)], -41, 41, "Pierre")
    for c in (-1, 1):
        volee(m, r.p(c * 41.0, -3.6), (c * r.t[0], c * r.t[1]), 3.4, q, sol(*r.p(c * 44.0, -3.6)))
    mur(r, -41, 41, -1.72, -1.62, q)
    abri(m, r, -18, 18, -5.45, -2.2, q)
    for u in (-30.0, -10.0, 10.0, 30.0):
        lampadaire(m, r, u, -5.0, q)
    for u in (-12.0, 0.0, 12.0):
        banc(m, r, u, -4.4, q)


def gares():
    g = {r["Name"]: r for r in lire("Train_Gares.csv")}
    gare_centrale(g["GARE_CENTRALE"])
    halte_ouest(g["HALTE_OUEST"], g["HALTE_OUEST_PONT"])
    halte_port(g["HALTE_PORT"])


# ---------------------------------------------------------------- sorties
def unir(nom):
    """Les maillages d'un morceau : le vu (chanfreiné + fins) et la coque."""
    m = MORCEAUX[nom]
    objets = []
    verre = G.Atelier()     # le translucide est à part : pas de Nanite dessus
    for atelier in (m.vu, m.fin):
        bm = atelier.bm.pop("VN_Train_Verre", None)
        if bm:
            verre.bm["VN_Train_Verre"] = bm
    vitres = verre.objets(f"VN_Train_{nom}_Verre", ["VN_Train_Verre"], Matrix.Identity(4), chanfrein=False) if verre.bm else None
    if m.vu.bm:
        objets.append(m.vu.objets(f"VN_Train_{nom}", list(m.vu.bm), Matrix.Identity(4), chanfrein=True))
    if m.fin.bm:
        fin = m.fin.objets(f"VN_Train_{nom}_f", list(m.fin.bm), Matrix.Identity(4), chanfrein=False)
        if objets:
            bpy.ops.object.select_all(action="DESELECT")
            fin.select_set(True)
            objets[0].select_set(True)
            bpy.context.view_layer.objects.active = objets[0]
            bpy.ops.object.join()
        else:
            fin.name = f"VN_Train_{nom}"
            objets.append(fin)
    if not objets:
        return None, None, vitres
    coque = m.dur.objets(f"VN_Train_{nom}_Collision", list(m.dur.bm), Matrix.Identity(4), chanfrein=False) if m.dur.bm else None
    return objets[0], coque, vitres


def triangles(ob):
    ob.data.calc_loop_triangles()
    return len(ob.data.loop_triangles)


def rendre(dossier):
    sc = bpy.context.scene
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=2, y_segments=2, size=1500.0)
    me = bpy.data.meshes.new("sol")
    bm.to_mesh(me)
    bm.free()
    m = bpy.data.materials.new("sol")
    m.use_nodes = True
    m.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = (*C.lineaire("#8D9480"), 1.0)
    me.materials.append(m)
    plan_sol = bpy.data.objects.new("sol", me)
    plan_sol.location.z = -0.2
    sc.collection.objects.link(plan_sol)
    monde = bpy.data.worlds.new("ciel")
    sc.world = monde
    monde.use_nodes = True
    fond = monde.node_tree.nodes.get("Background")
    fond.inputs["Color"].default_value = (*C.lineaire("#9FC4EE"), 1.0)
    fond.inputs["Strength"].default_value = 0.85
    soleil = bpy.data.lights.new("soleil", "SUN")
    soleil.energy, soleil.angle, soleil.color = 3.6, math.radians(3), (1.0, 0.94, 0.84)
    s = bpy.data.objects.new("soleil", soleil)
    s.rotation_euler = Vector((-0.45, -0.62, -0.64)).to_track_quat("-Z", "Y").to_euler()
    sc.collection.objects.link(s)
    cam = bpy.data.cameras.new("cam")
    cam.clip_end = 3000.0
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    moteurs = [i.identifier for i in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items]
    sc.render.engine = "BLENDER_EEVEE" if "BLENDER_EEVEE" in moteurs else "BLENDER_EEVEE_NEXT"
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x, sc.render.resolution_y = 1400, 800
    g = {r["Name"]: r for r in lire("Train_Gares.csv")}
    c = Repere(float(g["GARE_CENTRALE"]["x_m"]), float(g["GARE_CENTRALE"]["y_m"]), float(g["GARE_CENTRALE"]["lacet_deg"]))
    o = Repere(float(g["HALTE_OUEST"]["x_m"]), float(g["HALTE_OUEST"]["y_m"]), float(g["HALTE_OUEST"]["lacet_deg"]))
    h = Repere(float(g["HALTE_PORT"]["x_m"]), float(g["HALTE_PORT"]["y_m"]), float(g["HALTE_PORT"]["lacet_deg"]))
    pont = Ligne("PONT", lignes()["PONT"])
    a = pont.repere((V.ARCHES[0][0] + V.ARCHES[0][1]) / 2)
    bouche = Ligne("BOUCLE", lignes()["BOUCLE"])
    i = next(k for k in range(1, bouche.n) if bouche.pts[k][3] == "TUNNEL" and bouche.pts[k - 1][3] != "TUNNEL")
    bx, by, bz = bouche.pts[i - 9][:3]
    vues = [("gare", (*c.p(-72, -46), 24), (*c.p(0, -5), 9), 30), ("gare_quai", (*c.p(-38, -4.2), 10.3), (*c.p(10, -5.2), 10.5), 22),
            ("halte_ouest", (*o.p(-30, -38), 22), (*o.p(0, -6), 7), 28), ("halte_port", (*h.p(-58, -26), 10), (*h.p(0, -3), 2), 32),
            ("arche", (*a.p(-90, -70), 30), (*a.p(0, 0), 9), 35), ("bouche", (bx, by, bz + 3), (*bouche.pts[i][:2], bz + 2), 30)]
    for nom, pos, vise, focale in vues:
        co.location = (pos[0], -pos[1], pos[2])
        cible = Vector((vise[0], -vise[1], vise[2]))
        co.rotation_euler = (cible - co.location).to_track_quat("-Z", "Y").to_euler()
        cam.lens = focale
        sc.render.filepath = str(Path(dossier) / f"{nom}.png")
        bpy.ops.render.render(write_still=True)
        C.note(f"image {nom}")


def main():
    args = C.arguments()
    opt = dict(zip(args[::2], args[1::2]))
    C.scene_vide()
    gares()             # d'abord : les emprises où la voie ne met ni parapet ni clôture
    voie()
    galerie()
    appuis()
    arches()
    total = 0
    sorties = []
    for nom in sorted(MORCEAUX):
        vu, coque, vitres = unir(nom)
        if vitres:
            sorties.append(vitres)
        if vu:
            n = triangles(vu)
            total += n
            C.note(f"{vu.name} : {n} triangles, coque {triangles(coque) if coque else 0}")
            sorties += [vu] + ([coque] if coque else [])
    murs = MURS.objets("VN_Train_Murs", list(MURS.bm), Matrix.Identity(4), chanfrein=False)
    sorties.append(murs)
    C.note(f"{len(MORCEAUX)} morceaux, {total} triangles vus ; murs {triangles(murs)}")
    if "--fbx" in opt:
        dossier = Path(opt["--fbx"])
        dossier.mkdir(parents=True, exist_ok=True)
        for vieux in dossier.glob("VN_Train_*.fbx"):    # les voitures (VN_Rame_*) sont à train.py
            vieux.unlink()
        for ob in sorties:
            C.exporter_fbx([ob], str(dossier / f"{ob.name}.fbx"))
        C.note(f"{len(sorties)} fbx écrits")
        coins = lambda e: [e[0].p(u, w) for u, w in ((e[1], e[3]), (e[2], e[3]), (e[2], e[4]), (e[1], e[4]))]
        with open(dossier / "emprises.json", "w", encoding="utf-8") as f:
            json.dump(dict(quais=[coins(e) for e in EMPRISES], escaliers=[coins(e) for e in ESCALIERS], pieds=PIEDS), f)
    if "--rendu" in opt:
        for ob in sorties:
            ob.hide_render = ob.name.endswith("_Collision") or ob.name == "VN_Train_Murs"
        Path(opt["--rendu"]).mkdir(parents=True, exist_ok=True)
        rendre(opt["--rendu"])


if __name__ == "__main__":
    main()
