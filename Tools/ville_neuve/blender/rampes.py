"""Les rampes de cascade (étape 1 de PROCEDURE.md, 12/11 ; GAME_DESIGN §17 : « rampes de cascade à des endroits stratégiques
pour les poursuites »). Fiche TASKS/TM3-ville-neuve.md, section « Étape 1 ».

Tableau Data/VilleNeuve/Rampes.csv, une ligne par rampe : Name, x_m, y_m (le pied de la rampe, au sol), lacet_deg (le sens du
saut, lacet d'Unreal : 0 = nord, 90 = est), longueur_m, largeur_m, hauteur_m (la lèvre), envol_m (couloir gardé libre après la
lèvre : ni arbre, ni mobilier, ni objet de plage), notes.

Une rampe est un coin de béton posé sur le sol (même couche que les ouvrages : solide dans Unreal), dessus en asphalte. Le pied
et le couloir sont réservés comme un lieu (formes.Boite ajoutée à batiments.DERNIER["lieux"]) : la végétation, le mobilier et la
plage les évitent. Chaque rampe donne un repère RAMPE_CASCADE (Reperes_VilleNeuve.csv) pour les autres sessions (circulation,
police IA : la rampe n'est pas sur une voie).
"""
import csv
import math
import os

import numpy as np

import commun as C
import formes as F
import plan as P
import sol as S

TABLE = os.path.join(P.DATA, "Rampes.csv")
MARGE_ROUTE_M = 3.0        # entre le couloir et le bord d'une chaussée
ENFONCE_M = 0.3            # le coin descend sous le sol (aucun jour sous le pied sur un sol en pente)


def lire():
    if not os.path.exists(TABLE):
        return []
    with open(TABLE, newline="", encoding="utf-8") as f:
        return [{k.strip(): (v or "").strip() for k, v in l.items()} for l in csv.DictReader(f)]


def z_sol(r, loc, p):
    """Hauteur du sol de la maquette sous p (triangle du sol, interpolé) ; relief du plan si p est hors du sol."""
    k = loc.triangle(p)
    if k is None:
        return None
    a, b, c = r["tris"][k]
    g = r["sol_g"][k]
    if g is None:
        return None
    A, B, C_ = r["xy"][a], r["xy"][b], r["xy"][c]
    det = (B[1] - C_[1]) * (A[0] - C_[0]) + (C_[0] - B[0]) * (A[1] - C_[1])
    if abs(det) < 1e-12:
        return float(r["H"][g, a])
    l1 = ((B[1] - C_[1]) * (p[0] - C_[0]) + (C_[0] - B[0]) * (p[1] - C_[1])) / det
    l2 = ((C_[1] - A[1]) * (p[0] - C_[0]) + (A[0] - C_[0]) * (p[1] - C_[1])) / det
    return float(l1 * r["H"][g, a] + l2 * r["H"][g, b] + (1 - l1 - l2) * r["H"][g, c])


def boite(l):
    """La boîte réservée : le pied, la rampe et le couloir d'envol."""
    x, y, lacet = float(l["x_m"]), float(l["y_m"]), float(l["lacet_deg"])
    L, W, envol = float(l["longueur_m"]), float(l["largeur_m"]), float(l["envol_m"])
    u = (math.cos(math.radians(lacet)), math.sin(math.radians(lacet)))
    total = L + envol
    return F.Boite(x + u[0] * total / 2, y + u[1] * total / 2, lacet, total + 4.0, W + 4.0, 0.0)


def controler(plan, lignes, lieux):
    """Erreurs de pose : hors de la zone de jeu, sur une route, sur l'eau, sur un lieu."""
    erreurs = []
    for l in lignes:
        b = boite(l)
        for q in F._coins(b) + [(b.x, b.y)]:
            if not P.dans_polygone(q, P.CONTOUR):
                erreurs.append(f"{l['Name']} : hors de la zone de jeu en ({q[0]:.0f}, {q[1]:.0f})")
            if plan.relief.dans_mer(q) or plan.fleuve.distance(q) < plan.fleuve.demi_lit(plan.fleuve.proche(q)[1]):
                erreurs.append(f"{l['Name']} : sur l'eau en ({q[0]:.0f}, {q[1]:.0f})")
        coins = F._coins(b)
        for t in plan.troncons:
            for a_, b_ in zip(t.points, t.points[1:]):
                d = min(P.distance_segment(q, a_, b_)[0] for q in coins + [(b.x, b.y)])
                if d < t.type.largeur / 2 + MARGE_ROUTE_M or _coupe(coins, a_, b_):
                    erreurs.append(f"{l['Name']} : trop près de {t.nom}")
                    break
            else:
                continue
            break
        for nom, bl in lieux:
            if F.se_chevauchent(b, bl, 2.0):
                erreurs.append(f"{l['Name']} : sur le lieu {nom}")
    return erreurs


