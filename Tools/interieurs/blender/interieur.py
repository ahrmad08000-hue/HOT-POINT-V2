"""Fabrique un intérieur dans Blender d'après son plan (fiche TASKS/TM3i-interieurs.md ; plan : Tools/interieurs/disposition.py).

  blender.exe -b --factory-startup --python-exit-code 1 --python Tools/interieurs/blender/interieur.py -- TABAC [rendu]

Écrit dans Saved/Claude/TM3i/blender/ (hors Git) :
  - <TYPE>.blend ;
  - fbx/SM_Int_<Type>.fbx (coque et meubles fixes, un seul maillage, repère commun : X vers la façade, Y à droite en regardant
    la rue depuis l'intérieur, origine au centre du lieu) ; fbx/SM_Int_Battant_*.fbx (battants, charnière à l'origine) ;
  - avec « rendu » : vues/<TYPE>_coupe.png (vue en coupe, plafond et deux murs de devant retirés) et vues/<TYPE>_entree.png
    (à hauteur d'yeux, 1,65 m, depuis l'entrée), au moteur Cycles sur la carte graphique.
Réutilise en lecture les outils communs de la carte (Tools/ville_neuve/blender/commun.py : matières, maillages, export FBX).
"""
import math
import os
import random
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
OUTILS = os.path.dirname(ICI)
RACINE = os.path.dirname(os.path.dirname(OUTILS))
sys.path.insert(0, OUTILS)
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve", "blender"))
import bpy  # noqa: E402
import commun as C  # noqa: E402
from mathutils import Vector  # noqa: E402

import disposition as DP  # noqa: E402

SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3i", "blender")

# style A « Midi chaleureux » (choix du créateur du 06/11 ; couleurs du croquis A) : nom -> (couleur sRGB, rugosité, métal)
STYLE_A = {
    "TM3i_Tomettes": ("#B9673F", 0.8, 0.0), "TM3i_Joint": ("#8C6A50", 0.95, 0.0), "TM3i_Enduit": ("#EAD9BC", 0.9, 0.0),
    "TM3i_Plafond": ("#EFE6D6", 0.9, 0.0), "TM3i_Lambris": ("#8A5A35", 0.6, 0.0), "TM3i_Bois": ("#7A4B2A", 0.55, 0.0),
    "TM3i_Zinc": ("#AAB1B4", 0.35, 0.8), "TM3i_Presentoir": ("#5E3B22", 0.6, 0.0), "TM3i_Etagere": ("#6A4428", 0.6, 0.0),
    "TM3i_Metal": ("#3B3B3B", 0.4, 0.7), "TM3i_Caisse": ("#2D2F33", 0.5, 0.2), "TM3i_Ecran": ("#7FB7A6", 0.3, 0.0),
    "TM3i_Grattage": ("#D9B44A", 0.6, 0.0), "TM3i_Coffre": ("#3A3D40", 0.4, 0.6), "TM3i_Assise": ("#3D2C22", 0.6, 0.0),
    "TM3i_Marbre": ("#EFE9DF", 0.3, 0.0), "TM3i_Ardoise": ("#2F3A2E", 0.8, 0.0), "TM3i_Laiton": ("#C8A24A", 0.3, 1.0),
    "TM3i_Lumiere": ("#FFC77A", 0.5, 0.0), "TM3i_Porte": ("#6D4A2E", 0.55, 0.0), "TM3i_Porte_Vitree": ("#4B3424", 0.5, 0.0),
    "TM3i_Verre": ("#D6EEF5", 0.05, 0.0), "TM3i_Objets": ("#FFFFFF", 0.6, 0.0),
}
COULEURS_OBJETS = ["#C9B79C", "#9A3B30", "#E9E1D0", "#5E6B4F", "#7D5A8A", "#D8C06A", "#B06A4A"]   # paquets inventés, sans marque
COULEURS_TASSES = ["#F1ECE2", "#C96A3A", "#E2C25A", "#8FB07A", "#6B4A35"]                        # tasses, bocaux, sirops


def _matieres():
    C.MATIERES.update(STYLE_A)
    C.LUMINEUSES["TM3i_Lumiere"] = 12.0
    C.LUMINEUSES["TM3i_Ecran"] = 1.5
    C.SOMMETS_COLORES.update({"TM3i_Tomettes", "TM3i_Objets"})


