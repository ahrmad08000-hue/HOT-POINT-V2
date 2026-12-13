# Session Joueur (TJ1), defaut n° 7 : un message en anglais reste affiche en permanence sur l'ecran de jeu du pack
# (« PRESS TAB TO OPEN THE ASSISTANT WIDGET », ecrit de bas en haut sur le bord gauche). Notre jeu est en francais et la touche
# du pack reste active sans ce rappel : le texte est replie (il n'est pas supprime, pour ne casser aucun lien du pack).
# Sans danger si rejoue.
import unreal

ECRAN = "/Game/RPG_Engine/UI/Widgets/Panels/Container/WB_Gameplay_Container"


def log(m):
    unreal.log_warning("TJ1 CORRECTION 7 : " + m)


wbp = unreal.EditorAssetLibrary.load_asset(ECRAN)
texte = unreal.find_object(None, ECRAN + ".WB_Gameplay_Container:WidgetTree.TextBlock_109")
vert = False
if not wbp or not texte:
    log("ecran ou texte introuvable (ecran %s, texte %s)" % (bool(wbp), bool(texte)))
elif "PRESS TAB" not in str(texte.get_editor_property("text")):
    log("le texte TextBlock_109 n'est plus le message attendu (« %s ») : rien de fait" % str(texte.get_editor_property("text"))[:60])
elif texte.get_editor_property("visibility") == unreal.SlateVisibility.COLLAPSED:
    log("message deja replie : rien a faire")
    vert = True
else:
    texte.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    ok = unreal.get_default_object(unreal.UMGToolSet).call_method("CompileWidgetBlueprint", (wbp,))
    log("message replie ; compilation de l'ecran : %s" % ok)
    unreal.EditorAssetLibrary.save_loaded_asset(wbp, False)
    vert = True
log("FINI " + ("vert" if vert else "ROUGE"))
