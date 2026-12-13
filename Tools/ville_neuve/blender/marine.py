"""La mer habitée (fiche TASKS/TM3-ville-neuve.md, TM3g ; image d'ambiance 1) : une jetée de rochers à l'embouchure du fleuve avec
son phare blanc et rouge, un porte-conteneurs à quai au port, des voiliers au large de la plage. Hors de la zone où l'on roule :
sans collision dans Unreal (VN_Decor_*). Les voiliers sont des instances (marine.csv, préfixe VN_Bateau_).
Repère du plan : x nord, y est (m).
"""
import csv
import math
import os
import random

import bmesh
import bpy
import numpy as np

import commun as C
import plan as P

C.MATIERES.update({
    "VN_Phare_Blanc": ("#F2F0EA", 0.6, 0.0), "VN_Phare_Rouge": ("#B3302A", 0.6, 0.0),
    "VN_Coque_Blanche": ("#EDEDE8", 0.35, 0.0), "VN_Voile": ("#F7F5EE", 0.8, 0.0), "VN_Bois_Pont": ("#9C7A55", 0.8, 0.0),
    "VN_Coque_Cargo": ("#24395A", 0.5, 0.2), "VN_Cargo_Rouge": ("#7E2A22", 0.6, 0.1), "VN_Cargo_Blanc": ("#E6E6E2", 0.6, 0.0),
})
CONTENEURS = ["#B23A2E", "#2E5E9E", "#3F7F4A", "#D9822B", "#8A8F95", "#E3C14A", "#6B4A8E"]
for _k, _h in enumerate(CONTENEURS):
    C.MATIERES.setdefault(f"VN_Conteneur_Mer_{_k + 1}", (_h, 0.7, 0.2))
JETEE = ((-728.0, -42.0), (-885.0, -62.0))     # de la rive ouest de l'embouchure vers le large
CARGO = ((-846.0, 812.0), 96.5)                # centre, cap (degrés : 0 = nord, 90 = est), le long du quai du port
VOILIERS = 16
VEDETTES = 5
YACHTS = 6                     # yachts BlendSwap au mouillage (06/11)
FLOTTAISON_YACHT_M = 1.395     # Data/VilleNeuve/Objets3D/bs_yacht/objet.json, « flottaison_m »
C.MATIERES.setdefault("VN_Ecume", ("#C9D6D6", 0.55, 0.0))
# 06/11, carte vivante (TASKS/TM3-fonctions-elements.md, section 3, validée par le créateur) : le yacht du milliardaire vient
# s'amarrer au ponton de la jetée du phare ; on y va à pied par le quai posé sur la jetée
C.MATIERES.update({"VN_Fonte": ("#2A2C2E", 0.5, 0.6), "VN_Bois_Pile": ("#5B4532", 0.85, 0.0),
                   "VN_Guerite": ("#ECE8DE", 0.7, 0.0), "VN_Bleu_Police": ("#1F3A8A", 0.5, 0.0),
                   "VN_Camera": ("#E8E8E4", 0.4, 0.1), "VN_Coffret": ("#7A8A78", 0.6, 0.3)})
Z_QUAI_JETEE = 3.0             # dessus du quai de la jetée, au-dessus de l'eau (m) ; la racine est à 0 m (herbe du bord)
RAMPE_JETEE_M = 26.0           # longueur de la rampe de la racine au quai (11,5 %)
LARGEUR_QUAI_JETEE = 6.0
PONTON = (50.0, 110.0, 8.5, 16.0)      # le long de la jetée (d0, d1 depuis la racine) et sur son flanc ouest (c0, c1)
Z_PONTON = 1.5                 # dessus du ponton au-dessus de l'eau (m)
YACHT_QUAI = (80.0, 19.9)      # centre du yacht à quai (d, c) ; proue vers le large ; pont latéral à ~2,25 m (sondé dans le modèle)
PASSERELLE_D = 76.0            # passerelle vers le pont latéral, un peu en arrière du milieu du yacht
C.MATIERES.setdefault("VN_Vitre_Bateau", ("#1E2A33", 0.1, 0.3))


