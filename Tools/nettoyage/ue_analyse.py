# Script Unreal (lecture seule) : pour chaque asset de la liste, qui le référence (registre d'assets). Sans écrire le mot.
# Lancé par lancer_unreal_script.py. Liste : variable d'environnement NETTOYAGE_LISTE (un chemin de fichier par ligne).
import os
import unreal

RACINE = "D:\\Hot Point\\HotPoint\\"
LISTE = os.environ.get("NETTOYAGE_LISTE", r"D:\Hot Point\HorsProjet\nettoyage\fichiers_unreal_a_corriger.txt")
SORTIE = os.environ.get("NETTOYAGE_SORTIE", r"D:\Hot Point\HotPoint\Saved\Claude\Nettoyage\analyse.txt")


def paquet(chemin):
    rel = chemin.replace("/", "\\")
    if rel.lower().startswith(RACINE.lower()):
        rel = rel[len(RACINE):]
    rel = rel.replace("\\", "/")
    if rel.startswith("Content/"):
        return "/Game/" + os.path.splitext(rel[len("Content/"):])[0]
    if rel.startswith("Plugins/"):
        parts = rel.split("/")           # Plugins/<Nom>/Content/...
        return "/" + parts[1] + "/" + os.path.splitext("/".join(parts[3:]))[0]
    return None


ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
ar.wait_for_completion()
opts = unreal.AssetRegistryDependencyOptions(include_soft_package_references=True, include_hard_package_references=True,
                                             include_searchable_names=False, include_soft_management_references=False,
                                             include_hard_management_references=False)
lignes = [l.strip() for l in open(LISTE, encoding="utf-8-sig") if l.strip()]
ensemble = set(paquet(l) for l in lignes)
os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
with open(SORTIE, "w", encoding="utf-8") as f:
    for l in lignes:
        p = paquet(l)
        refs = [str(r) for r in (ar.get_referencers(p, opts) or [])]
        ext = sorted(r for r in refs if r not in ensemble)
        f.write("%s\t%d refs dont %d hors liste\n" % (p, len(refs), len(ext)))
        for r in ext:
            f.write("    <- %s\n" % r)
unreal.log("NETTOYAGE analyse finie")
