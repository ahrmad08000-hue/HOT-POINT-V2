"""La rue témoin en pente (13/11) : reproduit `Saved/Claude/Style/references_createur_1311/cible_3_rue_en_pente.png` avec les pièces
de kit_rue.py. Python pur : lu par kit.py (rendu Blender), essai.py et importer.py (carte d'essai), test_facades.py.

La scène (repère du kit, mètres) : la rue file le long de +X en DESCENDANT (11 %), chaussée pavée de 4,8 m, trottoirs de
dalles de 1,8 m, puis une bande de 1,05 m au pied des maisons (marches des portes, jardinières). À gauche en descendant (+Y) :
une rangée de maisons de pierre claire, 3 ou 4 niveaux sous un toit d'ardoise, chacune à son niveau (elles descendent avec la
rue). À droite (-Y) : un mur de soutènement à grille et son jardin, puis une autre rangée de maisons. Au bout : la ville au loin
et la colline à l'édifice.

Chaque maison est un « immeuble » du kit (nom, x, y, lacet, pieces) ; une pièce peut porter `pente` (degrés autour de son axe Y :
positive, son bout +X descend), pour les sols.
"""
import math

import immeuble as IM

W, H = IM.TRAVEE, IM.ETAGE
PENTE = 0.11
ANGLE = math.degrees(math.atan(PENTE))
COS = math.cos(math.radians(ANGLE))
X_HAUT, X_BAS, X_FIN = -12.0, 75.0, 120.0     # les maisons vont de X_HAUT à X_BAS ; la chaussée continue jusqu'à X_FIN
Y_CHAUSSEE, Y_TROTTOIR, BANDE = 2.4, 4.2, 1.05
H_SOCLE, E_SOCLE, E_JARD = 2.43, 1.35, 1.25       # soubassement et jardinières étirés en hauteur : la pente découvre 1,9 m
Y_FACADE = Y_TROTTOIR + BANDE
PROF = 8.0
H_CORNICHE, H_MANSART = 0.24, 2.27
PERRON_PIED, PERRON_BOUT, PERRON_H = 2.45, 0.85, 1.08     # du milieu de la porte au pied des marches, au bout du palier ; hauteur
PIERRES = ["#EAD7B0", "#EFDDBB", "#E4D0A6", "#F0E0C2", "#E8D4AE"]
BLEUS = ["#3F5F9E", "#4A6FA5", "#34558C", "#5573AE", "#3D6A8A"]
SAL = 0.30


def z_route(x):
    return -PENTE * x


def z_trottoir(x):
    return z_route(x) + 0.14


def P(piece, x, y, z, lacet=0.0, ex=1.0, ey=1.0, ez=1.0, mur="#FFFFFF", accent="#FFFFFF", pente=0.0, sal=SAL):
    return dict(piece=piece, x=round(x, 4), y=round(y, 4), z=round(z, 4), lacet=lacet, ex=round(ex, 4), ey=round(ey, 4),
                ez=round(ez, 4), mur=mur, accent=accent, salissure=sal, pente=round(pente, 4))


COMMERCES = {"Enseigne_Boulangerie": "#B8452F", "Enseigne_Fromagerie": "#3E6B4A", "Enseigne_Fleurs": "#7A4E8C",
             "Enseigne_Cafe": "#2F5E7A"}      # enseigne -> couleur de la devanture, du store et des volets de la maison


