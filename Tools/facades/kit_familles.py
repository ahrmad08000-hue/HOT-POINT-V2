"""Les autres familles d'immeubles du kit de façades stylisées (fiche TASKS/TF1-facades-stylisees.md, demande du chef du 13/11) :
immeuble moderne, barre de cité, entrepôt. Le petit commerce bas se fait avec les pièces du centre (un rez-de-chaussée et son toit).
Même méthode que kit.py (boîtes chanfreinées, couleur et ombre de contact dans les sommets, une seule matière), toujours sans
balcons. Chargé par kit.py : `pieces(K)` rend les fabriques, K étant le module kit (Piece, couleurs, menuiserie...).

Grilles : moderne 3,0 x 3,1 m, rez-de-chaussée 4,5 m (comme le centre) ; cité 3,0 x 2,8 m, rez-de-chaussée 3,0 m (profil CITE de
batiments.py) ; entrepôt : travée de 3,0 m sur 6,0 m de haut, étirée en hauteur par l'instance.
"""
import immeuble as IM

W = IM.TRAVEE
SOMBRE = (0.17, 0.19, 0.22)        # menuiseries et cadres d'aluminium sombre
BOIS = (0.73, 0.47, 0.29)          # lames de bois (image 3 de ROB RUN)
BOIS_FOND = (0.33, 0.21, 0.14)
BETON = (0.72, 0.70, 0.66)
PX0, PX1 = IM.PORTE_X0, IM.PORTE_X1


def _alu(K):
    return dict(rug=0.4, metal=0.5, ch=0.012, seg=1)


def _lames(K, p, x0, x1, z0, z1, pas=0.22):
    """Lames de bois verticales sur fond sombre."""
    p.mur(x0, z0, x1, z1, c=BOIS_FOND, teinte=0, rug=0.8)
    n = max(1, int(round((x1 - x0) / pas)))
    for i in range(n):
        xa = x0 + (x1 - x0) * i / n + 0.03
        p.boite(xa, -0.07, z0 + 0.02, xa + (x1 - x0) / n - 0.06, 0.01, z1 - 0.02, BOIS, rug=0.6, ch=0.015, seg=1)


# -------------------------------------------------------------------- immeuble moderne

def mod_etage_baie(K):
    """Grande baie de 2,3 x 2,0 m dans un cadre sombre saillant de 30 cm (il porte ombre), allège de la couleur de l'immeuble."""
    p = K.Piece("Mod_Etage_Baie")
    xa, xb, za, zb = 0.35, 2.65, 0.78, 2.78
    p.mur(0, 0, W, IM.ETAGE, trous=[(xa, za, xb, zb)], c=K.BLANC, teinte=0)
    K.tableaux(p, xa, za, xb, zb, 0.22, c=SOMBRE, bas=True)
    K.menuiserie(p, xa, za, xb, zb, 0.19, c=SOMBRE, meneau=False, e=0.06, store_int=True)
    for x in (xa + (xb - xa) / 3, xa + 2 * (xb - xa) / 3):
        p.boite(x - 0.025, 0.14, za + 0.06, x + 0.025, 0.22, zb - 0.06, SOMBRE, **_alu(K))
    k = dict(rug=0.4, metal=0.5, ch=0.02)
    p.boite(xa - 0.09, -0.30, zb, xb + 0.09, 0.02, zb + 0.09, SOMBRE, **k)          # casquette
    p.boite(xa - 0.09, -0.30, za - 0.09, xb + 0.09, 0.02, za, SOMBRE, **k)         # appui
    p.boite(xa - 0.09, -0.30, za, xa, 0.02, zb, SOMBRE, **k)
    p.boite(xb, -0.30, za, xb + 0.09, 0.02, zb, SOMBRE, **k)
    p.boite(xa, -0.035, 0.10, xb, 0.02, za - 0.13, K.TEINTE, teinte=1, rug=0.6, ch=0.02)     # allège colorée
    p.coulures.append((xa - 0.09, xb + 0.09, za - 0.09, 0.5, 0.10))
    return p


def mod_etage_plein(K):
    p = K.Piece("Mod_Etage_Plein")
    p.mur(0, 0, W, IM.ETAGE, c=K.BLANC, teinte=0)
    return p


def mod_etage_lames(K):
    """Travée habillée de lames de bois, avec une fenêtre haute et étroite : la bande verticale qui signe la façade."""
    p = K.Piece("Mod_Etage_Lames")
    xa, xb, za, zb = 1.05, 1.95, 0.45, 2.85
    _lames(K, p, 0, xa - 0.08, 0, IM.ETAGE)
    _lames(K, p, xb + 0.08, W, 0, IM.ETAGE)
    p.mur(xa - 0.08, 0, xb + 0.08, za, c=BOIS_FOND, teinte=0)
    p.mur(xa - 0.08, zb, xb + 0.08, IM.ETAGE, c=BOIS_FOND, teinte=0)
    K.tableaux(p, xa, za, xb, zb, 0.20, c=SOMBRE, bas=True)
    K.menuiserie(p, xa, za, xb, zb, 0.17, c=SOMBRE, meneau=False, e=0.06, store_int=True)
    for x0, x1 in ((xa - 0.08, xa), (xb, xb + 0.08)):
        p.boite(x0, -0.10, za - 0.08, x1, 0.02, zb + 0.08, SOMBRE, rug=0.4, metal=0.5, ch=0.015)
    p.boite(xa - 0.08, -0.10, zb, xb + 0.08, 0.02, zb + 0.08, SOMBRE, rug=0.4, metal=0.5, ch=0.015)
    p.boite(xa - 0.08, -0.10, za - 0.08, xb + 0.08, 0.02, za, SOMBRE, rug=0.4, metal=0.5, ch=0.015)
    return p


