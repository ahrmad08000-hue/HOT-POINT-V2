"""T10 : matières des arbres et plantes posés dans la ville (composants à instances) ; lecture seule. Écrit Saved/Claude/T10/arbres.txt.
Précharge les maillages de la ville avant la carte (parade au plantage de Nanite, Docs/Migration-5.9)."""
import unreal
CARTE = "/Game/VilleNeuve/L_VilleNeuve"
AR = unreal.AssetRegistryHelpers.get_asset_registry()
monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if monde.get_path_name().split(".")[0] != CARTE:
    vus, pile, garde = set(), [CARTE], []
    opt = unreal.AssetRegistryDependencyOptions(include_hard_package_references=True, include_soft_package_references=False)
    while pile:
        for d in AR.get_dependencies(pile.pop(), opt) or []:
            d = str(d)
            if d.startswith("/Game/") and d not in vus:
                vus.add(d)
                pile.append(d)
    for d in vus:
        for a in AR.get_assets_by_package_name(d):
            if str(a.asset_class_path.asset_name) == "StaticMesh":
                garde.append(a.get_asset())
    unreal.log(f"T10 : {len(garde)} maillages préchargés")
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(CARTE)
out = {}
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        sm = c.static_mesh
        if not sm:
            continue
        n = c.get_instance_count() if isinstance(c, unreal.InstancedStaticMeshComponent) else 1
        for i, m in enumerate(c.get_materials()):
            if not m:
                continue
            base = m.get_base_material()
            if base.get_editor_property("blend_mode") == unreal.BlendMode.BLEND_MASKED or "eaf" in m.get_name() or "euil" in m.get_name():
                k = (sm.get_path_name().split(".")[0], i, m.get_path_name().split(".")[0], base.get_path_name().split(".")[0])
                out[k] = out.get(k, 0) + n
lignes = [f"{n}\t" + "\t".join(map(str, k)) for k, n in sorted(out.items(), key=lambda x: -x[1])]
open(unreal.Paths.project_saved_dir() + "Claude/T10/arbres.txt", "w", encoding="utf-8").write("\n".join(lignes))
