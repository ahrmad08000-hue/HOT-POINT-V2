"""La grille des rues de L_Ville pour les IA d'essai (fiche T02p, tâche 5 : police qui poursuit, bandit qui fuit).

  python -I Tools/poursuite/grille_rues.py

Lit le relevé au mètre de la ville (essai HotPoint.Atelier.ReleveParis : Saved/Claude/T02x/paris/occupation.txt, matieres.txt et
hauteurs.txt) par les fonctions de Tools/paris/choisir_tour.py, le ramène à des cases de 2 m et écrit
Source/HotPoint/Vehicles/Poursuite/HotPointRuesVille.inl (UTF-8, fin de ligne CRLF), lu par HotPointRuesVille.cpp ; dessine aussi
Saved/Claude/T02p/rues.png (contrôle à l'oeil : chaussée en bleu, plus foncé quand elle est plus dégagée ; sol plat en vert ; repères
de l'essai HotPoint.T02p.Rues en rouge).

Une case de 2 m réunit 4 mètres du relevé (en X, les mètres XMinM + 2I et XMinM + 2I + 1 ; de même en Y) ; son genre est celui de la
majorité de ses 4 mètres (à égalité, le plus prudent : interdit, puis sol plat, puis chaussée) :
  - chaussée : sol au niveau de la rue (« . » du relevé) sur une pièce de route (MOTIFS_CHAUSSEE de choisir_tour.py) ;
  - sol plat : sol au niveau de la rue sur autre chose (places, parkings, le grand sol autour de la ville) ;
  - interdit : bâti ou obstacle (« # »), sol haut (« ^ »), trottoir (« : », bordure de 18 cm : la voiture y décolle), pas de sol (« ? »).
Son dégagement est la moyenne de celui de ses 4 mètres : leur distance au plus proche mètre interdit, trottoirs et bord du relevé
compris (grille_libre) ; sous DEGAGEMENT_MIN_M, la case est interdite.

Un caractère par case : '0' interdit ; '1' à '9' chaussée, dégagement en mètres (plafonné à 9) ; 'a' à 'i' sol plat, même dégagement.
Python pur (ni numpy ni PIL sur ce PC).
"""
import os
import sys
from collections import Counter, deque

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(RACINE, "Tools", "paris"))  # python -I n'ajoute pas le dossier du script au chemin des modules
sys.dont_write_bytecode = True  # pas de Tools/paris/__pycache__ dans le dépôt
from choisir_tour import DEGAGEMENT_MIN_M, Image, chaussee, grille_libre, lire_occupation, lire_sols  # noqa: E402

INL = os.path.join(RACINE, "Source", "HotPoint", "Vehicles", "Poursuite", "HotPointRuesVille.inl")
IMAGE = os.path.join(RACINE, "Saved", "Claude", "T02p", "rues.png")
PAS_M = 2
DEGAGEMENT_MAX_M = 9
INTERDIT, CHAUSSEE, SOL_PLAT = 0, 1, 2
PRUDENCE = {INTERDIT: 2, SOL_PLAT: 1, CHAUSSEE: 0}
# Les points vérifiés par l'essai HotPoint.T02p.Rues (x, y [m]) : leur case est affichée à chaque génération
REPERES = [("départ du tour", 18.0, -298.69), ("grande rue", 259.0, 0.0), ("trottoir de l'avenue du départ", 29.0, -298.69)]


def genres_au_metre(occupation, sols):
    """Le genre de chaque mètre du relevé : INTERDIT, CHAUSSEE ou SOL_PLAT"""
    _, _, lignes = occupation
    grille_sols, route = sols[0], chaussee(sols)
    genres = []
    for i, ligne in enumerate(lignes):
        genres.append([INTERDIT if c != "." else (CHAUSSEE if j < len(grille_sols[i]) and grille_sols[i][j] in route else SOL_PLAT)
                       for j, c in enumerate(ligne)])
    return genres


def degagement_au_metre(occupation):
    """La distance de chaque mètre au plus proche mètre interdit [m] : les trottoirs comptent comme interdits, le bord du relevé aussi"""
    x_min, y_min, lignes = occupation
    n_x, n_y = len(lignes), max(len(l) for l in lignes)
    seul_la_rue = []
    for i, ligne in enumerate(lignes):
        ligne = ligne.replace(":", "#").ljust(n_y, "?")
        seul_la_rue.append("?" * n_y if i in (0, n_x - 1) else "?" + ligne[1:-1] + "?")
    return grille_libre((x_min, y_min, seul_la_rue))