def mod_rdc_haut(K, p):
    """Bandeau du rez-de-chaussée moderne : bande claire, filet de la couleur d'accent, auvent mince de 1,3 m."""
    p.mur(0, 3.90, W, IM.RDC, c=K.BLANC, teinte=0, pas=0.2)
    p.boite(0, -0.03, 3.90, W, 0.02, 4.02, K.TEINTE, teinte=2, rug=0.5, ch=0.01, seg=1, axes="x")
    p.boite(0, -1.30, 3.74, W, 0.02, 3.88, SOMBRE, rug=0.4, metal=0.5, ch=0.03, axes="x")
    p.boite(0, -1.32, 3.78, W, -1.28, 3.84, K.TEINTE, teinte=2, rug=0.5, ch=0)


def mod_rdc_vitrine(K):
    """Vitrine toute hauteur (2,8 x 3,55 m) à cadre sombre : la vitre transparente est une pièce à part."""
    p = K.Piece("Mod_RDC_Vitrine")
    mod_rdc_haut(K, p)
    p.boite(0, -0.03, 0, W, 0.20, 0.15, SOMBRE, rug=0.5, metal=0.4, ch=0.015, axes="x")
    K.menuiserie(p, 0.0, 0.15, W, 3.74, 0.16, c=SOMBRE, meneau=False, e=0.08, verre=False)
    return p


def mod_rdc_porte(K):
    """Entrée vitrée : baie libre de 1,30 x 2,50 m entre deux vitres fixes, imposte, encadrement de lames de bois."""
    p = K.Piece("Mod_RDC_Porte")
    mod_rdc_haut(K, p)
    for xa, xb in ((0.0, PX0), (PX1, W)):
        p.boite(xa, -0.03, 0, xb, 0.20, 0.15, SOMBRE, rug=0.5, metal=0.4, ch=0.015)
        K.menuiserie(p, xa, 0.15, xb, 3.74, 0.16, c=SOMBRE, meneau=False, e=0.08, verre=False)
    K.menuiserie(p, PX0, 2.50, PX1, 3.74, 0.16, c=SOMBRE, meneau=False, e=0.08, verre=False)
    p.boite(PX0 - 0.02, -0.12, -0.02, PX1 + 0.02, 0.40, 0.03, K.SOCLE, rug=0.7, ch=0.015)
    return p


def mod_rdc_plein(K):
    p = K.Piece("Mod_RDC_Plein")
    p.mur(0, 3.90, W, IM.RDC, c=K.BLANC, teinte=0, pas=0.2)
    p.boite(0, -0.03, 3.90, W, 0.02, 4.02, K.TEINTE, teinte=2, rug=0.5, ch=0.01, seg=1, axes="x")
    p.boite(0, -0.06, 0, W, 0.02, 0.30, BETON, rug=0.8, ch=0.02, axes="x")
    _lames(K, p, 0, W, 0.30, 3.90)
    return p


def mod_bandeau(K):
    p = K.Piece("Mod_Bandeau")
    p.boite(0, -0.08, -0.09, W, 0.02, 0.09, K.BLANC, rug=0.7, ch=0.02, axes="x")
    return p


def mod_couronnement(K, angle=False):
    """Acrotère lisse et couvertine sombre (même hauteur que celle du centre : 1,30 m, pour le toit et l'escalier)."""
    p = K.Piece("Mod_Couronnement_Angle" if angle else "Mod_Couronnement")
    h = IM.H_COURONNEMENT
    if angle:
        p.boite(-0.06, -0.06, h - 0.07, 0.31, 0.31, h, SOMBRE, rug=0.4, metal=0.5, ch=0.015)
        return p
    p.boite(0, 0.0, 0.0, W, 0.25, h - 0.07, K.BLANC, rug=0.9, ch=0)
    p.boite(0, -0.06, h - 0.07, W, 0.31, h, SOMBRE, rug=0.4, metal=0.5, ch=0.015, axes="x")
    p.boite(0, -0.03, 0.0, W, 0.02, 0.10, K.TEINTE, teinte=2, rug=0.5, ch=0.01, seg=1, axes="x")
    return p


# -------------------------------------------------------------------- barre de cité

H_CITE, H_CITE_RDC = 2.8, 3.0


def _joints(K, p, h):
    """Joints creux des panneaux de béton : un trait vertical à gauche, le nez de dalle en bas."""
    p.boite(-0.012, -0.004, 0.0, 0.012, 0.012, h, K.JOINT, rug=0.9, ch=0, ao=False)
    p.boite(0, -0.05, -0.07, W, 0.02, 0.07, K.BLANC, rug=0.8, ch=0.02, axes="x")


