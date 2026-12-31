"""DA5 : le dehors de la boutique témoin (image A), cotes dans ../fournil.py : les cagettes du trottoir, la menuiserie de la
porte d'angle et les deux angles arrondis en pierre au-dessus. Écrit les FBX dans Saved/Claude/DA5/fbx (posés par poser_fournil.py).

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/fournil_dehors.py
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
Z = F.Z
BOIS, VERT, LAITON, PIERRE = "VN_F_Cagette", "VN_F_Petrole", "VN_F_Laiton", "VN_F_PierreFacade"
CHENE = "VN_F_Chene"


def bloc(piece, pts, z0, z1, mat):
    piece.prisme([F.monde(x, d) for x, d in pts], z0, z1, mat, dessous=True)


# ---- les cagettes à claire-voie ---------------------------------------------------------------------------------------

def cagettes(piece):
    l, p, h = F.LARGE_CAGETTE / 2, F.PROF_CAGETTE / 2, F.HAUT_CAGETTE
    for x, d, cap, z0, quoi in F.CAGETTES:
        c, s = math.cos(math.radians(cap)), math.sin(math.radians(cap))

        def boite(u0, u1, v0, v1, b, t):
            pts = [(x + u * c - v * s, d + u * s + v * c) for u, v in ((u0, v0), (u1, v0), (u1, v1), (u0, v1))]
            bloc(piece, pts, Z + z0 + b, Z + z0 + t, BOIS)

        for u in (-l, l - 0.035):                               # les quatre montants
            for v in (-p, p - 0.035):
                boite(u, u + 0.035, v, v + 0.035, 0.0, h)
        for b, t in ((0.025, 0.105), (h - 0.095, h - 0.012)):   # deux planches par côté, à claire-voie
            boite(-l + 0.035, l - 0.035, -p + 0.004, -p + 0.022, b, t)
            boite(-l + 0.035, l - 0.035, p - 0.022, p - 0.004, b, t)
            boite(-l + 0.004, -l + 0.022, -p + 0.035, p - 0.035, b, t)
            boite(l - 0.022, l - 0.004, -p + 0.035, p - 0.035, b, t)
        boite(-l + 0.03, l - 0.03, -p + 0.03, p - 0.03, 0.01, 0.028)              # le fond
        if quoi:
            boite(-l + 0.023, l - 0.023, -p + 0.023, p - 0.023, h - 0.11, h - 0.09)   # le faux fond sous les pains


# ---- les présentoirs en escalier derrière les vitrines ----------------------------------------------------------------

def presentoirs(piece):
    for nom, t0, t1 in F.PRESENTOIRS:
        def boite(a, b, o0, o1, bas, haut, nom=nom):
            bloc(piece, [F.facade(nom, a, o0), F.facade(nom, b, o0), F.facade(nom, b, o1), F.facade(nom, a, o1)],
                 Z + bas, Z + haut, CHENE)

        for haut, o0, o1 in F.MARCHES:
            boite(t0, t1, o0, o1, haut - 0.035, haut)                   # la planche
            boite(t0, t1, o1 - 0.015, o1, haut, haut + 0.035)           # son rebord, côté rue
            for t in (t0, (t0 + t1) / 2 - 0.02, t1 - 0.04):             # ses pieds
                boite(t, t + 0.04, o0, o0 + 0.04, 0.0, haut - 0.035)
                boite(t, t + 0.04, o1 - 0.04, o1, 0.0, haut - 0.035)


# ---- la porte d'angle : imposte à petits carreaux, panneau fixe à gauche, vantail fermé à droite ----------------------

def porte(piece):
    g, passe0, passe1, dr = F.PORTE_AVANT

    def barre(t0, t1, b, h, o0=0.06, o1=0.13, mat=VERT):
        bloc(piece, [F.facade("pan", t0, o0), F.facade("pan", t1, o0), F.facade("pan", t1, o1), F.facade("pan", t0, o1)],
             Z + b, Z + h, mat)

    barre(g, dr, 2.44, 2.56, 0.04, 0.16)                        # la traverse et le haut de l'imposte
    barre(g, dr, 3.22, 3.34, 0.04, 0.16)
    n = 6
    for i in range(n + 1):
        t = g + (dr - g - 0.05) * i / n
        barre(t, t + 0.05, 2.56, 3.22)
    barre(g, dr, 2.87, 2.91)
    for t0, t1 in ((g, passe0), (passe1, dr)):                  # les deux panneaux vitrés à soubassement
        barre(t0, t0 + 0.08, 0.0, 2.44)
        barre(t1 - 0.08, t1, 0.0, 2.44)
        barre(t0 + 0.08, t1 - 0.08, 0.02, 0.16)
        barre(t0 + 0.08, t1 - 0.08, 0.16, 0.86, 0.07, 0.10)     # le panneau plein
        barre(t0 + 0.14, t1 - 0.14, 0.24, 0.78, 0.10, 0.115)    # sa plate-bande
        barre(t0 + 0.08, t1 - 0.08, 0.86, 0.98)
        for z in (1.46, 1.94):
            barre(t0 + 0.08, t1 - 0.08, z, z + 0.035)
        if t1 - t0 > 0.6:
            barre((t0 + t1) / 2 - 0.018, (t0 + t1) / 2 + 0.018, 0.98, 2.44)
    barre(passe1 + 0.10, passe1 + 0.13, 0.98, 1.24, 0.13, 0.17, LAITON)          # la poignée


# ---- les deux angles arrondis : assises de pierre et corniches, du bandeau au toit -----------------------------------

def arc(a, b, o, rayon):
    """Le congé entre les façades a et b décalées de o vers la rue : (centre, angle de départ, angle d'arrivée)."""
    (_, _, n1), (_, _, n2) = F.FACADES[a], F.FACADES[b]
    a1, a2 = math.atan2(n1[1], n1[0]), math.atan2(n2[1], n2[0])
    ecart = (a2 - a1 + math.pi) % (2 * math.pi) - math.pi
    bx, by = n1[0] + n2[0], n1[1] + n2[1]
    norme = math.hypot(bx, by)
    bx, by = bx / norme, by / norme
    # le coin des deux droites décalées : le coin des murs, avancé de o / cos(demi-angle) suivant la bissectrice
    coin = F.facade(b, 0.0, 0.0)
    demi = abs(ecart) / 2
    cx, cy = coin[0] + bx * o / math.cos(demi), coin[1] + by * o / math.cos(demi)
    return (cx - bx * rayon / math.cos(demi), cy - by * rayon / math.cos(demi)), a1, a1 + ecart


def angles(piece, o=0.75, rayon=2.6):
    for a, b in (("rue", "pan"), ("pan", "marche")):
        centre, a1, a2 = arc(a, b, o, rayon)

        def point(k, r, n=10, centre=centre, a1=a1, a2=a2):
            t = a1 + (a2 - a1) * k / n
            return F.monde(centre[0] + r * math.cos(t), centre[1] + r * math.sin(t))

        def dehors(k, centre=centre, a1=a1, a2=a2):
            t = a1 + (a2 - a1) * (k + 0.5) / 10
            p0, p1 = F.monde(*centre), F.monde(centre[0] + math.cos(t), centre[1] + math.sin(t))
            return (p1[0] - p0[0], p1[1] - p0[1], 0.0)

        def bande(r, b0, h0, mat=PIERRE, levre=None):
            for k in range(10):
                p, q = point(k, r), point(k + 1, r)
                piece.face([(*p, b0), (*q, b0), (*q, h0), (*p, h0)], mat, dehors(k))
                if levre:                                       # dessus et dessous d'une corniche
                    for z, vers in ((h0, 1.0), (b0, -1.0)):
                        piece.face([(*p, z), (*q, z), (*point(k + 1, levre), z), (*point(k, levre), z)], mat, (0.0, 0.0, vers))

        z = 4.45
        while z < 16.85:                                        # les assises et leurs joints creux
            haut = min(z + 0.40, 16.85)
            bande(rayon, z, haut)
            bande(rayon - 0.025, haut, haut + 0.018)
            z = haut + 0.018
        for bas, haut in ((4.38, 4.60), (7.47, 7.62), (10.57, 10.72), (13.67, 13.82), (16.82, 17.12)):
            bande(rayon + 0.13, Z + bas, Z + haut, levre=rayon - 0.03)
        for k, ou in ((0, a1), (10, a2)):                       # les deux joues, jusqu'au nu des étages
            p, q = point(k, rayon), point(k, rayon - 0.24)
            (ux, uy) = (-math.sin(ou), math.cos(ou))
            s = -1.0 if k == 0 else 1.0
            v0, v1 = F.monde(0, 0), F.monde(ux * s, uy * s)
            piece.face([(*p, 4.45), (*q, 4.45), (*q, 16.85), (*p, 16.85)], PIERRE, (v1[0] - v0[0], v1[1] - v0[1], 0.0))


def main():
    C.scene_vide()
    coll = C.collection("DA5")
    pieces = {"VN_Fournil_Etals": MA.Piece(), "VN_Fournil_Porte": MA.Piece(), "VN_Fournil_Angles": MA.Piece()}
    cagettes(pieces["VN_Fournil_Etals"])
    presentoirs(pieces["VN_Fournil_Etals"])
    porte(pieces["VN_Fournil_Porte"])
    angles(pieces["VN_Fournil_Angles"])
    os.makedirs(SORTIE, exist_ok=True)
    for nom, piece in pieces.items():
        for n in piece.noms:        # seuls les noms comptent : Unreal pose ses matières MI_<nom>
            C.MATIERES.setdefault(n, ("#8C8C8C", 0.8, 0.0))
        C.exporter_fbx([piece.objet(nom, coll)], os.path.join(SORTIE, nom + ".fbx"))
        print(f"{nom} : {len(piece.f)} faces, matières {piece.noms}")


if __name__ == "__main__":
    main()
