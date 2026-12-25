"""TG1 : relevé du sol de la rue modèle dans l'éditeur ouvert (MCP) : hauteurs et objets touchés, sur un quadrillage qui suit la rue
(0,5 m le long, 0,25 m en travers). Rien n'est modifié. Écrit Saved/Claude/TG1/sol.json, lu par Tools/facades/rue_modele.py."""
import json
import math
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
RUE, PAS_S, PAS_D, DEMI = "VIEILLE_VILLE_004", 0.5, 0.25, 7.0
g = json.load(open(os.path.join(RACINE, "Data", "VilleNeuve", "Graphe_VilleNeuve.json"), encoding="utf-8"))
P = next(t for t in g["troncons"] if t["nom"] == RUE)["points"]
S = [0.0]
for a, b in zip(P, P[1:]):
    S.append(S[-1] + math.dist(a[:2], b[:2]))


def axe(s):
    for i in range(len(P) - 1):
        if S[i + 1] >= s or i == len(P) - 2:
            k = (s - S[i]) / (S[i + 1] - S[i])
            return [P[i][j] + (P[i + 1][j] - P[i][j]) * k for j in range(3)]


def main():
    monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    IGNORES = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if a.get_actor_label() == "VN_RueModele"]   # relançable
    lignes, noms = [], {}
    for i in range(int(S[-1] / PAS_S)):
        s = i * PAS_S
        x, y, z = axe(s)
        a, b = axe(max(0.0, s - 2.0)), axe(min(S[-1], s + 2.0))
        n = math.dist(a[:2], b[:2])
        u = ((b[0] - a[0]) / n, (b[1] - a[1]) / n)
        rang = []
        for j in range(int(2 * DEMI / PAS_D) + 1):
            d = -DEMI + j * PAS_D
            px, py = (x - u[1] * d) * 100, (y + u[0] * d) * 100
            h = unreal.SystemLibrary.line_trace_single(monde, unreal.Vector(px, py, z * 100 + 230), unreal.Vector(px, py, z * 100 - 250),
                                                       unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, IGNORES, unreal.DrawDebugTrace.NONE, True)
            t = h.to_tuple() if h else None
            if not t or not t[0]:
                rang.append(None)
                continue
            c = t[10]
            sm = c.get_editor_property("static_mesh") if isinstance(c, unreal.StaticMeshComponent) else None
            nom = sm.get_name() if sm else str(c)
            rang.append([round(t[4].z / 100, 3), noms.setdefault(nom, len(noms))])
        lignes.append(dict(s=s, x=round(x, 3), y=round(y, 3), z=round(z, 3), u=[round(v, 5) for v in u], h=rang))
    os.makedirs(os.path.join(RACINE, "Saved", "Claude", "TG1"), exist_ok=True)
    json.dump(dict(pas_s=PAS_S, pas_d=PAS_D, demi=DEMI, noms=list(noms), lignes=lignes),
              open(os.path.join(RACINE, "Saved", "Claude", "TG1", "sol.json"), "w"))
    unreal.log_warning(f"TG1 releve : {len(lignes)} rangs, objets {list(noms)[:40]}")


main()
