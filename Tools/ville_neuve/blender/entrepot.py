"""DA6 (31/12) : l'entrepôt du port au style de la charte DA3, à la place du hangar gris du pack, dans la même emprise
(ligne ENTREPOT_2 de Batiments_VilleNeuve.csv, 30 x 18 m). Halle de brique à deux voûtes, on y entre et on s'y cache.

  BLENDER_USER_EXTENSIONS=<dossier vide> blender -b --factory-startup --python Tools/ville_neuve/blender/entrepot.py -- [options]
  --rendu <dossier>  images de travail (rue, arrière, intérieur)
  --fbx <dossier>    VN_Entrepot (plein), VN_Entrepot_Verre (verrières) et VN_Entrepot_Collision (coque, sans chanfrein)

Repère : u le long de la façade, v vers la rue (façade à v = +8,7), z depuis le sol fini ; vu de la rue, u croît vers la gauche.

Règles de jeu : quatre accès (grand portail, porte de façade, porte de côté, quai arrière) ; deux escaliers pour la mezzanine
(personne ne tient l'unique marche) ; des caisses à hauteur d'homme près de chaque entrée ; des grilles aux fenêtres
(on voit et on tire au travers, on ne passe pas)."""
import csv
import math
import random
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).parent))
import commun as C  # noqa: E402
import gare as G  # noqa: E402

E = "VN_Entrepot_"
# matière -> (couleur, rugosité, métal, lumière) : reprises dans Unreal par poser_entrepot.py
MATIERES = {
    "Brique": ("#8E4A39", 0.85, 0.0, 0.0),
    "BriqueSombre": ("#6C382C", 0.85, 0.0, 0.0),
    "Pierre": ("#CBC2AE", 0.8, 0.0, 0.0),
    "Socle": ("#85847F", 0.8, 0.0, 0.0),
    "Zinc": ("#5F6F7E", 0.45, 0.35, 0.0),
    "Bleu": ("#355A70", 0.45, 0.4, 0.0),
    "Acier": ("#474C53", 0.5, 0.45, 0.0),
    "Bois": ("#A87A4C", 0.75, 0.0, 0.0),
    "BoisSombre": ("#72512F", 0.75, 0.0, 0.0),
    "Beton": ("#9C968B", 0.8, 0.0, 0.0),
    "Marquage": ("#B89B55", 0.7, 0.0, 0.0),
    "Rouille": ("#8E4B36", 0.6, 0.25, 0.0),
    "Baril": ("#4A6C7E", 0.45, 0.35, 0.0),
    "Toile": ("#66704F", 0.85, 0.0, 0.0),
    "Noir": ("#26282B", 0.5, 0.0, 0.0),
    "Lettres": ("#EFE6D0", 0.55, 0.0, 0.15),
    "Lampe": ("#FFD59A", 0.6, 0.0, 3.0),
    "Verre": ("#A9C6D2", 0.1, 0.2, 0.0),
}
G.MATIERES.update({E + n: v for n, v in MATIERES.items()})

U = 14.7                # demi-façade, faces extérieures des murs de côté
AV, AR = 8.7, -6.5      # faces extérieures de la façade et du mur arrière (le quai va jusqu'à v = -9)
EP = 0.4                # épaisseur des murs
H = 6.5                 # naissance des voûtes
FL = 3.0                # flèche : faîtage à 9,5 m
MEZ = 3.3               # dessus de la mezzanine


def b(a, u0, u1, v0, v1, z0, z1, mat):
    a.boite(u0, u1, v0, v1, z0, z1, E + mat)


def cylindre(a, u, v, z0, z1, r, mat, n=14):
    pts = [(u + r * math.cos(2 * math.pi * i / n), v + r * math.sin(2 * math.pi * i / n), z) for z in (z0, z1) for i in range(n)]
    faces = [tuple(range(n - 1, -1, -1)), tuple(range(n, 2 * n))]
    faces += [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)]
    a.solide(pts, faces, E + mat)


def barre(a, p0, p1, ep, u0, u1, mat):
    """Une barre inclinée dans le plan (u, z), d'épaisseur ep, de v = u0 à v = u1."""
    du, dz = p1[0] - p0[0], p1[1] - p0[1]
    l = math.hypot(du, dz) or 1.0
    nu, nz = -dz / l * ep / 2, du / l * ep / 2
    a.extrude([(p0[0] + nu, p0[1] + nz), (p1[0] + nu, p1[1] + nz), (p1[0] - nu, p1[1] - nz), (p0[0] - nu, p0[1] - nz)],
              u0, u1, E + mat)


def tourne(a, part, angle):
    """Ajoute à `a` les volumes de `part`, tournés autour de la verticale (+90 : (u, v) -> (-v, u))."""
    for mat, bm in part.bm.items():
        bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(math.radians(angle), 3, "Z"))
        temp = bpy.data.meshes.new("t")
        bm.to_mesh(temp)
        a._bm(mat).from_mesh(temp)
        bpy.data.meshes.remove(temp)


