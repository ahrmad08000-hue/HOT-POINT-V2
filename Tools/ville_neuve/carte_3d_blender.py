"""La carte de la touche M (et la mini-carte ronde), construite en 3D dans Blender depuis Data/VilleNeuve et photographiée à la verticale.

  set BLENDER_USER_EXTENSIONS=<projet>/Saved/Claude/blender_extensions
  blender -b --factory-startup --python Tools/ville_neuve/carte_3d_blender.py -- [palette] [taille] [sortie.png]

palette : jour (installée), nuit, sobre. Le cadre est celui de la mini-carte (nord en haut) : Blender x = est (y du jeu),
Blender y = nord (x du jeu), caméra orthographique verticale, donc les repères posés par l'interface tombent juste.
"""
import csv
import json
import math
import os
import random
import sys
import zlib

import bpy
from mathutils import Vector, noise
from mathutils.geometry import tessellate_polygon

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
DATA = os.path.join(RACINE, "Data", "VilleNeuve")
sys.path.insert(0, ICI)
sys.path.insert(0, os.path.join(RACINE, "Tools", "joueur"))
import plan as PL                       # noqa: E402  la géométrie du fleuve du programme de la ville
import dessiner_carte_ville as D        # noqa: E402  le cadre de la carte (même calcul que l'ancienne image)

PALETTES = {
    # couleurs en sRGB ; sols calmes, toits colorés, eau franche ; bleu police et or butin réservés (charte DA3)
    "jour": dict(campagne="#8A9A62", herbe="#7FA055", herbe2="#6C8F4A", roche="#A49A88", sommet="#C9C2B2",
                 sol_centre="#CBBFA6", sol_resid="#C9C0A4", sol_port="#A9ABAC", sol_plage="#E2CB96", sol_parc="#86A65A",
                 eau="#2F7CA6", eau_bord="#5BA9BF", quai="#B9B2A4", trottoir="#DDD6C6", route="#575B63", marque="#E9E6DC",
                 pont="#C9C1AE", rail="#6E665C", ballast="#938A7C",
                 toits=["#B8604A", "#A85440", "#C27257", "#9C5A48", "#C98A5E", "#8E6A5C"],
                 toits_mod=["#B7A48C", "#929CA6", "#C6B9A2", "#A8897A"], toits_port=["#7C8A93", "#9A6A55", "#6F8577", "#9B9C98"],
                 arbres=["#4E7A35", "#5E8C3A", "#426B33", "#6A9440"], sapins=["#3C6140", "#466C45"],
                 soleil=(1.0, 0.93, 0.80), ciel=(0.52, 0.63, 0.85), force_soleil=2.7, force_ciel=0.55),
    "nuit": dict(campagne="#25342F", herbe="#2C4437", herbe2="#253A30", roche="#3B404C", sommet="#555B68",
                 sol_centre="#303A52", sol_resid="#303952", sol_port="#323846", sol_plage="#5A5560", sol_parc="#2F4A3A",
                 eau="#143457", eau_bord="#1F4F73", quai="#495066", trottoir="#5B6480", route="#7D87A6", marque="#B9C0D6",
                 pont="#6C7592", rail="#8B8577", ballast="#454A58",
                 toits=["#6B4356", "#5C3B50", "#76495A", "#4F3B58", "#6E4A52", "#5A4456"],
                 toits_mod=["#4A5878", "#56668A", "#3F4B68", "#5C6480"], toits_port=["#46586A", "#5E4A52", "#3F5A58", "#5A5F6C"],
                 arbres=["#294B38", "#31563D", "#223F31", "#376045"], sapins=["#1F3A31", "#264437"],
                 soleil=(0.75, 0.82, 1.0), ciel=(0.35, 0.45, 0.80), force_soleil=2.4, force_ciel=0.75),
    "sobre": dict(campagne="#8F927B", herbe="#869272", herbe2="#79866A", roche="#A5A096", sommet="#C4C0B6",
                  sol_centre="#BFBAAE", sol_resid="#C0BBAD", sol_port="#A6A8A8", sol_plage="#D3C6A4", sol_parc="#8A9876",
                  eau="#55798C", eau_bord="#7899A6", quai="#ADA99F", trottoir="#D2CEC4", route="#606368", marque="#E0DED6",
                  pont="#BCB7AB", rail="#6F6A62", ballast="#928D83",
                  toits=["#A0705F", "#936556", "#AA7D69", "#86665A", "#AD8B70", "#7F6B64"],
                  toits_mod=["#90969B", "#A4A8AA", "#808589", "#ADACA6"], toits_port=["#848D92", "#917365", "#7C877F", "#999A96"],
                  arbres=["#5F7550", "#6C8259", "#556A48", "#74895E"], sapins=["#4C6251", "#566B58"],
                  soleil=(1.0, 0.95, 0.88), ciel=(0.58, 0.66, 0.80), force_soleil=2.5, force_ciel=0.62),
}
BLEU_POLICE, OR_BUTIN = "#2456C4", "#E3AE2B"
BUTIN = {"BANQUE", "BANQUE_INTERNATIONALE", "BIJOUTERIE", "MUSEE"}


