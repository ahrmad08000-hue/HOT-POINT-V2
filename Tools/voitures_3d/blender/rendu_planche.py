# -*- coding: utf-8 -*-
"""Planches de choix des carrosseries (fiche TC1), rendues dans Blender sans écran, sur le processeur (Cycles CPU) pour laisser
la carte graphique à Unreal.

Usage :
  blender -b --factory-startup --python Tools/voitures_3d/blender/rendu_planche.py -- <config.json>

config.json :
  {
    "sortie": "chemin/planche.png", "colonnes": 3, "largeur": 1280, "hauteur": 720, "echantillons": 64, "fils": 8,
    "titre": "texte en haut de la planche (facultatif)",
    "voitures": [
      {"glb": "chemin.glb", "nom": "Kestrane Verdict", "sous_titre": "police — intercepteur",
       "peinture": [r, g, b] (sRGB 0-1, facultatif : la couleur de caisse),
       "portes": [r, g, b] (facultatif : couleur des portes, livrée « pie »),
       "texte_portes": "POLICE" (facultatif), "gyrophare": "chemin.glb" (facultatif),
       "pieces": ["chemin.glb", ...] (facultatif : pièces posées dans le repère de la voiture),
       "cacher": ["NOM_DE_NOEUD", ...] (facultatif : nœuds remplacés par les pièces),
       "angle": 35 (facultatif)}
    ]
  }
Les nœuds, matières et images dont le nom évoque une marque, un logo ou une plaque sont cachés (même liste que inventaire.py).
"""
import json
import math
import os
import re
import sys

import bpy
import numpy as np
from mathutils import Vector

MOTS_LOGO = re.compile(r"(badge|emblem|logo|decal|sticker|licen[cs]e|plate|plaque|tablica|napis|znaczek)", re.I)
# Matières de caisse : celles qu'on repeint (noms vus dans l'inventaire : MI_body, *_Body, CarPaint, karoseria)
MOTS_CAISSE = re.compile(r"(^|_)(body|carpaint|car_paint|paint|karoseria|lakier)($|_|\.|\d)", re.I)
MOTS_PAS_CAISSE = re.compile(r"(glass|interior|under|chrome|light|rubber|tire|tyre|rim|black|plast|mirror|frame|seat)", re.I)


def vider():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def srgb_vers_lin(c):
    return [((x + 0.055) / 1.055) ** 2.4 if x > 0.04045 else x / 12.92 for x in c]


def importer(glb):
    """Import glTF ; les normales personnalisées du fichier sont effacées (elles rendent la caisse noire : essai du 06/11, n_all.png),
    Blender recalcule des normales lisses d'après les arêtes vives du fichier."""
    avant = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=glb)
    neufs = [o for o in bpy.data.objects if o not in avant]
    for o in neufs:
        if o.type == "MESH" and o.data.has_custom_normals:
            with bpy.context.temp_override(object=o, active_object=o, selected_objects=[o]):
                bpy.ops.mesh.customdata_custom_splitnormals_clear()
    return neufs


def boite(objs):
    lo = Vector((1e9, 1e9, 1e9))
    hi = Vector((-1e9, -1e9, -1e9))
    for o in objs:
        if o.type != "MESH" or o.hide_render:
            continue
        for c in o.bound_box:
            p = o.matrix_world @ Vector(c)
            lo = Vector(map(min, lo, p))
            hi = Vector(map(max, hi, p))
    return lo, hi


def matiere_neutre():
    m = bpy.data.materials.get("Neutre_sans_logo")
    if m:
        return m
    m = bpy.data.materials.new("Neutre_sans_logo")
    m.use_nodes = True
    p = principled(m)
    p.inputs["Base Color"].default_value = (0.02, 0.02, 0.022, 1)
    p.inputs["Roughness"].default_value = 0.6
    return m


def noms_images(mat):
    if not mat or not mat.node_tree:
        return []
    return [n.image.name for n in mat.node_tree.nodes if n.type == "TEX_IMAGE" and n.image]


