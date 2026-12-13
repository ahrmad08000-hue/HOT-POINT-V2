# Session Joueur (TJ1), pack de menus du createur : les TEXTES des onglets d'un panneau a onglets (WB_TabMenuConstructor) et de ses
# boutons, pour savoir quoi traduire. Rien n'est modifie. Sortie au journal (« TJ1 MENUS »).
#   .\Tools\joueur\lancer_script.ps1 -Nom menus_05_lire_onglets -Motif "TJ1 MENUS"
import json

import unreal

from editor_toolset.toolsets.object import ObjectTools as OT

R = "/Game/UltimateMenu/UserInterface/Examples/"
ECRANS = [(R + "Settings/WB_PausedKeybindingsPanel", "WB_TabMenuConstructor"), (R + "Settings/WB_PausedKeybindingsPanel", "WB_SingleButton"),
          (R + "InGame/WB_PausedVideoSettings", "WB_TabMenuConstructor"), (R + "Settings/WB_KeyboardBindingsPanel", "WB_TabMenuConstructor")]


def feuilles(v, chemin=""):
    if isinstance(v, dict):
        for k, x in v.items():
            yield from feuilles(x, chemin + "/" + k)
    elif isinstance(v, list):
        for i, x in enumerate(v):
            yield from feuilles(x, chemin + "[%d]" % i)
    elif isinstance(v, str) and v not in ("None", "") and not v.startswith(("/", "UseColor", "NoTile", "NoMirror", "FullColor", "HalfHeight", "Image", "HAlign", "VAlign", "../")):
        yield chemin, v


for chemin, nom in ECRANS:
    w = unreal.find_object(None, "%s.%s:WidgetTree.%s" % (chemin, chemin.split("/")[-1], nom)) if unreal.EditorAssetLibrary.load_asset(chemin) else None
    if w is None:
        unreal.log_warning("TJ1 MENUS : %s.%s introuvable" % (chemin.split("/")[-1], nom))
        continue
    tout = json.loads(OT.get_properties(w, [k for k in json.loads(OT.list_properties(w)).keys() if k in ("buttons", "buttonSettings", "panelsPerButtons")]))
    for c, v in feuilles(tout):
        unreal.log_warning("TJ1 MENUS : %s.%s %s = %s" % (chemin.split("/")[-1], nom, c[-70:], v[:80]))