class Maille:
    """Sommets et faces dans le repère du plan, avec une matière par face (pour commun.maillage)."""

    def __init__(self):
        self.s, self.f, self.m, self.noms = [], [], [], []

    def mat(self, nom):
        if nom not in self.noms:
            self.noms.append(nom)
        return self.noms.index(nom)

    def face(self, pts, nom):
        i = len(self.s)
        self.s += [tuple(p) for p in pts]
        self.f.append(tuple(range(i, i + len(pts))))
        self.m.append(self.mat(nom))

    def boite(self, centre, demi, cap_deg, nom, z0, z1):
        """Boîte tournée de cap_deg autour de la verticale ; demi = (demi-longueur, demi-largeur)."""
        c, s_ = math.cos(math.radians(cap_deg)), math.sin(math.radians(cap_deg))
        coins = [(centre[0] + c * dx - s_ * dy, centre[1] + s_ * dx + c * dy)
                 for dx, dy in ((-demi[0], -demi[1]), (demi[0], -demi[1]), (demi[0], demi[1]), (-demi[0], demi[1]))]
        bas = [(x, y, z0) for x, y in coins]
        haut = [(x, y, z1) for x, y in coins]
        self.face(haut, nom)
        self.face(list(reversed(bas)), nom)
        for k in range(4):
            a, b = k, (k + 1) % 4
            self.face([bas[a], bas[b], haut[b], haut[a]], nom)

    def boite_xy(self, x, y, s, z0, z1, nom):
        """Petite boîte carrée de côté 2 s, axée."""
        self.boite((x, y), (s, s), 0.0, nom, z0, z1)

    def cylindre(self, centre, z0, z1, r0, r1, nom, cotes=16, fermer=True):
        b = [(centre[0] + r0 * math.cos(2 * math.pi * k / cotes), centre[1] + r0 * math.sin(2 * math.pi * k / cotes), z0)
             for k in range(cotes)]
        h = [(centre[0] + r1 * math.cos(2 * math.pi * k / cotes), centre[1] + r1 * math.sin(2 * math.pi * k / cotes), z1)
             for k in range(cotes)]
        for k in range(cotes):
            self.face([b[k], b[(k + 1) % cotes], h[(k + 1) % cotes], h[k]], nom)
        if fermer and r1 > 0.01:
            self.face(h, nom)

    def rocher(self, centre, rayon, z, nom, rng):
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=1, radius=1.0)
        sx, sy, sz = rng.uniform(0.8, 1.3), rng.uniform(0.8, 1.3), rng.uniform(0.55, 0.85)
        for f in bm.faces:
            pts = []
            for v in f.verts:
                k = 1 + 0.18 * math.sin(v.co.x * 5.1 + rng.random()) * math.cos(v.co.y * 4.3)
                pts.append((centre[0] + v.co.x * rayon * sx * k, centre[1] + v.co.y * rayon * sy * k, z + v.co.z * rayon * sz * k))
            self.face(pts, nom)
        bm.free()

    def objet(self, nom, coll):
        ob = C.maillage(nom, self.s, self.f, self.m, self.noms, coll, lisse=False)
        orienter(ob)
        return ob


def orienter(ob, deux_faces=("VN_Voile",)):
    """Faces tournées vers l'extérieur : les sommets confondus sont soudés et les faces réorientées par morceau fermé (rochers,
    boîtes, cylindres) ; les matières de deux_faces (voiles : une face de chaque côté) ne sont pas touchées."""
    me = ob.data
    garder = {i for i, m in enumerate(me.materials) if m and m.name.split(".")[0] in deux_faces}
    bm = bmesh.new()
    bm.from_mesh(me)
    faces = [f for f in bm.faces if f.material_index not in garder]
    verts = list({v for f in faces for v in f.verts})
    bmesh.ops.remove_doubles(bm, verts=verts, dist=1e-4)
    faces = [f for f in bm.faces if f.material_index not in garder]
    bmesh.ops.recalc_face_normals(bm, faces=faces)
    bm.to_mesh(me)
    bm.free()


def jetee_et_phare(z_eau, rng):
    m = Maille()
    (ax, ay), (bx, by) = JETEE
    L = math.hypot(bx - ax, by - ay)
    u = ((bx - ax) / L, (by - ay) / L)
    n = (-u[1], u[0])
    d = 0.0
    while d < L:
        for cote in (-1, 1):                                 # la rangée du milieu est sous le quai (06/11)
            r = rng.uniform(2.0, 3.6)
            p = (ax + u[0] * d + n[0] * cote * 4.2 + rng.uniform(-0.8, 0.8), ay + u[1] * d + n[1] * cote * 4.2 + rng.uniform(-0.8, 0.8))
            m.rocher(p, r, z_eau + (0.6 if cote == 0 else -0.2), "VN_Roche", rng)
        d += rng.uniform(3.0, 4.2)
    # le phare au bout : socle, tour blanche, bande rouge, galerie, lanterne allumée, coupole rouge
    tip = (bx + u[0] * 4.0, by + u[1] * 4.0)
    z0 = z_eau + Z_QUAI_JETEE                               # socle au niveau du quai de la jetée (06/11)
    m.cylindre(tip, z_eau - 1.0, z0, 6.5, 6.0, "VN_Beton", cotes=20)
    m.cylindre(tip, z0, z0 + 17.0, 3.1, 2.3, "VN_Phare_Blanc", cotes=20, fermer=False)
    m.cylindre(tip, z0 + 17.0, z0 + 21.0, 2.3, 2.15, "VN_Phare_Rouge", cotes=20, fermer=False)
    m.cylindre(tip, z0 + 21.0, z0 + 21.4, 3.2, 3.2, "VN_Garde_Corps", cotes=20)
    m.cylindre(tip, z0 + 21.4, z0 + 23.6, 1.6, 1.6, "VN_Lumiere", cotes=16, fermer=False)
    m.cylindre(tip, z0 + 23.6, z0 + 25.2, 1.9, 0.2, "VN_Phare_Rouge", cotes=16)
    return m


