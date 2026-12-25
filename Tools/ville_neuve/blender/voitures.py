"""Voitures garées sur les parkings de la zone commerciale (fiche TASKS/TM3-ville-neuve.md, TM3g lot F) : trois silhouettes
(citadine, berline, break) faites de sections le long de la caisse, en trois couleurs chacune, posées en instances sur des places
de 2,6 x 5,2 m tracées en blanc (rangées dos à dos, allées de 6,5 m), 70 % des places prises. Solides dans Unreal (boîte), comme
les barrières. Écrit Saved/Claude/TM3/blender/voitures.csv (type, x, y, z, lacet, échelle) ; les traits des places vont dans le
maillage VN_Marquages_Parkings.
"""
import math
import os

import bmesh
import bpy
import numpy as np
from mathutils import Vector

import commun as C
import plan as P
import sol as S

PLACE_L, PLACE_P, ALLEE = 2.6, 5.2, 6.5
MARGE_BORD_M = 3.0
MARGE_BATIMENT_M = 4.0
OCCUPATION = 0.7
TRAIT = 0.15
FORMES = {      # longueur, largeur, hauteur du toit, début et fin de l'habitacle (fraction de la longueur, de l'avant)
    "CITADINE": (3.9, 1.72, 1.48, 0.30, 0.86),
    "BERLINE": (4.65, 1.82, 1.44, 0.33, 0.78),
    "BREAK": (4.75, 1.84, 1.52, 0.32, 0.97),
}
TEINTES = {"CITADINE": ("#B32A25", "#E8E6E1", "#2F4F7A", "#C9C3B5"), "BERLINE": ("#2A2C30", "#8B9096", "#EDEBE6", "#1F3554"),
           "BREAK": ("#D7D4CD", "#5A5F66", "#7A1F2B", "#F1F0EC")}
for f, teintes in TEINTES.items():
    for k, h in enumerate(teintes):
        C.MATIERES[f"VN_Peinture_Auto_{f.capitalize()}_{k + 1}"] = (h, 0.28, 0.55)
C.MATIERES.update({"VN_Vitre_Auto": ("#33404C", 0.03, 0.85), "VN_Pare_Choc": ("#26282B", 0.6, 0.0),
                   "VN_Plaque": ("#EDEDE8", 0.5, 0.0), "VN_Pneu": ("#1B1B1D", 0.9, 0.0), "VN_Jante": ("#9EA3A8", 0.35, 0.8),
                   "VN_Feu_Arriere": ("#8E1414", 0.3, 0.0), "VN_Phare": ("#E8E8E0", 0.1, 0.2)})


def _section(L, W, H, debut, fin, x):
    """Section de la caisse à l'abscisse x (0 à l'avant, L à l'arrière) : liste de (y, z), de bas à droite à bas à gauche."""
    t = x / L
    capot = 0.86 + 0.08 * t
    dans = debut <= t <= fin
    if dans:
        # le toit monte avec le pare-brise et descend avec la lunette
        m = min((t - debut) / 0.12, (fin - t) / 0.10, 1.0)
        haut = capot + (H - capot) * max(0.0, min(1.0, m))
        demi_haut = W * (0.5 - 0.12 * max(0.0, min(1.0, m)))
    else:
        haut = capot - 0.06 * (1 - min(1.0, abs(t - 0.5) * 2)) if t < debut else capot + 0.04
        demi_haut = W * 0.47
    bout = min(t, 1 - t)
    arrondi = 1.0 if bout > 0.06 else 0.85 + 2.5 * bout
    w = W / 2 * arrondi
    # 14 points de droite à gauche : bas de caisse, bouclier, flanc, épaule arrondie, vitre, toit bombé ; m : 0 au pied du
    # pare-brise ou de la lunette, 1 sur le toit plat
    dh = demi_haut * arrondi
    m_ = max(0.0, min(1.0, m)) if dans else 0.0
    epaule = dh + (w * 0.99 - dh) * 0.35
    z_ep = capot - 0.04 + (haut - capot + 0.04) * 0.18
    return [(w * 0.95, 0.28), (w, 0.42), (w, 0.58), (w * 0.99, capot - 0.04), (epaule, z_ep), (dh, haut - 0.03),
            (dh * 0.4, haut), (-dh * 0.4, haut), (-dh, haut - 0.03), (-epaule, z_ep), (-w * 0.99, capot - 0.04), (-w, 0.58),
            (-w, 0.42), (-w * 0.95, 0.28)], dans, m_


