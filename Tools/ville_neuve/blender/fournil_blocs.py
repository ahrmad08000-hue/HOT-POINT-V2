"""DA5 : le gabarit en blocs gris de la grande boutique témoin (cotes : ../fournil.py). Sol, murs, plafond et blocs en
pièces séparées. Écrit les FBX dans Saved/Claude/DA5/fbx (poser_fournil.py les pose dans Unreal).

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/fournil_blocs.py
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(1, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import commun as C  # noqa: E402
import fournil as F  # noqa: E402
import marche as MA  # noqa: E402

import plan as P  # noqa: E402

SORTIE = os.path.join(P.RACINE, "Saved", "Claude", "DA5", "fbx")
Z, H, EP = F.Z, F.H, F.EP
SOL, MUR, PLAFOND, BLOC, FONCE = "VN_Gris_Sol", "VN_Gris_Mur", "VN_Gris_Plafond", "VN_Gris_Bloc", "VN_Gris_Fonce"


def bloc(piece, pts, z0, z1, mat, dessous=False):
    """Un prisme dont le plan est donné en (x, d) de la boutique."""
    piece.prisme([F.monde(x, d) for x, d in pts], z0, z1, mat, dessous=dessous)


def caisson(piece, x0, x1, d0, d1, z0, z1, mat, dessous=False):
    bloc(piece, [(x0, d0), (x1, d0), (x1, d1), (x0, d1)], z0, z1, mat, dessous)


def mur(piece, a, b, z0, z1, ep=EP, mat=MUR):
    """Un mur de a à b (x, d), d'épaisseur ep centrée sur le trait."""
    dx, dd = b[0] - a[0], b[1] - a[1]
    L = math.hypot(dx, dd)
    if L < 0.02:
        return
    nx, nd = -dd / L * ep / 2, dx / L * ep / 2
    bloc(piece, [(a[0] + nx, a[1] + nd), (b[0] + nx, b[1] + nd), (b[0] - nx, b[1] - nd), (a[0] - nx, a[1] - nd)], z0, z1, mat, True)


def mur_a_porte(piece, d, x0, x1, porte, z1):
    mur(piece, (x0, d), (porte[0], d), Z, z1)
    mur(piece, (porte[1], d), (x1, d), Z, z1)
    mur(piece, (porte[0], d), (porte[1], d), Z + F.H_PORTE, z1)


def coque(sol, murs, plafond):
    salle = [(F.droite(0), 0.0), (0.0, 0.0), F.PAN, (F.gauche(F.D_SALLE), F.D_SALLE), (F.droite(F.D_SALLE), F.D_SALLE)]
    arriere = [(F.gauche(F.D_SALLE), F.D_SALLE), (F.droite(F.D_SALLE), F.D_SALLE), (F.droite(F.FOND), F.FOND),
               (F.gauche(F.FOND), F.FOND)]
    passage = [(F.PASSAGE[0][0], 0.0), (F.PASSAGE[0][1], 0.0), (F.PASSAGE[1][1], F.FOND), (F.PASSAGE[1][0], F.FOND)]
    for poly in (salle, arriere, passage):
        bloc(sol, poly, Z - 0.05, Z + 0.02, SOL)
        bloc(plafond, poly, Z + H, Z + H + 0.08, PLAFOND, True)

    # le mur de droite (son autre face borde le passage) et l'autre mur du passage
    mur(murs, (F.droite(0) - EP / 2, 0.0), (F.droite(F.FOND) - EP / 2, F.FOND), Z, Z + H)
    mur(murs, (F.PASSAGE[0][1] + EP / 2, 0.0), (F.PASSAGE[1][1] + EP / 2, F.FOND), Z, Z + H)
    # salle -> arrière-boutique, puis le mur de la cour, monté jusqu'à l'étage (un panneau de façade y a été ôté)
    mur_a_porte(murs, F.D_SALLE, F.gauche(F.D_SALLE), F.droite(F.D_SALLE) - EP, F.PORTE_ARRIERE, Z + H)
    mur_a_porte(murs, F.FOND - EP / 2, F.gauche(F.FOND), F.droite(F.FOND), F.PORTE_COUR, Z + 4.5)
    # les linteaux du passage, côté rue et côté cour
    mur(murs, (F.PASSAGE[0][0], EP / 2), (F.PASSAGE[0][1], EP / 2), Z + H, Z + 4.5)
    mur(murs, (F.PASSAGE[1][0], F.FOND - EP / 2), (F.PASSAGE[1][1], F.FOND - EP / 2), Z + H, Z + 4.5)
    # derrière les dernières vitres de gauche, hors de la boutique : un fond plein
    mur(murs, (F.gauche(F.FOND) + 0.2, F.FOND), (F.GAUCHE[0] + 0.2, F.GAUCHE[1]), Z, Z + H)
    # entre le haut des vitrines (3,45 m) et le plafond, la façade vue du dedans
    for a, b in (((F.droite(0), 0.14), (0.0, 0.14)), ((0.08, 0.14), (F.PAN[0] + 0.1, F.PAN[1] + 0.1)),
                 ((F.PAN[0] + 0.14, F.PAN[1]), (F.gauche(F.FOND) + 0.14, F.FOND))):
        mur(murs, a, b, Z + 3.45, Z + H, 0.1)


