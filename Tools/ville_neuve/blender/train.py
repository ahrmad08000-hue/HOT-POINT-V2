"""DA8 (31/12) : les voitures des trains (fiche TASKS/DA8-train.md). Repère d'une voiture : x vers l'avant, z = 0 sur le rail,
14 m de long, 3 m de large, plancher à 1,05 m (le dessus des quais), bogies à 4,5 m du milieu (HotPointTrain.cpp).

  BLENDER_USER_EXTENSIONS=<dossier vide> blender -b --factory-startup --python Tools/ville_neuve/blender/train.py -- [options]
  --fbx <dossier>    VN_Rame_<TYPE>.fbx (caisse), _Vitres, _PortesAvant, _PortesArriere
  --rendu <dossier>  images de contrôle

Boucle : brique et crème. Navette du pont : vert pétrole et crème. Wagon d'argent : acier et bande dorée (le butin)."""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).parent))
import commun as C  # noqa: E402
import gare as G  # noqa: E402

G.MATIERES.update({
    "VN_Rame_Brique": ("#9C5645", 0.45, 0.15, 0.0),
    "VN_Rame_Vert": ("#2F6459", 0.45, 0.15, 0.0),
    "VN_Rame_Creme": ("#E7DCC3", 0.5, 0.05, 0.0),
    "VN_Rame_Toit": ("#66798B", 0.45, 0.35, 0.0),
    "VN_Rame_Noir": ("#232528", 0.55, 0.2, 0.0),
    "VN_Rame_Metal": ("#7A7D80", 0.35, 0.8, 0.0),
    "VN_Rame_Acier": ("#8D9093", 0.5, 0.55, 0.0),
    "VN_Rame_Or": ("#C9A14A", 0.35, 0.8, 0.0),
    "VN_Rame_Int": ("#D6C4A4", 0.85, 0.0, 0.18),
    "VN_Rame_Sol": ("#6E5A4A", 0.8, 0.0, 0.05),
    "VN_Rame_Siege": ("#2F6459", 0.75, 0.0, 0.05),
    "VN_Rame_Lampe": ("#FFE4B5", 0.6, 0.0, 2.5),
    "VN_Rame_Phare": ("#FFF3D0", 0.3, 0.0, 4.0),
    "VN_Rame_Feu": ("#C0392B", 0.4, 0.0, 1.6),
    "VN_Rame_Verre": ("#8FB6CC", 0.08, 0.3, 0.0),
})
P = "VN_Rame_"
PORTES = (-4.2, 4.2)        # le milieu de chaque porte, des deux côtés
LARGE = 1.3                 # une porte : deux vantaux de 0,65


class Voiture:
    def __init__(self):
        self.caisse, self.vitres, self.avant, self.arriere = G.Atelier(), G.Atelier(), G.Atelier(), G.Atelier()

    def b(self, x0, x1, y0, y1, z0, z1, mat, ou=None):
        (ou or self.caisse).boite(x0, x1, y0, y1, z0, z1, P + mat)

    def profil_x(self, poly, y0, y1, mat, ou=None):
        """poly [(x, z)] extrudé en largeur."""
        (ou or self.caisse).extrude(poly, y0, y1, P + mat, axe="v")

    def profil_y(self, poly, x0, x1, mat, ou=None):
        """poly [(y, z)] extrudé en longueur."""
        (ou or self.caisse).extrude(poly, x0, x1, P + mat, axe="u")

    def roue(self, x, y, mat="Noir"):
        n = 16
        self.profil_x([(x + 0.42 * math.cos(2 * math.pi * i / n), 0.42 + 0.42 * math.sin(2 * math.pi * i / n)) for i in range(n)],
                      y - 0.07, y + 0.07, mat)
        self.profil_x([(x + 0.17 * math.cos(2 * math.pi * i / n), 0.42 + 0.17 * math.sin(2 * math.pi * i / n)) for i in range(n)],
                      y - 0.1, y + 0.1, "Metal")


def roulement(v):
    """Bogies, châssis (dessus à 1,05 m) et attelages."""
    for x in (-4.5, 4.5):
        v.b(x - 1.35, x + 1.35, -0.6, 0.6, 0.42, 0.72, "Noir")
        for y in (-1.02, 0.9):
            v.b(x - 1.45, x + 1.45, y, y + 0.12, 0.45, 0.68, "Noir")
        for dx in (-0.85, 0.85):
            for y in (-0.72, 0.72):
                v.roue(x + dx, y)
        v.b(x - 0.35, x + 0.35, -0.9, 0.9, 0.68, 0.8, "Metal")
    v.b(-6.95, 6.95, -1.4, 1.4, 0.78, 1.02, "Noir")
    for s in (-1, 1):
        v.b(s * 6.95, s * 7.38, -0.12, 0.12, 0.8, 0.96, "Metal")


