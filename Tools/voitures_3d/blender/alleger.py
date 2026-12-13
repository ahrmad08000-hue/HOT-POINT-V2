# -*- coding: utf-8 -*-
"""Allège une voiture propre (fiche TC1 E22, S2, 12/11 soir ; calage du style : voitures modernes nettes, peinture brillante, peu de détails).
Sans écran, sur le processeur :

  blender -b --factory-startup --python Tools/voitures_3d/blender/alleger.py -- <config.json>

config.json : {"entree": ".../propres/<Nom>/<Nom>.glb", "fiche": ".../propres/<Nom>/<Nom>.json", "sortie": ".../legers/<Nom>/<Nom>.glb",
               "budget": 39000}

Ce que fait l'outil (les morceaux, leurs noms et leurs pivots ne changent pas : l'ensemble visuel et les gestes les lisent) :
  1. pièces d'équipement du bas de caisse retirées (étriers de frein) ; pas de pièce de tuning dans le fichier (le jeu les pose à part) ;
  2. chaque morceau reçoit un nombre de triangles voulu (roues, intérieur, optiques, ouvrants…) ; la caisse prend le reste du budget ;
     réduction en deux temps : fusion des faces plates (angle limite 2°), puis réduction par effondrement d'arêtes ;
  3. matériaux : tout est ramené à 3 matériaux, plus deux pour les feux :
       Car_Paint (la peinture : la matière de caisse de la fiche, couleur d'origine ; le jeu la remplace par M_PeintureVoiture),
       Glass (les vitres), Detail (tout le reste : couleurs d'origine cuites dans les sommets, aucune texture),
       Light_Front et Light_Rear (phares blanc chaud, feux rouges : émission, pour les phares la nuit et les feux stop),
       Rampe_Optique (bleu) et Rampe_Optique_Rouge : la barre de police, moitié gauche rouge, moitié droite bleue ;
  4. normales lissées par l'angle (35°) : arêtes nettes, surfaces douces ;
  5. export .glb et fiche de mesures (triangles par morceau, matériaux).
"""
import json
import math
import os
import re
import sys

import bmesh
import bpy
import numpy as np

cfg = json.load(open(sys.argv[sys.argv.index("--") + 1], encoding="utf-8"))
BUDGET = cfg.get("budget", 39000)

# triangles voulus par morceau (le début du nom) ; None : le reste du budget (la caisse)
CIBLES = [
    ("CAISSE_VITRE", 500), ("CAISSE", None), ("PORTE_", 1800), ("CAPOT", 1100), ("COFFRE", 900), ("PARECHOC_", 2400), ("AILERON", 500),
    ("ROUE_", 1300), ("INTERIEUR", 1200), ("VOLANT", 300), ("PHARES", 900), ("FEUX", 900), ("RAMPE", 1000), ("INSCRIPTION_", 500),
    ("ETRIER_", 0), ("KIT_", 1100), ("BAS_DE_CAISSE", 800),
]
MAX_VITRE = 400
MOTS_VITRE = re.compile(r"(glass|window|windshield|vitre|screen)", re.I)


def base(nom):
    return nom.split(".")[0]


def cible_de(nom):
    n = base(nom)
    if n.endswith("_VITRE"):
        return MAX_VITRE
    for debut, c in CIBLES:
        if n.startswith(debut):
            return c
    return 800


def triangles(o):
    return sum(len(p.vertices) - 2 for p in o.data.polygons)


def srgb(c):
    return [(x * 12.92 if x <= 0.0031308 else 1.055 * x ** (1 / 2.4) - 0.055) for x in c[:3]]


def principled(m):
    if m and m.node_tree:
        for n in m.node_tree.nodes:
            if n.type == "BSDF_PRINCIPLED":
                return n
    return None


