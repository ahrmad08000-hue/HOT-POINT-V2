# -*- coding: utf-8 -*-
"""Chaîne « fidèle » d'une voiture (fiche TC1, 02/12 ; règles du chef du 30/11, STYLE.md §10) : la forme d'origine, sans réduction.

  blender -b --factory-startup --python Tools/voitures_3d/blender/fidele.py -- <config.json>

config.json : {"entree": ".../propres/<Nom>/<Nom>.glb", "fiche": ".../propres/<Nom>/<Nom>.json", "sortie": ".../fideles/<Nom>/<Nom>.glb"}

Ce que fait l'outil (morceaux, noms et pivots inchangés : l'ensemble visuel DA_<Nom> et les gestes les lisent) :
  1. aucune réduction, aucune soudure (les points du fichier propre sont déjà au même endroit) ; les étriers sont gardés ;
  2. sens des faces, face par face, d'après ce que l'œil voit (384 directions, un rayon tous les 6 mm) ; faces jamais vues : sens
     de leurs voisines vues, de proche en proche ; sinon 16 rayons dans la demi-sphère de chaque côté ; seul le dos
     voit le dehors : la face est retournée ; les deux côtés le voient : une jumelle retournée est ajoutée (tôle simple vue des deux côtés) ;
     les vitres (matière deux faces dans Unreal) ne sont pas touchées ;
  3. normales d'origine gardées, remises dans le sens de la face (aucune facette) ;
  4. matières, aucune texture : Car_Paint (matières de caisse de la fiche), Detail (couleur moyenne de chaque matière cuite dans les
     sommets), Glass, Light_Front / Light_Rear (les verres qui éclairent), Rampe_Optique / Rampe_Optique_Rouge, inscriptions en noir ;
  5. export .glb (à leur place), _UE.glb (chaque morceau ramené à l'origine, comme nettoyer.py), fiche .json et _mesures.json.
"""
import json
import math
import os
import re
import sys
import time

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

cfg = json.load(open(sys.argv[sys.argv.index("--") + 1], encoding="utf-8"))
NB_RAYONS = cfg.get("rayons", 16)
MOTS_VITRE = re.compile(r"(glass|window|windshield|vitre|screen)", re.I)
MOTS_LUMIERE = re.compile(r"(light|lamp|glow)", re.I)
NOIR_INSCRIPTION = (0.012, 0.012, 0.015)


def base(nom):
    return nom.split(".")[0]


def principled(m):
    if m and m.node_tree:
        for n in m.node_tree.nodes:
            if n.type == "BSDF_PRINCIPLED":
                return n
    return None


def couleur_moyenne(m):
    """La couleur d'origine d'une matière (linéaire) : le facteur de couleur × la moyenne de sa texture (copie réduite à 32 px)."""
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


def est_vitre(m):
    if not m:
        return False
    p = principled(m)
    if MOTS_VITRE.search(m.name):
        return True
    return bool(p and "Transmission Weight" in p.inputs and p.inputs["Transmission Weight"].default_value > 0.5)


def eclaire(m):
    """Une matière d'optique qui éclaire (nom « Light… » ou émission non nulle)."""
    if not m:
        return False
    p = principled(m)
    emet = bool(p and "Emission Strength" in p.inputs and p.inputs["Emission Strength"].default_value > 0.01
                and (p.inputs["Emission Color"].links or max(p.inputs["Emission Color"].default_value[:3]) > 0.01))
    return emet or bool(MOTS_LUMIERE.search(m.name))


def directions(n):
    """NB_RAYONS directions dans la demi-sphère autour de n : la normale, puis des anneaux à 35°, 60° et 80°."""
    t = n.orthogonal().normalized()
    b = n.cross(t).normalized()
    out = [n.copy()]
    anneaux = [(35, 5), (60, 5), (80, NB_RAYONS - 11)]
    for ang, k in anneaux:
        a = math.radians(ang)
        for i in range(max(k, 0)):
            phi = 2 * math.pi * (i + 0.5 * (ang == 60)) / max(k, 1)
            out.append((n * math.cos(a) + (t * math.cos(phi) + b * math.sin(phi)) * math.sin(a)).normalized())
    return out


def matiere(nom, couleur=None, rugosite=0.5, metal=0.0, sommets=False, emission=None):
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
        p.inputs["Emission Color"].default_value = (*emission[0], 1.0)
        p.inputs["Emission Strength"].default_value = emission[1]
    return m


SIMPL = cfg.get("simplifier")   # demande du créateur du 03/12 (fiche TC1) : retirer des détails, couleurs simplifiées
GARDER_PETITS = ("ROUE", "ETRIER", "PHARES", "FEUX", "RAMPE", "INSCRIPTION")


def palette(c, nom_mat):
    """3 tons pour la matière Detail (clarté linéaire) : noir, anthracite, gris métal ; les matières « neutres » toujours noires."""
    if any(n in (nom_mat or "") for n in SIMPL.get("noir", [])):
        return (0.010, 0.010, 0.011)
    lum = 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]
    if lum < 0.02:
        return (0.010, 0.010, 0.011)
    if lum < 0.12 or SIMPL.get("deux_tons"):   # 2e simplification (03/12, 21 h) : plus de gris métal
        return (0.035, 0.036, 0.040)
    return (0.20, 0.20, 0.21)


