"""Exports de la maquette (fiche TASKS/TM3-ville-neuve.md, TM3d tâches 5 et 6).

  blender.exe -b Saved/Claude/TM3/blender/maquette.blend --python Tools/ville_neuve/blender/exporter.py -- glb
  blender.exe -b Saved/Claude/TM3/blender/maquette.blend --python Tools/ville_neuve/blender/exporter.py -- fbx

  glb : apercu/maquette.glb (sol, ouvrages, bâtiments ; Draco, images JPEG), apercu/modeles.glb (arbres et mobilier, chacun à
        l'origine) et apercu/instances.json (où poser chaque modèle) : la page Three.js les recopie (InstancedMesh)
  fbx : fbx/<objet>.fbx (un par tuile et par couche) et fbx/modeles/<modèle>.fbx (posés par Unreal d'après arbres.csv et
        Mobilier_VilleNeuve.csv)
"""
import csv
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy  # noqa: E402
import commun as C  # noqa: E402

import plan as P  # noqa: E402

APERCU = os.path.join(C.SORTIE, "apercu")
DRACO = dict(export_draco_mesh_compression_enable=True, export_draco_mesh_compression_level=6,
             export_draco_position_quantization=14, export_draco_normal_quantization=8, export_draco_texcoord_quantization=10,
             export_draco_color_quantization=8)


def _modeles():
    return [ob for ob in bpy.data.objects if ob.type == "MESH" and ob.location.z < -400]


def _maillages():
    return [ob for ob in bpy.data.objects if ob.type == "MESH" and ob.location.z > -400 and not ob.modifiers and ob.data.polygons]


def _exporter(objets, chemin, **plus):
    bpy.ops.object.select_all(action="DESELECT")
    for ob in objets:
        ob.select_set(True)
    bpy.context.view_layer.objects.active = objets[0]
    bin_ = chemin.endswith(".bin")
    if bin_:
        chemin, final = chemin[:-4] + ".glb", chemin
    bpy.ops.export_scene.gltf(filepath=chemin, export_format="GLB", use_selection=True, export_apply=True, export_yup=True,
                              export_materials="EXPORT", export_cameras=False, export_lights=False, export_image_format="JPEG",
                              export_jpeg_quality=80, **plus)
    if bin_:                                    # l'exporteur impose « .glb » ; la page sert le fichier en « .bin »
        os.replace(chemin, final)
        chemin = final
        # la page publiée ne sert ni .glb ni .bin : le même fichier, compressé (gzip) en base64 dans un JSON {"gz": …}
        import base64
        import gzip
        with open(chemin, "rb") as f:
            gz = base64.b64encode(gzip.compress(f.read(), 9)).decode("ascii")
        with open(chemin[:-4] + ".json", "w", encoding="ascii") as f:
            json.dump({"gz": gz}, f)
    C.note(f"écrit {chemin} ({os.path.getsize(chemin) / 1e6:.1f} Mo)")


def nom_modele(prefixe, genre):
    return prefixe + genre.capitalize()


def glb():
    """Sans compression Draco : la page n'a pas le droit de charger le décodeur (fetch hors du site bloqué) ; la ville est
    coupée en deux fichiers (sol et le reste) pour rester sous 20 Mo par fichier."""
    os.makedirs(APERCU, exist_ok=True)
    tous = _maillages()
    sol = [ob for ob in tous if ob.name.startswith(("VN_Sol_", "VN_Eau_"))]
    bat = [ob for ob in tous if ob.name.startswith("VN_Batiments_")]
    reste = [ob for ob in tous if ob not in sol and ob not in bat]
    _exporter(sol, os.path.join(APERCU, "sol.bin"))
    _exporter(bat, os.path.join(APERCU, "batiments.bin"))
    _exporter(reste, os.path.join(APERCU, "ouvrages.bin"))
    mods = _modeles()
    places = {ob.name: ob.location.copy() for ob in mods}
    for ob in mods:
        ob.location = (0, 0, 0)
    _exporter(mods, os.path.join(APERCU, "modeles.bin"))
    for ob in mods:
        ob.location = places[ob.name]
    inst = {}
    for fichier, prefixe in ((os.path.join(C.SORTIE, "arbres.csv"), "VN_Arbre_"),
                             (os.path.join(P.DATA, "Mobilier_VilleNeuve.csv"), "VN_Mob_"),
                             (os.path.join(C.SORTIE, "voitures.csv"), "VN_Voiture_"),
                             (os.path.join(C.SORTIE, "marine.csv"), "VN_Bateau_"),
                             (os.path.join(C.SORTIE, "halos.csv"), "VN_Halo_"),
                             (os.path.join(C.SORTIE, "details.csv"), "VN_Detail_"),
                             (os.path.join(C.SORTIE, "facades.csv"), "VN_Mob_")):
        with open(fichier, newline="", encoding="utf-8") as f:
            for l in csv.DictReader(f):
                inst.setdefault(nom_modele(prefixe, l["type"]), []).append(
                    [round(float(l["x_m"]), 2), round(float(l["y_m"]), 2), round(float(l["z_m"]), 2),
                     round(float(l["lacet_deg"]), 1), round(float(l.get("echelle") or 1.0), 2)])
    with open(os.path.join(APERCU, "instances.json"), "w", encoding="utf-8") as f:
        json.dump(inst, f, separators=(",", ":"))
    C.note(f"instances : {sum(len(v) for v in inst.values())} dans {len(inst)} modèles")


def fbx():
    dossier = os.path.join(C.SORTIE, "fbx")
    n = 0
    for ob in _maillages():
        C.exporter_fbx([ob], os.path.join(dossier, ob.name + ".fbx"))
        n += 1
    for ob in _modeles():
        sauve = ob.location.copy()
        ob.location = (0, 0, 0)
        C.exporter_fbx([ob], os.path.join(dossier, "modeles", ob.name + ".fbx"))
        ob.location = sauve
        n += 1
    C.note(f"{n} FBX dans {dossier}")


if __name__ == "__main__":
    a = C.arguments()
    if "fbx" in a:
        fbx()
    if "glb" in a:
        glb()
