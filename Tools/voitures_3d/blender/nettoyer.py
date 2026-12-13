# -*- coding: utf-8 -*-
"""Chaîne de nettoyage d'une voiture de MODELES_3D (fiche TC1, élément E1), dans Blender sans écran, sur le processeur.

Usage :
  blender -b --factory-startup --python Tools/voitures_3d/blender/nettoyer.py -- <config.json>

config.json :
  {"glb": "...Vehicules/Nissan_Silvia_S15.glb", "nom": "Volute_Boucle", "sortie": ".../propres",
   "essieu_avant_cm": 140.677, "essieu_arriere_cm": -111.655,     (DVK_CarGeometry.csv de la voiture du paquet)
   "pieces": ["...Pieces/....glb"], "cacher": ["FRONT_BUMPER"],     (facultatif : version préparée)
   "taille_interieur": 1024}

Ce que fait l'outil (règles apprises sur les planches, fiche TC1 E1) :
  1. import glTF ; normales personnalisées effacées (sinon la voiture est noire) ;
  2. chaque maillage est rangé dans un MORCEAU d'après le nom de ses ancêtres (CAISSE, PORTE_G, PORTE_D, CAPOT, COFFRE,
     PARECHOC_AV, PARECHOC_AR, AILERON, PHARES, FEUX, INTERIEUR, VOLANT, ROUE_AVG/AVD/ARG/ARD, ETRIER_AVG/...) ;
     les variantes basse qualité (_LQ) sont retirées quand la haute qualité (_HQ) existe ;
  3. les logos sont GARDÉS (décision du créateur du 06/11) ; les plaques (matière à part) reçoivent une plaque inventée, au format
     français, sans région ni logo, dont les UV sont refaites par projection à plat ;
  4. chaque morceau est soudé en un seul objet ; les faces de verre partent dans un morceau <MORCEAU>_VITRE (translucide, non Nanite) ;
  5. repère du paquet DriftVehicleKit : avant vers +X, sol à Z = 0, milieu des essieux du modèle sur celui de la voiture du paquet ;
     pivot des roues au centre de la roue, pivot des portes, du capot et du coffre gardé du fichier (charnières) ;
  6. textures de l'intérieur, du dessous et des freins réduites à 1024 px ;
  7. export d'un .glb propre (textures incluses) et d'une fiche .json (morceaux, triangles, matières, centres des roues, plaque).
"""
import json
import math
import os
import random
import re
import sys

import bpy
import bmesh
from mathutils import Matrix, Vector

# ---------- rangement en morceaux ----------
REGLES = [  # (motif sur le nom d'un ancêtre, morceau) : le premier ancêtre qui correspond, du plus proche au plus lointain
    (r"^CALIPER_LEFT_FRONT", "ETRIER_AVG"), (r"^CALIPER_RIGHT_FRONT", "ETRIER_AVD"),
    (r"^CALIPER_LEFT_REAR", "ETRIER_ARG"), (r"^CALIPER_RIGHT_REAR", "ETRIER_ARD"),
    (r"^WHEEL_LEFT_FRONT$", "ROUE_AVG"), (r"^WHEEL_RIGHT_FRONT$", "ROUE_AVD"),
    (r"^WHEEL_LEFT_REAR$", "ROUE_ARG"), (r"^WHEEL_RIGHT_REAR$", "ROUE_ARD"),
    (r"^STEERING_WHEEL", "VOLANT"),
    (r"^DOOR_L\d*$", "PORTE_G"), (r"^DOOR_R\d*$", "PORTE_D"),
    (r"^(HOOD)\d*$", "CAPOT"), (r"^(TRUNK|BOOT|TAILGATE)\d*$", "COFFRE"),
    (r"^FRONT_BUMPER", "PARECHOC_AV"), (r"^REAR_BUMPER", "PARECHOC_AR"),
    (r"^REAR_SPOILER", "AILERON"),
    (r"^HEADLIGHTS?$", "PHARES"), (r"^TAILLIGHTS?$", "FEUX"),
    (r"^(INTERIOR|SEATS?_|GEAR_KNOB|SPEED_ARROW|RPM_ARROW|FUEL_ARROW|TEMP_ARROW|TURBO_ARROW)", "INTERIEUR"),
]
MOTS_VERRE = re.compile(r"(glass|window|szyb|windscreen)", re.I)
MOTS_PLAQUE = re.compile(r"(licen[cs]e|plate|tablica)", re.I)
# 11/11 (GAME_DESIGN §13, fiche TC1 E12) : aucun logo, emblème, inscription ni nom réel ne reste ; on les retire (objets, matières,
# images dont le nom le dit, et petits objets portant un nom de marque ou de modèle réel)
MOTS_LOGO = re.compile(r"(badge|emblem|logo|decal|sticker|letter|lettering|script|napis|znaczek|naklejk)", re.I)
MOTS_MARQUE = re.compile(r"(nissan|toyota|honda|acura|mazda|subaru|mitsubishi|lexus|silvia|skyline|fairlady|datsun|nismo|gt-?r(?![a-z])|"
                         r"nsx|s2000|rx-?7|rx-?8|brz|gto(?![a-z])|z432|(^|[_\s])(sti|trd|mugen|spec)($|[_\s\d]))", re.I)
MOTS_PIECE = re.compile(r"(rim|tyre|tire|wheel|disc|caliper|brake|susp|wiper|mirror|seat|exhaust|light|lamp|handle|blade|arm(?![a-z]))", re.I)
MOTS_CAISSE = re.compile(r"(^|[_ ])(body|carpaint|car_paint|paint|karoseria|lakier|livery|bodypaint)($|[_ .]|\d)", re.I)   # « Car Paint » (11/11)
MOTS_PAS_CAISSE = re.compile(r"(glass|window|interior|under|chrome|light|rubber|tire|tyre|rim|black|plast|mirror|frame|seat|carbon|metal|detail)", re.I)
MOTS_INTERIEUR_TEX = re.compile(r"(interior|leather|carpet|seat|fabric|seam|speaker|dial|dash|under|chassis|brake|disc|caliper|susp|rear_seat|perforated|stitch|belt)", re.I)


def ancetres(o):
    while o:
        yield o
        o = o.parent


def morceau_de(o):
    for a in ancetres(o):
        nom = a.name.split(".")[0]
        for motif, m in REGLES:
            if re.match(motif, nom, re.I):
                return m
    return "CAISSE"


