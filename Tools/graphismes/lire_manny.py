"""T10 : matières du mannequin du joueur FPS ; lecture seule. Écrit Saved/Claude/T10/manny.txt."""
import unreal
M = unreal.MaterialEditingLibrary
s = unreal.load_asset("/Game/MultiplayerFPSKIT/Demo/Character/Mannequins/Meshes/SKM_Manny")
l = []
for e in s.get_editor_property("materials"):
    m = e.get_editor_property("material_interface")
    l.append(f"{e.get_editor_property('material_slot_name')} {m.get_path_name()} base={m.get_base_material().get_path_name()}")
    for x in M.get_scalar_parameter_names(m):
        l.append(f"  S {x} = {M.get_material_instance_scalar_parameter_value(m, x)}")
    for x in M.get_vector_parameter_names(m):
        v = M.get_material_instance_vector_parameter_value(m, x)
        l.append(f"  V {x} = {v.r:.3f},{v.g:.3f},{v.b:.3f}")
    for x in M.get_texture_parameter_names(m):
        l.append(f"  T {x} = {M.get_material_instance_texture_parameter_value(m, x).get_path_name()}")
    for x in M.get_static_switch_parameter_names(m):
        l.append(f"  B {x}")
open(unreal.Paths.project_saved_dir() + "Claude/T10/manny.txt", "w", encoding="utf-8").write("\n".join(l))