def maison(nom, x, cote, travees, niveaux, porte, rang, y=None, sol=None, jardinieres=True, fleurs=(), commerce=None):
    """Une maison de pierre. cote : +1 à gauche en descendant (façade vers -Y, lacet 0, x = son bout du haut), -1 à droite (lacet
    180, x = son bout du bas). porte : rang de la travée de la porte (None : pas de porte sur rue). Le niveau du sol de la maison
    se règle sur le pied de ses marches. Rend (immeuble, lampes) ; lampes : (x, y, z) des lanternes, dans la scène."""
    L = travees * W
    lacet = 0.0 if cote > 0 else 180.0
    y = (cote * Y_FACADE) if y is None else y
    mur, accent = PIERRES[rang % len(PIERRES)], BLEUS[(rang * 2) % len(BLEUS)]
    if commerce:
        accent = COMMERCES[commerce]

    def monde(lx, ly=0.0):                         # un point de la maison -> la scène
        return (x + lx, y + ly) if cote > 0 else (x - lx, y - ly)
    if sol is not None:
        zs = sol
    elif porte is None:
        zs = z_trottoir(monde(0.0)[0] if cote > 0 else monde(L)[0]) + 0.60
    else:
        zs = z_trottoir(monde(porte * W + 1.5 - PERRON_PIED)[0]) + PERRON_H
    k = dict(mur=mur, accent=accent)
    pieces, lampes = [], []
    haut = zs + niveaux * H
    for i in range(travees):
        pieces.append(P("Pierre_Socle", i * W, 0, zs - H_SOCLE, ez=E_SOCLE, **k))
        for j in range(niveaux):
            if j == 0 and commerce:
                piece = "Pierre_Devanture_Porte" if i == porte else "Pierre_Devanture"
                if i != porte:
                    pieces.append(P("Store", i * W, -0.10, zs + 2.50, **k))
            elif j == 0 and i == porte:
                piece = "Pierre_Porte"
            elif (i * 7 + j * 3 + rang) % 5 == 0 and j > 0:
                piece = "Pierre_Fenetre"
            else:
                piece = "Pierre_Fenetre_Volets"
            pieces.append(P(piece, i * W, 0, zs + j * H, **k))
            if piece.startswith("Pierre_Fenetre") and (i * 5 + j * 3 + rang * 2) % 4 == 0:   # une fenêtre sur quatre a ses fleurs
                pieces.append(P("Bac_Fenetre", i * W + 1.5, -0.16, zs + j * H + 0.85))
        pieces.append(P("Pierre_Corniche", i * W, 0, haut, **k))
        lucarne = (i + rang) % 2 == 0 or travees <= 3
        pieces.append(P("Mansart_Lucarne" if lucarne else "Mansart", i * W, 0, haut + H_CORNICHE, **k))
    toit = haut + H_CORNICHE + H_MANSART
    pieces.append(P("Toit_Zinc", 0, 0.55, toit, ex=L, ey=PROF - 0.55))
    hauteur = toit - (zs - H_SOCLE)
    pieces.append(P("Mur_Uni", 0, PROF, zs - H_SOCLE, lacet=270.0, ex=PROF, ez=hauteur, **k))   # pignon du bout X = 0
    pieces.append(P("Mur_Uni", L, 0, zs - H_SOCLE, lacet=90.0, ex=PROF, ez=hauteur, **k))       # pignon du bout X = L
    pieces.append(P("Mur_Uni", L, PROF, zs - H_SOCLE, lacet=180.0, ex=L, ez=hauteur, **k))      # arrière
    pieces.append(P("Toit_Souche", 1.1, 2.4, toit, **k))
    if travees >= 4:
        pieces.append(P("Toit_Souche", L - 1.3, 4.2, toit, lacet=90.0, **k))
    libres = [(0.0, L)]
    if porte is not None:
        xp = porte * W + 1.5
        vantail, yv = ("Porte_Vitree", 0.03) if commerce else ("Porte_Bois", 0.20)
        pieces.append(P(vantail, porte * W + IM.PORTE_X0, yv, zs, **k))
        pieces.append(P(vantail, porte * W + IM.PORTE_X1, yv, zs, lacet=180.0, **k))
        if commerce:                                         # l'enseigne sur le bandeau, l'ardoise au pied des marches
            pieces.append(P(commerce, L / 2 if travees % 2 else porte * W + 1.5, -0.105, zs + 2.50 + 0.16))
            pieces.append(P("Ardoise", xp - PERRON_PIED - 0.9, -BANDE - 0.45, z_trottoir(monde(xp - PERRON_PIED - 0.9)[0]),
                            lacet=20.0))
        pieces.append(P("Perron", xp, 0, zs, **k))
        pieces.append(P("Lanterne_Mur", porte * W + 0.40, 0, zs + 2.55))
        lx, ly = monde(porte * W + 0.40, -0.58)
        lampes.append((round(lx, 3), round(ly, 3), round(zs + 2.57, 3)))
        libres = [(0.0, xp - PERRON_PIED), (xp + PERRON_BOUT, L)]
    if jardinieres:
        haut_j = zs - 0.30
        for n, (a, b) in enumerate(libres):
            if b - a < 0.6:
                continue
            pieces.append(P("Jardiniere", a, 0, haut_j - 1.5 * E_JARD, ex=(b - a) / W, ez=E_JARD, **k))
            dessus = haut_j - max(z_trottoir(monde(a)[0]), z_trottoir(monde(b)[0]))            # hauteur vue la plus faible
            if n in fleurs and b - a >= 2.4 and dessus > 0.15:
                for m in range(int((b - a - 0.3) // 2.2)):
                    pieces.append(P("Massif_Hortensias", a + 0.25 + m * 2.2, -0.50, haut_j - 0.08))
            elif b - a >= 1.0 and dessus > 0.15:
                pieces.append(P("Pot_Fleurs", (a + b) / 2, -0.55, haut_j - 0.06))
    return dict(nom=nom, x=x, y=y, lacet=lacet, longueur=L, profondeur=PROF, etages=niveaux, pieces=pieces, sol=round(zs, 3),
                porte=porte), lampes


def sols():
    """Chaussée pavée et trottoirs de dalles, en tuiles de 3 m couchées sur la pente ; grands sols du lointain."""
    pieces = []
    pas = W * COS
    n = int(math.ceil((X_FIN - X_HAUT) / pas))
    for k in range(n):
        x = X_HAUT + k * pas
        for y in (-Y_CHAUSSEE, 0.0):
            pieces.append(P("Sol_Paves", x, y, z_route(x), ey=Y_CHAUSSEE / W, pente=ANGLE, sal=0.0))
        pieces.append(P("Sol_Dalles", x, Y_CHAUSSEE, z_route(x), pente=ANGLE, sal=0.0))
        pieces.append(P("Sol_Dalles", x + pas, -Y_CHAUSSEE, z_route(x + pas), lacet=180.0, pente=-ANGLE, sal=0.0))
        if x < X_BAS + 6.0:                                  # feuilles mortes : au pied des maisons et dans les caniveaux
            if k % 3 != 2:
                pieces.append(P("Feuilles_Mortes", x + pas, Y_TROTTOIR, z_route(x + pas) + 0.142, lacet=180.0, pente=-ANGLE, sal=0.0))
            if k % 2 == 0:
                pieces.append(P("Feuilles_Mortes", x, -Y_TROTTOIR, z_route(x) + 0.142, pente=ANGLE, sal=0.0))
            if k % 4 == 1:
                pieces.append(P("Feuilles_Mortes", x + pas, Y_CHAUSSEE, z_route(x + pas) + 0.006, lacet=180.0, pente=-ANGLE, sal=0.0))
            if k % 4 == 3:
                pieces.append(P("Feuilles_Mortes", x, -Y_CHAUSSEE, z_route(x) + 0.006, pente=ANGLE, sal=0.0))
    pieces.append(P("Sol_Herbe", -300.0, -400.0, z_route(X_FIN) - 1.0, ex=1100.0, ey=800.0, sal=0.0))
    return dict(nom="RUE_SOLS", x=0.0, y=0.0, lacet=0.0, longueur=X_FIN - X_HAUT, profondeur=2 * Y_TROTTOIR, etages=0, pieces=pieces)


def jardin():
    """À droite en haut de la rue : mur de soutènement à grille (il descend par ressauts de 3 m), jardin en pente derrière,
    arbres, lierre qui passe la grille ; une maison au fond du jardin."""
    pieces = []
    x0, x1 = X_HAUT, 27.0
    n = int(round((x1 - x0) / W))
    for k in range(n):
        xa = x0 + k * W                                     # bout du haut du tronçon
        haut = z_trottoir(xa) + 1.35
        pieces.append(P("Mur_Soutenement", xa + W, -Y_TROTTOIR, haut - 2.25, lacet=180.0, ez=1.5, mur=PIERRES[2]))
        pieces.append(P("Grille_Fer", xa + W, -Y_TROTTOIR, haut, lacet=180.0))
        if k % 3 == 1:
            pieces.append(P("Lierre", xa + 2.4, -Y_TROTTOIR, haut - 1.45, lacet=180.0))
        if k % 2 == 0:
            pieces.append(P("Massif_Hortensias", xa + 0.4, -Y_TROTTOIR - 1.3, haut - 0.45))
    pieces.append(P("Sol_Herbe", x0, -Y_TROTTOIR - 0.45 - 6.6, z_trottoir(x0) + 1.05, ex=(x1 - x0) / COS, ey=6.6, pente=ANGLE,
                    sal=0.0))
    for x, y in ((17.0, -8.3), (23.5, -7.6), (-7.0, -8.6)):
        pieces.append(P("Arbre_Rue", x, y, z_trottoir(x) + 0.9, lacet=x * 37.0))
    return dict(nom="RUE_JARDIN", x=0.0, y=0.0, lacet=0.0, longueur=x1 - x0, profondeur=7.0, etages=0, pieces=pieces)


def mobilier():
    """Lampadaires, bornes, arbres et lierre de la rue. Rend (immeuble, lampes)."""
    pieces, lampes = [], []
    for x, cote in ((6.5, -1), (19.0, 1), (31.0, -1), (43.0, 1), (55.0, -1), (67.0, 1), (82.0, -1), (97.0, 1)):
        y = cote * (Y_CHAUSSEE + 0.55)
        pieces.append(P("Lampadaire", x, y, z_trottoir(x)))
        lampes.append((x, y, round(z_trottoir(x) + 4.3, 3)))
    for x in (1.5, 4.0, 9.0, 11.5, 14.0):
        pieces.append(P("Borne", x, -Y_CHAUSSEE - 0.40, z_trottoir(x)))
    for x in (20.5, 22.5, 24.5, 26.5):
        pieces.append(P("Borne", x, Y_CHAUSSEE + 0.40, z_trottoir(x)))
    for x, y in ((13.6, 3.6), (36.0, 3.55), (60.5, 3.55), (48.0, -3.55), (80.0, -3.6), (88.0, 3.6)):
        pieces.append(P("Arbre_Rue", x, y, z_trottoir(x) - 0.05, lacet=x * 53.0))
    return dict(nom="RUE_MOBILIER", x=0.0, y=0.0, lacet=0.0, longueur=X_BAS - X_HAUT, profondeur=2 * Y_TROTTOIR, etages=0,
                pieces=pieces), lampes


def marche():
    """Au bas de la rue, à gauche : une placette de niveau (21 x 9 m) tenue par un mur à grille, avec trois étals de marché,
    des bacs de plantes et une ardoise ; on y entre de plain-pied par le haut."""
    x0, x1, y0, prof = X_BAS + 3.0, X_BAS + 24.0, Y_TROTTOIR, 9.0
    z = z_trottoir(x0)
    pieces = [P("Sol_Terre", x0, y0, z, ex=x1 - x0, ey=prof, sal=0.0),
              P("Mur_Uni", x0, y0 + prof, z - 3.2, lacet=270.0, ex=prof, ez=3.2, mur=PIERRES[2])]
    n = int(round((x1 - x0) / W))
    for k in range(1, n):                                    # le premier tronçon reste ouvert : l'entrée
        pieces.append(P("Mur_Soutenement", x0 + k * W, y0, z - 2.7, ez=1.8, mur=PIERRES[2]))
        pieces.append(P("Grille_Fer", x0 + k * W, y0, z))
    for k in range(3):                                       # le bout du bas
        pieces.append(P("Mur_Soutenement", x1, y0 + k * W, z - 2.7, lacet=90.0, ez=1.8, mur=PIERRES[2]))
        pieces.append(P("Grille_Fer", x1, y0 + k * W, z, lacet=90.0))
    couleurs = ["#B8452F", "#3E6B4A", "#C9962B"]
    for k in range(3):
        pieces.append(P("Etal", x0 + 5.0 + k * 5.2, y0 + 5.6, z, lacet=(-6.0, 4.0, -3.0)[k], accent=couleurs[k]))
        pieces.append(P("Bac_Plantes", x0 + 2.4 + k * 5.2, y0 + 7.9, z, accent="#3E6B4A"))
    pieces.append(P("Bac_Plantes", x0 + 0.5, y0 + 2.2, z, lacet=90.0, accent="#3E6B4A"))
    pieces.append(P("Ardoise", x0 + 1.6, y0 + 1.0, z, lacet=65.0))
    pieces.append(P("Lampadaire", x0 + 10.5, y0 + 1.6, z))
    for x, y in ((x0 + 3.0, y0 + 8.2), (x0 + 12.5, y0 + 8.4), (x0 + 19.0, y0 + 7.8)):
        pieces.append(P("Arbre_Rue", x, y, z - 0.05, lacet=x * 41.0))
    lampes = [(x0 + 10.5, y0 + 1.6, round(z + 4.3, 3))]
    return dict(nom="RUE_MARCHE", x=0.0, y=0.0, lacet=0.0, longueur=x1 - x0, profondeur=prof, etages=0, pieces=pieces), lampes


def lointain():
    """La ville en contrebas, au bout de la rue (quartiers de maisons claires à toits d'ardoise, en gradins) et la colline à
    l'édifice, à 550 m."""
    pieces = []
    for k, (x, y, dz) in enumerate(((X_BAS + 30, 7.0, 0.0), (X_BAS + 34, -74.0, 0.5), (X_FIN + 78, -128.0, -4.0),
                                    (X_FIN + 78, -64.0, -4.5), (X_FIN + 78, 0.0, -4.0), (X_FIN + 78, 64.0, -3.5),
                                    (X_FIN + 204, -190.0, -7.0), (X_FIN + 204, -62.0, -7.5), (X_FIN + 204, 66.0, -7.0))):
        pieces.append(P("Loin_Ville", x, y, z_route(X_FIN) + dz, mur=PIERRES[k % len(PIERRES)], sal=0.0))
    pieces.append(P("Loin_Colline", 560.0, -15.0, z_route(X_FIN) - 24.0, ex=1.3, ey=1.3, ez=1.3, sal=0.0))
    return dict(nom="RUE_LOINTAIN", x=0.0, y=0.0, lacet=0.0, longueur=400.0, profondeur=300.0, etages=0, pieces=pieces)


GAUCHE = [(4, 3, None), (4, 2, 2), (3, 3, 1), (4, 2, 2), (3, 3, 1), (4, 3, 2), (3, 2, 1), (4, 2, 2)]      # de x = -12 à 75
DROITE = [(4, 2, 2), (3, 3, 1), (4, 2, 2), (3, 3, 1)]                             # de x = 27 à 69 ; (travées, niveaux, porte)


def scene():
    """Rend dict(immeubles, lampes, vues, soleil). vues : (nom, depuis, vers[, soleil]) dans le repère du kit ; soleil : direction où va la
    lumière (fin d'après-midi dorée : elle vient de derrière la caméra, par la droite, 18° au-dessus de l'horizon)."""
    immeubles, lampes = [], []
    x = X_HAUT
    for rang, (travees, niveaux, porte) in enumerate(GAUCHE):
        im, lp = maison(f"RUE_G{rang}", x, +1, travees, niveaux, porte, rang, fleurs=(0,) if rang in (1, 3, 6) else (),
                        commerce={5: "Enseigne_Fleurs", 7: "Enseigne_Boulangerie"}.get(rang))
        if rang == 1:
            im["pieces"].append(P("Lierre", 0.2, 0, im["sol"] + 0.9))
        immeubles.append(im)
        lampes += lp
        x += travees * W
    x = 27.0
    for rang, (travees, niveaux, porte) in enumerate(DROITE):
        x += travees * W
        im, lp = maison(f"RUE_D{rang}", x, -1, travees, niveaux, porte, rang + 3, fleurs=(1,) if rang % 2 == 0 else (),
                        commerce={2: "Enseigne_Fromagerie", 3: "Enseigne_Cafe"}.get(rang))
        immeubles.append(im)
        lampes += lp
    fond, _ = maison("RUE_FOND", 12.0, -1, 4, 2, None, 7, y=-(Y_TROTTOIR + 0.45 + 6.6), sol=z_trottoir(0.0) + 1.1,
                     jardinieres=False)
    immeubles.append(fond)
    meubles, lp = mobilier()
    lampes += lp
    place, lp = marche()
    lampes += lp
    immeubles += [sols(), jardin(), meubles, place, lointain()]
    oeil = (-4.0, 1.3, z_route(-4.0) + 1.75)
    vues = [("R1_rue_en_pente", oeil, (40.0, 0.2, oeil[2] - 7.4)),
            ("R2_porte_18", (0.5, -1.2, z_route(0.5) + 1.7), (8.5, Y_FACADE, z_route(5.0) + 2.3)),
            ("R3_en_montant", (52.0, -1.0, z_route(52.0) + 1.7), (10.0, 1.5, z_route(10.0) + 4.5)),
            # le bas de la rue est à l'ombre des maisons d'en face quand le soleil est à 18° : ces deux vues le prennent plus
            # haut (34°) et plus de face (4e élément : azimut et hauteur du soleil en degrés, et sa force)
            ("R4_commerces", (58.0, -1.4, z_route(58.0) + 1.7), (71.0, Y_FACADE, z_route(68.0) + 2.6), (62.0, 34.0, 5.5)),
            ("R5_marche", (X_BAS + 2.0, Y_TROTTOIR - 1.2, z_trottoir(X_BAS + 2.0) + 1.7),
             (X_BAS + 13.0, Y_TROTTOIR + 6.0, z_trottoir(X_BAS + 3.0) + 1.2), (62.0, 34.0, 5.5))]
    a, h = math.radians(30.0), math.radians(18.0)
    soleil = (math.cos(h) * math.cos(a), math.cos(h) * math.sin(a), -math.sin(h))
    return dict(immeubles=immeubles, lampes=lampes, vues=vues, soleil=soleil)


def chemin():
    """Essai en jouant : du haut de la rue au palier de la porte de la 2e maison de gauche (les marches), retour au trottoir,
    puis 40 m de descente sur la chaussée. Points (x, y, z) dans le repère du kit."""
    im = next(i for i in scene()["immeubles"] if i["nom"] == "RUE_G1")
    xp = im["x"] + im["porte"] * W + 1.5
    yb = Y_FACADE - 0.55
    return [(-4.0, 0.0, z_route(-4.0)), (xp - PERRON_PIED - 1.2, yb - 0.6, z_trottoir(xp - PERRON_PIED - 1.2)),
            (xp - PERRON_PIED + 0.2, yb, z_trottoir(xp - PERRON_PIED)), (xp, yb, im["sol"]),
            (xp - PERRON_PIED - 0.4, yb, z_trottoir(xp - PERRON_PIED)), (xp - 1.0, 3.9, z_trottoir(xp - 1.0)),
            (20.0, 0.0, z_route(20.0)), (45.0, 0.0, z_route(45.0))]


if __name__ == "__main__":
    s = scene()
    n = sum(len(i["pieces"]) for i in s["immeubles"])
    print(len(s["immeubles"]), "ensembles,", n, "pièces,", len(s["lampes"]), "lampes")
    for i in s["immeubles"]:
        if "sol" in i:
            print(i["nom"], "x", i["x"], "sol", i["sol"], "porte", i["porte"])