def grille(a, g, d, s, t, vf, cadre=0.18):
    """Fenêtre d'atelier : cadre de pierre, appui, barreaux d'acier tous les 45 cm au plus, sans vitre."""
    b(a, g - cadre, g, vf - EP, vf + 0.1, s, t, "Pierre")
    b(a, d, d + cadre, vf - EP, vf + 0.1, s, t, "Pierre")
    b(a, g - cadre, d + cadre, vf - EP, vf + 0.14, t, t + 0.28, "Pierre")
    b(a, g - cadre - 0.06, d + cadre + 0.06, vf - EP, vf + 0.2, s - 0.16, s, "Pierre")
    n = max(2, int(math.ceil((d - g) / 0.45)))
    for k in range(1, n):
        x = g + (d - g) * k / n
        b(a, x - 0.028, x + 0.028, vf - 0.23, vf - 0.17, s, t, "Acier")
    for z in (s + (t - s) / 3, s + 2 * (t - s) / 3):
        b(a, g, d, vf - 0.24, vf - 0.16, z - 0.028, z + 0.028, "Acier")
    for x0, x1 in ((g, g + 0.07), (d - 0.07, d)):
        b(a, x0, x1, vf - 0.26, vf - 0.14, s, t, "Acier")
    b(a, g, d, vf - 0.26, vf - 0.14, s, s + 0.07, "Acier")
    b(a, g, d, vf - 0.26, vf - 0.14, t - 0.07, t, "Acier")


def mur(a, u0, u1, vf, baies, z1=H):
    """Mur de brique face à +v, percé : baies = [(centre, largeur, appui, haut)] de gauche à droite."""
    G.mur_perce(a, u0, u1, 0.0, z1, vf, EP, [(c, w, s, t, False) for c, w, s, t in baies], E + "Brique")
    # soubassement de brique sombre, saillant, interrompu aux portes
    x = u0
    for c, w, s, _ in baies:
        if s < 0.05:
            b(a, x, c - w / 2, vf - 0.05, vf + 0.07, 0.0, 0.9, "BriqueSombre")
            x = c + w / 2
    b(a, x, u1, vf - 0.05, vf + 0.07, 0.0, 0.9, "BriqueSombre")


def pilastre(a, u, vf, large=0.7):
    b(a, u - large / 2, u + large / 2, vf - 0.1, vf + 0.18, 0.0, H, "BriqueSombre")
    b(a, u - large / 2 - 0.08, u + large / 2 + 0.08, vf - 0.1, vf + 0.24, 0.0, 0.5, "Socle")
    b(a, u - large / 2 - 0.08, u + large / 2 + 0.08, vf - 0.1, vf + 0.26, H - 0.35, H - 0.1, "Pierre")


def bandeau(a, u0, u1, vf):
    b(a, u0, u1, vf - 0.3, vf + 0.14, H - 0.1, H + 0.08, "Pierre")
    b(a, u0, u1, vf - 0.3, vf + 0.24, H + 0.08, H + 0.26, "Pierre")


def arc(u0, u1, n=18, haut=FL):
    """Points (u, z) de la voûte, de u0 à u1."""
    demi = (u1 - u0) / 2
    r = (demi * demi + haut * haut) / (2 * haut)
    cu, cz = (u0 + u1) / 2, H + haut - r
    ouvre = math.asin(demi / r)
    return [(cu + r * math.sin(-ouvre + 2 * ouvre * i / n), cz + r * math.cos(-ouvre + 2 * ouvre * i / n)) for i in range(n + 1)]


def z_arc(u0, u1, u):
    demi = (u1 - u0) / 2
    r = (demi * demi + FL * FL) / (2 * FL)
    return H + FL - r + math.sqrt(max(r * r - (u - (u0 + u1) / 2) ** 2, 0.0))


def pignon(a, u0, u1, v0, v1):
    """Le fronton arrondi d'une voûte, face à +v, percé d'un œil en demi-lune à barreaux."""
    c, r, base = (u0 + u1) / 2, 1.55, H + 0.55
    pts = arc(u0, u1)
    for gauche in (True, False):
        cote = [p for p in pts if (p[0] < c - 1e-6) == gauche and abs(p[0] - c) > 1e-6]
        oeil = [(c + r * math.cos(t), base + r * math.sin(t)) for t in
                [math.pi - math.pi / 2 * i / 8 for i in range(9)]]
        if not gauche:
            oeil = [(2 * c - x, z) for x, z in oeil]
        coin = u0 if gauche else u1
        bord = sorted(cote, key=lambda p: p[0], reverse=gauche)                      # du faîte vers le coin
        poly = [(coin, H), (c, H), (c, base), oeil[0]] + oeil[1:] + [(c, z_arc(u0, u1, c))] + bord
        sans_double = [p for i, p in enumerate(poly) if i == 0 or math.dist(p, poly[i - 1]) > 1e-4]
        if math.dist(sans_double[0], sans_double[-1]) < 1e-4:
            sans_double.pop()
        a.extrude(sans_double, v0, v1, E + "Brique")
    a.anneau(c, base, r, r + 0.26, v1 - 0.3, v1 + 0.14, E + "Pierre", 0.0, math.pi, n=11, joint=0.008)
    b(a, c - r - 0.35, c + r + 0.35, v1 - 0.3, v1 + 0.3, base - 0.18, base, "Pierre")
    for k in range(1, 8):
        t = math.pi * k / 8
        barre(a, (c, base), (c + r * math.cos(t), base + r * math.sin(t)), 0.06, v1 - 0.23, v1 - 0.17, "Acier")
    a.anneau(c, base, r * 0.45, r * 0.45 + 0.07, v1 - 0.24, v1 - 0.16, E + "Acier", 0.0, math.pi, n=10)
    # couronnement : une assise de pierre le long de la voûte
    for p0, p1 in zip(pts, pts[1:]):
        a.extrude([(p0[0], p0[1] - 0.05), (p1[0], p1[1] - 0.05), (p1[0], p1[1] + 0.34), (p0[0], p0[1] + 0.34)],
                  v0 - 0.12, v1 + 0.12, E + "Pierre")


