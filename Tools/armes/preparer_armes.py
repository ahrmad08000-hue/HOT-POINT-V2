"""T11 : prépare les armes neuves. 1) copie du geste de tir du fusil et du pistolet SANS le son écrit dedans (chaque arme joue le
sien), dans /Game/HotPoint/Armes ; l'original n'est pas touché. 2) photos de contrôle du montage (mitraillette, mitrailleuse, lunette
posées sur le repère du fusil). Les places viennent de Data/Armes_Mains.csv."""
import os, csv, unreal
R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); D = os.path.join(R, "Saved/Claude/T11"); S = []
K = "/Game/MultiplayerFPSKIT/Character/Animations/WeaponAnims/"; E = unreal.EditorAssetLibrary; L = unreal.AnimationLibrary
for src, dst in ((K + "Rifle/Anim_Arms_AmericanRifle_Fire", "Anim_Arms_Rafale_Tir"), (K + "Pistol/Anim_Arms_Pistol_Fire", "Anim_Arms_PistoletLourd_Tir")):
    c = "/Game/HotPoint/Armes/" + dst
    if not E.does_asset_exist(c):
        a = E.duplicate_asset(src, c)
        noms = [str(x) for x in L.get_animation_notify_event_names(a)]
        reste = [e for e in a.get_editor_property("notifies")] if False else None
        for e in L.get_animation_notify_events(a):
            S.append("%s : %s / %s" % (dst, e.get_editor_property("notify_name"), e.get_editor_property("notify").get_class().get_name() if e.get_editor_property("notify") else "etat"))
        for n in noms:
            if n.startswith("PlaySound") or n.startswith("Play Sound"): L.remove_animation_notify_events_by_name(a, n)
        S.append("%s apres : %s" % (dst, [str(x) for x in L.get_animation_notify_event_names(a)]))
        E.save_asset(c)
sys_ = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); W = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(); tout = []
def pose(m, x, y, z, e=1.0):
    a = sys_.spawn_actor_from_object(m, unreal.Vector(x, y, z)); a.set_actor_scale3d(unreal.Vector(e, e, e)); tout.append(a); return a
l = {r["Name"]: r for r in csv.DictReader(open(os.path.join(R, "Data/Armes_Mains.csv"), encoding="utf-8-sig"))}
n = lambda r, k: float(r.get(k) or 0)
for i, nom in enumerate(("MITRAILLETTE", "MITRAILLEUSE", "FUSIL_PRECISION")):
    r = l[nom]; z0 = 5000 + 45 - 45 * i
    base = K + ("Sniper/Weapon/SKM_Sniper_Mesh" if nom == "FUSIL_PRECISION" else "Rifle/Weapon/SKM_AmericanRifle")
    if nom == "FUSIL_PRECISION": pose(unreal.load_asset(base), 0, 0, z0)
    b = None
    if r["corps"]:
        b = pose(unreal.load_asset(r["corps"]), n(r, "corps_x"), n(r, "corps_y"), z0 + n(r, "corps_z"), n(r, "echelle"))
    for p in [x for x in r["pieces"].split("|") if x]:
        ch, pr = p.split("@")[:2]; v = [float(x) for x in p.split("@")[2].split("/")] if p.count("@") > 1 else [0, 0, 0]
        m = unreal.load_asset(ch); bo = m.get_bounding_box(); S.append("%s %s boite %s %s" % (nom, ch.split("/")[-1], bo.min, bo.max))
        if b: q = b.get_component_by_class(unreal.SkeletalMeshComponent).get_socket_location(pr); pose(m, q.x, q.y, q.z, n(r, "echelle"))
        else: pose(m, v[0], v[1], z0 + v[2])
    for k in ("hausse", "guidon", "bouche"):
        if r[k + "_z"]:
            c = pose(unreal.load_asset("/Engine/BasicShapes/Sphere"), 0, n(r, k + "_y"), z0 + n(r, k + "_z"), 0.008)
for nom, pos, rot, larg in (("cote", unreal.Vector(400, 10, 5000), unreal.Rotator(0, 0, 180), 150), ("main", unreal.Vector(0, 0, 5200), unreal.Rotator(0, -90, 0), 150)):
    cap = sys_.spawn_actor_from_class(unreal.SceneCapture2D, pos, rot); tout.append(cap)
    rt = unreal.RenderingLibrary.create_render_target2d(W, 1800, 1800, unreal.TextureRenderTargetFormat.RTF_RGBA8)
    k = cap.capture_component2d; k.set_editor_property("texture_target", rt); k.set_editor_property("projection_type", unreal.CameraProjectionMode.ORTHOGRAPHIC); k.set_editor_property("ortho_width", larg)
    k.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_BASE_COLOR); k.capture_scene()
    unreal.RenderingLibrary.export_render_target(W, rt, D, "pose_" + nom + ".png")
for a in tout: sys_.destroy_actor(a)
open(os.path.join(D, "preparer.txt"), "w", encoding="utf-8").write("\n".join(S))
