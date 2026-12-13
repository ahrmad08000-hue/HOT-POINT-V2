# -*- coding: utf-8 -*-
"""Voiture de la rue (circulation, voitures garées) tirée de la chaîne fidèle (fiche TC1, 06/12 : la Saccade quitte les rares).

  blender -b --factory-startup --python leger_fidele.py -- <dossier fideles/<Nom>>

Même contrat que nettoyer.py (cfg « leger ») : <Nom>_Caisse.glb d'un seul tenant (tous les morceaux sauf les roues ; un morceau X
remplacé par son KIT_X est retiré, comme dans le jeu), <Nom>_Roue.glb (roue avant gauche, pivot en son centre), cotes « leger »
ajoutées à <Nom>.json. Les matières restent celles de la chaîne fidèle (Car_Paint, Detail en couleurs de sommets, Glass, Light_*).
"""
import bpy, json, os, re, sys
from mathutils import Matrix

dossier = sys.argv[sys.argv.index("--") + 1]
nom = os.path.basename(os.path.normpath(dossier))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=os.path.join(dossier, nom + ".glb"))
base = lambda n: re.sub(r"\.\d{3}$", "", n)
objs = [o for o in bpy.data.objects if o.type == "MESH"]
noms = {base(o.name) for o in objs}
gardes, roue_avg = [], None
for o in objs:
    b = base(o.name)
    if b == "ROUE_AVG":
        roue_avg = o
    if b.startswith("ROUE"):
        continue
    if ("KIT_" + b) in noms:
        print("REMPLACE_PAR_KIT", b, flush=True)
        continue
    gardes.append(o)
dg = bpy.context.evaluated_depsgraph_get()
copies = []
for o in gardes:
    c = o.copy(); c.data = o.data.copy(); c.parent = None
    bpy.context.scene.collection.objects.link(c)
    c.data.transform(o.matrix_world); c.matrix_world = Matrix.Identity(4)
    copies.append(c)
bpy.ops.object.select_all(action="DESELECT")
for c in copies:
    c.select_set(True)
bpy.context.view_layer.objects.active = copies[0]
bpy.ops.object.join()
caisse = bpy.context.view_layer.objects.active
caisse.name = caisse.data.name = "CAISSE_LEGERE"


def feux_cote(ob):
    """Feux pour M_CirculationFeux (TASKS/TM4-circulation.md §5) : chaque matière Light_* coupée en _L (y > 0, gauche) et _R (droite),
    avec une image 8 x 8 de sa couleur d'émission sur Base Color et Emission (l'import en fait Couleur et Emission ; la matière
    allume ce que l'image éclaire). La chaîne fidèle n'a pas de texture : sans cela, ni stop ni clignotant (chef, 06/12)."""
    me = ob.data
    for i, mat in enumerate(list(me.materials)):
        if not mat or not mat.name.startswith("Light"):
            continue
        p = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        coul = list(p.inputs["Emission Color"].default_value)
        index = {}
        for suffixe in ("L", "R"):
            neuf = bpy.data.materials.new(f"{mat.name}_{suffixe}")
            neuf.use_nodes = True
            pn = next(n for n in neuf.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
            img = bpy.data.images.new(f"T_{nom}_{mat.name}_{suffixe}", 8, 8)
            img.pixels = [coul[0], coul[1], coul[2], 1.0] * 64
            img.pack()
            tex = neuf.node_tree.nodes.new("ShaderNodeTexImage")
            tex.image = img
            neuf.node_tree.links.new(tex.outputs["Color"], pn.inputs["Base Color"])
            neuf.node_tree.links.new(tex.outputs["Color"], pn.inputs["Emission Color"])
            pn.inputs["Emission Strength"].default_value = 1.0
            me.materials.append(neuf)
            index[suffixe] = len(me.materials) - 1
        for poly in me.polygons:
            if poly.material_index == i:
                poly.material_index = index["L" if poly.center.y > 0 else "R"]
        print("FEUX", mat.name, [round(c, 2) for c in coul[:3]], flush=True)


feux_cote(caisse)
bpy.ops.export_scene.gltf(filepath=os.path.join(dossier, nom + "_Caisse.glb"), export_format="GLB", use_selection=True,
                          export_apply=True, export_yup=True)
pts = [v.co for v in caisse.data.vertices]
leger = {"longueur_m": round(max(p.x for p in pts) - min(p.x for p in pts), 3),
         "largeur_m": round(max(p.y for p in pts) - min(p.y for p in pts), 3), "hauteur_m": round(max(p.z for p in pts), 3)}
if roue_avg:
    centre = roue_avg.matrix_world.translation.copy()
    r = roue_avg.copy(); r.data = roue_avg.data.copy(); r.parent = None
    bpy.context.scene.collection.objects.link(r)
    m = roue_avg.matrix_world.copy(); m.translation = (0, 0, 0)
    r.data.transform(m); r.matrix_world = Matrix.Identity(4)
    r.name = r.data.name = "ROUE_LEGERE"
    if any(mat and mat.name.startswith("Car_Paint") for mat in r.data.materials):
        # roue peinte comme la caisse dans la source (Caravelle) : en jeu elle prendrait la teinte (jantes rouges).
        # Elle passe en Detail, du même gris sombre que les roues des autres légères.
        detail = bpy.data.materials["Detail"]
        for i in range(len(r.data.materials)):
            r.data.materials[i] = detail
        while len(r.data.color_attributes) > 1:
            r.data.color_attributes.remove(r.data.color_attributes[-1])   # garder la 1re : c'est elle que lit Detail
        for c in r.data.color_attributes[0].data:
            c.color_srgb = (0.2, 0.2, 0.2, 1.0)
        print("ROUE_EN_DETAIL", nom, flush=True)
    bpy.ops.object.select_all(action="DESELECT"); r.select_set(True)
    bpy.ops.export_scene.gltf(filepath=os.path.join(dossier, nom + "_Roue.glb"), export_format="GLB", use_selection=True,
                              export_apply=True, export_yup=True)
    roues = {base(o.name): o.matrix_world.translation for o in objs if base(o.name) in ("ROUE_AVG", "ROUE_ARG")}
    leger.update({"empattement_m": round(roues["ROUE_AVG"].x - roues["ROUE_ARG"].x, 3) if len(roues) == 2 else None,
                  "voie_m": round(2 * abs(centre.y), 3), "rayon_roue_m": round(centre.z, 3)})
chemin = os.path.join(dossier, nom + ".json")
fiche = json.load(open(chemin, encoding="utf-8"))
fiche["leger"] = leger
json.dump(fiche, open(chemin, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
print("LEGER", nom, len(caisse.data.polygons), "faces", leger, flush=True)