def toit(a, verres, u0, u1, v0, v1):
    """Une voûte de tôle nervurée ; deux verrières près du faîte."""
    pts = arc(u0, u1)
    verrieres = [(-3.4, -1.0), (2.2, 4.6)]
    n = len(pts) - 1
    for i, (p0, p1) in enumerate(zip(pts, pts[1:])):
        tranches = [(v0, v1)]
        if 6 <= i < n - 6:
            tranches, x = [], v0
            for g, d in verrieres:
                tranches.append((x, g))
                verres.solide([(p0[0], g, p0[1] + 0.1), (p1[0], g, p1[1] + 0.1), (p1[0], d, p1[1] + 0.1), (p0[0], d, p0[1] + 0.1)],
                              [(0, 1, 2, 3)], E + "Verre")
                x = d
            tranches.append((x, v1))
        for g, d in tranches:
            a.extrude([(p0[0], p0[1]), (p1[0], p1[1]), (p1[0], p1[1] + 0.16), (p0[0], p0[1] + 0.16)], g, d, E + "Zinc")
    for g, d in verrieres:                                        # cadres des verrières
        i0, i1 = 6, n - 6
        for i in (i0, i1):
            p = pts[i]
            b(a, p[0] - 0.08, p[0] + 0.08, g, d, p[1] + 0.05, p[1] + 0.3, "Acier")
        for v in (g, (g + d) / 2, d):
            for p0, p1 in zip(pts[i0:i1], pts[i0 + 1:i1 + 1]):
                a.extrude([(p0[0], p0[1] + 0.08), (p1[0], p1[1] + 0.08), (p1[0], p1[1] + 0.26), (p0[0], p0[1] + 0.26)],
                          v - 0.06, v + 0.06, E + "Acier")
    k = v0 + 0.6
    while k < v1 - 0.3:                                           # nervures de la tôle
        for i, (p0, p1) in enumerate(zip(pts, pts[1:])):
            if 6 <= i < n - 6 and any(g - 0.1 < k < d + 0.1 for g, d in verrieres):
                continue
            a.extrude([(p0[0], p0[1] + 0.15), (p1[0], p1[1] + 0.15), (p1[0], p1[1] + 0.23), (p0[0], p0[1] + 0.23)],
                      k - 0.05, k + 0.05, E + "Zinc")
        k += 1.1
    c = (u0 + u1) / 2
    for v in (-5.0, 0.6, 6.4):                                    # aérateurs
        cylindre(a, c, v, H + FL, H + FL + 0.75, 0.38, "Acier")
        cylindre(a, c, v, H + FL + 0.75, H + FL + 0.92, 0.62, "Zinc")


def ferme(a, u0, u1, v):
    """Ferme d'acier sous une voûte : entrait, montants, diagonales."""
    z = H - 0.15
    b(a, u0, u1, v - 0.08, v + 0.08, z - 0.09, z + 0.09, "Acier")
    n = 6
    xs = [u0 + (u1 - u0) * k / n for k in range(n + 1)]
    hauts = [max(z_arc(u0, u1, x) - 0.06, z) for x in xs]
    for k in range(1, n):
        b(a, xs[k] - 0.05, xs[k] + 0.05, v - 0.05, v + 0.05, z, hauts[k], "Acier")
    for k in range(n):
        p0, p1 = ((xs[k], z), (xs[k + 1], hauts[k + 1])) if k < n / 2 else ((xs[k], hauts[k]), (xs[k + 1], z))
        barre(a, p0, p1, 0.09, v - 0.04, v + 0.04, "Acier")
        barre(a, (xs[k], hauts[k]), (xs[k + 1], hauts[k + 1]), 0.12, v - 0.06, v + 0.06, "Acier")


def porte_battante(a, c, w, t, vf):
    """Encadrement et vantail ouvert vers l'intérieur (on passe)."""
    g, d = c - w / 2, c + w / 2
    b(a, g - 0.16, g, vf - EP - 0.02, vf + 0.12, 0.0, t, "Pierre")
    b(a, d, d + 0.16, vf - EP - 0.02, vf + 0.12, 0.0, t, "Pierre")
    b(a, g - 0.22, d + 0.22, vf - EP - 0.02, vf + 0.18, t, t + 0.3, "Pierre")
    b(a, g - 0.06, g + 0.02, vf - EP - w + 0.05, vf - EP - 0.02, 0.05, t - 0.05, "Bleu")
    for z in (0.3, t / 2, t - 0.4):
        b(a, g + 0.02, g + 0.06, vf - EP - w + 0.1, vf - EP - 0.06, z, z + 0.12, "Acier")


def rideau(a, c, w, t, vf, bas):
    """Rideau métallique : coffre, glissières, lames baissées jusqu'à `bas` (0 = fermé)."""
    g, d = c - w / 2, c + w / 2
    b(a, g - 0.2, g, vf - 0.3, vf + 0.14, 0.0, t + 0.15, "Acier")
    b(a, d, d + 0.2, vf - 0.3, vf + 0.14, 0.0, t + 0.15, "Acier")
    b(a, g - 0.3, d + 0.3, vf - 0.2, vf + 0.34, t, t + 0.5, "Acier")
    z = bas
    while z < t - 0.02:
        b(a, g, d, vf - 0.16, vf - 0.06, z + 0.012, min(z + 0.22, t), "Bleu")
        z += 0.22
    b(a, g, d, vf - 0.18, vf - 0.02, bas, bas + 0.1, "Noir")


