"""DA4, lot 1. Blender -b --factory-startup --python Tools/ville_neuve/blender/da4.py
Trois habillages indépendants. Aucun export de la ville ni de ses surfaces solides.
"""
import csv
import json
import math
from pathlib import Path
import random
import sys

sys.path.insert(0, str(Path(__file__).parent))
from marche import C, P, Piece, Repere, boule, texte

SORTIE = Path(C.RACINE) / "Saved/Claude/DA4"
PIERRE, CLAIR, VERT = "VN_Pierre_Monument", "VN_Pierre_Blanche", "VN_Vert_Mobilier"
OR, NOIR, LAIT = "VN_Or_Monument", "VN_Metal_Fonce", "VN_Creme"
LAMPE, BOIS = "VN_Int_Lumiere", "VN_Bois_Pont"


def portail(p, r, s):
    """u vers le pignon, v le long du fronton. Les socles ne dépassent pas les dés de pierre."""
    def bloc(u, v, z, h, prof, largeur, mat):
        r.boite(p, s*u, v, z, z+h, prof, largeur, mat, dessous=True)

    def voussoir(x, rayon, haut, bas, ep, t, fin, prof, mat):
        def point(a, d):
            return x+(rayon+d)*math.cos(a), bas+(haut+d)*math.sin(a)
        pts = [point(t, 0), point(fin, 0), point(fin, ep), point(t, ep)]
        arriere = 29.84 if mat == VERT else (29.86 if mat == OR else 29.87)
        for u, sens in [(30+prof, s), (arriere, -s)]:
            r.plan(p, [(s*u, v, z) for v, z in pts], mat, du=sens)
        for k, (a, b) in enumerate(zip(pts, pts[1:]+pts[:1])):
            r.plan(p, [(s*u, *q) for u, q in [(arriere, a), (30+prof, a), (30+prof, b), (arriere, b)]],
                   mat, dv=[-math.cos((t+fin)/2), -1, math.cos((t+fin)/2), 1][k], dz=[-1, 0, 1, 0][k])

    for v in (-17.5, -12.5, -7.5, 7.5, 12.5, 17.5):
        for k in range(6):
            bloc(30, v, 1.11+k*.37, .364, .51, .51, PIERRE if k%3 else CLAIR)
        for z, h, d, m in [(1.08,.12,.6,CLAIR),(3.25,.1,.6,VERT),(3.35,.17,.7,CLAIR),(3.52,.07,.81,PIERRE)]:
            bloc(30, v, z, h, d, d, m)
    for x in (-15, -10, 0, 10, 15):
        milieu = x == 0
        rayon, haut, n = (7.18, 1.7, 37) if milieu else (2.24, .93, 17)
        for j in range(n):
            t, fin = math.pi*j/n, math.pi*(j+1)/n
            voussoir(x, rayon, haut, 3.58, .34, t, fin, .18, VERT)
            cle = j == n//2
            voussoir(x, rayon+.06, haut+.06, 3.58, .36 if cle else .20, t+.001, fin-.001,
                     .32 if cle else .22, CLAIR if cle else PIERRE)
            voussoir(x, rayon-.045, haut-.045, 3.58, .046, t, fin, .20, OR)
    for z in (5.97, 8.04):
        bloc(30.24, 0, z, .045, .05, 12.52, OR)
    for v in (-6.25, 6.25):
        bloc(30.24, v, 6, 2.04, .05, .045, OR)
    # Repères de l'horloge et piédouches des lanternes de l'entrée
    for j in range(12):
        t = 2*math.pi*j/12
        bloc(30.187, math.cos(t)*1.01, 10.17+math.sin(t)*1.01, .1, .02, .08, NOIR)
    for v in (-7.5, 7.5):
        bloc(30.32, v, 2.83, .09, .45, .12, VERT)
        for z, h, d, m in [(2.36,.08,.28,VERT),(2.44,.38,.235,LAMPE),(2.82,.095,.35,VERT),(2.915,.09,.19,OR)]:
            bloc(30.53, v, z, h, d, d, m)
    # Prolonger la toile des deux étals centraux au-dessus de leurs tonneaux
    for k in range(10):
        bloc(21.42, -1.8+k*.4, 2.10, .25, .055, .4, "VN_Toile_Rouge" if k%2 else "VN_Toile_Blanche")
    for v in (-.38, .38):
        bloc(21.36, v, 2.19, .52, .15, .045, NOIR)
    bloc(21.46, 0, 1.73, .47, .08, 2.35, VERT)
    texte(p, r, "PRIMEURS", .36, s*21.51, 0, 1.965, cote_u=s, mat=LAIT)
    for v, fruit in [(-1, "VN_Rouge"), (1, "VN_Fleur_Jaune")]:
        for j in range(3):
            for k in range(3-j):
                boule(p, *r.xy(s*(21.04-.19*j), v+(k-1+j*.5)*.19), 1.40+j*.055, .102, fruit)
    for v in (-6, -4, -2, 0, 2, 4, 6):
        bloc(30.3, v, .78, .065, .29, .29, OR)