def toit(v, x0, x1, mat="Toit", z=3.45):
    v.profil_y([(-1.53, z), (-1.44, z + 0.18), (-1.05, z + 0.33), (0.0, z + 0.4), (1.05, z + 0.33), (1.44, z + 0.18), (1.53, z),
                (1.42, z - 0.04), (-1.42, z - 0.04)], x0, x1, mat)


def paroi(v, x0, x1, teinte, fenetres=True):
    """Un pan de côté (des deux côtés) : allège, vitres entre montants, bandeau haut, liseré crème."""
    for s in (-1, 1):
        y0, y1 = s * 1.42, s * 1.5
        v.b(x0, x1, y0, y1, 1.02, 1.95, teinte)
        v.b(x0, x1, y0, y1, 3.0, 3.45, teinte)
        v.b(x0, x1, s * 1.49, s * 1.515, 1.68, 1.84, "Creme")
        v.b(x0, x1, s * 1.49, s * 1.515, 3.08, 3.14, "Creme")
        if not fenetres:
            v.b(x0, x1, y0, y1, 1.95, 3.0, teinte)
            continue
        n = max(1, round((x1 - x0) / 1.25))
        pas = (x1 - x0) / n
        for i in range(n + 1):
            x = x0 + pas * i
            v.b(max(x0, x - 0.07), min(x1, x + 0.07), y0, y1, 1.95, 3.0, "Creme")
        v.b(x0, x1, s * 1.41, s * 1.52, 1.91, 1.98, "Noir")
        v.b(x0, x1, s * 1.45, s * 1.46, 1.95, 3.0, "Verre", v.vitres)


def portes(v, teinte):
    """Les ouvertures (seuil, linteau) et les quatre vantaux de chaque côté ; l'avant glisse vers +x, l'arrière vers -x."""
    for c in PORTES:
        for s in (-1, 1):
            v.b(c - LARGE / 2, c + LARGE / 2, s * 1.42, s * 1.5, 3.05, 3.45, teinte)
            v.b(c - LARGE / 2, c + LARGE / 2, s * 1.34, s * 1.52, 1.0, 1.06, "Metal")
            for x0, x1, ou in ((c + 0.01, c + LARGE / 2, v.avant), (c - LARGE / 2, c - 0.01, v.arriere)):
                y0, y1 = s * 1.52, s * 1.57
                v.b(x0, x1, y0, y1, 1.07, 2.0, "Creme", ou)
                v.b(x0, x1, y0, y1, 2.86, 3.04, "Creme", ou)
                v.b(x0, x0 + 0.09, y0, y1, 2.0, 2.86, "Creme", ou)
                v.b(x1 - 0.09, x1, y0, y1, 2.0, 2.86, "Creme", ou)
                v.b(x0 + 0.09, x1 - 0.09, s * 1.54, s * 1.55, 2.0, 2.86, "Verre", ou)
                v.b(x0 + 0.02, x1 - 0.02, s * 1.565, s * 1.585, 1.45, 1.55, teinte, ou)


def interieur(v, x0, x1):
    v.b(x0, x1, -1.42, 1.42, 1.02, 1.06, "Sol")
    v.b(x0, x1, -1.4, 1.4, 3.36, 3.42, "Int")
    v.b(x0 + 0.4, x1 - 0.4, -0.12, 0.12, 3.33, 3.37, "Lampe")
    libres = [(x0 + 0.15, PORTES[0] - LARGE / 2 - 0.15), (PORTES[0] + LARGE / 2 + 0.15, PORTES[1] - LARGE / 2 - 0.15),
              (PORTES[1] + LARGE / 2 + 0.15, x1 - 0.15)]
    for a, b in libres:
        if b - a < 0.6:
            continue
        for s in (-1, 1):
            v.b(a, b, s * 0.82, s * 1.38, 1.45, 1.56, "Siege")
            v.b(a, b, s * 1.28, s * 1.4, 1.56, 2.0, "Siege")
            v.b(a + 0.05, b - 0.05, s * 0.9, s * 1.3, 1.06, 1.45, "Noir")
    for c in PORTES:
        for s in (-1, 1):
            for dx in (-0.82, 0.82):
                v.b(c + dx - 0.025, c + dx + 0.025, s * 0.72, s * 0.77, 1.06, 3.36, "Metal")


