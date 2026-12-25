"""TG1 : aperçu Blender des pièces refaites (plantes, fonte), côte à côte : Saved/Claude/TF1/rendu_plantes.png.
  FAC_SEULES="Lierre,..." blender.exe -b --factory-startup --python Tools/facades/apercu_plantes.py"""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit as K  # noqa: E402
objets, infos = K.construire()
x = 0.0
for nom, ob in objets.items():
    b = infos[nom]["boite"]
    ob.location, ob.hide_render = (x - b[0], 0.0, 0.0), False
    x += b[3] - b[0] + 0.35
K.decor()
K.rendre("plantes", (x / 2, -x * 0.62, 1.9), (x / 2, 0.0, 1.15), focale=24.0, echantillons=32)
