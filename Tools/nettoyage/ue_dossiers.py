# Script Unreal (lecture seule) : dépendances entre dossiers de premier niveau (A -> B : nombre de paquets de A qui utilisent B).
import unreal
from collections import Counter
ar = unreal.AssetRegistryHelpers.get_asset_registry()
ar.search_all_assets(True)
ar.wait_for_completion()
opts = unreal.AssetRegistryDependencyOptions(include_soft_package_references=True, include_hard_package_references=True,
                                             include_searchable_names=False, include_soft_management_references=False,
                                             include_hard_management_references=False)
def haut(p):
    q = p.split("/")
    return "/" + q[1] + "/" + q[2] if q[1] == "Game" and len(q) > 2 else "/" + q[1]
paires = Counter()
for a in ar.get_all_assets():
    p = str(a.package_name)
    h = haut(p)
    if h.startswith("/Engine") or not (h.startswith("/Game") or h.startswith("/NarrativePro") or h.startswith("/Drift") or h.startswith("/DVK")):
        continue
    for d in set(str(x) for x in (ar.get_dependencies(p, opts) or [])):
        hd = haut(d)
        if hd != h:
            paires[(h, hd)] += 1
open("D:/Hot Point/HotPoint/Saved/Claude/Nettoyage/dossiers_deps.txt", "w", encoding="utf-8").write(chr(10).join("%s\t%s\t%d" % (a, b, n) for (a, b), n in sorted(paires.items())))
unreal.log("NETTOYAGE dossiers fini")
