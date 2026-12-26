# Session Joueur (TJ1) : dessine la carte de notre ville vue de dessus (image PNG), pour la mini-carte du jeu.
# Tout vient des donnees de la ville (Data/VilleNeuve : contour, mer, fleuve, quartiers, routes, batiments) : si la ville change,
# on relance et la carte suit. Python seul (ni Unreal ni bibliotheque d'image) : marche aussi dans le Python d'Unreal.
#   python -I -B Tools/joueur/dessiner_carte_ville.py [taille]     ecrit Saved/Claude/TJ1/carte/carte_ville.png
# Deux orientations : celle de la mini-carte du pack RPG_Engine (la colonne de l'image suit l'axe X du monde, la ligne suit l'axe Y),
# et « nord en haut » pour notre interface (le nord est l'axe X du monde : la colonne suit Y vers l'est, la ligne descend quand X baisse).
import csv
import json
import math
import os
import struct
import sys
import zlib

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA = os.path.join(RACINE, "Data", "VilleNeuve")

# couleurs franches, facon dessin anime (rouge, vert, bleu)
HORS_VILLE = (0x62, 0xB3, 0x5E)     # campagne autour de la ville
SOL = (0xA9, 0xDD, 0x7C)            # herbe de la zone de jeu
EAU = (0x35, 0xB6, 0xF4)
SOLS = {"CENTRE": (0xF4, 0xE7, 0xC6), "RESIDENTIEL": (0xF8, 0xEC, 0xCF), "PORT": (0xD5, 0xDC, 0xE6),
        "PLAGE": (0xFC, 0xE8, 0x9E), "PARC": (0x86, 0xD2, 0x66)}
ROUTE = (0xFF, 0xFF, 0xFF)
BORD_ROUTE = (0x9A, 0x8F, 0x7E)
PONT = (0xFF, 0xF1, 0xB8)
BATIMENTS = {"CENTRE": (0xFF, 0x8F, 0x5E), "RESIDENTIEL": (0xFF, 0xC2, 0x4B), "PORT": (0x5F, 0x9C, 0xF5),
             "PARC": (0xB8, 0x8C, 0xE8), "PLAGE": (0xFF, 0x7E, 0xB0)}
LIEU = (0xE8, 0x3E, 0x5A)           # commerces et lieux a braquer : rouge vif


# Palette sombre du dessin officiel de l interface (planche 1 : fond #1B2233, routes grises #57607A et #414A63, bord blanc)
SOMBRE = {"HORS_VILLE": (0x14, 0x1A, 0x28), "SOL": (0x1B, 0x22, 0x33), "EAU": (0x1E, 0x3A, 0x5F),
          "SOLS": {"CENTRE": (0x1B, 0x22, 0x33), "RESIDENTIEL": (0x1B, 0x22, 0x33), "PORT": (0x1D, 0x25, 0x38), "PLAGE": (0x26, 0x2C, 0x3C), "PARC": (0x1B, 0x2B, 0x33)},
          "ROUTE": (0x57, 0x60, 0x7A), "ROUTE_FINE": (0x41, 0x4A, 0x63), "BORD_ROUTE": None, "PONT": (0x6A, 0x74, 0x90),
          "BATIMENTS": {"CENTRE": (0x27, 0x30, 0x47), "RESIDENTIEL": (0x27, 0x30, 0x47), "PORT": (0x27, 0x30, 0x47), "PARC": (0x27, 0x30, 0x47), "PLAGE": (0x27, 0x30, 0x47)},
          "LIEU": (0x3A, 0x47, 0x6B)}
ROUTE_FINE = ROUTE


def lire_csv(nom):
    with open(os.path.join(DATA, nom), newline="", encoding="utf-8") as f:
        return [{k.strip(): (v or "").strip() for k, v in l.items()} for l in csv.DictReader(f)]


def points(texte):
    return [tuple(float(c) for c in p.split(":")) for p in texte.split("|") if p.strip()]