def cite_etage(K):
    """Panneau de béton teinté, fenêtre en bande de 2,0 x 1,3 m, allège de la couleur d'accent (c'est elle qui égaie la barre)."""
    p = K.Piece("Cite_Etage")
    xa, xb, za, zb = 0.5, 2.5, 1.0, 2.3
    p.mur(0, 0, W, H_CITE, trous=[(xa, za, xb, zb)])
    K.tableaux(p, xa, za, xb, zb, 0.20)
    K.menuiserie(p, xa, za, xb, zb, 0.17, meneau=True, store_int=True)
    p.boite(xa - 0.06, -0.10, za - 0.07, xb + 0.06, 0.20, za, K.BLANC, rug=0.7, ch=0.02)
    p.boite(xa, -0.045, 0.16, xb, 0.02, za - 0.12, K.TEINTE, teinte=2, rug=0.6, ch=0.02)
    p.coulures.append((xa - 0.06, xb + 0.06, za - 0.07, 0.6, 0.15))
    _joints(K, p, H_CITE)
    return p


def cite_etage_plein(K):
    p = K.Piece("Cite_Etage_Plein")
    p.mur(0, 0, W, H_CITE)
    _joints(K, p, H_CITE)
    return p


def cite_rdc(K, hall=False):
    """Rez-de-chaussée de 3,0 m : soubassement sombre, petite fenêtre haute ; ou le hall : baie libre de 1,30 x 2,15 m et auvent."""
    p = K.Piece("Cite_Hall" if hall else "Cite_RDC")
    if hall:
        zl = 2.25
        p.mur(0, 0, W, H_CITE_RDC, trous=[(PX0, 0, PX1, zl)])
        K.tableaux(p, PX0, 0, PX1, zl, 0.22)
        p.boite(0, -0.06, 0, PX0 - 0.14, 0.02, 0.45, BETON, rug=0.85, ch=0.02, axes="x")
        p.boite(PX1 + 0.14, -0.06, 0, W, 0.02, 0.45, BETON, rug=0.85, ch=0.02, axes="x")
        for x0, x1 in ((PX0 - 0.14, PX0), (PX1, PX1 + 0.14)):
            p.boite(x0, -0.10, 0, x1, 0.02, zl, K.BLANC, rug=0.7, ch=0.03)
        p.boite(PX0 - 0.14, -0.10, zl, PX1 + 0.14, 0.02, zl + 0.14, K.BLANC, rug=0.7, ch=0.03)
        p.boite(PX0 - 0.55, -1.20, zl + 0.14, PX1 + 0.55, 0.02, zl + 0.28, K.TEINTE, teinte=2, rug=0.5, ch=0.035)   # auvent
        p.boite(PX0 - 0.05, -0.30, -0.02, PX1 + 0.05, 0.40, 0.04, K.SOCLE, rug=0.7, ch=0.02)
    else:
        xa, xb, za, zb = 0.8, 2.2, 1.75, 2.45
        p.mur(0, 0, W, H_CITE_RDC, trous=[(xa, za, xb, zb)])
        K.tableaux(p, xa, za, xb, zb, 0.20, bas=True)
        K.menuiserie(p, xa, za, xb, zb, 0.17, meneau=True)
        p.boite(0, -0.06, 0, W, 0.02, 0.45, BETON, rug=0.85, ch=0.02, axes="x")
    p.boite(-0.012, -0.004, 0.45, 0.012, 0.012, H_CITE_RDC, K.JOINT, rug=0.9, ch=0, ao=False)
    return p


def cite_couronnement(K, angle=False):
    p = K.Piece("Cite_Couronnement_Angle" if angle else "Cite_Couronnement")
    h = IM.H_COURONNEMENT
    if angle:
        p.boite(-0.07, -0.07, h - 0.09, 0.32, 0.32, h, K.BLANC, rug=0.7, ch=0.02)
        return p
    p.boite(0, -0.05, -0.07, W, 0.02, 0.07, K.BLANC, rug=0.8, ch=0.02, axes="x")
    p.boite(0, 0.0, 0.07, W, 0.25, h - 0.09, K.TEINTE, teinte=1, rug=0.9, ch=0)
    p.boite(0, -0.07, h - 0.09, W, 0.32, h, K.BLANC, rug=0.7, ch=0.02, axes="x")
    return p


# -------------------------------------------------------------------- entrepôt

H_ENT = 6.0


def _bardage(K, p, z0=1.0, z1=H_ENT, trous=()):
    """Bardage d'acier à nervures verticales (couleur de l'entrepôt), sur un soubassement de béton d'un mètre."""
    p.mur(0, z0, W, z1, trous=list(trous), rug=0.5, pas=0.5)
    n = 12
    for i in range(n):
        xa = W * i / n + 0.07
        for za, zb in _hors(trous, xa, xa + 0.11, z0, z1):
            p.boite(xa, -0.045, za, xa + 0.11, 0.01, zb, K.TEINTE, teinte=1, rug=0.5, metal=0.3, ch=0.012, seg=1, axes="z")
    p.boite(0, -0.05, 0, W, 0.02, z0, BETON, rug=0.85, ch=0.025, axes="x")
    p.boite(0, -0.10, z1 - 0.22, W, 0.02, z1, SOMBRE, rug=0.4, metal=0.5, ch=0.02, axes="x")       # rive du toit