def cacher_logos(objs):
    """Plaques, logos, badges : la matière est remplacée par un noir neutre ; un petit objet « logo » (moins de 60 cm) est caché."""
    faits = []
    for o in objs:
        if o.type != "MESH":
            continue
        diag = max(o.dimensions) if o.dimensions else 0
        if MOTS_LOGO.search(o.name) and diag < 0.6:
            o.hide_render = True
            faits.append("objet:" + o.name)
            continue
        for s in o.material_slots:
            m = s.material
            if m and (MOTS_LOGO.search(m.name) or any(MOTS_LOGO.search(n) for n in noms_images(m))):
                faits.append("matiere:" + m.name)
                s.material = matiere_neutre()
    return sorted(set(faits))


def principled(mat):
    if not mat or not mat.node_tree:
        return None
    for n in mat.node_tree.nodes:
        if n.type == "BSDF_PRINCIPLED":
            return n
    return None


def matieres_caisse(objs):
    """Les matières de caisse : celles dont le nom le dit (MI_body, *_CarPaint, *_Livery…), plus la matière qui couvre la plus grande
    surface du capot et des portes (les noms ne suffisent pas : MI_Z432_Livery, MI_GulfBlue_GT40, MI_400Z_Bodypaint)."""
    noms = set()
    for o in objs:
        if o.type == "MESH":
            for s in o.material_slots:
                m = s.material
                if m and (MOTS_CAISSE.search(m.name) or re.search(r"(livery|bodypaint)", m.name, re.I)) and not MOTS_PAS_CAISSE.search(m.name):
                    noms.add(m.name)
    surfaces = {}
    for o in objs:
        if o.type != "MESH" or not any(re.match(r"^(HOOD|DOOR_[LR]\d*|FRONT_FENDERS?|REAR_FENDERS?)$", a.name, re.I) for a in ancetres(o)):
            continue
        if any(re.search(r"(WINDOW|MIRROR|INT|GLASS)", a.name, re.I) for a in ancetres(o)):
            continue
        for poly in o.data.polygons:
            if poly.material_index < len(o.material_slots):
                m = o.material_slots[poly.material_index].material
                if m and not re.search(r"(glass|window|chrome|light|rubber|black|plast|mirror|carbon|metal|detail)", m.name, re.I):
                    surfaces[m.name] = surfaces.get(m.name, 0.0) + poly.area
    if surfaces:
        noms.add(max(surfaces, key=surfaces.get))
    return noms


def peindre(objs, couleur, filtre=None, caisse=None):
    """Repeint les matières de caisse (copie par objet quand un filtre est donné, pour ne pas toucher les autres)."""
    lin = srgb_vers_lin(couleur) + [1.0]
    caisse = caisse if caisse is not None else matieres_caisse(objs)
    faits = set()
    for o in objs:
        if o.type != "MESH" or (filtre and not filtre(o)):
            continue
        for s in o.material_slots:
            m = s.material
            if not m or m.name.split(".")[0] not in {c.split(".")[0] for c in caisse}:
                continue
            if filtre:
                m = m.copy()
                s.material = m
            p = principled(m)
            if not p:
                continue
            entree = p.inputs["Base Color"]
            for l in list(entree.links):
                m.node_tree.links.remove(l)
            entree.default_value = lin
            if "Coat Weight" in p.inputs:
                p.inputs["Coat Weight"].default_value = 1.0
                p.inputs["Coat Roughness"].default_value = 0.04
            p.inputs["Roughness"].default_value = 0.32
            faits.add(m.name)
    return sorted(faits)


