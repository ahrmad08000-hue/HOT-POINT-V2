"""Points d'essai des rues (un tous les 60 m) pour controle_police_ia.py : écrit Saved/Claude/TM3/rues.json. À relancer après un changement de plan.
  python -I -B Tools/ville_neuve/rues_essai.py
"""
import json
import os
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import plan  # noqa: E402

p = plan.Plan()
p.analyser()
points = []
for t in p.troncons:
    if t.niveau not in ("SOL", "PONT"):
        continue
    dernier = -1e9
    for i, q in enumerate(t.points):
        if t.s[i] - dernier >= 60:
            points.append((t.nom, round(q[0] * 100), round(q[1] * 100), round(100 * p.relief.hauteur(q))))
            dernier = t.s[i]
with open(os.path.join(ICI, "..", "..", "Saved", "Claude", "TM3", "rues.json"), "w", encoding="utf-8") as f:
    json.dump(points, f)
print(len(points), "points de rue")
