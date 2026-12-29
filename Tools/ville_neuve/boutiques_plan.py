"""DA2 (28/12, demande du créateur) : les boutiques des Halles, avec de vraies pièces derrière les vitrines.

Une boutique = 2 à 4 travées d'une même façade. 60 % sont ouvertes (porte, vendeur, caisse) ; les autres ont aussi une pièce
profonde, porte fermée. Une travée seule est un hall d'immeuble, sans enseigne.

Lit Saved/Claude/TM3/blender/moderne.json (les pièces des immeubles) et moderne_emprises.json ; écrit
  - boutiques.json à côté (les pièces, pour marche.py et boutiques_donnees.py) ;
  - moderne.json : la porte ouverte des boutiques exploitables, sans vitre à cet endroit, sans l'ancienne coque de 2 m.
L'état d'origine est gardé dans moderne_brut.json : relançable.

  python -I -B -X utf8 Tools/ville_neuve/boutiques_plan.py
"""
import json
import math
import random
import sys
from pathlib import Path

RACINE = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(RACINE / "Tools" / "ville_neuve"))
import fournil as F                                                    # noqa: E402
import moderne as M                                                    # noqa: E402
import plan as P                                                       # noqa: E402

B = RACINE / "Saved" / "Claude" / "TM3" / "blender"
PART_OUVERTE = 0.60
PROFONDEUR = 6.0
PORTE = "M_RDC_Porte_Boutique"
METIERS = ("BOULANGERIE", "PHARMACIE", "TABAC PRESSE", "CAFÉ", "BOUCHERIE", "FLEURISTE", "LIBRAIRIE", "ÉPICERIE", "COIFFEUR",
           "FROMAGERIE", "CORDONNERIE", "OPTIQUE", "PRIMEURS", "BAZAR", "PÂTISSERIE", "LAVERIE", "QUINCAILLERIE",
           "POISSONNERIE", "MERCERIE", "BISTROT", "TRAITEUR", "PAPETERIE")
COUPES = {5: (2, 3), 6: (3, 3), 7: (3, 4), 8: (4, 4), 9: (3, 3, 3)}


def brut():
    """Les pièces telles que les immeubles les sortent (avant les boutiques)."""
    courant = json.loads((B / "moderne.json").read_text(encoding="utf-8"))
    if any(e[0] == "RDC_Coque" for e in courant):                     # sorti de neuf par maquette.py
        (B / "moderne_brut.json").write_text(json.dumps(courant, ensure_ascii=False), encoding="utf-8")
        return courant
    return json.loads((B / "moderne_brut.json").read_text(encoding="utf-8"))


def rayon(p, d, emprise):
    """(distance, numéro de l'arête) : la prochaine arête de l'emprise depuis le point p dans le sens d."""
    best = (99.0, -1)
    for i, (a, b) in enumerate(zip(emprise, emprise[1:] + emprise[:1])):
        ex, ey = b[0] - a[0], b[1] - a[1]
        den = d[0] * ey - d[1] * ex
        if abs(den) < 1e-6:
            continue
        t = ((a[0] - p[0]) * ey - (a[1] - p[1]) * ex) / den
        v = ((a[0] - p[0]) * d[1] - (a[1] - p[1]) * d[0]) / den
        if t > 0.5 and -1e-6 <= v <= 1 + 1e-6:
            best = min(best, (t, i))
    return best


