"""Extraire les clés des poses originales sans changer les séquences du jeu."""
from pathlib import Path
import json
import unreal as u

d = Path(u.Paths.project_dir()) / "Saved/Claude/T119/Blender"
d.mkdir(parents=True, exist_ok=True)
m = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
sk = m.get_editor_property("skeleton")
lib = u.AnimPoseExtensions
opts = u.AnimPoseEvaluationOptions()
opts.set_editor_property("optional_skeletal_mesh", m)


def first(p):
    return p[0] if isinstance(p, tuple) else p


ref = first(lib.get_reference_pose(sk))
names = [str(n) for n in first(lib.get_bone_names(ref)) if not str(n).startswith("VB ")]


def read(p):
    out = {}
    for n in names:
        t = lib.get_bone_pose(p, n, u.AnimPoseSpaces.WORLD)
        v, q = t.translation, t.rotation
        out[n] = [round(x, 7) for x in (v.x, v.y, v.z, q.w, q.x, q.y, q.z)]
    return out


path = "/Game/Characters/Mannequins/Anims/"
pack = "/Game/Animations/Reciblees/TPSFPS/"
base = dict(ref=read(ref))
for k, source in dict(idle=path+"Unarmed/MM_Idle", baton=path+"Unarmed/Attack/MM_ChargedAttack",
                       revers=path+"Unarmed/Attack/MM_Attack_02", taser=path+"Pistol/MF_Pistol_Idle_ADS",
                       fusil=path+"Rifle/MF_Rifle_Idle_ADS", bas=pack+"AS_TP_CROUCH_NOWEAPON_IDLE",
                       lancer=pack+"AS_TP_STAND_EQUIPMENT_AIM_THROW_FIRE",
                       grenade=pack+"AS_TP_STAND_EQUIPMENT_AIM_THROW_IDLE",
                       spray="/Game/Animations/Reciblees/Vendors_And_Customers/AnimationSequence_Cashier_Handout_Loop").items():
    anim = u.load_asset(source)
    t = anim.get_play_length()
    count = 30 if k in ("baton", "revers", "lancer") else 1
    base[k] = [read(first(lib.get_anim_pose_at_time(anim, t * i / count, opts))) for i in range(count)]
    u.log_warning(f"T119 {k} {t} secondes")
(d/"sources.json").write_text(json.dumps(base), encoding="utf-8")
u.log_warning("T119 sources prêtes")
