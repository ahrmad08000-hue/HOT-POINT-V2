# Session Joueur (TJ1), pack de menus du createur : LES BARRES DE REGLAGE d'un ecran, une ligne par barre (type, libelle, choix ou
# bornes). Rien n'est modifie. Demande : Saved/Claude/TJ1/barres_demande.txt (un chemin d'ecran par ligne ; sans ce fichier : les
# pages image et touches du pack). Sortie : Saved/Claude/TJ1/menus_barres.txt
#   .\Tools\joueur\lancer_script.ps1 -Nom menus_04_lire_barres -Motif "TJ1 MENUS"
import io
import json
import os
import re

import unreal

from editor_toolset.toolsets.object import ObjectTools as OT

R = "/Game/UltimateMenu/UserInterface/Examples/"
NL = chr(10)
P = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Saved/Claude/TJ1/"
ECRANS = [R + "InGame/WB_PausedVideoSettings", R + "Settings/WB_TabbedVideoSettingsPanel", R + "Settings/WB_Video_VideoSettings", R + "Settings/WB_Video_GraphicSettings",
          R + "Settings/WB_PausedKeybindingsPanel", R + "Settings/WB_TabbedKeybindingsPanel", R + "Settings/WB_KeyboardBindingsPanel", R + "Settings/WB_KeyboardSoldierBindings",
          R + "Settings/WB_KeyboardCommonBindings", R + "Settings/WB_MouseSettings"]
if os.path.exists(P + "barres_demande.txt"):
    ECRANS = [l.strip() for l in io.open(P + "barres_demande.txt", encoding="utf-8-sig").read().splitlines() if l.strip()]
outil = unreal.get_default_object(unreal.UMGToolSet)
sortie = []
for chemin in ECRANS:
    wbp = unreal.EditorAssetLibrary.load_asset(chemin)
    nom = chemin.split("/")[-1]
    sortie.append("##### " + nom)
    if wbp is None:
        sortie.append("  INTROUVABLE")
        continue
    d = str(outil.call_method("GetWidgetDescription", (wbp, None, -1)))
    for m in re.finditer(r"\[\d+\] (\S+) (\S+)", d):
        classe, widget = m.group(1), m.group(2)
        w = unreal.find_object(None, "%s.%s:WidgetTree.%s" % (chemin, nom, widget))
        if w is None:
            continue
        try:
            if classe == "TextBlock":
                sortie.append("  texte %s : %s" % (widget, json.dumps(json.loads(OT.get_properties(w, ["text"])).get("text"), ensure_ascii=False)[:120]))
            elif classe == "WB_SingleSettingBar_C":
                v = json.loads(OT.get_properties(w, ["barType", "settingBar", "switcherButtons", "selectionArray", "minSliderRange", "maxSliderRange", "defaultValue",
                                                     "fractionalDigits", "keybindings", "title", "descriptionText", "currentSelectionIndex"]))
                t = v.get("barType")
                libelle = (v.get("settingBar") or {}).get("label Settings", {}).get("text")
                detail = ""
                if t == "Switcher":
                    detail = " / ".join(str(b.get("label Text")) for b in v.get("switcherButtons") or [])
                elif t == "Selector":
                    detail = "%s (indice %s)" % (json.dumps(v.get("selectionArray"), ensure_ascii=False)[:300], v.get("currentSelectionIndex"))
                elif t == "Slider":
                    detail = "%s a %s, defaut %s, %s decimales" % (v.get("minSliderRange"), v.get("maxSliderRange"), v.get("defaultValue"), v.get("fractionalDigits"))
                elif t == "Keybinding":
                    detail = json.dumps(v.get("keybindings"), ensure_ascii=False)[:400]
                sortie.append("  barre %s | %s | %s | %s | titre « %s » | %s" % (widget, t, libelle, detail, v.get("title"), str(v.get("descriptionText"))[:100]))
            elif classe == "WB_TabMenuConstructor_C":
                tout = json.loads(OT.get_properties(w, list(json.loads(OT.list_properties(w)).keys())))
                for k, v in tout.items():
                    t = json.dumps(v, ensure_ascii=False)
                    if t not in ("null", "[]", "{}", '""', "false", '"None"', "0", "0.0") and not k.lower().startswith(("slot", "navigation", "tool", "render", "cursor", "accessible")):
                        sortie.append("  onglets %s.%s = %s" % (widget, k, t[:1400]))
            elif classe.startswith("WB_") and classe.endswith("_C"):
                extra = ""
                if classe == "WB_SingleButton_C":
                    b = json.loads(OT.get_properties(w, ["buttonSettings"])).get("buttonSettings") or {}
                    extra = " | " + json.dumps({k: v for k, v in b.items() if isinstance(v, str)}, ensure_ascii=False)[:200]
                sortie.append("  element %s (%s)%s" % (widget, classe, extra))
        except Exception as e:
            sortie.append("  %s %s : ILLISIBLE %s" % (classe, widget, str(e)[:120]))
io.open(P + "menus_barres.txt", "w", encoding="utf-8", newline=NL).write(NL.join(sortie) + NL)
unreal.log_warning("TJ1 MENUS : barres lues, %d lignes : %smenus_barres.txt" % (len(sortie), P))