def meubles(p):
    z = Z + 0.02
    # le four à bois, contre le mur du fond à gauche (la porte de gauche reste libre) : socle, dôme en gradins, bouche, conduit jusqu'au plafond
    cx, cd = -3.5, 8.85

    def rond(r, z0, z1, mat):
        bloc(p, [(cx + r * math.cos(math.pi * (k + 0.5) / 6), cd + r * math.sin(math.pi * (k + 0.5) / 6)) for k in range(12)],
             z0, z1, mat)

    rond(1.5, z, z + 1.0, BLOC)
    rond(1.6, z + 1.0, z + 1.12, FONCE)
    for r, z0, z1 in ((1.4, 1.12, 1.6), (1.2, 1.6, 2.0), (0.9, 2.0, 2.3), (0.55, 2.3, 2.5)):
        rond(r, z + z0, z + z1, BLOC)
    caisson(p, cx - 0.5, cx + 0.5, cd - 1.52, cd - 1.0, z + 1.12, z + 1.75, FONCE)     # la bouche, face à l'entrée
    caisson(p, cx - 0.35, cx + 0.35, cd - 0.35, cd + 0.35, z + 2.5, Z + H, FONCE)

    # le comptoir le long du mur de droite, son retour côté rue ; on passe derrière par le fond
    x, (d0, d1) = F.COMPTOIR_X, F.COMPTOIR_D
    caisson(p, x - 0.30, x + 0.30, d0, d1, z, z + 0.94, BLOC)
    caisson(p, x - 0.36, x + 0.36, d0 - 0.05, d1 + 0.05, z + 0.94, z + 0.98, FONCE)
    caisson(p, x + 0.36, F.droite(d0) - EP, d0 - 0.05, d0 + 0.45, z, z + 0.98, BLOC)
    caisson(p, x - 0.28, x + 0.22, d0 + 0.2, d0 + 2.4, z + 0.98, z + 1.38, PLAFOND)    # la vitrine à gâteaux
    for k in (0.0, 0.55, 1.1, 1.65):                                                    # les étagères derrière le vendeur
        xm = F.droite(5.0) - EP
        caisson(p, xm - 0.36, xm, 2.6, 7.6, z + 0.55 + k, z + 0.60 + k, BLOC, True)
    for d in (2.6, 4.25, 5.9, 7.55):
        caisson(p, F.droite(d) - EP - 0.05, F.droite(d) - EP, d, d + 0.05, z, z + 2.3, FONCE)

    # les rayons à pain contre le mur du fond
    for k in (0.55, 1.0, 1.45, 1.9):
        caisson(p, -1.4, 6.6, F.D_SALLE - EP / 2 - 0.42, F.D_SALLE - EP / 2, z + k, z + k + 0.05, BLOC, True)
    for x0 in (-1.4, 0.59, 2.58, 4.57, 6.55):
        caisson(p, x0, x0 + 0.05, F.D_SALLE - EP / 2 - 0.42, F.D_SALLE - EP / 2, z, z + 2.15, FONCE)
    # la table du milieu et ses paniers, l'étal derrière les vitrines, les sacs de farine près du four
    caisson(p, 0.2, 2.6, 4.6, 5.8, z, z + 0.8, BLOC)
    for x0 in (0.35, 1.1, 1.85):
        caisson(p, x0, x0 + 0.55, 4.8, 5.6, z + 0.8, z + 1.02, PLAFOND)
    caisson(p, 0.5, 5.6, 0.35, 0.95, z, z + 0.55, BLOC)
    for x0, d0, h in ((-6.3, 9.75, 0.75), (-5.7, 9.85, 0.55), (-6.0, 9.2, 0.45)):
        caisson(p, x0, x0 + 0.5, d0, d0 + 0.45, z, z + h, PLAFOND)
    # le coffre, au fond de l'arrière-boutique : on l'aperçoit de la porte de la salle
    caisson(p, 8.4, 9.4, 11.9, 12.7, z, z + 1.3, FONCE)
    # les poutres du plafond
    for d in (2.0, 4.0, 6.0, 8.0):
        caisson(p, F.gauche(d) + 0.1, F.droite(d) - EP, d, d + 0.22, Z + H - 0.24, Z + H, FONCE, True)


def main():
    C.scene_vide()
    coll = C.collection("DA5")
    noms = ("VN_Fournil_Sol", "VN_Fournil_Murs", "VN_Fournil_Plafond", "VN_Fournil_Blocs")
    pieces = {n: MA.Piece() for n in noms}
    coque(pieces[noms[0]], pieces[noms[1]], pieces[noms[2]])
    meubles(pieces[noms[3]])
    os.makedirs(SORTIE, exist_ok=True)
    for nom, piece in pieces.items():
        for n in piece.noms:        # seuls les noms comptent : Unreal pose ses matières MI_<nom>
            C.MATIERES.setdefault(n, ("#8C8C8C", 0.8, 0.0))
        C.exporter_fbx([piece.objet(nom, coll)], os.path.join(SORTIE, nom + ".fbx"))
        print(f"{nom} : {len(piece.f)} faces, matières {piece.noms}")


if __name__ == "__main__":
    main()