def modele(forme, couleur, coll):
    L, W, H, debut, fin = FORMES[forme]
    nom = f"VN_Voiture_{forme.capitalize()}_{couleur + 1}"
    bm = bmesh.new()
    stations = np.concatenate([[0.0, 0.04, 0.1, 0.16], np.linspace(0.24, L - 0.24, 26), [L - 0.16, L - 0.1, L - 0.04, L]])
    anneaux, habitacle, pente = [], [], []
    for x in stations:
        sec, dans, m_ = _section(L, W, H, debut, fin, x)
        anneaux.append([bm.verts.new((L / 2 - x, y, z)) for y, z in sec])
        habitacle.append(dans)
        pente.append(m_)
    peinture, vitre = 0, 1
    for k in range(len(anneaux) - 1):
        a, b = anneaux[k], anneaux[k + 1]
        for i in range(len(a) - 1):
            f = bm.faces.new((a[i], a[i + 1], b[i + 1], b[i]))
            # vitres : côtés de l'habitacle (entre l'épaule et le toit) et pare-brise / lunette
            # bouclier noir en bas ; vitres latérales (épaule -> bord du toit) dans l'habitacle ; pare-brise et lunette : le toit
            # là où il monte ou descend (m < 1)
            f.material_index = peinture
            if i in (0, 12):
                f.material_index = 6
            if i in (4, 8) and habitacle[k] and habitacle[k + 1] and min(pente[k], pente[k + 1]) > 0.25:
                f.material_index = vitre
            if i in (5, 6, 7) and habitacle[k] and habitacle[k + 1] and min(pente[k], pente[k + 1]) < 0.999:
                f.material_index = vitre
        f = bm.faces.new((a[-1], a[0], b[0], b[-1]))            # dessous
        f.material_index = peinture
    for bout, sens in ((anneaux[0], 1), (anneaux[-1], -1)):
        f = bm.faces.new(bout if sens < 0 else list(reversed(bout)))
        f.material_index = peinture
    # roues : cylindres à 10 côtés (pneu) et un disque (jante) de chaque côté
    for xr in (L / 2 - 0.78, -L / 2 + 0.80):
        for cote in (1, -1):
            centre = Vector((xr, cote * (W / 2 - 0.08), 0.33))
            res = bmesh.ops.create_cone(bm, cap_ends=True, segments=10, radius1=0.33, radius2=0.33, depth=0.22)
            for v in res["verts"]:
                v.co = Vector((v.co.x, v.co.z, v.co.y)) + centre
            for fa in {f for v in res["verts"] for f in v.link_faces}:
                fa.material_index = 2
            disque = [bm.verts.new(centre + Vector((0.2 * math.cos(2 * math.pi * k / 8), cote * 0.115,
                                                    0.2 * math.sin(2 * math.pi * k / 8)))) for k in range(8)]
            fa = bm.faces.new(disque if cote < 0 else list(reversed(disque)))
            fa.material_index = 3
    # rétroviseurs (au pied du pare-brise) et plaques d'immatriculation blanches
    for cote in (1, -1):
        x0 = L / 2 - debut * L - 0.05
        res = bmesh.ops.create_cube(bm, size=1.0)
        for v in res["verts"]:
            v.co = Vector((v.co.x * 0.12 + x0, cote * (W / 2 + 0.06) + v.co.y * 0.16, 1.0 + v.co.z * 0.1))
        for fa in {f for v in res["verts"] for f in v.link_faces}:
            fa.material_index = 0
    for x, s in ((-L / 2 - 0.006, -1), (L / 2 + 0.006, 1)):
        q = [bm.verts.new((x, 0.26, 0.42)), bm.verts.new((x, -0.26, 0.42)), bm.verts.new((x, -0.26, 0.53)), bm.verts.new((x, 0.26, 0.53))]
        fa = bm.faces.new(q if s > 0 else list(reversed(q)))
        fa.material_index = 7
    # feux arrière et phares : petites plaques
    for x, mat, s in ((-L / 2 - 0.005, 4, -1), (L / 2 + 0.005, 5, 1)):
        for cote in (1, -1):
            y0, y1 = cote * (W / 2 - 0.12), cote * (W / 2 - 0.42)
            q = [bm.verts.new((x, y0, 0.78)), bm.verts.new((x, y1, 0.78)), bm.verts.new((x, y1, 0.9)), bm.verts.new((x, y0, 0.9))]
            fa = bm.faces.new(q if (s * cote) > 0 else list(reversed(q)))
            fa.material_index = mat
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(nom)
    bm.to_mesh(me)
    bm.free()
    for m in (f"VN_Peinture_Auto_{forme.capitalize()}_{couleur + 1}", "VN_Vitre_Auto", "VN_Pneu", "VN_Jante", "VN_Feu_Arriere",
              "VN_Phare", "VN_Pare_Choc", "VN_Plaque"):
        me.materials.append(C.matiere(m))
    me.shade_smooth()
    me.set_sharp_from_angle(angle=math.radians(35))
    ob = bpy.data.objects.new(nom, me)
    ob.location = (0, 0, -520)
    coll.objects.link(ob)
    return ob


