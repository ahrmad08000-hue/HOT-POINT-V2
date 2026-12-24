"""24/12 : écrit dans la carte ouverte UN acteur à instances (un composant par genre, étiqueté), refait à chaque appel, et l'enregistre.
Commun à rives.py, pignons.py et foret.py ; lancé dans l'éditeur par le MCP."""


def appliquer(u, nom, genres):
    """genres : {genre: dict(maillage= ou modele= (acteur de la carte à imiter), matiere, collision, ombre, fin, cache, poses)} ;
    une pose : [x, y, z cm, lacet, ex, ey, ez, données de l'instance…]."""
    ges = u.get_editor_subsystem(u.EditorActorSubsystem)
    acteurs = {a.get_actor_label(): a for a in ges.get_all_level_actors()}
    sds, lib = u.get_engine_subsystem(u.SubobjectDataSubsystem), u.SubobjectDataBlueprintFunctionLibrary
    a = acteurs.get(nom)
    if a is None:
        a = ges.spawn_actor_from_class(u.Actor, u.Vector(0, 0, 0))
        a.set_actor_label(nom)
        a.tags = list(acteurs["VN_Mob_Banc"].tags)
        a.set_editor_property("is_spatially_loaded", False)
    a.modify()
    deja = {str(t): c for c in a.get_components_by_class(u.InstancedStaticMeshComponent) for t in c.get_editor_property("component_tags")}
    bilan = {}
    for genre in set(deja) - set(genres):                   # genre qui ne sert plus : vidé
        deja[genre].clear_instances()
    for genre, g in genres.items():
        c = deja.get(genre)
        if c is None:
            racine = sds.k2_gather_subobject_data_for_instance(a)[0]
            h, raison = sds.add_new_subobject(u.AddNewSubobjectParams(
                parent_handle=racine, new_class=u.HierarchicalInstancedStaticMeshComponent, blueprint_context=None))
            assert lib.is_handle_valid(h), raison
            c = lib.get_object(lib.get_data(h))
            c.set_editor_property("component_tags", [genre])
        fin = g.get("fin", 0)
        if g.get("modele"):
            (m,) = acteurs[g["modele"]].get_components_by_class(u.InstancedStaticMeshComponent)
            c.set_static_mesh(m.static_mesh)
            for i, mat in enumerate(m.get_materials()):
                c.set_material(i, mat)
            fin = fin or m.get_editor_property("instance_end_cull_distance")
        else:
            maillage = u.load_asset(g["maillage"])
            assert maillage, g["maillage"]
            c.set_static_mesh(maillage)
        if g.get("matiere"):
            c.set_material(0, u.load_asset(g["matiere"]))
        if g.get("collision"):
            c.set_collision_profile_name("BlockAll")
            c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS)
        else:
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        if g.get("cache"):
            c.set_editor_property("hidden_in_game", True)
            c.set_editor_property("visible", False)
        c.set_editor_property("cast_shadow", g.get("ombre", False))
        c.set_editor_property("instance_end_cull_distance", fin)
        liste = g["poses"]
        nd = len(liste[0]) - 7 if liste else 0
        c.set_editor_property("num_custom_data_floats", nd)
        c.clear_instances()
        ids = c.add_instances([u.Transform(u.Vector(*p[:3]), u.Rotator(roll=0, pitch=0, yaw=p[3]), u.Vector(*p[4:7])) for p in liste], True, True)
        assert len(ids) == len(liste), genre
        if nd:
            for i, p in zip(ids, liste):
                for k, v in enumerate(p[7:]):
                    c.set_custom_data_value(i, k, v, False)
        bilan[genre] = len(liste)
    assert u.EditorLoadingAndSavingUtils.save_packages([a.get_package()], True), "enregistrement incomplet"
    bilan["fichier"] = a.get_package().get_name()
    return bilan