def lanterne(a, u, vf, z):
    b(a, u - 0.05, u + 0.05, vf, vf + 0.36, z + 0.26, z + 0.34, "Noir")
    b(a, u - 0.2, u + 0.2, vf + 0.16, vf + 0.56, z + 0.1, z + 0.24, "Acier")
    b(a, u - 0.12, u + 0.12, vf + 0.24, vf + 0.48, z - 0.1, z + 0.1, "Lampe")


def suspension(a, u, v, z, haut):
    b(a, u - 0.015, u + 0.015, v - 0.015, v + 0.015, z + 0.3, haut, "Noir")
    cylindre(a, u, v, z + 0.14, z + 0.32, 0.22, "Acier")
    cylindre(a, u, v, z, z + 0.14, 0.45, "Acier")
    cylindre(a, u, v, z - 0.06, z, 0.3, "Lampe")


def caisse(a, u, v, z, c, rng):
    """Caisse de bois à cadre saillant."""
    h = c / 2
    b(a, u - h + 0.03, u + h - 0.03, v - h + 0.03, v + h - 0.03, z + 0.03, z + c - 0.03, "Bois")
    for du in (-h, h - 0.11):
        for dv in (-h, h - 0.11):
            b(a, u + du, u + du + 0.11, v + dv, v + dv + 0.11, z, z + c, "BoisSombre")
    for z0 in (z, z + c - 0.11):
        b(a, u - h, u + h, v - h, v - h + 0.11, z0, z0 + 0.11, "BoisSombre")
        b(a, u - h, u + h, v + h - 0.11, v + h, z0, z0 + 0.11, "BoisSombre")
        b(a, u - h, u - h + 0.11, v - h, v + h, z0, z0 + 0.11, "BoisSombre")
        b(a, u + h - 0.11, u + h, v - h, v + h, z0, z0 + 0.11, "BoisSombre")


def palette(a, u, v, z, n=1):
    for k in range(n):
        base = z + k * 0.17
        for dv in (-0.5, -0.06, 0.38):
            b(a, u - 0.6, u + 0.6, v + dv, v + dv + 0.12, base, base + 0.09, "BoisSombre")
        for i in range(5):
            x = u - 0.6 + i * 0.27
            b(a, x, x + 0.13, v - 0.52, v + 0.52, base + 0.09, base + 0.14, "Bois")


def baril(a, u, v, z, mat):
    cylindre(a, u, v, z, z + 0.95, 0.31, mat)
    for h in (0.02, 0.3, 0.62, 0.9):
        cylindre(a, u, v, z + h, z + h + 0.05, 0.335, "Acier")


def chariot(a, u, v):
    """Chariot élévateur, fourches vers +v."""
    b(a, u - 0.65, u + 0.65, v - 1.1, v + 0.55, 0.28, 1.15, "Marquage")
    b(a, u - 0.6, u + 0.6, v - 1.18, v - 0.75, 0.55, 1.35, "Acier")
    for du in (-0.62, 0.52):
        for dv in (-0.55, 0.3):
            b(a, u + du, u + du + 0.1, v + dv, v + dv + 0.1, 1.15, 2.15, "Acier")
    b(a, u - 0.66, u + 0.66, v - 0.62, v + 0.46, 2.15, 2.24, "Acier")
    b(a, u - 0.25, u + 0.25, v - 0.5, v - 0.05, 1.15, 1.3, "Noir")
    b(a, u - 0.25, u + 0.25, v - 0.55, v - 0.42, 1.3, 1.75, "Noir")
    for du in (-0.5, 0.38):
        b(a, u + du, u + du + 0.12, v + 0.55, v + 0.7, 0.1, 2.5, "Noir")
        b(a, u + du * 0.8, u + du * 0.8 + 0.12, v + 0.7, v + 1.65, 0.06, 0.13, "Acier")
    b(a, u - 0.5, u + 0.5, v + 0.62, v + 0.7, 0.8, 0.95, "Acier")
    for du in (-0.78, 0.5):
        for dv, r in ((-0.72, 0.34), (0.25, 0.4)):
            a.extrude([(v + dv + r * math.cos(t * math.pi / 8), r + r * math.sin(t * math.pi / 8)) for t in range(16)],
                      u + du, u + du + 0.28, E + "Noir", axe="u")


def rayonnage(a, u, v0, v1, rng):
    """Étagères de 90 cm de fond, montants d'acier, trois plateaux chargés."""
    n = max(1, round((v1 - v0) / 2.0))
    for k in range(n + 1):
        v = v0 + (v1 - v0) * k / n
        for du in (-0.45, 0.37):
            b(a, u + du, u + du + 0.08, v - 0.04, v + 0.04, 0.0, 3.6, "Bleu")
    for z in (0.12, 1.3, 2.5):
        b(a, u - 0.45, u + 0.45, v0, v1, z, z + 0.08, "Acier")
        v = v0 + 0.12
        while v < v1 - 0.55:
            l, h = rng.uniform(0.45, 0.8), rng.uniform(0.35, 0.95)
            l = min(l, v1 - 0.1 - v)
            if rng.random() > 0.14:
                b(a, u - 0.4, u + 0.4, v, v + l, z + 0.08, z + 0.08 + h, rng.choice(["Bois", "Bois", "BoisSombre", "Toile"]))
            v += l + 0.08


