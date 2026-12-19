"""T11 : pose chaque arme du pack dans la carte vide de l'éditeur et écrit ce qu'elle montre vraiment (maillages, prises, réglages),
ainsi que les graphes des classes mères. Lecture seule : les acteurs posés sont retirés. Résultat : Saved/Claude/T11/armes2.txt"""
import os, re, unreal
R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); D = os.path.join(R, "Saved/Claude/T11")
S = []
def v(x): return "(%.1f,%.1f,%.1f)" % ((x.x, x.y, x.z) if hasattr(x, "x") else (x.pitch, x.yaw, x.roll))
def t3d(o, n):
    t = unreal.AssetExportTask(); t.object = o; t.filename = os.path.join(D, n + ".copy"); t.automated = True; t.prompt = False; t.replace_identical = True
    t.exporter = unreal.ObjectExporterT3D(); unreal.Exporter.run_asset_export_task(t)
    return open(t.filename, encoding="utf-8", errors="replace").read() if os.path.exists(t.filename) else ""
B = "/Game/MultiplayerFPSKIT/Blueprints/Interactables/"
noms = []
for c in ("Base/BP_BaseItem", "Base/BP_BaseAutomaticWeapon", "Base/BP_BaseShotgun"):
    x = t3d(unreal.load_asset(B + c), c.split("/")[1].encode("ascii").decode())
    noms += re.findall(r'VarName="([^"]+)"', x)
noms += re.findall(r'VarName="([^"]+)"', t3d(unreal.load_asset("/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter"), "BP_BaseCharacter"))[:0]
noms = sorted(set(noms)); S.append("VARIABLES " + ", ".join(noms))
sys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for n in ("BP_WeaponRifle", "BP_WeaponHandgun", "BP_WeaponHeavyPistol", "BP_WeaponShotgun", "BP_WeaponSniper"):
    a = sys.spawn_actor_from_class(unreal.load_class(None, B + n + "." + n + "_C"), unreal.Vector(0, 0, 0))
    S.append("\n===== " + n)
    for c in a.get_components_by_class(unreal.SceneComponent):
        l = ["  ", c.get_class().get_name(), c.get_name(), v(c.get_editor_property("relative_location")), v(c.get_editor_property("relative_rotation")), "vis", str(c.is_visible()), "prise", str(c.get_attach_socket_name()), "sur", c.get_attach_parent().get_name() if c.get_attach_parent() else "-"]
        m = c.get_editor_property("skeletal_mesh_asset") if isinstance(c, unreal.SkeletalMeshComponent) else (c.get_editor_property("static_mesh") if isinstance(c, unreal.StaticMeshComponent) else None)
        if m:
            o, e, _ = unreal.SystemLibrary.get_component_bounds(c)
            l += [m.get_path_name(), "boite", v(o), v(e), "prises", ",".join(str(s) + v(c.get_socket_location(s)) for s in c.get_all_socket_names())]
            if isinstance(c, unreal.SkeletalMeshComponent): l += ["ANIM", str(c.get_editor_property("anim_class"))]
        S.append(" ".join(l))
    for p in noms:
        try:
            x = a.get_editor_property(p)
            x = x.get_path_name() if isinstance(x, unreal.Object) else (v(x) if isinstance(x, (unreal.Vector, unreal.Rotator)) else (x.export_text() if hasattr(x, "export_text") else x))
            S.append("   . %s = %s" % (p, str(x)[:600]))
        except Exception as ex: pass
    sys.destroy_actor(a)
I = "/Game/InfimaGames/ModernGunsBundle/"
for c in ("ModernSMG/Meshes/SK_SMG_Default_Combined", "ModernLightMachineGun/Meshes/SK_LightMachineGun_Frame"):
    a = sys.spawn_actor_from_object(unreal.load_asset(I + c), unreal.Vector(0, 0, 0)); k = a.get_component_by_class(unreal.SkeletalMeshComponent)
    S.append("INFIMA " + c + " prises " + ",".join(str(s) + v(k.get_socket_location(s)) + v(k.get_socket_rotation(s)) for s in k.get_all_socket_names()))
    sys.destroy_actor(a)
for d in ("DT_RifleAnimationValues", "DT_PistolAnimationValues", "DT_HeavyPistolAnimationValues", "DT_ShotgunAnimationValues", "DT_SniperAnimationValues"):
    o = unreal.load_asset("/Game/MultiplayerFPSKIT/Blueprints/Data/" + d)
    t3d(o, d)
open(os.path.join(D, "armes2.txt"), "w", encoding="utf-8").write("\n".join(S))
