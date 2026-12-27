"""TG7 (27/12) : donne aux immeubles du kit une vraie hiérarchie d'étages (référence : Nice, Aix) : premier étage noble, dernier étage en
attique, étages courants entre les deux. Éditeur ouvert sur la ville (MCP). Les pièces ont le même gabarit : elles s'échangent sur place,
même teinte, même hasard. Relançable (les pièces déjà changées sont relues). Après une reconstruction de la ville : relancer.
Immeubles d'un seul étage au-dessus du commerce : noble seulement. Aucune collision changée (mêmes réglages que le composant d'origine)."""
import collections

import unreal

D = "/Game/VilleNeuve/Facades/Pieces/SM_FAC_"
ACTEURS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
sds, lib = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem), unreal.SubobjectDataBlueprintFunctionLibrary
NOMS = {f"Etage_{a}{v}": v for a in ("Fenetre", "Noble", "Attique") for v in ("", "_Volets")}
for n in NOMS:                                               # 27/12 : sans ce contrôle, une pièce absente vidait des milliers de murs
    assert unreal.EditorAssetLibrary.does_asset_exist(D + n), D + n
paquets = []
for acteur in ACTEURS.get_all_level_actors():
    if not acteur.get_actor_label().startswith("VN_Fac_"):
        continue
    comps = [c for c in acteur.get_components_by_class(unreal.InstancedStaticMeshComponent) if c.static_mesh]
    murs = [c for c in comps if c.static_mesh.get_name()[7:] in NOMS]
    if not murs:
        continue
    colonnes, tout = collections.defaultdict(list), []
    for c in murs:
        v = NOMS[c.static_mesh.get_name()[7:]]
        nb = c.get_editor_property("num_custom_data_floats")
        data = list(c.get_editor_property("per_instance_sm_custom_data"))
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, False)
            e = [t, v, data[i * nb:(i + 1) * nb], None]
            tout.append(e)
            yaw = round(t.rotation.rotator().yaw / 5.0)
            colonnes[(round(t.translation.x / 25.0), round(t.translation.y / 25.0), yaw)].append(e)
    for col in colonnes.values():
        col.sort(key=lambda e: e[0].translation.z)
        for k, e in enumerate(col):
            e[3] = "Noble" if k == 0 and len(col) >= 2 else "Attique" if k == len(col) - 1 and len(col) >= 3 else "Fenetre"
    lots = collections.defaultdict(list)
    for e in tout:
        lots[f"Etage_{e[3]}{e[1]}"].append(e)
    acteur.modify()
    par_nom = {c.static_mesh.get_name()[7:]: c for c in murs}
    modele = murs[0]
    for nom, liste in lots.items():
        c = par_nom.pop(nom, None)
        if c is None:
            h, _ = sds.add_new_subobject(unreal.AddNewSubobjectParams(parent_handle=sds.k2_gather_subobject_data_for_instance(acteur)[0],
                                                                      new_class=modele.get_class(), blueprint_context=None))
            c = lib.get_object(lib.get_data(h))
            c.set_static_mesh(unreal.load_asset(D + nom))
            c.set_editor_property("num_custom_data_floats", modele.get_editor_property("num_custom_data_floats"))
            c.set_collision_profile_name(modele.get_collision_profile_name())
            c.set_collision_enabled(modele.get_collision_enabled())
            for p in ("cast_shadow", "component_tags", "instance_start_cull_distance", "instance_end_cull_distance", "mobility", "affect_distance_field_lighting"):
                c.set_editor_property(p, modele.get_editor_property(p))
        c.modify()
        c.clear_instances()
        c.add_instances([e[0] for e in liste], False, False)
        c.set_editor_property("per_instance_sm_custom_data", [x for e in liste for x in e[2]])
        unreal.log_warning(f"TG7 {acteur.get_actor_label()} {len(liste):6} {nom}")
    for c in par_nom.values():
        c.modify()
        c.clear_instances()
    paquets.append(acteur.get_package())
unreal.log_warning(f"TG7 hierarchie enregistree {unreal.EditorLoadingAndSavingUtils.save_packages(paquets, False)} : {[p.get_name() for p in paquets]}")
unreal.log_warning("TG7 ETAGES FINIS")
