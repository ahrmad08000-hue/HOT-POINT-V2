"""S13 (13/11 au soir) : les bijoux de l'équipe (consigne §23, Saved/Claude/Bijoux : 18 FBX à taille réelle, liste.csv) dans le jeu.
Éditeur sans compilation ; rien d'un pack touché.
  1. 10 matières simples et brillantes /Game/Commerces/Bijouterie/Materiaux/M_Bijou_<Nom> (S15 les affinera) ;
  2. import des FBX dans /Game/Commerces/Bijouterie/Bijoux (sans matières ni textures du fichier), chaque emplacement de matière
     relié à la matière du même nom ;
  3. mesure de la vitrine de ModularBank (SM_Display) et des bijoux -> Saved/Claude/S13/unreal/releve/bijoux_tailles.csv
     (Tools/commerces/bijouterie.py pose ensuite les bijoux sur les vitrines d'après ces mesures).
Fonctions vérifiées dans les en-têtes 5.8 : AssetImportTask, FbxImportUI, MaterialEditingLibrary (create_material_expression,
connect_material_property), StaticMesh.set_material, get_bounding_box.
"""
import csv
import os
import traceback

import unreal

RACINE = os.path.abspath(unreal.Paths.project_dir())
FBX = os.path.join(RACINE, "Saved", "Claude", "Bijoux", "fbx")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S13", "unreal", "releve")
BIJOUX = "/Game/Commerces/Bijouterie/Bijoux"
MATIERES = "/Game/Commerces/Bijouterie/Materiaux"
VITRINE = "/Game/ModularBank/Models/Props/SM_Display"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
# nom : (couleur linéaire, métal, rugosité, émissif, translucide)
RECETTES = {
    "Or": ((1.0, 0.70, 0.25), 1.0, 0.18, 0.0, False),
    "Argent": ((0.92, 0.93, 0.96), 1.0, 0.15, 0.0, False),
    "Diamant": ((0.90, 0.96, 1.0), 0.0, 0.02, 0.35, False),
    "Rubis": ((0.85, 0.02, 0.06), 0.0, 0.05, 0.25, False),
    "Emeraude": ((0.02, 0.65, 0.25), 0.0, 0.05, 0.25, False),
    "Saphir": ((0.04, 0.15, 0.85), 0.0, 0.05, 0.25, False),
    "Perle": ((0.95, 0.92, 0.86), 0.0, 0.25, 0.05, False),
    "Noir": ((0.02, 0.02, 0.025), 0.0, 0.45, 0.0, False),
    "Velours": ((0.30, 0.03, 0.06), 0.0, 0.95, 0.0, False),
    "Verre": ((0.85, 0.92, 1.0), 0.0, 0.02, 0.0, True),
}
journal = []


def note(*m):
    t = " ".join(str(x) for x in m)
    journal.append(t)
    unreal.log("S13: " + t)


def matiere(nom, couleur, metal, rugosite, emissif, translucide):
    chemin = f"{MATIERES}/M_Bijou_{nom}"
    if EAL.does_asset_exist(chemin):
        EAL.delete_asset(chemin)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(f"M_Bijou_{nom}", MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    if translucide:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(couleur[0], couleur[1], couleur[2], 1.0))
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for x, valeur, prop in ((-400, metal, unreal.MaterialProperty.MP_METALLIC), (-400, rugosite, unreal.MaterialProperty.MP_ROUGHNESS)):
        k = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, x, 200 if prop == unreal.MaterialProperty.MP_METALLIC else 300)
        k.set_editor_property("r", valeur)
        MEL.connect_material_property(k, "", prop)
    if emissif > 0:
        e = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 400)
        e.set_editor_property("constant", unreal.LinearColor(couleur[0] * emissif, couleur[1] * emissif, couleur[2] * emissif, 1.0))
        MEL.connect_material_property(e, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if translucide:
        o = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 500)
        o.set_editor_property("r", 0.18)
        MEL.connect_material_property(o, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_asset(chemin, only_if_is_dirty=False)
    return m


def importer():
    taches = []
    for f in sorted(os.listdir(FBX)):
        if not f.lower().endswith(".fbx"):
            continue
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(FBX, f))
        t.set_editor_property("destination_path", BIJOUX)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", True)
        ui = unreal.FbxImportUI()
        ui.set_editor_property("import_mesh", True)
        ui.set_editor_property("import_materials", False)
        ui.set_editor_property("import_textures", False)
        ui.set_editor_property("import_as_skeletal", False)
        ui.static_mesh_import_data.set_editor_property("combine_meshes", True)
        ui.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
        # petits objets, matière de verre translucide : sans Nanite (Nanite ne fait pas le translucide)
        ui.static_mesh_import_data.set_editor_property("build_nanite", False)
        t.set_editor_property("options", ui)
        taches.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(taches)
    note("import :", len(taches), "FBX")


def relier(matieres):
    lignes = []
    for chemin in EAL.list_assets(BIJOUX, recursive=False, include_folder=False):
        sm = EAL.load_asset(chemin)
        if not isinstance(sm, unreal.StaticMesh):
            continue
        manques = []
        for i, slot in enumerate(sm.get_editor_property("static_materials")):
            nom = str(slot.get_editor_property("material_slot_name"))
            cle = nom.replace("M_Bijou_", "").split(".")[0]
            if cle in matieres:
                sm.set_material(i, matieres[cle])
            else:
                manques.append(nom)
        EAL.save_asset(chemin.split(".")[0], only_if_is_dirty=False)
        b = sm.get_bounding_box()
        lignes.append([chemin.split(".")[0], round(b.min.x, 2), round(b.min.y, 2), round(b.min.z, 2), round(b.max.x, 2), round(b.max.y, 2),
                       round(b.max.z, 2), sm.get_num_triangles(0), " ".join(manques)])
        if manques:
            note("emplacements sans matière :", chemin, manques)
    v = EAL.load_asset(VITRINE)
    b = v.get_bounding_box()
    lignes.append([VITRINE, round(b.min.x, 2), round(b.min.y, 2), round(b.min.z, 2), round(b.max.x, 2), round(b.max.y, 2), round(b.max.z, 2),
                   v.get_num_triangles(0), ""])
    # la forme de la vitrine (OBJ) : Tools/commerces/bijouterie.py y trouve le plateau où poser les bijoux
    t = unreal.AssetExportTask()
    t.set_editor_property("object", v)
    t.set_editor_property("filename", os.path.join(SORTIE, "SM_Display.obj"))
    t.set_editor_property("exporter", unreal.StaticMeshExporterOBJ())
    t.set_editor_property("automated", True)
    t.set_editor_property("prompt", False)
    t.set_editor_property("replace_identical", True)
    note("vitrine en OBJ :", unreal.Exporter.run_asset_export_task(t))
    with open(os.path.join(SORTIE, "bijoux_tailles.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["maillage", "min_x", "min_y", "min_z", "max_x", "max_y", "max_z", "triangles", "emplacements_sans_matiere"])
        w.writerows(lignes)
    note("mesures :", len(lignes), "maillages")


try:
    os.makedirs(SORTIE, exist_ok=True)
    matieres = {nom: matiere(nom, *r) for nom, r in RECETTES.items()}
    note("matières :", len(matieres))
    importer()
    relier(matieres)
except Exception:  # noqa: BLE001
    note("ERREUR", traceback.format_exc())
    unreal.log_error("S13: ERREUR " + traceback.format_exc())
finally:
    with open(os.path.join(SORTIE, "import_bijoux.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(journal) + "\n")
    unreal.SystemLibrary.quit_editor()