def _dans(p, poly):
    return P.dans_polygone(p, poly)


def _distance_bord(p, poly):
    return min(P.distance_segment(p, a, b)[0] for a, b in zip(poly, poly[1:] + poly[:1]))


def places(plan, ilots, boites):
    """(centre, lacet en degrés) de chaque place des parkings de la zone commerciale."""
    sortie = []
    for il in ilots:
        if il["quartier"] != "COMMERCES" and il["type"] != "COMMERCES":
            continue
        import giratoires as Gi
        if Gi.au_centre(plan, (sum(p[0] for p in il["points"]) / len(il["points"]),
                               sum(p[1] for p in il["points"]) / len(il["points"]))):
            continue
        poly = [tuple(p) for p in il["points"]]
        # axe du parking : le plus long côté
        a, b = max(zip(poly, poly[1:] + poly[:1]), key=lambda s: P.dist(s[0], s[1]))
        u = np.array(b) - np.array(a)
        u /= np.linalg.norm(u)
        v = np.array([-u[1], u[0]])
        pts = np.array(poly)
        su, sv = pts @ u, pts @ v
        rangee = PLACE_P * 2 + ALLEE
        sv0 = sv.min() + MARGE_BORD_M + ALLEE * 0.5
        while sv0 + PLACE_P * 2 < sv.max() - MARGE_BORD_M:
            for r, sens in ((sv0 + PLACE_P * 0.5, 1), (sv0 + PLACE_P * 1.5, -1)):
                s_ = su.min() + MARGE_BORD_M + PLACE_L / 2
                while s_ < su.max() - MARGE_BORD_M:
                    c = u * s_ + v * r
                    p = (float(c[0]), float(c[1]))
                    if _dans(p, poly) and _distance_bord(p, poly) > MARGE_BORD_M and not _sur_batiment(p, boites):
                        sortie.append((p, math.degrees(math.atan2(v[1], v[0])) + (0 if sens > 0 else 180), tuple(u)))
                    s_ += PLACE_L
            sv0 += rangee
    return sortie


RUE_TYPES = {"RUE", "AVENUE"}
RUE_QUARTIERS = {"CENTRE", "RESIDENTIEL", "CITE"}
RUE_PAS_M = 6.2
RUE_OCCUPATION = 0.38
RUE_LOIN_CARREFOUR_M = 24.0


def places_rue(plan, lieux):
    """(centre, lacet en degrés, z) des places le long du trottoir des rues et avenues des quartiers de ville : voiture à 1,2 m de
    la bordure, dans le sens de la circulation (à droite), jamais à moins de 24 m d'un carrefour ni devant un lieu du jeu."""
    import formes as F
    zones = F.zones_carrefours(plan, 0.0, RUE_LOIN_CARREFOUR_M)
    quartiers = [q for q in plan.quartiers if q["type"] in RUE_QUARTIERS]
    sortie = []
    for t in plan.troncons:
        if t.type.nom not in RUE_TYPES or t.niveau != "SOL" or len(t.points) < 2:
            continue
        for cote in (1, -1):
            d = -cote * (t.type.chaussee / 2 - 1.2)
            ligne = P.decaler(t.points, d)
            s = P.longueurs(ligne)
            k = RUE_PAS_M
            while k < s[-1] - RUE_PAS_M:
                p = F._point_a(ligne, s, k)
                a = F._point_a(ligne, s, max(0.0, k - 1.0))
                b = F._point_a(ligne, s, min(s[-1], k + 1.0))
                k += RUE_PAS_M
                if any(P.dist(p, c) < r for c, r in zones):
                    continue
                if not any(P.dans_polygone(p, q["poly"]) for q in quartiers):
                    continue
                if any(math.hypot(p[0] - l.x, p[1] - l.y) < 14 for l in lieux):
                    continue
                lacet = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])) + (0 if cote == 1 else 180)
                sortie.append((p, lacet, t.z_au_point(p, plan.relief)))
    return sortie


