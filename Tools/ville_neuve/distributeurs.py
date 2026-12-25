"""Les distributeurs de billets de la ville neuve (fiche TASKS/TM3-ville-neuve.md, TM3h ; règles de la session distributeurs :
TASKS/T06d-distributeurs.md, D2 et D15). Python pur, après la maquette (il lit les lieux, les repères, le mobilier, les arbres et
les voitures garées qu'elle a posés) :

  python -I -B Tools/ville_neuve/distributeurs.py        écrit Data/VilleNeuve/Distributeurs_VilleNeuve.csv et contrôle

Colonnes (T06d, D2) : Name, grappe, porteur, forme, x_m, y_m, z_m, lacet_deg, nom_affiche.
  forme      MURAL (contre la façade, sans la percer) ou BORNE (sur pied) ;
  x_m, y_m   MURAL : le milieu du dos de l'appareil, sur le mur de la façade ; BORNE : le pied (pivot au sol) ;
  z_m        le sol (trottoir ou parvis) sous l'appareil ; le pivot du MURAL est à z_m + 0,79 (T06d D15 : pivot à mi-hauteur) ;
  lacet_deg  la direction de l'écran, vers le trottoir (degrés, repère d'Unreal : 0 = +x, 90 = +y) ;
  porteur    le lieu de Lieux_VilleNeuve.csv ou le repère de Reperes_VilleNeuve.csv qui donne son nom à la grappe ; pour les
             places sans lieu : TOUR_BUREAUX, CORNICHE, PLACE_MUSEE, ARRET_RESIDENCES (les types de porteur de T06d D15 ; étape 1,
             12/11 : la place du village, hors de la carte à 2 km², devient la place du musée).
Contrôles : 20 distributeurs en 14 grappes, au moins 60 m entre deux grappes, 2 m libres devant chaque écran (mobilier, arbres,
voitures garées), chaque appareil sur un trottoir ou un parvis (pas sur la chaussée), chaque quartier de la liste de T06d servi.
"""
import csv
import math
import os
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import plan as P  # noqa: E402

RACINE = os.path.dirname(os.path.dirname(ICI))
DATA = os.path.join(RACINE, "Data", "VilleNeuve")
ARBRES = os.path.join(RACINE, "Saved", "Claude", "TM3", "blender", "arbres.csv")
SORTIE = os.path.join(DATA, "Distributeurs_VilleNeuve.csv")
TROTTOIR_M = 0.12                         # hauteur de la bordure (TypesRoutes.csv, bordure_m ; sol.H_TROTTOIR)
PAS_MURAL_M = 1.3                         # d'un distributeur mural au suivant (appareil de 1,00 m et un peu d'air)
PAS_BORNE_M = 1.5
DEVANT_M = 2.0                            # la place du client devant l'écran (T06d D15)
LARGE_CLIENT_M = 1.2
ECART_GRAPPES_M = 60.0
BORD_QUARTIER_M = 40.0
PROF_MURAL_M, PROF_BORNE_M = 0.43, 1.12


