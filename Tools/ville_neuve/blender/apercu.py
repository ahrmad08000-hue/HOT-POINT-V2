"""Vues de la maquette dans Blender (fiche TASKS/TM3-ville-neuve.md, TM3d tâche 5).

  blender.exe -b <fichier.blend> --python Tools/ville_neuve/blender/apercu.py -- dessus [--rapide]
  blender.exe -b <fichier.blend> --python Tools/ville_neuve/blender/apercu.py -- vues [--rapide]

  dessus : vue de dessus de toute la carte, nord en haut (Saved/Claude/TM3/blender/vues/dessus.png)
  vues   : vues penchées à la lumière dorée de fin de journée (Cycles sur la carte graphique), une par coin remarquable
  --rapide : moteur « Workbench » (couleurs des matières, sans lumière), pour vérifier vite
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commun as C  # noqa: E402
import bpy  # noqa: E402
from mathutils import Vector  # noqa: E402

VUES = os.path.join(C.SORTIE, "vues")

# (nom, point visé x:y:z du plan, cap de la caméra en degrés depuis le nord vers l'est, distance, hauteur au-dessus du point)
POINTS_DE_VUE = [
    ("01_vue_generale_sud", (-250, 0, 0), 0, 1500, 900),
    ("02_ile_et_ponts", (-120, 30, 0), 60, 520, 260),
    ("03_port_et_embouchure", (-650, 250, 0), -30, 520, 230),
    ("04_corniche_plage", (-700, -500, 0), 40, 450, 170),
    ("05_cite_nord", (450, 650, 0), 200, 520, 240),
    ("06_lac_et_barrage", (780, 170, 0), 200, 520, 220),
    ("07_tunnel_entree", (630, 470, 0), 200, 220, 70),
    ("08_campagne_col", (600, -500, 0), 120, 650, 300),
]


# vues « à hauteur de voiture » : (nom, tronçon, part de sa longueur, voie (m à droite de l'axe), hauteur de l'œil)
VUES_DE_RUE = [
    ("09_rue_avenue_centre", "AV_CENTRE_NORD", 0.45, 6.0, 1.6),
    ("10_rue_avenue_cite", "AV_CITE", 0.42, 6.0, 1.6),
    ("11_rue_quai", "QUAI_OUEST", 0.55, 4.5, 1.6),
    ("12_rue_corniche", "CORNICHE", 0.35, 8.0, 1.6),
    ("13_voie_rapide", "A_NO", 0.5, 6.0, 1.6),
    # 25/12 (rues naturelles) : une rue tracée de chaque genre
    ("14_petite_rue", "PETITE_RUE", 0.4, 2.2, 1.6),
    ("15_rue", "RUE", 0.4, 3.0, 1.6),
    ("16_ruelle", "RUELLE", 0.4, 0.0, 1.6),
]


def vues_de_rue(sc, rapide, seulement=None):
    import plan as P
    plan = P.Plan()
    regler(sc, rapide, 1920, 1080)
    ob = camera(sc, "Rue")
    ob.data.lens = 24
    ob.data.clip_end = 4000
    for nom, troncon, part, voie, oeil in VUES_DE_RUE:
        if seulement and nom not in seulement:
            continue
        t = plan.par_nom.get(troncon)
        if t is None:                       # un type de rue : la plus longue des rues tracées de ce type
            t = max((u for u in plan.troncons if u.type.nom == troncon), key=lambda u: u.longueur, default=None)
        if t is None:
            continue
        i = int(len(t.points) * part)
        j = min(len(t.points) - 1, i + 6)
        a, b = t.points[i], t.points[j]
        ux, uy = b[0] - a[0], b[1] - a[1]
        n = math.hypot(ux, uy) or 1
        ux, uy = ux / n, uy / n
        dx, dy = uy, -ux                     # à droite du sens de marche (repère du plan)
        p = (a[0] - dx * voie, a[1] - dy * voie)
        z = t.z[i] + oeil
        cible = (p[0] + ux * 60, p[1] + uy * 60, t.z[j] + oeil - 1.0)
        viser(ob, C.vers_blender(*cible), C.vers_blender(p[0], p[1], z))
        sc.render.filepath = os.path.join(VUES, nom + ".png")
        bpy.ops.render.render(write_still=True)
        C.note(f"écrit {sc.render.filepath}")


ELEVATION_SOLEIL = 15.0       # degrés : fin de journée
CAP_SOLEIL = 245.0           # degrés, depuis le nord vers l'est (ouest-sud-ouest)


def soleil_dore(sc):
    monde = bpy.data.worlds.new("Ciel")
    sc.world = monde
    monde.use_nodes = True
    nt = monde.node_tree
    fond = nt.nodes.get("Background")
    ciel = nt.nodes.new("ShaderNodeTexSky")
    try:
        ciel.sky_type = "MULTIPLE_SCATTERING"
    except TypeError:
        ciel.sky_type = "NISHITA"
    ciel.sun_elevation = math.radians(ELEVATION_SOLEIL)
    # direction du soleil dans Blender (X = nord, Y = ouest) ; le ciel compte son angle depuis +Y, dans le sens direct
    cap = math.radians(CAP_SOLEIL)
    dx, dy = math.cos(cap), -math.sin(cap)
    ciel.sun_rotation = math.atan2(-dx, dy) % (2 * math.pi)
    for nom, val in (("air_density", 1.0), ("dust_density", 4.0), ("ozone_density", 1.0)):
        if hasattr(ciel, nom):
            setattr(ciel, nom, val)
    nt.links.new(ciel.outputs["Color"], fond.inputs["Color"])
    fond.inputs["Strength"].default_value = 0.32
    soleil = bpy.data.lights.new("Soleil", "SUN")
    soleil.energy = 3.6
    soleil.color = (1.0, 0.74, 0.52)
    soleil.angle = math.radians(1.2)
    ob = bpy.data.objects.new("Soleil", soleil)
    sc.collection.objects.link(ob)
    vers_soleil = Vector((dx * math.cos(math.radians(ELEVATION_SOLEIL)), dy * math.cos(math.radians(ELEVATION_SOLEIL)),
                          math.sin(math.radians(ELEVATION_SOLEIL))))
    ob.rotation_euler = (-vers_soleil).to_track_quat("-Z", "Y").to_euler()
    return ob


def camera(sc, nom):
    cam = bpy.data.cameras.new(nom)
    ob = bpy.data.objects.new(nom, cam)
    sc.collection.objects.link(ob)
    sc.camera = ob
    return ob


def viser(ob, cible, depuis):
    direction = Vector(cible) - Vector(depuis)
    ob.location = depuis
    ob.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()


def regler(sc, rapide, largeur, hauteur):
    sc.render.resolution_x = largeur
    sc.render.resolution_y = hauteur
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = "PNG"
    if rapide:
        sc.render.engine = "BLENDER_WORKBENCH"
        sc.display.shading.light = "STUDIO"
        sc.display.shading.color_type = "MATERIAL"
        sc.display.shading.show_shadows = True
        sc.display.shading.show_cavity = True
    else:
        sc.render.engine = "CYCLES"
        sc.cycles.samples = 64
        sc.cycles.use_denoising = True
        prefs = bpy.context.preferences.addons["cycles"].preferences
        for genre in ("OPTIX", "CUDA"):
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
        sc.view_settings.exposure = 0.25


def dessus(sc, rapide):
    regler(sc, rapide, 2200, 2200)
    ob = camera(sc, "Dessus")
    ob.data.type = "ORTHO"
    ob.data.ortho_scale = 2200
    ob.data.clip_end = 5000
    ob.location = (0, 0, 1500)
    # nord (X de Blender) en haut de l'image, est (-Y de Blender) à droite
    ob.rotation_euler = (0, 0, math.radians(-90))
    sc.render.filepath = os.path.join(VUES, "dessus.png")
    bpy.ops.render.render(write_still=True)
    C.note(f"écrit {sc.render.filepath}")


def vues(sc, rapide, seulement=None):
    regler(sc, rapide, 1920, 1080)
    ob = camera(sc, "Vue")
    ob.data.lens = 35
    ob.data.clip_end = 6000
    for nom, (x, y, z), cap, distance, haut in POINTS_DE_VUE:
        if seulement and nom not in seulement:
            continue
        cible = C.vers_blender(x, y, z)
        a = math.radians(cap)
        # la caméra est à `distance` du point, du côté opposé à son cap (elle regarde vers le cap)
        depuis = C.vers_blender(x - distance * math.cos(a), y - distance * math.sin(a), z + haut)
        viser(ob, cible, depuis)
        sc.render.filepath = os.path.join(VUES, nom + ".png")
        bpy.ops.render.render(write_still=True)
        C.note(f"écrit {sc.render.filepath}")


def main():
    args = C.arguments()
    sc = bpy.context.scene
    rapide = "--rapide" in args
    os.makedirs(VUES, exist_ok=True)
    if not rapide:
        soleil_dore(sc)
    if "dessus" in args:
        dessus(sc, rapide)
    seulement = [a for a in args if a[:2].isdigit()]
    if "vues" in args:
        vues(sc, rapide, seulement or None)
    if "rue" in args:
        vues_de_rue(sc, rapide, seulement or None)


if __name__ == "__main__":
    main()
