"""La scène d'essai des façades stylisées (fiche TASKS/TF1-facades-stylisees.md) : où poser l'immeuble témoin et son voisin, à côté
d'un immeuble actuel de la ville, et d'où les photographier. Python pur : lu par importer.py (Unreal) et lancer.py (photos).

L'immeuble actuel : BAT_0168 de Data/VilleNeuve/Batiments_VilleNeuve.csv (centre, 6 niveaux, 17,9 m de façade), choisi parce qu'il
est en bout de rangée : 26 m libres à côté (une rue) et 25 m libres devant. La carte d'essai pose la tuile de bâtiments de la
ville qui le contient, à sa place (comme dans L_VilleNeuve), et le kit dans la rue libre, à 2 m (une ruelle).

Repères : le plan de la ville (x_m, y_m, lacet) est celui d'Unreal, en mètres. La scène du kit (immeuble.temoins) est dans le
repère de Blender : X le long de la façade, la rue vers -Y.
"""
import csv
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import immeuble as IM  # noqa: E402
import lieux as LX  # noqa: E402
import rue as RU  # noqa: E402
import pierre as PI  # noqa: E402

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TABLE = os.path.join(RACINE, "Data", "VilleNeuve", "Batiments_VilleNeuve.csv")
ANCIEN = "BAT_0168"
COTE_LIBRE = -1          # la rue libre est du côté -u de l'immeuble actuel (u : la normale de sa façade tournée de +90°)
RUELLE_M = 2.0
LARGEUR_SCENE_M = 24.0   # témoin (15 m) + voisin (9 m)


class Scene:
    def __init__(self, table=TABLE):
        with open(table, newline="", encoding="utf-8") as f:
            b = next(l for l in csv.DictReader(f) if l["Name"] == ANCIEN)
        self.ancien = b
        cx, cy, self.z = float(b["x_m"]), float(b["y_m"]), float(b["z_m"])
        a = math.radians(float(b["lacet_deg"]))
        n = (math.cos(a), math.sin(a))                       # vers la rue
        u = (-n[1], n[0])
        self.n = n
        self.ex = (-u[0], -u[1])                             # l'axe X du kit, vu d'Unreal : la rue est à +90° de lui
        self.lacet = math.degrees(math.atan2(self.ex[1], self.ex[0]))
        L, prof = float(b["longueur_m"]), float(b["profondeur_m"])
        bout = (cx + n[0] * prof / 2 + COTE_LIBRE * u[0] * L / 2, cy + n[1] * prof / 2 + COTE_LIBRE * u[1] * L / 2)
        d = RUELLE_M if COTE_LIBRE < 0 else -(RUELLE_M + LARGEUR_SCENE_M)
        self.origine = (bout[0] + self.ex[0] * d, bout[1] + self.ex[1] * d)
        self.centre_ancien = (cx, cy)

    def monde(self, x, y, z=0.0):
        """Un point de la scène du kit (mètres, repère de Blender) -> Unreal (cm)."""
        return ((self.origine[0] + self.ex[0] * x - self.n[0] * y) * 100.0,
                (self.origine[1] + self.ex[1] * x - self.n[1] * y) * 100.0, (self.z + z) * 100.0)

    def piece(self, im, p):
        """Position (cm), lacet (degrés) et échelle d'une pièce de l'immeuble `im` dans Unreal."""
        a = math.radians(im["lacet"])
        c, s = math.cos(a), math.sin(a)
        return self.monde(im["x"] + p["x"] * c - p["y"] * s, im["y"] + p["x"] * s + p["y"] * c, p["z"]), (
            self.lacet - im["lacet"] - p["lacet"]), (p["ex"], p["ey"], p["ez"])

    def vise(self, depuis, vers):
        a, b = self.monde(*depuis), self.monde(*vers)
        dx, dy, dz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
        return a, math.degrees(math.atan2(dz, math.hypot(dx, dy))), math.degrees(math.atan2(dy, dx))

    def vues(self):
        """(nom, position en cm, tangage, lacet) : avant / après de face, le témoin de trois quarts, le commerce, le toit."""
        return [("1_avant_apres",) + self.vise((1.0, -24.0, 1.7), (1.0, 0.0, 9.0)),
                ("2_temoin",) + self.vise((-5.0, -17.0, 1.7), (8.5, 0.0, 9.0)),
                ("3_commerce",) + self.vise((2.5, -8.5, 1.7), (6.5, 0.0, 2.5)),
                ("4_toit",) + self.vise((-7.0, -13.0, 30.0), (9.0, 5.0, 19.5)),
                ("5_escalier",) + self.vise((-9.0, 27.0, 7.0), (5.5, 12.0, 10.5))]

    def chemin_du_toit(self):
        """Les points de passage (cm, Unreal) du trottoir au toit du témoin par l'escalier extérieur."""
        im = IM.temoins()[0]
        return [self.monde(im["x"] + x, im["y"] + y, z) for x, y, z in
                IM.chemin_du_toit(im["longueur"], im["profondeur"], im["etages"])]

    def chemin_de_la_boutique(self):
        """Du trottoir, devant la porte du commerce du témoin (2e travée), jusqu'au milieu de la boutique."""
        x = 1.5 * IM.TRAVEE
        return [self.monde(x, -3.0, 0.0), self.monde(x, -0.5, 0.0), self.monde(x, 1.2, 0.0), self.monde(x + 1.5, 3.0, 0.0)]


