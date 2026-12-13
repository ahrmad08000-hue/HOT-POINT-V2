"""Objets 3D faits par TRELLIS.2 (fiche TASKS/TM3-ville-neuve.md, TM3g « vrais modèles ») : une image de départ (ChatGPT, sans marque),
fond découpé, puis Tools/ville_neuve/trellis2_objet.py -> objet.glb texturé. Ce module les prépare pour la maquette : taille
réelle, avant vers +X (comme les modèles faits par programme), posés au sol, allégés (modificateur Decimate, appliqué à l'export).

DÉCOR SEULEMENT (consigne du créateur, 06/11) : aucune voiture ici, même garée ; les carrosseries sont le travail d'une autre
session. Rôles : « arbre » (remplace le modèle d'arbre du même nom dans arbres3d.modele : PALMIER, PALMIER_2…) ; le rôle
« voiture » reste lu par voitures.py mais le tableau n'en a pas.

Data/VilleNeuve/Objets3D.csv : Name (nom du modèle, ex. PALMIER), role, glb (chemin depuis la racine du projet), longueur_m
(taille selon X) ou hauteur_m (taille selon Z : arbres), lacet_deg (rotation qui met l'avant vers +X), faces (cible), rugosite,
metal, teintes (r:g:b|r:g:b…, multiplicateurs ; une variante par teinte, pour les voitures).
"""
import csv
import math
import os

import bpy
import numpy as np
from mathutils import Matrix

import commun as C
import plan as P

FICHIER = os.path.join(P.DATA, "Objets3D.csv")
RACINE = os.path.dirname(os.path.dirname(P.DATA))
TEINTES = {}          # nom de matière -> (r, g, b) : multiplicateur de la texture (matieres.json, construire.py)


def lire():
    if not os.path.exists(FICHIER):
        return []
    with open(FICHIER, encoding="utf-8") as f:
        return [l for l in csv.DictReader(f) if l.get("Name")]


def _image_couleur(ob):
    """L'image branchée sur la couleur de base de la matière glTF de l'objet."""
    for slot in ob.material_slots:
        m = slot.material
        if not m or not m.use_nodes:
            continue
        for n in m.node_tree.nodes:
            if n.type == "BSDF_PRINCIPLED":
                entree = n.inputs["Base Color"]
                if entree.links:
                    src = entree.links[0].from_node
                    while src and src.type != "TEX_IMAGE" and src.inputs and src.inputs[0].links:
                        src = src.inputs[0].links[0].from_node
                    if src and src.type == "TEX_IMAGE":
                        return src.image
    return None


def _infos_matieres(ob):
    """Pour chaque emplacement de matière : (image de la couleur ou None, couleur linéaire, rugosité, métal) — modèles BlendSwap
    préparés par Tools/ville_neuve/blendswap_preparer.py (plusieurs matières, couleurs unies ou une image chacune)."""
    infos = []
    for slot in ob.material_slots:
        m = slot.material
        img, coul, rug, met = None, (0.8, 0.8, 0.8), 0.6, 0.0
        p = next((n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None) if m and m.use_nodes else None
        if p:
            e = p.inputs["Base Color"]
            coul = tuple(e.default_value[:3])
            rug = float(p.inputs["Roughness"].default_value)
            met = float(p.inputs["Metallic"].default_value)
            if e.links:
                src = e.links[0].from_node
                while src and src.type != "TEX_IMAGE" and src.inputs and src.inputs[0].links:
                    src = src.inputs[0].links[0].from_node
                if src and src.type == "TEX_IMAGE":
                    img = src.image
        infos.append((img, coul, rug, met))
    return infos


def _hexa_srgb(c):
    f = [12.92 * v if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055 for v in c]
    return "#" + "".join(f"{int(round(max(0.0, min(1.0, v)) * 255)):02X}" for v in f)


def _importer(chemin):
    """Importe le GLB et rend (maillage unique dans le repère du monde, image de la couleur, infos des matières) ; les objets
    importés sont retirés."""
    avant = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=chemin)
    nouveaux = [o for o in bpy.data.objects if o not in avant]
    maillages = [o for o in nouveaux if o.type == "MESH"]
    if len(maillages) != 1:
        raise RuntimeError(f"{chemin} : {len(maillages)} maillages (1 attendu)")
    ob = maillages[0]
    image = _image_couleur(ob)
    infos = _infos_matieres(ob)
    me = ob.data.copy()
    me.transform(ob.matrix_world)
    for o in nouveaux:
        bpy.data.objects.remove(o, do_unlink=True)
    return me, image, infos


