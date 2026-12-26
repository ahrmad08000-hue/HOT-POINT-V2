"""TG2 (26/12) : les arbres stylisés de la ville, d'après la planche `Docs/Style/nature_2612/planche_arbres.jpg` et les images du créateur.

Un tronc sculpté (racines, écorce peinte), des branches qui portent vraiment les touffes, et de vraies feuilles : aucune carte plate.
  blender.exe -b --factory-startup --python Tools/nature/arbres.py -- [noms,…|tous] [rendu] [fbx]
Sorties : Saved/Claude/TG2/fbx/SM_NAT_*.fbx et Saved/Claude/TG2/rendu_*.png. 1 unité = 1 m ; pied à z = 0.
Deux matières par arbre : 0 = écorce (texture × couleur des sommets), 1 = feuilles (couleur des sommets seule).
"""
import math
import os
import sys

import bpy
import numpy as np

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TG2")
TEXTURES = os.path.join(RACINE, "Docs", "Style", "nature_2612")
HAUT = np.array((0.0, 0.0, 1.0))
GRIS_BRUN = np.array((0.74, 0.96, 1.16))      # x la texture brune = un gris-brun
PLEIN = 1.5            # couleur des sommets écrite en racine(couleur / PLEIN) : les verts sombres gardent leurs nuances en 8 bits


def lin(h):
    """« #RRVVBB » peint à l'écran -> couleur linéaire."""
    c = np.array([int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)])
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)


# ---------------------------------------------------------------- formes de feuilles : (u le long, v en travers, w bombé), triangles
def _eventail(contour, creux):
    """Feuille pliée sur sa nervure : un éventail de triangles autour du milieu ; `creux` : enfoncement de la nervure."""
    pts = [(0.42, 0.0, -creux)] + [(u, v, 0.10 * abs(v) - 0.16 * max(0.0, u - 0.45) ** 1.2) for u, v in contour]
    n = len(contour)
    return np.array(pts), np.array([(0, 1 + k, 1 + (k + 1) % n) for k in range(n)])


LOBES = _eventail([(0.0, 0.0), (0.10, -0.30), (0.30, -0.52), (0.42, -0.27), (0.70, -0.40), (0.72, -0.15), (1.0, 0.0),
                   (0.72, 0.15), (0.70, 0.40), (0.42, 0.27), (0.30, 0.52), (0.10, 0.30)], 0.07)
OVALE = _eventail([(0.0, 0.0), (0.22, -0.27), (0.55, -0.31), (1.0, 0.0), (0.55, 0.31), (0.22, 0.27)], 0.06)
FINE = _eventail([(0.0, 0.0), (0.35, -0.13), (1.0, 0.0), (0.35, 0.13)], 0.03)


def _aigrette(n=6, large=0.045):
    """Bouquet d'aiguilles : n lames qui s'ouvrent autour de l'axe."""
    p, t = [], []
    for k in range(n):
        a = 2 * math.pi * k / n
        o = 0.0 if k == 0 else 0.42
        d = np.array((math.cos(o), math.sin(o) * math.cos(a), math.sin(o) * math.sin(a)))
        c = unit(np.cross(d, (0.3, math.sin(a), -math.cos(a) + 0.2)))
        i = len(p)
        p += [c * large, -c * large, d * 0.62 + c * large * 0.8, d * 0.62 - c * large * 0.8, d]
        t += [(i, i + 1, i + 3), (i, i + 3, i + 2), (i + 2, i + 3, i + 4)]
    return np.array(p), np.array(t)


def _rameau(n=5):
    """Rameau de sapin : une palme plate de petites lames, un peu tombante."""
    p, t = [], []
    for k in range(n):
        u = 0.10 + 0.72 * k / (n - 1)
        for s in (-1, 1):
            i = len(p)
            l = 0.34 * (1 - 0.55 * k / (n - 1))
            p += [(u - 0.07, 0, 0), (u + 0.10, 0, 0.012), (u + 0.26, s * l, -0.05)]
            t += [(i, i + 1, i + 2) if s > 0 else (i + 1, i, i + 2)]
    i = len(p)
    p += [(0.0, -0.05, 0), (0.0, 0.05, 0), (1.05, 0, -0.03)]
    t += [(i, i + 2, i + 1)]
    return np.array(p, float), np.array(t)


AIGRETTE, RAMEAU = _aigrette(), _rameau()