def bout(v, x, teinte):
    """La cloison d'un bout de voiture, avec sa porte de passage."""
    s = 1 if x > 0 else -1
    a, b = x - s * 0.08, x
    v.b(a, b, -1.42, -0.55, 1.02, 3.45, teinte)
    v.b(a, b, 0.55, 1.42, 1.02, 3.45, teinte)
    v.b(a, b, -0.55, 0.55, 3.1, 3.45, teinte)
    v.b(a, b, -0.55, 0.55, 1.02, 3.1, "Noir")


def voiture(teinte):
    v = Voiture()
    roulement(v)
    paroi(v, -6.9, PORTES[0] - LARGE / 2, teinte)
    paroi(v, PORTES[0] + LARGE / 2, PORTES[1] - LARGE / 2, teinte)
    paroi(v, PORTES[1] + LARGE / 2, 6.9, teinte)
    portes(v, teinte)
    interieur(v, -6.82, 6.82)
    bout(v, -6.9, teinte)
    bout(v, 6.9, teinte)
    toit(v, -6.95, 6.95)
    for x in (-2.4, 2.4):
        v.b(x - 1.0, x + 1.0, -0.7, 0.7, 3.8, 4.02, "Toit")
    return v


def cabine(teinte, sens):
    """Une voiture de bout de la navette : nez vitré du côté `sens` (+1 avant, -1 arrière)."""
    v = Voiture()
    roulement(v)

    def x(a):
        return a * sens

    def pan(a, b, fenetres=True):
        paroi(v, min(x(a), x(b)), max(x(a), x(b)), teinte, fenetres)

    pan(-6.9, PORTES[0] - LARGE / 2)
    pan(PORTES[0] + LARGE / 2, PORTES[1] - LARGE / 2)
    pan(PORTES[1] + LARGE / 2, 5.5)
    portes(v, teinte)
    interieur(v, *sorted((x(-6.82), x(5.4))))
    bout(v, x(-6.9), teinte)
    bout(v, x(5.45), teinte)
    toit(v, *sorted((x(-6.95), x(5.9))))
    # le nez : bas en avant, grand pare-brise incliné, côtés pleins
    v.profil_x([(x(5.5), 1.02), (x(7.05), 1.02), (x(7.15), 1.55), (x(7.0), 1.95), (x(5.5), 1.95)], -1.5, 1.5, teinte)
    v.profil_x([(x(7.02), 1.95), (x(7.05), 2.02), (x(6.45), 3.3), (x(6.38), 3.28)], -1.3, 1.3, "Verre", v.vitres)
    for s in (-1, 1):
        v.profil_x([(x(5.5), 1.95), (x(7.0), 1.95), (x(6.4), 3.35), (x(5.5), 3.45)], s * 1.3, s * 1.5, teinte)
        v.b(min(x(5.75), x(6.3)), max(x(5.75), x(6.3)), s * 1.49, s * 1.52, 2.2, 2.95, "Noir")
        v.b(min(x(7.08), x(7.17)), max(x(7.08), x(7.17)), s * 0.85, s * 1.2, 1.28, 1.5, "Phare" if sens > 0 else "Feu")
    v.profil_x([(x(5.5), 3.45), (x(6.4), 3.3), (x(6.3), 3.55), (x(5.9), 3.72), (x(5.5), 3.8)], -1.48, 1.48, "Toit")
    v.b(min(x(7.05), x(7.2)), max(x(7.05), x(7.2)), -1.5, 1.5, 0.82, 1.14, "Creme")
    return v