def retirer_details(objs, caisse=frozenset()):
    """Retire les pièces détachées (îlots) : verre de moins de verre_max_cm2 (insignes « R » rangés avec les vitres) ; ailleurs, moins de
    ilot_min_cm2 (vis, ergots), sauf roues, étriers, optiques, rampe, inscriptions. Renvoie {morceau: nb d'îlots retirés} et les morceaux vidés."""
    import bmesh
    retires, vides = {}, []
    # 04/12 (toutes les voitures, Kestrane_Cordon : 4 arêtes ouvertes sur le coffre) : un îlot soudé à une AUTRE pièce (points confondus
    # en coordonnées du monde, 0,1 mm) en est le prolongement, pas un détail : il reste
    monde = {}
    for o in objs:
        mw = o.matrix_world
        for v in o.data.vertices:
            w = mw @ v.co
            monde.setdefault((round(w.x * 1e4), round(w.y * 1e4), round(w.z * 1e4)), set()).add(o.name)
    for o in objs:
        nom = base(o.name)
        vitre = nom.endswith("_VITRE")
        seuil = SIMPL.get("verre_max_cm2", 15) if vitre else (0 if nom.startswith(GARDER_PETITS) else SIMPL.get("ilot_min_cm2", 3))
        if seuil <= 0:
            continue
        bm = bmesh.new()
        bm.from_mesh(o.data)
        bm.faces.ensure_lookup_table()
        cle = [(round(v.co.x * 1e4), round(v.co.y * 1e4), round(v.co.z * 1e4)) for v in bm.verts]
        par = {}

        def f(x):
            while par.setdefault(x, x) != x:
                par[x] = par[par[x]]
                x = par[x]
            return x
        for fa in bm.faces:
            ks = [cle[v.index] for v in fa.verts]
            for k in ks[1:]:
                a, b = f(ks[0]), f(k)
                if a != b:
                    par[a] = b
        aire, membres, peint = {}, {}, {}
        mats_o = [s_.material for s_ in o.material_slots]
        est_p = [bool(m and (m.name in caisse or m.name.replace(".", "_") in caisse)) for m in mats_o]
        s = o.matrix_world.to_scale()
        echelle = abs(s.x * s.y * s.z) ** (2 / 3)
        for fa in bm.faces:
            r = f(cle[fa.verts[0].index])
            aire[r] = aire.get(r, 0.0) + fa.calc_area() * echelle
            membres.setdefault(r, []).append(fa)
            if fa.material_index < len(est_p) and est_p[fa.material_index]:
                peint[r] = True
        # v4 (03/12) : une pièce sans peinture (insigne, catadioptre, garniture) part jusqu'à ilot_non_peint_cm2 ; une pièce peinte, ilot_min_cm2
        seuil_np = seuil if vitre else max(seuil, SIMPL.get("ilot_non_peint_cm2", 0))
        mw = o.matrix_world
        soude = set()
        for fa in bm.faces:
            for v in fa.verts:
                w = mw @ v.co
                if len(monde.get((round(w.x * 1e4), round(w.y * 1e4), round(w.z * 1e4)), ())) > 1:
                    soude.add(f(cle[fa.verts[0].index]))
                    break
        a_retirer = [r for r in aire if aire[r] * 1e4 < (seuil if peint.get(r) else seuil_np) and r not in soude]
        if a_retirer:
            bmesh.ops.delete(bm, geom=[fa for r in a_retirer for fa in membres[r]], context="FACES")
            bm.to_mesh(o.data)
            retires[nom] = len(a_retirer)
            if not o.data.polygons:
                vides.append(o)
        bm.free()
    for o in vides:
        bpy.data.objects.remove(o)
    return retires, len(vides)