def repere_jetee():
    """(L, u, n, point(d, c)) : d le long de la jetée depuis sa racine (vers le large), c vers l'ouest (flanc du ponton)."""
    (ax, ay), (bx, by) = JETEE
    L = math.hypot(bx - ax, by - ay)
    u = ((bx - ax) / L, (by - ay) / L)
    n = (-u[1], u[0])

    def point(d, c):
        return (ax + u[0] * d + n[0] * c, ay + u[1] * d + n[1] * c)
    return L, u, n, point


def _bloc(m, pt, d0, d1, c0, c1, z_bas, z_haut0, z_haut1, dessus, cotes):
    """Bloc en (d, c) dont le dessus monte ou descend de z_haut0 (en d0) à z_haut1 (en d1)."""
    b = [(*pt(d0, c0), z_bas), (*pt(d1, c0), z_bas), (*pt(d1, c1), z_bas), (*pt(d0, c1), z_bas)]
    h = [(*pt(d0, c0), z_haut0), (*pt(d1, c0), z_haut1), (*pt(d1, c1), z_haut1), (*pt(d0, c1), z_haut0)]
    m.face(h, dessus)
    m.face(list(reversed(b)), cotes)
    for k in range(4):
        a, c = k, (k + 1) % 4
        m.face([b[a], b[c], h[c], h[a]], cotes)