def motrice():
    v = Voiture()
    roulement(v)
    v.b(-6.9, 6.9, -1.45, 1.45, 1.02, 1.12, "Metal")                       # passerelle
    v.b(-6.7, 3.6, -1.12, 1.12, 1.12, 3.05, "Brique")                      # capot moteur
    v.profil_y([(-1.12, 3.05), (-0.95, 3.3), (0.95, 3.3), (1.12, 3.05)], -6.7, 3.6, "Toit")
    v.b(-6.72, 3.6, -1.135, 1.135, 1.72, 1.86, "Creme")
    for x in (-5.6, -3.9, -2.2, -0.5):
        for s in (-1, 1):
            v.b(x, x + 1.2, s * 1.11, s * 1.15, 2.05, 2.85, "Noir")
            for k in range(4):
                v.b(x + 0.05, x + 1.15, s * 1.14, s * 1.17, 2.12 + 0.19 * k, 2.18 + 0.19 * k, "Metal")
    v.b(-4.9, -3.7, -0.35, 0.35, 3.3, 3.75, "Noir")                        # échappement
    v.b(1.0, 2.6, -0.7, 0.7, 3.3, 3.45, "Metal")
    v.b(-2.1, 2.1, -1.2, 1.2, 0.35, 0.8, "Noir")                           # réservoir
    for s in (-1, 1):
        v.b(-6.8, 3.5, s * 1.38, s * 1.43, 2.1, 2.17, "Creme")             # main courante
        for k in range(8):
            x = -6.75 + 1.45 * k
            v.b(x, x + 0.05, s * 1.38, s * 1.43, 1.12, 2.1, "Creme")
    # la cabine de conduite, à l'avant
    v.profil_x([(3.6, 1.12), (6.75, 1.12), (6.85, 2.2), (3.6, 2.2)], -1.47, 1.47, "Brique")
    for s in (-1, 1):
        v.profil_x([(3.6, 2.2), (3.85, 2.2), (3.85, 3.5), (3.6, 3.5)], s * 1.35, s * 1.47, "Brique")
        v.profil_x([(6.3, 2.2), (6.85, 2.2), (6.4, 3.45), (6.1, 3.5)], s * 1.35, s * 1.47, "Brique")
        v.b(3.85, 6.3, s * 1.35, s * 1.47, 3.2, 3.5, "Brique")
        v.b(3.85, 6.35, s * 1.4, s * 1.41, 2.2, 3.2, "Verre", v.vitres)
        v.b(3.6, 6.86, s * 1.46, s * 1.49, 1.72, 1.86, "Creme")
        v.b(6.8, 6.92, s * 0.8, s * 1.15, 1.35, 1.58, "Phare")
        v.b(-6.78, -6.68, s * 0.8, s * 1.05, 1.35, 1.55, "Feu")
    v.profil_x([(6.82, 2.2), (6.86, 2.24), (6.4, 3.45), (6.33, 3.43)], -1.35, 1.35, "Verre", v.vitres)
    v.b(3.6, 3.7, -1.35, 1.35, 2.2, 3.5, "Brique")
    v.b(4.6, 5.4, -0.9, 0.9, 1.12, 2.1, "Noir")                            # pupitre
    toit(v, 3.55, 6.45, "Creme", 3.48)
    v.b(6.85, 7.05, -1.45, 1.45, 0.55, 1.05, "Creme")                      # chasse-obstacles
    for k in range(5):
        v.b(7.04, 7.08, -1.3 + 0.6 * k, -1.0 + 0.6 * k, 0.6, 1.0, "Noir")
    return v


def argent():
    """Le wagon d'argent : caisse blindée, nervures rivetées, fentes grillagées, porte forte, bande dorée."""
    v = Voiture()
    roulement(v)
    v.b(-6.7, 6.7, -1.48, 1.48, 1.02, 3.4, "Acier")
    toit(v, -6.75, 6.75, "Noir", 3.38)
    for x in (-6.6, -4.95, -3.3, -1.65, 1.65, 3.3, 4.95, 6.6):
        for s in (-1, 1):
            v.b(x - 0.09, x + 0.09, s * 1.47, s * 1.55, 1.02, 3.4, "Noir")
            for z in (1.25, 2.1, 2.55, 3.2):
                v.b(x - 0.035, x + 0.035, s * 1.54, s * 1.575, z - 0.035, z + 0.035, "Metal")
    for s in (-1, 1):
        v.b(-6.68, 6.68, s * 1.475, s * 1.5, 1.55, 1.8, "Or")
        v.b(-0.95, 0.95, s * 1.47, s * 1.54, 1.1, 3.05, "Metal")           # porte forte
        v.b(-0.85, 0.85, s * 1.53, s * 1.56, 1.2, 2.95, "Acier")
        v.b(0.45, 0.62, s * 1.55, s * 1.63, 1.95, 2.25, "Or")
        for x in (-4.1, -2.45, 2.45, 4.1):
            v.b(x - 0.45, x + 0.45, s * 1.47, s * 1.5, 2.55, 2.95, "Noir")
            for k in range(4):
                v.b(x - 0.33 + 0.22 * k, x - 0.29 + 0.22 * k, s * 1.5, s * 1.53, 2.55, 2.95, "Metal")
    for x in (-3.0, 3.0):
        v.b(x - 0.6, x + 0.6, -0.6, 0.6, 3.72, 3.86, "Metal")
    return v


TYPES = {
    "MOTRICE": motrice,
    "VOITURE": lambda: voiture("Brique"),
    "ARGENT": argent,
    "VOITURE_NAVETTE": lambda: voiture("Vert"),
    "CABINE": lambda: cabine("Vert", 1),
    "CABINE_ARRIERE": lambda: cabine("Vert", -1),
}