def principled(mat):
    if not mat or not mat.node_tree:
        return None
    return next((n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None)


def srgb_vers_lin(c):
    return [((x + 0.055) / 1.055) ** 2.4 if x > 0.04045 else x / 12.92 for x in c]


# ---------- logos réels retirés (11/11) ----------
def noms_images(mat):
    if not mat or not mat.node_tree:
        return []
    return [n.image.name for n in mat.node_tree.nodes if n.type == "TEX_IMAGE" and n.image]


def diag_monde(o):
    pts = [o.matrix_world @ Vector(c) for c in o.bound_box]
    return (Vector([max(p[i] for p in pts) for i in range(3)]) - Vector([min(p[i] for p in pts) for i in range(3)])).length


def retirer_logos(maillages):
    """Retire les logos, emblèmes, inscriptions et noms réels : petits objets dont le nom (ou celui d'un ancêtre) le dit, faces des
    matières de logo (nom de la matière ou de ses images), faces de petites matières au nom de marque. Les plaques restent (remplacées
    plus loin par une plaque inventée). Rend la liste de ce qui est retiré."""
    faits = []
    for o in list(maillages):
        noms = [a.name.split(".")[0] for a in ancetres(o)]
        if any(MOTS_PLAQUE.search(n) for n in noms[:1]):
            continue
        d = diag_monde(o)
        # 08/12 (jantes de la Tremolo, rétroviseurs, étriers, disques, essuie-glaces de 10 voitures) : dans certains paquets TOUS les objets
        # portent le nom du modèle (« Nissan_Z432_Rim_FL ») ; un nom de marque ne retire l'objet que s'il ne nomme pas aussi une pièce
        marque = any(MOTS_MARQUE.search(n) for n in noms[:2]) and not any(MOTS_PIECE.search(n) for n in noms[:2])
        if (any(MOTS_LOGO.search(n) for n in noms) and d < 0.8) or (marque and d < 0.6):
            faits.append("objet:" + o.name)
            o["retirer"] = 1
            continue
        a_retirer = set()
        if morceau_de(o) in ("FEUX", "PHARES"):
            continue   # l'intérieur d'un feu, derrière son verre, garde ses pièces et ses matières
        for i, sl in enumerate(o.material_slots):
            m = sl.material
            if not m or MOTS_PLAQUE.search(m.name) or MOTS_CAISSE.search(m.name):
                continue
            images = noms_images(m)
            aire = sum(p.area for p in o.data.polygons if p.material_index == i)
            if MOTS_LOGO.search(m.name) or (MOTS_MARQUE.search(m.name) and aire < 0.25):
                a_retirer.add(i)          # badge ou autocollant posé sur la tôle : ses faces partent
            elif any((MOTS_LOGO.search(n) or MOTS_MARQUE.search(n)) and not MOTS_PLAQUE.search(n) for n in images):
                if not morceau_de(o).startswith(("ROUE_", "ETRIER_", "INTERIEUR", "VOLANT")) and aire < 0.25:
                    a_retirer.add(i)      # sur la tôle (coffre, calandre) : l'emblème part
                    continue
                # une pièce (étrier, haut-parleur, jante) dont la texture porte un logo : la pièce reste, sa matière devient neutre
                sl.link = "OBJECT"
                sl.material = matiere_simple("MI_Neutre_Sans_Logo", (0.10, 0.10, 0.11), 0.45, 0.6)
                faits.append("neutre:" + m.name)
        if not a_retirer:
            continue
        if o.data.users > 1:
            o.data = o.data.copy()
        bm = bmesh.new()
        bm.from_mesh(o.data)
        faces = [f for f in bm.faces if f.material_index in a_retirer]
        if len(faces) == len(bm.faces):
            o["retirer"] = 1
        else:
            bmesh.ops.delete(bm, geom=faces, context="FACES")
            bm.to_mesh(o.data)
        bm.free()
        faits += ["matiere:" + o.material_slots[i].material.name for i in a_retirer]
    return sorted(set(faits))


MOTS_PAS_INSIGNE = re.compile(r"(glass|window|light|lamp|rubber|tire|tyre|licen[cs]e|plate|tablica|interior|seat|leather|fabric|"
                              r"carpet|under|mirror|body|paint|livery|karoseria|lakier|carbon|grill|mesh|vent)", re.I)
NOEUDS_PAS_INSIGNE = re.compile(r"^(INTERIOR|SEAT|DASH|STEERING|GEAR|EXHAUST|TLUMIK|WIPER|ENGINE)", re.I)


def derriere_vitre(ilot, mw, centre):
    """Vrai si l'îlot est vu de l'extérieur à travers une vitre ou une optique (anneaux et réflecteurs d'un feu) : un rayon lancé de
    40 cm devant lui, selon sa normale tournée vers l'extérieur, touche d'abord du verre ou un feu."""
    n = Vector()
    c = Vector()
    aire = 0.0
    for f in ilot:
        a = f.calc_area()
        n += (mw.to_3x3() @ f.normal) * a
        c += (mw @ f.calc_center_median()) * a
        aire += a
    if aire <= 0 or n.length < 1e-9:
        return False
    c /= aire
    n.normalize()
    if n.dot(c - centre) < 0:
        n = -n
    dg = bpy.context.evaluated_depsgraph_get()
    ok, _, _, index, ob, _ = bpy.context.scene.ray_cast(dg, c + n * 0.4, -n, distance=0.397)
    if not ok or not ob or ob.type != "MESH":
        return False
    poly = ob.data.polygons[index] if index < len(ob.data.polygons) else None
    m = ob.material_slots[poly.material_index].material if poly and poly.material_index < len(ob.material_slots) else None
    return bool(m and re.search(r"(glass|window|light|lamp|lens|szyb)", m.name, re.I))


def retirer_insignes(maillages):
    """Les insignes peints dans une texture commune (chrome, détails, jante) : chacun est une petite pièce plate à part (îlot de faces
    reliées, ou à moins de 4 mm) posée sur la tôle. Règle (relevée sur la R34 et la GT-R le 11/11) : îlot de 0,8 à 45 cm de long, moins
    de 22 cm de large et 2,5 cm d'épaisseur, dans une matière qui n'est ni peinture, ni verre, ni feu, ni caoutchouc, ni plaque, hors
    habitacle, échappement et essuie-glaces, et pas derrière une vitre (feux) → retiré. Lettres en relief couleur caisse : au plus 10 cm."""
    faits = 0
    pts = [o.matrix_world @ Vector(c) for o in maillages for c in o.bound_box]
    centre = Vector([(min(p[i] for p in pts) + max(p[i] for p in pts)) / 2 for i in range(3)])
    for o in maillages:
        if any(NOEUDS_PAS_INSIGNE.match(a.name) for a in ancetres(o)):
            continue
        mats = [sl.material for sl in o.material_slots]
        bm = bmesh.new()
        bm.from_mesh(o.data)
        bm.faces.ensure_lookup_table()
        mw = o.matrix_world
        # îlots : faces reliées par une arête OU par des sommets à moins de 4 mm (les emblèmes « en miettes », faits de triangles
        # détachés, comme celui du coffre de la GT-R, forment alors un seul îlot)
        parent = list(range(len(bm.faces)))

        def racine(i):
            while parent[i] != i:
                parent[i] = parent[parent[i]]
                i = parent[i]
            return i
        cases = {}
        for f in bm.faces:
            m = mats[f.material_index] if f.material_index < len(mats) else None
            if m and MOTS_PAS_INSIGNE.search(m.name) and not MOTS_CAISSE.search(m.name):
                continue   # verre, feux, caoutchouc… ne relient rien (ils restent de toute façon)
            # la tôle peinte et les pièces non peintes ne se relient pas : un emblème collé au coffre reste un îlot à lui (R34, 11/11)
            classe = 0 if (m and MOTS_CAISSE.search(m.name)) else 1
            for v in f.verts:
                p = mw @ v.co
                cle = (classe, round(p.x / 0.004), round(p.y / 0.004), round(p.z / 0.004))
                autre = cases.setdefault(cle, f.index)
                a, b = racine(autre), racine(f.index)
                if a != b:
                    parent[a] = b
        groupes = {}
        for f in bm.faces:
            groupes.setdefault(racine(f.index), []).append(f)
        a_retirer = []
        for ilot in groupes.values():
            idx = {f.material_index for f in ilot}
            if any(i >= len(mats) or not mats[i] for i in idx):
                continue
            peint = all(MOTS_CAISSE.search(mats[i].name) for i in idx)
            if not peint and any(MOTS_PAS_INSIGNE.search(mats[i].name) for i in idx):
                continue
            pts = [mw @ v.co for f in ilot for v in f.verts]
            dims = sorted((max(p[i] for p in pts) - min(p[i] for p in pts)) for i in range(3))
            if peint:
                # lettres en relief couleur caisse (« SKYLINE » de la R34) : une lettre isolée, au plus 10 × 8 cm, plate
                if 0.015 <= dims[2] <= 0.10 and dims[1] <= 0.08 and dims[0] < 0.02 and len(ilot) < 1500:
                    a_retirer += ilot
            elif 0.008 <= dims[2] <= 0.45 and dims[1] < 0.22 and dims[0] < 0.025 and len(ilot) < 6000 and not derriere_vitre(ilot, mw, centre):
                a_retirer += ilot
        if a_retirer:
            if o.data.users > 1:
                o.data = o.data.copy()
                bm.to_mesh(o.data)
            bmesh.ops.delete(bm, geom=a_retirer, context="FACES")
            bm.to_mesh(o.data)
            o.data.update()
            bpy.context.view_layer.update()
            faits += 1
        bm.free()
    return faits


def matieres_caisse(objs, pieces=()):
    """Les matières de caisse (celles qu'Unreal remplace par la peinture du jeu) : celles dont le nom le dit, plus la matière qui couvre
    la plus grande surface du capot, des portes et des ailes, plus la matière la plus étendue de chaque pièce de préparation (hors
    carbone, noir, verre, chrome). Règles de la planche (fiche TC1 E1)."""
    noms = set()
    for o in objs:
        for s in o.material_slots:
            m = s.material
            if m and MOTS_CAISSE.search(m.name) and not MOTS_PAS_CAISSE.search(m.name):
                noms.add(m.name)
    surfaces = {}
    for o in objs:
        if not any(re.match(r"^(HOOD|DOOR_[LR]\d*|FRONT_FENDERS?|REAR_FENDERS?)$", a.name.split(".")[0], re.I) for a in ancetres(o)):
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
    for o in pieces:
        surf = {}
        for poly in o.data.polygons:
            if poly.material_index < len(o.material_slots):
                m = o.material_slots[poly.material_index].material
                if m and not re.search(r"(glass|window|chrome|light|rubber|black|plast|mirror|carbon|metal|tire|rim)", m.name, re.I):
                    surf[m.name] = surf.get(m.name, 0.0) + poly.area
        if surf:
            noms.add(max(surf, key=surf.get))
    if not noms:
        # aucun nom ni ouvrant : la matière qui couvre la plus grande surface de la caisse, hors verre, feux, pneus, intérieur et
        # plaque (voitures d'un seul tenant : Embrun Caravelle, Embrun Pépin, tour d'Unreal n° 29)
        surf = {}
        for o in objs:
            if any(re.search(r"(WINDOW|GLASS|INT|WHEEL|TIRE|RIM)", a.name, re.I) for a in ancetres(o)):
                continue
            for poly in o.data.polygons:
                if poly.material_index < len(o.material_slots):
                    m = o.material_slots[poly.material_index].material
                    if m and not MOTS_PAS_CAISSE.search(m.name) and not MOTS_INTERIEUR_TEX.search(m.name) \
                            and not re.search(r"(plaque|plate|logo|emblem|badge|ligt)", m.name, re.I):
                        surf[m.name] = surf.get(m.name, 0.0) + poly.area
        if surf:
            noms.add(max(surf, key=surf.get))
    return noms


# ---------- équipement de police (rampe ou gyrophare, inscriptions) ----------
def matiere_simple(nom, rgb, rugosite=0.4, metal=0.0, emission=0.0):
    m = bpy.data.materials.get(nom) or bpy.data.materials.new(nom)
    m.use_nodes = True
    p = principled(m)
    lin = srgb_vers_lin(rgb)
    p.inputs["Base Color"].default_value = (*lin, 1)
    p.inputs["Roughness"].default_value = rugosite
    p.inputs["Metallic"].default_value = metal
    if emission:
        p.inputs["Emission Color"].default_value = (*lin, 1)
        p.inputs["Emission Strength"].default_value = emission
    return m


def importer_objets(glb):
    avant = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=glb)
    neufs = [o for o in bpy.data.objects if o not in avant]
    for o in neufs:
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
    for o in [o for o in neufs if o.type != "MESH"]:
        bpy.data.objects.remove(o)
    return [o for o in neufs if o.name in bpy.data.objects]


