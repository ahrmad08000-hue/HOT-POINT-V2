"""T11 (19/12) : décrit les armes du joueur neuf (classes du pack FPS) et les maillages des deux qui manquent. Lecture seule.
Éditeur ouvert (MCP, execute_python). Résultat : Saved/Claude/T11/armes.txt"""
import os, unreal
R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
S = []
def ecrire(*a): S.append(" ".join(str(x) for x in a))
sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
B = "/Game/MultiplayerFPSKIT/Blueprints/Interactables/"
for n in ("BP_WeaponRifle", "BP_WeaponHandgun", "BP_WeaponHeavyPistol", "BP_WeaponShotgun", "BP_WeaponSniper"):
    bp = unreal.load_asset(B + n)
    ecrire("\n=====", n, "parent", unreal.BlueprintEditorLibrary.get_blueprint_asset(bp) and bp.generated_class().get_super_class().get_name() if hasattr(bp.generated_class(), "get_super_class") else "")
    vus = set()
    for h in sub.k2_gather_subobject_data_for_blueprint(bp):
        o = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(unreal.SubobjectDataBlueprintFunctionLibrary.get_data(h) if hasattr(unreal.SubobjectDataBlueprintFunctionLibrary, "get_data") else sub.k2_find_subobject_data_from_handle(h))
        if not o or o.get_name() in vus: continue
        vus.add(o.get_name())
        l = [o.get_class().get_name(), o.get_name()]
        if isinstance(o, unreal.SceneComponent):
            l += ["loc", o.get_editor_property("relative_location"), "rot", o.get_editor_property("relative_rotation"), "ech", o.get_editor_property("relative_scale3d"), "vis", o.get_editor_property("visible")]
            try: l += ["prise", o.get_attach_socket_name()]
            except Exception: pass
        if isinstance(o, unreal.SkeletalMeshComponent):
            m = o.get_editor_property("skeletal_mesh_asset"); l += ["MAILLE", m.get_path_name() if m else None, "anim", o.get_editor_property("anim_class")]
        if isinstance(o, unreal.StaticMeshComponent):
            m = o.get_editor_property("static_mesh"); l += ["MAILLE", m.get_path_name() if m else None]
        ecrire("  ", *l)
    cdo = unreal.get_default_object(bp.generated_class())
    for p in sorted(x for x in dir(cdo) if not x.startswith("_")):
        pass
    ecrire("  EXPORT", unreal.SystemLibrary.get_path_name(cdo))
    t = unreal.AssetExportTask(); t.object = bp; t.filename = os.path.join(R, "Saved/Claude/T11", n + ".copy"); t.automated = True; t.prompt = False; t.replace_identical = True
    t.exporter = unreal.ObjectExporterT3D()
    ecrire("  export", unreal.Exporter.run_asset_export_task(t))
I = "/Game/InfimaGames/ModernGunsBundle/"
for c in ("ModernSMG/Meshes/SK_SMG_Default_Combined", "ModernLightMachineGun/Meshes/SK_LightMachineGun_Frame", "ModernAssaultRifle/Meshes/SK_AssaultRifle_Frame", "ModernRevolver/Meshes/SK_Revolver_Default_Combined"):
    m = unreal.load_asset(I + c)
    b = m.get_bounds() if m else None
    ecrire("MAILLAGE", c, b.origin if b else None, b.box_extent if b else None, m.get_editor_property("skeleton").get_path_name() if m else None)
    if m:
        for i in range(m.num_sockets()) if hasattr(m, "num_sockets") else []:
            s = m.get_socket_by_index(i); ecrire("   prise", s.get_editor_property("socket_name"), s.get_editor_property("bone_name"), s.get_editor_property("relative_location"), s.get_editor_property("relative_rotation"))
for d in ("DT_HeavyPistolAnimationValues", "DT_ShotgunAnimationValues", "DT_SniperAnimationValues"):
    o = unreal.load_asset("/Game/MultiplayerFPSKIT/Blueprints/Data/" + d)
    if o:
        t = unreal.AssetExportTask(); t.object = o; t.filename = os.path.join(R, "Saved/Claude/T11", d + ".copy"); t.automated = True; t.prompt = False; t.replace_identical = True
        t.exporter = unreal.ObjectExporterT3D(); unreal.Exporter.run_asset_export_task(t)
for d in unreal.EditorAssetLibrary.list_assets("/Game/MultiplayerFPSKIT/Blueprints/Data", False):
    ecrire("DATA", d)
open(os.path.join(R, "Saved/Claude/T11/armes.txt"), "w", encoding="utf-8").write("\n".join(S))