def escalier(a, u_bas, u_haut, v0, v1):
    """Marches pleines de 22 cm (le personnage et la police les montent), main courante côté vide."""
    n = 15
    for i in range(n):
        x0 = u_bas + (u_haut - u_bas) * i / n
        x1 = u_bas + (u_haut - u_bas) * (i + 1) / n
        b(a, x0, x1, v0, v1, MEZ * i / n, MEZ * (i + 1) / n, "Acier")
        for v in (v0, v1 - 0.06):
            if i % 3 == 0:
                b(a, x0, x0 + 0.06, v, v + 0.06, MEZ * (i + 1) / n, MEZ * (i + 1) / n + 0.95, "Marquage")
    for v in (v0, v1 - 0.06):
        barre(a, (u_bas, MEZ / n + 0.95), (u_haut, MEZ + 0.95), 0.07, v, v + 0.06, "Marquage")


def mezzanine(a, rng):
    u0, u1 = -U + EP, -9.4
    b(a, u0, u1, AR + EP, AV - EP, MEZ - 0.16, MEZ, "BoisSombre")
    b(a, u1 - 0.14, u1, AR + EP, AV - EP, MEZ - 0.42, MEZ - 0.16, "Acier")
    for v in (AR + EP + 0.12, -1.6, 3.6, AV - EP - 0.12):
        b(a, u1 - 0.18, u1, v - 0.09, v + 0.09, 0.0, MEZ - 0.16, "Acier")
    passages = [(-5.6, -4.2), (5.4, 6.8)]                        # arrivées des deux escaliers
    v = AR + EP
    for g, d in passages + [(AV - EP, AV - EP)]:
        if g - v > 0.3:
            b(a, u1 - 0.09, u1 - 0.01, v, g, MEZ + 1.02, MEZ + 1.12, "Marquage")
            b(a, u1 - 0.08, u1 - 0.02, v, g, MEZ + 0.55, MEZ + 0.6, "Acier")
            k = v
            while k <= g + 0.01:
                b(a, u1 - 0.08, u1 - 0.02, k - 0.03, k + 0.03, MEZ, MEZ + 1.05, "Acier")
                k += max((g - v) / max(1, math.ceil((g - v) / 0.45)), 0.3)
        v = d
    for g, d in passages:
        escalier(a, u1 + 4.05, u1, g, d)
    for u, v in ((-13.4, -4.6), (-12.3, -4.9), (-13.6, 6.9), (-11.0, 1.0)):
        caisse(a, u, v, MEZ, 0.9, rng)
    caisse(a, -13.4, -4.6, MEZ + 0.9, 0.75, rng)
    palette(a, -11.4, 4.4, MEZ, 3)


def bureau(a):
    """Le bureau vitré du chef de quai, sous la mezzanine : porte, fenêtre à barreaux, table, armoire."""
    u0, u1, v0, v1, h = -U + EP, -10.9, -1.5, 3.2, 2.75
    b(a, u1 - 0.14, u1, v0, 0.0, 0.0, h, "Beton")
    b(a, u1 - 0.14, u1, 1.4, v1, 0.0, 1.05, "Beton")
    b(a, u1 - 0.14, u1, 1.4, v1, 2.15, h, "Beton")
    b(a, u1 - 0.14, u1, 0.0, 1.4, 2.35, h, "Beton")
    b(a, u1 - 0.14, u1, v1 - 0.12, v1, 1.05, 2.15, "Beton")
    for k in range(1, 4):
        b(a, u1 - 0.09, u1 - 0.05, 1.4 + 0.42 * k, 1.44 + 0.42 * k, 1.05, 2.15, "Acier")
    for v in (v0, v1 - 0.14):
        b(a, u0, u1, v, v + 0.14, 0.0, h, "Beton")
    b(a, u0, u1, v0, v1, h, h + 0.1, "BoisSombre")
    b(a, u0 + 0.5, u0 + 1.3, 0.2, 2.0, 0.72, 0.8, "Bois")
    for v in (0.25, 1.85):
        b(a, u0 + 0.55, u0 + 1.25, v, v + 0.1, 0.0, 0.72, "BoisSombre")
    b(a, u0 + 0.05, u0 + 0.5, -1.3, -0.4, 0.0, 1.9, "Bleu")
    b(a, u0 + 0.02, u0 + 0.08, 0.5, 1.7, 1.5, 2.3, "Lettres")
    suspension(a, u0 + 1.6, 1.0, 2.15, h)


