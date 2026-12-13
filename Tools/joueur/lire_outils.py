# Session Joueur (TJ1) : ecrit la liste des fonctions des outils d'edition sans ecran (ecrans UMG, graphes de Blueprint), pour savoir
# ce qu'un script peut faire. Rien n'est modifie. Sortie : Saved/Claude/TJ1/outils.txt
import inspect
import io

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

NL = chr(10)
s = []
outil = unreal.get_default_object(unreal.UMGToolSet)
s.append("##### UMGToolSet (call_method)")
for n in sorted(dir(unreal.UMGToolSet)):
    if not n.startswith("_"):
        try:
            d = (getattr(unreal.UMGToolSet, n).__doc__ or "").strip().split(NL)
            s.append("  %s :: %s" % (n, " / ".join(x.strip() for x in d[:6])[:420]))
        except Exception as e:
            s.append("  %s :: ? %s" % (n, e))
s.append("##### BlueprintGraphEditor")
for n in sorted(dir(unreal.BlueprintGraphEditor)):
    if not n.startswith("_"):
        d = (getattr(unreal.BlueprintGraphEditor, n).__doc__ or "").strip().split(NL)
        s.append("  %s :: %s" % (n, " / ".join(x.strip() for x in d[:4])[:300]))
s.append("##### BlueprintTools")
for n, f in inspect.getmembers(BT):
    if not n.startswith("_") and callable(f):
        try:
            s.append("  %s%s" % (n, str(inspect.signature(f))[:260]))
        except Exception:
            s.append("  " + n)
s.append("##### BlueprintEditorLibrary")
for n in sorted(dir(unreal.BlueprintEditorLibrary)):
    if not n.startswith("_"):
        s.append("  " + n)
p = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/outils.txt"
io.open(p, "w", encoding="utf-8", newline=NL).write(NL.join(s) + NL)
unreal.log_warning("TJ1 OUTILS : %d lignes : %s" % (len(s), p))