def couleur_moyenne(m):
    """La couleur d'origine d'une matière (linéaire) : le facteur de couleur × la moyenne de la texture (sur une copie réduite)."""
    p = principled(m)
    if not p:
        return (0.5, 0.5, 0.5)
    ent = p.inputs["Base Color"]
    c = np.array(ent.default_value[:3], dtype=np.float64)
    if ent.links:
        n = ent.links[0].from_node
        while n.type in {"MIX", "MIX_RGB", "MIX_SHADER", "REROUTE", "GAMMA", "BRIGHTCONTRAST", "HUE_SAT"} and n.inputs:
            lien = next((i.links[0].from_node for i in n.inputs if i.links), None)
            if not lien:
                break
            n = lien
        if n.type == "TEX_IMAGE" and n.image and n.image.size[0] > 0:
            img = n.image.copy()
            img.scale(32, 32)
            px = np.empty(32 * 32 * 4, dtype=np.float32)
            img.pixels.foreach_get(px)
            moy = px.reshape(-1, 4)[:, :3].mean(axis=0)
            bpy.data.images.remove(img)
            c = moy.astype(np.float64) * (c if np.all(c < 0.999) else 1.0)
    return tuple(float(x) for x in c)


def a_emission(m):
    p = principled(m)
    if not p:
        return False
    for nom in ("Emission Strength",):
        if nom in p.inputs and p.inputs[nom].default_value > 0.01:
            return True
    return False


def est_vitre(m):
    if not m:
        return False
    p = principled(m)
    if MOTS_VITRE.search(m.name):
        return True
    return bool(p and ("Transmission Weight" in p.inputs and p.inputs["Transmission Weight"].default_value > 0.5))