def interieur(a, rng):
    # sol de béton et allées peintes
    for u in (2.9, 8.5):
        b(a, u, u + 0.12, AR + EP + 0.6, AV - EP - 0.6, 0.02, 0.03, "Marquage")
    b(a, -8.9, 2.9, 2.1, 2.22, 0.02, 0.03, "Marquage")
    # poteaux du milieu et poutre entre les deux voûtes
    for v in (-1.6, 3.6):
        b(a, -0.2, 0.2, v - 0.2, v + 0.2, 0.0, H, "Acier")
        b(a, -0.3, 0.3, v - 0.3, v + 0.3, 0.0, 0.5, "Socle")
        for u0, u1 in ((-U + EP, 0.0), (0.0, U - EP)):
            ferme(a, u0, u1, v)
    b(a, -0.16, 0.16, AR + EP, AV - EP, H - 0.35, H - 0.05, "Acier")
    mezzanine(a, rng)
    bureau(a)
    # rayonnages côté porte de côté : une allée le long du mur, un passage en face de la porte
    for u in (10.0, 12.6):
        rayonnage(a, u, -4.6, -0.2, rng)
        rayonnage(a, u, 2.2, 6.4, rng)
    # abris : hauteur d'homme (2,2 m) et demi-hauteur, près de chaque entrée
    for u, v, c in ((1.5, 4.6, 1.2), (2.72, 4.6, 1.2), (-1.8, 0.4, 1.1), (-3.0, 0.5, 1.1), (1.6, -3.6, 1.2), (-6.4, -2.4, 1.2),
                    (-5.15, -2.45, 1.2), (6.9, -0.6, 1.1), (-3.6, 5.6, 1.0)):
        caisse(a, u, v, 0.0, c, rng)
    for u, v, c in ((1.55, 4.6, 1.0), (-6.35, -2.4, 1.0), (1.6, -3.6, 0.9), (-1.85, 0.4, 0.8)):
        caisse(a, u, v, 1.2 if c >= 0.9 else 1.1, c, rng)
    for u, v, m in ((3.8, -0.4, "Baril"), (4.45, -0.7, "Rouille"), (3.95, -1.05, "Baril"), (-6.8, 4.0, "Rouille"),
                    (-7.45, 3.75, "Baril"), (13.7, -5.3, "Rouille"), (13.0, -5.45, "Baril")):
        baril(a, u, v, 0.0, m)
    chariot(a, 6.3, -3.6)
    palette(a, -3.6, -4.6, 0.0, 5)
    palette(a, 4.2, 1.9, 0.0, 3)
    palette(a, -7.6, 0.2, 0.0, 6)
    for u, v in ((-7.0, 1.2), (6.0, 1.2), (-7.0, -3.4), (6.0, -3.4), (2.0, 6.2)):
        suspension(a, u, v, 4.6, z_arc(0.0, U, abs(u)) - 0.1)


def quai(a, rng):
    """Le quai arrière, côté voie ferrée à venir : auvent, butoirs, palettes."""
    b(a, -U, U, -9.0, AR, -0.02, 0.05, "Beton")
    b(a, -8.0, 8.0, -9.0, -8.75, 0.05, 0.06, "Marquage")
    b(a, -8.0, 8.0, -8.85, AR, 3.95, 4.1, "Zinc")
    b(a, -8.1, 8.1, -8.95, -8.8, 3.85, 4.2, "Bleu")
    for u in (-7.9, -2.0, 2.0, 7.9):
        barre_v = [(AR, 5.2), (-8.6, 4.1), (-8.45, 4.1), (AR, 5.05)]
        a.extrude(barre_v, u - 0.05, u + 0.05, E + "Acier", axe="u")
    for u in (2.0, 6.0, -7.0, -3.0):
        b(a, u - 0.12, u + 0.12, AR - 0.22, AR, 0.3, 0.75, "Noir")
    caisse(a, -8.4, -7.6, 0.05, 1.1, rng)              # à côté de la porte arrière (u de -12 à -10,4), jamais devant
    caisse(a, -9.6, -7.7, 0.05, 1.1, rng)
    caisse(a, -9.0, -7.65, 1.15, 0.9, rng)
    palette(a, 9.6, -7.7, 0.05, 7)
    for u, m in ((11.6, "Baril"), (12.3, "Rouille")):
        baril(a, u, -7.6, 0.05, m)


def facade(a, extra, rng):
    portail = (7.35, 4.2, 0.0, 4.2)
    baies = [(-12.25, 3.1, 1.15, 3.9), (-7.35, 3.1, 1.15, 3.9), (-2.45, 1.6, 0.0, 2.7), (2.45, 3.1, 1.15, 3.9), portail,
             (12.25, 3.1, 1.15, 3.9)]
    mur(a, -U, U, AV, baies)
    for c, w, s, t in baies:
        if s > 0:
            grille(a, c - w / 2, c + w / 2, s, t, AV)
    porte_battante(a, -2.45, 1.6, 2.7, AV)
    # le grand portail : linteau d'acier, rail, un vantail coulissant à demi ouvert
    c, w, _, t = portail
    b(a, c - w / 2 - 0.2, c - w / 2, AV - EP - 0.02, AV + 0.14, 0.0, t, "Acier")
    b(a, c + w / 2, c + w / 2 + 0.2, AV - EP - 0.02, AV + 0.14, 0.0, t, "Acier")
    b(a, c - w / 2 - 0.2, c + w / 2 + 2.3, AV + 0.02, AV + 0.3, t + 0.12, t + 0.3, "Acier")
    g, d = c + 0.3, c + w / 2 + 1.9                               # le vantail, poussé vers l'extérieur de la façade
    b(a, g, d, AV + 0.2, AV + 0.28, 0.05, t + 0.1, "Bleu")
    for x in [g + (d - g) * k / 8 for k in range(9)]:
        b(a, x - 0.04, x + 0.04, AV + 0.28, AV + 0.33, 0.05, t + 0.1, "Bleu")
    for z in (0.15, t / 2, t - 0.1):
        b(a, g, d, AV + 0.28, AV + 0.36, z - 0.09, z + 0.09, "Acier")
    barre(a, (g, 0.2), (d, t / 2 - 0.1), 0.14, AV + 0.28, AV + 0.34, "Acier")
    barre(a, (g, t / 2 + 0.1), (d, t - 0.2), 0.14, AV + 0.28, AV + 0.34, "Acier")
    for u in (c - w / 2 - 0.45, d + 0.3):
        cylindre(a, u, AV + 0.45, 0.0, 0.85, 0.16, "Acier")
        cylindre(a, u, AV + 0.45, 0.62, 0.74, 0.17, "Marquage")
    for u in (-14.45, -9.8, -4.9, 0.0, 4.9, 9.8, 14.45):
        pilastre(a, u, AV, 0.9 if u == 0.0 else 0.62)
    bandeau(a, -U - 0.1, U + 0.1, AV)
    for u0, u1 in ((-U, 0.0), (0.0, U)):
        pignon(a, u0, u1, AV - EP, AV)
    # enseigne
    b(a, -8.0, 8.0, AV + 0.1, AV + 0.34, 4.75, 6.05, "Noir")
    for z in (4.68, 6.05):
        b(a, -8.1, 8.1, AV + 0.1, AV + 0.4, z, z + 0.1, "Pierre")
    extra.append((G.lettres("ENTREPÔT DU PORT", 1.12, 0.0, AV + 0.35, 5.4, E + "Lettres", 0.04), E + "Lettres"))
    for u in (-4.9, 0.0, 4.9, 9.8):
        lanterne(a, u, AV + 0.2, 3.4)
    for u in (-14.1, 14.1):                                       # descentes d'eau
        cylindre(a, u, AV + 0.22, 0.0, H, 0.09, "Acier")
    # palan de levage sous le fronton
    b(a, 7.25, 7.45, AV - 0.2, AV + 0.65, 9.05, 9.3, "Acier")
    b(a, 7.32, 7.38, AV + 0.52, AV + 0.58, 7.6, 9.05, "Noir")
    cylindre(a, 7.35, AV + 0.55, 7.35, 7.6, 0.16, "Rouille")