def _hors(trous, xa, xb, z0, z1):
    """Les morceaux de [z0, z1] que la nervure [xa, xb] peut occuper sans passer devant un trou (x0, z0, x1, z1)."""
    morceaux = [(z0, z1)]
    for tx0, tz0, tx1, tz1 in trous:
        if xb <= tx0 or xa >= tx1:
            continue
        suite = []
        for a, b in morceaux:
            if tz0 > a:
                suite.append((a, min(b, tz0)))
            if tz1 < b:
                suite.append((max(a, tz1), b))
        morceaux = [(a, b) for a, b in suite if b - a > 0.05]
    return morceaux


def ent_mur(K, fenetres=False):
    p = K.Piece("Ent_Mur_Fenetres" if fenetres else "Ent_Mur")
    if fenetres:
        t = (0.30, 4.30, 2.70, 5.30)
        _bardage(K, p, trous=[t])
        K.tableaux(p, t[0], t[1], t[2], t[3], 0.14, c=SOMBRE, bas=True)
        K.menuiserie(p, t[0], t[1], t[2], t[3], 0.11, c=SOMBRE, meneau=True, e=0.06)
    else:
        _bardage(K, p)
    return p


def ent_porte_camion(K):
    """Porte de quai : rideau à lames de la couleur d'accent (2,6 x 4,2 m), cadre sombre, chasse-roues de béton."""
    p = K.Piece("Ent_Porte_Camion")
    t = (0.20, 0.0, 2.80, 4.20)
    _bardage(K, p, z0=0.0, trous=[t])
    for x0, x1 in ((0.0, 0.20), (2.80, W)):
        p.boite(x0, -0.05, 0, x1, 0.02, 1.0, BETON, rug=0.85, ch=0.02)
    k = dict(rug=0.4, metal=0.5, ch=0.02)
    p.boite(t[0] - 0.10, -0.09, 0, t[0], 0.20, t[3], SOMBRE, **k)
    p.boite(t[2], -0.09, 0, t[2] + 0.10, 0.20, t[3], SOMBRE, **k)
    p.boite(t[0] - 0.10, -0.09, t[3], t[2] + 0.10, 0.20, t[3] + 0.30, SOMBRE, **k)
    n = 16
    for j in range(n):                                       # lames du rideau
        za = t[3] * j / n
        p.boite(t[0], 0.10, za + 0.01, t[2], 0.16, za + t[3] / n - 0.01, K.TEINTE, teinte=2, rug=0.45, metal=0.3, ch=0.02, seg=1,
                axes="x")
    for x in (t[0] - 0.22, t[2] + 0.06):                     # chasse-roues
        p.boite(x, -0.30, 0, x + 0.16, -0.10, 0.55, BETON, rug=0.85, ch=0.04)
    return p


def ent_porte_service(K):
    """Porte de service : baie libre de 1,30 x 2,15 m (les vantaux d'acier sont des pièces à part), auvent court."""
    p = K.Piece("Ent_Porte_Service")
    t = (PX0, 0.0, PX1, 2.15)
    _bardage(K, p, z0=0.0, trous=[t])
    for x0, x1 in ((0.0, t[0]), (t[2], W)):
        p.boite(x0, -0.05, 0, x1, 0.02, 1.0, BETON, rug=0.85, ch=0.02)
    K.tableaux(p, t[0], 0, t[2], t[3], 0.16, c=SOMBRE)
    k = dict(rug=0.4, metal=0.5, ch=0.02)
    p.boite(t[0] - 0.08, -0.08, 0, t[0], 0.02, t[3], SOMBRE, **k)
    p.boite(t[2], -0.08, 0, t[2] + 0.08, 0.02, t[3], SOMBRE, **k)
    p.boite(t[0] - 0.08, -0.08, t[3], t[2] + 0.08, 0.02, t[3] + 0.08, SOMBRE, **k)
    p.boite(t[0] - 0.30, -0.80, t[3] + 0.20, t[2] + 0.30, 0.02, t[3] + 0.30, K.TEINTE, teinte=2, rug=0.5, ch=0.03)
    p.boite(t[0] - 0.05, -0.25, -0.02, t[2] + 0.05, 0.30, 0.04, K.SOCLE, rug=0.7, ch=0.02)
    return p


def porte_acier(K):
    """Vantail d'acier de 0,645 m (porte de service à deux vantaux) : pivot à la charnière, vers +X."""
    p = K.Piece("Porte_Acier")
    p.boite(0, -0.025, 0.05, 0.645, 0.025, 2.14, K.gris(0.70), teinte=2, rug=0.45, metal=0.3, ch=0.012, seg=1)
    p.boite(0.08, -0.035, 1.25, 0.565, 0.035, 1.95, K.gris(0.84), teinte=2, rug=0.45, metal=0.3, ch=0.012, seg=1)
    p.cylindre((0.57, 0, 1.05), 0.03, 0.14, K.LAITON, axe="y", rug=0.3, metal=0.8)
    return p


# -------------------------------------------------------------------- lieux à braquer : portes étroites, banque, armurerie

LP = 1.6                               # largeur d'un module de porte étroite (baie libre de 1,30 m)


