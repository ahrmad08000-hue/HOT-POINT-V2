"""TG1 : les grands pans de mur nus de la rue modèle (coins d'îlots, SM_VN_Batiments_*) : étendue de chaque pan (éditeur ouvert, lecture
seule). Écrit Saved/Claude/TG1/pans.json : origine, normale, et par tranche de 0,5 m la hauteur couverte."""
import json
import math
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
D = os.path.join(RACINE, "Saved", "Claude", "TG1")
S, M = json.load(open(os.path.join(D, "sol.json"))), json.load(open(os.path.join(D, "murs.json")))
monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
IGNORES = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if a.get_actor_label() == "VN_RueModele"]   # relançable
L = {l["s"]: l for l in S["lignes"]}


def tir(a, b):
    r = unreal.SystemLibrary.line_trace_single(monde, unreal.Vector(*[v * 100 for v in a]), unreal.Vector(*[v * 100 for v in b]),
                                               unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, IGNORES, unreal.DrawDebugTrace.NONE, True)
    t = r.to_tuple() if r else None
    if not t or not t[0]:
        return None
    c = t[10]
    sm = c.get_editor_property("static_mesh") if isinstance(c, unreal.StaticMeshComponent) else None
    return (t[4].x / 100, t[4].y / 100, t[4].z / 100), (t[7].x, t[7].y, t[7].z), sm.get_name() if sm else "?"


pans = []
for s, cote, h, d, nx, ny, n in M["murs"]:
    if not M["noms"][n].startswith("SM_VN_Batiments") or h != 4.5 or s < 46:
        continue
    l = L[s]
    p = (l["x"] - l["u"][1] * cote * d, l["y"] + l["u"][0] * cote * d)
    if any(abs((p[0] - q["o"][0]) * q["n"][0] + (p[1] - q["o"][1]) * q["n"][1]) < 0.25 and nx * q["n"][0] + ny * q["n"][1] > 0.98 for q in pans):
        continue
    pans.append(dict(s=s, cote=cote, o=[p[0], p[1], l["z"]], n=[nx, ny]))
for q in pans:
    (ox, oy, oz), (nx, ny) = q["o"], q["n"]
    tx, ty = -ny, nx
    q["tranches"] = {}
    for i in range(-32, 33):
        u, haut, bas = i * 0.5, None, None
        for k in range(1, 40):
            z = oz + k * 0.5
            r = None
            for recul in (0.9,):          # plus près, on verrait le mur caché derrière une devanture
                a = (ox + tx * u + nx * recul, oy + ty * u + ny * recul, z)
                r = tir(a, (a[0] - nx * (recul + 0.15), a[1] - ny * (recul + 0.15), z))
                if r and r[2].startswith("SM_VN_Batiments"):
                    break
            if r and r[2].startswith("SM_VN_Batiments") and r[1][0] * nx + r[1][1] * ny > 0.98:
                haut = z
                bas = z if bas is None else bas
        if haut is not None:
            q["tranches"][str(u)] = [round(bas, 2), round(haut, 2)]
json.dump(pans, open(os.path.join(D, "pans.json"), "w"))
for q in pans:
    c = [float(u) for u in q["tranches"]]
    unreal.log_warning(f"TG1 pan s={q['s']} cote={q['cote']} n={q['n']} sol={q['o'][2]:.1f} u={min(c)}..{max(c)} haut={[v[1] for v in q['tranches'].values()][::3]}" if c else f"TG1 pan vide {q['s']}")