class Image:
    def __init__(self, n, fond):
        self.n = n
        self.lignes = [bytearray(bytes(fond) * n) for _ in range(n)]

    def bande(self, y, x0, x1, c):
        if 0 <= y < self.n:
            x0 = max(0, x0)
            x1 = min(self.n, x1)
            if x1 > x0:
                self.lignes[y][3 * x0:3 * x1] = bytes(c) * (x1 - x0)

    def polygone(self, pts, c):
        if len(pts) < 3:
            return
        y0 = max(0, int(math.floor(min(p[1] for p in pts))))
        y1 = min(self.n - 1, int(math.ceil(max(p[1] for p in pts))))
        aretes = list(zip(pts, pts[1:] + pts[:1]))
        for y in range(y0, y1 + 1):
            yc = y + 0.5
            xs = []
            for (ax, ay), (bx, by) in aretes:
                if (ay <= yc < by) or (by <= yc < ay):
                    xs.append(ax + (yc - ay) * (bx - ax) / (by - ay))
            xs.sort()
            for i in range(0, len(xs) - 1, 2):
                self.bande(y, int(round(xs[i])), int(round(xs[i + 1])), c)

    def disque(self, cx, cy, r, c):
        for y in range(int(math.floor(cy - r)), int(math.ceil(cy + r)) + 1):
            d = r * r - (y + 0.5 - cy) ** 2
            if d > 0:
                h = math.sqrt(d)
                self.bande(y, int(round(cx - h)), int(round(cx + h)), c)

    def trait(self, pts, demi, c):
        """Ligne epaisse : un disque a chaque point et un rectangle entre deux points."""
        for (ax, ay), (bx, by) in zip(pts, pts[1:]):
            L = math.hypot(bx - ax, by - ay)
            if L > 0.01:
                nx, ny = -(by - ay) / L * demi, (bx - ax) / L * demi
                self.polygone([(ax + nx, ay + ny), (bx + nx, by + ny), (bx - nx, by - ny), (ax - nx, ay - ny)], c)
        for (x, y) in pts:
            self.disque(x, y, demi, c)

    def ecrire(self, chemin):
        brut = b"".join(b"\x00" + bytes(l) for l in self.lignes)

        def bloc(nom, d):
            return struct.pack(">I", len(d)) + nom + d + struct.pack(">I", zlib.crc32(nom + d) & 0xFFFFFFFF)
        os.makedirs(os.path.dirname(chemin), exist_ok=True)
        with open(chemin, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n" + bloc(b"IHDR", struct.pack(">IIBBBBB", self.n, self.n, 8, 2, 0, 0, 0))
                    + bloc(b"IDAT", zlib.compress(brut, 6)) + bloc(b"IEND", b""))


