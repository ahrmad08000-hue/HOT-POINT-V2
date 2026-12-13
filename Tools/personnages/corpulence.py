"""TP1, tâche 6 (2/3) : calcule les formes de corpulence « fort » et « mince » de chaque pièce (Blender 5.2, pour numpy et
son arbre de recherche ; rien n'est modélisé à la main). Méthode (TASKS/TP1-methode-personnalisation.md, étape 4) :

  1. une forme du CORPS ENTIER du pack police : la surface gonfle (fort) ou se creuse (mince) le long de sa normale, de
     Σ poids de l'os × amplitude de l'os (Data/Personnages/Corpulence.csv : ventre, taille, cuisses, bras… ; tête, mains, pieds :
     rien), un peu plus sur le devant pour le ventre (colonne « avant ») ; les points confondus (coutures de texture) sont soudés,
     puis le déplacement est lissé sur la surface (pas de bosse) ;
  2. chaque pièce reçoit le déplacement du corps à l'endroit le plus proche (même principe que Surface Deform de Blender et le
     nœud Reshape de Mutable) : exactement celui du point du corps quand il est confondu (pièces du corps : pas de fente au cou ni
     aux poignets), sinon une moyenne des 4 points les plus proches pondérée par la distance ; un vêtement gonfle de 8 % de plus
     en « fort » et rentre de 8 % de moins en « mince » (il reste au-dessus de la peau).

  "C:\\Program Files\\Blender Foundation\\Blender 5.2\\blender.exe" -b --factory-startup --python Tools/personnages/corpulence.py

Entrées : Saved/Claude/TP1/corpulence/maillages/*.json (Tools/personnages/sortir_maillages.py), Data/Personnages/Pieces.csv.
Sorties : Saved/Claude/TP1/corpulence/deplacements/<PIECE>.json (fort et mince, en cm, un par point) et bilan.txt.
"""
import csv
import json
import os

import numpy as np
from mathutils import kdtree

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ENTREE = os.path.join(RACINE, "Saved", "Claude", "TP1", "corpulence", "maillages")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TP1", "corpulence", "deplacements")
DEVANT = np.array([0.0, 1.0, 0.0])      # le mannequin regarde +Y dans son maillage (le personnage le tourne de -90°)
LISSAGES = 6
SOUDURE_CM = 0.001
CONFONDU_CM = 0.05
VOISINS = 4
VETEMENT_EN_PLUS = 1.08     # « fort » : le vêtement gonfle un peu plus que la peau
VETEMENT_EN_MOINS = 0.92    # « mince » : il rentre un peu moins que la peau (il reste au-dessus)


def famille(nom_os, cles):
    """La ligne de Corpulence.csv d'un os : nom exact (pelvis, spine_01…), ou préfixe suivi de « _ » (upperarm_l,
    upperarm_twist_01_l → upperarm) ; None pour les autres (tête, mains, doigts, pieds : aucun déplacement)."""
    n = nom_os.lower()
    if n in cles:
        return n
    for cle in cles:
        if n.startswith(cle + "_"):
            return cle
    return None


def lire_reglages():
    with open(os.path.join(RACINE, "Data", "Personnages", "Corpulence.csv"), encoding="utf-8") as f:
        return {r["Name"]: (float(r["fort_cm"]), float(r["mince_cm"]), float(r["avant"])) for r in csv.DictReader(f)}


def normales(p, t):
    """Normales par point (pondérées par l'aire des triangles)."""
    a, b, c = p[t[:, 0]], p[t[:, 1]], p[t[:, 2]]
    fn = np.cross(b - a, c - a)
    n = np.zeros_like(p)
    for k in range(3):
        np.add.at(n, t[:, k], fn)
    longueur = np.linalg.norm(n, axis=1, keepdims=True)
    return n / np.maximum(longueur, 1e-9)


def lisser(d, t, n_points, iterations):
    """Lissage laplacien d'un champ de déplacement sur la surface (voisins par les arêtes des triangles)."""
    aretes = np.concatenate([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]]])
    aretes = np.concatenate([aretes, aretes[:, ::-1]])
    nombre = np.bincount(aretes[:, 0], minlength=n_points).astype(float)[:, None]
    for _ in range(iterations):
        somme = np.zeros_like(d)
        np.add.at(somme, aretes[:, 0], d[aretes[:, 1]])
        d = 0.5 * d + 0.5 * somme / np.maximum(nombre, 1.0)
    return d


