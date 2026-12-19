"""T10 : relève le corps du joueur FPS (maillage, squelette, composants) ; lecture seule. Écrit Saved/Claude/T10/corps_fps.txt."""
import unreal
out = []
cls = unreal.load_class(None, "/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter.BP_BaseCharacter_C")
cdo = unreal.get_default_object(cls)
for c in cdo.get_components_by_class(unreal.SceneComponent):
    ligne = f"{c.get_name()} {c.get_class().get_name()} parent={c.get_attach_parent().get_name() if c.get_attach_parent() else None} socket={c.get_attach_socket_name()}"
    if isinstance(c, unreal.SkeletalMeshComponent):
        sm = c.get_skeletal_mesh_asset()
        ligne += f" mesh={sm.get_path_name() if sm else None} skel={sm.get_editor_property('skeleton').get_path_name() if sm else None} anim={c.get_editor_property('anim_class')} fp={c.get_editor_property('first_person_primitive_type')} owner_no_see={c.get_editor_property('owner_no_see')} rel={c.get_editor_property('relative_location')} {c.get_editor_property('relative_rotation')}"
        if sm:
            ligne += " mats=" + str([m.get_editor_property('material_interface').get_path_name() if m.get_editor_property('material_interface') else None for m in sm.get_editor_property('materials')])
    out.append(ligne)
manny = unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
out.append("SKM_Manny_Simple skel=" + manny.get_editor_property('skeleton').get_path_name())
sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
bp = unreal.load_asset("/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter")
for h in sub.k2_gather_subobject_data_for_blueprint(bp):
    d = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(h)
    o = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(d)
    if o:
        x = f"BP {o.get_name()} {o.get_class().get_name()}"
        if isinstance(o, unreal.SkeletalMeshComponent):
            sm = o.get_skeletal_mesh_asset()
            x += f" mesh={sm.get_path_name() if sm else None} skel={sm.get_editor_property('skeleton').get_path_name() if sm else None}"
        out.append(x)
open(unreal.Paths.project_saved_dir() + "Claude/T10/corps_fps.txt", "w", encoding="utf-8").write("\n".join(out))
