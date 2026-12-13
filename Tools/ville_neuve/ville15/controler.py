"""S9, 13/11 soir : contrôle du brouillon de la ville à 1,5 km² avec le vrai plan.py, SANS toucher Data/VilleNeuve ni
Saved/Claude/TM3 : le module est chargé avec DATA et SORTIE pointés sur ./donnees et ./sortie. Écrit sortie/plan.svg, plan.txt,
et (avec --lieux) donnees/Lieux_VilleNeuve.csv et donnees/Graphe_VilleNeuve.json."""
import os
import sys
import types

ICI = os.path.dirname(os.path.abspath(__file__))
OUTILS = r"D:\Hot Point\HotPoint\Tools\ville_neuve"
sys.path.insert(0, OUTILS)
src = open(os.path.join(OUTILS, "plan.py"), encoding="utf-8").read()
for a, b in (('DATA = os.path.join(RACINE, "Data", "VilleNeuve")', f'DATA = r"{os.path.join(ICI, "donnees")}"'),
             ('SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3")', f'SORTIE = r"{os.path.join(ICI, "sortie")}"'),
             # règles de la nouvelle ville (à reporter dans plan.py le jour de la bascule) : GAME_DESIGN §2 (1,5 km², 1,35 à
             # 1,65) et lieux de S13 (13/11, 19 h 50 : hypermarchés retirés, marché couvert et gare, 4 supérettes)
             ('AIRE_JEU_KM2 = (1.8, 2.2)', 'AIRE_JEU_KM2 = (1.35, 1.65)'),
             ('"SUPERETTE": 3, "MAISON": 3', '"SUPERETTE": 4, "MAISON": 3'),
             ('"SNACK": 1, "HYPERMARCHE": 2}', '"SNACK": 1, "MARCHE": 1, "GARE": 1}')):
    assert src.count(a) == 1, a
    src = src.replace(a, b)
m = types.ModuleType("plan")
m.__file__ = os.path.join(OUTILS, "plan.py")
sys.modules["plan"] = m
exec(compile(src, m.__file__, "exec"), m.__dict__)
sys.exit(m.main())
