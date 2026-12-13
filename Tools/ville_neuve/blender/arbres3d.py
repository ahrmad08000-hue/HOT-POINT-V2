"""Les modèles d'arbres en volume (fiche TASKS/TM3-ville-neuve.md, TM3g lot D) : tronc et branches qui se divisent, des milliers de
feuilles (petits losanges) groupées en bouquets au bout des rameaux ; couleur de chaque feuille dans l'attribut « Couleur » (plus
sombre au cœur de la couronne, plus clair dehors) ; normales des feuilles penchées vers l'extérieur de la couronne (lumière douce
comme sur un vrai feuillage). Dans Unreal : Nanite, feuilles à deux faces (M_VN_Feuillage, construire.py).

Modèles : PLATANE (avenues), FEUILLU (forêts, parcs), PIN (pin parasol de la corniche), CONIFERE (sapin des montagnes),
PALMIER (front de mer). Le modèle est posé à l'origine, pied à z = 0 (repère du plan : x nord, y est ; un arbre n'a pas de sens).
"""
import math

import bmesh
import bpy
import numpy as np
from mathutils import Quaternion, Vector

import commun as C

FEUILLE = "VN_Feuille"           # matière des feuilles (couleur des sommets x couleur), deux faces dans Unreal
# TM3g (juges du 06/11 : « fini les feuilles carrées ») : feuillus et résineux en cartes carrées portant une grappe de feuilles ou un
# rameau d'aiguilles peints avec transparence (M_VN_Feuillage_Carte, masquée) ; une carte remplace 3 losanges
CARTES = {"PLATANE": ("VN_Feuille_Large", 1.0), "FEUILLU": ("VN_Feuille_Large", 1.0), "PIN": ("VN_Feuille_Aiguilles", 1.1),
          "CONIFERE": ("VN_Feuille_Aiguilles", 0.9)}
UNE_CARTE_SUR = 3
ECORCE = "VN_Ecorce"
C.MATIERES[ECORCE] = ("#463729", 0.9, 0.0)        # plus sombre : de loin, plus de « bâtons bruns »
C.MATIERES["VN_Ecorce_Palmier"] = ("#8A7B68", 0.9, 0.0)       # tronc gris-brun (comparaison du 05/11)
C.MATIERES[FEUILLE] = ("#FFFFFF", 0.75, 0.0)
C.SOMMETS_COLORES.add(FEUILLE)

# type -> réglages : feuilles (taille m), teintes sRGB (sombre, claire), forme de la couronne
REGLAGES = {
    "PLATANE": dict(feuille=(0.58, 0.46), teintes=("#34521F", "#6F9440"), graine=11),
    "FEUILLU": dict(feuille=(0.55, 0.42), teintes=("#22391A", "#4F7230"), graine=23),
    "PIN": dict(feuille=(0.70, 0.20), teintes=("#244522", "#527A36"), graine=37),
    # tour 18 (juges du tour 16 : « forêts en bâtons bruns » de loin) : aiguilles moins noires, la masse verte se lit au soleil bas
    "CONIFERE": dict(feuille=(0.62, 0.18), teintes=("#1E3D1E", "#3D6631"), graine=41),
    "PALMIER": dict(feuille=(1.15, 0.26), teintes=("#2A4E1E", "#6A9440"), graine=53),
    "PALMIER_2": dict(feuille=(1.15, 0.26), teintes=("#2E521F", "#73983F"), graine=59),
    "PALMIER_3": dict(feuille=(1.2, 0.28), teintes=("#28491C", "#64903C"), graine=61),
}