# ---------------------------------------------------------------- un arbre
class Arbre:
    def __init__(self, nom, graine):
        self.nom, self.rng = nom, np.random.default_rng(graine)
        self.bois, self.feuilles = [], []       # paquets (sommets, triangles, normales, couleurs, uv)

    # ---- bois
    def tube(self, pts, rayons, cotes, teinte, ech_uv=1.0, racines=0.0, bosses=0.05, ecaille=0.0, penche_uv=0.0):
        """Tube lisse le long d'une courbe ; `racines` : le pied s'évase en contreforts ; `ecaille` : anneaux de palmier."""
        pts, rayons = np.asarray(pts, float), np.asarray(rayons, float)
        m = len(pts)
        tg = unit(np.gradient(pts, axis=0))
        n = unit(np.cross(tg[0], (0.13, 0.98, 0.11)))
        ang = np.linspace(0, 2 * math.pi, cotes + 1)
        ph = self.rng.uniform(0, 6.28, 4)
        nb_rac = 6
        som, nor = [], []
        for k in range(m):
            n = unit(n - tg[k] * np.dot(n, tg[k]))
            b = np.cross(tg[k], n)
            r = rayons[k] * (1 + bosses * np.sin(2 * ang + ph[0] + 0.9 * k) + bosses * 0.6 * np.sin(5 * ang + ph[1] - 0.5 * k))
            if racines:
                z = max(0.0, pts[k, 2])
                f = math.exp(-z / (rayons[0] * 0.75))
                r = r + rayons[0] * racines * f * (0.35 + 0.65 * np.clip(np.sin(nb_rac * ang + ph[2] + 0.7 * np.sin(ang + ph[3])), -0.2, 1) ** 1.0)
            if ecaille:
                r = r * (1 + ecaille * (k % 2))
            r[-1] = r[0]
            c = np.cos(ang)[:, None] * n + np.sin(ang)[:, None] * b
            som.append(pts[k] + c * r[:, None])
            nor.append(c)
        som, nor = np.array(som), np.array(nor)
        # normales d'après la surface réelle (les racines et les bosses se voient)
        du = np.roll(som[:, :-1], -1, 1) - np.roll(som[:, :-1], 1, 1)
        dv = np.gradient(som[:, :-1], axis=0)
        vraies = unit(np.cross(du, dv))
        vraies *= np.sign(np.sum(vraies * nor[:, :-1], -1, keepdims=True) + 1e-9)
        nor[:, :-1], nor[:, -1] = vraies, vraies[:, 0]
        s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
        tours = max(1, round(2 * math.pi * rayons.max() / ech_uv))
        uv = np.zeros((m, cotes + 1, 2))
        uv[..., 0] = np.linspace(0, tours, cotes + 1)[None]
        uv[..., 1] = s[:, None] / ech_uv
        i, j = np.meshgrid(np.arange(m - 1), np.arange(cotes), indexing="ij")
        a = (i * (cotes + 1) + j).ravel()
        tri = np.concatenate([np.stack([a, a + 1, a + cotes + 2], 1), np.stack([a, a + cotes + 2, a + cotes + 1], 1)])
        col = np.ones((m, cotes + 1, 3)) * teinte
        sol = np.clip(pts[:, 2] / 0.9, 0, 1)                        # le pied plus sombre et un peu moussu
        col *= (0.62 + 0.38 * sol)[:, None, None]
        if racines:
            creux = np.linalg.norm(som - pts[:, None], axis=2) / np.linalg.norm(som - pts[:, None], axis=2).max(1, keepdims=True)
            col *= (0.55 + 0.45 * creux ** 1.5)[..., None]
        self.bois.append((som.reshape(-1, 3), tri, nor.reshape(-1, 3), col.reshape(-1, 3), uv.reshape(-1, 2)))

    # ---- feuilles
    def poser(self, forme, base, axe, dehors, taille, normale, bas, bout, large=1.0):
        """Toutes les feuilles d'un coup : base, axe (vers la pointe), dehors (côté visible), taille, normale de la touffe, couleurs."""
        g, tri = forme
        n, m = len(base), len(g)
        a = unit(axe)
        c = np.cross(dehors, a)
        c = unit(np.where(np.linalg.norm(c, axis=1, keepdims=True) < 1e-4, np.cross(a, (0.31, 0.9, 0.3)), c))
        d = np.cross(a, c)
        t = np.asarray(taille)[:, None, None]
        s = base[:, None] + t * (g[None, :, :1] * a[:, None] + large * g[None, :, 1:2] * c[:, None] + g[None, :, 2:] * d[:, None])
        mel = np.clip(g[:, 0], 0, 1)[None, :, None] ** 0.8
        col = bas[:, None] * (1 - mel) + bout[:, None] * mel
        nor = unit(normale[:, None] * 1.0 + d[:, None] * 0.35)
        f = (tri[None] + (np.arange(n) * m)[:, None, None]).reshape(-1, 3)
        self.feuilles.append((s.reshape(-1, 3), f, np.broadcast_to(nor, s.shape).reshape(-1, 3), col.reshape(-1, 3),
                              np.zeros((n * m, 2))))

    def coeur(self, c, r, couleur, sub=3):
        """Le dedans sombre d'une touffe : on ne voit pas à travers, et la lumière s'y perd."""
        import bmesh
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1.0)
        v = np.array([x.co[:] for x in bm.verts])
        f = np.array([[x.index for x in p.verts] for p in bm.faces])
        bm.free()
        ph = self.rng.uniform(0, 6.28, 6)
        b = 1 + 0.16 * np.sin(3.1 * v[:, 0] + ph[0]) * np.sin(3.7 * v[:, 1] + ph[1]) + 0.12 * np.sin(5.3 * v[:, 2] + ph[2] + 2 * v[:, 0])
        s = c + v * b[:, None] * np.asarray(r)
        col = couleur * (0.75 + 0.45 * np.clip(v[:, 2:], 0, 1))
        self.feuilles.append((s, f, v, col, np.zeros((len(v), 2))))

    def touffe(self, c, r, nb, taille, forme, tons, centre, rayon, tombe=0.55, bas_z=-0.72, large=1.0, dresse=0.0, coeur=0.72, trous=0.0, dedans=0.42):
        """Une touffe : des feuilles en tuiles sur un ellipsoïde irrégulier, plus claires dessus et au soleil, sombres dessous.
        `dedans` : une deuxième couche de feuilles, plus sombre, sous la première : de près, on ne voit jamais le cœur lisse."""
        if dedans:
            nuit = tuple(x * k for x, k in zip(tons, (0.55, 0.50, 0.42, 0.40)))
            self.touffe(c, np.asarray(r, float) * 0.80, max(8, int(nb * dedans)), taille * 1.15, forme, nuit, centre, rayon, tombe * 0.6, bas_z - 0.12, large, dresse, 0, 0.0, 0)
            coeur *= 0.82
        rng, c, r = self.rng, np.asarray(c, float), np.asarray(r, float)
        k = np.arange(nb)
        z = 1 - (k + 0.5) / nb * (1 - bas_z)
        a = k * 2.39996 + rng.uniform(-0.45, 0.45, nb)
        q = np.sqrt(np.clip(1 - z * z, 0, 1))
        n = np.stack([q * np.cos(a), q * np.sin(a), z], 1)
        ph = rng.uniform(0, 6.28, 3)
        relief = 1 + 0.13 * np.sin(3.3 * n[:, 0] + ph[0]) * np.sin(3.9 * n[:, 1] + ph[1]) + 0.10 * np.sin(4.7 * n[:, 2] + ph[2])
        if trous:
            garde = rng.random(nb) > trous
            n, z, relief = n[garde], z[garde], relief[garde]
            nb = len(n)
        o = c + n * r * (relief * rng.uniform(0.86, 1.10, nb))[:, None]
        lat = unit(rng.normal(0, 1, (nb, 3)))
        lat = unit(lat - n * np.sum(lat * n, 1, keepdims=True))
        # l'axe : vers le dehors, retombant comme un vrai feuillage ; `dresse` : vers le ciel (cyprès, aiguilles)
        axe = unit(lat * 0.55 + n * rng.uniform(0.35, 0.85, nb)[:, None] - HAUT * (tombe * (1 - 0.6 * np.clip(z, 0, 1)))[:, None] + HAUT * dresse)
        dehors = unit(n + HAUT * 0.55 + rng.normal(0, 0.18, (nb, 3)))
        t = taille * rng.uniform(0.74, 1.22, nb)
        # clarté : le haut de la touffe, le haut et le dehors de l'arbre, un peu de hasard ; par paquets, pas feuille à feuille
        gc = unit(o - np.asarray(centre))
        dist = np.linalg.norm(o - np.asarray(centre), axis=1) / rayon
        paquet = 0.10 * np.sin(4.0 * o[:, 0] + ph[0]) * np.sin(4.0 * o[:, 1] + ph[1])
        h = np.clip(0.34 + 0.34 * z + 0.20 * gc[:, 2] + 0.16 * (dist - 0.7) + paquet + rng.normal(0, 0.07, nb), 0, 1)[:, None]
        ombre, milieu, clair, bout = tons
        col = np.where(h < 0.5, ombre + (milieu - ombre) * (h / 0.5), milieu + (clair - milieu) * ((h - 0.5) / 0.5))
        col = col * rng.uniform(0.90, 1.10, (nb, 1))
        pointe = col + (bout - col) * (0.18 + 0.42 * h)
        normale = unit(n * 0.8 + gc * 0.6 + HAUT * 0.25)
        self.poser(forme, o - axe * (t * 0.45)[:, None], axe, dehors, t, normale, col * 0.72, pointe, large)
        if coeur:
            self.coeur(c - HAUT * r[2] * 0.05, r * coeur, ombre * 0.55, 2)

    # ---- ossature : chaque touffe est tenue par une branche partie du bois le plus proche
    def ossature(self, tronc, r_tronc, touffes, ouverture=0.45, teinte=(1, 1, 1), ech_uv=1.0, racines=0.6, cotes=18, r_bout=0.035, expo=2.4,
                 depart=0.45, bosses=0.05):
        """tronc : points du pied au sommet ; touffes : centres. Rayons par « somme des branches portées » (r^expo s'additionne)."""
        P = [np.asarray(p, float) for p in tronc]
        parent = [-1] + list(range(len(P) - 1))
        base_n = len(P)
        chemins = []
        fourche = P[-1]
        for c in sorted((np.asarray(t, float) for t in touffes), key=lambda t: np.linalg.norm(t - fourche)):
            # le point de départ : proche, plus bas que la touffe, et pas trop bas sur le tronc
            pts = np.array(P)
            v = c - pts
            d = np.linalg.norm(v, axis=1)
            monte = v[:, 2] / np.maximum(d, 1e-6)
            cout = d * (1 + 1.4 * np.clip(ouverture - monte, 0, 2))
            cout[:max(1, int(base_n * depart))] += 1e3
            k = int(np.argmin(cout))
            a = pts[k]
            avant = unit(a - pts[parent[k]]) if parent[k] >= 0 else HAUT
            L = np.linalg.norm(c - a)
            m1 = a + (avant * 0.55 + unit(c - a) * 0.6) * L * 0.38
            m2 = c - (HAUT * 0.45 + unit(c - a) * 0.5) * L * 0.25
            n = max(3, int(L / 0.38))
            u = np.linspace(0, 1, n + 1)[1:, None]
            courbe = (1 - u) ** 3 * a + 3 * (1 - u) ** 2 * u * m1 + 3 * (1 - u) * u * u * m2 + u ** 3 * c
            courbe[:-1] += self.rng.normal(0, 0.035 * min(1.0, L / 2), courbe[:-1].shape)
            ids, p = [k], k
            for q in courbe:
                P.append(q)
                parent.append(p)
                p = len(P) - 1
                ids.append(p)
            chemins.append(ids)
        w = np.zeros(len(P))
        for ids in chemins:
            w[ids[-1]] += r_bout ** expo
        for k in range(len(P) - 1, 0, -1):
            w[parent[k]] += w[k]
        r = np.maximum(w, 1e-12) ** (1 / expo)
        ech = r_tronc / r[0]
        r = np.where(np.arange(len(P)) < base_n, r * ech, np.minimum(r * ech, r_tronc * 0.62))
        # le tronc s'affine régulièrement
        tr = np.arange(base_n)
        r[tr] = np.maximum(r[tr], r_tronc * (1 - 0.42 * tr / max(1, base_n - 1)))
        P = np.array(P)
        fin, rf = unit(P[base_n - 1] - P[base_n - 2]), r[base_n - 1]
        dome = [P[base_n - 1] + fin * rf * x for x in (0.35, 0.62, 0.78, 0.84)]
        self.tube(np.concatenate([P[tr], dome]), np.concatenate([r[tr], rf * np.array((0.90, 0.66, 0.36, 0.02))]), cotes, teinte, ech_uv,
                  racines=racines, bosses=bosses)
        for ids in chemins:
            rr = r[ids].copy()
            rr[0] = min(rr[0], rr[1] * 1.5)
            if len(rr) > 3:                                          # l'empattement d'une branche sur son bois
                rr[0], rr[1] = rr[0] * 1.10, rr[1] * 1.10
            rr = np.maximum(rr, 0.022)
            self.tube(P[ids], rr, 10 if rr[0] > 0.12 else 7, teinte, ech_uv, bosses=0.05)
        return P

    # ---- maillage Blender
    def objet(self, mats):
        me = bpy.data.meshes.new("SM_NAT_" + self.nom)
        V, F, N, C, U, M, base = [], [], [], [], [], [], 0
        for mat, liste in ((0, self.bois), (1, self.feuilles)):
            for s, f, n, c, uv in liste:
                V.append(s), F.append(f + base), N.append(n), C.append(c), U.append(uv), M.append(np.full(len(f), mat))
                base += len(s)
        V, F, N, C, U, M = (np.concatenate(x) for x in (V, F, N, C, U, M))
        me.vertices.add(len(V))
        me.vertices.foreach_set("co", V.astype(np.float32).ravel())
        me.loops.add(F.size)
        me.loops.foreach_set("vertex_index", F.astype(np.int32).ravel())
        me.polygons.add(len(F))
        me.polygons.foreach_set("loop_start", np.arange(0, F.size, 3, dtype=np.int32))
        me.polygons.foreach_set("material_index", M.astype(np.int32))
        me.polygons.foreach_set("use_smooth", np.ones(len(F), bool))
        ix = F.ravel()
        uv = me.uv_layers.new(name="UV")
        uv.data.foreach_set("uv", U[ix].astype(np.float32).ravel())
        cc = me.color_attributes.new("Couleur", "FLOAT_COLOR", "CORNER")
        cc.data.foreach_set("color", np.concatenate([np.sqrt(np.clip(C[ix] / PLEIN, 0, 1)), np.ones((len(ix), 1))], 1).astype(np.float32).ravel())
        me.update(calc_edges=True)
        me.normals_split_custom_set(unit(N[ix]).astype(np.float32).tolist())
        for m in mats:
            me.materials.append(m)
        ob = bpy.data.objects.new(me.name, me)
        bpy.context.scene.collection.objects.link(ob)
        print(f"[nature] {me.name} : {len(F)} triangles, dont {int((M == 1).sum())} de feuilles ; "
              f"{V[:, 2].max():.1f} m de haut, {np.ptp(V[:, 0]):.1f} m de large", flush=True)
        return ob


