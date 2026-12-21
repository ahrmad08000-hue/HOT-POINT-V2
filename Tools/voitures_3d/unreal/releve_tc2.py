"""Audit en lecture seule des emplacements et des surfaces des véhicules de circulation."""
import unreal as u
import finition

ed = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
for nom in finition.PALETTE:
    sm = u.load_asset(f"/Game/Vehicules/Modeles3D/Legeres/{nom}/Caisse/SM_{nom}_Caisse")
    for section in range(sm.get_num_sections(0)):
        i = ed.get_lod_material_slot(sm, 0, section)
        mat = sm.get_material(i)
        points, indices, *_ = u.ProceduralMeshLibrary.get_section_from_static_mesh(sm, 0, section)
        slot = sm.get_editor_property("static_materials")[i].get_editor_property("material_slot_name")
        haut = max((p.z for p in points), default=0)
        u.log(f"TC2 {nom} {section} {i} {slot} {mat.get_name()} {len(indices)//3} {haut:.2f}")