def lancer_rayon(origine, direction, cibles):
    """Le premier point touché parmi les objets cibles (ray_cast de chaque objet, dans son repère)."""
    meilleur = None
    for ob in cibles:
        inv = ob.matrix_world.inverted()
        o_l = inv @ origine
        d_l = (inv.to_3x3() @ direction).normalized()
        ok, lieu, normale, _ = ob.ray_cast(o_l, d_l)
        if ok:
            lieu_m = ob.matrix_world @ lieu
            dist = (lieu_m - origine).length
            if meilleur is None or dist < meilleur[0]:
                meilleur = (dist, lieu_m, (ob.matrix_world.to_3x3() @ normale).normalized())
    return meilleur


def sommet_toit(caisse, x_av, x_ar):
    """Le point le plus haut du toit (rayons verticaux sur la ligne médiane, entre les essieux) : (x, z)."""
    meilleur = None
    hi = max((ob.matrix_world @ Vector(c)).z for ob in caisse for c in ob.bound_box) + 1.0
    x = x_ar
    while x <= x_av:
        r = lancer_rayon(Vector((x, 0, hi)), Vector((0, 0, -1)), caisse)
        if r and (meilleur is None or r[1].z > meilleur[1] + 0.004):
            meilleur = (x, r[1].z)
        x += 0.03
    return meilleur