def tons(*h):
    return tuple(lin(x) for x in h)


# les quatre tons d'un feuillage : ombre, milieu, soleil, pointe
T_PLATANE = tons("#2B5E30", "#6AA032", "#B6CF3E", "#F0E670")
T_TILLEUL = tons("#2C6430", "#6CA834", "#B2D23E", "#EEEB72")
T_CHENE = tons("#24522E", "#528C32", "#98BA3C", "#DADF62")
T_PIN = tons("#204E34", "#4A863A", "#90B242", "#D6D868")
T_CYPRES = tons("#143828", "#2A5E36", "#5C8A3E", "#9CB256")
T_SAPIN = tons("#163C32", "#2C6446", "#5C8E52", "#A2B86E")
T_PALME = tons("#1F5030", "#3F8034", "#80A83A", "#CDCB5C")
T_OLIVIER = tons("#3A5A44", "#6C8A62", "#A3B586", "#DCE0B4")
T_BUISSON = tons("#235428", "#4F8E30", "#93BC3E", "#D6E066")


def couronne(rng, centre, rayons, nb, r0, r1, ecart, bas=-0.55, coeur=2):
    """Des centres de touffes répartis sur une couronne, espacés, plus gros en bas ; `coeur` : quelques-uns au milieu."""
    c, R, sortie = np.asarray(centre, float), np.asarray(rayons, float), []
    for essai in range(6000):
        if len(sortie) >= nb:
            break
        v = unit(rng.normal(0, 1, 3))
        if v[2] < bas:
            continue
        r = rng.uniform(r0, r1) * (1.12 - 0.22 * max(0.0, v[2]))
        p = c + v * R * rng.uniform(0.86, 1.06)
        if all(np.linalg.norm(p - q) > ecart * (r + s) / 2 for q, s in sortie):
            sortie.append((p, r))
    for _ in range(coeur):
        sortie.append((c + rng.normal(0, 0.28, 3) * R, (r0 + r1) / 2))
    return sortie