def refaire_roue(o, segments=40, rayons=7):
    """Roue (12/11 soir) : le pneu ET la jante sont refaits propres ; réduire le pneu ou les rayons d'origine les rend bosselés ou pointus.
    Pneu : profil arrondi tourné autour de l'axe de la roue (≈ 640 triangles) ; jante : bord, moyeu, rayons de chaque côté et disque de frein
    sombre derrière (≈ 600 triangles). Couleur de la jante : la moyenne des couleurs d'origine de la couronne entre le moyeu et le pneu.
    L'axe de la roue est la plus petite dimension de son maillage. Le maillage d'origine de la roue (étriers compris) est remplacé."""
    from mathutils import Vector
    me = o.data
    bm = bmesh.new()
    bm.from_mesh(me)
    pts = [v.co.copy() for v in bm.verts]
    if not pts:
        bm.free()
        return 0
    ext = [max(p[i] for p in pts) - min(p[i] for p in pts) for i in range(3)]
    a = ext.index(min(ext))
    b, c = [i for i in range(3) if i != a]
    cb = (max(p[b] for p in pts) + min(p[b] for p in pts)) / 2
    cc = (max(p[c] for p in pts) + min(p[c] for p in pts)) / 2

    def rayon(co):
        return math.hypot(co[b] - cb, co[c] - cc)
    rmax = max(rayon(p) for p in pts)
    pneu = [f for f in bm.faces if rayon(f.calc_center_median()) >= 0.76 * rmax]
    if len(pneu) < 20:
        bm.free()
        return 0
    coords = [v.co for f in pneu for v in f.verts]
    ya, yb = min(p[a] for p in coords), max(p[a] for p in coords)
    rin = max(0.55 * rmax, min(rayon(p) for p in coords))
    # couleur de la jante : couronne entre le moyeu et le pneu, moyenne pondérée par la surface
    somme, aire = np.zeros(3), 0.0
    cache = {}
    for f in bm.faces:
        r = rayon(f.calc_center_median())
        if 0.25 * rmax <= r < 0.76 * rmax and f.material_index < len(o.material_slots) and o.material_slots[f.material_index].material:
            m = o.material_slots[f.material_index].material
            if m.name not in cache:
                cache[m.name] = np.array(couleur_moyenne(m))
            somme += cache[m.name] * f.calc_area()
            aire += f.calc_area()
    col_jante = tuple(float(x) for x in (somme / aire if aire > 0 else np.array([0.25, 0.25, 0.27])))
    me.materials.clear()
    mats = {}
    for nom, col in (("Pneu_Noir", (0.02, 0.02, 0.02)), ("Jante_Col", col_jante)):
        m = bpy.data.materials.get(nom) or bpy.data.materials.new(nom)
        m.use_nodes = True
        principled(m).inputs["Base Color"].default_value = (*col, 1.0)
        me.materials.append(m)
        mats[nom] = len(me.materials) - 1
    bm.clear()
    w, yc, h = yb - ya, (ya + yb) / 2, rmax - rin
    R = rin

    def V(axe, rr, t):
        co = [0.0, 0.0, 0.0]
        co[a], co[b], co[c] = axe, cb + rr * math.cos(t), cc + rr * math.sin(t)
        return Vector(co)

    def face(verts, index, ref=None, direction=None):
        try:
            f = bm.faces.new(verts)
        except ValueError:
            return None
        f.material_index = index
        f.smooth = True
        f.normal_update()
        if direction is not None:
            sens = f.normal.dot(direction)
        else:
            sens = f.normal.dot(f.calc_center_median() - ref)
        if sens < 0:
            f.normal_flip()
        return f

    def nv(axe, rr, t):
        return bm.verts.new(V(axe, rr, t))

    # pneu : profil arrondi
    profil = [(rin, yc - 0.45 * w), (rin + 0.45 * h, yc - 0.5 * w), (rmax - 0.15 * h, yc - 0.42 * w), (rmax, yc - 0.2 * w),
              (rmax, yc + 0.2 * w), (rmax - 0.15 * h, yc + 0.42 * w), (rin + 0.45 * h, yc + 0.5 * w), (rin, yc + 0.45 * w)]
    anneaux = []
    for k in range(segments):
        t = 2 * math.pi * k / segments
        anneaux.append([nv(y, r, t) for r, y in profil])
    for k in range(segments):
        A, B = anneaux[k], anneaux[(k + 1) % segments]
        t = 2 * math.pi * (k + 0.5) / segments
        for j in range(len(profil) - 1):
            face((A[j], A[j + 1], B[j + 1], B[j]), mats["Pneu_Noir"], ref=V(yc, 0.5 * (rin + rmax), t))
    # jante : le fût sous le pneu, puis de chaque côté le bord, le disque sombre, le moyeu et les rayons
    N = 40
    for k in range(N):
        t0, t1 = 2 * math.pi * k / N, 2 * math.pi * (k + 1) / N
        face((nv(yc - 0.4 * w, R * 0.99, t0), nv(yc + 0.4 * w, R * 0.99, t0), nv(yc + 0.4 * w, R * 0.99, t1), nv(yc - 0.4 * w, R * 0.99, t1)),
             mats["Jante_Col"], ref=V(yc, 0.0, 0.0))
    for s_ in (-1, 1):
        sens = Vector((0.0, 0.0, 0.0))
        sens[a] = float(s_)
        yb_ = yc + s_ * 0.40 * w
        yd = yc + s_ * 0.18 * w
        for k in range(N):
            t0, t1 = 2 * math.pi * k / N, 2 * math.pi * (k + 1) / N
            face((nv(yb_, R * 0.86, t0), nv(yb_, R * 0.99, t0), nv(yb_, R * 0.99, t1), nv(yb_, R * 0.86, t1)), mats["Jante_Col"], direction=sens)
            face((nv(yd, 0.0, 0.0), nv(yd, R * 0.86, t0), nv(yd, R * 0.86, t1)), mats["Pneu_Noir"], direction=sens)
        yh = yc + s_ * 0.34 * w
        for k in range(16):
            t0, t1 = 2 * math.pi * k / 16, 2 * math.pi * (k + 1) / 16
            face((nv(yh, 0.0, 0.0), nv(yh, R * 0.2, t0), nv(yh, R * 0.2, t1)), mats["Jante_Col"], direction=sens)
            face((nv(yh, R * 0.2, t0), nv(yc + s_ * 0.2 * w, R * 0.2, t0), nv(yc + s_ * 0.2 * w, R * 0.2, t1), nv(yh, R * 0.2, t1)),
                 mats["Jante_Col"], ref=V(yc, 0.0, 0.0))
        y0, y1 = yc + s_ * 0.20 * w, yc + s_ * 0.33 * w
        for k in range(rayons):
            t = 2 * math.pi * k / rayons
            som = []
            for (r, demi) in ((R * 0.18, 0.09 * R), (R * 0.90, 0.055 * R)):
                for y in (y0, y1):
                    for cote in (-1, 1):
                        som.append(nv(y, r, t + cote * demi / max(r, 1e-6)))
            # som : r0y0-, r0y0+, r0y1-, r0y1+, r1y0-, r1y0+, r1y1-, r1y1+
            centre = V(0.5 * (y0 + y1), R * 0.54, t)
            for q in ((2, 3, 7, 6), (0, 1, 5, 4), (0, 2, 6, 4), (1, 3, 7, 5), (4, 5, 7, 6)):
                face(tuple(som[i] for i in q), mats["Jante_Col"], ref=centre)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.00005)
    bm.to_mesh(me)
    bm.free()
    me.update()
    return 1