def poser_equipement_police(pol, caisse, x_av, x_ar, rapport):
    """Rampe (pièces hautes de l'équipement de la voiture de police du dossier : boîtier, optiques, sur ses pieds) ou gyrophare
    (celui du dossier), posé sur le toit un peu en avant de son sommet ; les optiques passent dans la matière MI_Rampe_Optique (Unreal
    la remplace par la lumière bleue qui clignote). Rend les objets créés, rangés en RAMPE / RAMPE_OPTIQUE / GYROPHARE."""
    sommet = sommet_toit(caisse, x_av, x_ar)
    if not sommet:
        rapport["police_erreur"] = "toit introuvable"
        return []
    xs, zs = sommet
    x_pose = xs + 0.10
    r = lancer_rayon(Vector((x_pose, 0, zs + 1.0)), Vector((0, 0, -1)), caisse)
    z_toit = r[1].z if r else zs
    optique = matiere_simple("MI_Rampe_Optique", (0.23, 0.48, 1.0), 0.1, emission=4.0)
    crees = []
    if pol["feux"] == "barre":
        objs = importer_objets(pol["equipement"])
        bpy.ops.object.select_all(action="DESELECT")
        for o in objs:
            o.select_set(True)
            bpy.context.view_layer.objects.active = o
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.mesh.separate(type="LOOSE")
        bpy.ops.object.mode_set(mode="OBJECT")
        parts = [o for o in bpy.context.selected_objects if o.type == "MESH"]
        garde = []
        for o in parts:
            pts = [o.matrix_world @ Vector(c) for c in o.bound_box]
            lo = Vector([min(p[i] for p in pts) for i in range(3)])
            hi = Vector([max(p[i] for p in pts) for i in range(3)])
            # la rampe du dossier (repère de l'import : avant vers -Y) : au-dessus de 1,535 m, entre y 0,08 et 0,40 (relevé du 11/11)
            if lo.z >= 1.535 and lo.y >= 0.07 and hi.y <= 0.41 and hi.z < 1.75:
                garde.append(o)
            else:
                bpy.data.objects.remove(o)
        if not garde:
            rapport["police_erreur"] = "rampe introuvable dans l'équipement"
            return []
        for o in garde:
            o.data.transform(o.matrix_world)
            o.matrix_world = Matrix.Identity(4)
            o.data.transform(Matrix.Rotation(math.radians(90), 4, "Z"))   # avant vers +X, comme la voiture
        pts = [v.co for o in garde for v in o.data.vertices]
        lo = Vector([min(p[i] for p in pts) for i in range(3)])
        hi = Vector([max(p[i] for p in pts) for i in range(3)])
        largeur = hi.y - lo.y
        ech = pol.get("longueur_feux_m", largeur) / max(largeur, 1e-3)
        c = Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))
        m = Matrix.Translation(Vector((x_pose, 0, z_toit - 0.005))) @ Matrix.Diagonal((min(ech, 1.15), ech, 1.0, 1.0)) @ Matrix.Translation(-c)
        for o in garde:
            o.data.transform(m)
            for sl in o.material_slots:
                if sl.material and re.search(r"transp", sl.material.name, re.I):
                    sl.material = optique
            o["morceau_force"] = "RAMPE"
        crees = garde
        demi = largeur * ech / 2
        z_g = z_toit + (hi.z - lo.z) * 0.55
        rapport["police"] = {"feux": "barre", "gyrophares_cm": [[x_pose * 100, -demi * 0.62 * 100, z_g * 100], [x_pose * 100, demi * 0.62 * 100, z_g * 100]],
                             "longueur_m": round(largeur * ech, 3)}
    else:
        objs = importer_objets(pol["gyrophare"])
        for o in objs:
            o.data.transform(o.matrix_world)
            o.matrix_world = Matrix.Identity(4)
            o.data.transform(Matrix.Diagonal((1.4, 1.4, 1.4, 1.0)))
            for sl in o.material_slots:
                sl.material = optique
            o["morceau_force"] = "GYROPHARE"
        pts = [v.co for o in objs for v in o.data.vertices]
        lo = Vector([min(p[i] for p in pts) for i in range(3)])
        y = 0.0 if pol["feux"] == "gyrophare_central" else (0.22 if pol.get("volant_cote") != "droite" else -0.22)   # côté conducteur (+Y = gauche)
        r2 = lancer_rayon(Vector((x_pose, y, zs + 1.0)), Vector((0, 0, -1)), caisse)
        z2 = r2[1].z if r2 else z_toit
        for o in objs:
            o.data.transform(Matrix.Translation(Vector((x_pose, y, z2 - lo.z - 0.003))))
        crees = objs
        rapport["police"] = {"feux": pol["feux"], "gyrophares_cm": [[x_pose * 100, -y * 100, (z2 + 0.06) * 100]],
                             "visible_si_feux": pol["feux"] == "gyrophare_magnetique"}
    return crees


def texte_porte(contenu, couleur, cote, cibles, x_c, z_c, hauteur_txt):
    """Inscription en relief (3 mm) posée sur le flanc (cote +1 = gauche, -1 = droite en Blender), décollée de 4 mm, lisible de
    l'extérieur : un rayon horizontal venu de l'extérieur trouve la tôle."""
    r = lancer_rayon(Vector((x_c, cote * 3.0, z_c)), Vector((0, -cote, 0)), cibles)
    if not r:
        return None
    _, lieu, normale = r
    n = Vector((0, normale.y, normale.z)).normalized() if abs(normale.y) > 0.3 else Vector((0, cote, 0))
    if n.y * cote < 0:
        n = -n
    cu = bpy.data.curves.new("TXT", "FONT")
    cu.body = contenu
    cu.size = hauteur_txt
    cu.align_x = "CENTER"
    cu.align_y = "CENTER"
    cu.extrude = 0.0015
    t = bpy.data.objects.new("TXT", cu)
    bpy.context.scene.collection.objects.link(t)
    t.data.materials.append(matiere_simple("MI_Inscription_Police", couleur, 0.35))
    t.location = lieu + n * 0.006
    # haut du texte vers +Z ; le texte se lit de l'avant vers l'arrière sur le flanc gauche, et l'inverse à droite
    t.rotation_euler = n.to_track_quat("Z", "Y").to_euler()
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action="DESELECT")
    t.select_set(True)
    bpy.context.view_layer.objects.active = t
    bpy.ops.object.convert(target="MESH")
    ob = bpy.context.view_layer.objects.active
    ob.data.transform(ob.matrix_world)
    ob.matrix_world = Matrix.Identity(4)
    return ob


# ---------- plaque inventée ----------
def texte_plaque(graine):
    r = random.Random(graine)
    lettres = "ABCDEFGHJKLMNPQRSTVWXYZ"  # format français : sans I, O, U
    while True:
        a = r.choice(lettres) + r.choice(lettres)
        b = r.choice(lettres) + r.choice(lettres)
        if a not in ("SS", "WW") and b != "SS":
            return f"{a}-{r.randint(1, 999):03d}-{b}"


def fabriquer_plaque(texte, chemin_png):
    """Rend la plaque (520 × 110 mm, fond blanc, bande bleue sans étoiles ni lettres, texte noir) en PNG 1040 × 220, sur le processeur."""
    sc = bpy.data.scenes.new("Plaque")
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = 8
    sc.render.resolution_x, sc.render.resolution_y = 1040, 220
    sc.view_settings.view_transform = "Standard"
    w = bpy.data.worlds.new("NoirPlaque")
    sc.world = w
    w.color = (0, 0, 0)

    def matiere_unie(nom, rgb):
        m = bpy.data.materials.new(nom)
        m.use_nodes = True
        nt = m.node_tree
        for n in list(nt.nodes):
            nt.nodes.remove(n)
        e = nt.nodes.new("ShaderNodeEmission")
        e.inputs["Color"].default_value = (*srgb_vers_lin(rgb), 1)
        o = nt.nodes.new("ShaderNodeOutputMaterial")
        nt.links.new(e.outputs[0], o.inputs[0])
        return m

    def rectangle(nom, sx, sy, x, y, z, mat):
        me = bpy.data.meshes.new(nom)
        me.from_pydata([(-sx / 2, -sy / 2, 0), (sx / 2, -sy / 2, 0), (sx / 2, sy / 2, 0), (-sx / 2, sy / 2, 0)], [], [(0, 1, 2, 3)])
        ob = bpy.data.objects.new(nom, me)
        ob.location = (x, y, z)
        me.materials.append(mat)
        sc.collection.objects.link(ob)
        return ob

    rectangle("fond", 0.52, 0.11, 0, 0, 0, matiere_unie("PlaqueBlanc", (0.97, 0.97, 0.97)))
    rectangle("bande", 0.04, 0.11, -0.24, 0, 0.001, matiere_unie("PlaqueBleu", (0.0, 0.2, 0.6)))
    cu = bpy.data.curves.new("txt", "FONT")
    cu.body = texte
    cu.size = 0.075
    cu.align_x = "CENTER"
    cu.align_y = "CENTER"
    t = bpy.data.objects.new("txt", cu)
    t.location = (0.02, 0, 0.002)
    t.data.materials.append(matiere_unie("PlaqueNoir", (0.02, 0.02, 0.02)))
    sc.collection.objects.link(t)
    cam_d = bpy.data.cameras.new("cam")
    cam_d.type = "ORTHO"
    cam_d.ortho_scale = 0.52
    cam = bpy.data.objects.new("cam", cam_d)
    cam.location = (0, 0, 1)
    sc.collection.objects.link(cam)
    sc.camera = cam
    sc.render.filepath = chemin_png
    bpy.ops.render.render(write_still=True, scene=sc.name)
    img = bpy.data.images.load(chemin_png)
    bpy.data.scenes.remove(sc)
    return img