def _bande_enseigne(K, p, l):
    """Le haut d'une devanture sur l m (comme kit.devanture_haut et kit.rdc_haut, pour un module étroit)."""
    p.mur(0, 4.07, l, IM.RDC, pas=0.15)
    p.coulures.append((0.0, l, IM.RDC, 0.43, 0.14))
    p.boite(0, -0.13, 3.10, l, 0.03, 3.95, K.gris(0.62), teinte=2, rug=0.5, ch=0.03, axes="x")
    p.boite(0, -0.16, 3.24, l, -0.10, 3.82, K.BLANC, rug=0.6, ch=0.02, axes="x")
    p.boite(0, -0.25, 3.95, l, 0.03, 4.07, K.BLANC, rug=0.7, ch=0.03, axes="x")


def _assises(K, p, x0, x1, z0, z1, trou=None, n=7):
    """Assises de pierre à joints creux sur [x0, x1] x [z0, z1] ; trou = (x0, z0, x1, z1) laissé libre."""
    p.mur(x0, 0, x1, z1, trous=[trou] if trou else (), c=K.JOINT, teinte=0)
    h = (z1 - z0) / n
    for k in range(n):
        za, zb = z0 + k * h, z0 + (k + 1) * h
        d = 0.0 if k % 2 == 0 else 0.75
        xs = [x0]
        x = x0 + 1.5 - d
        while x < x1 - 0.3:
            if x > x0 + 0.3:
                xs.append(x)
            x += 1.5
        xs.append(x1)
        for xa, xb in zip(xs, xs[1:]):
            morceaux = [(xa, xb)]
            if trou and zb > trou[1] + 0.02 and za < trou[3] - 0.02:
                morceaux = [(xa, min(xb, trou[0])), (max(xa, trou[2]), xb)]
            for ma, mb in morceaux:
                if mb - ma > 0.12:
                    p.boite(ma + 0.012, -0.06, za + 0.012, mb - 0.012, 0.03, zb - 0.012, K.PIERRE, rug=0.8, ch=0.03)


def rdc_porte_etroite(K):
    """Porte de commerce en module de 1,6 m (baie libre de 1,30 x 2,50 m) : se pose n'importe où le long d'une devanture."""
    p = K.Piece("RDC_Porte_Etroite")
    _bande_enseigne(K, p, LP)
    for x0, x1 in ((0.0, 0.15), (LP - 0.15, LP)):
        p.boite(x0, -0.05, 0, x1, 0.22, 3.10, K.gris(0.62), teinte=2, rug=0.5, ch=0.025)
    K.menuiserie(p, 0.15, 2.50, LP - 0.15, 3.10, 0.16, c=K.gris(0.50), teinte=2, meneau=False, e=0.09, verre=False)
    p.boite(0.13, -0.12, -0.02, LP - 0.13, 0.40, 0.03, K.SOCLE, rug=0.7, ch=0.015)
    return p


def rdc_service_etroite(K):
    """Porte de service en module de 1,6 m (baie libre de 1,30 x 2,30 m), dans un mur de pierre."""
    p = K.Piece("RDC_Service_Etroite")
    t = (0.15, 0.0, LP - 0.15, 2.30)
    p.mur(0, 4.07, LP, IM.RDC, pas=0.15)
    _assises(K, p, 0, LP, 0.0, 4.07, trou=(t[0] - 0.10, 0.0, t[2] + 0.10, t[3] + 0.12))
    K.tableaux(p, t[0], 0, t[2], t[3], 0.16, c=SOMBRE)
    k = dict(rug=0.4, metal=0.5, ch=0.02)
    p.boite(t[0] - 0.10, -0.09, 0, t[0], 0.02, t[3], SOMBRE, **k)
    p.boite(t[2], -0.09, 0, t[2] + 0.10, 0.02, t[3], SOMBRE, **k)
    p.boite(t[0] - 0.10, -0.09, t[3], t[2] + 0.10, 0.02, t[3] + 0.12, SOMBRE, **k)
    p.boite(t[0] - 0.05, -0.25, -0.02, t[2] + 0.05, 0.30, 0.04, K.SOCLE, rug=0.7, ch=0.02)
    return p


def rdc_porte_large(K):
    """Grande porte (banque) : baie libre de 2,40 x 3,00 m entre deux pilastres, entablement, perron."""
    p = K.Piece("RDC_Porte_Large")
    t = (0.30, 0.0, W - 0.30, 3.00)
    p.mur(0, 0, W, IM.RDC, trous=[t], c=K.PIERRE, teinte=0)
    K.tableaux(p, t[0], 0, t[2], t[3], 0.30)
    k = dict(rug=0.7, ch=0.04)
    p.boite(0.02, -0.20, 0, t[0], 0.03, t[3], K.BLANC, **k)
    p.boite(t[2], -0.20, 0, W - 0.02, 0.03, t[3], K.BLANC, **k)
    p.boite(0.0, -0.26, t[3], W, 0.03, t[3] + 0.42, K.BLANC, **k)
    p.boite(-0.04, -0.34, t[3] + 0.42, W + 0.04, 0.03, t[3] + 0.54, K.BLANC, rug=0.7, ch=0.03)
    p.boite(0.35, -0.03, t[3] + 0.08, W - 0.35, -0.27, t[3] + 0.34, K.TEINTE, teinte=2, rug=0.5, ch=0.02)     # cartouche
    p.boite(-0.10, -0.80, -0.02, W + 0.10, 0.35, 0.05, K.SOCLE, rug=0.7, ch=0.02)                              # perron
    return p