def teinter(objs, couleur, caisse):
    """Teinte la caisse en gardant le détail de sa texture (texture × couleur), pour les modèles légers dont la peinture est peinte
    dans la texture."""
    lin = srgb_vers_lin(couleur) + [1.0]
    faits = set()
    for o in objs:
        if o.type != "MESH":
            continue
        for sl in o.material_slots:
            m = sl.material
            if not m or m.name in faits or m.name.split(".")[0] not in {c.split(".")[0] for c in caisse}:
                continue
            p = principled(m)
            if not p:
                continue
            entree = p.inputs["Base Color"]
            if entree.links:
                src = entree.links[0].from_socket
                mix = m.node_tree.nodes.new("ShaderNodeMix")
                mix.data_type = "RGBA"
                mix.blend_type = "MULTIPLY"
                mix.inputs["Factor"].default_value = 1.0
                m.node_tree.links.new(src, mix.inputs["A"])
                mix.inputs["B"].default_value = lin
                m.node_tree.links.new(mix.outputs["Result"], entree)
            else:
                entree.default_value = lin
            faits.add(m.name)
    return faits


def ancetres(o):
    while o:
        yield o
        o = o.parent


def texte(contenu, taille, lieu, rot, couleur=(1, 1, 1), emission=1.0, parent=None, epaisseur=0.0):
    bpy.ops.object.text_add(location=(0, 0, 0))
    t = bpy.context.object
    t.data.body = contenu
    t.data.size = taille
    t.data.extrude = epaisseur
    t.data.align_x = "LEFT"
    m = bpy.data.materials.new("Texte")
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    e = nt.nodes.new("ShaderNodeEmission")
    e.inputs["Color"].default_value = (*srgb_vers_lin(couleur), 1)
    e.inputs["Strength"].default_value = emission
    o = nt.nodes.new("ShaderNodeOutputMaterial")
    nt.links.new(e.outputs[0], o.inputs[0])
    t.data.materials.append(m)
    if parent:
        t.parent = parent
    t.location = lieu
    t.rotation_euler = rot
    return t


def scene_studio(lo, hi, angle, fils, echantillons, largeur, hauteur):
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = echantillons
    sc.cycles.use_denoising = True
    sc.render.threads_mode = "FIXED"
    sc.render.threads = fils
    sc.render.resolution_x = largeur
    sc.render.resolution_y = hauteur
    sc.render.film_transparent = False
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Medium High Contrast"
    # ciel : la lumière « fin de journée » livrée avec Blender
    w = bpy.data.worlds.new("Ciel")
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    env = nt.nodes.new("ShaderNodeTexEnvironment")
    dossier = os.path.join(os.path.dirname(bpy.app.binary_path), f"{bpy.app.version[0]}.{bpy.app.version[1]}", "datafiles", "studiolights", "world")
    env.image = bpy.data.images.load(os.path.join(dossier, "sunset.exr"))
    bg = nt.nodes.new("ShaderNodeBackground")
    bg.inputs["Strength"].default_value = 0.9
    out = nt.nodes.new("ShaderNodeOutputWorld")
    nt.links.new(env.outputs[0], bg.inputs[0])
    nt.links.new(bg.outputs[0], out.inputs[0])
    # sol
    c = (lo + hi) / 2
    bpy.ops.mesh.primitive_plane_add(size=200, location=(c.x, c.y, lo.z))
    sol = bpy.context.object
    m = bpy.data.materials.new("Sol")
    m.use_nodes = True
    p = principled(m)
    p.inputs["Base Color"].default_value = (*srgb_vers_lin((0.35, 0.34, 0.36)), 1)
    p.inputs["Roughness"].default_value = 0.55
    sol.data.materials.append(m)
    # soleil chaud, rasant
    az_s = math.radians(angle + 40)
    dir_s = Vector((math.sin(az_s), math.cos(az_s), -0.55))  # vient d'avant-gauche, un peu haut
    bpy.ops.object.light_add(type="SUN")
    s = bpy.context.object
    s.rotation_euler = dir_s.to_track_quat("-Z", "Y").to_euler()
    s.data.energy = 3.2
    s.data.color = (1.0, 0.86, 0.70)
    s.data.angle = math.radians(3)
    # caméra 3/4 avant (l'avant de la voiture est vers -Y après l'import glTF)
    taille = (hi - lo).length
    az = math.radians(angle)
    d = taille * 1.25
    pos = Vector((c.x - d * math.sin(az), c.y - d * math.cos(az), lo.z + taille * 0.28))
    bpy.ops.object.camera_add(location=pos)
    cam = bpy.context.object
    cam.data.lens = 50
    cible = Vector((c.x, c.y, lo.z + (hi.z - lo.z) * 0.42))
    cam.rotation_euler = (cible - pos).to_track_quat("-Z", "Y").to_euler()
    sc.camera = cam
    return cam