def _sur_boites(p, boites, marge):
    """Vrai si p est à moins de `marge` m de l'une des boîtes."""
    for bx in boites:
        c, s = math.cos(math.radians(bx.lacet)), math.sin(math.radians(bx.lacet))
        du = (p[0] - bx.x) * c + (p[1] - bx.y) * s
        dv = -(p[0] - bx.x) * s + (p[1] - bx.y) * c
        if abs(du) < bx.longueur / 2 + marge and abs(dv) < bx.profondeur / 2 + marge:
            return True
    return False


def _sur_batiment(p, boites):
    for bx in boites:
        c, s = math.cos(math.radians(bx.lacet)), math.sin(math.radians(bx.lacet))
        du = (p[0] - bx.x) * c + (p[1] - bx.y) * s
        dv = -(p[0] - bx.x) * s + (p[1] - bx.y) * c
        if abs(du) < bx.longueur / 2 + MARGE_BATIMENT_M and abs(dv) < bx.profondeur / 2 + MARGE_BATIMENT_M:
            return True
    return False


def construire(plan, r, ilots, boites, coll, coll_modeles):
    rng = np.random.default_rng(404)
    # TM3g : de vrais modèles 3D (TRELLIS.2, objets3d.py, Data/VilleNeuve/Objets3D.csv) quand il y en a ; sinon les silhouettes
    # faites par programme
    import objets3d as O3
    autos3d = O3.construire(coll_modeles, "voiture")
    modeles = [ob for ob, _, _ in autos3d] or [modele(f, k, coll_modeles) for f in FORMES for k in range(len(TEINTES[f]))]
    import batiments as Bt
    # 06/11 (T08c E8) : aucune place de décor sur un lieu du jeu, ni dans la cour du commissariat ou devant son ouverture
    lieu = places(plan, ilots, list(boites) + list(Bt.DERNIER["lieux"]))
    garees, traits = [], []
    vides_lot, vides_rue = [], []                           # S9 : places restées libres (voitures rares)
    for (p, lacet, u) in lieu:
        z = plan.relief.hauteur(p) + S.H_TROTTOIR
        if rng.random() < OCCUPATION:
            m = modeles[int(rng.integers(0, len(modeles)))]
            garees.append((m.name[len("VN_Voiture_"):].upper(), p[0], p[1], z, lacet + rng.uniform(-3, 3), 1.0))
        else:
            vides_lot.append((p, lacet, z))
        # trait de gauche de la place (le long de la profondeur)
        a = math.radians(lacet)
        d = np.array([math.cos(a), math.sin(a)])
        q = np.array(p) - np.array(u) * PLACE_L / 2
        traits.append((q - d * PLACE_P / 2, q + d * PLACE_P / 2, z + 0.015))
    # les 10 places de la cour du commissariat (batiments.construire_cour) : peintes, sans voiture de décor (les voitures de police
    # sont posées par le code du commissariat)
    for (p, lacet, u, derniere) in Bt.DERNIER.get("cour_places", []):
        z = plan.relief.hauteur(p) + S.H_TROTTOIR
        a = math.radians(lacet)
        d = np.array([math.cos(a), math.sin(a)])
        for cote in ((-1, 1) if derniere else (-1,)):
            q = np.array(p) + np.array(u) * PLACE_L / 2 * cote
            traits.append((q - d * PLACE_P / 2, q + d * PLACE_P / 2, z + 0.015))
    # traits des places : un maillage plat (pas de collision)
    som, faces = [], []
    for a_, b_, z in traits:
        n = np.array([-(b_ - a_)[1], (b_ - a_)[0]])
        n = n / (np.linalg.norm(n) + 1e-9) * TRAIT / 2
        i = len(som)
        som += [(*(a_ - n), z), (*(b_ - n), z), (*(b_ + n), z), (*(a_ + n), z)]
        faces.append((i, i + 1, i + 2, i + 3))
    # même sens que le sol (aire signée > 0 dans le repère du plan)
    for k, f in enumerate(faces):
        p0, p1, p2 = som[f[0]], som[f[1]], som[f[2]]
        if (p1[0] - p0[0]) * (p2[1] - p0[1]) - (p1[1] - p0[1]) * (p2[0] - p0[0]) < 0:
            faces[k] = tuple(reversed(f))
    if faces:
        C.maillage("VN_Marquages_Parkings", som, faces, [0] * len(faces), ["VN_Peinture"], coll, lisse=False)
    rue = places_rue(plan, Bt.DERNIER["lieux"])
    rue = [x for x in rue if not _sur_boites(x[0], Bt.DERNIER.get("acces_cour", []), 3.0)]   # l'ouverture de la cour reste libre
    for p, lacet, z in rue:
        if rng.random() < RUE_OCCUPATION:
            m = modeles[int(rng.integers(0, len(modeles)))]
            garees.append((m.name[len("VN_Voiture_"):].upper(), p[0], p[1], z, lacet + rng.uniform(-1.5, 1.5), 1.0))
        else:
            vides_rue.append((p, lacet, z))
    # S9 (11/11, demande de S2 E19 via la coordinatrice) : places des voitures rares, choisies parmi les places restées libres et les
    # allées des maisons (aucune voiture garée ne bouge) ; repères PLACE_VOITURE_RARE_* (écrits avec ceux de la marine)
    garees = [g for g in garees if not Bt.sur_acces(g[1], g[2])]
    rares = places_rares(plan, r, boites, garees, vides_lot, vides_rue)
    Bt.DERNIER.setdefault("reperes", []).extend(rares)
    with open(os.path.join(C.SORTIE, "voitures.csv"), "w", newline="", encoding="utf-8") as f:
        f.write("type,x_m,y_m,z_m,lacet_deg,echelle\n")
        for g, x, y, z, l, e in garees:
            f.write(f"{g},{round(x, 2)},{round(y, 2)},{round(z, 3)},{round(l, 1)},{e}\n")
    return {"places": len(lieu), "places_rue": len(rue), "voitures": len(garees), "modeles": len(modeles), "places_rares": len(rares)}