def rdc_service_large(K):
    """Passage de service de 3,00 x 3,00 m (porte de derrière de la banque, entrée de la cour du commissariat) : module de 3,6 m."""
    p = K.Piece("RDC_Service_Large")
    l = 3.6
    t = (0.30, 0.0, l - 0.30, 3.00)
    p.mur(0, 4.07, l, IM.RDC, pas=0.15)
    _assises(K, p, 0, l, 0.0, 4.07, trou=(t[0] - 0.14, 0.0, t[2] + 0.14, t[3] + 0.20))
    K.tableaux(p, t[0], 0, t[2], t[3], 0.25, c=SOMBRE)
    k = dict(rug=0.4, metal=0.5, ch=0.025)
    p.boite(t[0] - 0.14, -0.10, 0, t[0], 0.02, t[3], SOMBRE, **k)
    p.boite(t[2], -0.10, 0, t[2] + 0.14, 0.02, t[3], SOMBRE, **k)
    p.boite(t[0] - 0.14, -0.10, t[3], t[2] + 0.14, 0.02, t[3] + 0.20, SOMBRE, **k)
    for x in (t[0] - 0.30, t[2] + 0.12):                     # chasse-roues
        p.boite(x, -0.32, 0, x + 0.18, -0.10, 0.55, BETON, rug=0.85, ch=0.04)
    return p


def banque_fenetre(K):
    """Travée de banque ou de commissariat : mur de pierre, haute fenêtre à barreaux (on n'entre pas par là)."""
    p = K.Piece("Banque_Fenetre")
    t = (0.90, 1.10, 2.10, 3.45)
    p.mur(0, 4.07, W, IM.RDC, pas=0.15)
    p.coulures.append((0.0, W, IM.RDC, 0.43, 0.14))
    _assises(K, p, 0, W, 0.55, 4.07, trou=(t[0] - 0.20, t[1] - 0.15, t[2] + 0.20, t[3] + 0.27))
    p.boite(0, -0.10, 0, W, 0.03, 0.55, K.SOCLE, rug=0.8, ch=0.035, axes="x")
    K.tableaux(p, t[0], t[1], t[2], t[3], 0.30)
    K.menuiserie(p, t[0], t[1], t[2], t[3], 0.27, traverse=t[1] + (t[3] - t[1]) * 0.72)
    k = dict(rug=0.7, ch=0.035)
    p.boite(t[0] - 0.20, -0.10, t[1], t[0], 0.03, t[3], K.BLANC, **k)
    p.boite(t[2], -0.10, t[1], t[2] + 0.20, 0.03, t[3], K.BLANC, **k)
    p.boite(t[0] - 0.27, -0.14, t[3], t[2] + 0.27, 0.03, t[3] + 0.27, K.BLANC, **k)
    p.boite(t[0] - 0.31, -0.25, t[1] - 0.15, t[2] + 0.31, 0.30, t[1], K.BLANC, rug=0.7, ch=0.04)
    b = dict(rug=0.4, metal=0.6, ch=0, ao=False)
    for i in range(7):                                       # barreaux
        x = t[0] + 0.08 + i * (t[2] - t[0] - 0.16) / 6
        p.boite(x - 0.016, 0.05, t[1], x + 0.016, 0.082, t[3], K.FER, **b)
    for z in (t[1] + 0.35, (t[1] + t[3]) / 2, t[3] - 0.35):
        p.boite(t[0], 0.045, z - 0.02, t[2], 0.087, z + 0.02, K.FER, **b)
    return p


def banque_fronton(K):
    """Fronton triangulaire de 6,8 m (pivot au milieu de sa base, sur le mur) : la banque se reconnaît de loin."""
    p = K.Piece("Banque_Fronton")
    p.boite(-3.5, -0.45, 0.0, 3.5, 0.30, 0.18, K.BLANC, rug=0.7, ch=0.04)
    p.boite(-3.4, -0.36, 0.18, 3.4, 0.30, 1.60, K.BLANC, rug=0.7, ch=0.04, effile=(1.0, 0.04))
    p.boite(-2.75, -0.40, 0.34, 2.75, -0.30, 1.28, K.TEINTE, teinte=2, rug=0.5, ch=0.02, effile=(1.0, 0.05))
    return p


def grille_vitrine(K):
    """Grille de fer devant une vitrine (armurerie) : se pose sur une travée RDC_Vitrine."""
    p = K.Piece("Grille_Vitrine")
    b = dict(rug=0.4, metal=0.6, ch=0, ao=False)
    x0, x1, z0, z1 = 0.31, W - 0.31, 0.60, 3.04
    for i in range(17):
        x = x0 + i * (x1 - x0) / 16
        p.boite(x - 0.014, 0.02, z0, x + 0.014, 0.05, z1, K.FER, **b)
    for z in (z0 + 0.25, (z0 + z1) / 2, z1 - 0.25):
        p.boite(x0, 0.015, z - 0.02, x1, 0.055, z + 0.02, K.FER, **b)
    return p


# -------------------------------------------------------------------- maison : porte, garage, toit de tuiles, clôture