def yacht_a_quai(z_eau, rng):
    """Le quai de la jetée, l'escalier, le ponton, la passerelle, la guérite, les caméras, le coffret et l'échelle du phare
    (fiche TASKS/TM3-fonctions-elements.md, section 3). Solide dans Unreal (VN_Ponton_Yacht) : on y marche.
    Rend (maille, repères [(Name, type, x, y, z, lacet, notes)], barrières Vauban [(x, y, z, lacet)])."""
    m = Maille()
    L, u, n, pt = repere_jetee()
    cap = math.degrees(math.atan2(u[1], u[0]))
    zq, zp = z_eau + Z_QUAI_JETEE, z_eau + Z_PONTON
    zb = z_eau - 1.5
    w = LARGEUR_QUAI_JETEE / 2
    fin = L - 4.0                                           # le socle du phare (rayon 6,5 m) commence vers L - 2,5
    # quai : racine sur l'herbe (0 m), rampe, puis à plat jusqu'au phare ; parapet côté embouchure (est)
    _bloc(m, pt, -8.0, 0.0, -w, w, zb, 0.04, 0.04, "VN_Dalle_Grise", "VN_Pierre_Quai")
    _bloc(m, pt, 0.0, RAMPE_JETEE_M, -w, w, zb, 0.04, zq, "VN_Dalle_Grise", "VN_Pierre_Quai")
    _bloc(m, pt, RAMPE_JETEE_M, fin, -w, w, zb, zq, zq, "VN_Dalle_Grise", "VN_Pierre_Quai")
    _bloc(m, pt, -8.0, 0.0, -w, -w + 0.45, 0.04, 0.79, 0.79, "VN_Pierre_Quai", "VN_Pierre_Quai")
    _bloc(m, pt, 0.0, RAMPE_JETEE_M, -w, -w + 0.45, 0.04, 0.79, zq + 0.75, "VN_Pierre_Quai", "VN_Pierre_Quai")
    _bloc(m, pt, RAMPE_JETEE_M, fin, -w, -w + 0.45, zq, zq + 0.75, zq + 0.75, "VN_Pierre_Quai", "VN_Pierre_Quai")
    # escalier du quai au ponton (marches de 25 cm), côté ouest, au milieu du ponton
    d0, d1, c0, c1 = PONTON
    dm = (d0 + d1) / 2
    marches = max(1, round((zq - zp) / 0.25))
    pas = (c0 - w) / marches
    for k in range(marches):
        haut = zq - (k + 1) * (zq - zp) / marches
        _bloc(m, pt, dm - 1.6, dm + 1.6, w + k * pas, w + (k + 1) * pas, zb, haut, haut, "VN_Beton", "VN_Beton")
    # ponton en bois sur flotteurs, pieux d'amarrage, bittes
    _bloc(m, pt, d0, d1, c0, c1, zp - 0.4, zp, zp, "VN_Bois_Pont", "VN_Bois_Pont")
    _bloc(m, pt, d0 + 0.5, d1 - 0.5, c0 + 0.4, c1 - 0.4, z_eau - 0.4, zp - 0.4, zp - 0.4, "VN_Beton", "VN_Beton")
    d = d0
    while d <= d1 + 0.01:
        for c in (c0 - 0.3, c1 + 0.3):
            if c < c0 and abs(d - dm) < 2.6:                # (relevé du yacht, 06/11) pas de pieu au pied de l'escalier
                continue
            m.cylindre(pt(d, c), z_eau - 2.0, zp + 1.0, 0.24, 0.22, "VN_Bois_Pile", cotes=8)
        d += 10.0
    d = d0 + 6.0
    while d < d1:
        m.cylindre(pt(d, c1 - 0.5), zp, zp + 0.42, 0.17, 0.17, "VN_Fonte", cotes=8)
        m.cylindre(pt(d, c1 - 0.5), zp + 0.42, zp + 0.5, 0.26, 0.26, "VN_Fonte", cotes=8)
        d += 12.0
    # passerelle du ponton au pont latéral du yacht (1,2 m de large, garde-corps)
    cy = YACHT_QUAI[1]
    p0c, p1c = c1 - 2.0, cy - 2.9
    zf = z_eau + 2.25
    haut = [(*pt(PASSERELLE_D - 0.6, p0c), zp + 0.02), (*pt(PASSERELLE_D + 0.6, p0c), zp + 0.02),
            (*pt(PASSERELLE_D + 0.6, p1c), zf), (*pt(PASSERELLE_D - 0.6, p1c), zf)]
    bas = [(x, y, z - 0.12) for x, y, z in haut]
    m.face(haut, "VN_Bois_Pont")
    m.face(list(reversed(bas)), "VN_Bois_Pont")
    for k in range(4):
        a_, b_ = k, (k + 1) % 4
        m.face([bas[a_], bas[b_], haut[b_], haut[a_]], "VN_Bois_Pont")
    for dd in (PASSERELLE_D - 0.6, PASSERELLE_D + 0.6):
        for t in (0.0, 0.5, 1.0):
            c = p0c + (p1c - p0c) * t
            z = zp + (zf - zp) * t
            m.cylindre(pt(dd, c), z, z + 1.0, 0.03, 0.03, "VN_Garde_Corps", cotes=6)
        m.face([(*pt(dd, p0c), zp + 0.95), (*pt(dd, p1c), zf + 0.95), (*pt(dd, p1c), zf + 1.0), (*pt(dd, p0c), zp + 1.0)],
               "VN_Garde_Corps")
    # guérite à la racine de la jetée (sur l'herbe), bandeau bleu
    g = pt(-9.0, w + 3.5)
    m.boite(g, (1.2, 1.2), cap, "VN_Guerite", 0.0, 1.05)
    m.boite(g, (1.21, 1.21), cap, "VN_Vitre_Bateau", 1.05, 2.0)
    m.boite(g, (1.2, 1.2), cap, "VN_Guerite", 2.0, 2.45)
    m.boite(g, (1.22, 1.22), cap, "VN_Bleu_Police", 2.45, 2.62)
    m.boite(g, (1.45, 1.45), cap, "VN_Fonte", 2.62, 2.78)
    # aire de chargement de 4 places au bout de la corniche (fiche des fonctions §3, point 4 : charger les caisses de lingots) :
    # dalle d'enrobé sur l'herbe libre à côté de la guérite (sondée sans arbre : d de -21 à -11 m, c de 10 à 24 m), 4 places de
    # 3 m tracées en blanc, nez vers la jetée
    _bloc(m, pt, -21.0, -11.0, 10.0, 24.0, -0.4, 0.04, 0.04, "VN_Parking", "VN_Bordure")
    for k in range(5):
        c = 10.5 + 3.0 * k
        _bloc(m, pt, -16.0, -11.3, c - 0.06, c + 0.06, 0.04, 0.05, 0.05, "VN_Peinture", "VN_Peinture")
    _bloc(m, pt, -16.06, -15.94, 10.5, 22.5, 0.04, 0.05, 0.05, "VN_Peinture", "VN_Peinture")
    # caméras sur mât : racine, ponton, bout de la jetée
    cams = [("CAMERA_JETEE_RACINE", pt(-4.0, -w - 0.6), u), ("CAMERA_PONTON", pt(d0 - 1.5, c0 + 0.8), u),
            ("CAMERA_PHARE", pt(fin - 2.0, -w + 1.0), (-u[0], -u[1]))]
    reperes = []
    for nom, (x, y), (vx, vy) in cams:
        z0 = 0.04 if nom == "CAMERA_JETEE_RACINE" else (zp if nom == "CAMERA_PONTON" else zq)
        m.cylindre((x, y), z0, z0 + 5.0, 0.09, 0.07, "VN_Fonte", cotes=8)
        c_ = (x + vx * 0.35, y + vy * 0.35)
        m.boite(c_, (0.32, 0.12), math.degrees(math.atan2(vy, vx)), "VN_Camera", z0 + 4.7, z0 + 4.95)
        reperes.append((nom, "CAMERA", x, y, z0 + 4.8, math.degrees(math.atan2(vy, vx)), "caméra sur mât (CAMERA_LIEU)"))
    # coffret électrique au pied du phare (couper les caméras : SABOTAGE)
    cf = pt(fin - 4.0, w - 0.6)
    m.boite(cf, (0.45, 0.25), cap, "VN_Coffret", zq, zq + 1.45)
    reperes.append(("COFFRET_PHARE", "COFFRET", cf[0], cf[1], zq, cap, "coupe les caméras de la jetée 120 s (E 6 s)"))
    # échelle du phare (côté terre) jusqu'à la galerie : le poste du guetteur
    tip = pt(L + 4.0, 0.0)
    z_g = zq + 21.0
    for cote in (-0.25, 0.25):
        bas = (tip[0] - u[0] * 3.35 + n[0] * cote, tip[1] - u[1] * 3.35 + n[1] * cote)
        haut = (tip[0] - u[0] * 2.55 + n[0] * cote, tip[1] - u[1] * 2.55 + n[1] * cote)
        m.face([(*bas, zq), (*haut, z_g), (haut[0] - u[0] * 0.06, haut[1] - u[1] * 0.06, z_g),
                (bas[0] - u[0] * 0.06, bas[1] - u[1] * 0.06, zq)], "VN_Fonte")
    z = zq + 0.3
    while z < z_g:
        t = (z - zq) / (z_g - zq)
        r = 3.35 - 0.8 * t
        a = (tip[0] - u[0] * r + n[0] * -0.25, tip[1] - u[1] * r + n[1] * -0.25)
        b_ = (tip[0] - u[0] * r + n[0] * 0.25, tip[1] - u[1] * r + n[1] * 0.25)
        m.face([(*a, z), (*b_, z), (*b_, z + 0.04), (*a, z + 0.04)], "VN_Fonte")
        z += 0.3
    reperes.append(("GUETTEUR_PHARE", "POSTE_DE_GUET", tip[0], tip[1], z_g + 0.4, cap, "galerie du phare : vue à 80 m"))
    reperes.append(("GUERITE_JETEE", "GUERITE", g[0], g[1], 0.0, cap, "policier IA posté quand le yacht est à quai"))
    yq = pt(*YACHT_QUAI)
    reperes.append(("YACHT_QUAI", "YACHT", yq[0], yq[1], z_eau - FLOTTAISON_YACHT_M, cap,
                    "le yacht du milliardaire à quai 12 min toutes les 40 min ; coffre du salon : 3 caisses de lingots"))
    ym = pt(L * 0.5, 260.0)
    reperes.append(("YACHT_MOUILLAGE", "YACHT", ym[0], ym[1], z_eau - FLOTTAISON_YACHT_M, cap,
                    "le yacht du milliardaire entre deux passages à quai (gardes à bord, hors d'atteinte)"))
    ac = pt(-14.0, 16.5)
    reperes.append(("AIRE_CHARGEMENT_YACHT", "AIRE_CHARGEMENT", ac[0], ac[1], 0.04, cap,
                    "4 places pour charger les caisses de lingots (2 par coffre)"))
    pc = pt(PASSERELLE_D, (p0c + p1c) / 2)
    reperes.append(("PASSERELLE_YACHT", "ACCES", pc[0], pc[1], zp, cap, "la seule entrée du yacht"))
    pm = pt(dm, (c0 + c1) / 2)
    reperes.append(("PONTON_YACHT", "PONTON", pm[0], pm[1], zp, cap, "ponton de 60 x 7,5 m ; zone privée"))
    # barrières Vauban (solides) en travers de la racine : un passage de 2 m au milieu
    vauban = []
    for c in (-w + 1.0, w - 1.0):
        x, y = pt(-3.0, c)
        vauban.append((x, y, 0.04, cap))        # le modèle s'étend le long de son Y : en travers de la jetée
    return m, reperes, vauban