def lire(chemin):
    with open(chemin, encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


class Ville:
    def __init__(self):
        self.plan = P.Plan()
        self.plan.analyser()
        self.lieux = {l["Name"]: l for l in lire(os.path.join(DATA, "Lieux_VilleNeuve.csv"))}
        self.reperes = {r["Name"]: r for r in lire(os.path.join(DATA, "Reperes_VilleNeuve.csv"))}
        self.mobilier = lire(os.path.join(DATA, "Mobilier_VilleNeuve.csv"))
        # S9 (11/11) : herbes folles et buissons se traversent : ils ne déplacent pas un distributeur
        obst = [(float(m["x_m"]), float(m["y_m"]), 0.6) for m in self.mobilier if m["type"] not in ("HERBE_RUE",)]
        if os.path.exists(ARBRES):
            obst += [(float(a["x_m"]), float(a["y_m"]), 1.0) for a in lire(ARBRES) if a["type"] != "ARBUSTE"]
        obst += [(float(v["x_m"]), float(v["y_m"]), 2.4) for v in lire(os.path.join(DATA, "VoituresGarees_VilleNeuve.csv"))]
        self.obstacles = obst
        self.permises = [t for t in self.plan.troncons if t.niveau == "SOL" and t.type.nom not in P.SANS_LIEU]

    def sol(self, p):
        return self.plan.relief.hauteur(p) + TROTTOIR_M

    def quartier(self, p):
        return next((q["Name"] for q in self.plan.quartiers if P.dans_polygone(p, q["poly"])), "")

    def dans_quartier(self, p, nom):
        """Vrai si p est dans le quartier, ou sur le trottoir de la voie qui le borde (25/12 : les quartiers s'arrêtent aux voies)."""
        poly = next(q["poly"] for q in self.plan.quartiers if q["Name"] == nom)
        return P.dans_polygone(p, poly) or P.distance_polygone(p, poly) < BORD_QUARTIER_M

    def route_proche(self, p):
        """(distance à l'axe, tronçon, indice, normale vers p) de la route permise la plus proche."""
        best = None
        for t in self.permises:
            for j in range(len(t.points) - 1):
                d, _, u = P.distance_segment(p, t.points[j], t.points[j + 1])
                if best is None or d < best[0]:
                    best = (d, t, j, u)
        d, t, j, u = best
        a, b = t.points[j], t.points[j + 1]
        q = (a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u)
        n = ((p[0] - q[0]) / (d or 1.0), (p[1] - q[1]) / (d or 1.0))
        return d, t, j, n

    def sur_chaussee(self, p):
        """Vrai si p est sur une chaussée (et non sur un trottoir ou plus loin)."""
        for t in self.plan.troncons:
            if t.niveau != "SOL":
                continue
            for j in range(len(t.points) - 1):
                d, _, _ = P.distance_segment(p, t.points[j], t.points[j + 1])
                if d < t.type.chaussee / 2 + 0.3:
                    return True
        return False

    def libre_devant(self, p, ecran, prof):
        """Les 2 m devant l'écran (1,2 m de large) sans mobilier, arbre ni voiture garée, et hors de la chaussée."""
        fx, fy = ecran
        ax, ay = -fy, fx
        avant = prof
        for k in range(5):
            for s in (-0.5, 0.0, 0.5):
                d = avant + DEVANT_M * k / 4
                q = (p[0] + fx * d + ax * LARGE_CLIENT_M * s, p[1] + fy * d + ay * LARGE_CLIENT_M * s)
                if self.sur_chaussee(q):
                    return False, "chaussée devant l'écran"
        for ox, oy, r in self.obstacles:
            vx, vy = ox - p[0], oy - p[1]
            u = vx * fx + vy * fy
            v = vx * ax + vy * ay
            if -0.3 - r < u < avant + DEVANT_M + r and abs(v) < LARGE_CLIENT_M / 2 + r:
                return False, f"obstacle à ({ox:.1f}, {oy:.1f})"
        return True, ""


def facade(l):
    """Centre de la façade avant d'un lieu, sa normale (vers la route) et son axe (le long de la façade)."""
    lac = math.radians(float(l["lacet_deg"]))
    f = (math.cos(lac), math.sin(lac))
    a = (-f[1], f[0])
    x, y, prof = float(l["x_m"]), float(l["y_m"]), float(l["largeur_m"])
    return (x + f[0] * prof / 2, y + f[1] * prof / 2), f, a


def muraux(v, l, n, u0, sens=1):
    """n distributeurs muraux sur la façade avant du lieu l, à partir de u0 m du milieu de la façade (le long de l'axe), en
    glissant de PAS_MURAL_M vers le milieu si la place du client n'est pas libre."""
    c, f, a = facade(l)
    longueur = float(l["longueur_m"])
    poses, u, essais = [], u0, 0
    while len(poses) < n and essais < 40:
        essais += 1
        p = (c[0] + a[0] * u * sens, c[1] + a[1] * u * sens)
        if abs(u) > longueur / 2 - 0.55:
            u -= PAS_MURAL_M * 0.5
            continue
        ok, _ = v.libre_devant(p, f, PROF_MURAL_M)
        if ok:
            poses.append((p, f))
            u -= PAS_MURAL_M
        else:
            u -= PAS_MURAL_M * 0.5
    return poses


def bornes_trottoir(v, p_vise, n, loin_de=()):
    """n distributeurs sur pied au fond du trottoir de la route la plus proche de p_vise, l'écran vers la chaussée, l'un à côté
    de l'autre ; on glisse le long de la route (pas de 2 m, 60 m au plus) jusqu'à des places libres."""
    d0, t, j, n_ = v.route_proche(p_vise)
    cote = 1 if (n_[0] * (p_vise[0] - t.points[j][0]) + n_[1] * (p_vise[1] - t.points[j][1])) >= 0 else -1
    for k in [0] + [s * m for m in range(1, 31) for s in (1, -1)]:
        jj = min(max(j + k, 0), len(t.points) - 2)
        a, b = t.points[jj], t.points[jj + 1]
        dx, dy = b[0] - a[0], b[1] - a[1]
        L = math.hypot(dx, dy) or 1.0
        g = (dy / L, -dx / L)
        if g[0] * n_[0] + g[1] * n_[1] < 0:
            g = (-g[0], -g[1])
        u = (dx / L, dy / L)
        dfond = t.type.largeur / 2 - 0.6 - PROF_BORNE_M / 2
        base = (a[0] + g[0] * dfond, a[1] + g[1] * dfond)
        ecran = (-g[0], -g[1])
        poses = []
        for i in range(n):
            p = (base[0] + u[0] * PAS_BORNE_M * i, base[1] + u[1] * PAS_BORNE_M * i)
            ok, _ = v.libre_devant(p, ecran, PROF_BORNE_M / 2)
            if not ok or any(math.dist(p, q) < 60.0 for q in loin_de):
                break
            poses.append((p, ecran))
        if len(poses) == n:
            return poses
    return []


def bornes_devant(v, l, n, u_list, recul=0.75):
    """Distributeurs sur pied contre la façade avant d'un lieu (grande surface : de part et d'autre de l'entrée)."""
    c, f, a = facade(l)
    poses = []
    for u in u_list:
        for glisse in (0.0, 1.5, -1.5, 3.0, -3.0, 4.5, -4.5):
            p = (c[0] + a[0] * (u + glisse) + f[0] * recul, c[1] + a[1] * (u + glisse) + f[1] * recul)
            ok, _ = v.libre_devant(p, f, PROF_BORNE_M / 2)
            if ok:
                poses.append((p, f))
                break
        if len(poses) == n:
            break
    return poses


def local(r, dx, dy):
    lac = math.radians(float(r["lacet_deg"]))
    cl, sl = math.cos(lac), math.sin(lac)
    return (float(r["x_m"]) + cl * dx - sl * dy, float(r["y_m"]) + sl * dx + cl * dy), (cl, sl)


def grappes(v):
    """Les 14 grappes de la version J3 (T06d D2) : (grappe, porteur, quartier attendu, forme, nom affiché, poses)."""
    L, R = v.lieux, v.reperes
    sortie = []
    # banque (CENTRE, 3, façade) et pied de la tour de la banque internationale (AFFAIRES, 2) : à droite de l'entrée
    sortie.append(("DISTRIBUTEURS_BANQUE_1", "BANQUE_1", "CENTRE", "MURAL", "Distributeurs de la Bank",
                   muraux(v, L["BANQUE_1"], 3, 16.6)))
    # 13/11 soir (ville des 8 images, consigne §20) : la banque internationale devient la banque centrale basse de l'avenue de
    # l'Arc ; les hypermarchés sont retirés (S13) : leurs distributeurs vont au marché couvert et à la gare ; les arrêts suivent les
    # faubourgs (le résidentiel et la cité ont disparu)
    bq = L["BANQUE_INTERNATIONALE_1"]
    sortie.append(("DISTRIBUTEURS_BANQUE_INTERNATIONALE_1", "BANQUE_INTERNATIONALE_1", v.quartier((float(bq["x_m"]), float(bq["y_m"]))), "MURAL",
                   "Distributeurs de la Banque internationale", muraux(v, L["BANQUE_INTERNATIONALE_1"], 2, 10.3)))
    # immeuble de bureaux (2, sur pied) : sur le trottoir de la tour de bureaux 2 (faubourg du port), loin de la banque centrale
    bi = (float(bq["x_m"]), float(bq["y_m"]))
    tb = L["TOUR_BUREAUX_2"]
    vise = (float(tb["x_m"]), float(tb["y_m"]))
    sortie.append(("DISTRIBUTEURS_TOUR_BUREAUX", "TOUR_BUREAUX", v.quartier(vise), "BORNE", "Distributeurs de l'immeuble de bureaux",
                   bornes_trottoir(v, vise, 2, loin_de=[bi])))
    # supérettes (étape 1, 12/11 : 3 supérettes) : résidentiel et cité ; celle de nuit des commerces est à 41 m de la station, dont
    # le distributeur (ouvert la nuit aussi) sert ce coin
    for nom in ("SUPERETTE_2", "SUPERETTE_3"):
        l = L[nom]
        poses_, forme_ = muraux(v, l, 1, 5.35), "MURAL"
        if not poses_ and v.quartier((float(l["x_m"]), float(l["y_m"]))) == "VIEILLE_VILLE":
            # 13/11 soir : la vieille ville n'a que des ruelles (trottoirs de 1,5 m, trop étroits devant un écran mural) : la
            # borne va sur le trottoir côté vieille ville de l'avenue qui la borde (AV_CENTRE_NORD), au plus près de la supérette
            poses_, forme_ = bornes_trottoir(v, (-85.0, -385.0), 1), "BORNE"
        sortie.append((f"DISTRIBUTEURS_{nom}", nom, v.quartier((float(l["x_m"]), float(l["y_m"]))), forme_,
                       f"Distributeur de la {l['nom_affiche'][0].lower()}{l['nom_affiche'][1:]}", poses_))
    # station-service (COMMERCES, 1, sur pied) : devant la boutique, l'écran vers les pompes (batiments.station_service)
    st = R["STATION"]
    p, (cl, sl) = local(st, 14.25, -4.6)
    ecran = (-cl, -sl)
    ok, pourquoi = v.libre_devant(p, ecran, PROF_BORNE_M / 2)
    sortie.append(("DISTRIBUTEURS_STATION", "STATION", v.quartier(p), "BORNE", "Distributeur de la station-service",
                   [(p, ecran)] if ok else []))
    # marché couvert et gare (2 chacun, sur pied) : de part et d'autre de l'entrée (à la place des 2 hypermarchés)
    for nom in ("MARCHE_1", "GARE_1"):
        l = L[nom]
        w = min(34.0, max(18.0, 0.4 * float(l["longueur_m"]))) / 2
        sortie.append((f"DISTRIBUTEURS_{nom}", nom, v.quartier((float(l["x_m"]), float(l["y_m"]))), "BORNE",
                       f"Distributeurs {"du " if nom == "MARCHE_1" else "de la "}{l['nom_affiche'][0].lower()}{l['nom_affiche'][1:]}",
                       bornes_devant(v, l, 2, [w + 2.5, -(w + 2.5)])))
    # bar-tabac du Port (1, mural) ; arrêt de bus des Résidences (1, sur pied ; T06d, 07/11)
    sortie.append(("DISTRIBUTEURS_TABAC_3", "TABAC_3", "PORT", "MURAL", "Distributeur du bar-tabac du Port",
                   muraux(v, L["TABAC_3"], 1, 5.35)))
    # étape 1 (12/11) : la 4e supérette est partie ; le bar-tabac du centre garde la 14e grappe (T06d D2 : 20 en 14 grappes)
    sortie.append(("DISTRIBUTEURS_TABAC_1", "TABAC_1", "CENTRE", "MURAL", "Distributeur du bar-tabac du Centre",
                   muraux(v, L["TABAC_1"], 1, 5.35)))
    abris = [m for m in v.mobilier if m["type"] == "ABRIBUS" and v.dans_quartier((float(m["x_m"]), float(m["y_m"])), "FAUBOURG_PORT")]
    deja = [q for g in sortie for q, _ in g[5][:1]]
    abris.sort(key=lambda m: -min([math.dist((float(m["x_m"]), float(m["y_m"])), q) for q in deja] + [9999.0]))
    poses = []
    for m in abris:
        pa = (float(m["x_m"]), float(m["y_m"]))
        poses = bornes_trottoir(v, (pa[0] + 0.01, pa[1] + 0.01), 1)
        poses = [pp for pp in poses if math.dist(pp[0], pa) > 3.0] or bornes_trottoir(v, (pa[0] + 4.0, pa[1] + 4.0), 1)
        if poses:
            break
    if not poses:
        # étape 1 (12/11) : les ruelles ont raccourci les rues du résidentiel, aucun abribus n'y tombe plus : la borne va sur le
        # trottoir du boulevard qui traverse le résidentiel, à mi-longueur
        t = v.plan.par_nom["AV_ARC"]
        m_ = t.points[len(t.points) // 2]
        for c_ in (1, -1):
            a_, b_ = t.points[len(t.points) // 2 - 1], t.points[len(t.points) // 2 + 1]
            g = (c_ * (b_[1] - a_[1]), -c_ * (b_[0] - a_[0]))
            gn = math.hypot(*g) or 1.0
            poses = bornes_trottoir(v, (m_[0] + g[0] / gn * 26, m_[1] + g[1] / gn * 26), 1)
            if poses:
                break
    sortie.append(("DISTRIBUTEURS_ARRET_RESIDENCES", "ARRET_RESIDENCES", "FAUBOURG_PORT", "BORNE",
                   "Distributeur de l'arrêt du Faubourg du Port", poses))
    # étape 1 (12/11) : arrêt de la cité (1, sur pied), à l'abribus de la cité le plus loin des autres grappes (14 grappes gardées)
    abris = [m for m in v.mobilier if m["type"] == "ABRIBUS" and v.dans_quartier((float(m["x_m"]), float(m["y_m"])), "FAUBOURG_GARE")]
    deja = [q for g in sortie for q, _ in g[5][:1]]
    abris.sort(key=lambda m: -min([math.dist((float(m["x_m"]), float(m["y_m"])), q) for q in deja] + [9999.0]))
    poses = []
    for m in abris:
        pa = (float(m["x_m"]), float(m["y_m"]))
        poses = [pp for pp in bornes_trottoir(v, (pa[0] + 0.01, pa[1] + 0.01), 1) if math.dist(pp[0], pa) > 3.0]
        poses = poses or bornes_trottoir(v, (pa[0] + 4.0, pa[1] + 4.0), 1)
        if poses:
            break
    if not poses:                                           # aucun abribus : au milieu du boulevard de la gare
        t = v.plan.par_nom["BLVD_GARE"]
        m_ = t.points[len(t.points) // 2]
        for d_ in ((14.0, 0.0), (-14.0, 0.0)):
            poses = bornes_trottoir(v, (m_[0] + d_[0], m_[1] + d_[1]), 1)
            if poses:
                break
    sortie.append(("DISTRIBUTEURS_ARRET_CITE", "ARRET_CITE", "FAUBOURG_GARE", "BORNE", "Distributeur de l'arrêt de la Gare", poses))
    # corniche (1, sur pied) : côté ville, au milieu du boulevard de bord de mer
    corn = [t for t in v.permises if t.route == "CORNICHE" or t.nom.startswith("CORNICHE")]
    t = max(corn, key=lambda t_: t_.longueur)
    m_ = t.points[len(t.points) // 2]
    a_, b_ = t.points[len(t.points) // 2 - 1], t.points[len(t.points) // 2 + 1]
    g = ((b_[1] - a_[1]), -(b_[0] - a_[0]))
    gn = math.hypot(*g) or 1.0
    g = (g[0] / gn, g[1] / gn)
    if v.plan.relief.dans_mer((m_[0] + g[0] * 40, m_[1] + g[1] * 40), 1.0):
        g = (-g[0], -g[1])                                  # côté ville (pas côté mer)
    sortie.append(("DISTRIBUTEURS_CORNICHE", "CORNICHE", "", "BORNE", "Distributeur de la corniche",
                   bornes_trottoir(v, (m_[0] + g[0] * 12, m_[1] + g[1] * 12), 1)))
    # place du musée (1, sur pied ; étape 1, 12/11 : remplace la place du village, hors de la carte) : le trottoir devant le musée
    mu = L.get("MUSEE_1")
    # du côté du parc (à l'est du musée) : à 60 m au moins des distributeurs de l'hypermarché d'en face
    poses = bornes_trottoir(v, (float(mu["x_m"]), float(mu["y_m"]) + 45.0), 1) if mu else []
    sortie.append(("DISTRIBUTEURS_PLACE_MUSEE", "PLACE_MUSEE", "", "BORNE", "Distributeur de la place du Musée", poses))
    return sortie


def main():
    v = Ville()
    gs = grappes(v)
    lignes, fautes = [], []
    attendu = {"DISTRIBUTEURS_BANQUE_1": 3, "DISTRIBUTEURS_BANQUE_INTERNATIONALE_1": 2, "DISTRIBUTEURS_TOUR_BUREAUX": 2,
               "DISTRIBUTEURS_MARCHE_1": 2, "DISTRIBUTEURS_GARE_1": 2}
    k = 0
    for grappe, porteur, quartier, forme, nom, poses in gs:
        if len(poses) != attendu.get(grappe, 1):
            fautes.append(f"{grappe} : {len(poses)} posé(s) sur {attendu.get(grappe, 1)}")
        for p, ecran in poses:
            k += 1
            q = v.quartier(p)
            if quartier and not v.dans_quartier(p, quartier):
                fautes.append(f"{grappe} : dans le quartier {q or 'aucun'}, pas {quartier}")
            if v.sur_chaussee(p):
                fautes.append(f"{grappe} : sur la chaussée")
            lignes.append([f"DISTRIBUTEUR_{k:02d}", grappe, porteur, forme, f"{p[0]:.2f}", f"{p[1]:.2f}", f"{v.sol(p):.2f}",
                           f"{(math.degrees(math.atan2(ecran[1], ecran[0])) + 180.0) % 360.0 - 180.0 + 0.0:.1f}", nom])
    centres = {}
    for ligne in lignes:
        centres.setdefault(ligne[1], []).append((float(ligne[4]), float(ligne[5])))
    centres = {g: (sum(x for x, _ in ps) / len(ps), sum(y for _, y in ps) / len(ps)) for g, ps in centres.items()}
    noms = sorted(centres)
    for i, a in enumerate(noms):
        for b in noms[i + 1:]:
            d = math.dist(centres[a], centres[b])
            if d < ECART_GRAPPES_M:
                fautes.append(f"{a} et {b} à {d:.0f} m (60 m au moins)")
    servis = {v.quartier(c) for c in centres.values()}
    for q in ("CENTRE", "VIEILLE_VILLE", "HALLES", "FAUBOURG_GARE", "FAUBOURG_PORT", "PORT"):   # 13/11 soir : quartiers de la ville des 8 images
        if q not in servis:
            fautes.append(f"quartier {q} sans distributeur")
    with open(SORTIE, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["Name", "grappe", "porteur", "forme", "x_m", "y_m", "z_m", "lacet_deg", "nom_affiche"])
        w.writerows(lignes)
    for ligne in lignes:
        print(" ".join(f"{c:>10s}" if i in (4, 5, 6, 7) else c for i, c in enumerate(ligne)))
    print(f"{len(lignes)} distributeurs en {len(centres)} grappes -> {SORTIE}")
    for fa in fautes:
        print("FAUTE :", fa)
    print("VERT" if not fautes and len(lignes) == 20 and len(centres) == 14 else "ROUGE")
    return 0 if not fautes else 1


if __name__ == "__main__":
    sys.exit(main())
