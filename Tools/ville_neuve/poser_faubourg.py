"""Pose le faubourg habillé (faubourg.py) sur la carte ouverte : UN acteur à part, VN_Fac_Faubourg, un composant à instances par pièce.
Relançable (l'ancien VN_Fac_Faubourg est remplacé) ; pour tout ôter : FAUBOURG=non. Éditeur ouvert (MCP) ; n'enregistre que cet acteur.
VN_Fac_Kit et les frontons de Codex (TJ8) ne sont ni lus ni touchés."""
import importlib
import math
import os
import sys

import unreal as u

R = "D:/Hot Point/HotPoint/"
sys.path[:0] = [q for q in (R + "Tools/ville_neuve", R + "Tools/facades") if q not in sys.path]
import facades_kit as FK  # noqa: E402
import faubourg as FB  # noqa: E402
importlib.reload(FB)

NOM = "VN_Fac_Faubourg"
S = u.get_editor_subsystem(u.EditorActorSubsystem)
SDS, LIB = u.get_engine_subsystem(u.SubobjectDataSubsystem), u.SubobjectDataBlueprintFunctionLibrary
tous = S.get_all_level_actors()
for a in [a for a in tous if a.get_actor_label() == NOM]:
    vieux = u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()) + a.get_package().get_name().replace("/Game/", "", 1) + ".uasset"
    S.destroy_actor(a)
    if os.path.exists(vieux):               # un acteur = un fichier : sans cela, l'ancien faubourg resterait en double sur la carte
        os.remove(vieux)
if os.environ.get("FAUBOURG") != "non":
    par = {}
    for p in FB.tout():
        par.setdefault(p[0], []).append(p[1:])
    a = S.spawn_actor_from_class(u.Actor, u.Vector(0, 0, 0))
    a.set_actor_label(NOM)
    modele = next(x for x in tous if x.get_actor_label() == "VN_Fac_Kit")
    a.set_editor_property("tags", modele.get_editor_property("tags"))
    a.set_folder_path(modele.get_folder_path())
    racine = SDS.k2_gather_subobject_data_for_instance(a)[0]
    absents = []
    for nom, liste in sorted(par.items()):
        sm = u.load_asset(FK.PIECES + nom)
        if not sm:
            absents.append(nom)
            continue
        h, raison = SDS.add_new_subobject(u.AddNewSubobjectParams(parent_handle=racine, new_class=u.HierarchicalInstancedStaticMeshComponent, blueprint_context=None))
        assert LIB.is_handle_valid(h), raison
        c = LIB.get_object(LIB.get_data(h))
        c.set_static_mesh(sm)
        c.set_editor_property("num_custom_data_floats", 8)
        if nom in FB.SOLIDES_NON:
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        else:
            c.set_collision_profile_name("BlockAll")
            c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS)
        c.set_editor_property("cast_shadow", nom in FK.OMBRE or nom in ("Toit_Souche", "Massif_Hortensias", "Mod_Couronnement"))
        if nom in ("Toit_Clim", "Toit_Souche", "Massif_Hortensias", "Bac_Fenetre", "Lierre", "Porte_Bois", "Lanterne_Mur"):
            c.set_editor_property("instance_end_cull_distance", 18000)
        ids = c.add_instances([u.Transform(u.Vector(x, y, z), u.Rotator(roll=0, pitch=0, yaw=l), u.Vector(ex, ey, ez)) for x, y, z, l, ex, ey, ez, _ in liste], True, True)
        for i, t in zip(ids, liste):
            for k, v in enumerate(t[7]):
                c.set_custom_data_value(i, k, v, False)
    # ce qui se trouve maintenant dans un mur : mobilier, arbres, voitures garées (liste seulement, rien n'est déplacé)
    boites = []
    for r in FB.lots():
        cx, cy, nx, ny, hp, hl = FK._rect(r)
        boites.append((cx, cy, nx, ny, hp + FB.AVANT_M + 0.2, hl + FB.COTE_M + 0.2, r["Name"]))
    dedans = {}
    for x in tous:
        n = x.get_actor_label() if u.SystemLibrary.is_valid(x) else ""
        if not n.startswith(("VN_Mob_", "VN_Arbre_", "VN_Detail_", "VN_Rives", "VN_Marina", "VN_Decor_", "VN_Garee")):
            continue
        for c in x.get_components_by_class(u.InstancedStaticMeshComponent):
            for i in range(c.get_instance_count()):
                v = c.get_instance_transform(i, True).translation
                X, Y = v.x / 100, v.y / 100
                if any(abs((X - b[0]) * b[2] + (Y - b[1]) * b[3]) < b[4] and abs(-(X - b[0]) * b[3] + (Y - b[1]) * b[2]) < b[5] for b in boites if abs(X - b[0]) + abs(Y - b[1]) < 60):
                    dedans.setdefault(n + "/" + c.static_mesh.get_name(), []).append((round(X, 1), round(Y, 1)))
    u.log_warning("TG1 faubourg : %d pieces, %d composants, absents %s" % (sum(map(len, par.values())), len(par), absents))
    for k, v in sorted(dedans.items()):
        u.log_warning("TG1 dans un mur : %s %d %s" % (k, len(v), v[:6]))
    u.log_warning("TG1 enregistre %s %s" % (a.get_package().get_name(), u.EditorLoadingAndSavingUtils.save_packages([a.get_package()], False)))
