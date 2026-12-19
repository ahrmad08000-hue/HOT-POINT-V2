"""T10 : où est la caméra du joueur FPS (pour savoir quelles pièces cacher à son propriétaire) et les os de la main ; lecture seule."""
import unreal
out = []
sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
bp = unreal.load_asset("/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter")
L = unreal.SubobjectDataBlueprintFunctionLibrary
for h in sub.k2_gather_subobject_data_for_blueprint(bp):
    d = L.get_data(h)
    o = L.get_object(d)
    if isinstance(o, unreal.SceneComponent):
        p = L.get_object(L.get_data(L.get_parent_handle(d))) if hasattr(L, "get_parent_handle") else None
        x = f"{o.get_name()} parent={p.get_name() if p else None} socket={o.get_attach_socket_name()} loc={o.get_editor_property('relative_location')} rot={o.get_editor_property('relative_rotation')}"
        if isinstance(o, unreal.CameraComponent):
            x += f" fov={o.field_of_view} pp={o.post_process_blend_weight}"
        if isinstance(o, unreal.SpringArmComponent):
            x += f" long={o.target_arm_length} test={o.do_collision_test}"
        out.append(x)
sm = unreal.load_asset("/Game/Personnages/Pieces/CORPS_TETE/SKM_Head")
out.append("SKM_Head skel=" + sm.get_editor_property("skeleton").get_path_name())
open(unreal.Paths.project_saved_dir() + "Claude/T10/camera_fps.txt", "w", encoding="utf-8").write("\n".join(out))