def tendre_tole(objs, caisse):
    """3e simplification (créateur, 03/12, 22 h 10 : « un peu modifiée, comme dans ROB RUN ») : lissage de Taubin (λ, μ, passes de la
    config) des seuls points de peinture. Fixes : bord d'un morceau, point touchant une autre matière, arête vive (> vive_deg, sens des faces
    ignoré : il n'est pas encore décidé ici), arête à 3 faces et plus. Les points au même endroit (0,01 mm) bougent ensemble : aucune fente.
    Renvoie {morceau: (points bougés, déplacement max en mm)}."""
    lam, mu, passes = SIMPL.get("taubin", [0.5, -0.53, 30])
    cos_vive = math.cos(math.radians(SIMPL.get("vive_deg", 50)))
    res = {}

    def cles_monde(o):
        mw = o.matrix_world
        return {(round(w.x * 1e5), round(w.y * 1e5), round(w.z * 1e5)) for w in (mw @ v.co for v in o.data.vertices)}
    # un point posé sur une autre pièce (pare-chocs contre caisse, grille dans le pare-chocs) reste fixe : sinon l'arête de l'autre s'ouvre
    vus, partages = set(), set()
    for o in objs:
        c_ = cles_monde(o)
        partages |= vus & c_
        vus |= c_
    for o in objs:
        me = o.data
        mw = o.matrix_world
        mats = [s.material for s in o.material_slots]
        peint = [bool(m and (m.name in caisse or m.name.replace(".", "_") in caisse)) for m in mats]
        nv = len(me.vertices)
        co = np.empty(nv * 3, dtype=np.float64)
        me.vertices.foreach_get("co", co)
        co = co.reshape(-1, 3)
        # tout en coordonnées du monde, arrondies comme controler.py (deux copies d'un point s'arrondissent pareil)
        M4 = np.array(mw, dtype=np.float64)
        co_local = co.copy()
        co = co @ M4[:3, :3].T + M4[:3, 3]
        cles = {}
        kv = np.array([cles.setdefault((round(x * 1e5), round(y * 1e5), round(z * 1e5)), len(cles)) for x, y, z in co], dtype=np.int64)
        nk = len(cles)
        fixe = np.zeros(nk, dtype=bool)
        for c_, i in cles.items():
            if c_ in partages:
                fixe[i] = True
        dans_peinture = np.zeros(nk, dtype=bool)
        aretes = {}
        deja = set()   # une face en double (mêmes points) compte une fois, comme dans controler.py : son bord reste un bord
        for p in me.polygons:
            est_p = p.material_index < len(peint) and peint[p.material_index]
            ks = [int(kv[v]) for v in p.vertices]
            if frozenset(ks) in deja:
                continue
            deja.add(frozenset(ks))
            if est_p:
                dans_peinture[ks] = True
            else:
                fixe[ks] = True
            n = p.normal
            for i in range(len(ks)):
                a, b = ks[i], ks[(i + 1) % len(ks)]
                if a != b:
                    aretes.setdefault((min(a, b), max(a, b)), []).append((est_p, n))
        voisins = []
        for (a, b), liste in aretes.items():
            if len(liste) != 2 or abs(liste[0][1].dot(liste[1][1])) < cos_vive:
                fixe[[a, b]] = True
            if all(e for e, _ in liste):
                voisins.append((a, b))
        libre = dans_peinture & ~fixe
        if not voisins or not libre.any():
            continue
        P = np.zeros((nk, 3))
        np.add.at(P, kv, co)
        P /= np.bincount(kv, minlength=nk)[:, None]
        depart = P.copy()
        A = np.array(voisins, dtype=np.int64)
        deg = np.bincount(A.ravel(), minlength=nk).astype(np.float64)
        deg[deg == 0] = 1
        # « un peu modifiée » : chaque point reste à max_mm au plus de sa place (bosses de quelques millimètres retirées, pas la forme) ;
        # la borne est tenue à chaque pas, pour que les voisins s'accordent avec elle
        lim = SIMPL.get("max_mm", 8) / 1000.0
        for _ in range(passes):
            for f in (lam, mu):
                S = np.zeros_like(P)
                np.add.at(S, A[:, 0], P[A[:, 1]])
                np.add.at(S, A[:, 1], P[A[:, 0]])
                L = S / deg[:, None] - P
                P[libre] += f * L[libre]
                dv = P - depart
                n_ = np.linalg.norm(dv, axis=1)
                trop = n_ > lim
                P[trop] = depart[trop] + dv[trop] * (lim / n_[trop])[:, None]
        bouge = libre[kv]
        co_local[bouge] = (P[kv[bouge]] - M4[:3, 3]) @ np.linalg.inv(M4[:3, :3]).T   # seuls les points bougés sont réécrits
        me.vertices.foreach_set("co", co_local.ravel())
        me.update()
        d = np.linalg.norm((P - depart)[libre], axis=1)
        res[base(o.name)] = (int(libre.sum()), round(float(d.mean()) * 1000, 1), round(float(d.max()) * 1000, 1), int(trop.sum()))
    return res


