"""Les arbres de la ville neuve (fiche TASKS/TM3-ville-neuve.md, TM3d tâche 4) : quatre modèles faits dans Blender (platane des
avenues, pin parasol de la côte, feuillu et conifère des forêts et des montagnes), posés en instances.

Règles : platanes sur les trottoirs des avenues, boulevards et quais (et des rues des quartiers verts), et sur le terre-plein des
boulevards ; pins parasols le long de la corniche ; forêts et montagnes du bord en feuillus et conifères ; arbres épars dans les
parcs, les espaces verts de la Cité et les jardins des villas. Jamais sur une chaussée, dans l'eau, dans une tranchée, dans un
bâtiment ni sur un lieu du jeu.

Écrit Saved/Claude/TM3/blender/arbres.csv (type, x, y, z, lacet, échelle : pour Unreal) ; dans Blender, un nuage de points par
modèle, instancié par Geometry Nodes.
"""
import csv
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.append(os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "cathedrale"))
import bpy  # noqa: E402
import commun as C  # noqa: E402
import numpy as np  # noqa: E402

import emprise as cathedrale  # noqa: E402
import formes as F  # noqa: E402
import plan as P  # noqa: E402
import sol as S  # noqa: E402

C.MATIERES.update({
    "VN_Ecorce": ("#5A4632", 0.9, 0.0),
    "VN_Feuillage": ("#4F7A2C", 0.85, 0.0),
    "VN_Feuillage_Clair": ("#6E9B3A", 0.85, 0.0),
    "VN_Pin": ("#3A5A2A", 0.85, 0.0),
    "VN_Conifere": ("#2F4A2A", 0.85, 0.0),
})
MODELES = ("PLATANE", "PIN", "FEUILLU", "CONIFERE", "PALMIER", "PALMIER_2", "PALMIER_3")
URBAINES = {"AVENUE", "BOULEVARD", "QUAI_HAUT"}
QUARTIERS_VERTS = {"RESIDENTIEL", "VILLAS", "CITE", "VILLAGE"}
PAS_ALIGNEMENT_M = 11.0
LOIN_CARREFOUR_M = 18.0


# ---------------------------------------------------------------- les modèles

def modele(nom, coll):
    """TM3g lot D : arbres en volume (arbres3d.py) à la place des boules à facettes de TM3d."""
    import arbres3d
    return arbres3d.modele(nom, coll)


# ---------------------------------------------------------------- les emplacements

