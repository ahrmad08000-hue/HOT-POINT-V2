# Script Unreal (lecture seule) après la quarantaine : (1) chaque paquet atteint existe encore ; (2) chaque dépendance d'un paquet
# atteint existe ; (3) la carte du jeu se charge. Sortie : Saved/Claude/Nettoyage/verification.txt. Les messages « introuvable » du
# journal (Saved/Claude/Nettoyage/ue_verifier.log) sont relus ensuite par S18.
import os
import unreal

N = "D:/Hot Point/HotPoint/Saved/Claude/Nettoyage"
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
ar.wait_for_completion()
presents = set(str(p.package_name) for p in ar.get_all_assets())
att = [l for l in open(N + "/atteignables.txt", encoding="utf-8").read().split(chr(10)) if l]
manquants = [p for p in att if p not in presents and p.startswith("/Game/")]
opts = unreal.AssetRegistryDependencyOptions(include_soft_package_references=False, include_hard_package_references=True,
                                             include_searchable_names=False, include_soft_management_references=False,
                                             include_hard_management_references=False)
deps_manquantes = set()
for p in att:
    if p not in presents:
        continue
    for d in ar.get_dependencies(p, opts) or []:
        d = str(d)
        if d.startswith("/Game/") and d not in presents:
            deps_manquantes.add(d + "  <- " + p)
carte = "/Game/VilleNeuve/L_VilleNeuve"
ok = False
try:
    ok = bool(unreal.EditorLoadingAndSavingUtils.load_map(carte))
except Exception as e:
    unreal.log_warning("NETTOYAGE carte : %s" % e)
lignes = ["paquets atteints manquants : %d" % len(manquants)] + manquants[:200]
lignes += ["dépendances dures manquantes : %d" % len(deps_manquantes)] + sorted(deps_manquantes)[:200]
lignes += ["carte %s chargée : %s" % (carte, ok)]
open(N + "/verification.txt", "w", encoding="utf-8").write(chr(10).join(lignes))
unreal.log("NETTOYAGE verification : %d manquants, %d deps manquantes, carte %s" % (len(manquants), len(deps_manquantes), ok))