def cafe(p, b):
    z = b["z"]
    angle = math.degrees(math.atan2(b["n"][1], b["n"][0]))
    r = Repere(*(x+b["porte"]*u for x, u in zip(b["p0"], b["u"])), angle)
    r.boite(p, 0, .04, z+.02, z+.032, 2.05, .43, OR)
    r.boite(p, 0, .44, z-.017, z-.009, 1.87, .36, VERT)
    for h in (.84, 1.36):
        r.boite(p, -.945, -1.025, z+h, z+h+.04, .14, .04, OR)
    r.boite(p, -.89, -1.025, z+.84, z+1.40, .044, .044, OR)
    r.boite(p, 0, .13, z+2.78, z+3.36, 2.5, .15, VERT, dessous=True)
    texte(p, r, "CAFÉ  •  OUVERT", .265, 0, .212, z+3.075, cote_v=1, mat=LAMPE)
    r.boite(p, 0, .15, z+2.73, z+2.77, 1.98, .11, LAMPE, dessous=True)
    # Nécessaire pour lire la porte en longeant la façade, des deux côtés
    r.boite(p, 1.27, .61, z+3.0, z+3.07, .065, 1.1, NOIR, dessous=True)
    r.boite(p, 1.27, .78, z+2.37, z+3, .11, .83, VERT, dessous=True)
    for sens in (-1, 1):
        texte(p, r, "CAFÉ", .25, 1.27+sens*.062, .78, z+2.69, cote_u=sens, mat=LAIT)

    rng = random.Random(4204)
    for a, c, retrait in [(b["q0"], b["q1"], .35), (b["p0"], b["q0"], 1.1), (b["p1"], b["q1"], 1.1)]:
        centre = [(x+y)/2 for x, y in zip(a, c)]
        nx, ny = a[1]-c[1], c[0]-a[0]
        if (r.c[0]-centre[0])*nx + (r.c[1]-centre[1])*ny < 0:
            nx, ny = -nx, -ny
        mur = Repere(*centre, math.degrees(math.atan2(ny, nx)))
        largeur = math.dist(a, c)-retrait
        for h in (1.4, 1.85, 2.3):
            mur.boite(p, 0, .294, z+h, z+h+.042, largeur, .032, OR, dessous=True)
            mur.boite(p, 0, .263, z+h-.02, z+h-.005, largeur, .025, LAMPE, dessous=True)
            for i in range(int(largeur/.135)):
                if rng.random() < .39:
                    continue
                x = -largeur/2+.115+i*.135
                y = .23+rng.uniform(-.005, .005)
                teinte = rng.choice(["VN_Int_Vert", "VN_Int_Bleu", "VN_Int_Ocre", VERT, "VN_Int_Rouge"])
                H = rng.uniform(.19, .32)
                def cylindre(bas, haut, rayon, mat):
                    mur_poly = [mur.xy(x+rayon*math.cos(j*math.pi/5), y+rayon*math.sin(j*math.pi/5)) for j in range(10)]
                    p.prisme(mur_poly, z+h+.04+bas, z+h+.04+haut, mat)
                cylindre(0, H*.73, .043, teinte)
                cylindre(.04, .107, .044, rng.choice([LAIT, BOIS, "VN_Int_Pain"]))
                cylindre(H*.73, H, .019, teinte)
                cylindre(H-.025, H+.004, .021, OR)
        for i in range(6):
            u = (i-2.5)*largeur/6
            mur.boite(p, u, .43, z+.09, z+.87, largeur/6-.02, .022, BOIS)
            mur.boite(p, u, .45, z+.76, z+.79, .19, .038, OR)
    # Machine à deux groupes, tasses et tiroir, à côté de la caisse jouable.
    bar = Repere(*[(x+y)/2+1.65*n for x, y, n in zip(b["q0"], b["q1"], b["n"])], angle)
    def bloc(u, v, h, lu, lv, lh, mat):
        bar.boite(p, u, v, z+.98+h, z+.98+h+lh, lu, lv, mat, dessous=True)
    bloc(.4, .01, 0, .65, .49, .07, NOIR)
    bloc(.4, -.115, .07, .64, .22, .30, VERT)
    bloc(.4, 0, .35, .68, .47, .16, VERT)
    bloc(.4, .238, .38, .65, .018, .095, OR)
    for u in (.56, .26):
        bloc(u, .105, .29, .12, .13, .06, NOIR)
        bloc(u, .19, .30, .036, .17, .03, BOIS)
        for h in (.07, .51):
            poly = [bar.xy(u+.055*math.cos(k*math.pi/6), .11+.055*math.sin(k*math.pi/6)) for k in range(12)]
            p.prisme(poly, z+.98+h, z+1.072+h, LAIT, dessus=BOIS)
        for du in (-.06, 0, .06):
            bloc(u+du, .256, .414, .032, .022, .036, LAMPE)
    bloc(0, .32, -.74, 1.4, .028, .52, VERT)
    texte(p, bar, "CAFÉ DES HALLES", .139, 0, .337, z+.50, cote_v=1, mat=LAIT)
    bloc(-.36, .299, -.18, .52, .044, .126, NOIR)
    bloc(-.36, .327, -.128, .18, .025, .02, OR)

