# TJ1 (15/11) : lit, sans rien modifier, les reglages de cadence des armes a feu du pack (fiches « ClarInfo » du pistolet et du fusil).
#   .\Tools\joueur\lancer_script.ps1 -Nom lire_cadences -Motif "TJ1 CADENCES"
import json

import unreal

from editor_toolset.toolsets.object import ObjectTools as OT

D = "/Game/RPG_Engine/World/Blueprints/Data/Assets/ClarInfo/Weapon/"
for nom in ("DA_CL_Pistol_1", "DA_CL_Rifle"):
    a = unreal.EditorAssetLibrary.load_asset(D + nom)
    if not a:
        unreal.log_warning("TJ1 CADENCES : %s introuvable" % nom)
        continue
    cles = list(json.loads(OT.list_properties(a)).keys())
    vals = json.loads(OT.get_properties(a, cles))
    unreal.log_warning("TJ1 CADENCES : %s (%s) : %d proprietes : %s" % (nom, a.get_class().get_name(), len(cles), ", ".join(cles)[:900]))
    for c in cles:
        if any(m in c.lower() for m in ("rate", "fire", "speed", "delay", "rpm", "mode", "auto", "shot", "interval", "time")):
            unreal.log_warning("TJ1 CADENCES : %s . %s = %s" % (nom, c, json.dumps(vals.get(c))[:300]))
unreal.log_warning("TJ1 CADENCES : FINI")