def pres_du_quai_du_yacht(p, marge):
    """Vrai si p est à moins de marge (m) de la jetée, du ponton ou du yacht à quai."""
    L, u, n, pt = repere_jetee()
    (ax, ay), _ = JETEE
    d = (p[0] - ax) * u[0] + (p[1] - ay) * u[1]
    c = (p[0] - ax) * n[0] + (p[1] - ay) * n[1]
    return -10 - marge < d < L + 12 + marge and -10 - marge < c < YACHT_QUAI[1] + 4 + marge


def cargo(z_eau, rng):
    m = Maille()
    (cx, cy), cap = CARGO
    c, s_ = math.cos(math.radians(cap)), math.sin(math.radians(cap))

    def mp(dx, dy):
        return (cx + c * dx - s_ * dy, cy + s_ * dx + c * dy)

    L, B = 130.0, 21.0
    zb, zp = z_eau - 4.0, z_eau + 7.0
    # coque : avant en pointe
    plan_coque = [(-L / 2, -B / 2), (L / 2 - 16, -B / 2), (L / 2, 0.0), (L / 2 - 16, B / 2), (-L / 2, B / 2)]
    bas = [(*mp(*q), zb) for q in plan_coque]
    haut = [(*mp(*q), zp) for q in plan_coque]
    m.face(haut, "VN_Cargo_Rouge")
    for k in range(len(plan_coque)):
        a, b = k, (k + 1) % len(plan_coque)
        m.face([bas[a], bas[b], haut[b], haut[a]], "VN_Coque_Cargo")
    # château à l'arrière, conteneurs empilés devant
    m.boite(mp(-L / 2 + 9, 0), (7.0, B / 2 - 1.5), cap, "VN_Cargo_Blanc", zp, zp + 16.0)
    m.boite(mp(-L / 2 + 9, 0), (4.0, B / 2 - 0.5), cap, "VN_Cargo_Blanc", zp + 16.0, zp + 19.0)
    x = -L / 2 + 22
    while x < L / 2 - 20:
        for j in range(-3, 4):
            h = rng.randint(1, 4)
            for k in range(h):
                nom = f"VN_Conteneur_Mer_{rng.randrange(len(CONTENEURS)) + 1}"
                m.boite(mp(x, j * 2.6), (6.0, 1.22), cap, nom, zp + k * 2.6, zp + (k + 1) * 2.6 - 0.05)
        x += 12.6
    return m