def champ_du_corps(reglages):
    """(positions soudées, déplacement fort, déplacement mince) du corps entier."""
    with open(os.path.join(ENTREE, "CORPS_ENTIER.json"), encoding="utf-8") as f:
        corps = json.load(f)
    p = np.array(corps["points"], dtype=float)
    t = np.array(corps["triangles"], dtype=np.int64)
    # soudure des points confondus (coutures de texture) : un seul déplacement par position
    cle = np.round(p / SOUDURE_CM).astype(np.int64)
    uniques, inverse = np.unique(cle, axis=0, return_inverse=True)
    inverse = inverse.reshape(-1)
    pu = np.zeros((len(uniques), 3))
    np.add.at(pu, inverse, p)
    pu /= np.bincount(inverse, minlength=len(uniques))[:, None]
    tu = inverse[t]
    tu = tu[(tu[:, 0] != tu[:, 1]) & (tu[:, 1] != tu[:, 2]) & (tu[:, 2] != tu[:, 0])]
    n = normales(pu, tu)

    # amplitude par point : Σ poids × amplitude de l'os
    cles = list(reglages.keys())
    familles = [famille(nom, cles) for nom in corps["os"]]
    fort = np.zeros(len(p))
    mince = np.zeros(len(p))
    avant = np.zeros(len(p))
    for i, poids in enumerate(corps["poids"]):
        for indice_os, w in poids:
            fam = familles[indice_os]
            if fam:
                rf, rm, ra = reglages[fam]
                fort[i] += w * rf
                mince[i] += w * rm
                avant[i] += w * ra
    compte = np.bincount(inverse, minlength=len(uniques)).astype(float)
    fu = np.bincount(inverse, weights=fort, minlength=len(uniques)) / compte
    mu = np.bincount(inverse, weights=mince, minlength=len(uniques)) / compte
    au = np.bincount(inverse, weights=avant, minlength=len(uniques)) / compte
    devant = 1.0 + au * np.maximum(0.0, n @ DEVANT)
    d_fort = lisser(n * (fu * devant)[:, None], tu, len(uniques), LISSAGES)
    d_mince = lisser(-n * (mu * devant)[:, None], tu, len(uniques), LISSAGES)
    return pu, d_fort, d_mince


def appliquer(piece, peau, pu, d_fort, d_mince, arbre):
    with open(os.path.join(ENTREE, piece + ".json"), encoding="utf-8") as f:
        q = np.array(json.load(f)["points"], dtype=float)
    sortie_fort = np.zeros_like(q)
    sortie_mince = np.zeros_like(q)
    confondus = 0
    for i, point in enumerate(q):
        voisins = arbre.find_n(point, VOISINS)
        if voisins and voisins[0][2] < CONFONDU_CM:
            j = voisins[0][1]
            sortie_fort[i], sortie_mince[i] = d_fort[j], d_mince[j]
            confondus += 1
            continue
        idx = np.array([v[1] for v in voisins])
        w = 1.0 / (np.array([v[2] for v in voisins]) + 0.1)
        w /= w.sum()
        sortie_fort[i] = w @ d_fort[idx]
        sortie_mince[i] = w @ d_mince[idx]
    if not peau:
        sortie_fort *= VETEMENT_EN_PLUS
        sortie_mince *= VETEMENT_EN_MOINS
    with open(os.path.join(SORTIE, piece + ".json"), "w", encoding="utf-8") as f:
        json.dump({"fort": np.round(sortie_fort, 4).tolist(), "mince": np.round(sortie_mince, 4).tolist()}, f)
    return len(q), confondus, float(np.linalg.norm(sortie_fort, axis=1).max()), float(np.linalg.norm(sortie_mince, axis=1).max())


def main():
    # on repart de zéro : après un échec, l'étape suivante ne doit pas reprendre d'anciens déplacements
    if os.path.isdir(SORTIE):
        for nom in os.listdir(SORTIE):
            os.remove(os.path.join(SORTIE, nom))
    os.makedirs(SORTIE, exist_ok=True)
    pu, d_fort, d_mince = champ_du_corps(lire_reglages())
    arbre = kdtree.KDTree(len(pu))
    for i, v in enumerate(pu):
        arbre.insert(v, i)
    arbre.balance()
    lignes = [f"corps entier : {len(pu)} points soudés ; fort jusqu'à {np.linalg.norm(d_fort, axis=1).max():.2f} cm, "
              f"mince jusqu'à {np.linalg.norm(d_mince, axis=1).max():.2f} cm"]
    with open(os.path.join(RACINE, "Data", "Personnages", "Pieces.csv"), encoding="utf-8") as f:
        pieces = list(csv.DictReader(f))
    for ligne in pieces:
        nombre, confondus, max_fort, max_mince = appliquer(ligne["Name"], ligne["peau"] == "1", pu, d_fort, d_mince, arbre)
        lignes.append(f"{ligne['Name']} : {nombre} points, {confondus} confondus avec le corps ; fort {max_fort:.2f} cm, "
                      f"mince {max_mince:.2f} cm")
    with open(os.path.join(SORTIE, "bilan.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lignes) + "\n")
    print("TP1 corpulence :\n" + "\n".join(lignes))


main()
