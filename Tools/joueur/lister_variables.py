# TJ1 : liste les variables et les fonctions d'un Blueprint dont le nom contient un des mots demandes (sans ecran, rien n'est modifie).
# Demande : Saved/Claude/TJ1/lister_demande.txt : « chemin | mot1, mot2 ». Sortie : Saved/Claude/TJ1/lister_sortie.txt
import io

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT

NL = chr(10)
P = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/"
sortie = []
for ligne in io.open(P + "lister_demande.txt", encoding="utf-8-sig").read().splitlines():
    if not ligne.strip():
        continue
    chemin, _, mots = [x.strip() for x in ligne.partition("|")]
    mots = [m.strip().lower() for m in mots.split(",") if m.strip()]
    bp = unreal.EditorAssetLibrary.load_asset(chemin)
    if not bp:
        sortie.append("## %s introuvable" % chemin)
        continue
    cdo = unreal.get_default_object(bp.generated_class())
    sortie.append("## " + chemin.split("/")[-1])
    for v in BT.list_variables(bp):
        try:
            n = str(v.get_editor_property("name")) if not isinstance(v, str) else v
        except Exception:
            n = str(v)
        if any(m in n.lower() for m in mots):
            try:
                val = str(cdo.get_editor_property(n))[:140]
            except Exception:
                val = "illisible"
            sortie.append("VAR %s = %s" % (n, val))
    for f in BT.list_functions(bp):
        try:
            n = str(f.get_editor_property("name"))
        except Exception:
            n = str(f)
        if any(m in n.lower() for m in mots):
            sortie.append("FCT " + n[:160])
io.open(P + "lister_sortie.txt", "w", encoding="utf-8").write(NL.join(sortie) + NL)
unreal.log_warning("TJ1 LISTER : FINI, %d lignes" % len(sortie))