def _boite(sommets, faces, mats, couleurs, b, imat, couleur=(1.0, 1.0, 1.0)):
    """Ajoute une boîte (8 sommets, 6 faces) ; faces tournées vers dehors dans le repère du plan."""
    x0, y0, z0, x1, y1, z1 = b
    n = len(sommets)
    sommets += [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    # vues de dehors, dans le sens des aiguilles d'une montre du repère du plan (commun.maillage les retourne pour Blender)
    for f in ((0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)):
        faces.append([n + k for k in f])
        mats.append(imat)
        couleurs.append(couleur)


def _cylindre(sommets, faces, mats, couleurs, cx, cy, z0, z1, r, imat, couleur=(1.0, 1.0, 1.0), n=20):
    """Ajoute un cylindre debout (n côtés) ; faces tournées vers dehors (même sens que `_boite`)."""
    base = len(sommets)
    for i in range(n):
        a = 2 * math.pi * i / n
        sommets.append((cx + r * math.cos(a), cy + r * math.sin(a), z0))
    for i in range(n):
        a = 2 * math.pi * i / n
        sommets.append((cx + r * math.cos(a), cy + r * math.sin(a), z1))
    faces.append([base + i for i in range(n)][::-1])
    faces.append([base + n + i for i in range(n)])
    mats += [imat, imat]
    couleurs += [couleur, couleur]
    for i in range(n):
        j = (i + 1) % n
        faces.append([base + i, base + j, base + n + j, base + n + i])
        mats.append(imat)
        couleurs.append(couleur)


def _objet(nom, boites, coll, extra=None):
    """Un objet maillage fait de boîtes (x0, y0, z0, x1, y1, z1, matière, couleur linéaire ou None) et de cylindres
    ("cyl", cx, cy, z0, z1, rayon, matière, couleur ou None)."""
    noms = sorted({(b[6] if b[0] == "cyl" else b[6]) for b in boites})
    s, f, m, c = [], [], [], []
    for b in boites:
        if b[0] == "cyl":
            _cylindre(s, f, m, c, b[1], b[2], b[3], b[4], b[5], noms.index(b[6]), b[7] or (1.0, 1.0, 1.0))
        else:
            _boite(s, f, m, c, b[:6], noms.index(b[6]), b[7] or (1.0, 1.0, 1.0))
    return C.maillage(nom, s, f, m, noms, coll, couleurs=c, lisse=False)


def _meuble(p, b):
    """Formes des meubles du plan dont la boîte n'est que l'encombrement : tables rondes, tabourets, chaises."""
    cx, cy = (b.x0 + b.x1) / 2, (b.y0 + b.y1) / 2
    if b.nom.startswith("TABLE_"):
        r = (b.x1 - b.x0) / 2
        return [("cyl", cx, cy, 0.0, 0.03, 0.22, "TM3i_Metal", None), ("cyl", cx, cy, 0.03, b.z1 - 0.04, 0.035, "TM3i_Metal", None),
                ("cyl", cx, cy, b.z1 - 0.04, b.z1, r, b.matiere, None)]
    if b.nom.startswith("TABOURET_"):
        r = (b.x1 - b.x0) / 2
        return [("cyl", cx, cy, 0.0, 0.02, r * 0.85, "TM3i_Metal", None), ("cyl", cx, cy, 0.02, b.z1 - 0.07, 0.03, "TM3i_Metal", None),
                ("cyl", cx, cy, 0.3, 0.32, r * 0.75, "TM3i_Metal", None), ("cyl", cx, cy, b.z1 - 0.07, b.z1, r, b.matiere, None)]
    if b.nom.startswith("CHAISE_"):
        k = b.nom[len("CHAISE_"):-1]
        table = next(t_ for t_ in p.boites if t_.nom == f"TABLE_{k}")
        tx, ty = (table.x0 + table.x1) / 2, (table.y0 + table.y1) / 2
        assise, e = 0.46, 0.04
        out = [(b.x0, b.y0, assise - 0.04, b.x1, b.y1, assise, b.matiere, None)]
        for (px, py) in ((b.x0, b.y0), (b.x1 - e, b.y0), (b.x0, b.y1 - e), (b.x1 - e, b.y1 - e)):
            out.append((px, py, 0.0, px + e, py + e, assise - 0.04, "TM3i_Metal", None))
        # le dossier, du côté opposé à la table
        if abs(cx - tx) > abs(cy - ty):
            xd = b.x1 - e if cx > tx else b.x0
            out.append((xd, b.y0, assise, xd + e, b.y1, b.z1, b.matiere, None))
        else:
            yd = b.y1 - e if cy > ty else b.y0
            out.append((b.x0, yd, assise, b.x1, yd + e, b.z1, b.matiere, None))
        return out
    return None


def _sol_tomettes(p, coll):
    """Le sol : une dalle de joint, et des tomettes de 0,25 m légèrement en relief, à la teinte un peu variée."""
    x0, y0, x1, y1 = p.interieur()
    rng = random.Random(1789)
    base = C.lineaire(STYLE_A["TM3i_Tomettes"][0])
    boites = [(x0, y0, -0.1, x1, y1, -0.002, "TM3i_Joint", None)]
    pas, joint = 0.25, 0.008
    nx, ny = int((x1 - x0) / pas), int((y1 - y0) / pas)
    for i in range(nx + 1):
        for j in range(ny + 1):
            a, b = x0 + i * pas + joint, y0 + j * pas + joint
            c, d = min(x1, a + pas - 2 * joint), min(y1, b + pas - 2 * joint)
            if c <= a or d <= b:
                continue
            k = 0.86 + rng.random() * 0.22
            boites.append((a, b, -0.002, c, d, 0.0, "TM3i_Tomettes", tuple(min(1.0, v * k) for v in base)))
    return _objet("Int_Sol", boites, coll)


def _details(p):
    """Petits objets posés : cartouches du présentoir de tabac, tasses et bocaux des étagères (couleurs inventées)."""
    out = []
    pres = next(b for b in p.boites if b.nom == "PRESENTOIR_TABAC")
    # le présentoir est contre le mur du fond (x mini) : les cartouches sur sa face avant (x maxi)
    for r in range(5):
        for k in range(9):
            ya = pres.y0 + 0.1 + k * (pres.y1 - pres.y0 - 0.2) / 9.0
            za = pres.z0 + 0.1 + r * 0.27
            coul = C.lineaire(COULEURS_OBJETS[(r * 3 + k) % len(COULEURS_OBJETS)])
            out.append((pres.x1, ya, za, pres.x1 + 0.02, ya + 0.22, za + 0.18, "TM3i_Objets", tuple(coul)))
    for b in p.boites:
        if not b.nom.startswith("ETAGERE_"):
            continue
        n = 10
        for k in range(n):
            ya = b.y0 + 0.08 + k * (b.y1 - b.y0 - 0.16) / n
            h = 0.12 + (k % 3) * 0.05
            coul = C.lineaire(COULEURS_TASSES[(k + int(b.z0 * 10)) % len(COULEURS_TASSES)])
            out.append((b.x0 + 0.05, ya, b.z1, b.x0 + 0.19, ya + 0.16, b.z1 + h, "TM3i_Objets", tuple(coul)))
    return out


def construire(p):
    _matieres()
    sc = C.scene_vide()
    coll = C.collection("Interieur")
    objets = {"Int_Sol": _sol_tomettes(p, coll)}
    groupes = {}
    remplaces = DP.boites_remplacees(p)     # leurs objets de pack sont posés dans Unreal (fiche §2 bis) : rendus ici, pas exportés
    for b in p.boites:
        if b.role == "SOL":
            continue
        if b.nom in remplaces:
            cle = "Int_Pack"
        elif b.role == "MUR" and b.nom.startswith("MUR_"):
            cle = "Int_Mur_" + b.nom.split("_")[1].capitalize()
        elif b.role == "PLAFOND":
            cle = "Int_Plafond"
        elif b.role == "LAMPE":
            cle = "Int_Lampes"
        else:
            cle = "Int_Meubles"
        forme = _meuble(p, b)
        if forme:
            groupes.setdefault(cle, []).extend(forme)
            continue
        groupes.setdefault(cle, []).append((b.x0, b.y0, b.z0, b.x1, b.y1, b.z1, b.matiere, None))
    groupes["Int_Meubles"] += _details(p)
    for cle, boites in groupes.items():
        objets[cle] = _objet(cle, boites, coll)
    # battants : charnière à l'origine, battant fermé le long de +X (local), épaisseur vers +Y, hauteur vers +Z
    modeles = {}
    for bt in p.battants:
        cle = f"SM_Int_Battant_{'Vitre' if 'Vitree' in bt.matiere else 'Plein'}_{int(round(bt.largeur * 100)):03d}"
        if cle in modeles:
            continue
        L, e, H = bt.largeur, bt.epaisseur, bt.hauteur
        if "Vitree" in bt.matiere:
            cadre = 0.08
            boites = [(0, 0, 0, L, e, cadre, bt.matiere, None), (0, 0, H - cadre, L, e, H, bt.matiere, None),
                      (0, 0, 0, cadre, e, H, bt.matiere, None), (L - cadre, 0, 0, L, e, H, bt.matiere, None),
                      (cadre, e * 0.4, cadre, L - cadre, e * 0.6, H - cadre, "TM3i_Verre", None),
                      (L - 0.16, -0.06, 1.0, L - 0.12, e + 0.06, 1.2, "TM3i_Laiton", None)]
        else:
            boites = [(0, 0, 0, L, e, H, bt.matiere, None), (L - 0.12, -0.05, 1.0, L - 0.06, e + 0.05, 1.05, "TM3i_Laiton", None)]
        ob = _objet(cle, boites, coll)
        ob.location = (0, 0, -500)                      # rangés sous la scène (rendus), remis à l'origine pour l'export
        modeles[cle] = ob
    C.note(f"{p.type} : {len(p.boites)} boîtes, {sum(len(o.data.polygons) for o in objets.values())} faces, "
           f"{len(modeles)} battants")
    return sc, objets, modeles


def exporter(p, objets, modeles):
    dossier = os.path.join(SORTIE, "fbx")
    # un seul maillage pour la coque et les meubles (Unreal : un acteur « intérieur », un composant)
    bpy.ops.object.select_all(action="DESELECT")
    copie = []
    for nom, ob in objets.items():
        if nom == "Int_Pack":
            continue
        c = ob.copy()
        c.data = ob.data.copy()
        bpy.context.scene.collection.objects.link(c)
        copie.append(c)
    for c in copie:
        c.select_set(True)
    bpy.context.view_layer.objects.active = copie[0]
    bpy.ops.object.join()
    fusion = bpy.context.view_layer.objects.active
    fusion.name = f"SM_Int_{p.type.capitalize()}"
    C.exporter_fbx([fusion], os.path.join(dossier, fusion.name + ".fbx"))
    bpy.data.objects.remove(fusion)
    for ob in modeles.values():
        ob.location = (0, 0, 0)
        C.exporter_fbx([ob], os.path.join(dossier, ob.name + ".fbx"))
        ob.location = (0, 0, -500)
    C.note(f"FBX : {dossier}")


def _lumieres(p, sc):
    for l in p.lumieres:
        li = bpy.data.lights.new(l.nom, "AREA")
        li.shape = "RECTANGLE"
        li.size, li.size_y = l.largeur, l.longueur
        li.energy = 260.0
        li.color = (1.0, 0.82, 0.6)
        ob = bpy.data.objects.new(l.nom, li)
        ob.location = C.vers_blender(l.x, l.y, l.z - 0.05)
        sc.collection.objects.link(ob)                   # une lumière de zone éclaire vers -Z : vers le bas
    # le jour, par les vitrines : le ciel, doux et chaud
    monde = bpy.data.worlds.new("Ciel")
    monde.use_nodes = True
    fond = monde.node_tree.nodes.get("Background")
    fond.inputs["Color"].default_value = (0.95, 0.86, 0.74, 1.0)
    fond.inputs["Strength"].default_value = 0.9
    sc.world = monde
    soleil = bpy.data.lights.new("Soleil", "SUN")
    soleil.energy = 3.0
    soleil.color = (1.0, 0.85, 0.65)
    ob = bpy.data.objects.new("Soleil", soleil)
    ob.rotation_euler = (math.radians(55), 0, math.radians(-120))
    sc.collection.objects.link(ob)


def rendus(p, sc, objets):
    vues = os.path.join(SORTIE, "vues")
    os.makedirs(vues, exist_ok=True)
    sc.render.engine = "CYCLES"
    sc.cycles.samples = 48
    sc.cycles.use_denoising = True
    prefs = bpy.context.preferences.addons["cycles"].preferences
    # la carte graphique est partagée entre les sessions : si elle est réservée (fichier de réservation), rendu au processeur
    reservee = os.path.exists(r"D:\Maestro\_outils\trellis2\cache\GPU_TRELLIS2_EN_COURS.txt") or "cpu" in C.arguments()
    if reservee:
        C.note("carte graphique réservée par une autre session : rendu au processeur")
    for genre in (() if reservee else ("OPTIX", "CUDA")):
        try:
            prefs.compute_device_type = genre
            prefs.get_devices()
            if any(d.type == genre for d in prefs.devices):
                for d in prefs.devices:
                    d.use = d.type == genre
                sc.cycles.device = "GPU"
                break
        except TypeError:
            continue
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Punchy"
    sc.render.resolution_x, sc.render.resolution_y = 1600, 1000
    sc.render.image_settings.file_format = "PNG"
    _lumieres(p, sc)
    # les battants à leur place, entrouverts de 15° (rendus seulement : dans le jeu, l'acteur intérieur les pose et les anime)
    for bt in p.battants:
        cle = f"SM_Int_Battant_{'Vitre' if 'Vitree' in bt.matiere else 'Plein'}_{int(round(bt.largeur * 100)):03d}"
        modele = bpy.data.objects.get(cle)
        if modele is None:
            continue
        ob_ = modele.copy()
        sc.collection.objects.link(ob_)
        ob_.location = C.vers_blender(bt.x, bt.y, 0.0)
        ouverture = 15.0 if DP.ecart_angle(bt.lacet, bt.lacet_ouvert) > 0 else -15.0
        ob_.rotation_euler = (0.0, 0.0, -math.radians(bt.lacet + ouverture))
    cam = bpy.data.cameras.new("Vue")
    ob = bpy.data.objects.new("Vue", cam)
    sc.collection.objects.link(ob)
    sc.camera = ob

    def viser(depuis, cible):
        ob.location = depuis
        ob.rotation_euler = (Vector(cible) - Vector(depuis)).to_track_quat("-Z", "Y").to_euler()
    # 1. vue en coupe : plafond, murs de devant (AVANT) et du côté GAUCHE retirés, comme le croquis
    for cle in ("Int_Plafond", "Int_Mur_Avant", "Int_Mur_Gauche"):
        if cle in objets:
            objets[cle].hide_render = True
    cam.lens = 24
    viser(C.vers_blender(p.D / 2 + 6.5, -p.W / 2 - 5.0, 8.5), C.vers_blender(-0.5, 0.3, 0.6))
    sc.render.filepath = os.path.join(vues, f"{p.type}_coupe.png")
    bpy.ops.render.render(write_still=True)
    C.note(f"écrit {sc.render.filepath}")
    for o in objets.values():
        o.hide_render = False
    # 2. à hauteur d'yeux, juste derrière la porte d'entrée, vers le comptoir
    entree = next(r for r in p.reperes if r.nom == "PORTE_ENTREE")
    cam.lens = 20
    viser(C.vers_blender(entree.x - 0.9, entree.y, DP.HAUTEUR_YEUX), C.vers_blender(-1.2, 1.8, 1.2))
    sc.render.filepath = os.path.join(vues, f"{p.type}_entree.png")
    bpy.ops.render.render(write_still=True)
    C.note(f"écrit {sc.render.filepath}")


def main():
    args = C.arguments()
    types = [a for a in args if a.isupper()] or ["TABAC"]
    for t in types:
        p = DP.PLANS[t]()
        sc, objets, modeles = construire(p)
        exporter(p, objets, modeles)
        os.makedirs(SORTIE, exist_ok=True)
        C.enregistrer_blend(os.path.join(SORTIE, f"{t}.blend"))
        if "rendu" in args:
            rendus(p, sc, objets)


if __name__ == "__main__":
    main()