def hab_porte(K):
    """Porte de maison ou d'immeuble d'habitation (travée de 3,0 x 3,1 m) : baie libre de 1,30 x 2,25 m, encadrement, marquise."""
    p = K.Piece("Hab_Porte")
    zl = 2.25
    p.mur(0, 0, W, IM.ETAGE, trous=[(PX0, 0, PX1, zl)])
    K.tableaux(p, PX0, 0, PX1, zl, 0.24)
    k = dict(rug=0.7, ch=0.035)
    p.boite(PX0 - 0.20, -0.10, 0, PX0, 0.03, zl, K.BLANC, **k)
    p.boite(PX1, -0.10, 0, PX1 + 0.20, 0.03, zl, K.BLANC, **k)
    p.boite(PX0 - 0.27, -0.13, zl, PX1 + 0.27, 0.03, zl + 0.25, K.BLANC, **k)
    p.boite(PX0 - 0.45, -0.85, zl + 0.25, PX1 + 0.45, 0.03, zl + 0.36, K.TEINTE, teinte=2, rug=0.5, ch=0.035)
    p.boite(PX0 - 0.05, -0.32, -0.02, PX1 + 0.05, 0.45, 0.05, K.SOCLE, rug=0.7, ch=0.02)
    return p


def garage_porte(K):
    """Porte de garage sectionnelle de la couleur d'accent (2,5 x 2,3 m) : une voiture à voler derrière."""
    p = K.Piece("Garage_Porte")
    t = (0.25, 0.0, W - 0.25, 2.30)
    p.mur(0, 0, W, IM.ETAGE, trous=[t])
    K.tableaux(p, t[0], 0, t[2], t[3], 0.16)
    k = dict(rug=0.7, ch=0.035)
    p.boite(t[0] - 0.16, -0.09, 0, t[0], 0.03, t[3], K.BLANC, **k)
    p.boite(t[2], -0.09, 0, t[2] + 0.16, 0.03, t[3], K.BLANC, **k)
    p.boite(t[0] - 0.22, -0.12, t[3], t[2] + 0.22, 0.03, t[3] + 0.22, K.BLANC, **k)
    n = 5
    for j in range(n):
        za = t[3] * j / n
        p.boite(t[0], 0.08, za + 0.012, t[2], 0.14, za + t[3] / n - 0.012, K.TEINTE, teinte=2, rug=0.45, ch=0.02, seg=1, axes="x")
    return p


TUILE_A, TUILE_B = (0.80, 0.42, 0.27), (0.70, 0.35, 0.22)


def toit_tuiles(K):
    """Toit à quatre pans de tuiles (un mètre carré de base, un mètre de haut, étiré par l'instance) : rangs de tuiles peints en
    bandes dans les sommets, dessous clair. Pivot au coin avant gauche de l'égout."""
    p = K.Piece("Toit_Tuiles")
    r = 0.30                                                 # recul du faîtage (croupes)
    coins = [(0, 0), (1, 0), (1, 1), (0, 1)]
    faitage = {0: ((r, 0.5), (1 - r, 0.5)), 1: ((1 - r, 0.5), (1 - r, 0.5)), 2: ((1 - r, 0.5), (r, 0.5)), 3: ((r, 0.5), (r, 0.5))}
    n = 30
    for k in range(4):
        a, b = coins[k], coins[(k + 1) % 4]
        fa, fb = faitage[k]
        for i in range(n):
            u0, u1 = i / n, (i + 1) / n
            e0 = (a[0] + (b[0] - a[0]) * u0, a[1] + (b[1] - a[1]) * u0, 0.0)
            e1 = (a[0] + (b[0] - a[0]) * u1, a[1] + (b[1] - a[1]) * u1, 0.0)
            h0 = (fa[0] + (fb[0] - fa[0]) * u0, fa[1] + (fb[1] - fa[1]) * u0, 1.0)
            h1 = (fa[0] + (fb[0] - fa[0]) * u1, fa[1] + (fb[1] - fa[1]) * u1, 1.0)
            pts = [e0, e1, h1, h0] if (h1[0] - h0[0]) ** 2 + (h1[1] - h0[1]) ** 2 > 1e-10 else [e0, e1, h0]
            m = ((e0[0] + e1[0]) / 2, (e0[1] + e1[1]) / 2)
            vers = (m[0] + (m[0] - 0.5) * 10, m[1] + (m[1] - 0.5) * 10, 10.0)
            p.quad(pts, TUILE_A if i % 2 == 0 else TUILE_B, vers, rug=0.85, ao=False)
    p.quad([(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)], K.BLANC, (0.5, 0.5, -10.0), rug=0.8, ao=False)
    return p


def cloture(K):
    """Clôture de jardin sur 3,0 m : muret de la couleur de la maison, lattes blanches, lisse ; pivot sur la limite du lot."""
    p = K.Piece("Cloture")
    p.boite(0, -0.10, 0, W, 0.10, 0.55, K.TEINTE, teinte=1, rug=0.9, ch=0.03, axes="x")
    p.boite(0, -0.13, 0.55, W, 0.13, 0.62, K.BLANC, rug=0.7, ch=0.02, axes="x")
    for i in range(12):
        x = 0.06 + i * 0.25
        p.boite(x, -0.025, 0.62, x + 0.13, 0.025, 1.36 + (0.05 if i % 2 else 0.0), K.BLANC, rug=0.7, ch=0.012, seg=1)
    p.boite(0, -0.04, 1.08, W, -0.02, 1.15, K.BLANC, rug=0.7, ch=0, ao=False)
    return p