def matiere_plaque(img):
    m = bpy.data.materials.new("MI_Plaque_Inventee")
    m.use_nodes = True
    p = principled(m)
    tex = m.node_tree.nodes.new("ShaderNodeTexImage")
    tex.image = img
    m.node_tree.links.new(tex.outputs["Color"], p.inputs["Base Color"])
    p.inputs["Roughness"].default_value = 0.4
    return m


def uv_plaque(ob, index_mat, centre_voiture):
    """UV 0-1 des faces de plaque par projection sur leur plan principal (la plaque d'origine n'a pas de texture utile)."""
    me = ob.data
    if not me.uv_layers:
        me.uv_layers.new(name="UVMap")
    bm = bmesh.new()
    bm.from_mesh(me)
    uv = bm.loops.layers.uv.active
    faces = [f for f in bm.faces if f.material_index == index_mat]
    if not faces:
        bm.free()
        return
    n = Vector((0, 0, 0))
    for f in faces:
        n += f.normal * f.calc_area()
    n.normalize()
    # le sens des faces du fichier n'est pas sûr : la normale de la plaque doit sortir de la voiture (repère de l'objet)
    c_local = sum((l.vert.co for f in faces for l in f.loops), Vector()) / sum(len(f.loops) for f in faces)
    centre_local = ob.matrix_world.inverted() @ centre_voiture
    if n.dot(c_local - centre_local) < 0:
        n = -n
    haut = Vector((0, 0, 1)) if abs(n.z) < 0.9 else Vector((0, 1, 0))
    u_ax = haut.cross(n).normalized()
    v_ax = n.cross(u_ax).normalized()
    pts = [(l.vert.co.dot(u_ax), l.vert.co.dot(v_ax)) for f in faces for l in f.loops]
    umin, umax = min(p[0] for p in pts), max(p[0] for p in pts)
    vmin, vmax = min(p[1] for p in pts), max(p[1] for p in pts)
    for f in faces:
        for l in f.loops:
            l[uv].uv = ((l.vert.co.dot(u_ax) - umin) / max(umax - umin, 1e-6), (l.vert.co.dot(v_ax) - vmin) / max(vmax - vmin, 1e-6))
    bm.to_mesh(me)
    bm.free()