def cotes(a):
    # côté +u (à gauche vu de la rue) : la porte de côté et des fenêtres hautes
    part = G.Atelier()
    # bâti face à +v puis tourné de -90° : (u, v) -> (v, -u), la position finale en v est l'opposé de l'abscisse bâtie
    baies = [(-6.15, 2.6, 3.6, 5.3), (-1.0, 1.6, 0.0, 2.7), (3.6, 2.6, 3.6, 5.3)]
    mur(part, -AV + EP, -AR - EP, U, baies)
    for c, w, s, t in baies:
        if s > 0:
            grille(part, c - w / 2, c + w / 2, s, t, U)
    porte_battante(part, -1.0, 1.6, 2.7, U)
    for u in (-3.6, 1.5):
        pilastre(part, u, U)
    bandeau(part, -AV, -AR, U)
    lanterne(part, -2.3, U + 0.05, 2.6)
    tourne(a, part, -90)
    # côté -u (à droite vu de la rue) : grandes fenêtres basses (on voit dedans) et fenêtres au niveau de la mezzanine
    part = G.Atelier()
    # tourné de +90° : (u, v) -> (-v, u), la position finale en v est l'abscisse bâtie
    centres = (-4.0, 1.0, 6.0)
    G.mur_perce(part, AR + EP, AV - EP, 0.0, 2.95, U, EP, [(c, 2.8, 1.1, 2.6, False) for c in centres], E + "Brique")
    G.mur_perce(part, AR + EP, AV - EP, 2.95, H, U, EP, [(c, 2.8, 4.2, 5.6, False) for c in centres], E + "Brique")
    b(part, AR + EP, AV - EP, U - 0.05, U + 0.07, 0.0, 0.9, "BriqueSombre")
    for c in centres:
        grille(part, c - 1.4, c + 1.4, 1.1, 2.6, U)
        grille(part, c - 1.4, c + 1.4, 4.2, 5.6, U)
    for u in (-1.5, 3.5):
        pilastre(part, u, U)
    bandeau(part, AR, AV, U)
    tourne(a, part, 90)


def arriere(a):
    part = G.Atelier()
    vf = -AR                                                      # bâti face à +v puis retourné : u final = -u bâti
    baies = [(-4.4, 3.2, 0.0, 3.3), (4.4, 3.2, 0.0, 3.3), (11.2, 1.6, 0.0, 2.7)]
    mur(part, -U, U, vf, baies)
    rideau(part, -4.4, 3.2, 3.3, vf, 2.55)                        # ouvert (u final +4,4)
    rideau(part, 4.4, 3.2, 3.3, vf, 0.0)                          # fermé
    porte_battante(part, 11.2, 1.6, 2.7, vf)
    for u in (-14.45, -9.8, 0.0, 8.0, 14.45):
        pilastre(part, u, vf)
    bandeau(part, -U - 0.1, U + 0.1, vf)
    for u0, u1 in ((-U, 0.0), (0.0, U)):
        pignon(part, u0, u1, vf - EP, vf)
    for u in (-7.0, -1.8, 9.6):
        lanterne(part, u, vf + 0.05, 2.9)
    tourne(a, part, 180)


def construire():
    rng = random.Random(31122026)
    a, verres, extra = G.Atelier(), G.Atelier(), []
    b(a, -U, U, AR, AV, -1.0, 0.02, "Beton")                      # la dalle : sol du hangar
    b(a, -U, U, AV, 9.0, -1.0, -0.005, "Socle")
    b(a, -U, U, -9.0, AR, -1.0, -0.02, "Socle")
    facade(a, extra, rng)
    cotes(a)
    arriere(a)
    for u0, u1 in ((-U, 0.0), (0.0, U)):
        toit(a, verres, u0, u1, AR - 0.2, AV + 0.2)
    b(a, -0.35, 0.35, AR - 0.25, AV + 0.25, H - 0.05, H + 0.2, "Acier")          # le chéneau entre les voûtes
    for u in (-U, U):
        b(a, u - 0.22, u + 0.22, AR - 0.25, AV + 0.25, H + 0.02, H + 0.24, "Acier")
    interieur(a, rng)
    quai(a, rng)
    for mat, bm in verres.bm.items():
        temp = bpy.data.meshes.new("t")
        bm.to_mesh(temp)
        a._bm(mat).from_mesh(temp)
        bpy.data.meshes.remove(temp)
    return a, extra