class SceneFamilles(Scene):
    """Le terrain des familles de lieux (lieux.temoins, ordre de S9) et de la barre de cité : loin de la ville (3 km), même
    orientation que la scène du témoin (même soleil sur les façades)."""

    def __init__(self, table=TABLE):
        super().__init__(table)
        self.origine, self.z = (3000.0, 3000.0), 0.0

    def immeubles(self):
        liste = LX.temoins()
        cite = next(im for im in IM.familles_temoins() if im["nom"] == "CITE")
        cite["x"] = liste[-1]["x"] + liste[-1]["longueur"] + 7.0
        return liste + [cite]

    def chemins(self):
        """{nom du lieu: points de passage (cm, Unreal)} pour l'essai en jouant : entrer, traverser, sortir."""
        sortie = {}
        for im in self.immeubles():
            pts = LX.chemin(im["longueur"], im["profondeur"], im.get("portes", []))
            if pts:
                sortie[im["nom"].lower()] = [list(self.monde(im["x"] + x, im["y"] + y, 0.0)) for x, y in pts]
        return sortie

    def controle(self):
        """Contre-épreuve de l'essai en jouant : marcher droit dans un mur plein de la banque (2e travée de la façade, une
        fenêtre à barreaux) ; le personnage doit rester dehors. Sans elle, « arrivé » ne prouverait pas que les murs arrêtent."""
        im = next(i for i in self.immeubles() if i["nom"] == "BANQUE")
        x = im["x"] + 1.5 * IM.TRAVEE
        return [list(self.monde(x, -3.5, 0.0)), list(self.monde(x, 2.5, 0.0))]

    def vues(self):
        liste = []
        for k, im in enumerate(self.immeubles()):
            L = im["longueur"]
            h = max(p["z"] for p in im["pieces"])
            d = max(L * 0.85, h * 1.25) + 7.0
            liste.append((f"L{k + 1}_{im['nom'].lower()}",) + self.vise((im["x"] - 0.3 * L, -d, 1.7),
                                                                         (im["x"] + L * 0.5, 0.0, h * 0.45)))
        return liste


SOLEIL_DORE = ((1.0, 0.84, 0.66), 9.0)       # couleur et force du soleil de fin d'après-midi (l'atmosphère le rougit encore)


class SceneRue(Scene):
    """La rue témoin en pente (rue.py : l'image cible_3 du créateur), à 2 km de la ville, sur un socle de 30 m (le bas de la
    rue reste au-dessus de zéro). Même orientation que les autres scènes."""

    def __init__(self, table=TABLE):
        super().__init__(table)
        self.origine, self.z = (2000.0, 2000.0), 30.0
        self.scene = RU.scene()

    def immeubles(self):
        return self.scene["immeubles"]

    def lampes(self):
        return [self.monde(*p) for p in self.scene["lampes"]]

    def soleil(self, angles=None):
        """(tangage, lacet, couleur, force) du soleil doré, pour Unreal : l'avant de la lumière est la direction où elle va.
        angles : (azimut, hauteur) en degrés dans le repère du kit, pour une vue qui demande un autre soleil."""
        d = self.scene["soleil"]
        if angles:
            a, h = math.radians(angles[0]), math.radians(angles[1])
            d = (math.cos(h) * math.cos(a), math.cos(h) * math.sin(a), -math.sin(h))
        _, tangage, lacet = self.vise((0.0, 0.0, 0.0), d)
        force = angles[2] if angles and len(angles) > 2 else SOLEIL_DORE[1]
        return [round(tangage, 2), round(lacet, 2), list(SOLEIL_DORE[0]), force]

    def vues(self):
        return [(v[0],) + self.vise(v[1], v[2]) + (self.soleil(v[3] if len(v) > 3 else None),) for v in self.scene["vues"]]

    def chemin(self):
        return [list(self.monde(*p)) for p in RU.chemin()]

    def depart(self):
        """Où poser le personnage pour la photo à la 3e personne (comme l'image) : position (cm) et lacet du regard."""
        nom, depuis, vers = self.scene["vues"][0][:3]
        pos, _, lacet = self.vise((depuis[0] + 3.0, depuis[1], depuis[2] - 1.75 - 3.0 * RU.PENTE), vers)
        return [list(pos), lacet]


class ScenePierre(Scene):
    """La rangée de maisons de pierre de la vieille ville sur terrain plat (pierre.temoins), sur son terrain à part, en plein
    jour comme les familles."""

    def __init__(self, table=TABLE):
        super().__init__(table)
        self.origine, self.z = (1000.0, 3000.0), 0.0

    def immeubles(self):
        return PI.temoins()

    def vues(self):
        return [("P1_pierre_rangee",) + self.vise((18.0, -30.0, 1.75), (36.0, 0.0, 7.0)),
                ("P2_pierre_commerce",) + self.vise((10.0, -9.0, 1.7), (16.5, 0.0, 2.6)),
                ("P3_pierre_isolee",) + self.vise((88.0, -17.0, 1.75), (79.0, 3.0, 6.0))]


def soleil_jour(scene=None):
    """Le soleil fixe de la carte d'essai (importer.lumiere) : (tangage, lacet, couleur, force)."""
    sc = scene or Scene()
    return [-50.0, round(math.degrees(math.atan2(-sc.n[1], -sc.n[0])) + 40.0, 2), [1.0, 1.0, 1.0], 7.0]


def immeubles(variante="A"):
    return IM.temoins(variante)


if __name__ == "__main__":
    s = Scene()
    print("ancien", s.ancien["Name"], s.centre_ancien, "origine du kit", s.origine, "lacet", round(s.lacet, 1))
    for v in s.vues():
        print(v)