def cases(occupation, sols):
    """Les rangées de la grille de 2 m (une chaîne par rangée de X, un caractère par case), et le genre de chaque case"""
    _, _, lignes = occupation
    genres = genres_au_metre(occupation, sols)
    degagement = degagement_au_metre(occupation)
    n_x, n_y = len(lignes) // PAS_M, min(len(l) for l in lignes) // PAS_M
    rangees, genres_cases = [], []
    for ci in range(n_x):
        rangee, genres_rangee = [], []
        for cj in range(n_y):
            metres = [(PAS_M * ci + a, PAS_M * cj + b) for a in range(PAS_M) for b in range(PAS_M)]
            compte = Counter(genres[i][j] for i, j in metres)
            genre = max(compte, key=lambda g: (compte[g], PRUDENCE[g]))
            d = sum(degagement[i][j] for i, j in metres) / len(metres)
            if genre == INTERDIT or d < DEGAGEMENT_MIN_M:
                rangee.append("0")
                genres_rangee.append(INTERDIT)
            else:
                n = min(DEGAGEMENT_MAX_M, int(d))
                rangee.append(str(n) if genre == CHAUSSEE else chr(ord("a") + n - 1))
                genres_rangee.append(genre)
        rangees.append("".join(rangee))
        genres_cases.append(genres_rangee)
    return rangees, genres_cases


