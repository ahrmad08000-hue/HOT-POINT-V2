"""T10 : décalques de la ville autour de la vue 36 et leurs matières ; lecture seule. Écrit Saved/Claude/T10/decalques.txt."""
import unreal
exec(open(r"D:/Hot Point/HotPoint/Tools/graphismes/lire_arbres_ville.py", encoding="utf-8").read().split("out = {}")[0])
M = unreal.MaterialEditingLibrary
C = unreal.Vector(-11690, -47500, 0)
l, mats = [], {}
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    for c in a.get_components_by_class(unreal.DecalComponent):
        m = c.get_decal_material()
        mats[m.get_path_name().split(".")[0]] = m
        p = c.get_world_location()
        d = ((p.x - C.x) ** 2 + (p.y - C.y) ** 2) ** 0.5
        if d < 4000:
            l.append((d, a.get_actor_label(), m.get_name(), str(c.decal_size)))
l = [str(x) for x in sorted(l)]
for n, m in sorted(mats.items()):
    b = m.get_base_material()
    l.append(f"{n} base={b.get_path_name()} mode={b.get_editor_property('blend_mode')} domaine={b.get_editor_property('material_domain')}")
    for t in M.get_texture_parameter_names(b):
        x = M.get_material_instance_texture_parameter_value(m, t)
        l.append(f"   T {t} = {x.get_name() if x else None}")
    l.append("   " + ", ".join(f"{s}={M.get_material_instance_scalar_parameter_value(m, s):.2f}" for s in M.get_scalar_parameter_names(b)))
    l.append("   " + ", ".join(f"{s}={M.get_material_instance_vector_parameter_value(m, s)}" for s in M.get_vector_parameter_names(b)))
open(unreal.Paths.project_saved_dir() + "Claude/T10/decalques.txt", "w", encoding="utf-8").write("\n".join(l))