def main():
    pieces = brut()
    emprises = [[tuple(p) for p in c] for c in json.loads((B / "moderne_emprises.json").read_text(encoding="utf-8"))]

    # les travées à vitrine, rangées par façade
    faces = {}
    for i, e in enumerate(pieces):
        if e[0] != "M_RDC_Vitrine":
            continue
        a = math.radians(e[2])
        u, n = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
        x, y, z = (c / 100 for c in e[1])
        cle = (round(e[2], 0), round(x * n[0] + y * n[1], 1), round(z, 1))
        faces.setdefault(cle, []).append(dict(i=i, s=x * u[0] + y * u[1], x=x, y=y, z=z, l=3.0 * e[3][0], u=u, n=n))
    suites = []
    for _, travees in sorted(faces.items()):
        travees.sort(key=lambda t: t["s"])
        suite = [travees[0]]
        for t in travees[1:]:
            if t["s"] - (suite[-1]["s"] + suite[-1]["l"]) > 0.3:
                suites.append(suite)
                suite = []
            suite.append(t)
        suites.append(suite)

    boutiques, halls = [], []
    for suite in suites:
        if len(suite) == 1:
            halls.append(suite)
            continue
        k = 0
        for n in COUPES.get(len(suite), (len(suite),)):
            boutiques.append(suite[k:k + n])
            k += n
        boutiques.extend([suite[k:]] if len(suite) - k >= 2 else [])

    def decrire(travees):
        t0, t1 = travees[0], travees[-1]
        u, n = t0["u"], t0["n"]
        p0 = (t0["x"], t0["y"])
        p1 = (t1["x"] + u[0] * t1["l"], t1["y"] + u[1] * t1["l"])
        milieu = ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2)
        dedans = (milieu[0] - n[0] * 0.5, milieu[1] - n[1] * 0.5)
        emprise = next((c for c in emprises if P.dans_polygone(dedans, c)), None)
        if emprise is None:
            return None
        d = (-n[0], -n[1])
        libre = min(rayon((p0[0] + u[0] * f * math.dist(p0, p1) - n[0] * 0.05, p0[1] + u[1] * f * math.dist(p0, p1) - n[1] * 0.05),
                          d, emprise)[0] for f in (0.08, 0.5, 0.92))
        return dict(p0=p0, p1=p1, n=n, u=u, z=t0["z"], emprise=emprise, libre=libre,
                    travees=[dict(i=t["i"], x=t["x"], y=t["y"], l=t["l"]) for t in travees])

    def piece(b, prof):
        """Le fond d'une pièce de cette profondeur : projeté sur le mur intérieur, borné par ses coins (aux angles : la
        bissectrice, les pièces ne se croisent pas). Rend (q0, q1, rectangle utile pour les meubles)."""
        p0, p1, n, u, emprise = b["p0"], b["p1"], b["n"], b["u"], b["emprise"]
        milieu = ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2)
        arete = min(range(len(emprise)), key=lambda i: P.distance_segment(milieu, emprise[i], emprise[(i + 1) % len(emprise)])[0])
        A, C = emprise[arete], emprise[(arete + 1) % len(emprise)]
        dedans = M.retrait(emprise, [prof] * len(emprise))
        sens = P.dist(A, C) or 1.0
        v = ((C[0] - A[0]) / sens, (C[1] - A[1]) / sens)

        def fond(p):
            s = (p[0] - A[0]) * v[0] + (p[1] - A[1]) * v[1]
            if dedans is None:
                return (p[0] - n[0] * prof, p[1] - n[1] * prof)
            q0, q1 = dedans[arete], dedans[(arete + 1) % len(dedans)]
            s0 = (q0[0] - A[0]) * v[0] + (q0[1] - A[1]) * v[1]
            s1 = (q1[0] - A[0]) * v[0] + (q1[1] - A[1]) * v[1]
            if s < 0.6:
                return q0
            if sens - s < 0.6:
                return q1
            s = min(max(s, s0), s1)
            return (A[0] + v[0] * s - n[0] * prof, A[1] + v[1] * s - n[1] * prof)

        q0, q1 = fond(p0), fond(p1)
        abscisse = lambda p: (p[0] - p0[0]) * u[0] + (p[1] - p0[1]) * u[1]
        melange = lambda a, c: a + (c - a) * 0.7                        # la largeur à l'endroit du comptoir
        g = max(0.0, melange(0.0, abscisse(q0)))
        d = min(abscisse(p1), melange(abscisse(p1), abscisse(q1)))
        return q0, q1, [round(g, 2), round(d, 2)]

    def points(b, q0, q1, pas=9):
        for i in range(pas):
            f = 0.04 + 0.92 * i / (pas - 1)
            a = (b["p0"][0] + (b["p1"][0] - b["p0"][0]) * f, b["p0"][1] + (b["p1"][1] - b["p0"][1]) * f)
            c = (q0[0] + (q1[0] - q0[0]) * f, q0[1] + (q1[1] - q0[1]) * f)
            for j in range(pas):
                g = 0.04 + 0.92 * j / (pas - 1)
                yield (a[0] + (c[0] - a[0]) * g, a[1] + (c[1] - a[1]) * g)

    posees = []                                                         # les polygones déjà pris

    def poser(b, mini, maxi):
        """La plus profonde pièce (entre mini et maxi) qui ne croise aucune pièce posée ; None sinon."""
        prof = maxi
        while prof >= mini - 1e-6:
            q0, q1, utile = piece(b, prof)
            poly = [b["p0"], b["p1"], q1, q0]
            pris = any(P.dans_polygone(pt, c) for pt in points(b, q0, q1) for c in posees)
            pris = pris or any(P.dans_polygone(pt, poly) for c in posees for pt in points(dict(p0=c[0], p1=c[1]), c[3], c[2]))
            if not pris:
                return dict(q0=q0, q1=q1, utile=utile, prof=round(prof, 2), poly=poly)
            prof -= 0.25
        return None

    decrites = [d for d in (decrire(b) for b in boutiques) if d]
    hall_dec = [d for d in (decrire(h) for h in halls) if d]

    # les métiers, sans deux voisins pareils ; puis les 60 % ouvertes, tirées parmi les assez grandes (elles passent d'abord :
    # deux boutiques dos à dos dans un immeuble mince, l'une est ouverte et profonde, l'autre n'a plus qu'une vitrine)
    rng = random.Random(2816)
    avant = None
    for b in decrites:
        b["metier"] = rng.choice([m for m in METIERS if m != avant])
        avant = b["metier"]
    ordre = list(decrites)
    rng.shuffle(ordre)
    voulu = round(PART_OUVERTE * len(decrites))
    for b in ordre:
        maxi = min(PROFONDEUR, b["libre"] - 0.8)
        if voulu == 0 or maxi < 3.0 or math.dist(b["p0"], b["p1"]) < 4.0:
            continue
        r = poser(b, 3.0, maxi)
        if r and r["utile"][1] - r["utile"][0] >= 3.4:
            posees.append(r.pop("poly"))
            b.update(r, ouverte=True)
            voulu -= 1
    for b in decrites + hall_dec:
        if b.get("ouverte"):
            continue
        r = poser(b, 0.6, max(0.6, min(PROFONDEUR, b["libre"] - 0.8))) or dict(zip(("q0", "q1", "utile"), piece(b, 0.6)),
                                                                              prof=0.6, poly=None)
        poly = r.pop("poly", None)
        if poly:
            posees.append(poly)
        b.update(r)
    for b in decrites + hall_dec:
        del b["emprise"], b["libre"]
    ouvertes = [b for b in decrites if b.get("ouverte")]

    # la porte : la travée dont le milieu est le plus près du milieu du rectangle utile
    oter, portes = set(), {}
    for k, b in enumerate(sorted(ouvertes, key=lambda b: (round(b["p0"][0]), round(b["p0"][1])))):
        b["nom"] = f"HALLES_B{k + 1:03d}"
        g, d = b["utile"]
        milieu = (g + d) / 2
        abscisse = lambda t: (t["x"] - b["p0"][0]) * b["u"][0] + (t["y"] - b["p0"][1]) * b["u"][1] + t["l"] / 2
        porte = min(b["travees"], key=lambda t: abs(abscisse(t) - milieu))
        b["porte"] = round(abscisse(porte), 2)
        portes[porte["i"]] = porte
    for porte in portes.values():
        e = pieces[porte["i"]]
        a = math.radians(e[2])
        centre = (e[1][0] / 100 + math.cos(a) * porte["l"] / 2, e[1][1] / 100 + math.sin(a) * porte["l"] / 2)
        for j, v in enumerate(pieces):
            if v[0] == "Vitre" and abs(v[1][0] / 100 - centre[0]) < 1.8 and abs(v[1][1] / 100 - centre[1]) < 1.8:
                milieu = (v[1][0] / 100 + math.cos(math.radians(v[2])) * v[3][0] / 2,
                          v[1][1] / 100 + math.sin(math.radians(v[2])) * v[3][0] / 2)
                if math.dist(milieu, centre) < 0.3:
                    oter.add(j)
    # DA5 : la grande boutique témoin garde son entrée dans la liste (les numéros des autres ne bougent pas) et absorbe ses voisines
    for b in ouvertes:
        if b["nom"] == F.NOM:
            b["fournil"] = True
        elif b["nom"] in F.ABSORBEES:
            b["absorbee"] = True
    marquees = [b for b in ouvertes if b.get("fournil") or b.get("absorbee")]
    assert len(marquees) == 1 + len(F.ABSORBEES) and all(abs(F.local(*b["p0"])[1]) < 15 for b in marquees), "le Fournil a bougé"
    sortie = []
    for i, e in enumerate(pieces):
        if i in oter or e[0] == "RDC_Coque" or F.retiree(e):
            continue
        sortie.append([PORTE] + e[1:] if i in portes else e)
    (B / "moderne.json").write_text(json.dumps(sortie, ensure_ascii=False), encoding="utf-8")
    (B / "boutiques.json").write_text(json.dumps(dict(boutiques=decrites, halls=hall_dec), ensure_ascii=False), encoding="utf-8")
    print(f"boutiques {len(decrites)}, ouvertes {len(ouvertes)} ({100 * len(ouvertes) / len(decrites):.0f} %), halls {len(hall_dec)}, "
          f"vitres ôtées aux portes {len(oter)}, profondeur médiane {sorted(b['prof'] for b in decrites)[len(decrites) // 2]} m")


if __name__ == "__main__":
    main()