def hauteur_toit(x, y, lo, hi):
    dg = bpy.context.evaluated_depsgraph_get()
    ok, lieu, *_ = bpy.context.scene.ray_cast(dg, Vector((x, y, hi.z + 1.0)), Vector((0, 0, -1)))
    return lieu.z if ok else None


def boite_simple(nom, taille, lieu, mat):
    bpy.ops.mesh.primitive_cube_add(size=1, location=lieu)
    o = bpy.context.object
    o.name = nom
    o.scale = taille
    o.data.materials.append(mat)
    return o


def matiere(nom, couleur, rugosite=0.4, emission=0.0, metal=0.0):
    m = bpy.data.materials.new(nom)
    m.use_nodes = True
    p = principled(m)
    lin = srgb_vers_lin(couleur)
    p.inputs["Base Color"].default_value = (*lin, 1)
    p.inputs["Roughness"].default_value = rugosite
    p.inputs["Metallic"].default_value = metal
    if emission:
        p.inputs["Emission Color"].default_value = (*lin, 1)
        p.inputs["Emission Strength"].default_value = emission
    return m


def poser_rampe(_inutilise, lo, hi, couleur):
    """Rampe lumineuse faite ici (barre noire, deux optiques bleues lumineuses, un feu blanc au milieu), en travers du toit,
    un peu en avant de son sommet (trouvé par des rayons verticaux)."""
    cx = (lo.x + hi.x) / 2
    meilleur = None
    y = lo.y + (hi.y - lo.y) * 0.25
    while y < lo.y + (hi.y - lo.y) * 0.75:
        z = hauteur_toit(cx, y, lo, hi)
        if z is not None and (meilleur is None or z > meilleur[1] + 0.005):
            meilleur = (y, z)
        y += 0.03
    yc, zt = meilleur if meilleur else ((lo.y + hi.y) / 2, hi.z)
    yc -= 0.10
    zt = hauteur_toit(cx, yc, lo, hi) or zt
    longueur = min(0.62 * (hi.x - lo.x), 1.15)
    noir = matiere("Rampe_base", (0.04, 0.04, 0.045), 0.5)
    bleu = matiere("Rampe_bleu", couleur, 0.15, emission=4.0)
    blanc = matiere("Rampe_blanc", (0.95, 0.95, 1.0), 0.1, emission=2.0)
    boite_simple("Rampe_pieds", (longueur * 0.8, 0.12, 0.03), (cx, yc, zt + 0.015), noir)
    boite_simple("Rampe_base", (longueur, 0.24, 0.035), (cx, yc, zt + 0.045), noir)
    l_opt = longueur * 0.43
    for sx in (-1, 1):
        boite_simple("Rampe_optique", (l_opt, 0.22, 0.06), (cx + sx * (longueur / 2 - l_opt / 2 - 0.01), yc, zt + 0.09), bleu)
    boite_simple("Rampe_centre", (longueur - 2 * l_opt - 0.04, 0.2, 0.05), (cx, yc, zt + 0.085), blanc)