def preparer(o):
    """Sommets confondus fusionnés (le glTF coupe les sommets à chaque arête vive et à chaque couture d'UV : la réduction ne pouvait
    pas traverser ces coupures et froissait la tôle) ; UV retirées (la peinture est unie, le détail est en couleurs de sommets)."""
    me = o.data
    while me.uv_layers:
        me.uv_layers.remove(me.uv_layers[0])
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.0003)
    bm.to_mesh(me)
    bm.free()
    me.update()


def effondrer(o, cible):
    preparer(o)
    cur = triangles(o)
    if cible <= 0:
        return 0
    if cur <= cible:
        return cur
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    # 1. faces plates fusionnées
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.dissolve_limited(angle_limit=math.radians(2.0), delimit={"MATERIAL"})
    bpy.ops.mesh.quads_convert_to_tris(quad_method="BEAUTY", ngon_method="BEAUTY")
    bpy.ops.object.mode_set(mode="OBJECT")
    cur = triangles(o)
    if cur <= cible:
        return cur
    # 2. effondrement d'arêtes
    for _ in range(5):   # l'effondrement s'arrête avant le but sur un maillage ouvert : on recommence jusqu'à 3 % près
        mod = o.modifiers.new("Reduire", "DECIMATE")
        mod.decimate_type = "COLLAPSE"
        mod.ratio = max(0.01, min(0.99, cible / cur))
        mod.use_collapse_triangulate = True
        mod.use_symmetry = False
        bpy.ops.object.modifier_apply(modifier=mod.name)
        cur = triangles(o)
        if cur <= cible * 1.03:
            break
    if cur > cible * 1.25 and cible <= 1500:
        # pièces cachées en morceaux détachés (intérieur, volant) : refaites en blocs (remaillage par voxels) puis réduites
        dim = max(o.dimensions)
        rm = o.modifiers.new("Blocs", "REMESH")
        rm.mode = "VOXEL"
        rm.voxel_size = max(dim / 40.0, 0.004)
        bpy.ops.object.modifier_apply(modifier=rm.name)
        cur = triangles(o)
        for _ in range(4):
            if cur <= cible * 1.03:
                break
            mod = o.modifiers.new("Reduire", "DECIMATE")
            mod.decimate_type = "COLLAPSE"
            mod.ratio = max(0.01, min(0.99, cible / cur))
            mod.use_collapse_triangulate = True
            bpy.ops.object.modifier_apply(modifier=mod.name)
            cur = triangles(o)
    return cur


def effondrer_sauf(o, cible, matiere_exclue):
    """Réduit l'objet sans toucher aux faces de la matière exclue (le pneu refait) : sépare, réduit le reste, recolle."""
    me = o.data
    idx = [i for i, s in enumerate(o.material_slots) if s.material and s.material.name == matiere_exclue]
    if not idx:
        return effondrer(o, cible)
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="DESELECT")
    o.active_material_index = idx[0]
    bpy.ops.object.material_slot_select()
    bpy.ops.mesh.separate(type="SELECTED")
    bpy.ops.object.mode_set(mode="OBJECT")
    morceaux = [x for x in bpy.context.selected_objects if x != o]
    effondrer(o, cible)
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    for x in morceaux:
        x.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.join()
    return triangles(o)


