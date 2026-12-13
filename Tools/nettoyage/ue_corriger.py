# Script Unreal : retire des 3 assets gardés l'élément (acteur, widget, texte) qui porte le motif. Sans écrire le mot.
# Lancé par lancer_unreal_script.py ue_corriger. Journal : Saved/Claude/Nettoyage/corriger.txt
import os
import re
import unreal

MOTS = r"D:\Hot Point\HorsProjet\nettoyage\mots_interdits.txt"
SORTIE = r"D:\Hot Point\HotPoint\Saved\Claude\Nettoyage\corriger.txt"
CARTES = os.environ.get("NETTOYAGE_CARTES", "/Game/Modular_Police/Maps/Preview_Presets;/Game/Soldier_03/Maps/Presentation_Scene").split(";")
WIDGET = os.environ.get("NETTOYAGE_WIDGET", "/Game/EasyGameUI/EasySystemMenus/WBP_EasyMainMenu")

motifs = [l.strip() for l in open(MOTS, encoding="utf-8-sig") if l.strip() and not l.startswith("#")]
RX = re.compile("|".join("(?:%s)" % m for m in motifs), re.I)
out = []


def note(s):
    out.append(RX.sub("***", str(s)))
    unreal.log("NETTOYAGE " + RX.sub("***", str(s)))


def texte_de(objet, noms):
    r = []
    for n in noms:
        try:
            v = objet.get_editor_property(n)
            r.append(str(v))
        except Exception:
            pass
    return " ".join(r)


# ---- cartes ----
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for carte in CARTES:
    try:
        unreal.EditorLoadingAndSavingUtils.load_map(carte)
        a_detruire = []
        for a in eas.get_all_level_actors():
            s = [a.get_name(), a.get_actor_label(), str(a.get_folder_path())]
            for c in a.get_components_by_class(unreal.ActorComponent):
                s.append(c.get_name())
                if isinstance(c, unreal.TextRenderComponent):
                    s.append(texte_de(c, ["text"]))
            if RX.search(" ".join(s)):
                a_detruire.append(a)
        note("%s : %d acteurs à retirer" % (carte, len(a_detruire)))
        for a in a_detruire:
            note("  retire %s (%s)" % (a.get_actor_label(), a.get_class().get_name()))
            eas.destroy_actor(a)
        unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    except Exception as e:
        note("ERREUR carte %s : %s" % (carte, e))

# ---- widget ----
try:
    wb = unreal.load_asset(WIDGET)
    note("widget chargé : %s" % wb.get_class().get_name())
    arbre = None
    for nom in ("widget_tree", "WidgetTree"):
        try:
            arbre = wb.get_editor_property(nom)
            break
        except Exception as e:
            note("  pas d'accès %s : %s" % (nom, e))
    if arbre is not None:
        note("arbre : %s ; méthodes : %s" % (arbre.get_class().get_name(), [m for m in dir(arbre) if "widget" in m.lower()][:25]))
        try:
            tous = arbre.get_editor_property("all_widgets")
        except Exception:
            tous = None
        if tous is None:
            tous = []
        for w in tous:
            s = w.get_name() + " " + texte_de(w, ["text", "text_prop", "tool_tip_text"])
            if RX.search(s):
                note("  widget concerné : %s (%s)" % (w.get_name(), w.get_class().get_name()))
except Exception as e:
    note("ERREUR widget : %s" % e)

os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
open(SORTIE, "w", encoding="utf-8").write("\n".join(out))
unreal.log("NETTOYAGE corriger fini")
