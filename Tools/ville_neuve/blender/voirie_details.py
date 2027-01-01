"""DA10 (01/01/2027) : pièces de voirie posées sur la chaussée et le trottoir (décor seul, sans solide) : grille d'avaloir, bande à picots
des passages piétons, dessus de bordure peint, ligne d'arrêt. Et trois essais de rue à comparer avant de choisir (méthode : fiche DA10).

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/voirie_details.py                       -> Saved/Claude/DA10/voirie/fbx
  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/voirie_details.py -- essai <dossier>   -> trois images de rue

Avant : BLENDER_USER_EXTENSIONS=<Saved/Claude/blender_extensions>. Pose dans la ville : Tools/ville_neuve/poser_voirie_details.py."""
import math
import os
import random
import sys

import bmesh
import bpy
from mathutils import Vector

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
FBX = os.path.join(R, "Saved", "Claude", "DA10", "voirie", "fbx")
PLAQUE_FBX = os.path.join(R, "Saved", "Claude", "TG7", "fbx_sol", "SM_VN_Detail_Plaque.fbx")


def lineaire(hexa):
    c = [int(hexa[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple((v / 12.92) if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in c) + (1.0,)


def matiere(nom, hexa="808080", rugosite=0.8, metal=0.0):
    m = bpy.data.materials.get(nom)
    if m:
        return m
    m = bpy.data.materials.new(nom)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = lineaire(hexa)
    b.inputs["Roughness"].default_value = rugosite
    b.inputs["Metallic"].default_value = metal
    return m


def objet(nom, bm, mats):
    me = bpy.data.meshes.new(nom)
    bm.to_mesh(me)
    bm.free()
    for m in mats:
        me.materials.append(m)
    uv = me.uv_layers.new(name="UVMap")
    for lo in me.loops:
        uv.data[lo.index].uv = me.vertices[lo.vertex_index].co[:2]
    ob = bpy.data.objects.new(nom, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def boite(bm, x0, y0, z0, x1, y1, z1, mat=0, arrondi=0.0):
    """Un pavé ; arrondi : chanfrein (m) des arêtes du dessus."""
    v = [bm.verts.new(p) for p in ((x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1))]
    f = [bm.faces.new([v[i] for i in q]) for q in ((3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7))]
    for face in f:
        face.material_index = mat
    if arrondi > 0:
        haut = [e for e in f[1].edges]
        res = bmesh.ops.bevel(bm, geom=haut, offset=arrondi, segments=2, profile=0.5, affect="EDGES")
        for face in res["faces"]:
            face.material_index = mat
    return f


# ---------------------------------------------------------------- les pièces (pivot au sol, au centre ; grand côté sur X)
def grille():
    """Grille d'avaloir 60 x 34 cm au pied de la bordure : cadre, fond noir, sept barreaux."""
    bm = bmesh.new()
    for x0, y0, x1, y1 in ((-0.30, -0.17, 0.30, -0.13), (-0.30, 0.13, 0.30, 0.17), (-0.30, -0.13, -0.26, 0.13), (0.26, -0.13, 0.30, 0.13)):
        boite(bm, x0, y0, 0.0, x1, y1, 0.012, 0, 0.004)
    boite(bm, -0.26, -0.13, 0.0, 0.26, 0.13, 0.003, 1)
    for k in range(7):
        x = -0.225 + k * 0.075
        boite(bm, x - 0.017, -0.13, 0.003, x + 0.017, 0.13, 0.010, 0, 0.003)
    return objet("SM_VN_Voirie_Grille", bm, [matiere("VN_Fonte", "4A4C50", 0.55, 0.6), matiere("VN_Fonte_Creux", "0E0F11", 0.95)])


def podotactile():
    """Bande à picots (module de 1 m x 60 cm) au bord du trottoir devant un passage piéton."""
    bm = bmesh.new()
    boite(bm, -0.50, -0.30, 0.0, 0.50, 0.30, 0.008, 0, 0.003)
    for i in range(8):
        for j in range(5):
            x, y = -0.4375 + i * 0.125, -0.24 + j * 0.12
            res = bmesh.ops.create_cone(bm, cap_ends=False, segments=10, radius1=0.032, radius2=0.021, depth=0.008)
            bmesh.ops.translate(bm, verts=res["verts"], vec=(x, y, 0.012))
            haut = [v for v in res["verts"] if v.co.z > 0.014]
            haut.sort(key=lambda v: math.atan2(v.co.y - y, v.co.x - x))
            bm.faces.new(haut)
    return objet("SM_VN_Voirie_Podotactile", bm, [matiere("VN_Podotactile", "D8D4C8", 0.7)])


def bordure_peinte():
    """Dessus de bordure peint (1 m) : coiffe la pierre existante (19 x 5 cm) aux abords des passages."""
    bm = bmesh.new()
    boite(bm, -0.495, -0.105, 0.0, 0.495, 0.105, 0.062, 0, 0.018)
    return objet("SM_VN_Voirie_BordurePeinte", bm, [matiere("VN_Bordure_Rouge", "9A3D33", 0.55)])


def ligne_arret():
    """Ligne d'arrêt (1 m x 40 cm), à étirer sur la demi-chaussée."""
    bm = bmesh.new()
    v = [bm.verts.new(p) for p in ((-0.5, -0.2, 0.0), (0.5, -0.2, 0.0), (0.5, 0.2, 0.0), (-0.5, 0.2, 0.0))]
    bm.faces.new(v)
    return objet("SM_VN_Voirie_Arret", bm, [matiere("VN_Peinture", "E6E4DC", 0.6)])


PIECES = (grille, podotactile, bordure_peinte, ligne_arret)


def vider():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)


def exporter():
    vider()
    os.makedirs(FBX, exist_ok=True)
    for f in PIECES:
        ob = f()
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.export_scene.fbx(filepath=os.path.join(FBX, ob.name + ".fbx"), use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                                 apply_scale_options="FBX_SCALE_NONE", mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False,
                                 axis_forward="-Y", axis_up="Z")
        print("[voirie]", ob.name, sum(len(p.vertices) - 2 for p in ob.data.polygons), "triangles")


# ---------------------------------------------------------------- la rue d'essai (x : en travers, y : le long)
def bruit(m, echelle, fonce, clair, detail=2.0, seuil=(0.35, 0.65)):
    """Couleur de base mêlée par un bruit en mètres (taches douces ou grain)."""
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    pos, n, r = nt.nodes.new("ShaderNodeNewGeometry"), nt.nodes.new("ShaderNodeTexNoise"), nt.nodes.new("ShaderNodeValToRGB")
    n.inputs["Scale"].default_value = echelle
    n.inputs["Detail"].default_value = detail
    r.color_ramp.elements[0].position, r.color_ramp.elements[1].position = seuil
    r.color_ramp.elements[0].color, r.color_ramp.elements[1].color = lineaire(fonce), lineaire(clair)
    nt.links.new(pos.outputs["Position"], n.inputs["Vector"])
    nt.links.new(n.outputs["Fac"], r.inputs["Fac"])
    nt.links.new(r.outputs["Color"], b.inputs["Base Color"])
    return m


def pave(nom, x0, y0, z0, x1, y1, z1, mat, arrondi=0.0):
    bm = bmesh.new()
    boite(bm, x0, y0, z0, x1, y1, z1, 0, arrondi)
    return objet(nom, bm, [mat])


def trait(points, largeur, mat, z=0.003):
    """Un joint de goudron : ruban plat qui suit des points."""
    bm = bmesh.new()
    g, d = [], []
    for k, (x, y) in enumerate(points):
        ax, ay = points[max(0, k - 1)]
        bx, by = points[min(len(points) - 1, k + 1)]
        n = math.hypot(bx - ax, by - ay) or 1.0
        nx, ny = -(by - ay) / n, (bx - ax) / n
        g.append(bm.verts.new((x + nx * largeur / 2, y + ny * largeur / 2, z)))
        d.append(bm.verts.new((x - nx * largeur / 2, y - ny * largeur / 2, z)))
    for k in range(len(points) - 1):
        bm.faces.new((d[k], d[k + 1], g[k + 1], g[k]))
    return objet("trait", bm, [mat])


def rue(variante):
    vider()
    for m in list(bpy.data.materials):
        bpy.data.materials.remove(m)
    rng = random.Random(9)
    use, propre = variante == "A", variante == "B"
    long_, demi = 46.0, 4.5
    asphalte = matiere("sol", "45464A", 0.82)
    if use:
        bruit(asphalte, 0.9, "3A3A3C", "5A5955", 8.0, (0.30, 0.70))
    elif propre:
        bruit(asphalte, 0.18, "45474D", "494B51", 0.0)
    else:
        bruit(asphalte, 0.28, "3A3C40", "47484B", 3.0)
    pave("chaussee", -demi, -4, -0.2, demi, long_, 0.0, asphalte)
    trottoir = bruit(matiere("trottoir", "B4B1A8", 0.75), 0.6, "ABA89F", "BCB9B0", 2.0)
    joint = matiere("joint", "6E6B65" if not propre else "7C7972", 0.9)
    pierre = bruit(matiere("bordure", "C6C2B6" if (use or propre) else "8E8B86", 0.65), 2.2,
                   "BEBAAE" if (use or propre) else "85827D", "CBC7BB" if (use or propre) else "97948E", 4.0)
    peinte = matiere("rouge", "9A3D33", 0.55)
    haut_bord = 0.16 if propre else 0.13
    pas_dalle = 1.5 if propre else 0.75
    passage = 9.0
    for s in (-1, 1):
        x0, x1 = sorted((s * (demi + 0.22), s * (demi + 3.4)))
        pave("trottoir", x0, -4, 0.0, x1, long_, haut_bord - 0.012, trottoir)
        y = -4.0
        while y < long_:
            trait([(x0, y), (x1, y)], 0.022, joint, haut_bord - 0.010)
            y += pas_dalle
        x = x0 + pas_dalle
        while x < x1:
            trait([(x, -4), (x, long_)], 0.022, joint, haut_bord - 0.010)
            x += pas_dalle
        y = -4.0
        while y < long_:
            pres = not propre and abs(y + 0.5 - passage) < 5.0 and abs(y + 0.5 - passage) > 1.6
            bx0, bx1 = sorted((s * demi, s * (demi + (0.30 if propre else 0.22))))
            pave("bord", bx0, y + 0.006, 0.0, bx1, y + 0.994, haut_bord, peinte if pres else pierre, 0.018)
            y += 1.0
    blanc = matiere("blanc", "E4E2DA", 0.6)
    if use:
        nt = blanc.node_tree
        pos, n, r = nt.nodes.new("ShaderNodeNewGeometry"), nt.nodes.new("ShaderNodeTexNoise"), nt.nodes.new("ShaderNodeValToRGB")
        n.inputs["Scale"].default_value, n.inputs["Detail"].default_value = 6.0, 6.0
        r.color_ramp.elements[0].position, r.color_ramp.elements[1].position = 0.38, 0.55
        r.color_ramp.elements[0].color, r.color_ramp.elements[1].color = lineaire("6A6964"), lineaire("D8D6CE")
        nt.links.new(pos.outputs["Position"], n.inputs["Vector"])
        nt.links.new(n.outputs["Fac"], r.inputs["Fac"])
        nt.links.new(r.outputs["Color"], nt.nodes["Principled BSDF"].inputs["Base Color"])
    large = 0.22 if propre else 0.14
    y = -4.0
    while y < long_:
        if abs(y + 1.5 - passage) > 4.0:
            pave("axe", -large / 2, y, 0.0, large / 2, y + 3.0, 0.004, blanc)
        y += 6.0
    for k in range(9):
        x = -demi + 0.5 + k * 1.0
        pave("zebre", x - 0.25, passage - 1.5, 0.0, x + 0.25, passage + 1.5, 0.004, blanc)
    if not propre:
        pave("arret", 0.15, passage - 2.6, 0.0, demi - 0.4, passage - 2.2, 0.004, blanc)
        # traces de roulement : un bitume poli, un peu plus sombre
        trace = matiere("trace", "36373A", 0.66)
        for x in (-3.05, -1.45, 1.45, 3.05):
            if not use:
                trace_ = matiere("trace_douce", "3D3F43", 0.68)
            trait([(x, -4), (x, passage - 2.8)], 0.42, trace if use else trace_, 0.0015)
            trait([(x, passage + 1.8), (x, long_)], 0.42, trace if use else trace_, 0.0015)
        # reprises d'enrobé : un rectangle et son joint de goudron
        goudron = matiere("goudron", "16171A", 0.5)
        neuf = matiere("neuf", "2C2D31", 0.85)
        vieux = matiere("vieux", "5A5A58", 0.9)
        reprises = [(0.9, 2.4, 2.4, 2.2, neuf), (-3.6, 14.0, 2.0, 4.5, vieux)]
        if use:
            reprises += [(-1.8, 4.6, 1.5, 1.2, vieux), (1.6, 17.0, 2.6, 3.0, neuf), (-4.2, 25.0, 3.0, 2.0, neuf), (0.4, 30.0, 2.0, 6.0, vieux)]
        for x, y, lx, ly, m in reprises:
            pave("reprise", x, y, 0.0, x + lx, y + ly, 0.002, m)
            trait([(x, y), (x + lx, y), (x + lx, y + ly), (x, y + ly), (x, y)], 0.045, goudron, 0.0028)
        for _ in range(26 if use else 5):
            x, y = rng.uniform(-demi + 0.6, demi - 0.6), rng.uniform(-2, long_ - 6)
            pts = [(x, y)]
            cap = rng.uniform(0, math.tau)
            for _ in range(rng.randint(5, 14)):
                cap += rng.uniform(-0.5, 0.5)
                x, y = max(-demi + 0.2, min(demi - 0.2, x + math.cos(cap) * 0.28)), y + math.sin(cap) * 0.28
                pts.append((x, y))
            trait(pts, rng.uniform(0.018, 0.035), goudron, 0.0032)
        # caniveau de béton le long des bordures
        beton = bruit(matiere("caniveau", "6C6A66", 0.8), 1.5, "615F5B", "76746F", 3.0)
        for s in (-1, 1):
            x0, x1 = sorted((s * (demi - 0.38), s * demi))
            pave("caniveau", x0, -4, 0.0, x1, long_, 0.0012, beton)
            trait([(s * (demi - 0.39), -4), (s * (demi - 0.39), long_)], 0.014, goudron, 0.002)
            for y in (1.0, 12.5, 24.0, 35.0):
                g = grille()
                g.location = (s * (demi - 0.19), y + (0 if s > 0 else 3), 0.002)
                g.rotation_euler = (0, 0, math.pi / 2)
            for k in range(3):
                p = podotactile()
                p.location = (s * (demi + 0.60), passage - 1.0 + k * 1.0, haut_bord - 0.012)
                p.rotation_euler = (0, 0, math.pi / 2)
    if os.path.exists(PLAQUE_FBX):
        bpy.ops.import_scene.fbx(filepath=PLAQUE_FBX)
        modele = bpy.context.selected_objects[0]
        fonte = matiere("fonte_plaque", "44464A", 0.5, 0.6)
        modele.data.materials.clear()
        modele.data.materials.append(fonte)
        places = [(1.9, 6.0)] if propre else [(1.9, 5.2), (-2.4, 11.8), (2.6, 21.0), (-1.2, 28.0)]
        for k, (x, y) in enumerate(places):
            c = modele if k == 0 else modele.copy()
            if k:
                bpy.context.scene.collection.objects.link(c)
            c.location = (x, y, 0.004)
    # le décor autour : façades, vitrines, lampadaire, une silhouette pour l'échelle
    murs = ["B9B3A6", "A7A29A", "9C8577", "B4ADA0", "8F8A84"]
    vitre, cadre = matiere("vitre", "2E3D4A", 0.12), matiere("cadre", "3B3F45", 0.5)
    for s in (-1, 1):
        y, k = -4.0, 0
        while y < long_:
            l = rng.choice((6.0, 7.5, 9.0))
            h = rng.choice((9.0, 12.0, 15.0))
            m = matiere("mur%d" % (k % 5), murs[(k + (s > 0) * 2) % 5], 0.85)
            face = s * (demi + 3.4)
            bloc(face, face + s * 6, y, y + l, 0.0, h, m)
            bloc(face - s * 0.06, face, y + 0.8, y + l - 0.8, 0.2, 2.7, vitre)
            bloc(face - s * 0.7, face, y + 0.6, y + l - 0.6, 2.9, 3.15, cadre, 0.03)
            z = 4.0
            while z + 1.6 < h:
                w = y + 0.9
                while w + 1.2 < y + l - 0.5:
                    bloc(face - s * 0.05, face, w, w + 1.1, z, z + 1.6, vitre)
                    w += 2.0
                z += 3.0
            y += l + 0.05
            k += 1
    noir = matiere("poteau", "2A2D31", 0.4, 0.7)
    for s, y in ((-1, 6.0), (1, 15.0), (-1, 26.0)):
        pave("mat", s * (demi + 0.5) - 0.07, y - 0.07, 0.1, s * (demi + 0.5) + 0.07, y + 0.07, 4.6, noir, 0.02)
        pave("lanterne", s * (demi + 0.5) - 0.22, y - 0.22, 4.6, s * (demi + 0.5) + 0.22, y + 0.22, 5.0, noir, 0.08)
    corps = matiere("perso", "39404A", 0.7)
    for z0, z1, w in ((0.13, 0.95, 0.17), (0.95, 1.55, 0.24), (1.58, 1.86, 0.13)):
        pave("perso", demi + 1.2 - w, 6.2 - w * 0.6, z0, demi + 1.2 + w, 6.2 + w * 0.6, z1, corps, 0.08)


def bloc(xa, xb, y0, y1, z0, z1, mat, arrondi=0.0):
    return pave("bloc", min(xa, xb), y0, z0, max(xa, xb), y1, z1, mat, arrondi)


def eclairer():
    """La caméra à hauteur de joueur, le soleil et le ciel de l'essai."""
    sc = bpy.context.scene
    cam = bpy.data.cameras.new("c")
    cam.lens = 26
    co = bpy.data.objects.new("c", cam)
    sc.collection.objects.link(co)
    co.location = (1.6, -2.6, 2.7)
    co.rotation_euler = (Vector((0.2, 9.5, 0.0)) - co.location).to_track_quat("-Z", "Y").to_euler()
    sc.camera = co
    sol = bpy.data.lights.new("soleil", "SUN")
    sol.energy, sol.angle, sol.color = 3.2, math.radians(1.5), (1.0, 0.93, 0.82)
    so = bpy.data.objects.new("soleil", sol)
    sc.collection.objects.link(so)
    so.rotation_euler = (math.radians(48), math.radians(28), 0)
    m = sc.world or bpy.data.worlds.new("w")
    sc.world = m
    m.use_nodes = True
    fond = m.node_tree.nodes["Background"]
    fond.inputs["Color"].default_value = lineaire("9DBBE0")
    fond.inputs["Strength"].default_value = 0.75


def rendre(chemin):
    eclairer()
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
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
        except Exception:
            pass
    sc.render.threads_mode, sc.render.threads = "FIXED", 8
    sc.cycles.samples = 48
    sc.cycles.use_denoising = True
    sc.render.resolution_x, sc.render.resolution_y = 1280, 720
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Medium High Contrast"
    sc.render.filepath = chemin
    bpy.ops.render.render(write_still=True)


# ---------------------------------------------------------------- la fenêtre de travail (à regarder dans Blender)
def presentoir():
    """Les quatre pièces en grand, posées à côté de la rue, avec leur nom."""
    fond = matiere("presentoir", "5A5C60", 0.85)
    pave("socle", 22.0, -1.6, -0.2, 30.0, 2.2, 0.0, fond)
    noms = ("Grille d'égout", "Bande à picots", "Bordure peinte", "Ligne d'arrêt")
    blanc = matiere("texte", "F2F0E8", 0.6)
    for k, (piece, nom) in enumerate(zip(PIECES, noms)):
        ob = piece()
        ob.location = (23.0 + k * 1.9, 0.2, 0.01)
        ob.scale = (1.5, 1.5, 1.5)
        t = bpy.data.curves.new(nom, "FONT")
        t.body, t.size, t.align_x = nom, 0.22, "CENTER"
        t.materials.append(blanc)
        o = bpy.data.objects.new(nom, t)
        bpy.context.scene.collection.objects.link(o)
        o.location = (23.0 + k * 1.9, -0.9, 0.02)


def fenetre():
    """Deux vues : la rue choisie vue à hauteur de joueur, et les pièces."""
    win = bpy.context.window_manager.windows[0]
    zone = max((a for a in win.screen.areas if a.type == "VIEW_3D"), key=lambda a: a.width * a.height)
    region = next(r for r in zone.regions if r.type == "WINDOW")
    with bpy.context.temp_override(window=win, area=zone, region=region):
        bpy.ops.screen.area_split(direction="VERTICAL", factor=0.64)
    vues = sorted((a for a in win.screen.areas if a.type == "VIEW_3D"), key=lambda a: a.x)
    for k, a in enumerate(vues):
        esp = a.spaces.active
        esp.shading.type = "RENDERED"
        esp.overlay.show_overlays = False
        esp.show_gizmo = False
        r3d = esp.region_3d
        if k == 0:
            r3d.view_perspective = "CAMERA"
            r3d.view_camera_zoom = 14
        else:
            r3d.view_perspective = "PERSP"
            r3d.view_location = (25.9, -0.1, 0.0)
            r3d.view_distance = 8.5
            r3d.view_rotation = Vector((0.0, -1.0, 1.1)).to_track_quat("Z", "Y")


def montrer():
    bpy.context.preferences.view.show_splash = False
    rue("C")
    presentoir()
    eclairer()
    bpy.app.timers.register(fenetre, first_interval=1.5)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if args and args[0] == "essai":
        for v in "ABC":
            rue(v)
            rendre(os.path.join(args[1], f"rue_{v}.png"))
            print("[voirie] essai", v)
    elif args and args[0] == "montrer":
        montrer()
    else:
        exporter()


main()