def courbe_tronc(rng, h, penche=0.15, n=9, onde=0.10):
    z = np.linspace(-0.25, h, n)
    a = rng.uniform(0, 6.28)
    x = penche * np.clip(z / h, 0, 1) ** 1.6 + onde * np.sin(z / h * 4.2 + a) * np.clip(z / h, 0, 1)
    y = onde * np.sin(z / h * 3.3 + a * 1.7) * np.clip(z / h, 0, 1)
    return np.stack([x, y, z], 1)


# ---------------------------------------------------------------- les espèces
def platane(nom, graine, h=11.5, large=4.6, tronc=2.9, r=0.42, nb=26, taille=0.40):
    a = Arbre(nom, graine)
    c = np.array((0.2, 0.0, tronc + (h - tronc) * 0.53))
    R = np.array((large * 0.80, large * 0.80, (h - tronc) * 0.47))
    tt = couronne(a.rng, c, R, nb, 0.82, 1.22, 1.16, bas=-0.70, coeur=2)
    a.ossature(courbe_tronc(a.rng, tronc, 0.25), r, [p - HAUT * s * 0.45 for p, s in tt], teinte=np.array((1.0, 0.98, 0.94)), ech_uv=1.35,
               racines=1.05, r_bout=0.05)
    for p, s in tt:
        a.touffe(p, (s, s, s * 0.82), int(190 * s * s), taille, LOBES, T_PLATANE, c - HAUT * R[2] * 0.4, max(R) * 1.35, trous=0.10,
                 coeur=0.62)
    return a