def case_du_point(occupation, x, y):
    """Les indices (I, J) de la case du point (x, y) [m] (chaque mètre du relevé est centré sur son nombre entier)"""
    x_min, y_min, _ = occupation
    return int((x - x_min + 0.5) // PAS_M), int((y - y_min + 0.5) // PAS_M)


def centre_de_case(occupation, ci, cj):
    x_min, y_min, _ = occupation
    return x_min + PAS_M * ci + 0.5 * (PAS_M - 1), y_min + PAS_M * cj + 0.5 * (PAS_M - 1)


def zones(rangees):
    """Le nombre de cases de chaque zone roulable d'un seul tenant (8 voisins, sans couper le coin d'une case interdite), décroissant"""
    n_x, n_y = len(rangees), len(rangees[0])
    vu = [[False] * n_y for _ in range(n_x)]
    tailles = []
    for i0 in range(n_x):
        for j0 in range(n_y):
            if rangees[i0][j0] == "0" or vu[i0][j0]:
                continue
            vu[i0][j0] = True
            file, n = deque([(i0, j0)]), 0
            while file:
                i, j = file.popleft()
                n += 1
                for di in (-1, 0, 1):
                    for dj in (-1, 0, 1):
                        a, b = i + di, j + dj
                        if (di or dj) and 0 <= a < n_x and 0 <= b < n_y and not vu[a][b] and rangees[a][b] != "0" \
                                and rangees[a][j] != "0" and rangees[i][b] != "0":
                            vu[a][b] = True
                            file.append((a, b))
            tailles.append(n)
    return sorted(tailles, reverse=True)


def immeuble(occupation, rangees):
    """Le centre d'un immeuble : la case interdite, entièrement bâtie (« # » ou « ^ »), la plus loin de toute case roulable"""
    _, _, lignes = occupation
    n_x, n_y = len(rangees), len(rangees[0])
    distance = [[-1] * n_y for _ in range(n_x)]
    file = deque((i, j) for i in range(n_x) for j in range(n_y) if rangees[i][j] != "0")
    for i, j in file:
        distance[i][j] = 0
    while file:
        i, j = file.popleft()
        for a, b in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
            if 0 <= a < n_x and 0 <= b < n_y and distance[a][b] < 0:
                distance[a][b] = distance[i][j] + 1
                file.append((a, b))
    meilleur = None
    for i in range(n_x):
        for j in range(n_y):
            bati = all(lignes[PAS_M * i + a][PAS_M * j + b] in "#^" for a in range(PAS_M) for b in range(PAS_M))
            if bati and (meilleur is None or distance[i][j] > distance[meilleur[0]][meilleur[1]]):
                meilleur = (i, j)
    return meilleur, distance[meilleur[0]][meilleur[1]] * PAS_M


def dessiner(occupation, rangees, reperes):
    x_min, y_min, _ = occupation
    n_x, n_y = len(rangees), len(rangees[0])
    img = Image(x_min - 0.5, y_min - 0.5, x_min - 0.5 + PAS_M * n_x, y_min - 0.5 + PAS_M * n_y, pixels_par_m=1.0, marge=0)
    for i, rangee in enumerate(rangees):
        for j, c in enumerate(rangee):
            if c == "0":
                couleur = (235, 235, 235)
            elif c.isdigit():
                couleur = (150 - 12 * int(c), 190 - 12 * int(c), 255)
            else:
                couleur = (190, 230, 170)
            u, v = img.ecran(x_min - 0.5 + PAS_M * i, y_min - 0.5 + PAS_M * j)
            for du in range(PAS_M):
                for dv in range(PAS_M):
                    img.point(u + du, v - dv, couleur)
    img.quadrillage(x_min, y_min, x_min + PAS_M * n_x, y_min + PAS_M * n_y)
    for x, y in reperes:
        img.disque(x, y, 4, (220, 0, 0))
    os.makedirs(os.path.dirname(IMAGE), exist_ok=True)
    img.ecrire(IMAGE)
    print(f"image : {IMAGE}")


def main():
    occupation = lire_occupation()
    sols = lire_sols()
    if occupation is None or sols is None:
        raise SystemExit("relevé absent (Saved/Claude/T02x/paris/) : relancer l'essai HotPoint.Atelier.ReleveParis (35 s, -NullRHI)")
    x_min, y_min, lignes = occupation
    print(f"relevé : {len(lignes)} x {len(lignes[0])} m depuis ({x_min}, {y_min}) ; dégagement des rues…")
    rangees, genres = cases(occupation, sols)
    n_x, n_y = len(rangees), len(rangees[0])
    compte = Counter(g for rangee in genres for g in rangee)
    route = chaussee(sols)
    pieces = sum(1 for ligne in sols[0] for c in ligne if c in route)
    print(f"cases de {PAS_M} m : {n_x} x {n_y} ; chaussée {compte[CHAUSSEE]}, sol plat {compte[SOL_PLAT]}, interdites {compte[INTERDIT]}")
    print(f"  (pièces de route du relevé, à tout niveau, trottoirs et cours surélevées comprises : {pieces / PAS_M ** 2:.0f} cases)")
    tailles = zones(rangees)
    print(f"zones roulables d'un seul tenant : {len(tailles)} ; la plus grande {tailles[0]} cases, les suivantes {tailles[1:6]}")

    reperes = []
    for nom, x, y in REPERES:
        ci, cj = case_du_point(occupation, x, y)
        print(f"repère {nom} ({x:g}, {y:g}) : case ({ci}, {cj}) '{rangees[ci][cj]}'")
        reperes.append((x, y))
    (ci, cj), loin = immeuble(occupation, rangees)
    cx, cy = centre_de_case(occupation, ci, cj)
    print(f"repère immeuble : centre ({cx:g}, {cy:g}), case ({ci}, {cj}) '{rangees[ci][cj]}', à {loin} m de toute case roulable")
    reperes.append((cx, cy))

    entete = [
        "// Écrit par Tools/poursuite/grille_rues.py d'après HotPoint.Atelier.ReleveParis (Saved/Claude/T02x/paris/) : ne pas modifier à la main.",
        "// La grille des rues de L_Ville (fiche T02p, tâche 5), incluse par HotPointRuesVille.cpp seulement. Une chaîne par rangée de X",
        "// (la rangée I réunit les mètres XMinM + 2I et XMinM + 2I + 1 du relevé), un caractère par case de PasM mètres le long de Y :",
        "//   '0' interdit (bâti, obstacle, trottoir, sol haut, hors du relevé, dégagement < 2 m) ;",
        "//   '1'-'9' chaussée, dégagement en mètres (plafonné à 9) ; 'a'-'i' sol plat hors chaussée, même dégagement.",
        f"// {compte[CHAUSSEE]} cases de chaussée, {compte[SOL_PLAT]} de sol plat, {compte[INTERDIT]} interdites.",
        "",
        "namespace HotPointRuesVilleDonnees",
        "{",
        f"\tconstexpr int32 XMinM = {x_min}, YMinM = {y_min}, PasM = {PAS_M}, NX = {n_x}, NY = {n_y};",
        "\tconst char* const Cases[NX] =",
        "\t{",
    ]
    with open(INL, "w", encoding="utf-8", newline="\r\n") as f:
        f.write("\n".join(entete + [f'\t\t"{r}",' for r in rangees] + ["\t};", "}", ""]))
    print(f"écrit : {INL}")
    dessiner(occupation, rangees, reperes)


if __name__ == "__main__":
    main()
