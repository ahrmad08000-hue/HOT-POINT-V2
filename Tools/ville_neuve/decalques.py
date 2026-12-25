"""S9 decor-ville (11/11) : décalques du pack City Streets (fissures, reprises d'enrobé, taches, saleté du caniveau, chaussée abîmée,
tags) posés sur la chaussée et au pied des façades, d'après Data/VilleNeuve/Decalques.csv. Python pur : construire.py (Unreal)
pose une composante « decal » par décalque ; les essais (test_decalques.py) tournent sans Unreal.

Repères : GTA V et Watch Dogs 2 (chaussée usée, rustines, tags dans les quartiers populaires) ; juges du tour 4 : « sol usé » (+0,80) ;
images d'ambiance du créateur (graffitis de la Cité Nord). Tirages fixes (graine 1114) : la même carte à chaque construction.
"""
import csv
import math
import os
import random

import formes as F
import plan as P

FICHIER = os.path.join(P.DATA, "Decalques.csv")
BATIMENTS = os.path.join(P.DATA, "Batiments_VilleNeuve.csv")
ROUTES = {"RUE", "PETITE_RUE", "AVENUE", "BOULEVARD", "QUAI_HAUT", "RUELLE", "ROUTE", "LACET", "GIRATOIRE"}
DEMI_EPAISSEUR_SOL_M = 0.15      # le décalque touche la chaussée (± 3 cm au relevé), pas les voitures qui passent
DEMI_EPAISSEUR_MUR_M = 0.25
HAUT_TAG_M = 1.35                # centre d'un tag : à hauteur d'homme


def lire(chemin=FICHIER):
    familles = []
    with open(chemin, newline="", encoding="utf-8") as f:
        for l in csv.DictReader(f):
            if not l.get("Name"):
                continue
            familles.append(dict(nom=l["Name"], materiaux=[m for m in l["materiaux"].split("|") if m],
                                 longueur=float(l["longueur_m"]), largeur=float(l["largeur_m"]), ou=l["ou"],
                                 pas=float(l["pas_m"] or 0), part=float(l["part"] or 1),
                                 quartiers={q for q in (l.get("quartiers") or "").split("|") if q}))
    return familles


def _quartier(plan, p):
    q = next((qq for qq in plan.quartiers if P.dans_polygone(p, qq["poly"])), None)
    return q["type"] if q else None


def _lots_temoin(batiments):
    """Les lots qui bordent la rue témoin (consigne §22) : leurs murs sont ceux des maisons de pierre de S19."""
    import sys
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "facades"))
    try:
        import rue_carte as RC
    except ImportError:
        return set()
    axe = RC.troncon(RC.RUE)
    if not axe:
        return set()
    with open(batiments, encoding="utf-8") as f:
        return {b["Name"] for b in csv.DictReader(f) if RC.borde(b, axe)}


def placer(plan, familles, batiments=BATIMENTS):
    """[(famille, matériau, x, y, z, lacet, longueur, largeur, genre)] ; genre « sol » (lacet : sens de la longueur) ou « mur »
    (lacet : la normale du mur, vers la rue)."""
    rng = random.Random(1114)
    zones = F.zones_carrefours(plan, 0.0, 12.0)
    temoin = _lots_temoin(batiments)
    sortie = []
    for fam in familles:
        if fam["ou"] in ("chaussee", "bord"):
            for t in plan.troncons:
                if t.niveau not in ("SOL", "PONT") or t.type.nom not in ROUTES:
                    continue
                s = P.longueurs(t.points)
                k = rng.uniform(0.0, fam["pas"])
                while k < s[-1]:
                    p = F._point_a(t.points, s, k)
                    q_ = F._point_a(t.points, s, min(s[-1], k + 1.0))
                    k += fam["pas"] * rng.uniform(0.7, 1.3)
                    if rng.random() > fam["part"] or any(P.dist(p, c) < r for c, r in zones):
                        continue
                    if fam["quartiers"] and _quartier(plan, p) not in fam["quartiers"]:
                        continue
                    ux, uy = q_[0] - p[0], q_[1] - p[1]
                    n = math.hypot(ux, uy) or 1.0
                    ux, uy = ux / n, uy / n
                    cap = math.degrees(math.atan2(uy, ux))
                    demi = t.type.chaussee / 2
                    if fam["ou"] == "bord":
                        cote = rng.choice((1, -1))
                        d = cote * (demi - fam["largeur"] / 2 - 0.05)
                        lacet = cap
                    else:
                        d = rng.uniform(-0.42, 0.42) * t.type.chaussee
                        lacet = cap + rng.uniform(-25.0, 25.0) if fam["nom"] != "FISSURE" else rng.uniform(0.0, 360.0)
                    x, y = p[0] + uy * d, p[1] - ux * d
                    z = t.z_au_point(p, plan.relief)
                    sortie.append((fam["nom"], rng.choice(fam["materiaux"]), x, y, z, lacet, fam["longueur"], fam["largeur"], "sol"))
        elif fam["ou"] == "mur":
            with open(batiments, newline="", encoding="utf-8") as f:
                bats = [b for b in csv.DictReader(f) if b.get("quartier") in fam["quartiers"]]
            bats = [b for b in bats if b["Name"] not in temoin]   # 13/11 soir : maisons de pierre de S19 (rue témoin)
            for b in bats:
                cx, cy = float(b["x_m"]), float(b["y_m"])
                a = math.radians(float(b["lacet_deg"]))
                u, v = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
                L, Pr = float(b["longueur_m"]), float(b["profondeur_m"])
                px, py = float(b["porte_x_m"]), float(b["porte_y_m"])
                du = (px - cx) * u[0] + (py - cy) * u[1]
                dv = (px - cx) * v[0] + (py - cy) * v[1]
                if abs(du) / (L / 2) > abs(dv) / (Pr / 2):
                    nrm, le_long, cote, demi = ((u[0] * math.copysign(1, du), u[1] * math.copysign(1, du)), v, Pr, L / 2)
                else:
                    nrm, le_long, cote, demi = ((v[0] * math.copysign(1, dv), v[1] * math.copysign(1, dv)), u, L, Pr / 2)
                # le mur de la porte : son milieu ; les tags à plus de 2,5 m de la porte et des coins
                mx, my = cx + nrm[0] * demi, cy + nrm[1] * demi
                porte = (px - mx) * le_long[0] + (py - my) * le_long[1]
                nb = int(fam["part"]) + (1 if rng.random() < fam["part"] - int(fam["part"]) else 0)
                for _ in range(nb):
                    for _essai in range(6):
                        o = rng.uniform(-cote / 2 + 2.0, cote / 2 - 2.0) if cote > 4.5 else None
                        if o is not None and abs(o - porte) > 2.5:
                            break
                    else:
                        continue
                    if o is None:
                        continue
                    x, y = mx + le_long[0] * o + nrm[0] * 0.02, my + le_long[1] * o + nrm[1] * 0.02
                    z = float(b["z_m"]) + HAUT_TAG_M + rng.uniform(-0.15, 0.25)
                    sortie.append((fam["nom"], rng.choice(fam["materiaux"]), x, y, z, math.degrees(math.atan2(nrm[1], nrm[0])),
                                   fam["longueur"] * rng.uniform(0.8, 1.2), fam["largeur"], "mur"))
    return sortie