def preparer(ligne):
    """Le maillage d'un objet : taille réelle (longueur selon X, ou hauteur selon Z), avant vers +X, centré en X et Y (un arbre :
    sur le pied de son tronc), posé à z = 0 ; et sa texture (PNG, une par fichier GLB)."""
    chemin = os.path.join(RACINE, ligne["glb"])
    me, image, infos = _importer(chemin)
    me.transform(Matrix.Rotation(math.radians(float(ligne["lacet_deg"])), 4, "Z"))
    co = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    mini, maxi = co.min(0), co.max(0)
    if ligne.get("hauteur_m"):
        s = float(ligne["hauteur_m"]) / (maxi[2] - mini[2])
    else:
        s = float(ligne["longueur_m"]) / (maxi[0] - mini[0])
    centre = (mini + maxi) / 2
    if ligne["role"] in ("arbre", "civil"):          # pied du tronc, ou les pieds : les sommets du bas (5 % de la hauteur)
        bas = co[co[:, 2] < mini[2] + 0.05 * (maxi[2] - mini[2])]
        centre = bas.mean(0)
    me.transform(Matrix.Translation((-centre[0] * s, -centre[1] * s, -mini[2] * s)) @ Matrix.Scale(s, 4))
    for attr in list(me.color_attributes):           # couleur des sommets blanche : M_VN_Facade la multiplie à la texture
        me.color_attributes.remove(attr)
    blanc = me.color_attributes.new(name="Couleur", type="BYTE_COLOR", domain="CORNER")
    blanc.data.foreach_set("color", np.ones(len(me.loops) * 4))
    me.color_attributes.active_color = blanc
    png = None
    if image is not None and len(infos) <= 1:          # modèle TRELLIS.2 : une seule matière, une texture
        png = os.path.join(C.SORTIE, "textures", f"obj3d_{os.path.basename(os.path.dirname(chemin)).lower()}.png")
        os.makedirs(os.path.dirname(png), exist_ok=True)
        image.filepath_raw = png
        image.file_format = "PNG"
        image.save()
    elif not infos:
        raise RuntimeError(f"{chemin} : ni texture ni matière")
    co2 = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get("co", co2)
    co2 = co2.reshape(-1, 3)
    return me, png, (co2.max(0) - co2.min(0)).round(2).tolist(), infos


def modele_arbre(nom, coll):
    """Le modèle d'arbre TRELLIS.2 qui remplace celui d'arbres3d.modele pour ce nom (ligne « arbre » d'Objets3D.csv), ou None.
    Même nom d'objet (VN_Arbre_<Nom>), caché sous la carte, posé par les instances de vegetation.py."""
    return modele_nomme(nom, "arbre", "VN_Arbre_", coll)


def noms(role):
    return [l["Name"] for l in lire() if l["role"] == role]


def modele_nomme(nom, role, prefixe, coll):
    """Le modèle TRELLIS.2 de la ligne (role, nom) d'Objets3D.csv, nommé <prefixe><Nom> (arbres : VN_Arbre_ ; civils : VN_Mob_,
    posés comme le mobilier), caché sous la carte, allégé ; ou None. Civils : personnages de jeu inventés dans le style des packs
    police / militaire / SWAT, jamais de photo de vraie personne (consignes du créateur, 06/11)."""
    ligne = next((l for l in lire() if l["role"] == role and l["Name"] == nom), None)
    if ligne is None:
        return None
    me, png, dims, infos = preparer(ligne)
    base = "VN_Objet3D_" + os.path.basename(os.path.dirname(ligne["glb"])).capitalize()
    if png:
        C.matiere_texturee(base, png, rugosite=float(ligne["rugosite"]), metal=float(ligne["metal"]))
        noms_mat = [base]
    else:                                                  # plusieurs matières (BlendSwap) : une matière VN par emplacement
        noms_mat = []
        for k, (img, coul, rug, met) in enumerate(infos):
            nm = f"{base}_{k + 1}"
            if img is not None:
                chemin_png = os.path.join(C.SORTIE, "textures", f"obj3d_{os.path.basename(os.path.dirname(ligne['glb'])).lower()}_{k + 1}.png")
                os.makedirs(os.path.dirname(chemin_png), exist_ok=True)
                img.filepath_raw = chemin_png
                img.file_format = "PNG"
                img.save()
                C.matiere_texturee(nm, chemin_png, rugosite=rug, metal=met)
            else:
                C.MATIERES[nm] = (_hexa_srgb(coul), round(rug, 2), round(met, 2))
            noms_mat.append(nm)
    me.materials.clear()
    for nm in noms_mat:
        me.materials.append(C.matiere(nm))
    me.name = prefixe + nom.capitalize()
    ob = bpy.data.objects.new(me.name, me)
    ob.location = (0, 0, -500)
    coll.objects.link(ob)
    dec = ob.modifiers.new("Allegement", "DECIMATE")
    dec.ratio = min(1.0, float(ligne["faces"]) / max(1, len(me.polygons)))
    ob["triangles"] = int(min(len(me.polygons), float(ligne["faces"])) * 1.0)
    print(f"OBJ3D {me.name} : {dims} m, {len(me.polygons)} faces -> {ligne['faces']}")
    return ob


def construire(coll, role="voiture"):
    """Les variantes (une par teinte) de chaque objet du rôle demandé, rangées sous la carte (modèles d'instances) ; rend
    [(objet Blender, nom du modèle, dimensions m)]."""
    sortie = []
    for k_obj, ligne in enumerate(l for l in lire() if l["role"] == role):
        me, png, dims, _ = preparer(ligne)
        teintes = [tuple(float(v) for v in t.split(":")) for t in ligne["teintes"].split("|")]
        for k, teinte in enumerate(teintes):
            nom_mat = f"VN_Auto3D_{ligne['Name'].capitalize()}_{k + 1}"
            C.matiere_texturee(nom_mat, png, rugosite=float(ligne["rugosite"]), metal=float(ligne["metal"]))
            TEINTES[nom_mat] = teinte
            m = me.copy()
            m.materials.clear()
            m.materials.append(C.matiere(nom_mat))
            nom = f"VN_Voiture_{ligne['Name'].capitalize()}_{k + 1}"
            m.name = nom
            ob = bpy.data.objects.new(nom, m)
            ob.location = (0, 0, -600 - 3 * k_obj - 0.5 * k)
            coll.objects.link(ob)
            dec = ob.modifiers.new("Allegement", "DECIMATE")
            dec.ratio = min(1.0, float(ligne["faces"]) / max(1, len(m.polygons)))
            sortie.append((ob, ligne["Name"], dims))
        bpy.data.meshes.remove(me)
    return sortie