def texte_sur_porte(contenu, porte, sx, couleur):
    """Texte posé à plat sur le flanc, au milieu de la porte : un rayon horizontal venu de l'extérieur trouve la tôle ; le texte,
    épais de 6 mm, est tourné selon la normale trouvée et décollé de 4 mm."""
    # le nœud de la porte : DOOR_R, DOOR_R1, Door_R… (le plus haut dans l'arbre)
    noms = [o for o in bpy.data.objects if re.match(rf"^{porte}\d*$", o.name.split(".")[0], re.I)]
    noms = [o for o in noms if not any(a in noms for a in list(ancetres(o))[1:])]
    if not noms:
        return
    racine = noms[0]
    cands = [o for o in [racine] + list(racine.children_recursive) if o.type == "MESH" and not o.hide_render
             and not any(re.search(r"(WINDOW|MIRROR|INT|GLASS|HANDLE)", a.name, re.I) for a in ancetres(o))]
    if not cands:
        return
    blo, bhi = boite(cands)
    hauteur = bhi.z - blo.z
    yc = (blo.y + bhi.y) / 2
    zc = blo.z + hauteur * 0.42
    dg = bpy.context.evaluated_depsgraph_get()
    depart = Vector(((blo.x if sx < 0 else bhi.x) + sx * 0.5, yc, zc))
    ok, lieu, normale, *_ = bpy.context.scene.ray_cast(dg, depart, Vector((-sx, 0, 0)))
    if not ok:
        return
    t = texte(contenu, hauteur * 0.26, (0, 0, 0), (0, 0, 0), couleur=couleur, emission=0.0, epaisseur=0.003)
    t.data.align_x = "CENTER"
    t.data.align_y = "CENTER"
    m = t.data.materials[0]
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    bs = nt.nodes.new("ShaderNodeBsdfPrincipled")
    bs.inputs["Base Color"].default_value = (*srgb_vers_lin(couleur), 1)
    bs.inputs["Roughness"].default_value = 0.3
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    nt.links.new(bs.outputs[0], out.inputs[0])
    n = Vector((normale.x, 0, normale.z)).normalized() if abs(normale.x) > 0.3 else Vector((sx, 0, 0))
    if n.x * sx < 0:   # face touchée vue de dos (sens des faces du fichier) : on retourne la normale vers l'extérieur
        n = -n
    t.location = lieu + n * 0.007
    # le texte regarde le long de la normale, son haut vers +Z, il se lit de l'avant (-Y) vers l'arrière… vu de l'extérieur
    t.rotation_euler = n.to_track_quat("Z", "Y").to_euler()


def rendre_voiture(v, chemin_png, reglages):
    vider()
    objs = importer(v["glb"])
    objs_pieces = []
    for p in v.get("pieces", []):
        objs_pieces += importer(p)
    objs += objs_pieces
    for nom in v.get("cacher", []):
        o = bpy.data.objects.get(nom)
        if o:
            for e in [o] + list(o.children_recursive):
                e.hide_render = True
    caches = [] if v.get("garder_logos") else cacher_logos(objs)
    caisse = {c for c in v["caisse"]} if v.get("caisse") else matieres_caisse(objs)   # « caisse » : les matières à repeindre, données (voitures propres)
    # une pièce posée est peinte comme la caisse : sa matière la plus étendue, sauf carbone, noir, verre, chrome
    for o in objs_pieces:
        if o.type != "MESH":
            continue
        surf = {}
        for poly in o.data.polygons:
            if poly.material_index < len(o.material_slots):
                m = o.material_slots[poly.material_index].material
                if m and not re.search(r"(glass|window|chrome|light|rubber|black|plast|mirror|carbon|metal|tire|rim)", m.name, re.I):
                    surf[m.name] = surf.get(m.name, 0.0) + poly.area
        if surf:
            caisse.add(max(surf, key=surf.get))
    caches.append("caisse:" + ",".join(sorted(caisse)))
    if v.get("peinture"):
        peindre(objs, v["peinture"], caisse=caisse)
    if v.get("teinte"):
        teinter(objs, v["teinte"], caisse)
    # livrée par morceaux (voitures propres : les nœuds s'appellent PORTE_G, CAPOT… ; TC1 E22) : {"PORTE_G": [r, g, b], …}
    for noeuds, couleur in (v.get("peindre_noeuds") or {}).items():
        liste = noeuds.split("+")
        peindre(objs, couleur, filtre=lambda o, liste=liste: any(a.name.split(".")[0] in liste for a in ancetres(o)), caisse=caisse)
    if v.get("portes"):
        def est_porte(o):
            return any(re.match(r"^DOOR_[LR]\d*$", a.name, re.I) for a in ancetres(o)) and not any(
                re.search(r"(WINDOW|MIRROR|INT)", a.name, re.I) for a in ancetres(o))
        peindre(objs, v["portes"], filtre=est_porte, caisse=caisse)
    lo, hi = boite(objs)
    if v.get("rampe"):
        poser_rampe(v["rampe"], lo, hi, v.get("couleur_rampe", (0.23, 0.48, 1.0)))
    cam = scene_studio(lo, hi, v.get("angle", 35), reglages["fils"], reglages["echantillons"], reglages["largeur"], reglages["hauteur"])
    if v.get("texte_portes"):
        bpy.context.view_layer.update()
        for porte, sx in (("DOOR_R", -1), ("DOOR_L", 1)):
            texte_sur_porte(v["texte_portes"], porte, sx, v.get("couleur_texte", (1, 1, 1)))
    # étiquette en bas à gauche, collée à la caméra
    largeur_vue = 36 / cam.data.lens
    hauteur_vue = largeur_vue * reglages["hauteur"] / reglages["largeur"]
    t = texte(v.get("nom", ""), 0.040, (-largeur_vue / 2 + 0.02, -hauteur_vue / 2 + 0.055, -1), (0, 0, 0), emission=1.0, parent=cam)
    if v.get("sous_titre"):
        texte(v["sous_titre"], 0.024, (-largeur_vue / 2 + 0.02, -hauteur_vue / 2 + 0.022, -1), (0, 0, 0), couleur=(0.95, 0.85, 0.7), emission=1.0, parent=cam)
    bpy.context.scene.render.filepath = chemin_png
    bpy.ops.render.render(write_still=True)
    return caches


