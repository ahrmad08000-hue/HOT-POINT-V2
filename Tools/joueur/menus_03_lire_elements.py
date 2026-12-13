# Session Joueur (TJ1), pack de menus du createur : lit les REGLAGES DE CHAQUE ELEMENT (barres de reglage, boutons, infos du bas) des
# ecrans de pause et de reglages, tels que le pack les a poses. Rien n'est modifie. Sortie : Saved/Claude/TJ1/menus_elements.txt
#   .\Tools\joueur\lancer_script.ps1 -Nom menus_03_lire_elements -Motif "TJ1 MENUS"
import io
import json
import re

import unreal

from editor_toolset.toolsets.object import ObjectTools as OT

R = "/Game/UltimateMenu/UserInterface/"
NL = chr(10)
ECRANS = [R + "Examples/InGame/WB_PauseMenu", R + "Examples/InGame/WB_PausedSettingsPanel", R + "Examples/InGame/WB_PausedGameplaySettings",
          R + "Examples/InGame/WB_PausedAudioSettings", R + "Examples/InGame/WB_PausedVideoSettings", R + "Examples/Settings/WB_PausedKeybindingsPanel"]
CLASSES = ("WB_SingleSettingBar_C", "WB_SingleButton_C", "WB_BottomInfoConstructor_C", "WB_SettingInfo_C", "WB_SingleGridButton_C", "TextBlock")
IGNORER = ("slot", "navigation", "accessible", "tool Tip", "render", "cursor", "clipping", "flow Direction", "pixel Snapping", "is Volatile", "visibility", "is Enabled",
           "can Children", "override", "design", "category", "palette", "priority", "is Focusable", "stop Action", "color And Opacity", "foreground", "padding", "desired Focus",
           "preview", "tick Frequency", "input Action", "animation", "named Slot", "expanded In Designer", "locked In Designer", "display Label", "is Variable")
sortie = []
outil = unreal.get_default_object(unreal.UMGToolSet)
for chemin in ECRANS:
    wbp = unreal.EditorAssetLibrary.load_asset(chemin)
    nom = chemin.split("/")[-1]
    sortie.append("##### " + nom)
    d = str(outil.call_method("GetWidgetDescription", (wbp, None, -1)))
    for m in re.finditer(r"\[\d+\] (\S+) (\S+)", d):
        classe, widget = m.group(1), m.group(2)
        if classe not in CLASSES:
            continue
        w = unreal.find_object(None, "%s.%s:WidgetTree.%s" % (chemin, nom, widget))
        if w is None:
            sortie.append("  %s %s : INTROUVABLE" % (classe, widget))
            continue
        try:
            noms = [n for n in json.loads(OT.list_properties(w)).keys() if not any(n.lower().startswith(i.lower()) or i.lower() in n.lower() for i in IGNORER)]
            valeurs = json.loads(OT.get_properties(w, noms))
        except Exception as e:
            sortie.append("  %s %s : ILLISIBLE %s" % (classe, widget, str(e)[:200]))
            continue
        if classe == "TextBlock":
            sortie.append("  TextBlock %s : %s" % (widget, json.dumps(valeurs.get("text"), ensure_ascii=False)[:200]))
            continue
        sortie.append("  %s %s" % (classe, widget))
        for n in noms:
            v = json.dumps(valeurs.get(n), ensure_ascii=False)
            if v not in ("null", "[]", "{}", '""', "false", "0", "0.0"):
                sortie.append("      %s = %s" % (n, v[:1500]))
p = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/menus_elements.txt"
io.open(p, "w", encoding="utf-8", newline=NL).write(NL.join(sortie) + NL)
unreal.log_warning("TJ1 MENUS : elements lus, %d lignes : %s" % (len(sortie), p))
