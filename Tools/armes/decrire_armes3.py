"""T11 : les gestes du pack (durée, squelette, notifications, donc sons) et les réglages de classe des armes. Lecture seule."""
import os, unreal
R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); D = os.path.join(R, "Saved/Claude/T11"); S = []
L = unreal.AnimationLibrary
for c in unreal.EditorAssetLibrary.list_assets("/Game/MultiplayerFPSKIT/Character/Animations/WeaponAnims", True):
    a = unreal.load_asset(c)
    if not isinstance(a, unreal.AnimSequence) or "Granade" in c or "Knife" in c: continue
    n = []
    for e in L.get_animation_notify_events(a):
        k = e.get_editor_property("notify"); s = ""
        if k and isinstance(k, unreal.AnimNotify_PlaySound):
            x = k.get_editor_property("sound"); s = x.get_path_name().split("/")[-1].split(".")[0] if x else "-"
        n.append("%.2f:%s:%s" % (e.get_editor_property("trigger_time_offset") if False else L.get_anim_notify_event_trigger_time(e) if hasattr(L, "get_anim_notify_event_trigger_time") else 0, k.get_class().get_name() if k else str(e.get_editor_property("notify_name")), s))
    S.append("%s  %.2f s additif %s squelette %s | %s" % (c.split("WeaponAnims/")[1].split(".")[0], a.get_play_length(), a.get_editor_property("additive_anim_type"), a.get_editor_property("skeleton").get_name() if hasattr(a, "get_editor_property") and a.get_skeleton() else "", " ; ".join(n)))
B = "/Game/MultiplayerFPSKIT/Blueprints/Interactables/"
for n in ("BP_WeaponRifle", "BP_WeaponHandgun", "BP_WeaponHeavyPistol", "BP_WeaponShotgun", "BP_WeaponSniper"):
    o = unreal.get_default_object(unreal.load_class(None, B + n + "." + n + "_C"))
    S.append("== " + n)
    for p in open(os.path.join(D, "variables.txt")).read().split():
        try:
            x = o.get_editor_property(p)
            S.append("   . %s = %s" % (p, (x.get_path_name() if isinstance(x, unreal.Object) else (x.export_text() if hasattr(x, "export_text") else str(x)))[:500]))
        except Exception: pass
open(os.path.join(D, "gestes.txt"), "w", encoding="utf-8").write("\n".join(S))