def ent_haut(K):
    """Bande haute d'un entrepôt (3,0 m de bardage et la rive du toit), au-dessus des travées de 6,0 m."""
    p = K.Piece("Ent_Haut")
    p.mur(0, 0, W, 3.0, rug=0.5, pas=0.5)
    for i in range(12):
        xa = W * i / 12 + 0.07
        p.boite(xa, -0.045, 0.0, xa + 0.11, 0.01, 3.0, K.TEINTE, teinte=1, rug=0.5, metal=0.3, ch=0.012, seg=1, axes="z")
    p.boite(0, -0.10, 2.78, W, 0.02, 3.0, SOMBRE, rug=0.4, metal=0.5, ch=0.02, axes="x")
    return p


# -------------------------------------------------------------------- grands volumes : parking à étages (habillage)

def parking_rive(K):
    """Rive d'un niveau de parking à étages sur 3,0 m (niveaux de 3,2 m) : nez de dalle, garde-corps plein de la couleur du
    parking, filet d'accent. Habillage seulement : les dalles et les rampes où l'on roule restent celles de la carte."""
    p = K.Piece("Parking_Rive")
    p.boite(0, -0.12, -0.30, W, 0.30, 0.0, BETON, rug=0.85, ch=0.03, axes="x")
    p.boite(0, -0.06, 0.0, W, 0.16, 1.10, K.TEINTE, teinte=1, rug=0.9, ch=0.03, axes="x")
    p.boite(0, -0.09, 0.62, W, -0.05, 0.84, K.TEINTE, teinte=2, rug=0.5, ch=0.012, seg=1, axes="x")
    p.boite(0, -0.10, 1.10, W, 0.20, 1.18, K.BLANC, rug=0.7, ch=0.02, axes="x")
    return p


def parking_poteau(K):
    """Poteau de béton d'un niveau de parking (3,2 m), à poser entre deux travées."""
    p = K.Piece("Parking_Poteau")
    p.boite(-0.22, -0.02, 0.0, 0.22, 0.42, 3.2, BETON, rug=0.85, ch=0.04)
    return p


# -------------------------------------------------------------------- intérieur provisoire en pièces séparées

def interieur(K, nom):
    """Un mètre carré d'intérieur, étiré par l'instance : « Int_Mur » (pan de mur debout dans le plan du mur, vu de dedans),
    « Int_Sol », « Int_Plafond ». Les pans de mur s'arrêtent aux portes : on passe par toutes les portes d'un lieu (la coque d'un
    seul bloc, RDC_Coque, bouchait les portes de derrière : essai en jouant du 13/11)."""
    p = K.Piece(nom)
    if nom == "Int_Mur":
        p.quad([(0, 0, 0), (1, 0, 0), (1, 0, 1), (0, 0, 1)], K.MUR_INT, (0.5, 10.0, 0.5), rug=0.6, ao=False)
    elif nom == "Int_Sol":
        p.quad([(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)], K.PARQUET, (0.5, 0.5, 10.0), rug=0.5, ao=False)
    else:
        p.quad([(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)], K.hexa("#F4F0E8"), (0.5, 0.5, -10.0), rug=0.6, ao=False)
    return p


def pieces(K):
    return [lambda: mod_etage_baie(K), lambda: mod_etage_plein(K), lambda: mod_etage_lames(K), lambda: mod_rdc_vitrine(K),
            lambda: mod_rdc_porte(K), lambda: mod_rdc_plein(K), lambda: mod_bandeau(K), lambda: mod_couronnement(K),
            lambda: mod_couronnement(K, True),
            lambda: cite_etage(K), lambda: cite_etage_plein(K), lambda: cite_rdc(K), lambda: cite_rdc(K, True),
            lambda: cite_couronnement(K), lambda: cite_couronnement(K, True),
            lambda: ent_mur(K), lambda: ent_mur(K, True), lambda: ent_porte_camion(K), lambda: ent_porte_service(K),
            lambda: porte_acier(K), lambda: ent_haut(K),
            lambda: rdc_porte_etroite(K), lambda: rdc_service_etroite(K), lambda: rdc_porte_large(K),
            lambda: rdc_service_large(K), lambda: banque_fenetre(K), lambda: banque_fronton(K), lambda: grille_vitrine(K),
            lambda: hab_porte(K), lambda: garage_porte(K), lambda: toit_tuiles(K), lambda: cloture(K),
            lambda: K.enseigne("Enseigne_Banque", "BANQUE DES PHARES"), lambda: K.enseigne("Enseigne_Armurerie", "ARMURERIE"),
            lambda: K.enseigne("Enseigne_Police", "POLICE"), lambda: K.enseigne("Enseigne_Hyper", "MAXI SOLEIL"),
            lambda: K.enseigne("Enseigne_Parking", "P"), lambda: parking_rive(K), lambda: parking_poteau(K),
            lambda: interieur(K, "Int_Mur"), lambda: interieur(K, "Int_Sol"), lambda: interieur(K, "Int_Plafond")]