def dessiner(chemin, taille=2048, nord_en_haut=False, sombre=False):
    """Ecrit la carte et renvoie son cadre dans le monde : coin (x, y) et cote, en centimetres d'Unreal."""
    if sombre:
        globals().update(SOMBRE)
    sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
    import plan as PL       # la geometrie du fleuve (ligne arrondie, ile) vient du programme de la ville

    relief = lire_csv("Relief.csv")
    contour = next(points(l["polygone"]) for l in relief if l["type"] == "CONTOUR")
    mers = [points(l["polygone"]) for l in relief if l["type"] == "MER"]
    tout = contour + [p for m in mers for p in m]
    x0, x1 = min(p[0] for p in tout), max(p[0] for p in tout)
    y0, y1 = min(p[1] for p in tout), max(p[1] for p in tout)
    cote = math.ceil((max(x1 - x0, y1 - y0) + 120.0) / 100.0) * 100.0        # metres, marge de 60 m
    ox, oy = (x0 + x1) / 2 - cote / 2, (y0 + y1) / 2 - cote / 2
    k = taille / cote

    def px(p):
        if nord_en_haut:
            return ((p[1] - oy) * k, (ox + cote - p[0]) * k)
        return ((p[0] - ox) * k, (p[1] - oy) * k)

    im = Image(taille, HORS_VILLE)
    im.polygone([px(p) for p in contour], SOL)
    quartiers = lire_csv("Quartiers.csv")
    for q in quartiers:
        im.polygone([px(p) for p in points(q["polygone"])], SOLS.get(q["type"], SOL))
    # l'eau : la mer, puis le fleuve (plus large la ou il entoure l'ile), puis l'ile reposee par-dessus
    for m in mers:
        im.polygone([px(p) for p in m], EAU)
        large = min(p[0] for p in m)        # au-dela du bord de la mer des donnees : le large, jusqu'au bord de l'image
        im.polygone([px(p) for p in ((ox - 1, oy - 1), (large + 1, oy - 1), (large + 1, oy + cote + 1), (ox - 1, oy + cote + 1))], EAU)
    fleuve = PL.Fleuve(lire_csv("Fleuve.csv")[0])
    for p, s in zip(fleuve.ligne, fleuve.s):
        im.disque(*px(p), (fleuve.eau + fleuve.ile(s)) / 2 * k, EAU)
    for p, s in zip(fleuve.ligne, fleuve.s):
        if fleuve.ile(s) > 0:
            im.disque(*px(p), fleuve.ile(s) / 2 * k, SOLS["CENTRE"])
    # les routes : le bord d'abord (toutes), puis la chaussee, pour que les carrefours se rejoignent proprement
    graphe = json.load(open(os.path.join(DATA, "Graphe_VilleNeuve.json"), encoding="utf-8"))
    largeur = {}
    for a in graphe["aretes"]:
        largeur[a["troncon"]] = max(largeur.get(a["troncon"], 0.0), float(a["largeur"]))
    routes = [(t, [px(p) for p in t["points"]], largeur.get(t["nom"], 12.0)) for t in graphe["troncons"]]
    if BORD_ROUTE:
        for t, pts, l in routes:
            im.trait(pts, (l / 2 + 2.5) * k, BORD_ROUTE)
    for t, pts, l in sorted(routes, key=lambda x: x[2]):
        im.trait(pts, l / 2 * k, PONT if t["niveau"] == "PONT" else (ROUTE if l >= 20 else ROUTE_FINE))
    # les batiments : un rectangle tourne par batiment ; les commerces et lieux en rouge
    for b in lire_csv("Batiments_VilleNeuve.csv"):
        x, y, a = float(b["x_m"]), float(b["y_m"]), math.radians(float(b["lacet_deg"]))
        dl, dp = float(b["longueur_m"]) / 2, float(b["profondeur_m"]) / 2
        ca, sa = math.cos(a), math.sin(a)
        coins = [(x + u * ca - v * sa, y + u * sa + v * ca) for u, v in ((-dl, -dp), (dl, -dp), (dl, dp), (-dl, dp))]
        c = LIEU if (b.get("lieu") or b["usage"] not in ("LOGEMENT", "ENTREPOT", "BUREAU", "PARKING")) else BATIMENTS.get(b["quartier"], BATIMENTS["CENTRE"])
        fonce = tuple(int(v * 0.72) for v in c)
        im.polygone([px(p) for p in coins], fonce)
        r = 1.6     # liseré sombre de 1,6 m : les blocs se détachent comme sur une carte de dessin animé
        coins2 = [(x + u * ca - v * sa, y + u * sa + v * ca) for u, v in ((-dl + r, -dp + r), (dl - r, -dp + r), (dl - r, dp - r), (-dl + r, dp - r))]
        if dl > r * 2 and dp > r * 2:
            im.polygone([px(p) for p in coins2], c)
    # 26/12 (TG1F) : la cathedrale de la colline, en croix, sur son parvis (repere du lieu : a vers la facade, b a droite, en metres)
    ca, sa = math.cos(math.radians(121.5)), math.sin(math.radians(121.5))
    def eglise(a0, a1, b0, b1, couleur):
        im.polygone([px((175.0 + ca * a - sa * b, -575.0 + sa * a + ca * b)) for a, b in ((a0, b0), (a1, b0), (a1, b1), (a0, b1))], couleur)
    eglise(-50, 80, -30, 30, ROUTE_FINE)
    eglise(80, 140, -4, 4, ROUTE_FINE)
    for a0, a1, b0, b1 in ((-44, 33, -13, 13), (-17, -7, -21, 21), (21, 33, -17, 17)):
        eglise(a0, a1, b0, b1, LIEU)
    im.ecrire(chemin)
    return {"origine_x_cm": ox * 100.0, "origine_y_cm": oy * 100.0, "cote_cm": cote * 100.0, "taille": taille}


if __name__ == "__main__":
    sortie = os.path.join(RACINE, "Saved", "Claude", "TJ1", "carte", "carte_ville.png")
    print(dessiner(sortie, int(sys.argv[1]) if len(sys.argv) > 1 else 2048, nord_en_haut="nord" in sys.argv, sombre="sombre" in sys.argv), sortie)
