"""Ciel Good SKY (S15, 13/11) : relève les réglages et fonctions du Blueprint BP_GoodSkyV3 et les noms des énumérations, pour
le branchement par HotPointCiel (sans ouvrir la carte ni essayer le pack : lecture des métadonnées seulement).

  python -I Tools/style/lancer.py lire_goodsky      -> Saved/Claude/S15/goodsky.json
"""
import json
import os

import unreal

SORTIE = os.path.join(unreal.Paths.project_saved_dir(), "Claude", "S15", "goodsky.json")
res = {"proprietes": {}, "fonctions": [], "enums": {}}
classe = unreal.load_class(None, "/Game/GoodSkyV3/Blueprints/BP_GoodSkyV3.BP_GoodSkyV3_C")
cdo = unreal.get_default_object(classe) if classe else None
if cdo:
    for nom in dir(cdo):
        if nom.startswith("_"):
            continue
        try:
            v = cdo.get_editor_property(nom)
        except Exception:
            continue
        res["proprietes"][nom] = repr(v)[:160]
    fonctions = []
    for n in dir(cdo):
        if n.startswith("_") or n in res["proprietes"]:
            continue
        try:
            if callable(getattr(cdo, n, None)):
                fonctions.append(n)
        except Exception:
            continue
    res["fonctions"] = fonctions
for e in ("E_GoodSky_CloudCoverage", "E_GoodSky_Preset", "E_GoodSky_SkyEffect", "E_GoodSky_CloudStyle", "E_GoodSky_SunDirection",
          "E_GoodSky_MoonPositionMode", "E_GoodSky_MeshType"):
    en = unreal.load_asset(f"/Game/GoodSkyV3/Resources/Data/Enums/{e}")
    if en:
        try:
            res["enums"][e] = {str(k): str(v) for k, v in en.get_editor_property("display_name_map").items()}
        except Exception as x:
            res["enums"][e] = {"?": str(x)}
os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
json.dump(res, open(SORTIE, "w", encoding="utf-8"), indent=1, ensure_ascii=False)
unreal.log(f"TSA goodsky : {len(res['proprietes'])} propriétés, {len(res['fonctions'])} fonctions -> {SORTIE}")