def voilier(coll):
    """Le modèle du voilier (à l'origine, caché sous la carte), 9 m : coque, pont, mât, grand-voile et foc (deux faces)."""
    m = Maille()
    plan_coque = [(-4.2, -1.3), (2.8, -1.4), (4.6, 0.0), (2.8, 1.4), (-4.2, 1.3)]
    bas = [(x * 0.8, y * 0.5, -0.6) for x, y in plan_coque]
    haut = [(x, y, 0.9) for x, y in plan_coque]
    m.face(haut, "VN_Bois_Pont")
    for k in range(len(plan_coque)):
        a, b = k, (k + 1) % len(plan_coque)
        m.face([bas[a], bas[b], haut[b], haut[a]], "VN_Coque_Blanche")
    m.cylindre((0.6, 0.0), 0.9, 12.5, 0.09, 0.06, "VN_Garde_Corps", cotes=6)
    for pts in ([(0.6, 0.02, 1.6), (0.6, 0.02, 12.2), (-3.6, 0.02, 1.7)], [(0.8, 0.02, 11.8), (4.4, 0.02, 1.1), (0.8, 0.02, 1.4)]):
        m.face(pts, "VN_Voile")
        m.face(list(reversed(pts)), "VN_Voile")
    ob = C.maillage("VN_Bateau_Voilier", m.s, m.f, m.m, m.noms, coll, lisse=False)
    orienter(ob)
    ob.location = (0, 0, -540)
    return ob


def vedette(coll):
    """Vedette de 7 m (proue vers +x) : coque blanche, pont, pare-brise sombre, banquette."""
    m = Maille()
    plan_coque = [(-3.4, -1.15), (1.6, -1.25), (3.6, 0.0), (1.6, 1.25), (-3.4, 1.15)]
    bas = [(x * 0.85, y * 0.6, -0.4) for x, y in plan_coque]
    haut = [(x, y, 0.7) for x, y in plan_coque]
    m.face(haut, "VN_Coque_Blanche")
    for k in range(len(plan_coque)):
        a, b = k, (k + 1) % len(plan_coque)
        m.face([bas[a], bas[b], haut[b], haut[a]], "VN_Coque_Blanche")
    m.boite((0.4, 0.0), (0.7, 0.95), 0.0, "VN_Vitre_Bateau", 0.7, 1.45)
    m.boite((-1.8, 0.0), (0.9, 0.95), 0.0, "VN_Bois_Pont", 0.7, 1.0)
    ob = C.maillage("VN_Bateau_Vedette", m.s, m.f, m.m, m.noms, coll, lisse=False)
    orienter(ob)
    ob.location = (0, 0, -545)
    return ob