def ligne():
    with open(Path(C.RACINE) / "Data/VilleNeuve/Batiments_VilleNeuve.csv", encoding="utf-8-sig", newline="") as f:
        for r in csv.DictReader(f):
            if r["lieu"] == "ENTREPOT_2":
                return r
    raise SystemExit("ENTREPOT_2 absent de Batiments_VilleNeuve.csv")


def assembler(a, extra, matrice):
    for me, mat in extra:
        a._bm(mat).from_mesh(me)
    pleines = [m for m in a.bm if m != E + "Verre"]
    plein = a.objets("VN_Entrepot", pleines, matrice)
    verre = a.objets("VN_Entrepot_Verre", [E + "Verre"], matrice, chanfrein=False)
    return plein, verre


def rendre(dossier):
    """Vues de travail avec un sol, une route et des silhouettes pour l'échelle (repère u, v)."""
    sc = bpy.context.scene

    def cube(x0, x1, y0, y1, z0, z1, couleur):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        bmesh.ops.scale(bm, verts=bm.verts, vec=(x1 - x0, y1 - y0, z1 - z0))
        bmesh.ops.translate(bm, verts=bm.verts, vec=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
        me = bpy.data.meshes.new("d")
        bm.to_mesh(me)
        bm.free()
        m = bpy.data.materials.new("d")
        m.use_nodes = True
        p = m.node_tree.nodes.get("Principled BSDF")
        p.inputs["Base Color"].default_value = (*C.lineaire(couleur), 1.0)
        p.inputs["Roughness"].default_value = 0.85
        me.materials.append(m)
        sc.collection.objects.link(bpy.data.objects.new("d", me))

    cube(-60, 60, -45, 45, -1.3, -1.02, "#7F9168")
    cube(-60, 60, -20, 13.0, -1.02, -0.01, "#B9B7B1")
    cube(-60, 60, 13.0, 22.0, -1.0, -0.1, "#46484C")
    for x, v, couleur in ((0.5, 10.5, "#2456C4"), (8.5, 9.8, "#F26A1B"), (-2.4, 7.6, "#55595E"), (3.0, -8.0, "#F26A1B")):
        cube(x, x + 0.55, v, v + 0.35, 0.0, 1.45, couleur)
        cube(x + 0.08, x + 0.48, v, v + 0.36, 1.45, 1.82, "#D9A67E")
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
    for u, v in ((-7.0, 1.0), (7.0, 1.0)):
        l = bpy.data.lights.new("int", "POINT")
        l.energy, l.color, l.shadow_soft_size = 500.0, (1.0, 0.86, 0.66), 0.5
        o = bpy.data.objects.new("int", l)
        o.location = (u, v, 4.4)
        sc.collection.objects.link(o)
    cam = bpy.data.cameras.new("cam")
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    moteurs = [i.identifier for i in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items]
    sc.render.engine = "BLENDER_EEVEE" if "BLENDER_EEVEE" in moteurs else "BLENDER_EEVEE_NEXT"
    try:
        sc.eevee.taa_render_samples = 32
        sc.eevee.use_raytracing = True
    except AttributeError:
        pass
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x, sc.render.resolution_y = 1600, 900
    for vue, pos, vise, focale in (("rue", (14, 38, 7.5), (-0.5, 4, 3.8), 34), ("arriere", (-22, -28, 8.0), (-1, -4, 3.2), 32),
                                   ("dedans", (12.0, 7.6, 3.4), (-5.0, -2.5, 2.0), 17),
                                   ("mezzanine", (-12.6, 7.4, 4.95), (5.0, -3.0, 1.8), 18),
                                   ("portail", (8.6, 15.0, 1.7), (3.5, 0.0, 2.2), 24)):
        co.location = pos
        co.rotation_euler = (Vector(vise) - Vector(pos)).to_track_quat("-Z", "Y").to_euler()
        cam.lens = focale
        sc.render.filepath = str(Path(dossier) / f"entrepot_{vue}.png")
        bpy.ops.render.render(write_still=True)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    opt = dict(zip(args[::2], args[1::2]))
    C.scene_vide()
    a, extra = construire()
    monde = "--rendu" not in opt
    matrice = G.matrice_monde(ligne()) if monde else Matrix.Identity(4)
    plein, verre = assembler(a, extra, matrice)
    if not monde:
        Path(opt["--rendu"]).mkdir(parents=True, exist_ok=True)
        rendre(opt["--rendu"])
    for ob in (plein, verre):
        ob.data.calc_loop_triangles()
        C.note(f"{ob.name} : {len(ob.data.loop_triangles)} triangles, {len(ob.data.materials)} matières")
    if "--fbx" in opt:
        # coque de collision : sans chanfreins ni lettres ; verrières comprises
        coque = a.objets("VN_Entrepot_Collision", [m for m in a.bm if m != E + "Lettres"], matrice, chanfrein=False)
        coque.data.calc_loop_triangles()
        C.note(f"{coque.name} : {len(coque.data.loop_triangles)} triangles")
        for ob in (plein, verre, coque):
            C.exporter_fbx([ob], str(Path(opt["--fbx"]) / f"{ob.name}.fbx"))
        C.note("fbx écrits")


main()