def main():
    fiche = json.load(open(cfg["fiche"], encoding="utf-8"))
    caisse = {c.replace(".", "_") for c in fiche.get("matieres_caisse", [])} | set(fiche.get("matieres_caisse", []))
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=cfg["entree"])
    objs = [o for o in bpy.data.objects if o.type == "MESH"]
    avant = {base(o.name): triangles(o) for o in objs}
    for o in objs:
        if o.data.has_custom_normals:
            with bpy.context.temp_override(object=o, active_object=o, selected_objects=[o]):
                bpy.ops.mesh.customdata_custom_splitnormals_clear()
        if o.data.users > 1:
            o.data = o.data.copy()

    # 1 et 2. cibles de triangles
    fixes = 0
    for o in objs:
        c = cible_de(o.name)
        if c is not None:
            fixes += min(c, avant[base(o.name)])   # une roue refaite : ≈ 1 300 triangles
    reste = max(4000, BUDGET - fixes)
    apres = {}
    for o in list(objs):
        c = cible_de(o.name)
        if c == 0:
            bpy.data.objects.remove(o, do_unlink=True)
            continue
        if base(o.name).startswith("ROUE_"):
            # roue entière refaite propre (pneu 640 + jante ≈ 600 triangles) : aucune réduction de l'original
            if not refaire_roue(o):
                apres[base(o.name)] = effondrer(o, c)
            else:
                apres[base(o.name)] = triangles(o)
            continue
        apres[base(o.name)] = effondrer(o, reste if c is None else c)
    objs = [o for o in bpy.data.objects if o.type == "MESH"]

    # 3. matériaux : 3 + 1, couleurs d'origine cuites dans les sommets
    def matiere(nom, couleur=None, rugosite=0.5, metal=0.0, sommets=False, emission=0.0, alpha=1.0):
        m = bpy.data.materials.new(nom)
        m.use_nodes = True
        p = principled(m)
        p.inputs["Roughness"].default_value = rugosite
        p.inputs["Metallic"].default_value = metal
        if couleur:
            p.inputs["Base Color"].default_value = (*couleur, 1.0)
        if sommets:
            col = m.node_tree.nodes.new("ShaderNodeVertexColor")
            col.layer_name = "Color"
            m.node_tree.links.new(col.outputs["Color"], p.inputs["Base Color"])
            if emission:
                m.node_tree.links.new(col.outputs["Color"], p.inputs["Emission Color"])
                p.inputs["Emission Strength"].default_value = emission
        if alpha < 1.0:
            p.inputs["Alpha"].default_value = alpha
        return m
    M_PEINTURE = matiere("Car_Paint", (0.55, 0.02, 0.02), rugosite=0.25, metal=0.2)
    p = principled(M_PEINTURE)
    if "Coat Weight" in p.inputs:
        p.inputs["Coat Weight"].default_value = 1.0
        p.inputs["Coat Roughness"].default_value = 0.04
    M_VITRE = matiere("Glass", (0.02, 0.025, 0.03), rugosite=0.05, alpha=0.8)
    M_VITRE.surface_render_method = "BLENDED"
    M_DETAIL = matiere("Detail", rugosite=0.5, sommets=True)
    M_LUMIERE = matiere("Light_Front", (0.95, 0.9, 0.75), rugosite=0.3)
    principled(M_LUMIERE).inputs["Emission Color"].default_value = (0.95, 0.9, 0.75, 1.0)
    principled(M_LUMIERE).inputs["Emission Strength"].default_value = 3.0
    M_RAMPE_B = matiere("Rampe_Optique", (0.04, 0.2, 1.0), rugosite=0.2)
    principled(M_RAMPE_B).inputs["Emission Color"].default_value = (0.04, 0.2, 1.0, 1.0)
    principled(M_RAMPE_B).inputs["Emission Strength"].default_value = 2.0
    M_RAMPE_R = matiere("Rampe_Optique_Rouge", (1.0, 0.03, 0.03), rugosite=0.2)
    principled(M_RAMPE_R).inputs["Emission Color"].default_value = (1.0, 0.03, 0.03, 1.0)
    principled(M_RAMPE_R).inputs["Emission Strength"].default_value = 2.0
    M_FEU_AR = matiere("Light_Rear", (0.75, 0.03, 0.02), rugosite=0.3)
    principled(M_FEU_AR).inputs["Emission Color"].default_value = (0.75, 0.03, 0.02, 1.0)
    principled(M_FEU_AR).inputs["Emission Strength"].default_value = 3.0
    for o in objs:
        me = o.data
        originales = [s.material for s in o.material_slots]
        feux = base(o.name).startswith(("PHARES", "FEUX"))
        couleurs = {}
        classes = []
        for i, m in enumerate(originales):
            if base(o.name).endswith("_VITRE") or est_vitre(m):
                classes.append("vitre")
            elif m and "Rampe_Optique" in m.name:
                classes.append("rampe")   # la barre de police : moitié gauche rouge, moitié droite bleue (par polygone, plus bas)
            elif m and (m.name in caisse or m.name.replace(".", "_") in caisse) and not feux:
                classes.append("peinture")
            elif base(o.name).startswith(("CAISSE", "PORTE_", "CAPOT", "COFFRE", "AILERON")) and not (m and re.search(r"(tire|tyre|rubber|rim|chrome|light|lamp|mirror)", m.name, re.I)):
                # tôles : le joint noir entre deux panneaux n'est pas une pièce à part (il ressortait en traits noirs) ; pas de matière de caisse trouvée : peinture
                classes.append("peinture")
            elif feux:
                classes.append("lumiere")
            else:
                classes.append("detail")
            couleurs[i] = couleur_moyenne(m) if m else (0.2, 0.2, 0.2)
            if classes[-1] == "lumiere":
                # optiques : couleur de service, pas la moyenne d'une texture (rouge à l'arrière, blanc chaud à l'avant)
                couleurs[i] = (0.75, 0.03, 0.02) if base(o.name).startswith("FEUX") else (0.95, 0.9, 0.75)
        cols = me.color_attributes.new("Color", "FLOAT_COLOR", "CORNER") if "Color" not in me.color_attributes else me.color_attributes["Color"]
        donnees = np.zeros(len(me.loops) * 4, dtype=np.float32)
        donnees[3::4] = 1.0
        ordre = ["peinture", "vitre", "detail", "lumiere", "rampe_b", "rampe_r"]
        index_poly = np.zeros(len(me.polygons), dtype=np.int32)
        for pol in me.polygons:
            k = classes[pol.material_index] if pol.material_index < len(classes) else "detail"
            if k == "rampe":
                k = "rampe_r" if (o.matrix_world @ pol.center).y > 0 else "rampe_b"   # gauche (+Y) rouge, droite bleue
            index_poly[pol.index] = ordre.index(k)
            c = couleurs.get(pol.material_index, (0.2, 0.2, 0.2))
            for li in pol.loop_indices:
                donnees[li * 4:li * 4 + 3] = c
        cols.data.foreach_set("color", donnees)
        utilisees = sorted(set(index_poly.tolist()))
        me.materials.clear()
        for k in utilisees:
            me.materials.append({0: M_PEINTURE, 1: M_VITRE, 2: M_DETAIL, 3: (M_FEU_AR if base(o.name).startswith("FEUX") else M_LUMIERE),
                                 4: M_RAMPE_B, 5: M_RAMPE_R}[k])
        nouveaux = np.array([utilisees.index(k) for k in index_poly], dtype=np.int32)
        me.polygons.foreach_set("material_index", nouveaux)
        me.update()
    # 4. faces dans le même sens (la réduction en retournait : taches noires dans le jeu, essai du 12/11 au soir) puis normales lissées par l'angle
    from mathutils import Vector
    tous = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    centre_voiture = sum(tous, Vector()) / max(1, len(tous))
    retournes = []
    for o in objs:
        bm = bmesh.new()
        bm.from_mesh(o.data)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        # une tôle ouverte (capot, porte, pare-chocs) n'a pas de dedans : le recalcul peut la retourner d'un bloc (capot de la Volute Vrille
        # invisible de l'extérieur, essai en jeu du 12/11) ; on la remet face au dehors, d'après la direction qui s'éloigne du centre de la voiture
        if not base(o.name).startswith(("ROUE_", "INTERIEUR", "VOLANT")):
            mw = o.matrix_world
            somme = 0.0
            for f in bm.faces:
                n = (mw.to_3x3() @ f.normal).normalized()
                somme += n.dot((mw @ f.calc_center_median()) - centre_voiture) * f.calc_area()
            if somme < 0:
                for f in bm.faces:
                    f.normal_flip()
                retournes.append(base(o.name))
        bm.to_mesh(o.data)
        bm.free()
        o.data.update()
    if retournes:
        print("RETOURNES", retournes, flush=True)
    # 4b. (30/11, Kestrane Verdict : trou dans l'aile arrière gauche, tôle gauche à 45 % à l'envers) le recalcul suit les arêtes de proche
    # en proche ; une caisse réduite pliée sur elle-même (arêtes à 3 faces ou plus, plis) garde des plaques à l'envers que le vote du morceau
    # entier ne voit pas. Face par face : un rayon tiré du côté de sa normale et un tiré de l'autre côté, contre toute la voiture ; si seul
    # l'envers voit le dehors, la face est retournée (une face vue des deux côtés ou d'aucun ne change pas)
    from mathutils.bvhtree import BVHTree
    sommets, polys = [], []
    for o in objs:
        mw = o.matrix_world
        b = len(sommets)
        sommets += [mw @ v.co for v in o.data.vertices]
        polys += [[b + i for i in p.vertices] for p in o.data.polygons]
    arbre = BVHTree.FromPolygons(sommets, polys)
    vus_du_dehors = []
    for o in objs:
        if base(o.name).startswith(("ROUE_", "INTERIEUR", "VOLANT")):
            continue
        mw = o.matrix_world
        m3 = mw.to_3x3()
        bm = bmesh.new()
        bm.from_mesh(o.data)
        nb = 0
        for f in bm.faces:
            n = (m3 @ f.normal).normalized()
            c = mw @ f.calc_center_median()
            devant = arbre.ray_cast(c + n * 0.002, n, 20.0)[0] is None
            derriere = arbre.ray_cast(c - n * 0.002, -n, 20.0)[0] is None
            if derriere and not devant:
                f.normal_flip()
                nb += 1
        if nb:
            vus_du_dehors.append(f"{base(o.name)}:{nb}")
            bm.to_mesh(o.data)
            o.data.update()
        bm.free()
    if vus_du_dehors:
        print("RETOURNEES_FACE_PAR_FACE", vus_du_dehors, flush=True)
    # normales lissées par l'angle
    for o in objs:
        bpy.ops.object.select_all(action="DESELECT")
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.shade_smooth_by_angle(angle=math.radians(cfg.get("angle_lissage", 35)))
        # voitures témoins (30/11, « textures pas assez fines » : facettes) : normales pondérées par l'aire, arêtes vives gardées
        # (au-delà de l'angle de lissage) ; appliqué à l'export (export_apply) ; jamais un lissage total (ombres en vagues)
        if cfg.get("normales_ponderees"):
            mod = o.modifiers.new("NormalesPonderees", "WEIGHTED_NORMAL")
            mod.mode = "FACE_AREA"
            mod.weight = 50
            mod.keep_sharp = True

    # 5. export et fiche
    os.makedirs(os.path.dirname(cfg["sortie"]), exist_ok=True)
    bpy.ops.export_scene.gltf(filepath=cfg["sortie"], export_format="GLB", export_apply=True, export_yup=True)
    total = sum(triangles(o) for o in objs)
    mats = sorted({s.material.name for o in objs for s in o.material_slots if s.material})
    rapport = {"entree": cfg["entree"], "triangles_avant": sum(avant.values()), "triangles_apres": total, "matieres": mats,
               "morceaux_avant": avant, "morceaux_apres": {base(o.name): triangles(o) for o in objs},
               "taille_mo": round(os.path.getsize(cfg["sortie"]) / 1e6, 2)}
    json.dump(rapport, open(os.path.splitext(cfg["sortie"])[0] + "_mesures.json", "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    # fiche légère pour l'import dans Unreal (importer_voitures.py, TC1_PROPRES) : mêmes morceaux, sans les étriers, peinture = Car_Paint
    leger = dict(fiche)
    leger["morceaux"] = {k: v for k, v in fiche["morceaux"].items() if not k.startswith("ETRIER_") and k in rapport["morceaux_apres"]}
    leger["parents"] = {k: v for k, v in fiche.get("parents", {}).items() if k in leger["morceaux"]}
    leger["matieres_caisse"] = ["Car_Paint"]
    leger["triangles"] = total
    leger["nb_matieres"] = len(mats)
    leger["matieres"] = mats
    leger["leger"] = True
    dossier = os.path.dirname(cfg["sortie"])
    json.dump(leger, open(os.path.join(dossier, base(os.path.basename(cfg["sortie"])) + ".json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    # le même pour Unreal, chaque morceau ramené à l'origine (sommets dans le repère de son pivot), comme nettoyer.py : Unreal cuit la
    # position du nœud dans le maillage et l'ensemble visuel ajoute le pivot de la fiche (pivot_m) ; une copie du .glb ci-dessus doublait
    # les décalages (roues, portières et aileron à côté de la voiture : essai du créateur du 12/11 au soir)
    for o in objs:
        if o.parent is None:
            o.location = (0.0, 0.0, 0.0)
    bpy.ops.export_scene.gltf(filepath=os.path.join(dossier, base(os.path.basename(cfg["sortie"])) + "_UE.glb"), export_format="GLB",
                              export_apply=True, export_yup=True)
    print(f"ALLEGE {base(os.path.basename(cfg['sortie']))} : {rapport['triangles_avant']} -> {total} triangles, matieres {mats}, {rapport['taille_mo']} Mo", flush=True)


main()
