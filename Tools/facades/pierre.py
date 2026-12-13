"""Les maisons de pierre de la vieille ville (13/11, consigne §18 et §20) : la règle d'assemblage, pour la carte. Python pur.
Même sortie que `immeuble.assembler` (liste de pièces {piece, x, y, z, lacet, ex, ey, ez, mur, accent, salissure}), mêmes repères :
X le long de la façade sur rue, la rue vers -Y (Blender), le bâtiment vers +Y ; pièces de kit_rue.py.

  pierre.assembler(longueur, profondeur, niveaux, numero=..., mitoyens=("droite", "gauche"))

Une maison : soubassement (si le sol est relevé), `niveaux` niveaux de pierre de 3,1 m (rez-de-chaussée compris), corniche, comble
d'ardoise à la Mansart : `niveaux + 1` niveaux en tout, 6 au plus (consigne §18 : plus de tours). La rue témoin en pente
(rue.py) a sa propre règle, réglée sur la pente ; celle-ci sert au terrain plat ou en gradins (un `sol` par maison).
"""
import immeuble as IM

W, H = IM.TRAVEE, IM.ETAGE
H_CORNICHE, H_MANSART = 0.24, 2.27
H_SOCLE = 1.8
NIVEAUX_MAX = 5                    # niveaux de pierre ; avec le comble : 6
PIERRES = ["#EAD7B0", "#EFDDBB", "#E4D0A6", "#F0E0C2", "#E8D4AE"]
BLEUS = ["#3F5F9E", "#4A6FA5", "#34558C", "#5573AE", "#3D6A8A"]
COMMERCES = {"Enseigne_Boulangerie": "#B8452F", "Enseigne_Fromagerie": "#3E6B4A", "Enseigne_Fleurs": "#7A4E8C",
             "Enseigne_Cafe": "#2F5E7A"}      # enseigne -> couleur de la devanture, du store et des volets
SAL = 0.30
PERRON_PIED, PERRON_BOUT, PERRON_H = 2.45, 0.85, 1.08
H_JARD, E_JARD = 0.30, 1.25        # le dessus des jardinières est 0,30 m sous le sol de la maison ; étirement en hauteur


def palette_de(numero):
    """(pierre, bleu) d'une maison d'après son numéro : deux voisines (numéros qui se suivent) n'ont ni la même pierre ni le
    même bleu."""
    return PIERRES[numero % len(PIERRES)], BLEUS[(numero * 2) % len(BLEUS)]


def travees(longueur):
    """(nombre de travées, étirement) : comme immeuble.travees, mais jamais serré sous 0,925 (la baie de la porte garde 1,20 m)."""
    n, ex = IM.travees(longueur)
    if ex < 0.925 and n > 1:
        n -= 1
        ex = longueur / (n * W)
    return n, ex


def hauteur(niveaux):
    """Hauteur du toit au-dessus du sol de la maison."""
    return niveaux * H + H_CORNICHE + H_MANSART


