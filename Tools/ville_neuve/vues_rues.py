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
    return sortie + [(n,) + vise(a, b) for n, a, b in AILLEURS]
