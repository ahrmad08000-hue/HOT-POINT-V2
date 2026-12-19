"""T10 : ce qui est posé au sol devant la vue 36 (taches plates de la route) ; lecture seule. Écrit Saved/Claude/T10/sol36.txt."""
import unreal
exec(open(r"D:/Hot Point/HotPoint/Tools/graphismes/lire_arbres_ville.py", encoding="utf-8").read().split("out = {}")[0])
C = (-11690.0, -47500.0)
l = []
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        m = c.static_mesh
        if not m:
            continue
        pts = []
        if isinstance(c, unreal.InstancedStaticMeshComponent):
            for i in range(c.get_instance_count()):
                p = c.get_instance_transform(i, True).translation
                d = ((p.x - C[0]) ** 2 + (p.y - C[1]) ** 2) ** 0.5
                if d < 1800:
                    pts.append((round(d), round(p.x), round(p.y), round(p.z)))
        else:
            p = c.get_world_location()
            d = ((p.x - C[0]) ** 2 + (p.y - C[1]) ** 2) ** 0.5
            if d < 1800:
                pts.append((round(d), round(p.x), round(p.y), round(p.z)))
        if pts or "Halo" in a.get_actor_label():
            mats = []
            for k in range(c.get_num_materials()):
                x = c.get_material(k)
                b = x.get_base_material() if x else None
                mats.append(f"{x.get_path_name() if x else None} <- {b.get_name() if b else None} {b.get_editor_property('blend_mode') if b else ''}")
            b = m.get_bounding_box()
            nan = m.get_editor_property("nanite_settings").get_editor_property("enabled")
            l.append(f"{a.get_actor_label()} | {m.get_path_name()} nanite={nan} visible={c.is_visible()} taille=({b.max.x-b.min.x:.0f},{b.max.y-b.min.y:.0f},{b.max.z-b.min.z:.0f}) {sorted(pts)[:4]} {mats[:3]}")
open(unreal.Paths.project_saved_dir() + "Claude/T10/sol36.txt", "w", encoding="utf-8").write("\n".join(sorted(l)))
