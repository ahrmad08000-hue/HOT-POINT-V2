"""04.5 — Ville Neuve dans le MCP Unreal 5.9. Verrouiller les trois copies
SM_VN_Batiments_{02,10,12}_Ouvert et les trois acteurs VN_Batiments associés
avant ouvrir(). Les bâtiments sources restent intacts.
"""
import unreal as u

def relever(source, centre):
    mesh, resultat = u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(
        source, u.DynamicMesh(), u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
    assert resultat == u.GeometryScriptOutcomePins.SUCCESS
    p = centre.get_actor_location()
    marge = u.Vector(850, 850, 1000)
    boite = u.Box(min=p-marge, max=p+marge)
    _, selection = mesh.select_mesh_elements_in_box(boite)
    _, indices, _ = mesh.convert_mesh_selection_to_index_list(selection)
    faces = {}
    for i in indices.convert_index_list_to_array():
        ok, *points = mesh.get_triangle_positions(i)
        assert ok
        faces[i] = [centre.get_actor_transform().inverse_transform_location(v) for v in points]
    return mesh, faces

def ilots():
    acteurs = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    for i, numero in enumerate(("02", "10", "12"), 1):
        a, = [a for a in acteurs if a.get_actor_label() == "VN_Batiments_" + numero]
        c = a.get_component_by_class(u.StaticMeshComponent)
        centre, = [b for b in acteurs if isinstance(b, u.HotPointSuperette) and str(b.get_editor_property("code_lieu")) == "SUPERETTE_" + str(i)]
        yield a, c, centre, numero

def ouvrir():
    bilan = []
    for a, c, centre, n in ilots():
        source = u.load_asset("/Game/VilleNeuve/Maillages/SM_VN_Batiments_" + n)
        cible = "/Game/Lieux/Superette/" + source.get_name() + "_Ouvert"
        assert c.static_mesh == source or c.static_mesh.get_path_name().split(".")[0] == cible
        mesh, faces = relever(source, centre)
        avant = mesh.get_triangle_count()
        # Deux rectangles seulement, entre le trottoir et le premier étage.
        sol = 14 - centre.get_actor_location().z
        ids = []
        for i, points in faces.items():
            if (all(abs(abs(v.x)-400) < 1 and abs(abs(v.y)-600) < 1 for v in points)
                    and max(v.x for v in points)-min(v.x for v in points) < 1
                    and abs(min(v.z for v in points)-sol) < 1
                    and abs(max(v.z for v in points)-sol-450) < 1):
                ids.append(i)
        assert len(ids) == 4 and len(faces) == 46, n
        indices = u.GeometryScript_List.convert_array_to_index_list(ids, u.GeometryScriptIndexType.TRIANGLE)
        _, retires = mesh.delete_triangles_from_mesh(indices)
        assert retires == 4 and mesh.get_triangle_count() == avant - 4
        if u.EditorAssetLibrary.does_asset_exist(cible):
            copie = u.load_asset(cible)
        else:
            copie = u.EditorAssetLibrary.duplicate_asset(source.get_path_name().split(".")[0], cible)
        assert copie and copie != source
        _, etat = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
            mesh, copie, u.GeometryScriptCopyMeshToAssetOptions(), u.GeometryScriptMeshWriteLOD())
        assert etat == u.GeometryScriptOutcomePins.SUCCESS
        assert copie.get_editor_property("body_setup").get_editor_property("collision_trace_flag") == u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
        assert u.EditorAssetLibrary.save_loaded_asset(copie, False)
        controle, restantes = relever(copie, centre)
        assert controle.get_triangle_count() == avant - 4 and len(restantes) == 42
        a.modify()
        c.modify()
        c.set_static_mesh(copie)
        assert c.static_mesh == copie
        assert u.EditorLoadingAndSavingUtils.save_packages([a.get_package()], False)
        bilan.append((n, avant, controle.get_triangle_count()))
    return bilan