def lire_csv(nom):
    return D.lire_csv(nom)


def pts(texte):
    return D.points(texte)


def graine(texte):
    return zlib.crc32(texte.encode("utf-8"))


def lineaire(hexa):
    def canal(v):
        v /= 255.0
        return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
    return tuple(canal(int(hexa[i:i + 2], 16)) for i in (1, 3, 5)) + (1.0,)


# ----- les matières et les maillages (un seul objet par couleur) ---------------------------------------------------------------------
_matieres, _sacs = {}, {}


def matiere(hexa, rugosite=0.92):
    cle = (hexa, rugosite)
    if cle not in _matieres:
        m = bpy.data.materials.new(hexa)
        m.use_nodes = True
        bsdf = m.node_tree.nodes["Principled BSDF"]
        bsdf.inputs["Base Color"].default_value = lineaire(hexa)
        bsdf.inputs["Roughness"].default_value = rugosite
        bsdf.inputs["Specular IOR Level"].default_value = 0.15 if rugosite > 0.5 else 0.5
        _matieres[cle] = m
    return _matieres[cle]


def sac(hexa, rugosite=0.92):
    return _sacs.setdefault((hexa, rugosite), ([], []))


def face(hexa, sommets, rugosite=0.92):
    v, f = sac(hexa, rugosite)
    n = len(v)
    v.extend(sommets)
    f.append(tuple(range(n, n + len(sommets))))


def polygone(hexa, plan, z, rugosite=0.92):
    """Un polygone à plat (points Blender 2D), même concave."""
    if len(plan) < 3:
        return
    aire = sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(plan, plan[1:] + plan[:1]))
    if aire < 0:
        plan = plan[::-1]
    for tri in tessellate_polygon([[Vector((p[0], p[1], 0.0)) for p in plan]]):
        t = [(plan[i][0], plan[i][1], z) for i in tri]
        if (t[1][0] - t[0][0]) * (t[2][1] - t[0][1]) - (t[1][1] - t[0][1]) * (t[2][0] - t[0][0]) < 0:
            t.reverse()
        face(hexa, t, rugosite)


def prisme(hexa, plan, z0, z1, toit=None, rugosite=0.92):
    polygone(toit or hexa, plan, z1, rugosite)
    for a, b in zip(plan, plan[1:] + plan[:1]):
        face(hexa, [(a[0], a[1], z0), (b[0], b[1], z0), (b[0], b[1], z1), (a[0], a[1], z1)], rugosite)


def bords(ligne, demi):
    """Les deux côtés d'une polyligne élargie, aux angles raccordés (demi : nombre, ou un par point)."""
    demis = demi if isinstance(demi, list) else [demi] * len(ligne)
    g, d = [], []
    for i, p in enumerate(ligne):
        a, b = ligne[max(0, i - 1)], ligne[min(len(ligne) - 1, i + 1)]
        tx, ty = b[0] - a[0], b[1] - a[1]
        n = math.hypot(tx, ty) or 1.0
        nx, ny = -ty / n, tx / n
        g.append((p[0] + nx * demis[i], p[1] + ny * demis[i]))
        d.append((p[0] - nx * demis[i], p[1] - ny * demis[i]))
    return g, d


def ruban(hexa, ligne, demi, z, rugosite=0.92, bouts=True):
    if len(ligne) < 2:
        return
    g, d = bords(ligne, demi)
    for i in range(len(ligne) - 1):
        zz = z[i] if isinstance(z, list) else z
        zs = z[i + 1] if isinstance(z, list) else z
        face(hexa, [(d[i][0], d[i][1], zz), (d[i + 1][0], d[i + 1][1], zs), (g[i + 1][0], g[i + 1][1], zs), (g[i][0], g[i][1], zz)], rugosite)
    if bouts and not isinstance(demi, list):
        for p, zz in ((ligne[0], z[0] if isinstance(z, list) else z), (ligne[-1], z[-1] if isinstance(z, list) else z)):
            polygone(hexa, [(p[0] + demi * math.cos(k * math.pi / 8), p[1] + demi * math.sin(k * math.pi / 8)) for k in range(16)], zz - 0.002, rugosite)