def rue(p):
    """Suivre le bord calculé de chaque voie, en laissant libres passages peints et carrefours."""
    plan = P.Plan()
    plan.analyser()
    for x, y, largeur, cote in [(-132, 10, 24, 1), (-131, 7, 24, -1), (-139, 43, 24, 1),
                                (-141, 54, 24, -1), (-143, 65, 24, 1), (-226, -64, 9, 1),
                                (-226, -62, 9, -1), (-225, -51, 9, 1)]:
        d, a, b = min((P.distance_segment((x, y), a, b)[0], a, b)
                      for t in plan.troncons if t.niveau == "SOL" and t.type.chaussee == largeur
                      for a, b in zip(t.points, t.points[1:]))
        assert d < 1
        angle = math.atan2(b[1]-a[1], b[0]-a[0])
        milieu = [(i+j)*.5 for i, j in zip(a, b)]
        r = Repere(*milieu, math.degrees(angle))
        u = cote*(largeur/2-.34)
        z = plan.relief.hauteur(milieu)
        def surface(du, v, h, lu, lv, mat):
            r.plan(p, [(u+du+i*lu, v+j*lv, z+h) for i, j in [(-.5,-.5),(.5,-.5),(.5,.5),(-.5,.5)]], mat, dz=1)
        surface(0, 0, .009, .49, 3.9, "DA4_Caniveau")
        surface(0, 0, .012, .43, .81, "VN_Fonte")
        surface(0, 0, .014, .355, .72, NOIR)
        for k in range(-5, 6):
            surface(0, k*.063, .017, .36, .025, "VN_T_Zinc")
        surface(0, 0, .019, .025, .72, "VN_Fonte")
        for v in (-1.38, 1.38):
            surface(0, v, .013, .49, .022, NOIR)
        # Reprise de chaussée taillée en biais, bord étroit de bitume de jointoiement
        retrait = 5.85 if largeur == 24 else 1.19
        longueur = 1.05 if cote > 0 else .69
        for marge, mat in [(.023, "VN_Asphalte"), (0, "DA4_Reprise")]:
            pts = [(-.54,-1),(.48,-1),(.55,-.89),(.55,.78),(.22,.96),(-.48,.91),(-.54,.78)]
            r.plan(p, [(u-cote*retrait+i*(1+2*marge), j*(longueur+marge), z+(.005 if marge else .008))
                       for i, j in pts], mat, dz=1)


def main():
    C.scene_vide()
    coll = C.collection("DA4")
    with (Path(P.DATA) / "Lieux_VilleNeuve.csv").open(encoding="utf-8-sig") as f:
        lieu = next(row for row in csv.DictReader(f) if row["Name"] == "MARCHE_1")
    marche = Repere(*(float(lieu[k]) for k in ("x_m", "y_m", "lacet_deg")))
    boutiques = json.loads((Path(C.SORTIE) / "boutiques.json").read_text(encoding="utf-8"))["boutiques"]
    temoin, = [b for b in boutiques if b.get("nom") == "HALLES_B042"]
    assert temoin["ouverte"] and temoin["metier"] == "CAFÉ"
    hall, bar, sol = Piece(), Piece(), Piece()
    for s in (-1, 1):
        portail(hall, marche, s)
    cafe(bar, temoin)
    rue(sol)
    for nom, piece in [("VN_DA4_Porches", hall), ("VN_DA4_Cafe", bar), ("VN_DA4_Rue", sol)]:
        for n in piece.noms:
            C.MATIERES.setdefault(n, ("#8C8C8C", .8, 0))
        assert all(math.isfinite(c) for sommet in piece.s for c in sommet)
        ob = piece.objet(nom, coll)
        C.exporter_fbx([ob], str(SORTIE / (nom+".fbx")))
        print(nom, len(piece.f), piece.noms)
    lampes = {}
    for s in (-1, 1):
        for v in (-4, 4):
            lampes[f"Porche_{s}_{v}"] = [*marche.xy(s*28, v), 3.8, 230, 680]
        lampes[f"Primeurs_{s}"] = [*marche.xy(s*23.4, 0), 3.4, 68, 540]
    entree = [x+temoin["porte"]*u for x, u in zip(temoin["p0"], temoin["u"])]
    lampes["Cafe"] = [*entree, 2.45, 68, 320]
    SORTIE.joinpath("lampes.json").write_text(json.dumps(lampes, indent=2))


if __name__ == "__main__":
    main()