def tilleul(nom, graine, h=7.2, large=1.9, tronc=1.9, r=0.13, nb=24):
    a = Arbre(nom, graine)
    c = np.array((0.0, 0.0, tronc + (h - tronc) * 0.50))
    R = np.array((large * 0.74, large * 0.74, (h - tronc) * 0.44))
    tt = [(p - np.array((p[0], p[1], 0)) * 0.42 * np.clip((p[2] - c[2]) / R[2], 0, 1), s) for p, s in
          couronne(a.rng, c, R, nb, 0.52, 0.74, 1.00, bas=-0.80, coeur=3)]
    a.ossature(courbe_tronc(a.rng, tronc + 1.6, 0.05, onde=0.04), r, [p - HAUT * s * 0.4 for p, s in tt],
               teinte=GRIS_BRUN * 1.05, ech_uv=0.9, racines=0.35, cotes=12, r_bout=0.018)
    for p, s in tt:
        a.touffe(p, (s, s, s * 0.88), int(270 * s * s), 0.27, OVALE, T_TILLEUL, c - HAUT * R[2] * 0.4, max(R) * 1.3, trous=0.05, large=1.25)
    return a


def chene(nom, graine, h=9.5, large=4.4, tronc=2.0, r=0.36, nb=27):
    a = Arbre(nom, graine)
    c = np.array((0.3, 0.0, tronc + (h - tronc) * 0.50))
    R = np.array((large * 0.82, large * 0.82, (h - tronc) * 0.41))
    tt = couronne(a.rng, c, R, nb, 0.85, 1.25, 1.08, bas=-0.50, coeur=3)
    a.ossature(courbe_tronc(a.rng, tronc, 0.35, onde=0.16), r, [p - HAUT * s * 0.45 for p, s in tt], teinte=GRIS_BRUN,
               ech_uv=1.1, racines=0.65, r_bout=0.045)
    for p, s in tt:
        a.touffe(p, (s, s, s * 0.72), int(225 * s * s), 0.31, OVALE, T_CHENE, c - HAUT * R[2] * 0.4, max(R) * 1.35, trous=0.06, large=1.2)
    return a


def olivier(nom, graine):
    a = Arbre(nom, graine)
    c = np.array((0.1, 0.0, 3.9))
    R = np.array((2.0, 2.0, 1.45))
    tt = couronne(a.rng, c, R, 19, 0.62, 0.95, 0.88, bas=-0.55, coeur=2)
    a.ossature(courbe_tronc(a.rng, 1.5, 0.35, onde=0.20), 0.32, [p - HAUT * s * 0.4 for p, s in tt], teinte=GRIS_BRUN * 1.25,
               ech_uv=0.8, racines=0.75, r_bout=0.032, bosses=0.12)
    for p, s in tt:
        a.touffe(p, (s, s, s * 0.78), int(430 * s * s), 0.25, FINE, T_OLIVIER, c - HAUT, 2.9, trous=0.10, large=1.35, tombe=0.35)
    return a


def pin(nom, graine, h=12.0, penche=1.6):
    a = Arbre(nom, graine)
    rng = a.rng
    z = np.linspace(-0.25, h * 0.66, 13)
    u = z / z[-1]
    tr = np.stack([penche * (0.62 * np.sin(u * 5.0) * (1 - 0.35 * u) + 0.75 * u), 0.35 * np.sin(u * 3.6 + graine) - 0.35 * math.sin(graine), z], 1)
    haut = tr[-1]
    tt = []
    for k in range(20):                                       # l'ombrelle : des coussins sur un dôme
        q = math.sqrt((k + 0.4) / 20)
        b = k * 2.39996 + rng.uniform(-0.3, 0.3)
        p = np.array((haut[0] + 4.3 * q * math.cos(b), haut[1] + 4.3 * q * math.sin(b), h - 0.8 - 2.1 * q ** 2.2 + rng.uniform(-0.28, 0.28)))
        tt.append((p, rng.uniform(1.0, 1.38) * (1.05 - 0.12 * q)))
    for b in rng.uniform(0, 6.28, 2):                         # deux coussins plus bas, comme sur la planche
        p = haut + np.array((2.4 * math.cos(b), 2.4 * math.sin(b), 0.55))
        tt.append((p, 0.95))
    a.ossature(tr, 0.36, [p - HAUT * s * 0.25 for p, s in tt], teinte=np.array((0.92, 0.80, 0.72)), ech_uv=1.2, racines=0.45, r_bout=0.04,
               ouverture=0.15, depart=0.75)
    for p, s in tt:
        a.touffe(p, (s, s, s * 0.60), int(190 * s * s), 0.36, AIGRETTE, T_PIN, (haut[0], haut[1], h - 3.4), 5.4, tombe=0.0, bas_z=-0.62,
                 dresse=0.45, coeur=0.74)
    return a