def longueurs(ligne):
    s = [0.0]
    for a, b in zip(ligne, ligne[1:]):
        s.append(s[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    return s


def point_a(ligne, s, x):
    for i in range(len(ligne) - 1):
        if s[i + 1] >= x:
            t = (x - s[i]) / ((s[i + 1] - s[i]) or 1.0)
            a, b = ligne[i], ligne[i + 1]
            return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
    return ligne[-1]


def tirets(hexa, ligne, decale, largeur, plein, vide, z, marge=0.0):
    axe = bords(ligne, abs(decale))[0 if decale > 0 else 1] if decale else ligne
    s = longueurs(axe)
    x = marge
    while x + plein < s[-1] - marge:
        ruban(hexa, [point_a(axe, s, x), point_a(axe, s, x + plein / 2), point_a(axe, s, x + plein)], largeur / 2, z, bouts=False)
        x += plein + vide


def dedans(p, poly):
    x, y, ok = p[0], p[1], False
    for a, b in zip(poly, poly[1:] + poly[:1]):
        if (a[1] > y) != (b[1] > y) and x < a[0] + (y - a[1]) * (b[0] - a[0]) / (b[1] - a[1]):
            ok = not ok
    return ok


def distance_ligne(p, a, b):
    abx, aby = b[0] - a[0], b[1] - a[1]
    t = max(0.0, min(1.0, ((p[0] - a[0]) * abx + (p[1] - a[1]) * aby) / ((abx * abx + aby * aby) or 1.0)))
    return math.hypot(p[0] - a[0] - abx * t, p[1] - a[1] - aby * t)


class Occupation:
    """Grille des places prises (routes, bâtiments, eau) : un arbre n'y pousse pas."""
    PAS = 3.0

    def __init__(self):
        self.pris = set()

    def disque(self, p, r):
        k = self.PAS
        for i in range(int((p[0] - r) // k), int((p[0] + r) // k) + 1):
            for j in range(int((p[1] - r) // k), int((p[1] + r) // k) + 1):
                if math.hypot((i + 0.5) * k - p[0], (j + 0.5) * k - p[1]) <= r + k * 0.5:
                    self.pris.add((i, j))

    def ligne(self, ligne, r):
        s = longueurs(ligne)
        x = 0.0
        while x <= s[-1]:
            self.disque(point_a(ligne, s, x), r)
            x += self.PAS

    def libre(self, p, r=2.0):
        k = self.PAS
        return not any((i, j) in self.pris for i in range(int((p[0] - r) // k), int((p[0] + r) // k) + 1)
                       for j in range(int((p[1] - r) // k), int((p[1] + r) // k) + 1))


def construire(pal):
    P = PALETTES[pal]
    rng = random.Random(101)
    cadre = D.dessiner(os.path.join(RACINE, "Saved", "Claude", "DA10", "carte", "_cadre.png"), 64, nord_en_haut=True)
    ox, oy, cote = cadre["origine_x_cm"] / 100.0, cadre["origine_y_cm"] / 100.0, cadre["cote_cm"] / 100.0

    def B(p):                       # jeu (x nord, y est) -> Blender (x est, y nord)
        return (p[1], p[0])

    x0, x1, y0, y1 = oy, oy + cote, ox, ox + cote
    relief = lire_csv("Relief.csv")
    contour = [B(p) for p in next(pts(l["polygone"]) for l in relief if l["type"] == "CONTOUR")]
    mers = [[B(p) for p in pts(l["polygone"])] for l in relief if l["type"] == "MER"]
    sud = min(p[1] for m in mers for p in m)                  # le bord sud des données : les autres points font la côte
    cote_mer = sorted((p for m in mers for p in m if p[1] > sud + 1.0), key=lambda p: p[0])
    cote_mer = [(x0, cote_mer[0][1])] + cote_mer + [(x1, cote_mer[-1][1])]
    mers = [cote_mer + [(x1, y0), (x0, y0)]]
    occ = Occupation()

    def en_mer(p):
        return any(dedans(p, m) for m in mers)

    # ----- la campagne et ses montagnes : un terrain maillé, plus haut en s'éloignant de la ville (nord, est, ouest)
    def dist_ville(p):
        if dedans(p, contour):
            return 0.0
        return min(distance_ligne(p, a, b) for a, b in zip(contour, contour[1:] + contour[:1]))

    fleuve = PL.Fleuve(lire_csv("Fleuve.csv")[0])
    lit = [B(p) for p in fleuve.ligne]
    voie_pts = [(float(p["y_m"]), float(p["x_m"])) for p in lire_csv("Train_Voie.csv") if p["genre"] != "TUNNEL"][::4]
    parvis = B((175.0, -575.0))

    def rampe(d, plein, libre):
        return min(1.0, max(0.0, (d - libre) / (plein - libre)))

    def hauteur(p):
        if en_mer(p):
            return 0.0
        d = dist_ville(p)
        if d <= 8.0:
            return 0.0
        monte = min(1.0, (d - 8.0) / 300.0) ** 1.25
        v = Vector((p[0] / 300.0, p[1] / 300.0, 0.3))
        crete = 1.0 - abs(noise.noise(v))
        detail = noise.noise(v * 2.7) * 0.6 + noise.noise(v * 6.1) * 0.25
        h = max(0.0, monte * (12.0 + 72.0 * crete ** 2.5 + 20.0 * detail))
        if h > 0.0:
            h *= rampe(min(distance_ligne(p, a, b) for a, b in zip(lit[::6], lit[6::6])), 150.0, 55.0)
            h *= rampe(math.hypot(p[0] - parvis[0], p[1] - parvis[1]), 210.0, 105.0)
            if voie_pts:
                h *= rampe(min(math.hypot(p[0] - q[0], p[1] - q[1]) for q in voie_pts), 60.0, 18.0)
        return h

    N = 330
    pas = cote / N
    H = [[hauteur((x0 + i * pas, y0 + j * pas)) for i in range(N + 1)] for j in range(N + 1)]
    terrain(P, H, N, x0, y0, pas)

    # ----- les sols de la ville
    polygone(P["sol_centre"], contour, 0.0)
    quartiers = [(q, [B(p) for p in pts(q["polygone"])]) for q in lire_csv("Quartiers.csv")]
    sols = {"CENTRE": "sol_centre", "RESIDENTIEL": "sol_resid", "PORT": "sol_port", "PLAGE": "sol_plage", "PARC": "sol_parc"}
    for n, (q, poly) in enumerate(quartiers):
        polygone(P[sols.get(q["type"], "sol_centre")], poly, 0.05 + 0.004 * n)
    for n, pl in enumerate(lire_csv("Places.csv")):
        polygone(P["trottoir"], [B(p) for p in pts(pl["polygone"])], 0.18 + 0.001 * n)

    # ----- la mer (un liseré clair le long de la côte), puis le fleuve et son île
    for m in mers:
        polygone(P["eau"], m, 0.30, 0.18)
    ruban(P["eau_bord"], [(p[0], p[1] - 11.0) for p in cote_mer], 11.0, 0.32, 0.18, bouts=False)
    ruban("#E9F2F0" if pal != "nuit" else "#6F8FB0", [(p[0], p[1] - 1.0) for p in cote_mer], 1.6, 0.34, bouts=False)
    demi = [(fleuve.eau + fleuve.ile(s)) / 2 for s in fleuve.s]
    entier = lit
    fin_lit = next((i for i, p in enumerate(lit) if i > len(lit) // 2 and en_mer((p[0], p[1] + 12.0))), len(lit) - 1)
    lit, demi_entier = lit[:fin_lit + 1], demi
    demi = demi[:fin_lit + 1]
    ruban(P["quai"], lit, [d + fleuve.quai for d in demi], 0.40, bouts=False)
    ruban(P["eau_bord"], lit, [d + 3.0 for d in demi], 0.42, 0.18, bouts=False)
    ruban(P["eau"], lit, [max(1.0, d - 4.0) for d in demi], 0.44, 0.18, bouts=False)
    ile = [(p, fleuve.ile(s)) for p, s in zip(entier, fleuve.s) if fleuve.ile(s) > 2.0]
    if len(ile) > 2:
        ruban(P["eau_bord"], [p for p, _ in ile], [l / 2 + 4.0 for _, l in ile], 0.46, 0.18, bouts=False)
        ruban(P["quai"], [p for p, _ in ile], [l / 2 + 1.5 for _, l in ile], 0.9, bouts=False)
        ruban(P["sol_centre"], [p for p, _ in ile], [max(0.5, l / 2 - 7.0) for _, l in ile], 1.0, bouts=False)
    for p, d in zip(lit, demi):
        occ.disque(p, d + fleuve.quai)
    if ile:
        for p, l in ile:                                   # l'île redevient libre
            k = occ.PAS
            for i in range(int((p[0] - l / 2) // k), int((p[0] + l / 2) // k) + 1):
                for j in range(int((p[1] - l / 2) // k), int((p[1] + l / 2) // k) + 1):
                    if math.hypot((i + 0.5) * k - p[0], (j + 0.5) * k - p[1]) < l / 2 - 5.0:
                        occ.pris.discard((i, j))

    # ----- les rues : trottoirs (tous), puis chaussées, puis marquage ; les ponts en relief
    graphe = json.load(open(os.path.join(DATA, "Graphe_VilleNeuve.json"), encoding="utf-8"))
    infos = {}
    for a in graphe["aretes"]:
        i = infos.setdefault(a["troncon"], dict(largeur=0.0, chaussee=0.0, voies=1, unique=False))
        i["largeur"] = max(i["largeur"], float(a["largeur"]))
        i["chaussee"] = max(i["chaussee"], float(a["chaussee"]))
        i["voies"] = max(i["voies"], int(a["voies_par_sens"]))
        i["unique"] = bool(a.get("sens_unique"))
    routes = sorted(graphe["troncons"], key=lambda t: infos.get(t["nom"], {}).get("largeur", 10.0))
    for n, t in enumerate(routes):
        i = infos.get(t["nom"], dict(largeur=10.0, chaussee=7.0, voies=1, unique=False))
        ligne = [B(p) for p in t["points"]]
        demi_l, demi_c = i["largeur"] / 2 + 1.0, max(2.6, i["chaussee"] / 2)
        occ.ligne(ligne, demi_l + 1.0)
        if t["type"] == "GIRATOIRE" or t.get("boucle"):
            ligne = ligne + ligne[:1]
        pont = t["niveau"] == "PONT"
        dz = 0.004 * n
        if pont:
            s = longueurs(ligne)
            haut = [3.0 + 5.0 * math.sin(math.pi * min(1.0, max(0.0, x / (s[-1] or 1.0)))) ** 0.5 for x in s]
            ruban(P["pont"], ligne, demi_l + 1.2, [h + dz for h in haut], bouts=False)
            ruban(P["route"], ligne, demi_c, [h + 0.5 + dz for h in haut], bouts=False)
            g, d = bords(ligne, demi_l + 0.6)
            for cote_pont in (g, d):
                ruban(P["quai"], cote_pont, 0.9, [h + 1.8 + dz for h in haut], bouts=False)
            zm = [h + 1.0 + dz for h in haut]
            if not i["unique"]:
                ruban(P["marque"], ligne, 0.45, zm, bouts=False)
        else:
            ruban(P["trottoir"], ligne, demi_l, 1.2 + dz)
            ruban(P["route"], ligne, demi_c, 1.8 + dz)
            if i["chaussee"] >= 6.0 and not i["unique"]:
                if i["voies"] >= 2:
                    ruban(P["marque"], ligne, 0.45, 2.4 + dz, bouts=False)
                    for v in range(1, i["voies"]):
                        for signe in (1, -1):
                            tirets(P["marque"], ligne, signe * v * demi_c / i["voies"], 0.55, 4.0, 6.0, 2.45 + dz, 8.0)
                else:
                    tirets(P["marque"], ligne, 0.0, 0.65, 4.0, 6.0, 2.4 + dz, 7.0)

    # ----- les bâtiments : toits en pente, terrasses, hangars ; les monuments à part
    for b in lire_csv("Batiments_VilleNeuve.csv"):
        gx, gy, a = float(b["x_m"]), float(b["y_m"]), math.radians(float(b["lacet_deg"]))
        dl, dp = float(b["longueur_m"]) / 2 - 0.35, float(b["profondeur_m"]) / 2 - 0.35
        h = max(3.0, float(b["hauteur_m"]))
        ca, sa = math.cos(a), math.sin(a)

        def R(u, v, ca=ca, sa=sa, gx=gx, gy=gy):
            return (gy + u * sa + v * ca, gx + u * ca - v * sa)

        coins = [R(-dl, -dp), R(dl, -dp), R(dl, dp), R(-dl, dp)]
        occ.ligne([R(-dl, 0), R(dl, 0)], dp + 1.5)
        h_rng = random.Random(graine(b["Name"]))
        style, usage = b["style"], b["usage"]
        mur = "#C9C0AE" if pal != "nuit" else "#3D4360"
        police, butin = usage == "COMMISSARIAT", usage in BUTIN or style in BUTIN
        plat = style in ("MODERNE", "TOUR_BUREAUX", "PARKING", "COMMISSARIAT", "BANQUE", "BANQUE_INTERNATIONALE") or min(dl, dp) > 13.0
        if usage == "ENTREPOT" or style in ("PORT", "ENTREPOT", "GARE", "MARCHE"):
            teinte = "#4F8A6E" if usage == "MARCHE" else "#8FA6B4" if usage == "GARE" else h_rng.choice(P["toits_port"])
            long_u = dl >= dp
            L, l = (dl, dp) if long_u else (dp, dl)
            Q = (lambda u, v: R(u, v)) if long_u else (lambda u, v: R(v, u))
            prisme(mur, coins, 0.0, h, teinte)
            faite = h + min(6.0, l * 0.35)
            for signe in (-1, 1):
                A, Bb = Q(-L, signe * l), Q(L, signe * l)
                C, Dd = Q(L, 0), Q(-L, 0)
                face(teinte, [(A[0], A[1], h + 0.05), (Bb[0], Bb[1], h + 0.05), (C[0], C[1], faite), (Dd[0], Dd[1], faite)], 0.6)
            ruban("#D8DEE2" if pal != "nuit" else "#8A93AE", [Q(-L * 0.9, 0), Q(0, 0), Q(L * 0.9, 0)], 1.1, faite + 0.2, 0.4, bouts=False)
        elif plat:
            teinte = BLEU_POLICE if police else OR_BUTIN if butin else h_rng.choice(P["toits_mod"])
            prisme(mur, coins, 0.0, h, mur)
            polygone(teinte, [R(-dl + 1.1, -dp + 1.1), R(dl - 1.1, -dp + 1.1), R(dl - 1.1, dp - 1.1), R(-dl + 1.1, dp - 1.1)], h + 0.06)
            for _ in range(h_rng.randint(1, 4)):
                if min(dl, dp) > 4.0:
                    u, v = h_rng.uniform(-dl + 3, dl - 3), h_rng.uniform(-dp + 3, dp - 3)
                    prisme("#E4E2DC" if pal != "nuit" else "#69718C", [R(u - 1.4, v - 1.1), R(u + 1.4, v - 1.1), R(u + 1.4, v + 1.1), R(u - 1.4, v + 1.1)], h, h + 1.6)
        else:                                                                    # toit à quatre pentes
            teinte = OR_BUTIN if butin else h_rng.choice(P["toits"])
            prisme(mur, coins, 0.0, h, teinte)
            long_u = dl >= dp
            L, l = (dl, dp) if long_u else (dp, dl)
            Q = (lambda u, v: R(u, v)) if long_u else (lambda u, v: R(v, u))
            faite, r = h + min(5.5, l * 0.6), max(0.0, L - l)
            K = [Q(-L, -l), Q(L, -l), Q(L, l), Q(-L, l)]
            F0, F1 = Q(-r, 0), Q(r, 0)
            z = h + 0.05
            face(teinte, [(*K[0], z), (*K[1], z), (*F1, faite), (*F0, faite)])
            face(teinte, [(*K[2], z), (*K[3], z), (*F0, faite), (*F1, faite)])
            face(teinte, [(*K[1], z), (*K[2], z), (*F1, faite)])
            face(teinte, [(*K[3], z), (*K[0], z), (*F0, faite)])
            if l > 3.5:
                for _ in range(h_rng.randint(0, 2)):
                    u = h_rng.uniform(-r, r) if r > 1 else 0.0
                    prisme("#8E7B6E" if pal != "nuit" else "#3A3450", [Q(u - 0.8, -0.8), Q(u + 0.8, -0.8), Q(u + 0.8, 0.8), Q(u - 0.8, 0.8)], h, faite + 1.4)

    # ----- la cathédrale de la colline, en croix, sur son parvis (même repère que l'ancienne carte)
    ca, sa = math.cos(math.radians(121.5)), math.sin(math.radians(121.5))

    def E(a, b):
        return B((175.0 + ca * a - sa * b, -575.0 + sa * a + ca * b))

    polygone(P["trottoir"], [E(-62, -36), E(82, -36), E(82, 36), E(-62, 36)], 2.6)
    for a0, a1, b0, b1, h, f in ((-44, 33, -11, 11, 22, 8), (-17, -6, -22, 22, 22, 7), (21, 33, -17, 17, 18, 5), (33, 44, -8, 8, 15, 4), (-52, -40, -17, -7, 36, 9), (-52, -40, 7, 17, 36, 9)):
        prisme("#D9D0BC", [E(a0, b0), E(a1, b0), E(a1, b1), E(a0, b1)], 2.6, h)
        ardoise = OR_BUTIN if h > 30 else ("#6F7686" if pal != "nuit" else "#565E7C")
        ma, mb = (a0 + a1) / 2, (b0 + b1) / 2
        if a1 - a0 >= b1 - b0:
            F0, F1 = E(a0, mb), E(a1, mb)
            face(ardoise, [(*E(a0, b0), h + .1), (*E(a1, b0), h + .1), (*F1, h + f), (*F0, h + f)])
            face(ardoise, [(*E(a1, b1), h + .1), (*E(a0, b1), h + .1), (*F0, h + f), (*F1, h + f)])
        else:
            F0, F1 = E(ma, b0), E(ma, b1)
            face(ardoise, [(*E(a0, b0), h + .1), (*E(a0, b1), h + .1), (*F1, h + f), (*F0, h + f)])
            face(ardoise, [(*E(a1, b1), h + .1), (*E(a1, b0), h + .1), (*F0, h + f), (*F1, h + f)])
    for a in range(-64, 90, 6):
        for b in range(-38, 40, 6):
            occ.disque(E(a, b), 3.0)

    # ----- la voie du train (ballast et deux rails ; les tunnels ne se voient pas)
    voie = {}
    for p in lire_csv("Train_Voie.csv"):
        voie.setdefault(p["ligne"], []).append(p)
    for ligne in voie.values():
        morceau = []
        for p in ligne + [dict(genre="TUNNEL", x_m="0", y_m="0", z_m="0")]:
            if p["genre"] != "TUNNEL":
                morceau.append(((float(p["y_m"]), float(p["x_m"])), max(2.8, float(p["z_m"]) + 2.6)))
            elif len(morceau) > 1:
                axe, z = [m[0] for m in morceau], [m[1] for m in morceau]
                ruban(P["ballast"], axe, 2.8, z, bouts=False)
                g, d = bords(axe, 1.1)
                for rail in (g, d):
                    ruban(P["rail"], rail, 0.35, [h + 0.4 for h in z], 0.5, bouts=False)
                occ.ligne(axe, 6.0)
                morceau = []
            else:
                morceau = []

    # ----- bateaux, conteneurs, parasols
    for m in lire_csv("Marine_VilleNeuve.csv"):
        c, a = B((float(m["x_m"]), float(m["y_m"]))), math.radians(float(m["lacet_deg"]))
        e = float(m["echelle"]) * (2.2 if "VOILIER" in m["type"] else 2.6)
        avant, droite = (math.sin(a), math.cos(a)), (math.cos(a), -math.sin(a))

        def Q(u, v, c=c, avant=avant, droite=droite, e=e):
            return (c[0] + (avant[0] * u + droite[0] * v) * e, c[1] + (avant[1] * u + droite[1] * v) * e)

        prisme("#E8E6E0", [Q(-4, -1.4), Q(2, -1.5), Q(5, 0), Q(2, 1.5), Q(-4, 1.4)], 0.4, 2.2)
        face("#FBFAF6", [(*Q(2.5, 0), 3.0), (*Q(-2.5, 0.2), 3.0), (*Q(-0.5, 0.1), 11.0)])
        ruban("#BFE0E8", [Q(-11, 0), Q(-7, 0), Q(-4, 0)], 1.1, 0.5, 0.3, bouts=False)
    couleurs_c = ["#B5523B", "#3E6E8E", "#C9A23F", "#5C8A5A", "#8E8F92"]
    for o in lire_csv("Mobilier_VilleNeuve.csv"):
        t = o["type"]
        if t == "CONTENEUR" or t.startswith("PARASOL") or t in ("TRANSAT", "ABRIBUS"):
            c, a = B((float(o["x_m"]), float(o["y_m"]))), math.radians(float(o["lacet_deg"]))
            h_rng = random.Random(graine(o["Name"]))
            if t == "CONTENEUR":
                ux, uy = math.sin(a) * 3.2, math.cos(a) * 3.2
                vx, vy = math.cos(a) * 1.5, -math.sin(a) * 1.5
                prisme(h_rng.choice(couleurs_c), [(c[0] + ux * s + vx * q, c[1] + uy * s + vy * q) for s, q in ((-1, -1), (1, -1), (1, 1), (-1, 1))], 1.0, 4.0)
            elif t.startswith("PARASOL"):
                polygone(h_rng.choice(["#D9634A", "#E8E2D2", "#3F86A8"]), [(c[0] + 2.0 * math.cos(k * math.pi / 4), c[1] + 2.0 * math.sin(k * math.pi / 4)) for k in range(8)], 2.6)

    # ----- les arbres : trois formes posées en copies
    def modele(nom, teinte, formes):
        v, f = [], []
        for (cx, cy, cz, r, hh, subd) in formes:
            n0 = len(v)
            if subd:
                ico = _icosphere()
                v.extend([(cx + x * r, cy + y * r, cz + z * hh) for x, y, z in ico[0]])
                f.extend([tuple(n0 + i for i in t) for t in ico[1]])
            else:
                for k in range(9):
                    v.append((cx + r * math.cos(k * 2 * math.pi / 9), cy + r * math.sin(k * 2 * math.pi / 9), cz))
                v.append((cx, cy, cz + hh))
                f.extend([(n0 + k, n0 + (k + 1) % 9, n0 + 9) for k in range(9)])
        me = bpy.data.meshes.new(nom)
        me.from_pydata(v, [], f)
        me.materials.append(matiere(teinte))
        return me

    feuillus = [modele("f%d" % i, c, [(0, 0, 4.2, 3.4, 3.0, True), (1.8, 1.0, 4.8, 2.2, 2.0, True), (-1.5, -1.2, 3.8, 2.1, 1.8, True)]) for i, c in enumerate(P["arbres"])]
    sapins = [modele("s%d" % i, c, [(0, 0, 1.0, 2.9, 6.5, False), (0, 0, 4.0, 2.0, 5.0, False)]) for i, c in enumerate(P["sapins"])]
    compte = [0]

    def planter(me, p, z, e):
        o = bpy.data.objects.new("a", me)
        o.location = (p[0], p[1], z)
        o.scale = (e, e, e)
        o.rotation_euler.z = rng.uniform(0, 6.28)
        bpy.context.scene.collection.objects.link(o)
        compte[0] += 1

    def semer(poly, pas_m, prob, echelle, z):
        xs, ys = [p[0] for p in poly], [p[1] for p in poly]
        y = min(ys)
        while y < max(ys):
            x = min(xs)
            while x < max(xs):
                p = (x + rng.uniform(-pas_m, pas_m) * 0.4, y + rng.uniform(-pas_m, pas_m) * 0.4)
                if dedans(p, poly) and occ.libre(p, 2.5) and noise.noise(Vector((p[0] / 45.0, p[1] / 45.0, 3.0))) > prob:
                    planter(rng.choice(feuillus), p, z, rng.uniform(*echelle))
                x += pas_m
            y += pas_m

    for q, poly in quartiers:
        if q["type"] == "PARC":
            semer(poly, 10.0, -0.12, (0.9, 1.35), 0.2)
        elif q["type"] in ("RESIDENTIEL", "CENTRE"):
            semer(poly, 11.0, -0.08, (0.6, 0.95), 0.2)
        elif q["type"] == "PLAGE":
            semer(poly, 22.0, 0.15, (0.6, 0.9), 0.2)
    y = y0
    while y < y1:
        x = x0
        while x < x1:
            p = (x + rng.uniform(-6, 6), y + rng.uniform(-6, 6))
            if not dedans(p, contour) and not en_mer(p) and occ.libre(p, 3.0):
                h = hauteur(p)
                if h < 70 and noise.noise(Vector((p[0] / 120.0, p[1] / 120.0, 11.0))) > -0.34 + h / 130.0:
                    planter(rng.choice(sapins if h > 14 else feuillus), p, max(0.0, h - 1.5), rng.uniform(0.9, 1.5))
            x += 11.0
        y += 11.0

    for (teinte, rug), (v, f) in _sacs.items():
        me = bpy.data.meshes.new(teinte)
        me.from_pydata(v, [], f)
        me.materials.append(matiere(teinte, rug))
        bpy.context.scene.collection.objects.link(bpy.data.objects.new(teinte, me))
    print("CARTE3D arbres=%d couleurs=%d" % (compte[0], len(_sacs)))
    return (x0 + cote / 2, y0 + cote / 2, cote)


def terrain(P, H, N, x0, y0, pas):
    paliers = [(0.0, P["campagne"]), (10.0, P["herbe2"]), (30.0, P["campagne"]), (50.0, P["roche"]), (95.0, P["sommet"])]

    def teinte(h):
        for (ha, ca), (hb, cb) in zip(paliers, paliers[1:]):
            if h <= hb:
                t = max(0.0, (h - ha) / (hb - ha))
                a, b = lineaire(ca), lineaire(cb)
                return tuple(a[k] + (b[k] - a[k]) * t for k in range(3)) + (1.0,)
        return lineaire(paliers[-1][1])

    sommets, faces, couleurs = [], [], []
    for j in range(N + 1):
        for i in range(N + 1):
            x, y, h = x0 + i * pas, y0 + j * pas, H[j][i]
            sommets.append((x, y, h - 0.6))
            grain = noise.noise(Vector((x / 70.0, y / 70.0, 5.0)))
            couleurs.append(teinte(h + 9.0 * grain if h > 0.5 else max(0.0, 8.0 * grain)))
    for j in range(N):
        for i in range(N):
            a = j * (N + 1) + i
            faces.append((a, a + 1, a + N + 2, a + N + 1))
    me = bpy.data.meshes.new("terrain")
    me.from_pydata(sommets, [], faces)
    attribut = me.color_attributes.new("teinte", "FLOAT_COLOR", "POINT")
    for i, c in enumerate(couleurs):
        attribut.data[i].color = c
    for p in me.polygons:
        p.use_smooth = True
    m = bpy.data.materials.new("terrain")
    m.use_nodes = True
    noeuds = m.node_tree.nodes
    bsdf = noeuds["Principled BSDF"]
    bsdf.inputs["Roughness"].default_value = 0.95
    bsdf.inputs["Specular IOR Level"].default_value = 0.1
    lu = noeuds.new("ShaderNodeAttribute")
    lu.attribute_name = "teinte"
    m.node_tree.links.new(lu.outputs["Color"], bsdf.inputs["Base Color"])
    me.materials.append(m)
    bpy.context.scene.collection.objects.link(bpy.data.objects.new("terrain", me))


_ico = []


def _icosphere():
    if not _ico:
        import bmesh
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=2, radius=1.0)
        bm.verts.ensure_lookup_table()
        _ico.append(([tuple(v.co) for v in bm.verts], [tuple(v.index for v in f.verts) for f in bm.faces]))
        bm.free()
    return _ico[0]


def photographier(pal, centre_x, centre_y, cote, taille, sortie):
    P = PALETTES[pal]
    sc = bpy.context.scene
    cam = bpy.data.cameras.new("cam")
    cam.type = "ORTHO"
    cam.ortho_scale = cote
    cam.clip_end = 6000.0
    co = bpy.data.objects.new("cam", cam)
    co.location = (centre_x, centre_y, 2000.0)
    sc.collection.objects.link(co)
    sc.camera = co
    sol = bpy.data.lights.new("soleil", "SUN")
    sol.energy = P["force_soleil"]
    sol.color = P["soleil"]
    sol.angle = math.radians(6.0)
    so = bpy.data.objects.new("soleil", sol)
    so.rotation_euler = (math.radians(-46.0), 0.0, math.radians(48.0))     # soleil au nord-ouest : ombres vers le sud-est
    sc.collection.objects.link(so)
    monde = bpy.data.worlds.new("ciel")
    sc.world = monde
    monde.use_nodes = True
    fond = monde.node_tree.nodes["Background"]
    fond.inputs["Color"].default_value = (*P["ciel"], 1.0)
    fond.inputs["Strength"].default_value = P["force_ciel"]
    sc.render.engine = "CYCLES"
    prefs = bpy.context.preferences.addons["cycles"].preferences
    for genre in ("OPTIX", "CUDA"):
        try:
            prefs.compute_device_type = genre
            prefs.get_devices()
            for d in prefs.devices:
                d.use = d.type != "CPU"
            sc.cycles.device = "GPU"
            break
        except TypeError:
            continue
    sc.cycles.samples = 40
    sc.cycles.use_denoising = True
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x = sc.render.resolution_y = taille
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGB"
    sc.render.filepath = sortie
    bpy.ops.render.render(write_still=True)
    print("CARTE3D FINI %s" % sortie)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    pal = args[0] if args else "jour"
    taille = int(args[1]) if len(args) > 1 else 4096
    sortie = args[2] if len(args) > 2 else os.path.join(RACINE, "Saved", "Claude", "DA10", "carte", "carte_ville_3d.png")
    os.makedirs(os.path.dirname(sortie), exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    cx, cy, cote = construire(pal)
    photographier(pal, cx, cy, cote, taille, sortie)


if __name__ == "__main__":
    main()