def objets(nom, v, decalage=Matrix.Identity(4)):
    out = []
    for suffixe, atelier, chanfrein in (("", v.caisse, True), ("_Vitres", v.vitres, False), ("_PortesAvant", v.avant, False),
                                        ("_PortesArriere", v.arriere, False)):
        if not atelier.bm:
            continue
        G.ARRONDI = 0.03
        ob = atelier.objets(f"VN_Rame_{nom}{suffixe}", list(atelier.bm), decalage, chanfrein=chanfrein)
        out.append(ob)
    return out


def rendre(dossier):
    sc = bpy.context.scene
    place = 0.0
    for suite in (("CABINE_ARRIERE", "VOITURE_NAVETTE", "CABINE"), ("ARGENT", "VOITURE", "MOTRICE")):
        x = 0.0
        for nom in suite:
            objets(nom, TYPES[nom](), Matrix.Translation((x, place, 0.0)))
            x += 14.8
        place += 8.0
    G.MATIERES["VN_Rame_Quai"] = ("#B9B2A4", 0.85, 0.0, 0.0)
    a = G.Atelier()
    a.boite(-12, 42, -5.6, -1.6, 0.75, 1.05, "VN_Rame_Quai")
    a.boite(-12, 42, -9.0, 16.0, -0.3, -0.1, "VN_Rame_Sol")
    for y in (-0.72, 0.72, 7.28, 8.72):
        a.boite(-12, 42, y - 0.04, y + 0.04, -0.08, 0.0, "VN_Rame_Metal")
    for x, couleur in ((8.0, "VN_Rame_Acier"), (19.0, "VN_Rame_Noir")):    # des gens, pour l'échelle
        a.boite(x, x + 0.45, -3.2, -2.9, 1.05, 2.5, couleur)
        a.boite(x + 0.06, x + 0.39, -3.2, -2.9, 2.52, 2.87, "VN_Rame_Int")
    a.objets("decor", list(a.bm), Matrix.Identity(4), chanfrein=False)
    monde = bpy.data.worlds.new("ciel")
    sc.world = monde
    monde.use_nodes = True
    fond = monde.node_tree.nodes.get("Background")
    fond.inputs["Color"].default_value = (*C.lineaire("#9FC4EE"), 1.0)
    fond.inputs["Strength"].default_value = 0.85
    soleil = bpy.data.lights.new("soleil", "SUN")
    soleil.energy, soleil.angle, soleil.color = 3.6, math.radians(3), (1.0, 0.94, 0.84)
    s = bpy.data.objects.new("soleil", soleil)
    s.rotation_euler = Vector((-0.45, 0.55, -0.7)).to_track_quat("-Z", "Y").to_euler()
    sc.collection.objects.link(s)
    cam = bpy.data.cameras.new("cam")
    co = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    moteurs = [i.identifier for i in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items]
    sc.render.engine = "BLENDER_EEVEE" if "BLENDER_EEVEE" in moteurs else "BLENDER_EEVEE_NEXT"
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x, sc.render.resolution_y = 1400, 700
    for vue, pos, vise, focale in (("navette", (52, -22, 8), (18, 0, 2), 40), ("boucle", (50, -14, 9), (18, 8, 2), 38),
                                   ("quai", (1.5, -4.2, 2.75), (16, -0.8, 2.1), 24), ("dedans", (9.0, 0.0, 2.6), (20.0, 0.0, 2.1), 18)):
        co.location = pos
        co.rotation_euler = (Vector(vise) - Vector(pos)).to_track_quat("-Z", "Y").to_euler()
        cam.lens = focale
        sc.render.filepath = str(Path(dossier) / f"rame_{vue}.png")
        bpy.ops.render.render(write_still=True)


def main():
    args = C.arguments()
    opt = dict(zip(args[::2], args[1::2]))
    C.scene_vide()
    if "--fbx" in opt:
        dossier = Path(opt["--fbx"])
        dossier.mkdir(parents=True, exist_ok=True)
        for vieux in dossier.glob("VN_Rame_*.fbx"):
            vieux.unlink()
        for nom, fabrique in TYPES.items():
            for ob in objets(nom, fabrique()):
                ob.data.calc_loop_triangles()
                C.note(f"{ob.name} : {len(ob.data.loop_triangles)} triangles")
                C.exporter_fbx([ob], str(dossier / f"{ob.name}.fbx"))
                bpy.data.objects.remove(ob)
    if "--rendu" in opt:
        C.scene_vide()
        Path(opt["--rendu"]).mkdir(parents=True, exist_ok=True)
        rendre(opt["--rendu"])


if __name__ == "__main__":
    main()