def sillage(coll, nom, longueur, ouverture, graine):
    """Sillage d'écume derrière un bateau (poupe en x = -3,5) : deux bras en V qui s'ouvrent et se défont par morceaux, et le
    remous au milieu ; faces des deux côtés (comme les voiles), à 3 cm au-dessus de l'eau."""
    rng = random.Random(graine)
    m = Maille()
    n = 28
    # tour 17 (vue 07 du tour 16) : des bras fins de 70 m, nets jusqu'au bout, se lisaient comme des traits de fil de fer et
    # se croisaient d'une vedette à l'autre. Maintenant : bras courts (45 % de la longueur) qui s'épaississent puis s'effacent
    # en pointe, et une traînée d'écume large au milieu, sur toute la longueur, aux bords irréguliers (forme « comète »).
    lb = longueur * 0.45
    for cote in (-1, 1):
        bords = [rng.uniform(0.75, 1.2) for _ in range(n + 1)]
        for k in range(n):
            t0, t1 = k / n, (k + 1) / n
            x0, x1 = -3.0 - lb * t0, -3.0 - lb * t1
            w0, w1 = 0.9 + ouverture * 0.6 * t0, 0.9 + ouverture * 0.6 * t1
            e0 = (0.9 * math.sin(math.pi * min(1.0, t0 * 1.6 + 0.12)) ** 0.8 * (1 - t0)) * bords[k] + 0.02
            e1 = (0.9 * math.sin(math.pi * min(1.0, t1 * 1.6 + 0.12)) ** 0.8 * (1 - t1)) * bords[k + 1] + 0.02
            pts = [(x0, cote * w0, 0.03), (x1, cote * w1, 0.03), (x1, cote * (w1 + e1), 0.03), (x0, cote * (w0 + e0), 0.03)]
            m.face(pts, "VN_Ecume")
            m.face(list(reversed(pts)), "VN_Ecume")
    bords = [rng.uniform(0.8, 1.15) for _ in range(n + 1)]   # traînée du milieu : s'élargit puis s'effile
    for k in range(n):
        t0, t1 = k / n, (k + 1) / n
        x0, x1 = -3.0 - longueur * t0, -3.0 - longueur * t1
        w0 = (1.1 + ouverture * 0.22 * t0) * (1 - t0) ** 0.55 * bords[k] + 0.03
        w1 = (1.1 + ouverture * 0.22 * t1) * (1 - t1) ** 0.55 * bords[k + 1] + 0.03
        pts = [(x0, -w0, 0.02), (x1, -w1, 0.02), (x1, w1, 0.02), (x0, w0, 0.02)]
        m.face(pts, "VN_Ecume")
        m.face(list(reversed(pts)), "VN_Ecume")
    ob = C.maillage(nom, m.s, m.f, m.m, m.noms, coll, lisse=False)
    orienter(ob, deux_faces=("VN_Ecume",))
    ob.location = (0, 0, -550)
    return ob


