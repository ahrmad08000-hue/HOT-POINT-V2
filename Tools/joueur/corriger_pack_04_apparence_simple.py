# TJ1 (14/11) : correction n° 4 du pack RPG_Engine : le corps du joueur restait fige bras ecartes.
# Constat (captures de 15 h 20 et 15 h 31) : le joueur avance mais son corps bleu ne s'anime pas. Cause prouvee en jeu : le plan d'animation
# du corps (ABP_GenericRetarget) recopie l'animation du mannequin cache par un reciblage choisi par etiquette (IKRetargeter) ; avec
# l'apparence de depart du joueur (DA_CS_UE5_Blue, corps fabrique par Mutable), ce reglage est vide en 5.8 ; redonne a la main
# (OnSkinChangedUpdateRetargetTag « RTG_UEFN_to_UE5_Mannequin »), le corps s'anime aussitot (capture ScreenShot00009).
# Correction : l'apparence de depart du joueur (« Start Character Skin » du composant principal de BP_RPG_Character) devient
# DA_CS_UE5_Blue_AI : le MEME corps bleu du pack (SKM_Manny_Base) en maillage simple, chemin ou le pack pose le reciblage juste apres
# avoir pose le maillage. Le chemin Mutable du pack reste a reparer si on veut un jour ses apparences fabriquees.
# Notre copie seulement. Revenir en arriere : remettre DA_CS_UE5_Blue. Sans ecran. Journal : « TJ1 CORR4 ».
import unreal

R = "/Game/RPG_Engine/"


def log(t):
    unreal.log_warning("TJ1 CORR4 : " + t)


skin = unreal.EditorAssetLibrary.load_asset(R + "World/Blueprints/Data/Assets/Total/Skins/UE5/DA_CS_UE5_Blue_AI")
sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
lib = unreal.SubobjectDataBlueprintFunctionLibrary
main = unreal.EditorAssetLibrary.load_asset(R + "Character/Blueprints/Components/BP_MainComponent").generated_class()
perso = unreal.EditorAssetLibrary.load_asset(R + "Character/Blueprints/BP_RPG_Character")
vert = False
for h in sub.k2_gather_subobject_data_for_blueprint(perso):
    comp = lib.get_object(sub.k2_find_subobject_data_from_handle(h))
    if comp and unreal.MathLibrary.class_is_child_of(comp.get_class(), main):
        avant = comp.get_editor_property("Start Character Skin")
        comp.set_editor_property("Start Character Skin", skin)
        unreal.BlueprintEditorLibrary.compile_blueprint(perso)
        break
for h in sub.k2_gather_subobject_data_for_blueprint(perso):
    comp = lib.get_object(sub.k2_find_subobject_data_from_handle(h))
    if comp and unreal.MathLibrary.class_is_child_of(comp.get_class(), main):
        apres = comp.get_editor_property("Start Character Skin")
        armes = len(comp.get_editor_property("StartupWeapon"))
        log("Start Character Skin : %s -> %s ; armes de depart toujours la : %d" % (avant.get_name() if avant else None, apres.get_name() if apres else None, armes))
        vert = apres == skin and armes == 2
        break
if vert:
    unreal.EditorAssetLibrary.save_loaded_asset(perso, False)
    log("BP_RPG_Character enregistre")
log("FINI " + ("vert" if vert else "ROUGE"))