def cypres(nom, graine, h=10.0, r=1.05):
    a = Arbre(nom, graine)
    a.tube([(0, 0, -0.25), (0, 0, 0.5), (0.02, 0, 1.4)], [0.21, 0.17, 0.13], 10, GRIS_BRUN, 0.9, racines=0.35)
    n = 3000
    k = np.arange(n)
    u = (k + 0.5) / n
    z = 0.55 + (h - 0.55) * u ** 1.12
    t = (z - 0.55) / (h - 0.55)
    prof = r * np.sin(np.clip(t * 0.93 + 0.07, 0, 1) * math.pi) ** 0.62 * (1 - 0.42 * t)
    b = k * 2.39996
    bosse = 1 + 0.12 * np.sin(5 * b + 7 * t) + 0.10 * np.sin(3 * b - 16 * t) + 0.07 * np.sin(24 * t + 2 * b)
    n_ = np.stack([np.cos(b), np.sin(b), np.full(n, 0.22)], 1)
    o = np.stack([np.cos(b) * prof * bosse, np.sin(b) * prof * bosse, z], 1)
    rng = a.rng
    axe = unit(n_ * rng.uniform(0.18, 0.55, (n, 1)) + HAUT * 1.0 + rng.normal(0, 0.12, (n, 3)))
    hh = np.clip(0.30 + 0.30 * t + 1.9 * (bosse - 1) + rng.normal(0, 0.08, n), 0, 1)[:, None]
    om, mi, cl, bo = T_CYPRES
    col = np.where(hh < 0.5, om + (mi - om) * hh * 2, mi + (cl - mi) * (hh * 2 - 1))
    taille = rng.uniform(0.40, 0.62, n)
    a.poser(RAMEAU, o - axe * (taille * 0.4)[:, None], axe, unit(n_ + rng.normal(0, 0.2, (n, 3))), taille, unit(n_), col * 0.7,
            col + (bo - col) * 0.45 * hh, 0.9)
    for q in np.linspace(0.04, 0.93, 9):                      # le cœur sombre, en fuseau
        zz = 0.55 + (h - 0.55) * q
        rr = r * math.sin(min(1, q * 0.93 + 0.07) * math.pi) ** 0.62 * (1 - 0.42 * q) * 0.80
        a.coeur(np.array((0, 0, zz)), (rr, rr, h * 0.085), T_CYPRES[0] * 0.5, 2)
    return a


def sapin(nom, graine, h=13.5, large=3.3):
    a = Arbre(nom, graine)
    rng = a.rng
    z = np.linspace(-0.25, h * 0.985, 12)
    a.tube(np.stack([0.06 * np.sin(z), 0.05 * np.cos(z * 1.3), z], 1), 0.27 * (1 - 0.93 * np.clip(z, 0, h) / h), 12,
           GRIS_BRUN * 0.9, 1.0, racines=0.4)
    om, mi, cl, bo = T_SAPIN
    B, A, D, T, N, C1, C2 = [], [], [], [], [], [], []
    etages = 25
    for e in range(etages):
        f = e / (etages - 1)
        z0 = 1.25 + (h - 1.55) * f ** 0.94
        L0 = large * (1 - f) ** 0.86 + 0.28
        nb = 8 if f < 0.5 else 7 if f < 0.8 else 5
        for i in range(nb):
            b = 2 * math.pi * (i + 0.5 * (e % 2)) / nb + rng.uniform(-0.16, 0.16)
            L = L0 * rng.uniform(0.66, 1.15)
            dh = np.array((math.cos(b), math.sin(b), 0.0))
            lat = np.array((-dh[1], dh[0], 0.0))
            zb = z0 + rng.uniform(-0.30, 0.30) * (1 - 0.6 * f)
            u = np.linspace(0, 1, 6)
            chute = lambda x: 0.06 * x - 0.80 * x ** 1.4 + 0.30 * x ** 3.5          # la branche tombe puis se relève au bout  # noqa: E731
            pts = np.array([dh * L * x + HAUT * (zb + L * chute(x)) for x in u])
            if L > 0.9:
                a.tube(pts, 0.05 * (1 - 0.8 * u) * (0.5 + L / large * 0.6), 4, GRIS_BRUN * 0.8, 0.6)
            n = max(5, int(L * 7.5))
            for k in range(n):
                x = 0.16 + 0.84 * (k + 0.5) / n
                p = dh * L * x + HAUT * (zb + L * chute(x))
                pente = 0.06 - 1.12 * x ** 0.4 + 1.05 * x ** 2.5
                dv = unit(dh + HAUT * pente)
                w = (1 - x) ** 0.7 * 0.55 + 0.20
                for s in (-1, 1, 0) if k % 2 == 0 or x > 0.8 else (-1, 1):
                    B.append(p + HAUT * 0.03 * rng.normal())
                    A.append(dv * (0.75 if s else 1.0) + lat * s * rng.uniform(0.55, 0.95) - HAUT * rng.uniform(0.08, 0.34))
                    D.append(HAUT + dh * 0.35 + rng.normal(0, 0.10, 3))
                    T.append((0.40 + 0.62 * w) * rng.uniform(0.85, 1.18) * (0.62 + 0.38 * min(1, L / 1.8)))
                    N.append(dh * 0.75 + HAUT * 0.62)
                    v = float(np.clip(0.14 + 0.66 * x + 0.20 * f + rng.normal(0, 0.08), 0, 1))
                    c = om + (mi - om) * v * 2 if v < 0.5 else mi + (cl - mi) * (v * 2 - 1)
                    C1.append(c * 0.66)
                    C2.append(c + (bo - c) * 0.45 * v)
        a.coeur(np.array((0, 0, z0 - 0.30 * L0)), (L0 * 0.40, L0 * 0.40, 0.75), om * 0.42, 2)
    top = np.array((0, 0, h))
    for k in range(10):
        b = 2.4 * k
        B.append(top - HAUT * (0.05 + 0.07 * k)), A.append(HAUT + 0.35 * np.array((math.cos(b), math.sin(b), 0)) * (0.3 + 0.12 * k))
        D.append(np.array((math.cos(b), math.sin(b), 0.2))), T.append(0.42), N.append(HAUT), C1.append(mi), C2.append(cl)
    a.poser(RAMEAU, *(np.array(x, float) for x in (B, A, D, T)), unit(np.array(N)), np.array(C1), np.array(C2), 1.15)
    return a