# ---------------------------------------------------------------- places des voitures rares (S2 E19, TM3h ; S9, 11/11)

# Décision de la carte du 07/11 (fiche TM3, TM3h) : environ 30 places de voitures rares dans les beaux quartiers, le port et la zone
# commerciale ; chaque journée de jeu, le serveur en occupe quelques-unes au hasard (on ne les trouve pas toujours au même endroit).
# Repères : PLACE_VOITURE_RARE_1..30 (type PLACE_VOITURE_RARE) dans Data/VilleNeuve/Reperes_VilleNeuve.csv ; lacet = l'avant de la
# voiture. Répartition (repères : GTA V et GTA Online : voitures de prix devant les villas de Vinewood Hills et de Rockford Hills, à
# la marina de Puerto del Sol, chez le concessionnaire ; Forza Horizon : voitures cachées dans les belles propriétés) :
# Étape 1 (12/11) : la carte passe à 2 km², les villas et le village sont hors de la carte ; les 30 places restent (le serveur en
# occupe quelques-unes par partie), réparties dans ce qui reste : le résidentiel (allées, sinon le long des rues) et la cité
# prennent la place des villas ; le port de plaisance et la zone commerciale en gagnent deux chacun.
RARES = (("CONCESSION", 4, "devant la concession"), ("PLAISANCE", 6, "port de plaisance (près du yacht)"),
         ("AFFAIRES", 4, "pied d'une tour de bureaux"), ("PARKING", 6, "parking de la zone commerciale"),
         ("RESIDENTIEL", 6, "allée d'une maison du résidentiel"), ("CITE", 4, "rue de la cité Nord"))
ALLEES = ("RESIDENTIEL",)                      # familles prises dans les allées des maisons (sinon le long des rues du quartier)
RARE_LONG_M, RARE_LARGE_M = 4.8, 2.1          # gabarit d'une voiture de sport
RARE_ECART_M = 3.0                            # rien de solide ni d'arbre plus près que ça du centre de la place
RARE_ECART_ARBRE_M = 3.2