class Interdits:
    """Ce qui refuse un arbre : chaussées (et leurs abords), eau, tranchées, bâtiments, lieux."""

    def __init__(self, plan, r, boites, lieux, marge=2.5):
        self.marge = marge
        segs, demi = [], []
        for t in plan.troncons:
            for a, b in zip(t.points, t.points[1:]):
                segs.append((a, b))
                demi.append(t.type.chaussee / 2 + 1.2)
        self.segs = np.array(segs, dtype=np.float64)
        self.demi = np.array(demi)
        fo = r["formes"]
        self.eaux = [p for p, c in zip(fo.polys, fo.cat) if c in ("LIT", "LAC", "MER", "TR")]
        self.iles = [p for p, c in zip(fo.polys, fo.cat) if c == "ILE"]
        self.boites = [b for b in boites] + lieux
        self.cases = {}
        for k, b in enumerate(self.boites):
            cs = F._coins(b, marge)
            xs, ys = [c[0] for c in cs], [c[1] for c in cs]
            # toutes les cases de 40 m que la boîte couvre (relecture du 05/11 : les barres de 100 m laissaient pousser des arbres)
            for i in range(int(min(xs) // 40), int(max(xs) // 40) + 1):
                for j in range(int(min(ys) // 40), int(max(ys) // 40) + 1):
                    self.cases.setdefault((i, j), set()).add(k)
        self.loc = S.Localisateur(r)

    def libres(self, xy):
        xy = np.asarray(xy, dtype=np.float64).reshape(-1, 2)
        ok = np.ones(len(xy), dtype=bool)
        a, b = self.segs[:, 0], self.segs[:, 1]
        ab = b - a
        l2 = (ab ** 2).sum(1) + 1e-12
        for k in range(0, len(xy), 1500):
            p = xy[k:k + 1500][:, None, :]
            t = np.clip(((p - a) * ab).sum(2) / l2, 0, 1)
            q = a + t[..., None] * ab
            d = np.sqrt(((p - q) ** 2).sum(2))
            ok[k:k + 1500] &= ~(d < self.demi[None, :]).any(1)
        dans_eau = np.zeros(len(xy), dtype=bool)
        for poly in self.eaux:
            dans_eau |= S.dans_poly_np(xy, poly)
        for poly in self.iles:
            dans_eau &= ~S.dans_poly_np(xy, poly)
        ok &= ~dans_eau
        for i in np.where(ok)[0]:
            x, y = xy[i]
            for k in self.cases.get((int(x // 40), int(y // 40)), ()):
                bx = self.boites[k]
                c, s = math.cos(math.radians(bx.lacet)), math.sin(math.radians(bx.lacet))
                u = (x - bx.x) * c + (y - bx.y) * s
                v = -(x - bx.x) * s + (y - bx.y) * c
                if abs(u) < bx.longueur / 2 + self.marge and abs(v) < bx.profondeur / 2 + self.marge:
                    ok[i] = False
                    break
            if ok[i] and cathedrale.couvre(x, y):
                ok[i] = False                       # 26/12 : l'église de la colline, son parvis et son chemin (TG1F)
            if ok[i] and self.loc.sur_chaussee((x, y)):
                ok[i] = False                       # dans l'arrondi d'un carrefour, sur un tablier : jamais sur une chaussée
        return ok


def _alignements(plan, zones):
    """Platanes des trottoirs (et des terre-pleins des boulevards), pins de la corniche."""
    sortie = []
    quart = plan.quartiers
    for t in plan.troncons:
        if t.niveau not in ("SOL", "PONT"):
            continue
        ty = t.type
        rue_verte = ty.nom == "RUE"
        if ty.nom not in URBAINES and not rue_verte:
            continue
        corniche = t.route == "CORNICHE" or t.nom.startswith("CORNICHE")
        genre = "PLATANE"
        offsets = [ty.chaussee / 2 + ty.bord * 0.55, -(ty.chaussee / 2 + ty.bord * 0.55)]
        if ty.terre_plein >= 6:
            offsets.append(0.0)
        for d in offsets:
            ligne = P.decaler(t.points, d)
            s = P.longueurs(ligne)
            k = PAS_ALIGNEMENT_M / 2
            while k < s[-1]:
                p = F._point_a(ligne, s, k)
                k += PAS_ALIGNEMENT_M
                if any(P.dist(p, c) < r for c, r in zones):
                    continue
                if rue_verte:
                    q = next((qq for qq in quart if P.dans_polygone(p, qq["poly"])), None)
                    if q is None or q["type"] not in QUARTIERS_VERTS:
                        continue
                # TM3g : palmiers sur la corniche, un pin parasol tous les trois
                variante = ("PALMIER", "PALMIER_2", "PALMIER_3")[int(abs(p[0] * 3.1 + p[1] * 1.7)) % 3]
                sortie.append((variante if corniche else genre, p))      # corniche : palmiers de 3 formes (image 4)
    return sortie


def _semis(rng, poly, densite_m2, genres):
    xs, ys = [p[0] for p in poly], [p[1] for p in poly]
    aire = abs(S.aire(poly))
    n = int(aire / densite_m2)
    pts = np.column_stack([np.array([rng.uniform(min(xs), max(xs)) for _ in range(n * 2)]),
                           np.array([rng.uniform(min(ys), max(ys)) for _ in range(n * 2)])]) if n else np.zeros((0, 2))
    if not len(pts):
        return []
    dedans = S.dans_poly_np(pts, poly)
    sortie = []
    for p in pts[dedans][:n]:
        sortie.append((rng.choice(genres), (float(p[0]), float(p[1]))))
    return sortie


def emplacements(plan, r, ilots, boites, lieux):
    rng = random.Random(77)
    zones = [(c, rr + 4) for c, rr in F.zones_carrefours(plan, 0.0, LOIN_CARREFOUR_M)]
    cand = _alignements(plan, zones)
    n_alignes = len(cand)
    for q in plan.quartiers:
        if q["type"] == "FORET":
            cand += _semis(rng, q["poly"], 70.0, ["FEUILLU", "FEUILLU", "CONIFERE"])
        elif q["type"] == "PARC":
            cand += _semis(rng, q["poly"], 160.0, ["FEUILLU", "PLATANE"])
    for il in ilots:
        poly = [tuple(p) for p in il["points"]]
        if il["aire"] < 300:
            continue
        if il["type"] == "CITE":
            cand += _semis(rng, poly, 900.0, ["PLATANE", "FEUILLU"])      # cité : moins d'arbres (comparaison)
        elif il["type"] == "CENTRE":
            cand += _semis(rng, poly, 240.0, ["FEUILLU", "PLATANE"])      # TM3g : cours plantées des îlots fermés
        elif il["type"] == "VILLAS":
            cand += _semis(rng, poly, 260.0, ["FEUILLU", "PIN", "PLATANE"])
        elif il["type"] == "RESIDENTIEL":
            cand += _semis(rng, poly, 500.0, ["PLATANE"])
        elif il["type"] == "VILLAGE":
            cand += _semis(rng, poly, 600.0, ["FEUILLU"])
    # montagnes du bord : là où le relief monte, hors des quartiers ; étape 1 (12/11) : la bande hors de la zone de jeu (entre les
    # murs et le bord du sol) est boisée, l'intérieur ne l'est que sur les pentes près du bord
    gx_ = np.arange(P.X_MIN + 4, P.X_MAX, 9.0)
    gy_ = np.arange(P.Y_MIN + 4, P.Y_MAX, 9.0)
    gx, gy = np.meshgrid(gx_, gy_, indexing="ij")
    xy = np.column_stack([gx.ravel(), gy.ravel()]) + np.random.default_rng(3).uniform(-3.5, 3.5, (gx.size, 2))
    z = S.relief_np(plan, xy[:, 0], xy[:, 1])
    bord = np.minimum.reduce([xy[:, 0] - P.X_MIN, P.X_MAX - xy[:, 0], xy[:, 1] - P.Y_MIN, P.Y_MAX - xy[:, 1]])
    hors_jeu = ~S.dans_poly_np(xy, P.CONTOUR)
    garde = ((z > 2.0) & (bord < 140)) | hors_jeu       # TM3g : toute la bande du bord est boisée
    for q in plan.quartiers:
        garde &= ~S.dans_poly_np(xy, q["poly"])
    for p in xy[garde]:
        if rng.random() < 0.7:
            cand.append(("CONIFERE" if rng.random() < 0.6 else "FEUILLU", (float(p[0]), float(p[1]))))
    # TM3g (juges du 06/11 : « remplir les vides ») : bosquets sur les pelouses ouvertes, hors des quartiers et du bord
    import bruit as Br
    bz = Br.Perlin(91)
    hx, hy = np.meshgrid(np.arange(P.X_MIN + 150, P.X_MAX - 150, 12.0), np.arange(P.Y_MIN + 150, P.Y_MAX - 150, 12.0), indexing="ij")
    xy2 = np.column_stack([hx.ravel(), hy.ravel()]) + np.random.default_rng(5).uniform(-5, 5, (hx.size, 2))
    garde2 = bz.fbm(xy2[:, 0] / 180.0, xy2[:, 1] / 180.0, 3) > 0.06          # plus de bosquets (juges : pelouses vides)
    for q in plan.quartiers:
        garde2 &= ~S.dans_poly_np(xy2, q["poly"])
    for p in xy2[garde2]:
        if rng.random() < 0.6:
            cand.append((rng.choice(["FEUILLU", "FEUILLU", "PIN", "PLATANE"]), (float(p[0]), float(p[1]))))
    C.note(f"arbres candidats : {len(cand)} (dont {n_alignes} en alignement)")
    inter = Interdits(plan, r, boites, lieux)
    ok = inter.libres([p for _, p in cand])
    sortie = []
    for (genre, p), bon in zip(cand, ok):
        if not bon:
            continue
        x, y = p
        q = next((qq for qq in plan.quartiers if qq["type"] in S.URBAINS and P.dans_polygone(p, qq["poly"])), None)
        z = plan.relief.hauteur(p) + (S.H_TROTTOIR if q or genre == "PLATANE" else 0.0)
        ech = rng.uniform(0.8, 1.25)
        if any(qq["type"] == "CITE" and P.dans_polygone(p, qq["poly"]) for qq in plan.quartiers):
            ech *= 0.6                                       # jeunes arbres de 6 à 8 m : les barres restent visibles
        sortie.append((genre, x, y, z, rng.uniform(0, 360), ech))
    sortie = essences_s9(plan, sortie)
    sortie += arbustes_s9(plan, ilots, inter)
    # haies le long des bords des champs : de petits feuillus serrés (3 à 4,5 m), avec des trous
    haies = []
    for q in plan.quartiers:
        if q["type"] != "CHAMPS":
            continue
        poly = q["poly"]
        for a, b in zip(poly, poly[1:] + poly[:1]):
            L = P.dist(a, b)
            k = 2.0
            while k < L - 2.0:
                t_ = k / L
                p = (a[0] + (b[0] - a[0]) * t_ + rng.uniform(-0.6, 0.6), a[1] + (b[1] - a[1]) * t_ + rng.uniform(-0.6, 0.6))
                k += rng.uniform(2.6, 4.2)
                if rng.random() < 0.12:
                    k += rng.uniform(6, 18)                   # une trouée
                    continue
                haies.append(p)
    ok = inter.libres(haies) if haies else []
    for p, bon in zip(haies, ok):
        if bon:
            sortie.append(("FEUILLU", p[0], p[1], plan.relief.hauteur(p), rng.uniform(0, 360), rng.uniform(0.26, 0.36)))
    C.note(f"haies : {sum(1 for b in ok if b)} arbustes")
    return sortie


# S9 decor-ville (11/11) : essences méditerranéennes du pack DZ_Assets (arbres en Nanite, Data/VilleNeuve/Packs.csv), mêlées à nos
# arbres d'après le quartier ; un tirage à part (graine 1111) : aucun autre arbre ne bouge. Repères : Hitman 3 (Sapienza : pins,
# chênes, oliviers, cyprès autour d'un village côtier), GTA V (Vespucci et Del Perro : palmiers de plusieurs espèces), la Côte
# d'Azur réelle (palmiers dattiers et de Chine sur les promenades, chênes-lièges des Maures et de l'Estérel).
# quartier -> {genre d'avant : [(nouveau genre, part), …]} (parts tirées dans l'ordre, une seule fois par arbre)
ESSENCES_S9 = {
    "VILLAS": {"FEUILLU": [("CHENE_LIEGE", 0.45), ("OLIVIER", 0.3)], "PLATANE": [("CHENE_LIEGE", 0.3), ("OLIVIER", 0.2)]},
    "PARC": {"FEUILLU": [("CHENE_LIEGE", 0.35), ("OLIVIER", 0.15)]},
    "CENTRE": {"FEUILLU": [("OLIVIER", 0.25), ("CHENE_LIEGE", 0.2)]},          # cours plantées des îlots : oliviers
    "RESIDENTIEL": {"PLATANE": [("CHENE_LIEGE", 0.3)], "FEUILLU": [("CHENE_LIEGE", 0.3), ("OLIVIER", 0.2)]},
    "VILLAGE": {"FEUILLU": [("OLIVIER", 0.4), ("CHENE_LIEGE", 0.3)]},
    "CITE": {"PLATANE": [("PEUPLIER", 0.5)], "FEUILLU": [("PEUPLIER", 0.5)]},     # silhouettes étroites : les barres restent visibles
    "FORET": {"CONIFERE": [("PIN_DZ", 0.2)], "FEUILLU": [("HETRE", 0.3)]},     # hêtres : comme la hêtraie de la Sainte-Baume
}
PALMIERS = ("PALMIER", "PALMIER_2", "PALMIER_3")
# buissons (City Streets) : m² par buisson selon l'endroit (cours et jardins plus denses que les pelouses des parcs)
ARBUSTES_S9 = {"PARC": 140.0, "VILLAS": 220.0, "CENTRE": 300.0, "RESIDENTIEL": 380.0, "VILLAGE": 420.0}


def arbustes_s9(plan, ilots, inter):
    """S9 : buissons dans les parcs, les jardins des villas, les cours du centre, le résidentiel et le village (tirage à part,
    graine 1116) ; mêmes interdits que les arbres (chaussées, eau, bâtiments, lieux)."""
    if "VN_Arbre_Arbuste" not in __import__("packs").lire():
        return []
    rng = random.Random(1116)
    cand = []
    for q in plan.quartiers:
        if q["type"] == "PARC":
            cand += [p for _, p in _semis(rng, q["poly"], ARBUSTES_S9["PARC"], ["ARBUSTE"])]
    for il in ilots:
        if il["type"] in ARBUSTES_S9 and il["type"] != "PARC" and il["aire"] >= 300:
            cand += [p for _, p in _semis(rng, [tuple(p) for p in il["points"]], ARBUSTES_S9[il["type"]], ["ARBUSTE"])]
    ok = inter.libres(cand) if cand else []
    sortie = []
    for p, bon in zip(cand, ok):
        if bon:
            q = next((qq for qq in plan.quartiers if qq["type"] in S.URBAINS and P.dans_polygone(p, qq["poly"])), None)
            z = plan.relief.hauteur(p) + (S.H_TROTTOIR if q else 0.0)
            sortie.append(("ARBUSTE", p[0], p[1], z, rng.uniform(0, 360), rng.uniform(0.8, 1.3)))
    C.note(f"S9 buissons : {len(sortie)} sur {len(cand)}")
    return sortie


def essences_s9(plan, arbres):
    import packs as PK
    dispo = PK.lire()
    rng = random.Random(1111)
    sortie, compte = [], {}
    xy = np.array([(a[1], a[2]) for a in arbres]) if arbres else np.zeros((0, 2))
    types = [None] * len(arbres)
    for qq in plan.quartiers:                               # le quartier de chaque arbre, d'un coup (numpy)
        if qq["type"] not in ESSENCES_S9:
            continue
        for k in np.nonzero(S.dans_poly_np(xy, qq["poly"]))[0]:
            if types[k] is None:
                types[k] = qq["type"]
    for k, (genre, x, y, z, l, e) in enumerate(arbres):
        neuf = genre
        if genre in PALMIERS:
            if rng.random() < 0.25:
                neuf = "PALMIER_CHINE"                      # un palmier sur quatre de la corniche
        else:
            u = rng.random()
            for cible, part in ESSENCES_S9.get(types[k], {}).get(genre, []):
                if u < part:
                    neuf = cible
                    break
                u -= part
        if neuf != genre and "VN_Arbre_" + neuf.capitalize() not in dispo:
            neuf = genre                                    # pack absent de Packs.csv : on garde notre arbre
        if neuf != genre:
            compte[neuf] = compte.get(neuf, 0) + 1
        sortie.append((neuf, x, y, z, l, e))
    C.note(f"S9 essences du pack DZ : {compte}")
    return sortie


# ---------------------------------------------------------------- dans Blender

def instancier(arbres, coll, coll_modeles):
    modeles = {n: modele(n, coll_modeles) for n in MODELES}
    for nom in MODELES:
        liste = [a for a in arbres if a[0] == nom]
        if not liste:
            continue
        me = bpy.data.meshes.new(f"VN_Arbres_{nom.capitalize()}_points")
        me.from_pydata([C.vers_blender(x, y, z) for _, x, y, z, _, _ in liste], [], [])
        rot = me.attributes.new("rot", "FLOAT_VECTOR", "POINT")
        rot.data.foreach_set("vector", np.array([(0, 0, -math.radians(l)) for *_, l, _ in liste]).ravel())
        ech = me.attributes.new("echelle", "FLOAT", "POINT")
        ech.data.foreach_set("value", np.array([e for *_, e in liste]))
        ob = bpy.data.objects.new(f"VN_Arbres_{nom.capitalize()}", me)
        coll.objects.link(ob)
        mod = ob.modifiers.new("Arbres", "NODES")
        mod.node_group = _groupe_instances(modeles[nom])
    return modeles


def _groupe_instances(modele_ob):
    ng = bpy.data.node_groups.new("VN_Instances_" + modele_ob.name, "GeometryNodeTree")
    ng.interface.new_socket("Geometry", in_out="INPUT", socket_type="NodeSocketGeometry")
    ng.interface.new_socket("Geometry", in_out="OUTPUT", socket_type="NodeSocketGeometry")
    n = ng.nodes
    entree, sortie = n.new("NodeGroupInput"), n.new("NodeGroupOutput")
    inst = n.new("GeometryNodeInstanceOnPoints")
    info = n.new("GeometryNodeObjectInfo")
    info.inputs["Object"].default_value = modele_ob
    rot = n.new("GeometryNodeInputNamedAttribute")
    rot.data_type = "FLOAT_VECTOR"
    rot.inputs["Name"].default_value = "rot"
    ech = n.new("GeometryNodeInputNamedAttribute")
    ech.data_type = "FLOAT"
    ech.inputs["Name"].default_value = "echelle"
    ng.links.new(entree.outputs[0], inst.inputs["Points"])
    ng.links.new(info.outputs["Geometry"], inst.inputs["Instance"])
    ng.links.new(rot.outputs["Attribute"], inst.inputs["Rotation"])
    ng.links.new(ech.outputs["Attribute"], inst.inputs["Scale"])
    ng.links.new(inst.outputs["Instances"], sortie.inputs[0])
    return ng


def ecrire_csv(arbres, chemin):
    with open(chemin, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["type", "x_m", "y_m", "z_m", "lacet_deg", "echelle"])
        for g, x, y, z, l, e in arbres:
            w.writerow([g, round(x, 2), round(y, 2), round(z, 2), round(l, 1), round(e, 2)])


def construire(plan, r, ilots, boites, lieux, coll, coll_modeles):
    import batiments as B
    arbres = [a for a in emplacements(plan, r, ilots, boites, lieux) if not B.sur_acces(a[1], a[2])]
    instancier(arbres, coll, coll_modeles)
    ecrire_csv(arbres, os.path.join(C.SORTIE, "arbres.csv"))
    par = {}
    for a in arbres:
        par[a[0]] = par.get(a[0], 0) + 1
    return {"arbres": len(arbres), "par_modele": par}