# ---------- programme ----------
def main():
    cfg = json.load(open(sys.argv[sys.argv.index("--") + 1], encoding="utf-8"))
    nom = cfg["nom"]
    dossier = os.path.join(cfg["sortie"], nom)
    os.makedirs(dossier, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rapport = {"nom": nom, "source": os.path.basename(cfg["glb"]), "pieces": [os.path.basename(p) for p in cfg.get("pieces", [])]}

    bpy.ops.import_scene.gltf(filepath=cfg["glb"])
    # pièces de préparation (version « préparée », E14) : des morceaux KIT_* à part, à côté des morceaux d'origine ; Unreal montre
    # l'une ou l'autre version (tirée par le serveur)
    objets_pieces = []
    for p in cfg.get("pieces", []):
        avant = set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=p)
        cat = os.path.basename(os.path.dirname(os.path.dirname(p))).lower()
        cible = {"frontbumper": "PARECHOC_AV", "front_bumper": "PARECHOC_AV", "rearbumper": "PARECHOC_AR", "rear_bumper": "PARECHOC_AR",
                 "rearspoiler": "AILERON", "rear_spoiler": "AILERON", "spoiler": "AILERON", "hood": "CAPOT", "skirts": "BAS_DE_CAISSE",
                 "sideskirts": "BAS_DE_CAISSE"}.get(cat, "CAISSE")
        for o in bpy.data.objects:
            if o not in avant:
                o["morceau_force"] = "KIT_" + cible
                if o.type == "MESH":
                    objets_pieces.append(o)
    # ce que les pièces remplacent (nœuds de la voiture d'origine) : cachés dans la version préparée
    rapport["kit_remplace"] = {}
    for nomc in cfg.get("cacher", []):
        rapport["kit_remplace"][nomc] = None
    maillages = [o for o in bpy.data.objects if o.type == "MESH"]
    # les nœuds d'origine que remplace une pièce (SKIRTS n'a pas de morceau à lui : ses maillages deviennent BAS_DE_CAISSE)
    for nomc in cfg.get("cacher", []):
        o = bpy.data.objects.get(nomc)
        if o:
            for e in [o] + list(o.children_recursive):
                if e.type == "MESH" and not e.get("morceau_force"):
                    m = morceau_de(e)
                    if nomc.upper().startswith("SKIRT"):
                        e["morceau_force"] = m = "BAS_DE_CAISSE"
                    rapport["kit_remplace"][nomc] = m
    for o in maillages:
        if o.data.has_custom_normals:
            with bpy.context.temp_override(object=o, active_object=o, selected_objects=[o]):
                bpy.ops.mesh.customdata_custom_splitnormals_clear()
    # variantes basse qualité retirées si la haute existe
    noms = {o.name for o in bpy.data.objects}
    for o in maillages:
        for a in ancetres(o):
            if re.search(r"_LQ(_|$)", a.name) and a.name.replace("_LQ", "_HQ") in noms:
                o["retirer"] = 1
    retires = [o.name for o in maillages if o.get("retirer")]
    for o in list(maillages):
        if o.get("retirer"):
            bpy.data.objects.remove(o)
    maillages = [o for o in bpy.data.objects if o.type == "MESH"]
    rapport["retires"] = retires
    # logos, emblèmes, inscriptions et noms réels retirés (règle du 11/11)
    rapport["logos_retires"] = retirer_logos(maillages)
    for o in list(maillages):
        if o.get("retirer"):
            bpy.data.objects.remove(o)
    maillages = [o for o in bpy.data.objects if o.type == "MESH"]
    rapport["objets_avec_insignes_retires"] = retirer_insignes(maillages)
    objets_pieces = [o for o in objets_pieces if o.name in bpy.data.objects]
    caisse_noms = matieres_caisse([o for o in maillages if o not in objets_pieces], objets_pieces)

    # plaque inventée
    texte = texte_plaque(nom)
    img = fabriquer_plaque(texte, os.path.join(dossier, f"T_Plaque_{nom}.png"))
    mat_plaque = matiere_plaque(img)
    nb_plaques = 0
    pts = [o.matrix_world @ Vector(c) for o in maillages for c in o.bound_box]
    centre_voiture = Vector([(min(p[i] for p in pts) + max(p[i] for p in pts)) / 2 for i in range(3)])
    for o in maillages:
        for i, sl in enumerate(o.material_slots):
            if sl.material and MOTS_PLAQUE.search(sl.material.name) and not re.search(r"frame|ramka", sl.material.name, re.I):
                if o.data.users > 1:
                    o.data = o.data.copy()
                uv_plaque(o, i, centre_voiture)
                sl.link = "OBJECT"
                sl.material = mat_plaque
                nb_plaques += 1
    rapport["plaque"] = {"texte": texte, "faces_remplacees_dans": nb_plaques}

    # rangement en morceaux, transformations appliquées
    groupes = {}
    for o in maillages:
        m = o.get("morceau_force") or morceau_de(o)
        groupes.setdefault(m, []).append(o)
    for o in maillages:
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
    bpy.ops.object.select_all(action="DESELECT")
    for o in maillages:
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
    bpy.ops.object.make_single_user(object=True, obdata=True, material=False)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for o in list(bpy.data.objects):
        if o.type != "MESH":
            bpy.data.objects.remove(o)

    morceaux = {}
    for m, objs in groupes.items():
        objs = [o for o in objs if o.name in bpy.data.objects]
        if not objs:
            continue
        bpy.ops.object.select_all(action="DESELECT")
        for o in objs:
            o.select_set(True)
        bpy.context.view_layer.objects.active = objs[0]
        if len(objs) > 1:
            bpy.ops.object.join()
        ob = bpy.context.view_layer.objects.active
        ob.name = m
        ob.data.name = m
        morceaux[m] = ob

    # verre à part
    for m in list(morceaux):
        ob = morceaux[m]
        idx = [i for i, sl in enumerate(ob.material_slots) if sl.material and MOTS_VERRE.search(sl.material.name)]
        if not idx or len(idx) == len(ob.material_slots):
            if idx:
                ob.name = ob.data.name = m + "_VITRE"
                morceaux[m + "_VITRE"] = morceaux.pop(m)
            continue
        bm = bmesh.new()
        bm.from_mesh(ob.data)
        verre = [f for f in bm.faces if f.material_index in idx]
        bm.free()
        if not verre:
            continue
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="DESELECT")
        for i in idx:
            ob.active_material_index = i
            bpy.ops.object.material_slot_select()
        bpy.ops.mesh.separate(type="SELECTED")
        bpy.ops.object.mode_set(mode="OBJECT")
        neuf = [o for o in bpy.context.selected_objects if o != ob][0]
        neuf.name = neuf.data.name = m + "_VITRE"
        morceaux[m + "_VITRE"] = neuf
    # emplacements de matière vides retirés
    for ob in morceaux.values():
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.material_slot_remove_unused()
    # morceaux vides (tout leur contenu était un logo retiré : Volute Toupie, 11/11) : retirés
    for m in [m for m, ob in morceaux.items() if len(ob.data.vertices) == 0]:
        bpy.data.objects.remove(morceaux.pop(m))

    # repère du paquet : avant +X (l'import met l'avant vers -Y), sol à 0, milieu des essieux sur celui du paquet
    rot = Matrix.Rotation(math.radians(90 + cfg.get("tourner_deg", 0)), 4, "Z")   # tourner_deg : modèle rangé de travers (scooter)
    for ob in morceaux.values():
        ob.data.transform(rot)
        ob.data.update()
    def centre(ob):
        cs = [v.co for v in ob.data.vertices]
        axes = list(zip(*cs))
        lo = Vector([min(a) for a in axes])
        hi = Vector([max(a) for a in axes])
        return (lo + hi) / 2, lo, hi

    # les roues regroupées par leur place (avant ou arrière, gauche ou droite) et non par la hiérarchie du fichier : certains modèles
    # rangent des jantes des deux côtés sous les nœuds de droite (Garrick Fournaise, 11/11) ; chaque pièce détachée va au quart de la
    # voiture où se trouve son centre (repère tourné : avant +X, gauche +Y)
    noms_roues = [k for k in ("ROUE_AVG", "ROUE_AVD", "ROUE_ARG", "ROUE_ARD") if k in morceaux]
    if len(noms_roues) == 4:
        bpy.ops.object.select_all(action="DESELECT")
        for k in noms_roues:
            morceaux[k].select_set(True)
        bpy.context.view_layer.objects.active = morceaux[noms_roues[0]]
        bpy.ops.object.join()
        tout = bpy.context.view_layer.objects.active
        # nom neutre : sinon il garde « ROUE_AVG » et la vraie roue avant gauche devient « ROUE_AVG.001 », que l'import ne
        # reconnaît pas (Garrick Étalon et Volute Toupie sans roue avant gauche, tour d'Unreal n° 29)
        tout.name = tout.data.name = "ROUES_A_TRIER"
        for k in noms_roues:
            morceaux.pop(k)
        me = tout.data
        pts = [v.co for v in me.vertices]
        xm = (min(p.x for p in pts) + max(p.x for p in pts)) / 2
        ym = (min(p.y for p in pts) + max(p.y for p in pts)) / 2
        # îlots de sommets (reliés par une arête, ou au même endroit au 0,1 mm près) calculés ici et non par « séparer les morceaux
        # détachés » : des jantes en triangles tous détachés en faisaient des dizaines de milliers d'objets (Garrick Étalon bloqué
        # 15 min, 11/11) ; chaque îlot va au quart de la voiture où se trouve son centre, puis 3 séparations par sélection
        parent = list(range(len(me.vertices)))

        def racine(i):
            while parent[i] != i:
                parent[i] = parent[parent[i]]
                i = parent[i]
            return i

        def unir(i, j):
            ri, rj = racine(i), racine(j)
            if ri != rj:
                parent[ri] = rj

        place = {}
        for v in me.vertices:
            j = place.setdefault((round(v.co.x * 1e4), round(v.co.y * 1e4), round(v.co.z * 1e4)), v.index)
            if j != v.index:
                unir(v.index, j)
        for e in me.edges:
            unir(e.vertices[0], e.vertices[1])
        bornes = {}
        for v in me.vertices:
            bo = bornes.setdefault(racine(v.index), [v.co.x, v.co.x, v.co.y, v.co.y])
            bo[0], bo[1] = min(bo[0], v.co.x), max(bo[1], v.co.x)
            bo[2], bo[3] = min(bo[2], v.co.y), max(bo[3], v.co.y)
        ordre = ("ROUE_AVG", "ROUE_AVD", "ROUE_ARG", "ROUE_ARD")
        quart_ilot = {r: ordre.index(("ROUE_AV" if (bo[0] + bo[1]) / 2 >= xm else "ROUE_AR") + ("G" if (bo[2] + bo[3]) / 2 >= ym else "D"))
                      for r, bo in bornes.items()}
        att = me.attributes.new("quart_roue", "INT", "FACE")
        att.data.foreach_set("value", [quart_ilot[racine(p.vertices[0])] for p in me.polygons])
        quarts = {}
        for i, k in enumerate(ordre):
            me = tout.data
            if not len(me.polygons):
                break
            vals = [0] * len(me.polygons)
            me.attributes["quart_roue"].data.foreach_get("value", vals)
            sel = [v == i for v in vals]
            if not any(sel):
                continue
            if all(sel):
                quarts[k] = tout
                break
            me.vertices.foreach_set("select", [False] * len(me.vertices))
            me.edges.foreach_set("select", [False] * len(me.edges))
            me.polygons.foreach_set("select", sel)
            for poly, s_ in zip(me.polygons, sel):
                if s_:
                    for vi in poly.vertices:
                        me.vertices[vi].select = True
            for e in me.edges:
                e.select = me.vertices[e.vertices[0]].select and me.vertices[e.vertices[1]].select
            bpy.ops.object.select_all(action="DESELECT")
            tout.select_set(True)
            bpy.context.view_layer.objects.active = tout
            bpy.ops.object.mode_set(mode="EDIT")
            bpy.ops.mesh.separate(type="SELECTED")
            bpy.ops.object.mode_set(mode="OBJECT")
            quarts[k] = [o for o in bpy.context.selected_objects if o != tout][0]
        if tout not in quarts.values():
            bpy.data.objects.remove(tout)   # il ne reste que des sommets ou des arêtes sans face
        for k, ob in quarts.items():
            ob.name = ob.data.name = k
            if "quart_roue" in ob.data.attributes:
                ob.data.attributes.remove(ob.data.attributes["quart_roue"])
            morceaux[k] = ob
    roues = {k: centre(morceaux[k]) for k in ("ROUE_AVG", "ROUE_AVD", "ROUE_ARG", "ROUE_ARD") if k in morceaux}
    z_sol = min(centre(ob)[1].z for ob in morceaux.values())
    if len(roues) == 4:
        x_av = (roues["ROUE_AVG"][0].x + roues["ROUE_AVD"][0].x) / 2
        x_ar = (roues["ROUE_ARG"][0].x + roues["ROUE_ARD"][0].x) / 2
        z_sol = min(r[1].z for r in roues.values())
    else:
        lo_all = min(centre(ob)[1].x for ob in morceaux.values())
        hi_all = max(centre(ob)[2].x for ob in morceaux.values())
        x_av, x_ar = hi_all, lo_all
    y_milieu = sum(c[0].y for c in roues.values()) / max(len(roues), 1)
    cible_milieu = (cfg["essieu_avant_cm"] + cfg["essieu_arriere_cm"]) / 200.0
    decal = Vector((cible_milieu - (x_av + x_ar) / 2, -y_milieu, -z_sol))
    for ob in morceaux.values():
        ob.data.transform(Matrix.Translation(decal))
        ob.data.update()
    rapport["empattement_modele_cm"] = round((x_av - x_ar) * 100, 1)
    rapport["empattement_paquet_cm"] = round(cfg["essieu_avant_cm"] - cfg["essieu_arriere_cm"], 1)

    # équipement de police (fiche TC1 E3, E10) : rampe ou gyrophare, inscriptions sur les portes
    parents = {}
    pol = cfg.get("police")
    if pol:
        surfaces = [ob for k, ob in morceaux.items() if not k.startswith(("ROUE_", "ETRIER_", "INTERIEUR", "VOLANT", "KIT_"))]
        objs = poser_equipement_police(pol, surfaces, x_av, x_ar, rapport)
        if objs:
            nom_m = objs[0]["morceau_force"]
            bpy.ops.object.select_all(action="DESELECT")
            for o in objs:
                o.select_set(True)
            bpy.context.view_layer.objects.active = objs[0]
            if len(objs) > 1:
                bpy.ops.object.join()
            ob = bpy.context.view_layer.objects.active
            ob.name = ob.data.name = nom_m
            morceaux[nom_m] = ob
        if pol.get("texte"):
            for porte, cote in (("PORTE_G", 1), ("PORTE_D", -1)):
                cibles = [morceaux[porte]] if porte in morceaux else [morceaux["CAISSE"]]
                c, lo, hi = centre(cibles[0])
                if porte in morceaux:
                    x_c, z_c, h = c.x, lo.z + (hi.z - lo.z) * 0.42, hi.z - lo.z
                else:
                    x_c, z_c, h = (x_av + x_ar) / 2 + (cfg["essieu_avant_cm"] - cfg["essieu_arriere_cm"]) / 200 * 0.12, 0.62, 0.45
                t = texte_porte(pol["texte"], pol.get("couleur_texte", (1, 1, 1)), cote, cibles, x_c, z_c, min(h * 0.26, 0.13))
                if t:
                    k = "INSCRIPTION_" + porte[-1]
                    t.name = t.data.name = k
                    morceaux[k] = t
                    if porte in morceaux:
                        parents[k] = porte
        rapport["police"] = {**rapport.get("police", {}), "livree": pol.get("livree"), "texte": pol.get("texte")}

    # pivots (repère de chaque morceau, gardé par Unreal) : roues et étriers au centre de leur roue ; volant à son centre ; portes à
    # leur charnière (bord avant), capot à son bord arrière, coffre à son bord avant ; vitres et inscriptions d'un ouvrant : son pivot
    centres = {k: centre(ob) for k, ob in morceaux.items()}
    # le centre d'une roue : celui de son pneu (les sommets à moins de 36 cm du flanc extérieur ; une pièce d'essieu ou un cardan sous
    # le nœud de la roue décalait le centre vers l'intérieur : Garrick Fournaise, 11/11)
    for k in [k for k in centres if k.startswith("ROUE_") and not k.endswith("_VITRE")]:
        cs = [v.co for v in morceaux[k].data.vertices]
        signe = 1.0 if centres[k][0].y >= 0 else -1.0
        ext = max(signe * p.y for p in cs)
        garde = [p for p in cs if signe * p.y >= ext - 0.36] or cs
        axes = list(zip(*garde))
        lo_r = Vector([min(a) for a in axes])
        hi_r = Vector([max(a) for a in axes])
        centres[k] = ((lo_r + hi_r) / 2, lo_r, hi_r)
    pivots = {}
    for k, (c, lo, hi) in centres.items():
        if k.startswith(("ROUE_", "VOLANT")) and not k.endswith("_VITRE"):
            pivots[k] = c
        elif k.startswith("ETRIER_") and not k.endswith("_VITRE"):
            pivots[k] = centres.get("ROUE_" + k[7:], centres[k])[0]
        elif k in ("PORTE_G", "PORTE_D"):
            pivots[k] = Vector((hi.x - 0.03, c.y, c.z))
        elif k == "CAPOT":
            pivots[k] = Vector((lo.x + 0.02, 0.0, hi.z))
        elif k == "COFFRE":
            pivots[k] = Vector((hi.x - 0.02, 0.0, hi.z))
    for k in list(morceaux):
        if k.endswith("_VITRE") and k[:-6] in pivots and k[:-6] in ("PORTE_G", "PORTE_D", "CAPOT", "COFFRE"):
            pivots[k] = pivots[k[:-6]]
            parents[k] = k[:-6]
    for k, porte in parents.items():
        if k.startswith("INSCRIPTION_"):
            pivots[k] = pivots.get(porte, Vector())
    for k, p in pivots.items():
        ob = morceaux[k]
        ob.data.transform(Matrix.Translation(-p))
        ob.location = p
    rapport["parents"] = parents
    rapport["matieres_caisse"] = sorted(caisse_noms)
    # textures de l'intérieur, du dessous et des freins réduites
    taille = cfg.get("taille_interieur", 1024)
    reduites = []
    for img in bpy.data.images:
        if img.source == "FILE" and not img.has_data:
            img.reload()
            _ = img.pixels[0] if len(img.pixels) else None   # force le chargement (sinon la taille vaut 0)
        # « taille_toutes » (voitures rares et légères, 11/11) : toutes les textures au plus à cette taille (poids du dépôt et mémoire)
        if (cfg.get("taille_toutes") and img.size[0] > cfg["taille_toutes"]) or \
                (img.size[0] > taille and (MOTS_INTERIEUR_TEX.search(img.name) or re.search(r"(tires?|tyres?|opon)", img.filepath + img.name, re.I))):
            taille = min(taille, cfg.get("taille_toutes") or taille)
            img.scale(taille, int(img.size[1] * taille / img.size[0]))
            reduites.append(img.name)
    rapport["textures_reduites"] = reduites

    # matières sans texture identiques (même couleur, métal, rugosité, transparence à 2 % près) fusionnées
    def signature(m):
        p = principled(m)
        if not p or any(n.type == "TEX_IMAGE" for n in m.node_tree.nodes):
            return None
        bc = p.inputs["Base Color"]
        if bc.links:
            return None
        val = lambda nom: p.inputs[nom].default_value if nom in p.inputs else 0.0
        return (tuple(round(x * 50) for x in bc.default_value[:3]), round(val("Metallic") * 50), round(val("Roughness") * 50),
                round(val("Transmission Weight") * 50), round(val("Alpha") * 50), bool(MOTS_VERRE.search(m.name)))
    canon = {}
    fusionnees = []
    for ob in morceaux.values():
        for sl in ob.material_slots:
            m = sl.material
            sig = signature(m) if m else None
            if sig is None or m.name in caisse_noms:
                continue
            if sig in canon and canon[sig] != m:
                fusionnees.append(f"{m.name} -> {canon[sig].name}")
                sl.material = canon[sig]
            else:
                canon.setdefault(sig, m)
    for ob in morceaux.values():
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.material_slot_remove_unused()
    rapport["matieres_fusionnees"] = fusionnees

    # fiche
    fiche = {}
    for k, ob in sorted(morceaux.items()):
        c, lo, hi = centre(ob)
        fiche[k] = {"triangles": sum(len(p.vertices) - 2 for p in ob.data.polygons),
                    "matieres": [sl.material.name for sl in ob.material_slots if sl.material],
                    "pivot_m": [round(x, 4) for x in ob.location], "boite_m": [[round(x, 4) for x in lo + ob.location], [round(x, 4) for x in hi + ob.location]]}
    rapport["morceaux"] = fiche
    rapport["triangles"] = sum(v["triangles"] for v in fiche.values())
    mats = sorted({m for v in fiche.values() for m in v["matieres"]})
    rapport["matieres"] = mats
    rapport["nb_matieres"] = len(mats)
    rapport["roues_m"] = {k: [round(x, 4) for x in morceaux[k].location] for k in roues}
    if "VOLANT" in morceaux:
        rapport["volant_cote"] = "droite" if morceaux["VOLANT"].location.y < 0 else "gauche"   # Blender : +Y à gauche

    for k in fiche:
        fiche[k]["parent"] = rapport["parents"].get(k)
    rapport["roues_m"] = {k: [round(x, 4) for x in morceaux[k].location] for k in roues}

    sortie = os.path.join(dossier, f"{nom}.glb")
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.export_scene.gltf(filepath=sortie, export_format="GLB", use_selection=True, export_apply=True, export_yup=True,
                              export_image_format="AUTO")
    rapport["glb_mo"] = round(os.path.getsize(sortie) / 1e6, 1)
    # voiture légère (circulation de S3 et voitures garées, contrat de TASKS/TM4-circulation.md §5) : une caisse d'un seul tenant (tous
    # les morceaux sauf les roues, sol z = 0, milieu des essieux x = 0, avant +X) et une roue (la roue avant gauche, pivot en son centre)
    if cfg.get("leger"):
        copies = []
        for k, ob in morceaux.items():
            if k.startswith("ROUE_"):
                continue
            c = ob.copy()
            c.data = ob.data.copy()
            bpy.context.scene.collection.objects.link(c)
            c.data.transform(Matrix.Translation(ob.location))
            c.location = (0, 0, 0)
            copies.append(c)
        bpy.ops.object.select_all(action="DESELECT")
        for c in copies:
            c.select_set(True)
        bpy.context.view_layer.objects.active = copies[0]
        bpy.ops.object.join()
        caisse = bpy.context.view_layer.objects.active
        caisse.name = caisse.data.name = "CAISSE_LEGERE"
        bpy.ops.export_scene.gltf(filepath=os.path.join(dossier, f"{nom}_Caisse.glb"), export_format="GLB", use_selection=True,
                                  export_apply=True, export_yup=True, export_image_format="AUTO")
        roue = None
        if "ROUE_AVG" in morceaux:   # (un scooter de décor n'a pas de roues à part)
            roue = morceaux["ROUE_AVG"].copy()
            roue.data = morceaux["ROUE_AVG"].data.copy()
            bpy.context.scene.collection.objects.link(roue)
            roue.location = (0, 0, 0)
            roue.name = roue.data.name = "ROUE_LEGERE"
            bpy.ops.object.select_all(action="DESELECT")
            roue.select_set(True)
            bpy.ops.export_scene.gltf(filepath=os.path.join(dossier, f"{nom}_Roue.glb"), export_format="GLB", use_selection=True,
                                      export_apply=True, export_yup=True, export_image_format="AUTO")
        pts = [caisse.matrix_world @ v.co for v in caisse.data.vertices]
        rapport["leger"] = {"longueur_m": round(max(p.x for p in pts) - min(p.x for p in pts), 3),
                            "largeur_m": round(max(p.y for p in pts) - min(p.y for p in pts), 3),
                            "hauteur_m": round(max(p.z for p in pts), 3),
                            "empattement_m": round((x_av - x_ar), 3) if len(roues) == 4 else None,
                            "voie_m": round(2 * abs(morceaux["ROUE_AVG"].location.y), 3) if roue else None,
                            "rayon_roue_m": round(morceaux["ROUE_AVG"].location.z, 3) if roue else None}
        bpy.data.objects.remove(caisse)
        if roue:
            bpy.data.objects.remove(roue)
        bpy.ops.object.select_all(action="SELECT")
    # le même, chaque morceau ramené à l'origine (sommets dans le repère de son pivot) : pour Unreal, qui cuit la position du nœud
    # dans le maillage ; les pivots sont dans la fiche (pivot_m, repère Blender : Unreal = (x, -y, z) × 100, ConversionUtilities.h:16)
    for ob in morceaux.values():
        ob.location = (0, 0, 0)
    sortie_ue = os.path.join(dossier, f"{nom}_UE.glb")
    bpy.ops.export_scene.gltf(filepath=sortie_ue, export_format="GLB", use_selection=True, export_apply=True, export_yup=True,
                              export_image_format="AUTO")
    json.dump(rapport, open(os.path.join(dossier, f"{nom}.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    print("PROPRE", sortie, rapport["glb_mo"], "Mo", rapport["triangles"], "triangles", rapport["nb_matieres"], "matieres", flush=True)


main()