def _coins_voiture(p, lacet, longueur=RARE_LONG_M, largeur=RARE_LARGE_M):
    a = math.radians(lacet)
    u, v = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
    return [(p[0] + u[0] * sx * longueur / 2 + v[0] * sy * largeur / 2, p[1] + u[1] * sx * longueur / 2 + v[1] * sy * largeur / 2)
            for sx, sy in ((1, 1), (1, -1), (-1, -1), (-1, 1))]


def _hors_rue(plan, pts, marge=0.3):
    """Vrai si aucun point n'est sur une chaussée ou un trottoir (au-delà de demi-chaussée + bord + marge de chaque tronçon)."""
    for t in plan.troncons:
        if t.niveau not in ("SOL", "PONT"):
            continue
        lim = t.type.chaussee / 2 + t.type.bord + marge
        for q in pts:
            if any(P.distance_segment(q, a, b)[0] < lim for a, b in zip(t.points, t.points[1:])):
                return False
    return True


def _obstacles():
    """Arbres (arbres.csv) et mobilier (Mobilier_VilleNeuve.csv) déjà posés par la maquette : (x, y) ; les herbes ne comptent pas."""
    import csv as _csv
    arbres, mobilier = [], []
    chemin = os.path.join(C.SORTIE, "arbres.csv")
    if os.path.exists(chemin):
        with open(chemin, newline="", encoding="utf-8") as f:
            arbres = [(float(l["x_m"]), float(l["y_m"])) for l in _csv.DictReader(f)]
    chemin = os.path.join(P.DATA, "Mobilier_VilleNeuve.csv")
    if os.path.exists(chemin):
        with open(chemin, newline="", encoding="utf-8") as f:
            mobilier = [(float(l["x_m"]), float(l["y_m"])) for l in _csv.DictReader(f) if l["type"] != "HERBE_RUE"]
    return np.array(arbres or [(1e9, 1e9)]), np.array(mobilier or [(1e9, 1e9)])


def _libre(p, arbres, mobilier, garees, deja):
    if np.min(np.hypot(arbres[:, 0] - p[0], arbres[:, 1] - p[1])) < RARE_ECART_ARBRE_M:
        return False
    if np.min(np.hypot(mobilier[:, 0] - p[0], mobilier[:, 1] - p[1])) < RARE_ECART_M:
        return False
    if any(math.hypot(g[1] - p[0], g[2] - p[1]) < RARE_ECART_M + 1.0 for g in garees):
        return False
    return all(math.hypot(d[0] - p[0], d[1] - p[1]) > RARE_ECART_M for d in deja)


def _etaler(cands, n, deja_choisis=()):
    """n candidats (p, lacet, z, note) choisis loin les uns des autres (le plus éloigné des déjà pris, à tour de rôle)."""
    pris = []
    restants = list(cands)
    points = [c[0] for c in deja_choisis]
    while restants and len(pris) < n:
        if not points:
            c = restants.pop(0)
        else:
            k = max(range(len(restants)), key=lambda i: min(P.dist(restants[i][0], q) for q in points))
            c = restants.pop(k)
        pris.append(c)
        points.append(c[0])
    return pris