def assembler(tuiles, colonnes, largeur, hauteur, sortie):
    lignes = math.ceil(len(tuiles) / colonnes)
    grand = np.zeros((lignes * hauteur, colonnes * largeur, 4), dtype=np.float32)
    grand[..., 3] = 1
    grand[..., :3] = 0.08
    for i, t in enumerate(tuiles):
        img = bpy.data.images.load(t)
        px = np.empty(largeur * hauteur * 4, dtype=np.float32)
        img.pixels.foreach_get(px)
        px = px.reshape(hauteur, largeur, 4)
        r, c = divmod(i, colonnes)
        # les lignes des images Blender partent du bas
        y0 = (lignes - 1 - r) * hauteur
        grand[y0:y0 + hauteur, c * largeur:(c + 1) * largeur] = px
        bpy.data.images.remove(img)
    out = bpy.data.images.new("planche", width=colonnes * largeur, height=lignes * hauteur, alpha=False)
    out.pixels.foreach_set(grand.ravel())
    out.filepath_raw = sortie
    out.file_format = "JPEG" if sortie.lower().endswith(".jpg") else "PNG"
    out.save()


def main():
    cfg = json.load(open(sys.argv[sys.argv.index("--") + 1], encoding="utf-8"))
    reglages = {k: cfg.get(k, d) for k, d in (("largeur", 1280), ("hauteur", 720), ("echantillons", 64), ("fils", 8))}
    dossier = os.path.splitext(cfg["sortie"])[0] + "_tuiles"
    os.makedirs(dossier, exist_ok=True)
    tuiles = []
    rapport = []
    for i, v in enumerate(cfg["voitures"]):
        png = os.path.join(dossier, f"{i:02d}_{re.sub(r'[^A-Za-z0-9]+', '_', v.get('nom', 'voiture'))}.png")
        if not (cfg.get("reprendre") and os.path.exists(png)):
            caches = rendre_voiture(v, png, reglages)
            rapport.append({"nom": v.get("nom"), "glb": v["glb"], "caches": caches})
            print("TUILE", png, "caches:", len(caches), flush=True)
        tuiles.append(png)
    vider()
    assembler(tuiles, cfg.get("colonnes", 3), reglages["largeur"], reglages["hauteur"], cfg["sortie"])
    json.dump(rapport, open(os.path.splitext(cfg["sortie"])[0] + "_rapport.json", "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    print("PLANCHE", cfg["sortie"], flush=True)


main()