def palmier(nom, graine, h=8.5, penche=0.5, nb=34, longue=3.1):
    a = Arbre(nom, graine)
    rng = a.rng
    n = int(h / 0.13)
    z = np.linspace(-0.25, h, n)
    u = np.clip(z / h, 0, 1)
    tr = np.stack([penche * u ** 1.8, 0.10 * np.sin(u * 3), z], 1)
    r = 0.24 - 0.05 * u + 0.12 * np.exp(-u * 14) + 0.13 * np.exp(-((u - 0.965) / 0.045) ** 2)
    a.tube(tr, r, 14, np.array((1.10, 1.35, 1.48)), 0.55, racines=0.35, ecaille=0.13, bosses=0.03)
    som = tr[-1]
    om, mi, cl, bo = T_PALME
    B, A, D, T, N, C1, C2, W = [], [], [], [], [], [], [], []
    for i in range(nb):
        f = (i + 0.5) / nb                                    # 0 : jeune palme dressée ; 1 : vieille palme qui retombe
        b = i * 2.39996 + rng.uniform(-0.15, 0.15)
        dh = np.array((math.cos(b), math.sin(b), 0.0))
        lat = np.array((-dh[1], dh[0], 0.0))
        L = longue * rng.uniform(0.88, 1.10) * (0.80 + 0.25 * math.sin(f * math.pi))
        mont = 1.85 - 2.05 * f
        x = np.linspace(0, 1, 9)
        courbe = lambda t: som + dh * L * (t * math.cos(mont * 0.75) + 0.10 * t * t) + HAUT * L * (math.sin(mont * 0.75) * t - (0.30 + 0.24 * f) * t ** 2.4)  # noqa: E731
        a.tube([courbe(t) for t in x], 0.045 * (1 - 0.82 * x), 5, np.array((0.80, 0.78, 0.36)), 0.6)
        m = 26
        for k in range(m):
            t = 0.12 + 0.88 * (k + 0.5) / m
            p, q = courbe(t), courbe(min(1.0, t + 0.02))
            dv = unit(q - p + 1e-6)
            haut = unit(np.cross(lat, dv)) * -1
            haut = haut if haut[2] > 0 else -haut
            long_ = 0.80 * math.sin(math.pi * min(1, 0.16 + t * 0.80)) ** 0.6
            for s in (-1, 1):
                B.append(p)
                A.append(dv * 0.62 + lat * s * 0.85 + haut * 0.28 - HAUT * (0.18 + 0.35 * t))
                D.append(haut + lat * s * -0.25)
                T.append(long_ * rng.uniform(0.9, 1.1))
                N.append(unit(HAUT * 0.7 + dh * 0.5 + haut * 0.4))
                v = float(np.clip(0.78 - 0.62 * f + 0.22 * t + rng.normal(0, 0.05), 0, 1))
                c = om + (mi - om) * v * 2 if v < 0.5 else mi + (cl - mi) * (v * 2 - 1)
                C1.append(c * 0.80)
                C2.append(c + (bo - c) * (0.25 + 0.35 * v))
    a.poser(FINE, *(np.array(x, float) for x in (B, A, D, T)), np.array(N), np.array(C1), np.array(C2), 0.50)
    return a


def buisson(nom, graine, r=0.75, fleurs=None):
    a = Arbre(nom, graine)
    rng = a.rng
    c = np.array((0, 0, r * 0.36))
    tt = [(np.array((0.0, 0.0, r * 0.46)), r * 0.72)]
    for k in range(6):
        b = k * 2.39996 + rng.uniform(-0.3, 0.3)
        d = r * rng.uniform(0.45, 0.72)
        tt.append((np.array((d * math.cos(b), d * math.sin(b), r * rng.uniform(0.12, 0.34))), r * rng.uniform(0.42, 0.58)))
    for p, s in tt:
        a.touffe(p, (s, s, s * 0.88), int(520 * s * s) + 40, 0.155, OVALE, T_BUISSON, c - HAUT * 0.3, r * 1.5, bas_z=-0.75, large=1.2)
    return a


ESPECES = {
    "Platane_A": lambda n: platane(n, 3, h=12.0, nb=30), "Platane_B": lambda n: platane(n, 17, h=10.8, large=3.9, tronc=3.1, r=0.36, nb=25),
    "Platane_C": lambda n: platane(n, 29, h=9.2, large=3.0, tronc=2.6, r=0.27, nb=20, taille=0.36),
    "Tilleul_A": lambda n: tilleul(n, 5), "Tilleul_B": lambda n: tilleul(n, 8, h=6.4, large=1.8, nb=21),
    "Chene_A": lambda n: chene(n, 7), "Chene_B": lambda n: chene(n, 21, h=8.2, large=3.9, nb=24),
    "Olivier_A": lambda n: olivier(n, 11),
    "Pin_A": lambda n: pin(n, 2), "Pin_B": lambda n: pin(n, 9, h=10.2, penche=-1.1),
    "Cypres_A": lambda n: cypres(n, 4),
    "Sapin_A": lambda n: sapin(n, 6), "Sapin_B": lambda n: sapin(n, 15, h=10.5, large=2.7),
    "Palmier_A": lambda n: palmier(n, 12), "Palmier_B": lambda n: palmier(n, 19, h=6.6, penche=0.15, nb=30, longue=2.8),
    "Buisson_A": lambda n: buisson(n, 13), "Buisson_B": lambda n: buisson(n, 23, r=0.60),
}
ECORCES = {"Platane": "ecorce_platane.png"}


