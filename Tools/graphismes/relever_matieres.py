"""TG3 (26/12) : relevé de toutes les matières posées dans L_VilleNeuve : relief, brillance, métal branchés ou non. Lecture seule.
Éditeur ouvert (MCP), carte vide suffisante. Écrit Saved/Claude/TG3/matieres.csv (les plus employées d'abord : nombre de paquets qui s'en servent)."""
import csv
import unreal

R, E, M, P = unreal.AssetRegistryHelpers.get_asset_registry(), unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.MaterialProperty
OPT = unreal.AssetRegistryDependencyOptions(include_soft_package_references=False, include_hard_package_references=True)
CARTE = "/Game/VilleNeuve/L_VilleNeuve"


def suite(p):
    return [str(d) for d in (R.get_dependencies(p, OPT) or []) if str(d).startswith("/Game/")]


R.search_all_assets(True)
a_voir = [CARTE] + [str(a.package_name) for a in R.get_assets_by_path("/Game/__ExternalActors__/VilleNeuve", True)]
vus, emplois = set(a_voir), {}
while a_voir:
    p = a_voir.pop()
    for d in suite(p):
        emplois[d] = emplois.get(d, 0) + 1
        if d not in vus:
            vus.add(d)
            a_voir.append(d)
bases, instances = {}, {}
for p in vus:
    for a in R.get_assets_by_package_name(p):
        c = str(a.asset_class_path.asset_name)
        if c == "Material":
            bases[p] = emplois.get(p, 0)
        elif c == "MaterialInstanceConstant":
            instances[p] = emplois.get(p, 0)
lignes, k = [], 0
for p, n in sorted(bases.items(), key=lambda x: -x[1]):
    m = E.load_asset(p)
    if m is None:
        continue
    def branche(prop):
        return int(M.get_material_property_input_node(m, prop) is not None)
    lignes.append([p, n, str(m.get_editor_property("material_domain")).split(".")[-1].split(":")[0], str(m.get_editor_property("blend_mode")).split(".")[-1].split(":")[0],
                   str(m.get_editor_property("shading_model")).split(".")[-1].split(":")[0], branche(P.MP_BASE_COLOR), branche(P.MP_NORMAL), branche(P.MP_ROUGHNESS), branche(P.MP_METALLIC),
                   int(m.get_editor_property("use_material_attributes"))])
    k += 1
    if k % 40 == 0:
        unreal.SystemLibrary.collect_garbage()
with open(unreal.Paths.project_saved_dir() + "Claude/TG3/matieres.csv", "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["matiere", "emplois", "domaine", "melange", "modele", "couleur", "relief", "brillance", "metal", "attributs"])
    w.writerows(lignes)
unreal.log_warning("TG3 matieres : %d matieres, %d instances, %d paquets lus" % (len(lignes), len(instances), len(vus)))
