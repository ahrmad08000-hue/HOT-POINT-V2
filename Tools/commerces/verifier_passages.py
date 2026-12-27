"""27/12 : un corps de joueur (68 cm de large, 1,76 m) passe-t-il partout où le braquage de la banque le demande ? À lancer après tout
changement du mobilier. En jeu, sans fenêtre, 45 s ; rend 1 si un passage est bouché.

  python -I -B Tools/commerces/verifier_passages.py
"""
import json
import math
import os
import subprocess
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "seances").replace("\\", "/")
# BANQUE_1 dans la ville (Lieux_VilleNeuve.csv) ; chemins dans le repère du lieu (x vers la façade)
X0, Y0, LACET = -537.9, -96.7, 92.0
CHEMINS = {
    "entrée, passage privé": [(14, 0), (11.5, 6.9), (6.5, 6.9), (3.0, 6.9), (-0.45, 7.4)],
    "bureau du directeur, tiroir du code": [(-0.45, 7.4), (-0.45, 10.6), (-1.0, 14.4), (-3.6, 14.6)],
    "porte de service": [(-17.2, 13.1), (-8.0, 13.1), (-8.0, 7.6), (-0.45, 7.4)],
    "bureaux, porte ronde": [(-0.45, 7.4), (-2.0, 2.0), (-6.9, 0.0)],
    "coffres de gauche": [(-9.6, 0.0), (-9.6, -1.0), (-11.7, -1.6), (-11.7, -3.2), (-14.6, -3.2)],
    "coffres de droite": [(-9.6, 0.0), (-9.96, 3.2), (-12.35, 3.2), (-13.6, 3.2)],
}
SCRIPT = """import unreal, math, json
w = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
X0, Y0, l, CH = %r, %r, math.radians(%r), json.loads(%r)
c, s = math.cos(l), math.sin(l)
def P(q): return unreal.Vector((X0 + c*q[0] - s*q[1])*100, (Y0 + s*q[0] + c*q[1])*100, 112)
ign, r = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Pawn), []
for n, pts in CH.items():
    for a, b in zip(pts, pts[1:]):
        h = unreal.SystemLibrary.capsule_trace_single(w, P(a), P(b), 34.0, 88.0, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ign, unreal.DrawDebugTrace.NONE, True)
        if h:
            t = h.to_tuple()
            m = [v.get_editor_property("static_mesh") for v in t if isinstance(v, unreal.StaticMeshComponent)]
            X, Y = t[4].x/100 - X0, t[4].y/100 - Y0
            r.append("BOUCHÉ %%s : %%s -> %%s par %%s en (%%.2f, %%.2f)" %% (n, a, b, m[0].get_name() if m and m[0] else "?", c*X + s*Y, -s*X + c*Y))
        else:
            r.append("libre %%s : %%s -> %%s" %% (n, a, b))
open(%r, "w", encoding="utf-8").write("\\n".join(r) + "\\nFIN")
"""


def main():
    os.makedirs(SORTIE, exist_ok=True)
    script, bilan, seance = (f"{SORTIE}/{n}" for n in ("passages.py", "passages.txt", "passages.json"))
    if os.path.exists(bilan):
        os.remove(bilan)
    open(script, "w", encoding="utf-8").write(SCRIPT % (X0, Y0, LACET, json.dumps(CHEMINS), bilan))
    a = math.radians(LACET)
    json.dump([["voler"], ["aller", X0 - 2 * math.cos(a), Y0 - 2 * math.sin(a), 2.0, 0, LACET], ["attendre", 5], ["cmd", f'py "{script}"'],
               ["attendre_fin", bilan, 15]], open(seance, "w"))
    subprocess.run([sys.executable, "-I", "-B", os.path.join(RACINE, "Tools", "joueur", "seance_photos.py"), seance, "passages"])
    sys.stdout.reconfigure(encoding="utf-8")
    texte = open(bilan, encoding="utf-8").read() if os.path.exists(bilan) else "BOUCHÉ : aucun relevé"
    print(texte)
    return int("BOUCHÉ" in texte)


if __name__ == "__main__":
    sys.exit(main())
