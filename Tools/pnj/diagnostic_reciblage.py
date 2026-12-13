"""PNJ civils : mesure fine du reciblage (après Tools/pnj/recibler.py), pour trouver d'où vient un contrôle rouge sans rien changer.
Sans écran ; ne modifie rien :

  python -I Tools/ville_neuve/lancer_unreal.py ../pnj/diagnostic_reciblage

Pour chaque animation témoin et 24 instants, sur la source (vieux mannequin) et la copie (Manny) :
- l'os le plus éloigné (position par rapport à la racine, rapportée à la taille) : une différence de proportions donne un écart réparti
  et constant, une erreur de reciblage un écart qui suit le mouvement ;
- l'angle entre les directions des segments (bras, avant-bras, cuisse, jambe, dos, cou) de la source et de la copie : il ne dépend
  pas des proportions ; c'est la fidélité du mouvement ;
- les mêmes mesures absolues que recibler.py (mains par rapport à la tête, bassin, pieds), sur la source ET sur la copie : un critère
  que la source elle-même ne remplit pas ne juge pas le reciblage.
Écrit Saved/Claude/PNJ/reciblage/diagnostic.json.
"""
import json
import math
import os

import unreal

PACK = "/Game/Vendors_And_Customers"
SOURCE_MESH = f"{PACK}/Demo/Mannequin/Character/Mesh/SK_Mannequin"
CIBLE_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
SORTIE = "/Game/Animations/Reciblees/Vendors_And_Customers"
PREFIXE = "AnimationSequence_"
RAPPORT = os.path.join(unreal.Paths.project_dir(), "Saved", "Claude", "PNJ", "reciblage", "diagnostic.json")
TEMOINS = ["Cashier_Scared_HandsUp_Loop", "Cashier_Scared_Hide_Loop", "Cashier_Handout_Loop", "Cashier_Show_LeftSide",
           "Customer_Standing_WaitingInLine01", "Server_TalkGesture_FriendlyConvo", "Customer_Sit_Chair_Idle",
           "Customer_Sit_Stool_IdleLoop"]
OS = ["pelvis", "spine_01", "spine_03", "neck_01", "head", "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "clavicle_r",
      "upperarm_r", "lowerarm_r", "hand_r", "thigh_l", "calf_l", "foot_l", "ball_l", "thigh_r", "calf_r", "foot_r", "ball_r"]
SEGMENTS = {"bras_g": ("upperarm_l", "lowerarm_l"), "avant_bras_g": ("lowerarm_l", "hand_l"),
            "bras_d": ("upperarm_r", "lowerarm_r"), "avant_bras_d": ("lowerarm_r", "hand_r"),
            "cuisse_g": ("thigh_l", "calf_l"), "jambe_g": ("calf_l", "foot_l"),
            "cuisse_d": ("thigh_r", "calf_r"), "jambe_d": ("calf_r", "foot_r"),
            "dos": ("pelvis", "neck_01"), "cou": ("neck_01", "head"), "epaules": ("upperarm_l", "upperarm_r")}
INSTANTS = 24
APE = unreal.AnimPoseExtensions


def premier(r, type_):
    return next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, type_))


def poses(anim, maillage, n):
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("optional_skeletal_mesh", maillage)
    d = anim.get_play_length()
    sortie = []
    for k in range(n):
        p = premier(APE.get_anim_pose_at_time(anim, d * k / n, opts), unreal.AnimPose)
        sortie.append({o: tuple(getattr(APE.get_bone_pose(p, o, unreal.AnimPoseSpaces.WORLD).translation, c) for c in "xyz")
                       for o in OS + ["root"]})
    ref = {o: tuple(getattr(APE.get_ref_bone_pose(p, o, unreal.AnimPoseSpaces.WORLD).translation, c) for c in "xyz")
           for o in OS + ["root"]}
    return sortie, ref, d


def moins(a, b):
    return tuple(x - y for x, y in zip(a, b))


def norme(a):
    return math.sqrt(sum(x * x for x in a))


def angle(u, v):
    nu, nv = norme(u), norme(v)
    c = sum(x * y for x, y in zip(u, v)) / max(nu * nv, 1e-9)
    return math.degrees(math.acos(max(-1.0, min(1.0, c))))


def mesures_absolues(nom, ps, ref):
    """Les critères absolus de recibler.py, pour une seule animation (source ou copie)."""
    r = {}
    if "HandsUp" in nom:
        r["mains_moins_tete_cm_min"] = round(min(min(p["hand_l"][2], p["hand_r"][2]) - p["head"][2] for p in ps), 1)
    if "Hide" in nom:
        r["bassin_part_debout_max"] = round(max(p["pelvis"][2] for p in ps) / ref["pelvis"][2], 3)
    return r


def diagnostiquer(nom, m_s, m_c):
    a_s = unreal.load_asset(f"{PACK}/Animations/{nom.split('_')[0]}/{PREFIXE}{nom}")
    a_c = unreal.load_asset(f"{SORTIE}/{PREFIXE}{nom}")
    ps, ref_s, d = poses(a_s, m_s, INSTANTS)
    pc, ref_c, _ = poses(a_c, m_c, INSTANTS)
    h_s, h_c = ref_s["head"][2], ref_c["head"][2]
    # écart de position par os, et écart de la pose de repos (ce qui revient aux proportions seules)
    par_os, repos = {}, {}
    for o in OS:
        repos[o] = round(norme(moins([x / h_s for x in moins(ref_s[o], ref_s["root"])],
                                     [x / h_c for x in moins(ref_c[o], ref_c["root"])])), 4)
        e = [norme(moins([x / h_s for x in moins(s[o], s["root"])], [x / h_c for x in moins(c[o], c["root"])]))
             for s, c in zip(ps, pc)]
        par_os[o] = {"max": round(max(e), 4), "min": round(min(e), 4)}
    pire = max(par_os, key=lambda o: par_os[o]["max"])
    angles = {}
    for seg, (a, b) in SEGMENTS.items():
        v = [angle(moins(s[b], s[a]), moins(c[b], c[a])) for s, c in zip(ps, pc)]
        angles[seg] = {"max": round(max(v), 1), "moyen": round(sum(v) / len(v), 1)}
    r = {"animation": nom, "duree_s": round(d, 3), "taille_source_cm": round(h_s, 1), "taille_cible_cm": round(h_c, 1),
         "os_le_plus_loin": pire, "ecart_par_os": par_os, "ecart_au_repos_par_os": repos, "angles_segments_deg": angles,
         "source": mesures_absolues(nom, ps, ref_s), "copie": mesures_absolues(nom, pc, ref_c)}
    pire_angle = max(angles, key=lambda s: angles[s]["max"])
    unreal.log_warning(f"PNJ DIAGNOSTIC : {nom} : os le plus loin {pire} ({par_os[pire]['min']:.3f} à {par_os[pire]['max']:.3f} ; "
                       f"au repos {repos[pire]:.3f}) ; pire angle {pire_angle} {angles[pire_angle]['max']} ° "
                       f"(moyen {angles[pire_angle]['moyen']}) ; source {r['source']} ; copie {r['copie']}")
    return r


try:
    m_s, m_c = unreal.load_asset(SOURCE_MESH), unreal.load_asset(CIBLE_MESH)
    sortie = [diagnostiquer(n, m_s, m_c) for n in TEMOINS]
    os.makedirs(os.path.dirname(RAPPORT), exist_ok=True)
    with open(RAPPORT, "w", encoding="utf-8") as f:
        json.dump(sortie, f, ensure_ascii=False, indent=1)
finally:
    unreal.SystemLibrary.quit_editor()
