"""T11 : photo de côté et de dessus des armes neuves à côté du fusil du pack, dans la carte vide (rien n'est enregistré)."""
import os, unreal
R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); D = os.path.join(R, "Saved/Claude/T11")
sys_ = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); W = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
I = "/Game/InfimaGames/ModernGunsBundle/"; K = "/Game/MultiplayerFPSKIT/Character/Animations/WeaponAnims/"
tout = []
def pose(chemin, y, z, base=None, prise=None):
    m = unreal.load_asset(chemin)
    a = sys_.spawn_actor_from_object(m, unreal.Vector(0, y, 5000 + z)); tout.append(a)
    if base: a.attach_to_component(base, prise, unreal.AttachmentRule.SNAP_TO_TARGET, unreal.AttachmentRule.SNAP_TO_TARGET, unreal.AttachmentRule.KEEP_WORLD, False)
    return a
pose(K + "Rifle/Weapon/SKM_AmericanRifle", 0, 60)
pose("/Game/MultiplayerFPSKIT/Meshes/SM_Rifle_Sight_1", 30.6, 65.1); pose("/Game/MultiplayerFPSKIT/Meshes/SM_Rifle_Sight_2", -1.1, 65.1)
smg = pose(I + "ModernSMG/Meshes/SK_SMG_Default_Combined", 0, 30)
lmg = pose(I + "ModernLightMachineGun/Meshes/SK_LightMachineGun_Frame", 0, 0); c = lmg.get_component_by_class(unreal.SkeletalMeshComponent)
for p, s in (("Handguard_Default", "Handguard"), ("Magazine", "Magazine"), ("Sight_Rear", "Sight_Rear")):
    pose(I + "ModernLightMachineGun/Meshes/SM_LightMachineGun_" + p, 0, 0, c, s)
pose(K + "Shotgun/Weapon/SKM_Shotgun", 0, -30); pose(K + "Sniper/Weapon/SKM_Sniper_Mesh", 0, -60)
pose("/Game/MultiplayerFPSKIT/Meshes/SM_4xScope", 6.1, -47.5)
pose(K + "Pistol/Weapon/SKM_HeavyPistol", -60, 60)
l = sys_.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 6000), unreal.Rotator(0, -50, 170)); tout.append(l); l.light_component.set_editor_property("intensity", 6.0)
l2 = sys_.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 6000)); tout.append(l2)
for nom, pos, rot, larg in (("cote", unreal.Vector(400, 10, 5000), unreal.Rotator(0, 0, 180), 190), ("dessus", unreal.Vector(0, 10, 5400), unreal.Rotator(0, -90, 0), 190)):
    cap = sys_.spawn_actor_from_class(unreal.SceneCapture2D, pos, rot); tout.append(cap)
    rt = unreal.RenderingLibrary.create_render_target2d(W, 1600, 1600, unreal.TextureRenderTargetFormat.RTF_RGBA8)
    k = cap.capture_component2d; k.set_editor_property("texture_target", rt); k.set_editor_property("projection_type", unreal.CameraProjectionMode.ORTHOGRAPHIC); k.set_editor_property("ortho_width", larg)
    k.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_BASE_COLOR)
    k.capture_scene(); k.capture_scene()
    unreal.RenderingLibrary.export_render_target(W, rt, D, "montage_" + nom + ".png")
for a in tout: sys_.destroy_actor(a)