def construire(plan, coll, coll_modeles):
    rng = random.Random(77)
    mer, z_eau = plan.relief.mers[0]
    obs = [jetee_et_phare(z_eau, rng).objet("VN_Decor_Jetee_Phare", coll), cargo(z_eau, rng).objet("VN_Decor_Cargo", coll)]
    quai, reperes, vauban = yacht_a_quai(z_eau, rng)
    obs.append(quai.objet("VN_Ponton_Yacht", coll))        # solide (pas « VN_Decor_ ») : on y marche
    voilier(coll_modeles)
    vedette(coll_modeles)
    sillage(coll_modeles, "VN_Bateau_Sillage", 55.0, 14.0, 5)
    sillage(coll_modeles, "VN_Bateau_Sillage_court", 18.0, 4.0, 6)
    import objets3d as O3                    # yacht BlendSwap (Objets3D.csv, rôle « bateau ») : au mouillage, sans sillage
    yacht = O3.modele_nomme("YACHT", "bateau", "VN_Bateau_", coll_modeles)
    # voiliers au large de la plage et devant le port, à plus de 60 m de la côte
    cote = list(zip(mer, mer[1:] + mer[:1]))
    places = []
    essais = 0
    while len(places) < VOILIERS and essais < 5000:
        essais += 1
        p = (rng.uniform(-1500, -760), rng.uniform(-1050, 700))
        if not P.dans_polygone(p, mer):
            continue
        if min(P.distance_segment(p, a, b)[0] for a, b in cote) < 60:
            continue
        if any(math.hypot(p[0] - q[0], p[1] - q[1]) < 45 for q in places) or pres_du_quai_du_yacht(p, 40):
            continue
        places.append(p)
    # vedettes, entre 120 et 700 m de la côte, chacune avec son sillage
    vedettes = []
    essais = 0
    while len(vedettes) < VEDETTES and essais < 5000:
        essais += 1
        p = (rng.uniform(-1500, -800), rng.uniform(-1000, 650))
        if not P.dans_polygone(p, mer):
            continue
        d = min(P.distance_segment(p, a, b)[0] for a, b in cote)
        if d < 120 or d > 700 or any(math.hypot(p[0] - q[0], p[1] - q[1]) < 60 for q in places) \
                or pres_du_quai_du_yacht(p, 80):
            continue
        # tour 17 : sillages qui se croisaient (vue 07) : 250 m entre deux vedettes, et le sillage (60 m derrière) à plus de
        # 40 m de tout autre bateau
        lacet = rng.uniform(0, 360)
        arriere = [(p[0] - math.cos(math.radians(lacet)) * s_, p[1] - math.sin(math.radians(lacet)) * s_) for s_ in (20, 40, 60)]
        if any(math.hypot(p[0] - q[0], p[1] - q[1]) < 250 for q, _ in vedettes):
            continue
        if any(math.hypot(a_[0] - q[0], a_[1] - q[1]) < 40 for a_ in arriere for q in places):
            continue
        vedettes.append((p, lacet))
    # yachts au mouillage : entre 70 et 320 m de la côte, loin des autres bateaux
    yachts = []
    essais = 0
    while yacht is not None and len(yachts) < YACHTS - 1 and essais < 5000:     # le 6e est à quai (yacht_a_quai)
        essais += 1
        p = (rng.uniform(-1400, -760), rng.uniform(-1050, 700))
        if not P.dans_polygone(p, mer):
            continue
        d = min(P.distance_segment(p, a, b)[0] for a, b in cote)
        if d < 70 or d > 320 or any(math.hypot(p[0] - q[0], p[1] - q[1]) < 70 for q in places + [v for v, _ in vedettes] + yachts) \
                or pres_du_quai_du_yacht(p, 60):
            continue
        if any(math.hypot(v[0] - math.cos(math.radians(l_)) * s_ - p[0], v[1] - math.sin(math.radians(l_)) * s_ - p[1]) < 45
               for v, l_ in vedettes for s_ in (20, 40, 60)):
            continue                                         # pas de yacht dans un sillage
        yachts.append(p)
    with open(os.path.join(C.SORTIE, "marine.csv"), "w", newline="", encoding="utf-8") as f:
        f.write("type,x_m,y_m,z_m,lacet_deg,echelle\n")
        for x, y in places:
            lacet, ech = round(rng.uniform(0, 360), 1), round(rng.uniform(0.9, 1.4), 2)
            f.write(f"VOILIER,{round(x, 2)},{round(y, 2)},{round(z_eau + 0.05, 2)},{lacet},{ech}\n")
            # (plus de sillage derrière les voiliers : vus d'en haut, de fins traits blancs faisaient des « bâtons » ; tour 9)
        for (x, y), lacet in vedettes:
            lacet = round(lacet, 1)
            f.write(f"VEDETTE,{round(x, 2)},{round(y, 2)},{round(z_eau + 0.05, 2)},{lacet},1.0\n")
            f.write(f"SILLAGE,{round(x, 2)},{round(y, 2)},{round(z_eau + 0.05, 2)},{lacet},1.0\n")
        for x, y in yachts:                  # la base du modèle est sous la quille : enfoncée de sa ligne de flottaison
            f.write(f"YACHT,{round(x, 2)},{round(y, 2)},{round(z_eau - FLOTTAISON_YACHT_M, 2)},{round(rng.uniform(0, 360), 1)},1.0\n")
        if yacht is not None:                # le yacht du milliardaire, à quai (même modèle, solide : construire.MARCHABLES)
            _, _, x, y, z, l, _ = next(r for r in reperes if r[0] == "YACHT_QUAI")
            f.write(f"YACHT,{round(x, 2)},{round(y, 2)},{round(z, 2)},{round(l, 1)},1.0\n")
    # repères de jeu (Data/VilleNeuve/Reperes_VilleNeuve.csv) : le yacht à quai, ses accès, sa surveillance
    import batiments as B_
    with open(os.path.join(P.DATA, "Reperes_VilleNeuve.csv"), "w", newline="", encoding="utf-8") as f:
        # 06/11 : écrit avec le module csv (une note qui contient une virgule est mise entre guillemets ; avant, « 7,5 m » ou
        # « rendez-vous, passage à pied » ajoutaient une colonne)
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "type", "x_m", "y_m", "z_m", "lacet_deg", "notes"])
        for nom, ty, x, y, z, l, notes in reperes + B_.DERNIER.get("reperes", []):
            w.writerow([nom, ty, round(x, 2), round(y, 2), round(z, 2), round(l % 360, 1), notes])
    # tour 18 (vue 24 du tour 17) : les garde-corps du bord de l'eau (BARRIERE, solides) passaient en travers de la racine de la
    # jetée et le long de son axe : retirés là où le quai de la jetée les remplace ; puis les barrières Vauban de la racine
    # (solides, comme devant le commissariat)
    chemin = os.path.join(P.DATA, "Mobilier_VilleNeuve.csv")
    with open(chemin, newline="", encoding="utf-8") as f:
        lignes = list(csv.reader(f))
    _, u, n, _ = repere_jetee()
    (ax, ay), _ = JETEE

    def sur_la_racine(r):
        x, y = float(r[2]) - ax, float(r[3]) - ay
        return r[1] == "BARRIERE" and -10.0 < x * u[0] + y * u[1] < 2.0 and abs(x * n[0] + y * n[1]) < LARGEUR_QUAI_JETEE / 2 + 1.0
    gardees = [lignes[0]] + [r for r in lignes[1:] if not sur_la_racine(r)]
    retirees = len(lignes) - len(gardees)
    with open(chemin, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerows(gardees)
        for k, (x, y, z, l) in enumerate(vauban):
            w.writerow([f"BARRIERE_VAUBAN_J{k}", "BARRIERE_VAUBAN", round(x, 2), round(y, 2), round(z, 2), round(l % 360, 1)])
    return {"objets": len(obs), "voiliers": len(places), "vedettes": len(vedettes), "yachts": len(yachts) + 1,
            "reperes": len(reperes), "barrieres_jetee": len(vauban), "garde_corps_retires": retirees,
            "faces": sum(len(o.data.polygons) for o in obs)}
