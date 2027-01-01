"""Crée uniquement les tables absentes puis contrôle leurs lignes sous UnrealEditor-Cmd."""
from pathlib import Path
import csv
import unreal as u

racine = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dossier = "/Game/Donnees"
outils = u.AssetToolsHelpers.get_asset_tools()
for nom, suffixe in (("ConduitePoursuite", "ConduitePoursuite"), ("CamerasVoitures", "CameraVoiture"),
                     ("Effets", "Effets"), ("PiloteIA", "PiloteIA"), ("Arrestation", "Arrestation")):
    fichier = racine / "Data" / (nom + ".csv")
    lignes = list(csv.reader(fichier.read_text(encoding="utf-8-sig").splitlines()))[1:]
    attendu = {ligne[0] for ligne in lignes if ligne}
    structure = u.load_object(None, "/Script/HotPoint.HotPointLigne" + suffixe)
    if not structure:
        raise RuntimeError("Structure absente " + suffixe)
    cle = "DT_" + nom
    paquet = dossier + "/" + cle
    nouveau = not (racine / "Content/Donnees" / (cle + ".uasset")).exists()
    if nouveau:
        usine = u.DataTableFactory()
        usine.set_editor_property("struct", structure)
        table = outils.create_asset(cle, dossier, u.DataTable, usine)
        if not table or not table.fill_from_csv_file(str(fichier), structure):
            raise RuntimeError("Échec import " + paquet)
    else:
        table = u.EditorAssetLibrary.load_asset(paquet)
    if not table or set(map(str, table.get_row_names())) != attendu:
        raise RuntimeError("Lignes différentes " + paquet)
    if nouveau and not u.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False):
        raise RuntimeError("Échec sauvegarde " + paquet)
    u.log(f"PC30 TABLE {cle} {len(attendu)} lignes, nouvelle={nouveau}")
u.log("PC30 TABLES OK")