def _coupe(coins, a, b):
    for p, q in zip(coins, coins[1:] + coins[:1]):
        if P.croisement(p, q, a, b):
            return True
    return False


def _face(m, pts, dehors, matiere):
    """Une face, tournée vers `dehors` (vecteur x, y, z du plan)."""
    a, b, c = (np.array(p, dtype=float) for p in pts[:3])
    n = np.cross(b - a, c - a)
    if float(np.dot(n, dehors)) < 0:
        pts = list(reversed(pts))
    m.face(pts, matiere)


def construire(plan, r, morceau, lieux_boites):
    """Pose les rampes dans `morceau` (couche des ouvrages) ; rend (boîtes réservées, repères, bilan)."""
    lignes = lire()
    erreurs = controler(plan, lignes, [(f"n° {k}", bl) for k, bl in enumerate(lieux_boites)])
    if erreurs:
        raise RuntimeError("rampes de cascade mal posées : " + " ; ".join(erreurs))
    loc = S.Localisateur(r)
    boites, reperes, poses = [], [], 0
    for l in lignes:
        x, y, lacet = float(l["x_m"]), float(l["y_m"]), float(l["lacet_deg"])
        L, W, H = float(l["longueur_m"]), float(l["largeur_m"]), float(l["hauteur_m"])
        u = np.array([math.cos(math.radians(lacet)), math.sin(math.radians(lacet))])
        v = np.array([-u[1], u[0]])
        pied = np.array([x, y])
        levre = pied + u * L
        coins_xy = {"pg": pied + v * W / 2, "pd": pied - v * W / 2, "lg": levre + v * W / 2, "ld": levre - v * W / 2}
        zs = {k: z_sol(r, loc, tuple(p)) for k, p in coins_xy.items()}
        if any(z is None for z in zs.values()):
            raise RuntimeError(f"rampe {l['Name']} : hors du sol de la maquette")
        z0 = max(zs["pg"], zs["pd"])                       # le pied à fleur du sol le plus haut (aucune marche à l'entrée)
        zl = z0 + H
        bas = {k: zs[k] - ENFONCE_M for k in zs}
        P3 = lambda k, z: (float(coins_xy[k][0]), float(coins_xy[k][1]), float(z))   # noqa: E731
        # dessus (asphalte), du pied à la lèvre
        _face(morceau, [P3("pd", z0), P3("ld", zl), P3("lg", zl), P3("pg", z0)], (0.0, 0.0, 1.0), "VN_Asphalte")
        # côtés et dos (béton)
        _face(morceau, [P3("pg", bas["pg"]), P3("pg", z0), P3("lg", zl), P3("lg", bas["lg"])], (float(v[0]), float(v[1]), 0.0),
              "VN_Bordure")
        _face(morceau, [P3("pd", bas["pd"]), P3("ld", bas["ld"]), P3("ld", zl), P3("pd", z0)], (float(-v[0]), float(-v[1]), 0.0),
              "VN_Bordure")
        _face(morceau, [P3("lg", bas["lg"]), P3("lg", zl), P3("ld", zl), P3("ld", bas["ld"])], (float(u[0]), float(u[1]), 0.0),
              "VN_Bordure")
        b = boite(l)
        boites.append(b)
        reperes.append((l["Name"], "RAMPE_CASCADE", x, y, z0, lacet,
                        f"pied de la rampe ; lèvre à {L:.0f} m, {H:.1f} m de haut ({math.degrees(math.atan2(H, L)):.0f}°), "
                        f"{W:.0f} m de large ; couloir d'envol {float(l['envol_m']):.0f} m ; {l.get('notes', '')}".strip(" ;")))
        poses += 1
    C.note(f"rampes de cascade : {poses}")
    return boites, reperes, {"rampes": poses}
