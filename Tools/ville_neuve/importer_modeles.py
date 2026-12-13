"""Importe dans Unreal des modèles de la maquette qui n'ont aucune instance sur la carte (fiche TM3, « vitres cassables », 08/11) :
la plaque « verre brisé » de la session casse, sans reconstruire la carte. Script d'Unreal, sans écran :

  python -I Tools/ville_neuve/lancer_unreal.py importer_modeles

Pour chaque modèle de MODELES_SEULS (fbx de Saved/Claude/TM3/blender/fbx/modeles) : ses textures et ses matières (lues dans
matieres.json, comme construire.py : parent M_VN_Vitres pour une texture à masque, M_VN_Facade sinon), puis le maillage
(SM_<nom>, /Game/VilleNeuve/Modeles). Rien d'autre n'est touché ; la carte n'est pas ouverte. Bilan : Saved/Claude/TM3/importer_modeles.txt.
"""
import json
import os

import unreal

import plan as P

DOSSIER = "/Game/VilleNeuve"
MODELES = DOSSIER + "/Modeles"
TEXTURES = DOSSIER + "/Textures"
MATIERES = DOSSIER + "/Materiaux"
BLENDER = os.path.join(P.SORTIE, "blender")
MODELES_SEULS = {"VN_Mob_Verre_brise": ["VN_T_VerreBrise"]}      # modèle -> ses matières (noms des cases de matériau)
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
bilan = []


def texture(chemin, genre):
    nom = os.path.splitext(os.path.basename(chemin))[0]
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = chemin, TEXTURES, nom
    t.replace_existing, t.automated, t.save = True, True, False
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset(f"{TEXTURES}/{nom}")
    if tex is None:
        raise RuntimeError(f"texture non importée : {chemin}")
    tex.set_editor_property("srgb", genre == "couleur")
    if genre == "relief":
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    EAL.save_loaded_asset(tex, False)
    return tex


def matiere(nom, d):
    parent = EAL.load_asset(f"{MATIERES}/{'M_VN_Vitres' if 'masque' in d else 'M_VN_Facade'}")
    if parent is None:
        raise RuntimeError("matière parente absente : la carte doit avoir été construite une fois (construire.py)")
    chemin = f"{MATIERES}/MI_{nom}"
    mi = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else OUTILS.create_asset(
        "MI_" + nom, MATIERES, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    MEL.set_material_instance_texture_parameter_value(mi, "Texture", texture(d["texture"], "couleur"))
    if "masque" in d:
        MEL.set_material_instance_texture_parameter_value(mi, "Masque", texture(d["masque"], "grain"))
        MEL.set_material_instance_texture_parameter_value(mi, "Relief", texture(d["relief"], "relief"))
    MEL.set_material_instance_scalar_parameter_value(mi, "Rugosite", d["rugosite"])
    MEL.set_material_instance_scalar_parameter_value(mi, "Metal", d["metal"])
    MEL.set_material_instance_scalar_parameter_value(mi, "Lumiere", d.get("lumiere", 0.0))
    EAL.save_loaded_asset(mi, False)
    return mi


def maillage(chemin):
    nom = "SM_" + os.path.splitext(os.path.basename(chemin))[0]
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = chemin, MODELES, nom
    t.replace_existing, t.automated, t.save = True, True, False
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    d = ui.get_editor_property("static_mesh_import_data")
    d.set_editor_property("combine_meshes", True)
    d.set_editor_property("auto_generate_collision", False)
    d.set_editor_property("generate_lightmap_u_vs", False)
    d.set_editor_property("import_uniform_scale", 1.0)
    d.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    t.options, t.factory = ui, unreal.FbxFactory()
    OUTILS.import_asset_tasks([t])
    sm = EAL.load_asset(f"{MODELES}/{nom}")
    if sm is None:
        raise RuntimeError(f"maillage non importé : {chemin}")
    return sm


def main():
    with open(os.path.join(BLENDER, "matieres.json"), encoding="utf-8") as f:
        table = json.load(f)
    for nom, cases in MODELES_SEULS.items():
        chemin = os.path.join(BLENDER, "fbx", "modeles", nom + ".fbx")
        if not os.path.exists(chemin):
            raise RuntimeError(f"fbx absent (lancer d'abord tout_construire.ps1 -SansUnreal) : {chemin}")
        mats = {c: matiere(c, table[c]) for c in cases}
        sm = maillage(chemin)
        for i, s in enumerate(sm.get_editor_property("static_materials")):
            case = str(s.get_editor_property("material_slot_name")).split(".")[0]
            if case in mats:
                sm.set_material(i, mats[case])
            else:
                bilan.append(f"{nom} : case de matière sans matière : {case}")
        EAL.save_loaded_asset(sm, False)
        n = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).get_number_verts(sm, 0)
        bilan.append(f"{MODELES}/SM_{nom} importé ({n} sommets ; matières : {', '.join('MI_' + c for c in cases)})")


try:
    main()
    bilan.append("FINI")
except Exception:
    import traceback
    bilan.append("ERREUR : " + traceback.format_exc())
    raise
finally:
    os.makedirs(P.SORTIE, exist_ok=True)
    with open(os.path.join(P.SORTIE, "importer_modeles.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(bilan) + "\n")