class Arbre:
    def __init__(self, nom):
        self.nom = nom
        self.r = REGLAGES[nom]
        self.rng = np.random.default_rng(self.r["graine"])
        self.bm = bmesh.new()
        self.feuilles = []          # (centre, normale de la feuille, couleur)
        self.ecorce_faces = []

    # -------------------------------------------------------- bois
    def segment(self, a, b, ra, rb, cotes=10):         # 10 pans : de près, plus de tronc en prisme (météo, 18 h 30)
        a, b = Vector(a), Vector(b)
        axe = (b - a).normalized()
        t = axe.orthogonal().normalized()
        u = axe.cross(t)
        anneaux = []
        for centre, r in ((a, ra), (b, rb)):
            anneaux.append([self.bm.verts.new(centre + r * (math.cos(2 * math.pi * k / cotes) * t +
                                                             math.sin(2 * math.pi * k / cotes) * u)) for k in range(cotes)])
        for k in range(cotes):
            f = self.bm.faces.new((anneaux[0][k], anneaux[0][(k + 1) % cotes], anneaux[1][(k + 1) % cotes], anneaux[1][k]))
            self.ecorce_faces.append(f)

    def branche(self, base, direction, longueur, rayon, niveau, fin, ouverture, bouquet):
        """Une branche en 3 tronçons légèrement courbes ; au bout, des branches filles (ou un bouquet de feuilles)."""
        d = Vector(direction).normalized()
        p = Vector(base)
        r = rayon
        for k in range(3):
            d = (d + Vector(self.rng.normal(0, 0.12, 3)) + Vector((0, 0, 0.08))).normalized()
            q = p + d * (longueur / 3)
            r2 = rayon * (1 - 0.22 * (k + 1))
            self.segment(p, q, r, r2, 8 if niveau == 0 else 5)
            p, r = q, r2
            if niveau >= fin - 1 and k >= 1:
                bouquet(p)
        if niveau < fin:
            n = int(self.rng.integers(2, 4))
            for i in range(n):
                angle = 2 * math.pi * (i / n) + self.rng.uniform(-0.4, 0.4)
                ecart = Vector((math.cos(angle), math.sin(angle), 0))
                dd = (d * math.cos(ouverture) + ecart * math.sin(ouverture)).normalized()
                self.branche(p, dd, longueur * self.rng.uniform(0.6, 0.78), r * 0.75, niveau + 1, fin, ouverture * 0.9, bouquet)
        else:
            bouquet(p)

    # -------------------------------------------------------- feuilles
    def bouquet(self, centre, rayon, nombre, aplati=1.0):
        c = Vector(centre)
        for _ in range(nombre):
            v = Vector(self.rng.normal(0, 1, 3))
            v.normalize()
            v *= rayon * self.rng.uniform(0.25, 1.0) ** 0.6
            v.z *= aplati
            n = (v.normalized() + Vector((0, 0, 0.6)) + Vector(self.rng.normal(0, 0.5, 3))).normalized()
            self.feuilles.append((c + v, n, None))

    def poser_feuilles(self, centre_couronne, rayon_couronne, carte=None):
        """Chaque feuille : un losange (ou, avec `carte` = côté en m, une carte carrée texturée, une sur UNE_CARTE_SUR) ; couleur plus
        sombre vers le cœur de la couronne ; normale vers l'extérieur. Rend aussi les UV de chaque coin."""
        long_, larg = self.r["feuille"]
        if carte:
            self.feuilles = self.feuilles[::UNE_CARTE_SUR]
        uvs = []
        sombre, claire = (np.array(C.lineaire(h)) for h in self.r["teintes"])
        cc = Vector(centre_couronne)
        sommets, normales, couleurs = [], [], []
        faces = []
        for p, n, sens in self.feuilles:
            if sens is None:
                t = n.orthogonal().normalized()
                t.rotate(Quaternion(n, self.rng.uniform(0, math.pi)))
            else:
                t = (sens - n * sens.dot(n)).normalized()
            b = n.cross(t)
            ech = self.rng.uniform(0.8, 1.25)
            if carte:
                h = carte * ech / 2
                coins = [p - t * h - b * h, p + t * h - b * h, p + t * h + b * h, p - t * h + b * h]
                uvs += [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
            else:
                coins = [p + t * long_ * ech / 2, p + b * larg * ech / 2, p - t * long_ * ech / 2, p - b * larg * ech / 2]
                uvs += [(0.5, 0.0), (1.0, 0.5), (0.5, 1.0), (0.0, 0.5)]
            dehors = min(1.0, (p - cc).length / max(0.1, rayon_couronne))
            haut = max(0.0, min(1.0, (p.z - cc.z) / max(0.1, rayon_couronne) * 0.5 + 0.5))
            m = min(1.0, 0.25 + 0.55 * dehors + 0.25 * haut + self.rng.normal(0, 0.08))
            couleur = (sombre + (claire - sombre) * m) * (0.40 + 0.60 * min(1.0, dehors + 0.2))
            normale = ((p - cc).normalized() * 0.75 + Vector((0, 0, 0.25))).normalized()
            i0 = len(sommets)
            sommets += [tuple(q) for q in coins]
            normales += [tuple(normale)] * 4
            couleurs += [couleur] * 4
            faces.append((i0, i0 + 1, i0 + 2, i0 + 3))
        return sommets, normales, couleurs, faces, uvs


def peindre_feuilles(nom, aiguilles):
    """Texture 512² à transparence : une grappe de 14 feuilles pointues à nervure (feuillus) ou un rameau de 80 aiguilles (résineux),
    en gris clair nuancé (la couleur vient des sommets). Écrite une fois dans textures/."""
    import os
    chemin = os.path.join(C.SORTIE, "textures", f"T_{nom}.png")
    if os.path.exists(chemin) and os.path.getmtime(chemin) > os.path.getmtime(__file__):
        return chemin
    n = 512
    rng = np.random.default_rng(7 if aiguilles else 5)
    yy, xx = np.mgrid[0:n, 0:n]
    u, v = (xx + 0.5) / n, (yy + 0.5) / n
    img = np.zeros((n, n, 4))
    if not aiguilles:
        for _ in range(14):
            ang = rng.uniform(0, 2 * math.pi)
            r0 = rng.uniform(0.04, 0.26)
            cx, cy = 0.5 + math.cos(ang) * r0, 0.5 + math.sin(ang) * r0
            d = ang + rng.normal(0, 0.45)
            L = rng.uniform(0.17, 0.25)
            W = L * rng.uniform(0.38, 0.52)
            dx, dy = u - cx, v - cy
            a = dx * math.cos(d) + dy * math.sin(d)
            b = -dx * math.sin(d) + dy * math.cos(d)
            t = a / L
            demi = W / 2 * np.clip(1 - (2 * t) ** 2, 0, 1) ** 0.75
            dedans = (np.abs(t) <= 0.5) & (np.abs(b) <= demi)
            ton = 0.74 + 0.18 * rng.random() + 0.08 * np.clip(b / (W / 2), -1, 1)
            ton = np.where(np.abs(b) < 0.004, ton * 0.7, ton)
            img[dedans, :3] = np.broadcast_to(ton, dedans.shape)[dedans][:, None]
            img[dedans, 3] = 1.0
    else:
        # le rameau plein : un fer de lance le long de la tige (u de 0,06 à 0,94, demi-largeur jusqu'à 0,2), gris moyen
        t_ = np.clip((u - 0.06) / 0.88, 0, 1)
        demi_l = 0.2 * np.sin(np.pi * t_) ** 0.8 * (1 - 0.35 * t_)
        plein = (u > 0.06) & (u < 0.94) & (np.abs(v - 0.5) < demi_l)
        img[plein, :3] = 0.5 + 0.08 * rng.random(int(plein.sum()))[:, None]
        img[plein, 3] = 1.0
        for _ in range(220):
            s = rng.uniform(0.12, 0.88)
            bx, by = s, 0.5 + rng.normal(0, 0.01)
            cote = 1 if rng.random() < 0.5 else -1
            ang = math.radians(rng.uniform(30, 65)) * cote
            L = rng.uniform(0.12, 0.22)
            ex, ey = bx + math.cos(ang) * L * 0.5, by + math.sin(ang) * L
            px, py = u - bx, v - by
            sx, sy = ex - bx, ey - by
            tt = np.clip((px * sx + py * sy) / (sx * sx + sy * sy), 0, 1)
            dist = np.hypot(px - tt * sx, py - tt * sy)
            dedans = dist < 0.008
            img[dedans, :3] = 0.7 + 0.25 * rng.random()
            img[dedans, 3] = 1.0
        tige = (np.abs(v - 0.5) < 0.005) & (u > 0.1) & (u < 0.9)
        img[tige, :3] = 0.45
        img[tige, 3] = 1.0
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    im = bpy.data.images.new(f"T_{nom}", n, n, alpha=True)
    im.pixels.foreach_set(img.astype(np.float32).ravel())
    im.filepath_raw = chemin
    im.file_format = "PNG"
    im.save()
    return chemin


def _platane(a, haut_tronc=3.0, hauteur=13.0, rayon_couronne=5.5, fin=2, rayon=0.32):
    a.segment((0, 0, -0.4), (0, 0, haut_tronc), rayon * 1.15, rayon)
    bouquet = lambda p: a.bouquet(p, 2.1, 70)  # noqa: E731
    n = 4
    for i in range(n):
        ang = 2 * math.pi * i / n + a.rng.uniform(-0.3, 0.3)
        d = Vector((math.cos(ang) * 0.55, math.sin(ang) * 0.55, 1.0))
        a.branche((0, 0, haut_tronc - 0.2), d, (hauteur - haut_tronc) * 0.45, rayon * 0.7, 0, fin, 0.5, bouquet)
    return (0, 0, haut_tronc + (hauteur - haut_tronc) * 0.55), rayon_couronne


def _pin(a):
    """Pin parasol : tronc haut et penché, branches qui s'ouvrent à plat, couronne en ombrelle."""
    penche = Vector((0.35, 0.1, 1.0)).normalized()
    a.segment((0, 0, -0.4), tuple(penche * 4.5), 0.34, 0.27, 7)
    p = penche * 4.5
    q = p + Vector((0.5, 0.05, 1.0)).normalized() * 3.5
    a.segment(p, q, 0.27, 0.2, 7)
    bouquet = lambda c: a.bouquet(c, 2.3, 95, aplati=0.35)  # noqa: E731
    for i in range(5):
        ang = 2 * math.pi * i / 5 + a.rng.uniform(-0.25, 0.25)
        d = Vector((math.cos(ang), math.sin(ang), 0.45))
        a.branche(tuple(q), d, 4.2, 0.17, 0, 1, 0.75, bouquet)
    return tuple(q + Vector((0, 0, 1.2))), 5.5


def _conifere(a, hauteur=15.0):
    a.segment((0, 0, -0.4), (0, 0, hauteur), 0.3, 0.04, 6)
    etages = 18
    for e in range(etages):
        z = 1.6 + (hauteur - 2.0) * e / etages
        longueur = 3.4 * (1 - e / etages) + 0.4
        for i in range(6):
            ang = 2 * math.pi * (i / 6 + 0.37 * e) + a.rng.uniform(-0.2, 0.2)
            d = Vector((math.cos(ang), math.sin(ang), -0.25))
            fin = Vector((0, 0, z)) + d * longueur
            a.segment((0, 0, z), tuple(fin), 0.045, 0.015, 4)
            for k in range(1, 5):
                a.bouquet(Vector((0, 0, z)) + d * longueur * k / 4.4, 0.7 + 0.3 * (1 - e / etages), 20, aplati=0.5)
    a.bouquet((0, 0, hauteur), 0.5, 12)
    return (0, 0, hauteur * 0.45), hauteur * 0.45


def _palmier(a, hauteur=12.0, penche=0.06):
    """Palmier de la corniche (comparaison du 05/11, image d'ambiance 4) : 12 m, tronc presque droit renflé sous la couronne,
    28 palmes sur trois étages (qui montent, à l'horizontale, qui retombent), folioles en losanges de part et d'autre de la nervure."""
    p = Vector((0, 0, -0.4))
    d = Vector((penche, 0, 1)).normalized()
    n = 24                                                   # tronc épais à anneaux (juges du 06/11 : « tronc à écailles »)
    for k in range(n):
        d = (d + Vector((-penche / 14, 0, 0))).normalized()
        q = p + d * (hauteur / n)
        r0 = 0.40 - 0.12 * k / n + (0.06 if k >= n - 3 else 0.0) + (0.03 if k % 2 else 0.0)
        r1 = 0.40 - 0.12 * (k + 1) / n + (0.06 if k + 1 >= n - 3 else 0.0) + (0.03 if k % 2 else 0.0)
        a.segment(p, q, r0, r1, 9)
        p = q
    sommet = p
    etages = ((10, (2.0, 3.0)), (10, (0.8, 1.5)), (8, (0.0, 0.5)))
    for e, (nb, (m0, m1)) in enumerate(etages):
        for i in range(nb):
            ang = 2 * math.pi * (i + 0.5 * e) / nb + a.rng.uniform(-0.12, 0.12)
            dirh = Vector((math.cos(ang), math.sin(ang), 0))
            longueur = a.rng.uniform(3.8, 4.8)
            monte = a.rng.uniform(m0, m1)
            for k in range(1, 19):
                t = k / 18
                pos = sommet + dirh * longueur * t + Vector((0, 0, monte * t - 1.2 * (1 + 0.6 * e) * t * t))
                for cote in (-1, 1):
                    lat = dirh.cross(Vector((0, 0, 1))) * cote
                    bout = pos + lat * 0.9 * (1 - 0.6 * t) + Vector((0, 0, -0.25))
                    nrm = (Vector((0, 0, 1)) + lat * 0.35).normalized()
                    a.feuilles.append(((pos + bout) / 2, nrm, lat))
    return tuple(sommet), 4.0


def modele(nom, coll):
    import objets3d as O3                     # modèle TRELLIS.2 du même nom (Objets3D.csv, rôle « arbre ») s'il y en a un
    ob = O3.modele_arbre(nom, coll)
    if ob is not None:
        return ob
    a = Arbre(nom)
    if nom == "PLATANE":
        centre, rayon = _platane(a)
    elif nom == "FEUILLU":
        centre, rayon = _platane(a, haut_tronc=2.4, hauteur=14.0, rayon_couronne=4.8, fin=2, rayon=0.3)
    elif nom == "PIN":
        centre, rayon = _pin(a)
    elif nom == "CONIFERE":
        centre, rayon = _conifere(a)
    elif nom == "PALMIER":
        centre, rayon = _palmier(a)
    elif nom == "PALMIER_2":
        centre, rayon = _palmier(a, hauteur=11.0, penche=0.22)
    elif nom == "PALMIER_3":
        centre, rayon = _palmier(a, hauteur=14.5, penche=0.1)
    else:
        raise KeyError(nom)
    me = bpy.data.meshes.new("VN_Arbre_" + nom.capitalize())
    a.bm.to_mesh(me)
    a.bm.free()
    n_bois = len(me.vertices)
    me.update()
    bois_normales = [tuple(v.normal) for v in me.vertices]
    carte = CARTES.get(nom)
    sommets, normales, couleurs, faces, uvs = a.poser_feuilles(centre, rayon, carte[1] if carte else None)
    matiere_feuilles = FEUILLE
    if carte:
        matiere_feuilles = carte[0]
        C.matiere_texturee(matiere_feuilles, peindre_feuilles(carte[0][3:], "Aiguilles" in carte[0]), rugosite=0.7)
        C.FEUILLAGES_CARTES.add(matiere_feuilles)
    # les feuilles s'ajoutent au maillage du bois
    bm = bmesh.new()
    bm.from_mesh(me)
    couche_uv = bm.loops.layers.uv.verify()
    vs = [bm.verts.new(s) for s in sommets]
    bm.verts.ensure_lookup_table()
    for f in faces:
        nf = bm.faces.new([vs[i] for i in f])
        nf.material_index = 1
        for loop, i in zip(nf.loops, f):
            loop[couche_uv].uv = uvs[i]
    bm.to_mesh(me)
    bm.free()
    for m in ("VN_Ecorce_Palmier" if nom.startswith("PALMIER") else ECORCE, matiere_feuilles):
        me.materials.append(C.matiere(m))
    # couleurs : écorce brun nuancé, feuilles d'après poser_feuilles
    attr = me.color_attributes.new(name="Couleur", type="BYTE_COLOR", domain="CORNER")
    idx = np.zeros(len(me.loops), dtype=np.int32)
    me.loops.foreach_get("vertex_index", idx)
    ecorce = np.array(C.lineaire("#FFFFFF"))
    par_sommet = np.vstack([np.tile(ecorce, (n_bois, 1)), np.array(couleurs).reshape(-1, 3)])
    c = par_sommet[idx]
    attr.data.foreach_set("color", np.column_stack([c, np.ones(len(c))]).ravel())
    me.color_attributes.active_color = attr
    me.shade_smooth()
    me.normals_split_custom_set_from_vertices(bois_normales + normales)
    ob = bpy.data.objects.new(me.name, me)
    ob.location = (0, 0, -500)          # le modèle lui-même reste caché sous la carte ; ses instances sont posées par points
    coll.objects.link(ob)
    ob["triangles"] = sum(len(p.vertices) - 2 for p in me.polygons)
    return ob
