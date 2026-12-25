"""TG1 : relevé des murs de la rue modèle (éditeur ouvert, lecture seule) : tous les 0,5 m, de chaque côté, à 0,9 / 2,2 / 4,5 / 7 m du sol :
distance à l'axe, normale et pièce touchée. Écrit Saved/Claude/TG1/murs.json."""
import json
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
D = os.path.join(RACINE, "Saved", "Claude", "TG1")
L = json.load(open(os.path.join(D, "sol.json")))["lignes"]
monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
IGNORES = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if a.get_actor_label() == "VN_RueModele"]   # relançable
sortie, noms = [], {}
for l in L:
    for cote in (1, -1):
        n = (-l["u"][1] * cote, l["u"][0] * cote)
        for h in (0.9, 2.2, 4.5, 7.0):
            a = unreal.Vector(l["x"] * 100, l["y"] * 100, (l["z"] + h) * 100)
            b = unreal.Vector(a.x + n[0] * 1200, a.y + n[1] * 1200, a.z)
            r = unreal.SystemLibrary.line_trace_single(monde, a, b, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, IGNORES,
                                                       unreal.DrawDebugTrace.NONE, True)
            t = r.to_tuple() if r else None
            if t and t[0]:
                c = t[10]
                sm = c.get_editor_property("static_mesh") if isinstance(c, unreal.StaticMeshComponent) else None
                nom = sm.get_name() if sm else str(c)
                sortie.append([l["s"], cote, h, round(t[3] / 100, 3), round(t[7].x, 3), round(t[7].y, 3), noms.setdefault(nom, len(noms))])
json.dump(dict(noms=list(noms), murs=sortie), open(os.path.join(D, "murs.json"), "w"))
unreal.log_warning(f"TG1 murs : {len(sortie)} touches, {list(noms)}")