def assembler(longueur, profondeur, niveaux, numero=0, graine=1, commerce=None, mitoyens=("droite", "gauche"), sol=0.0,
              socle=0.0, perron=False, porte=None, salissure=SAL, lanterne=True, trottoir=None, fleurs=True, lierre=True):
    """La liste des pièces d'une maison de pierre.

    niveaux : niveaux de pierre (1 à 5) ; le comble s'ajoute. numero : choisit la pierre et le bleu (palette_de).
    graine : gardée pour avoir le même appel qu'immeuble.assembler (rien n'est tiré au hasard ici).
    commerce : None, ou le nom d'une enseigne (COMMERCES) : devanture de bois peint, stores rayés, enseigne.
    mitoyens : murs collés à un voisin (« droite », « gauche », « fond ») : mur uni.
    sol : hauteur du sol de la maison (z) ; socle : hauteur de soubassement à montrer sous ce sol (0 : aucun ; jusqu'à 2,4 m).
    perron : marches de 1,08 m devant la porte (le sol de la maison est alors 1,08 m au-dessus du trottoir au pied des marches).
    porte : rang de la travée de la porte sur rue (None : celle du milieu).
    trottoir : (z au bout X = 0, z au bout X = longueur) du trottoir devant la façade (rue en pente : `sur_pente` le donne) :
    des jardinières de pierre (1,05 m de large, comme les marches) bordent alors le pied de la façade là où le sol de la
    maison est assez haut ; fleurs : hortensias ou pots dessus. On se cache derrière, on monte dessus.
    lierre : une maison sur trois (d'après son numéro) a du lierre au bout de sa façade."""
    if not 1 <= niveaux <= NIVEAUX_MAX:
        raise ValueError(f"maison de pierre : {niveaux} niveaux demandés, 1 à {NIVEAUX_MAX} permis (consigne §18)")
    mur, accent = palette_de(numero)
    if commerce:
        accent = COMMERCES[commerce]
    pieces = []

    def poser(piece, x, y, z, lacet=0.0, ex=1.0, ey=1.0, ez=1.0):
        pieces.append(dict(piece=piece, x=round(x, 4), y=round(y, 4), z=round(sol + z, 4), lacet=round(lacet % 360.0, 3),
                           ex=round(ex, 4), ey=round(ey, 4), ez=round(ez, 4), mur=mur, accent=accent, salissure=salissure))

    haut = niveaux * H
    toit = haut + H_CORNICHE + H_MANSART
    e_socle = max(1.0, socle / H_SOCLE + 0.25) if socle > 0 else 0.0
    for ox, oy, lacet, L, nom in IM._cotes(longueur, profondeur):
        n, ex = travees(L)
        pas = W * ex
        rue = nom == "rue"
        if nom in mitoyens:                                  # mur uni, du bas du soubassement au toit
            bas = -H_SOCLE * e_socle if e_socle else 0.0
            poser("Mur_Uni", ox, oy, bas, lacet, L, 1.0, toit - bas)
            continue
        p_rue = (n // 2 if porte is None else min(porte, n - 1)) if rue else None
        for i in range(n):
            x, y = IM._point(ox, oy, lacet, i * pas)
            if e_socle:
                poser("Pierre_Socle", x, y, -H_SOCLE * e_socle, lacet, ex, 1.0, e_socle)
            for j in range(niveaux):
                if rue and j == 0 and commerce:
                    piece = "Pierre_Devanture_Porte" if i == p_rue else "Pierre_Devanture"
                    if i != p_rue:
                        poser("Store", *IM._point(ox, oy, lacet, i * pas, -0.10), 2.50, lacet, ex)
                elif rue and j == 0 and i == p_rue:
                    piece = "Pierre_Porte"
                elif rue:
                    piece = "Pierre_Fenetre" if (i * 7 + j * 3 + numero) % 5 == 0 and j > 0 else "Pierre_Fenetre_Volets"
                else:                                        # côtés et arrière libres : une fenêtre sur deux
                    piece = "Pierre_Fenetre" if (i + j) % 2 == 0 else "Pierre_Plein"
                poser(piece, x, y, j * H, lacet, ex)
                if rue and piece.startswith("Pierre_Fenetre") and (i * 5 + j * 3 + numero * 2) % 4 == 0:
                    poser("Bac_Fenetre", *IM._point(ox, oy, lacet, i * pas + 1.5 * ex, -0.16), j * H + 0.85, lacet)
            poser("Pierre_Corniche", x, y, haut, lacet, ex)
            # pas de lucarne au bord d'un coin libre : les deux pans du toit s'y rejoignent
            coin_libre = (i == 0 and "gauche" not in mitoyens) or (i == n - 1 and "droite" not in mitoyens)
            lucarne = rue and ((i + numero) % 2 == 0 or n <= 3) and not coin_libre
            poser("Mansart_Lucarne" if lucarne else "Mansart", x, y, haut + H_CORNICHE, lacet, ex)
        if rue:
            xp = (p_rue + 0.5) * pas
            vantail, yv = ("Porte_Vitree", 0.03) if commerce else ("Porte_Bois", 0.20)
            poser(vantail, *IM._point(ox, oy, lacet, p_rue * pas + IM.PORTE_X0 * ex, yv), 0.0, lacet, ex)
            poser(vantail, *IM._point(ox, oy, lacet, p_rue * pas + IM.PORTE_X1 * ex, yv), 0.0, lacet + 180.0, ex)
            if lanterne:
                poser("Lanterne_Mur", *IM._point(ox, oy, lacet, p_rue * pas + 0.40 * ex, 0.0), 2.55, lacet)
            if perron:
                poser("Perron", *IM._point(ox, oy, lacet, xp, 0.0), 0.0, lacet)
            if commerce:
                poser(commerce, *IM._point(ox, oy, lacet, L / 2 if n % 2 else xp, -0.105), 2.66, lacet)
            if lierre and numero % 3 == 0 and not commerce:
                bout = L - 1.75 if p_rue < n - 1 else 0.15          # le bout de façade sans la porte
                poser("Lierre", *IM._point(ox, oy, lacet, bout, 0.0), -0.25, lacet)
                poser("Lierre", *IM._point(ox, oy, lacet, bout + (0.35 if bout > 1.0 else -0.1), 0.0), 2.15, lacet, 0.8, 1.0, 0.8)
            if trottoir is not None:
                libres = [(0.0, xp - PERRON_PIED), (xp + PERRON_BOUT, L)] if perron else [(0.0, L)]
                e_jard = max(E_JARD, (socle - H_JARD + 0.25) / 1.5)
                for k, (a, b) in enumerate(libres):
                    a, b = max(0.0, a), min(L, b)
                    z_haut = max(trottoir[0] + (trottoir[1] - trottoir[0]) * v / L for v in (a, b))
                    if b - a < 0.6 or (sol - H_JARD) - z_haut < 0.15:      # trop court, ou la jardinière serait enterrée
                        continue
                    poser("Jardiniere", *IM._point(ox, oy, lacet, a, 0.0), -H_JARD - 1.5 * e_jard, lacet, (b - a) / W, 1.0, e_jard)
                    if not fleurs:
                        continue
                    if b - a >= 2.5:
                        for m in range(int((b - a - 0.3) // 2.2)):
                            poser("Massif_Hortensias", *IM._point(ox, oy, lacet, a + 0.25 + m * 2.2, -0.50), -H_JARD - 0.08, lacet)
                    elif b - a >= 1.0:
                        poser("Pot_Fleurs", *IM._point(ox, oy, lacet, (a + b) / 2, -0.55), -H_JARD - 0.06, lacet)
    poser("Toit_Zinc", 0.55, 0.55, toit, 0.0, longueur - 1.1, profondeur - 1.1)
    poser("Toit_Souche", 1.1, min(2.4, profondeur * 0.4), toit, 0.0)
    if longueur >= 11.0:
        poser("Toit_Souche", longueur - 1.3, min(4.2, profondeur * 0.6), toit, 90.0)
    return pieces


def sur_pente(longueur, z_debut, z_fin):
    """Règle une maison sur un trottoir en pente : rend dict(sol, socle, perron, porte, trottoir), à passer tel quel à
    `assembler`.

    z_debut, z_fin : hauteur du trottoir au bout X = 0 et au bout X = longueur de la façade (la maison est vue de la rue : X va
    de gauche à droite). Presque à plat (moins de 25 cm d'écart) : porte de plain-pied au bout le plus haut, pas de marches.
    Sinon : marches de 1,08 m devant la porte (elles descendent vers le bout X = 0) ; on prend la travée de porte qui laisse le
    sol de la maison au-dessus du trottoir d'un bout à l'autre, le plus bas possible ; le soubassement couvre le reste.
    Sur une pente, couper les façades en maisons de 15 m au plus : au-delà le soubassement dépasse 2,4 m."""
    n, ex = travees(longueur)
    pas = W * ex

    def z(x):
        return z_debut + (z_fin - z_debut) * max(0.0, min(longueur, x)) / longueur
    haut, bas = max(z_debut, z_fin), min(z_debut, z_fin)
    if haut - bas < 0.25:
        return dict(sol=round(haut + 0.03, 3), socle=round(haut + 0.03 - bas, 3), perron=False, porte=None, trottoir=None)
    choix = []
    for p in range(n):
        sol = z((p + 0.5) * pas - PERRON_PIED) + PERRON_H
        if sol >= haut + 0.10:
            choix.append((sol, abs(p - n // 2), p))
    if not choix:                                            # pente trop forte pour 1,08 m de marches : sol au-dessus du haut
        return dict(sol=round(haut + 0.10, 3), socle=round(haut + 0.10 - bas, 3), perron=False,
                    porte=0 if z_debut > z_fin else n - 1, trottoir=(z_debut, z_fin))
    sol, _, p = min(choix)
    return dict(sol=round(sol, 3), socle=round(sol - bas, 3), perron=True, porte=p, trottoir=(z_debut, z_fin))


def mur_de_jardin(longueur, z_debut, z_fin, hauteur=1.35, grille=True, lierre=True, numero=2):
    """Mur de soutènement de pierre le long d'un trottoir en pente (devant un jardin, entre deux maisons) : tronçons de 3 m en
    ressauts, chacun `hauteur` m au-dessus du trottoir à son bout le plus haut, grille de fer dessus, lierre par endroits.
    Même repère qu'une façade (X le long du mur, le trottoir du côté -Y) ; z comme pour `sur_pente`. On s'y cache derrière."""
    n, ex = travees(longueur)
    pas = W * ex
    mur = PIERRES[numero % len(PIERRES)]
    pieces = []

    def poser(piece, x, y, z, ex_=1.0, ez=1.0):
        pieces.append(dict(piece=piece, x=round(x, 4), y=round(y, 4), z=round(z, 4), lacet=0.0, ex=round(ex_, 4), ey=1.0,
                           ez=round(ez, 4), mur=mur, accent="#FFFFFF", salissure=SAL))
    for k in range(n):
        za, zb = (z_debut + (z_fin - z_debut) * v / longueur for v in (k * pas, (k + 1) * pas))
        haut = max(za, zb) + hauteur
        poser("Mur_Soutenement", k * pas, 0.0, haut - 2.25, ex, 1.5)
        if grille:
            poser("Grille_Fer", k * pas, 0.0, haut, ex)
        if lierre and k % 3 == 1:
            poser("Lierre", k * pas + 0.5, 0.0, haut - 1.45)
    return pieces


def lanternes(longueur, niveaux, porte=None, sol=0.0):
    """(x, y, z) de la lanterne de la porte, dans le repère de la maison : pour y poser une lampe."""
    n, ex = travees(longueur)
    p = n // 2 if porte is None else min(porte, n - 1)
    return [(p * W * ex + 0.40 * ex, -0.58, sol + 2.57)]


PROFIL_VV004 = [(0.0, 0.1), (9.0, 0.2), (38.0, 1.3), (66.5, 3.2), (92.0, 5.5), (119.0, 8.4), (146.5, 11.6), (174.0, 14.8)]


def repetition(profil=PROFIL_VV004, chaussee=6.6, trottoir=2.0):
    """Répétition, hors de la carte, de la rue témoin de S9 (VIEILLE_VILLE_004 : 174 m, 8,5 % en moyenne ; profil = distance le
    long de la rue et hauteur du sol, d'après sa note) : les deux rangées de maisons posées par `sur_pente` et `assembler`,
    un mur de jardin, des sols pavés provisoires. La rue monte le long de +X. Rend dict(immeubles, vues, soleil, lampes), comme
    rue.scene()."""
    import math

    def z(x):
        x = max(profil[0][0], min(profil[-1][0], x))
        for (xa, za), (xb, zb) in zip(profil, profil[1:]):
            if x <= xb:
                return za + (zb - za) * (x - xa) / (xb - xa)
        return profil[-1][1]
    y_facade = chaussee / 2 + trottoir + 1.05
    immeubles, lampes = [], []
    largeurs = [12.0, 9.0, 12.0, 15.0, 9.0, 12.0, 9.0, 15.0, 12.0, 9.0, 12.0, 9.0, 15.0, 12.0, 9.0]
    for cote in (+1, -1):
        x, k = 3.0 if cote > 0 else 6.0, 0
        while x + largeurs[k % len(largeurs)] <= profil[-1][0]:
            L = largeurs[(k + (0 if cote > 0 else 4)) % len(largeurs)]
            if x + L > profil[-1][0]:
                break
            numero = k + (0 if cote > 0 else 20)
            if cote < 0 and k == 3:                          # un jardin derrière son mur à grille, à droite
                immeubles.append(dict(nom=f"VV_MUR_{k}", x=x + L, y=-y_facade + 1.05, lacet=180.0, longueur=L, profondeur=1.0,
                                      etages=0, pieces=mur_de_jardin(L, z(x + L) + 0.14, z(x) + 0.14)))
            else:
                za, zb = (z(x) + 0.14, z(x + L) + 0.14) if cote > 0 else (z(x + L) + 0.14, z(x) + 0.14)
                r = sur_pente(L, za, zb)
                commerce = (None, None, "Enseigne_Boulangerie", None, None, "Enseigne_Cafe", None, "Enseigne_Fleurs")[numero % 8]
                immeubles.append(dict(nom=f"VV_{'G' if cote > 0 else 'D'}{k}", x=x if cote > 0 else x + L, y=cote * y_facade,
                                      lacet=0.0 if cote > 0 else 180.0, longueur=L, profondeur=9.0, etages=2 + numero % 2,
                                      pieces=assembler(L, 9.0, 2 + numero % 2, numero=numero, commerce=commerce, **r)))
            x += L
            k += 1
    # sols provisoires (ceux de la carte sont à S9 et S15) : tuiles pavées et dalles couchées sur chaque tronçon de pente
    sols, x = [], 0.0
    while x < profil[-1][0] - 0.01:
        pente = (z(x + 3.0) - z(x)) / 3.0
        ang = math.degrees(math.atan(pente))
        pas = 3.0 * math.cos(math.radians(ang))
        base = dict(lacet=0.0, ex=1.0, ez=1.0, mur="#FFFFFF", accent="#FFFFFF", salissure=0.0)
        for y in (-chaussee / 2, 0.0):
            sols.append(dict(piece="Sol_Paves", x=round(x, 4), y=y, z=round(z(x), 4), ey=chaussee / 2 / W, pente=round(-ang, 4), **base))
        sols.append(dict(piece="Sol_Dalles", x=round(x, 4), y=chaussee / 2, z=round(z(x), 4), ey=(trottoir + 1.05) / 1.8,
                         pente=round(-ang, 4), **base))
        d = dict(base, lacet=180.0)
        sols.append(dict(piece="Sol_Dalles", x=round(x + pas, 4), y=-chaussee / 2, z=round(z(x + pas), 4),
                         ey=(trottoir + 1.05) / 1.8, pente=round(ang, 4), **d))
        x += pas
    sols.append(dict(piece="Sol_Herbe", x=-200.0, y=-300.0, z=-0.4, lacet=0.0, ex=900.0, ey=600.0, ez=1.0, mur="#FFFFFF",
                     accent="#FFFFFF", salissure=0.0))
    sols.append(dict(piece="Loin_Colline", x=profil[-1][0] + 150.0, y=0.0, z=profil[-1][1] - 28.0, lacet=0.0, ex=1.0, ey=1.0, ez=1.0,
                     mur="#FFFFFF", accent="#FFFFFF", salissure=0.0))
    immeubles.append(dict(nom="VV_SOLS", x=0.0, y=0.0, lacet=0.0, longueur=profil[-1][0], profondeur=chaussee, etages=0, pieces=sols))
    a, h = math.radians(200.0), math.radians(20.0)           # le soleil vient d'en haut de la rue, par la gauche
    soleil = (math.cos(h) * math.cos(a), math.cos(h) * math.sin(a), -math.sin(h))
    vues = [("VV1_du_bas", (8.0, -0.6, z(8.0) + 1.7), (60.0, 0.0, z(60.0) + 6.0)),
            ("VV2_milieu", (70.0, 1.0, z(70.0) + 1.7), (110.0, 5.0, z(110.0) + 4.0))]
    return dict(immeubles=immeubles, vues=vues, soleil=soleil, lampes=lampes)


def temoins():
    """Une rangée de la vieille ville sur terrain plat : six maisons mitoyennes de 2 à 5 niveaux de pierre, deux commerces, une
    maison isolée au bout (quatre façades). Même forme que immeuble.temoins()."""
    liste, x = [], 0.0
    rangee = [(12.0, 3, None), (9.0, 2, "Enseigne_Boulangerie"), (12.0, 4, None), (9.0, 3, "Enseigne_Cafe"), (15.0, 5, None),
              (9.0, 2, None)]
    for k, (L, niveaux, commerce) in enumerate(rangee):
        mitoyens = tuple(c for c, ok in (("gauche", k > 0), ("droite", k < len(rangee) - 1)) if ok)
        liste.append(dict(nom=f"PIERRE_{k}", x=x, y=0.0, lacet=0.0, longueur=L, profondeur=9.0, etages=niveaux,
                          pieces=assembler(L, 9.0, niveaux, numero=k, graine=k + 1, commerce=commerce, mitoyens=mitoyens)))
        x += L
    liste.append(dict(nom="PIERRE_ISOLEE", x=x + 8.0, y=0.0, lacet=0.0, longueur=12.0, profondeur=9.0, etages=3,
                      pieces=assembler(12.0, 9.0, 3, numero=7, graine=9, mitoyens=())))
    return liste


if __name__ == "__main__":
    for im in temoins():
        print(im["nom"], im["longueur"], "m,", im["etages"] + 1, "niveaux,", len(im["pieces"]), "pièces")