def main():
    t0 = time.time()
    fiche = json.load(open(cfg["fiche"], encoding="utf-8"))
    caisse = set(fiche.get("matieres_caisse", [])) | {c.replace(".", "_") for c in fiche.get("matieres_caisse", [])}
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=cfg["entree"])
    objs = sorted([o for o in bpy.data.objects if o.type == "MESH"], key=lambda o: o.name)
    # 06/12 (Volute_Rebond, Embrun_Frisson, Kestrane_Alibi, Violane_Tremolo, Volute_Boucle) : sur un kit (KIT_X), la peinture est souvent
    # une copie que Blender a suffixée (« MI_S2000_CarPaint.001 ») et que la liste matieres_caisse de la fiche n'a pas ; classée
    # « détail », elle sortait noire et la caisse colorée transparaissait en dents de scie là où kit et caisse se croisent (déjà dans
    # l'original). Règle exacte : sur un KIT_ (hors vitre), une matière dont le nom sans « .NNN » est celui d'une peinture de la caisse
    # est la peinture du jeu. (La règle du 04/12, « plus grande matière claire du kit », ne trouvait rien : la plus grande est le carbone.)
    if SIMPL and SIMPL.get("kit_peint"):
        sans_suffixe = lambda n: re.sub(r"[._]\d{3}$", "", n)
        bases_caisse = {sans_suffixe(c) for c in fiche.get("matieres_caisse", [])}
        kits = set()
        for o in objs:
            if not base(o.name).startswith("KIT_") or base(o.name).endswith("_VITRE"):
                continue
            for slot in o.material_slots:
                if slot.material and slot.material.name not in caisse and sans_suffixe(slot.material.name) in bases_caisse:
                    kits.add(slot.material.name)
        caisse |= kits | {k.replace(".", "_") for k in kits}
        print("KIT_PEINT", sorted(kits), flush=True)
    for o in objs:
        if o.data.users > 1:
            o.data = o.data.copy()
    simplification = {}
    if SIMPL:
        noms_avant = {base(o.name) for o in objs}
        retires, _ = retirer_details(objs, caisse)
        objs = sorted([o for o in bpy.data.objects if o.type == "MESH"], key=lambda o: o.name)
        vides = sorted(noms_avant - {base(o.name) for o in objs})
        simplification = {"ilots_retires": retires, "morceaux_vides": vides}
        if SIMPL.get("taubin"):
            simplification["tole_tendue"] = tendre_tole(objs, caisse)
        # v4 (03/12) : réduction des seules pièces cachées et noires (habitacle, volant) : c'est là qu'est le poids, et un trou ne s'y voit pas
        reduits = {}
        # points posés sur une autre pièce (jonctions habitacle / caisse, portes) : protégés de la réduction, sinon l'arête voisine s'ouvre
        vus_, partages_ = set(), set()
        for o in objs:
            mw_ = o.matrix_world
            c_ = {(round(w.x * 1e4), round(w.y * 1e4), round(w.z * 1e4)) for w in (mw_ @ v.co for v in o.data.vertices)}   # 0,1 mm : large
            partages_ |= vus_ & c_
            vus_ |= c_
        for o in objs:
            r_ = SIMPL.get("reduire", {}).get(base(o.name))
            if r_:
                avant = len(o.data.polygons)
                mw_ = o.matrix_world
                gr = o.vertex_groups.new(name="reduire")
                libres = [v.index for v in o.data.vertices
                          if (round((mw_ @ v.co).x * 1e4), round((mw_ @ v.co).y * 1e4), round((mw_ @ v.co).z * 1e4)) not in partages_]
                gr.add(libres, 1.0, "REPLACE")
                d = o.modifiers.new("reduire", "DECIMATE")
                d.ratio = r_
                d.vertex_group = gr.name
                d.vertex_group_factor = 1000.0
                bpy.context.view_layer.objects.active = o
                bpy.ops.object.modifier_apply(modifier=d.name)
                reduits[base(o.name)] = (avant, len(o.data.polygons))
        if reduits:
            simplification["reduits"] = reduits
        print("SIMPLIFIER", simplification, flush=True)
    for o in objs:
        if o.data.users > 1:
            o.data = o.data.copy()
    bpy.context.view_layer.update()

    # l'arbre des rayons : toute la voiture sans les vitres (on voit à travers), en coordonnées du monde
    vitre_obj = {o.name: base(o.name).endswith("_VITRE") for o in objs}
    # 10/12 (Volute_Rebond, Embrun_Frisson) : le jeu montre soit le morceau d'origine X, soit KIT_X, jamais les deux. Regardés
    # ensemble, le kit cachait l'original : ses faces n'étaient vues que par derrière, à travers les fentes, et la chaîne les
    # retournait (pare-chocs troués en jeu). Chaque configuration du jeu a donc son arbre de rayons et ses regards.
    noms_objs = {base(o.name) for o in objs}
    remplaces = {n[4:] for n in noms_objs if n.startswith("KIT_") and not n.endswith("_VITRE")}
    caches = [set()]
    if remplaces:
        caches = [{o.name for o in objs if base(o.name).startswith("KIT_")},
                  {o.name for o in objs if not base(o.name).startswith("KIT_") and base(o.name).removesuffix("_VITRE") in remplaces}]
    sommets, arbres, globales = [], [], []
    for cache in caches:
        s_, p_, g_, g = [], [], [], 0
        for o in objs:
            if vitre_obj[o.name]:
                continue
            n_faces = len(o.data.polygons)
            if o.name not in cache:
                mw = o.matrix_world
                b = len(s_)
                s_ += [mw @ v.co for v in o.data.vertices]
                p_ += [[b + i for i in p.vertices] for p in o.data.polygons]
                g_ += range(g, g + n_faces)
            g += n_faces
        sommets += s_
        arbres.append(BVHTree.FromPolygons(s_, p_))
        globales.append(g_)
    arbre_de_obj = {o.name: next(a for a, c in zip(arbres, caches) if o.name not in c) for o in objs}

    def voit_dehors(arbre, c, n):
        o_ = c + n * 0.001
        for d in directions(n):
            if arbre.ray_cast(o_ + d * 0.0005, d, 50.0)[0] is None:
                return True
        return False

    # ce que l'œil voit vraiment : la voiture regardée de VUES_N directions (sphère entière, dessous compris : voiture retournée),
    # projection parallèle, un rayon tous les PAS_VUE m (décalé au hasard dans le pixel à chaque direction) ; pour chaque face, combien de
    # fois elle est la première touchée par devant et par derrière. Les faces au fond d'une fente étroite (bords de portes, intérieur vu par
    # les fenêtres) échappent aux 16 rayons de la demi-sphère : c'est la vue qui décide pour elles
    origine_face = []
    for o in objs:
        if not vitre_obj[o.name]:
            origine_face += [(o.name, p.index) for p in o.data.polygons]
    normales_g = []
    for o in objs:
        if not vitre_obj[o.name]:
            m3 = o.matrix_world.to_3x3()
            normales_g += [(m3 @ p.normal) for p in o.data.polygons]
    xs = [v.x for v in sommets]
    ys = [v.y for v in sommets]
    zs = [v.z for v in sommets]
    centre = Vector(((max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2, (max(zs) + min(zs)) / 2))
    rayon = (Vector((max(xs), max(ys), max(zs))) - Vector((min(xs), min(ys), min(zs)))).length / 2
    devant_vu = np.zeros(len(origine_face), dtype=np.int32)
    dos_vu = np.zeros(len(origine_face), dtype=np.int32)
    VUES_N = cfg.get("vues", 128)
    PAS_VUE = cfg.get("pas_vue_m", 0.009)
    rng = np.random.default_rng(7)
    t_vues = time.time()
    yeux = []
    for k in range(VUES_N):
        zk = 1 - 2 * (k + 0.5) / VUES_N   # sphère de Fibonacci
        rk = math.sqrt(max(0.0, 1 - zk * zk))
        phi = k * math.pi * (3 - math.sqrt(5))
        yeux.append(Vector((rk * math.cos(phi), rk * math.sin(phi), zk)))
    # 04/12 (toutes les voitures, Kestrane_Cordon) : la caméra du jeu regarde presque à l'horizontale ; une fente vue seulement sous un
    # angle bas (custode) échappait à la sphère : couronnes de regards près de l'horizon (vues_horizon = hauteurs en degrés, tous les 15°)
    for el in cfg.get("vues_horizon", []):
        for az in range(0, 360, 15):
            a_, e_ = math.radians(az), math.radians(el)
            yeux.append(Vector((math.cos(a_) * math.cos(e_), math.sin(a_) * math.cos(e_), math.sin(e_))))
    for oeil in yeux:
        dirv = -oeil
        droite = dirv.orthogonal().normalized()
        haut = droite.cross(dirv).normalized()
        jx, jy = rng.random(2) * PAS_VUE
        n_pix = int(2 * rayon / PAS_VUE)
        depart = centre + oeil * (3 * rayon)
        for arbre, globale, j in ((a_, g_, j) for a_, g_ in zip(arbres, globales) for j in range(n_pix)):
            y = -rayon + j * PAS_VUE + jy
            ligne = depart + haut * y
            for i in range(n_pix):
                loc, nn, idx, dist = arbre.ray_cast(ligne + droite * (-rayon + i * PAS_VUE + jx), dirv, 6 * rayon)
                if idx is None:
                    continue
                idx = globale[idx]
                if normales_g[idx].dot(dirv) < 0:
                    devant_vu[idx] += 1
                else:
                    dos_vu[idx] += 1
    print(f"VUES {len(yeux)} directions, pas {PAS_VUE} m : {int((devant_vu + dos_vu > 0).sum())} faces vues, {int(time.time() - t_vues)} s", flush=True)
    vu_par = {}
    for g, (on, pi) in enumerate(origine_face):
        vu_par[(on, pi)] = (int(devant_vu[g]), int(dos_vu[g]))

    # matières du jeu
    M = {
        "peinture": matiere("Car_Paint", (0.55, 0.02, 0.02), rugosite=0.25, metal=0.2),
        "vitre": matiere("Glass", (0.02, 0.025, 0.03), rugosite=0.05),
        "detail": matiere("Detail", rugosite=0.5, sommets=True),
        "phare": matiere("Light_Front", (0.95, 0.9, 0.75), rugosite=0.3, emission=((0.95, 0.9, 0.75), 3.0)),
        "feu": matiere("Light_Rear", (0.75, 0.03, 0.02), rugosite=0.3, emission=((0.75, 0.03, 0.02), 3.0)),
        "rampe_b": matiere("Rampe_Optique", (0.04, 0.2, 1.0), rugosite=0.2, emission=((0.04, 0.2, 1.0), 2.0)),
        "rampe_r": matiere("Rampe_Optique_Rouge", (1.0, 0.03, 0.03), rugosite=0.2, emission=((1.0, 0.03, 0.03), 2.0)),
    }
    M["vitre"].surface_render_method = "BLENDED"
    M["vitre"].node_tree.nodes["Principled BSDF"].inputs["Alpha"].default_value = 0.8
    ordre = ["peinture", "vitre", "detail", "phare", "feu", "rampe_b", "rampe_r"]

    rapport = {"entree": cfg["entree"], "morceaux": {}, "simplification": simplification}
    for o in objs:
        nom = base(o.name)
        me = o.data
        mw = o.matrix_world
        m3 = mw.to_3x3()
        origs = [s.material for s in o.material_slots]
        # classe de chaque matière d'origine
        classes, couleurs = [], []
        for m in origs:
            if nom.endswith("_VITRE") or est_vitre(m):
                k = "vitre"
            elif m and "Rampe_Optique" in m.name:
                k = "rampe"
            elif m and (m.name in caisse or m.name.replace(".", "_") in caisse):
                k = "peinture"
            elif nom.startswith(("PHARES", "FEUX")) and eclaire(m):
                k = "feu" if nom.startswith("FEUX") else "phare"
            else:
                k = "detail"
            classes.append(k)
            if nom.startswith("INSCRIPTION") or (SIMPL and SIMPL.get("habitacle_noir") and nom.startswith(("INTERIEUR", "VOLANT"))):
                couleurs.append(NOIR_INSCRIPTION)
            else:
                c = couleur_moyenne(m) if m else (0.2, 0.2, 0.2)
                couleurs.append(palette(c, m.name if m else "") if SIMPL and SIMPL.get("palette") else c)
        # normales d'origine (par coin) et couleurs
        cn = [Vector(c.vector) for c in me.corner_normals]
        vitre = nom.endswith("_VITRE")
        # voisinage : faces reliées par une arête (points confondus à 0,01 mm près), avec le sens de parcours de l'arête par chacune
        cle = [(round(v.co.x * 1e5), round(v.co.y * 1e5), round(v.co.z * 1e5)) for v in me.vertices]
        aretes = {}
        contraires = 0
        for p in me.polygons:
            vs = [cle[v] for v in p.vertices]
            for i in range(len(vs)):
                a, b = vs[i], vs[(i + 1) % len(vs)]
                if a == b:
                    continue
                e = (a, b) if a < b else (b, a)
                aretes.setdefault(e, []).append((p.index, a < b))
        voisins = {}
        for e, liste in aretes.items():
            if len(liste) != 2:   # bord ou arête à 3 faces et plus : aucun lien de sens
                continue
            (f1, s1), (f2, s2) = liste
            meme = s1 == s2       # même sens de parcours : les deux faces ont des sens de sommets opposés
            contraires += 1 if meme else 0
            voisins.setdefault(f1, []).append((f2, meme))
            voisins.setdefault(f2, []).append((f1, meme))
        # faces que l'œil n'a pas vues (fente étroite, bouche du capot) : leur sens vient des faces vues voisines, de proche en proche, en
        # suivant le sens des sommets du fichier (comme « recalculer les normales », mais partant de ce que l'œil a vu)
        decide = {}
        from collections import deque
        file_ = deque()
        for p in me.polygons:
            vd, vb = vu_par.get((o.name, p.index), (0, 0))
            if (vd > 0) != (vb > 0):
                decide[p.index] = vb > 0
                file_.append(p.index)
        while file_:
            f = file_.popleft()
            for q, meme in voisins.get(f, ()):
                if q in decide or sum(vu_par.get((o.name, q), (0, 0))):
                    continue
                decide[q] = (not decide[f]) if meme else decide[f]
                file_.append(q)
        retour, jumelles, vues, par_ilot = [], [], 0, 0
        for p in me.polygons:
            if vitre:
                retour.append(False)
                continue
            n = (m3 @ p.normal)
            if n.length < 1e-12:
                retour.append(False)
                continue
            n.normalize()
            vd, vb = vu_par.get((o.name, p.index), (0, 0))
            t = decide.get(p.index)
            if vd or vb:   # vue par l'œil : c'est elle qui décide
                devant, dos = vd > 0, vb > 0
            elif t is not None:   # pas vue : le sens venu de ses voisines vues
                devant, dos = not t, t
                par_ilot += 1
            else:          # îlot jamais vu : la demi-sphère de rayons
                c = mw @ p.center
                devant = voit_dehors(arbre_de_obj[o.name], c, n)
                dos = voit_dehors(arbre_de_obj[o.name], c, -n)
            retour.append(dos and not devant)
            if dos and devant:
                jumelles.append(p.index)
            vues += 1 if (dos or devant) else 0
        # nouveau maillage : mêmes sommets ; faces retournées si besoin ; jumelles sur des sommets copiés
        nv = len(me.vertices)
        co = [v.co.copy() for v in me.vertices]
        faces, mats, coins_n, coins_c = [], [], [], []
        infos = []   # par face finale : (classe, normale unitaire, aire, clés des points) pour le lissage de la tôle

        def classe_poly(p):
            k = classes[p.material_index] if p.material_index < len(classes) else "detail"
            if k == "rampe":
                k = "rampe_r" if (mw @ p.center).y > 0 else "rampe_b"   # gauche (+Y) rouge, droite bleue
            return k, couleurs[p.material_index] if p.material_index < len(couleurs) else (0.2, 0.2, 0.2)

        def ajouter(p, inverse, decal):
            vs = list(p.vertices)
            ls = list(p.loop_indices)
            if inverse:
                vs, ls = vs[::-1], ls[::-1]
            faces.append([v + decal for v in vs])
            k, col = classe_poly(p)
            mats.append(ordre.index(k))
            # normale de la face finale (sens des sommets) : la normale d'origine du coin est remise de son côté
            fn = (co[vs[1]] - co[vs[0]]).cross(co[vs[2]] - co[vs[0]])
            if fn.length < 1e-14:
                fn = -p.normal if inverse else p.normal
            infos.append((k, fn.normalized(), p.area, [cle[v] for v in vs]))
            for li in ls:
                v = cn[li]
                coins_n.append(v if v.dot(fn) >= 0 else -v)
                coins_c.append(col)

        for p in me.polygons:
            ajouter(p, retour[p.index], 0)
        if jumelles:
            co += [v.copy() for v in co]
            for i in jumelles:
                p = me.polygons[i]
                ajouter(p, not retour[i], nv)
        lisses = 0
        if SIMPL and SIMPL.get("lisser_deg"):
            # tôle lissée (03/12, 21 h) : normale d'un coin de peinture = moyenne, pondérée par l'aire, des faces de peinture du morceau
            # qui touchent ce point sans s'en écarter de plus de lisser_deg ; arêtes plus vives gardées, aucun point déplacé
            seuil_cos = math.cos(math.radians(SIMPL["lisser_deg"]))
            autour = {}
            for i, (k, fn, aire, cles) in enumerate(infos):
                if k == "peinture":
                    for c_ in cles:
                        autour.setdefault(c_, []).append(i)
            li = 0
            for k, fn, aire, cles in infos:
                if k == "peinture":
                    for j, c_ in enumerate(cles):
                        s = Vector((0.0, 0.0, 0.0))
                        for q in autour[c_]:
                            fq = infos[q][1]
                            if fq.dot(fn) >= seuil_cos:
                                s += fq * max(infos[q][2], 1e-12)
                        if s.length > 1e-12:
                            coins_n[li + j] = s.normalized()
                            lisses += 1
                li += len(cles)
        neuf =bpy.data.meshes.new(me.name + "_fidele")
        neuf.from_pydata([tuple(v) for v in co], [], faces)
        neuf.validate(clean_customdata=False)
        # matières : seulement celles servies
        utilisees = sorted(set(mats))
        for k in utilisees:
            neuf.materials.append(M[ordre[k]])
        neuf.polygons.foreach_set("material_index", np.array([utilisees.index(k) for k in mats], dtype=np.int32))
        neuf.shade_smooth()
        attr = neuf.color_attributes.new("Color", "FLOAT_COLOR", "CORNER")
        donnees = np.ones(len(neuf.loops) * 4, dtype=np.float32)
        cc = np.array(coins_c, dtype=np.float32)
        if len(cc) == len(neuf.loops):
            donnees.reshape(-1, 4)[:, :3] = cc
        attr.data.foreach_set("color", donnees)
        if len(coins_n) == len(neuf.loops):
            neuf.normals_split_custom_set([tuple(v) for v in coins_n])
        else:
            print("ATTENTION normales", nom, len(coins_n), len(neuf.loops), flush=True)
        o.data = neuf
        rapport["morceaux"][nom] = {"triangles_avant": sum(len(p.vertices) - 2 for p in me.polygons),
                                    "triangles_apres": sum(len(p.vertices) - 2 for p in neuf.polygons),
                                    "retournees": int(sum(retour)), "jumelles": len(jumelles), "vues": vues,
                                    "decidees_par_voisines": par_ilot, "aretes_sens_contraire": contraires, "coins_lisses": lisses,
                                    "matieres": [ordre[k] for k in utilisees]}
        print(f"MORCEAU {nom:18} {rapport['morceaux'][nom]}", flush=True)

    # 08/12 (« POLICE » coupé sur Molosse et Cordon) : l'inscription est un plan posé à 6 mm du centre de la portière ; sur une
    # portière bombée, ses bouts passent sous la tôle (mesure : Molosse 37 à 48 % des points enfouis, jusqu'à 21 mm ; Cordon 11 à 26 % ;
    # Verdict 2 à 4 %). Chaque point est reporté sur la tôle, le long du flanc (±Y), à 4 mm + son relief (3 mm), même rayon que la pose
    ins = [o for o in objs if base(o.name).startswith("INSCRIPTION")]
    def arbre_de(pieces):
        sommets_t, polys_t = [], []
        for o in pieces:
            mw = o.matrix_world
            b = len(sommets_t)
            sommets_t += [mw @ v.co for v in o.data.vertices]
            polys_t += [[b + i for i in p.vertices] for p in o.data.polygons]
        return BVHTree.FromPolygons(sommets_t, polys_t)
    if ins:
        colles = {}
        for o in ins:
            # seulement la pièce qui porte l'inscription (sa portière, sinon la caisse) : le rétroviseur, devant la portière, tirait le
            # « E » de la Molosse vers lui (photo du 08/12)
            porteur = fiche.get("parents", {}).get(base(o.name)) or "CAISSE"
            tole = arbre_de([x for x in objs if base(x.name) == porteur] or [x for x in objs if x not in ins and not base(x.name).endswith("_VITRE")])
            mw, inv = o.matrix_world, o.matrix_world.inverted()
            monde = [mw @ v.co for v in o.data.vertices]
            c = sum(monde, Vector()) / len(monde)
            n = Vector((0.0, 1.0 if c.y > 0 else -1.0, 0.0))
            # plan des lettres (moyenne des normales de leurs faces, tournée vers le dehors) : le relief se mesure dans ce plan, sinon
            # l'inclinaison de la portière compte comme épaisseur (lettres de la Molosse décollées jusqu'à 6 cm, mesure du 08/12)
            # (lettres planes d'origine : l'axe de plus faible étendue des points ; la moyenne des normales s'annule sur un volume fermé)
            pts_ = np.array([tuple(w - c) for w in monde], dtype=np.float64)
            np_ = Vector(np.linalg.eigh(pts_.T @ pts_)[1][:, 0].tolist())
            if np_.dot(n) < 0:
                np_ = -np_
            bouges = 0
            for v, w in zip(o.data.vertices, monde):
                h = tole.ray_cast(w + n * 0.3, -n, 0.45)   # la portière peut rentrer de 6 cm sous un bout du mot (Molosse)
                if h[0] is None:
                    continue
                cible = h[0] + n * (0.004 + (0.003 if (w - c).dot(np_) > 0 else 0.0))   # face avant : 3 mm de relief
                if (cible - w).length > 1e-5:
                    v.co = inv @ cible
                    bouges += 1
            o.data.update()
            colles[base(o.name)] = bouges
        rapport["inscriptions_collees"] = colles
        print("INSCRIPTIONS", colles, flush=True)

    # 09/12 : relief de marque moulé dans une tôle (nom de modèle de la Vigie, insigne de la Fauve), zones données par fideles_toutes.py
    # 09/12 : tôle d'origine en double sous un kit (escalier du pare-chocs avant de Rebond et Frisson) : retirer_doublons.py
    if cfg.get("retirer_doublons"):
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import retirer_doublons
        rapport["doublons_retires"] = [retirer_doublons.retirer(objs, op, base) for op in cfg["retirer_doublons"]]
        print("DOUBLONS", rapport["doublons_retires"], flush=True)
    if cfg.get("effacer_relief"):
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import effacer_relief
        rapport["reliefs_effaces"] = [effacer_relief.effacer(objs, z, base) for z in cfg["effacer_relief"]]
        print("RELIEFS", rapport["reliefs_effaces"], flush=True)

    # export à leur place, puis la version Unreal (chaque morceau ramené à l'origine)
    sortie = cfg["sortie"]
    dossier = os.path.dirname(sortie)
    nom_v = base(os.path.basename(sortie))
    os.makedirs(dossier, exist_ok=True)
    bpy.ops.export_scene.gltf(filepath=sortie, export_format="GLB", export_apply=True, export_yup=True)
    total = sum(v["triangles_apres"] for v in rapport["morceaux"].values())
    mats = sorted({s.material.name for o in objs for s in o.material_slots if s.material})
    rapport.update({"triangles_avant": sum(v["triangles_avant"] for v in rapport["morceaux"].values()), "triangles_apres": total,
                    "matieres": mats, "textures": 0, "taille_mo": round(os.path.getsize(sortie) / 1e6, 2),
                    "secondes": int(time.time() - t0)})
    fiche2 = dict(fiche)
    if simplification.get("morceaux_vides"):
        fiche2["morceaux"] = {k: v for k, v in fiche["morceaux"].items() if k not in simplification["morceaux_vides"]}
        fiche2["simplifie"] = simplification
    fiche = fiche2
    fiche2 = dict(fiche)
    fiche2["parents"] = {k: v for k, v in fiche.get("parents", {}).items() if k in fiche["morceaux"]}
    fiche2["matieres_caisse"] = ["Car_Paint"]
    fiche2["triangles"] = total
    fiche2["nb_matieres"] = len(mats)
    fiche2["matieres"] = mats
    fiche2["leger"] = True
    fiche2["fidele"] = True
    fiche2["hors_nanite"] = sorted(k for k in fiche["morceaux"] if k.endswith("_VITRE") or k.startswith(("PHARES", "FEUX", "RAMPE")))
    json.dump(fiche2, open(os.path.join(dossier, nom_v + ".json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    for o in objs:
        if o.parent is None:
            o.location = (0.0, 0.0, 0.0)
    bpy.ops.export_scene.gltf(filepath=os.path.join(dossier, nom_v + "_UE.glb"), export_format="GLB", export_apply=True, export_yup=True)
    json.dump(rapport, open(os.path.join(dossier, nom_v + "_mesures.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    print(f"FIDELE {nom_v} : {rapport['triangles_avant']} -> {total} triangles, matieres {mats}, {rapport['taille_mo']} Mo, "
          f"{rapport['secondes']} s", flush=True)


main()
