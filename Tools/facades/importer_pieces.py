"""TG1 : réimporte SUR PLACE quelques pièces du kit dans l'éditeur ouvert (MCP), sans toucher à la matière ni à la carte d'essai.
Les pièces : tous les SM_FAC_*.fbx de Saved/Claude/TF1/fbx (fabriqués avec FAC_SEULES=… kit.py -- fbx, et rue_modele.py)."""
import glob
import os
import sys

import unreal

ICI = os.path.join(os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())), "Tools", "facades")
if ICI not in sys.path:
    sys.path.insert(0, ICI)
source = open(os.path.join(ICI, "importer.py"), encoding="utf-8").read().split("\ntry:\n    main()")[0]
F = {"__name__": "importer_fonctions", "__file__": os.path.join(ICI, "importer.py")}
exec(compile(source, "importer.py", "exec"), F)
F["SANS_COLLISION"] = F["SANS_COLLISION"] + ("RM_Sol", "RM_Vivant")
# Piège (25/12) : sur une pièce déjà là, l'import suit le réglage ENREGISTRÉ DANS LA PIÈCE (vertex_color_import_option) ; à « Ignore », il garde
# les anciennes couleurs des sommets et laisse en blanc ceux qui ont bougé (FbxStaticMeshImport.cpp, l. 956). On le met à « Replace » avant.
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
mat = F["EAL"].load_asset(F["DOSSIER"] + "/M_FAC_Stylise")
seules = [n for n in os.environ.get("FAC_IMPORT", "").split(",") if n]
for f in sorted(glob.glob(os.path.join(F["FBX"], "SM_FAC_*.fbx"))):
    nom = os.path.basename(f)[7:-4]
    if seules and nom not in seules:
        continue
    avant = F["EAL"].load_asset(f"{F['PIECES']}/SM_FAC_{nom}") if F["EAL"].does_asset_exist(f"{F['PIECES']}/SM_FAC_{nom}") else None
    b0 = avant.get_bounding_box() if avant else None
    b0 = [round(v) for v in (b0.min.x, b0.min.y, b0.min.z, b0.max.x, b0.max.y, b0.max.z)] if b0 else None
    if avant:
        if not isinstance(avant.get_editor_property("asset_import_data"), unreal.FbxStaticMeshImportData):      # pièce venue d'Interchange (TG7)
            avant.set_editor_property("asset_import_data", unreal.new_object(unreal.FbxStaticMeshImportData, avant))
        avant.get_editor_property("asset_import_data").scripted_add_filename(f, 0, "")      # sans fichier source, l'import garde l'ancien modèle sans rien dire
        avant.get_editor_property("asset_import_data").set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    sm, b = F["importer_piece"](f, mat)
    if nom in F["SANS_COLLISION"] or nom.startswith(("Etage_Noble", "RDC_Fenetre", "Enseigne_Fer")):        # TG7 : ferronnerie aussi                        # feuilles fines : gardées de loin
        ns = sm.get_editor_property("nanite_settings")
        ns.set_editor_property("shape_preservation", unreal.NaniteShapePreservation.PRESERVE_AREA)
        F["MAILLAGES"].set_nanite_settings(sm, ns, True)
        F["EAL"].save_loaded_asset(sm, False)
    unreal.log_warning(f"TG1 {nom} : {b0} -> {[round(v) for v in b]}, {sm.get_num_triangles(0)} tri")
