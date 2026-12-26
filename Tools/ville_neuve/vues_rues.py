"""25/12 (rues naturelles) : les vues de contrôle posées SUR les rues du plan : elles suivent tout nouveau dessin, sans position en dur.
Commun à photos.py (éditeur) et photos_jeu.py (jeu). Une vue = une rue, la part de sa longueur, le sens du regard (+1 ou -1)."""
import math

RUES = (("70_boulevard", "COURS_CENTRE", 0.30, 1), ("71_boulevard_courbe", "BLVD_NORD", 0.45, 1), ("72_rue", "CENTRE_107", 0.30, 1),
        ("73_petite_rue", "CENTRE_100", 0.30, 1), ("74_petite_rue_vieille_ville", "VIEILLE_VILLE_100", 0.35, 1),
        ("75_ruelle", "FAUBOURG_GARE_101", 0.30, 1), ("76_ruelle_vieille_ville", "VIEILLE_VILLE_004", 0.35, 1),
        ("77_rue_du_port", "FAUBOURG_PORT_100", 0.40, 1), ("78_rue_gare", "RUE_DE_LA_GARE", 0.40, -1), ("79_halles", "HALLES_100", 0.40, 1),
        ("80_quai", "QUAI_EST", 0.45, 1), ("81_colline", "ROUTE_COLLINE", 0.30, 1), ("82_corniche", "CORNICHE", 0.50, 1),
        ("83_place_arc", "AV_ARC", 0.70, 1),
        # TG1 (25/12) : la rue modèle, face à cible_3 : du haut, au milieu, du bas
        ("88_modele_haut", "VIEILLE_VILLE_004", 0.12, 1), ("89_modele_bas", "VIEILLE_VILLE_004", 0.62, -1),
        ("90_modele_cible", "VIEILLE_VILLE_004", 0.475, 1), ("91_modele_pave", "VIEILLE_VILLE_004", 0.68, 1))
AILLEURS = (("84_centre_haut", (-560.0, -520.0, 120.0), (-330.0, -330.0, 0.0)), ("85_faubourg_haut", (-150.0, 380.0, 130.0), (60.0, 620.0, 0.0)),
            ("86_vieille_ville_haut", (-120.0, -560.0, 130.0), (60.0, -330.0, 0.0)), ("87_port_haut", (-820.0, 250.0, 140.0), (-560.0, 480.0, 0.0)))


PLACES = (("C0_place_centre", (-411.5, -279.5), (-425.0, -293.0), 1.6), ("C1_place_centre_ouest", (-481.0, -428.0), (-493.0, -438.0), 1.6),
          ("C2_place_halles", (-68.0, -40.5), (-78.0, -48.0), 1.6), ("C3_place_port", (-345.0, 383.0), (-356.0, 392.0), 1.6),
          ("C4_kiosque", (-433.0, -287.0), (-438.0, -292.0), 1.7), ("C5_quai_garde_corps", (-338.2 + 9.0, -39.8 + 9.0), (-338.2, -39.8), 0.9))


def _au(t, part):
    but, fait = t.longueur * part, 0.0
    for a, b in zip(t.points, t.points[1:]):
        d = math.dist(a, b)
        if fait + d >= but and d:
            k = (but - fait) / d
            return a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k
        fait += d
    return t.points[-1]


def vues(plan, vise):
    """À 1,70 m du sol, au milieu de la voie de droite, le regard 35 m plus loin sur la rue."""
    def sol(p, dessus):
        return p[0], p[1], plan.relief.hauteur(p) + dessus
    rues, sortie = {t.nom: t for t in plan.troncons}, []
    for nom, rue, part, sens in RUES:
        t = rues.get(rue)
        if t is None:
            print("vue sans rue :", nom, rue)
            continue
        p, q = _au(t, part), _au(t, min(0.99, max(0.01, part + sens * 35.0 / t.longueur)))
        n = math.dist(p, q) or 1.0
        c = t.type.largeur * 0.12
        p = (p[0] - (q[1] - p[1]) / n * c, p[1] + (q[0] - p[0]) / n * c)      # x = nord, y = est : la droite de la marche
        sortie.append((nom,) + vise(sol(p, 1.7), sol(q, 2.4)))
    # TG2 (26/12) : les places et leur mobilier (Tools/nature/poser_mobilier.py)
    for nom, p, q, h in PLACES:
        sortie.append((nom,) + vise(sol(p, 1.7), sol(q, h)))
    return sortie + [(n,) + vise(a, b) for n, a, b in AILLEURS] + cathedrale(vise)


def cathedrale(vise):
    """TG1F : les vues de la cathédrale, dans son repère (Tools/cathedrale/cathedrale.py), sol de l'église à 5,4 m."""
    a, S = math.radians(121.5), 5.4
    m = lambda p: (175 + math.cos(a) * p[0] - math.sin(a) * p[1], -575 + math.sin(a) * p[0] + math.cos(a) * p[1], 26.3 + p[2])  # noqa: E731
    v = (("A0_cat_dehors", (150, 78, 26), (10, 0, 16)), ("A1_cat_parvis", (77, 14, 4.7), (28, -2, 17)), ("A2_cat_nef", (20.8, 0.3, S + 1.7), (-25, 0, S + 7)),
         ("A3_cat_croisee", (-8, -11, S + 1.7), (-18, 14, S + 7)), ("A4_cat_choeur", (-19.5, -1.4, S + 2.0), (-33, 0.5, S + 5)), ("A5_cat_crypte", (-7, -13, 1.7), (-15, 9, 1.5)),
         ("A6_cat_tresor", (-29.5, 3.5, 1.7), (-41, -2.5, 1.2)), ("A7_cat_couloir", (-18.8, 0.5, 1.7), (-28, 0, 1.6)), ("A8_cat_ville", (95, 300, 6), (0, 0, 25)),
         ("A9_cat_ronde", (20.5, 7.5, S + 20.7), (-3, 10.5, S + 17)), ("B0_cat_arriere", (-88, 52, 24), (-16, 0, 16)), ("B1_cat_revers", (-16, 0.6, S + 1.7), (30, 0, S + 11)),
         ("B2_cat_galerie", (19, 9.6, S + 11.2), (0, 7, S + 10.3)), ("B3_cat_cloches", (23.7, 9.0, S + 30.2), (31, 15, S + 31)), ("B4_cat_sacristie", (-21.8, 14.6, S + 1.7), (-19.6, 19.5, S + 1.0)))
    return [(n,) + vise(m(p), m(q)) for n, p, q in v]