# ---------------------------------------------------------------- matières, décor et rendu de contrôle (Blender)
def matiere(nom, image=None):
    m = bpy.data.materials.new(nom)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    lu = nt.nodes.new("ShaderNodeVertexColor")
    lu.layer_name = "Couleur"
    ca, vc = nt.nodes.new("ShaderNodeVectorMath"), nt.nodes.new("ShaderNodeVectorMath")
    ca.operation, vc.operation = "MULTIPLY", "SCALE"
    nt.links.new(lu.outputs[0], ca.inputs[0]), nt.links.new(lu.outputs[0], ca.inputs[1]), nt.links.new(ca.outputs[0], vc.inputs[0])
    vc.inputs["Scale"].default_value = PLEIN
    if image:
        t = nt.nodes.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(image)
        mx = nt.nodes.new("ShaderNodeMix")
        mx.data_type, mx.blend_type = "RGBA", "MULTIPLY"
        mx.inputs[0].default_value = 1.0
        nt.links.new(t.outputs[0], mx.inputs[6]), nt.links.new(vc.outputs[0], mx.inputs[7])
        nt.links.new(mx.outputs[2], b.inputs["Base Color"])
        b.inputs["Roughness"].default_value = 0.9
    else:                                                      # feuille : la lumière passe un peu au travers
        nt.links.new(vc.outputs[0], b.inputs["Base Color"])
        b.inputs["Roughness"].default_value = 0.6
        tr = nt.nodes.new("ShaderNodeBsdfTranslucent")
        nt.links.new(vc.outputs[0], tr.inputs[0])
        mi = nt.nodes.new("ShaderNodeMixShader")
        mi.inputs[0].default_value = 0.35
        nt.links.new(b.outputs[0], mi.inputs[1]), nt.links.new(tr.outputs[0], mi.inputs[2])
        nt.links.new(mi.outputs[0], nt.nodes["Material Output"].inputs[0])
    return m


def rendre(objets, nom):
    sc = bpy.context.scene
    x = 0.0
    for ob in objets:
        b = np.array(ob.bound_box)
        ob.location = (x - b[:, 0].min(), 0, 0)
        x += np.ptp(b[:, 0]) + 0.6
    haut = max(np.array(o.bound_box)[:, 2].max() for o in objets)
    me = bpy.data.meshes.new("Sol")
    me.from_pydata([(-200, -200, 0), (200, -200, 0), (200, 200, 0), (-200, 200, 0)], [], [(0, 1, 2, 3)])
    ms = bpy.data.materials.new("Sol")
    ms.use_nodes = True
    ms.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*lin("#C9BFB2"), 1)
    me.materials.append(ms)
    sc.collection.objects.link(bpy.data.objects.new("Sol", me))
    sol = bpy.data.lights.new("Soleil", "SUN")
    sol.energy, sol.angle, sol.color = 5.0, math.radians(1.5), (1.0, 0.82, 0.60)
    ob = bpy.data.objects.new("Soleil", sol)
    ob.rotation_euler = (math.radians(48), 0, math.radians(-42))
    sc.collection.objects.link(ob)
    w = bpy.data.worlds.new("Ciel")
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (*lin("#A9B4DC"), 1)
    w.node_tree.nodes["Background"].inputs[1].default_value = 0.85
    sc.world = w
    cam = bpy.data.cameras.new("Vue")
    cam.lens, cam.sensor_width = 50, 36
    larg, tx, ty = x + 1.5, 1920, 1080
    d = max(larg * 50 / 36, (haut + 1.5) * 50 / 36 * tx / ty) * 1.02
    oc = bpy.data.objects.new("Vue", cam)
    oc.location, oc.rotation_euler = (x / 2 - 0.3, -d, haut * 0.47), (math.radians(90), 0, 0)
    sc.collection.objects.link(oc)
    sc.camera = oc
    sc.render.engine = "CYCLES"
    p = bpy.context.preferences.addons["cycles"].preferences
    p.compute_device_type = "OPTIX"
    p.get_devices()
    for dv in p.devices:
        dv.use = True
    sc.cycles.device, sc.cycles.samples, sc.cycles.use_denoising = "GPU", 48, True
    sc.render.resolution_x, sc.render.resolution_y = tx, ty
    sc.view_settings.view_transform = "Standard"
    sc.render.image_settings.file_format = "JPEG"
    sc.render.filepath = os.path.join(SORTIE, f"rendu_{nom}.jpg")
    bpy.ops.render.render(write_still=True)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["tous", "rendu"]
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    noms = list(ESPECES) if args[0] == "tous" else args[0].split(",")
    os.makedirs(os.path.join(SORTIE, "fbx"), exist_ok=True)
    feuille, ecorces, objets = matiere("NAT_Feuilles"), {}, []
    for nom in noms:
        e = ECORCES.get(nom.split("_")[0], "ecorce_brune.png")
        chemin = os.path.join(TEXTURES, e)
        if e not in ecorces:
            ecorces[e] = matiere("NAT_" + e[:-4].capitalize(), chemin if os.path.exists(chemin) else None)
        ob = ESPECES[nom](nom).objet([ecorces[e], feuille])
        objets.append(ob)
        if "fbx" in args:
            bpy.ops.object.select_all(action="DESELECT")
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
            bpy.ops.export_scene.fbx(filepath=os.path.join(SORTIE, "fbx", ob.name + ".fbx"), use_selection=True, object_types={"MESH"},
                                     apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE", mesh_smooth_type="OFF", add_leaf_bones=False,
                                     bake_anim=False, path_mode="AUTO", axis_forward="-Y", axis_up="Z", colors_type="LINEAR")
    if "rendu" in args:
        rendre(objets, args[args.index("rendu") + 1] if args[-1] not in ("rendu", "fbx") else "arbres")


if __name__ == "__main__":
    main()