def places_rares(plan, r, boites, garees, vides_lot, vides_rue):
    """Les ~30 places de voitures rares ; rend [(nom, type, x, y, z, lacet, notes)] pour Reperes_VilleNeuve.csv."""
    import batiments as Bt
    arbres, mobilier = _obstacles()
    tous_batiments = list(boites) + list(Bt.DERNIER["lieux"])
    reperes = {n: (x, y) for n, _, x, y, *_ in Bt.DERNIER.get("reperes", [])}
    choisis = {}
    deja = []

    def allees(quartier):
        """Devant la porte d'une maison du quartier : la voiture perpendiculaire à la façade, l'avant vers la maison, dans le
        jardin (jamais sur la chaussée ni sur le trottoir), sinon le long de la façade."""
        sortie = []
        for b in Bt.DERNIER.get("batiments", []):
            if b["quartier"] != quartier or b["usage"] != "LOGEMENT" or b["lieu"]:
                continue
            n = (math.cos(math.radians(b["lacet"])), math.sin(math.radians(b["lacet"])))
            t = (-n[1], n[0])
            for d, lacet, decal in ((2.9, b["lacet"] + 180.0, 0.0), (1.9, b["lacet"] + 90.0, 3.6), (1.9, b["lacet"] + 90.0, -3.6)):
                dd = d + (RARE_LONG_M / 2 if decal == 0.0 else RARE_LARGE_M / 2)
                p = (b["porte"][0] + n[0] * dd + t[0] * decal, b["porte"][1] + n[1] * dd + t[1] * decal)
                coins = _coins_voiture(p, lacet)
                if any(_sur_boites(q, tous_batiments, 0.4) for q in coins + [p]):
                    continue
                if not _hors_rue(plan, coins + [p]):
                    continue
                if not _libre(p, arbres, mobilier, garees, deja):
                    continue
                z = plan.relief.hauteur(p) + S.H_TROTTOIR
                sortie.append((p, lacet, z))
                break
        return sortie

    def pres_de(cands, cibles, rayon):
        if not cibles:
            return []
        return sorted([c for c in cands if min(P.dist(c[0], q) for q in cibles) < rayon],
                      key=lambda c: min(P.dist(c[0], q) for q in cibles))

    def rues_du_quartier(quartier):
        import formes as F_
        return [x for x in vides_rue if F_.quartier_de(plan, x[0]) == quartier]

    for famille, n, note in RARES:
        if famille in ALLEES:
            cands = allees(famille)
        elif famille == "CITE":
            cands = rues_du_quartier("CITE")
        elif famille == "CONCESSION":
            c = reperes.get("CONCESSION")
            cands = pres_de(vides_lot, [c], 60.0) if c else []
        elif famille == "PARKING":
            c = reperes.get("CONCESSION")
            cands = [x for x in vides_lot if not c or P.dist(x[0], c) > 120.0]
        elif famille == "PLAISANCE":
            import marine as Ma                            # la racine de la jetée du yacht (les repères du yacht viennent après)
            cands = pres_de(vides_rue, [tuple(Ma.JETEE[0])], 320.0)
        else:                                               # AFFAIRES : au pied des tours de bureaux
            c = [xy for k, xy in reperes.items() if k.startswith("TOUR_BUREAUX_")]
            cands = []
            for q in c:                                    # une place par tour, la plus proche
                proches = pres_de(vides_rue + vides_lot, [q], 160.0)
                proches = [x for x in proches if _libre(x[0], arbres, mobilier, [], [p for p, *_ in cands] + deja)]
                if proches:
                    cands.append(proches[0])
        cands = [x for x in cands if _libre(x[0], arbres, mobilier, garees if famille in ALLEES else [], deja)]
        pris = cands[:n] if famille in ("CONCESSION", "PLAISANCE", "AFFAIRES") else _etaler(cands, n)
        if famille == "PLAISANCE":                          # au plus près du yacht, mais pas collées : 8 m au moins
            pris = []
            for x in cands:
                if all(P.dist(x[0], y[0]) > 8.0 for y in pris):
                    pris.append(x)
                if len(pris) == n:
                    break
        choisis[famille] = [(p, l, z, note) for p, l, z in pris]
        deja += [p for p, *_ in pris]
    # moins de 30 (une famille sans assez de places) : le résidentiel complète le long de ses rues, puis la cité
    for quartier, note in (("RESIDENTIEL", "rue du résidentiel"), ("CITE", "rue de la cité Nord")):
        manque = sum(n for _, n, _ in RARES) - sum(len(v) for v in choisis.values())
        if manque <= 0:
            break
        en_plus = [c for c in rues_du_quartier(quartier) if all(P.dist(c[0], q) > 20 for q in deja)
                   and _libre(c[0], arbres, mobilier, [], deja)]
        ajout = [(p, l, z, note) for p, l, z in _etaler(en_plus, manque, choisis.get(quartier, []))]
        choisis.setdefault(quartier, []).extend(ajout)
        deja += [p for p, *_ in ajout]
    sortie = []
    for famille, _, _ in RARES:
        for p, lacet, z, note in choisis.get(famille, []):
            sortie.append((f"PLACE_VOITURE_RARE_{len(sortie) + 1}", "PLACE_VOITURE_RARE", p[0], p[1], z, lacet,
                           f"{note} ; le serveur en occupe quelques-unes par partie (S2 E19 : Data/CarrosseriesRares.csv)"))
    return sortie
