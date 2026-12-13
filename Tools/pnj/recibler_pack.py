"""PNJ civils : recible sur Manny les animations d'un pack fait sur le mannequin d'Unreal 4 (d'abord IRAP, 08/11), même méthode que
Tools/pnj/recibler.py (TASKS/TM2-methode-civils.md §7), avec les contrôles de la version 2 (leçon du 07/11) : on compare la copie à
l'animation d'origine, en angles de segments (insensibles aux proportions), jamais à un critère que la source ne remplit pas. Sans écran :

  PNJ_PACK=IRAP python -I Tools/ville_neuve/lancer_unreal.py ../pnj/recibler_pack

Le pack n'est pas modifié ; IK Rig et recibleur dans /Game/PNJ/Animations/Reciblage, copies dans /Game/Animations/Reciblees/<pack>.
Résultats : Saved/Claude/PNJ/reciblage/controle_<pack>.json et les lignes « PNJ RECIBLAGE » du journal d'Unreal.
"""
import json
import math
import os

import unreal

PACKS = {
    "IRAP": {"anims": "/Game/IRAP/Animations", "maillage": "/Game/IRAP/EpicContent/Mannequin/Character/Mesh/SK_Mannequin",
             "temoins": ["Front_Knocked", "Back_Knocked", "Front_Injured_Idle", "Back_Injured_Idle", "Front_Revive",
                         "Front_Crawl_Forward"]},
    # S2 voitures-police (12/11) : gestes des joueurs autour des voitures (monter, descendre, forcer, sortir un conducteur)
    "CIA": {"anims": "/Game/CarInteractAnimations_VOL1/Animations",
            "maillage": "/Game/CarInteractAnimations_VOL1/DemoAssets/UE4_Mannequin/Mesh/SK_Mannequin",
            "temoins": ["CIA_Car_Enter_Driver", "CIA_Car_Exit_Driver", "CIA_Car_Steal", "CIA_Car_Try_Open_Left", "CIA_Car_Idle_Driver"]},
    # S16 systemes-complets (13/11) : gestes du pack TPS/FPS du créateur que notre base Narrative n'a pas (ramper, soins, plaque de gilet,
    # changement d'arme, fusil à pompe et fusil de précision) ; « dossiers » : seulement ces sous-dossiers (le pack a 772 animations,
    # dont celles des bras de 1re personne, sur un autre squelette)
    "TPSFPS": {"anims": "/Game/TPSFPSCharacterSystemV2/Animation",
               "maillage": "/Game/TPSFPSCharacterSystemV2/Demo/Characters/TP_Mannequin_FullBody/Mesh/SK_TP_Mannequin_FullBody_Mesh",
               # 13/11 matin : toute la 3e personne (8 familles d'armes, postures, tir, équipement) ; les bras de 1re personne gardent leur squelette
               "dossiers": ["/CharacterTP/", "/EquipmentTP/", "/FirearmsTP/"],
               "temoins": ["AS_TP_PRONE_BLIND_MOVEFORWARD", "AS_TP_PRONE_NOWEAPON_IDLE", "AS_TP_STAND_EQUIPMENT_USE_MedKit",
                           "AS_TP_STAND_EQUIPMENT_USE_StimShot", "AS_TP_STAND_EQUIPMENT_USE_ArmorPlate", "AS_TP_SWITCHFIREARM_UP"]},
}
NOM = os.environ.get("PNJ_PACK", "IRAP")
P = PACKS[NOM]
CIBLE_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
RIGS = "/Game/PNJ/Animations/Reciblage"
SORTIE = f"/Game/Animations/Reciblees/{NOM}"
RAPPORT = os.path.join(unreal.Paths.project_dir(), "Saved", "Claude", "PNJ", "reciblage", f"controle_{NOM}.json")
# Objets à mesurer avec ce tour (fiche TM2) : le sac à main de YI_Luggage.
OBJETS = ["/Game/YI_Luggage/Meshes/Luggage_B/Static/SM_Handbag02"]

# Contrôles v2, fixés avant le lancement (méthode §7, « Contrôles, version 2 ») : 24 instants par animation témoin.
SEGMENTS = {"bras_g": ("upperarm_l", "lowerarm_l"), "avant_bras_g": ("lowerarm_l", "hand_l"),
            "bras_d": ("upperarm_r", "lowerarm_r"), "avant_bras_d": ("lowerarm_r", "hand_r"),
            "cuisse_g": ("thigh_l", "calf_l"), "jambe_g": ("calf_l", "foot_l"),
            "cuisse_d": ("thigh_r", "calf_r"), "jambe_d": ("calf_r", "foot_r"),
            "dos": ("pelvis", "neck_01"), "epaules": ("upperarm_l", "upperarm_r")}
ANGLE_MAX = 5.0             # degrés, moyenne sur l'animation, chaque segment sauf les avant-bras
ANGLE_AVANT_BRAS_MAX = 12.0  # décalage fixe du coude connu et accepté (décision du 07/11)
BASSIN_ECART_MAX = 0.05     # hauteur du bassin rapportée à sa hauteur debout : copie contre source
SOL_MARGE_CM = 2.0          # le point le plus bas de la copie ne descend pas plus bas que celui de la source (à l'échelle)
OS_BAS = ["pelvis", "head", "hand_l", "hand_r", "foot_l", "foot_r", "ball_l", "ball_r", "spine_01"]
INSTANTS = 24

APE = unreal.AnimPoseExtensions
EAL = unreal.EditorAssetLibrary
SOURCE = unreal.RetargetSourceOrTarget.SOURCE
CIBLE = unreal.RetargetSourceOrTarget.TARGET


def journal(texte):
    unreal.log_warning(f"PNJ RECIBLAGE : {texte}")


def premier(r, type_):
    return next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, type_))


def charger(chemin):
    a = unreal.load_asset(chemin)
    if a is None:
        raise RuntimeError(f"absent : {chemin}")
    return a


def ik_rig(nom, maillage, garder=False):
    chemin = f"{RIGS}/{nom}"
    if EAL.does_asset_exist(chemin):
        if garder:
            return charger(chemin)
        EAL.delete_asset(chemin)
    rig = unreal.IKRigDefinitionFactory.create_new_ik_rig_asset(RIGS, nom)
    c = unreal.IKRigController.get_controller(rig)
    if not c.set_skeletal_mesh(maillage):
        raise RuntimeError(f"{nom} : maillage refusé")
    if not c.apply_auto_generated_retarget_definition():
        raise RuntimeError(f"{nom} : squelette non reconnu par Epic")
    EAL.save_loaded_asset(rig, False)
    journal(f"{nom} fait (chaînes et bassin d'Epic)")
    return rig


def recibleur(nom, rig_s, rig_c, m_s, m_c):
    chemin = f"{RIGS}/{nom}"
    if EAL.does_asset_exist(chemin):
        EAL.delete_asset(chemin)
    if EAL.does_asset_exist(chemin):
        # suppression refusée (encore référencé) : on le reprend et on le règle de nouveau ; AddDefaultOps n'ajoute pas deux fois
        # une opération déjà là (IKRetargeterController.h l.156-160)
        rtg = charger(chemin)
        journal(f"{nom} repris (suppression refusée)")
    else:
        fabrique = unreal.IKRetargetFactory() if hasattr(unreal, "IKRetargetFactory") else None
        rtg = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, RIGS, unreal.IKRetargeter, fabrique)
    if rtg is None:
        raise RuntimeError(f"{nom} : création refusée")
    c = unreal.IKRetargeterController.get_controller(rtg)
    c.set_ik_rig(SOURCE, rig_s)
    c.set_ik_rig(CIBLE, rig_c)
    c.set_preview_mesh(SOURCE, m_s)
    c.set_preview_mesh(CIBLE, m_c)
    c.add_default_ops()
    c.assign_ik_rig_to_all_ops(SOURCE, rig_s)
    c.assign_ik_rig_to_all_ops(CIBLE, rig_c)
    c.auto_map_chains(unreal.AutoMapChainType.EXACT, True)
    c.auto_align_all_bones(CIBLE)
    EAL.save_loaded_asset(rtg, False)
    journal(f"{nom} fait")
    return rtg


def animations():
    registre = unreal.AssetRegistryHelpers.get_asset_registry()
    return [d for d in registre.get_assets_by_path(P["anims"], recursive=True)
            if str(d.asset_class_path.asset_name) == "AnimSequence"
            and ("dossiers" not in P or any(m in str(d.package_name) for m in P["dossiers"]))]


def lot(rtg, m_s, m_c, choisies):
    journal(f"{len(choisies)} animations à recibler vers {SORTIE}")
    # Dossier vidé avant le lot, et « écraser » coupé : en 5.8, OverwriteExistingAssets renomme et supprime des assets pendant le lot
    # (IKRetargetBatchOperation.cpp l.763-807), puis RunBatchRetarget lit un objet détruit en fabriquant la liste rendue (l.1003 :
    # plantage du 08/11, EXCEPTION_ACCESS_VIOLATION dans GetAssetRegistryTags).
    if EAL.does_directory_exist(SORTIE):
        EAL.delete_directory(SORTIE)
    e = unreal.IKRetargetBatchOperationInputs()
    e.set_editor_property("assets_to_retarget", choisies)
    e.set_editor_property("source_mesh", m_s)
    e.set_editor_property("target_mesh", m_c)
    e.set_editor_property("ik_retarget_asset", rtg)
    e.set_editor_property("target_path", SORTIE)
    e.set_editor_property("use_source_path", False)
    e.set_editor_property("include_referenced_assets", False)
    e.set_editor_property("overwrite_existing_files", False)
    faites = unreal.IKRetargetBatchOperation.run_batch_retarget(e)
    EAL.save_directory(SORTIE, only_if_is_dirty=False, recursive=True)
    noms = sorted(str(d.asset_name) for d in faites)
    attendus = sorted(str(d.asset_name) for d in choisies)
    if noms != attendus:
        journal(f"noms changés pendant le lot : {sorted(set(noms) ^ set(attendus))}")
    journal(f"{len(faites)} copies enregistrées")
    return len(faites)


def poses(anim, maillage):
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("optional_skeletal_mesh", maillage)
    d = anim.get_play_length()
    noms = set(OS_BAS) | {o for s in SEGMENTS.values() for o in s}
    sortie, p = [], None
    for k in range(INSTANTS):
        p = premier(APE.get_anim_pose_at_time(anim, d * k / INSTANTS, opts), unreal.AnimPose)
        sortie.append({o: tuple(getattr(APE.get_bone_pose(p, o, unreal.AnimPoseSpaces.WORLD).translation, c) for c in "xyz")
                       for o in noms})
    ref = {o: tuple(getattr(APE.get_ref_bone_pose(p, o, unreal.AnimPoseSpaces.WORLD).translation, c) for c in "xyz")
           for o in noms | {"head"}}
    return sortie, ref


def moins(a, b):
    return tuple(x - y for x, y in zip(a, b))


def angle(u, v):
    nu, nv = math.sqrt(sum(x * x for x in u)), math.sqrt(sum(x * x for x in v))
    c = sum(x * y for x, y in zip(u, v)) / max(nu * nv, 1e-9)
    return math.degrees(math.acos(max(-1.0, min(1.0, c))))


def controler(nom, sources, m_s, m_c):
    a_s = sources[nom].get_asset()
    a_c = charger(f"{SORTIE}/{nom}")
    ps, ref_s = poses(a_s, m_s)
    pc, ref_c = poses(a_c, m_c)
    h_s, h_c = ref_s["head"][2], ref_c["head"][2]
    angles = {seg: round(sum(angle(moins(s[b], s[a]), moins(c[b], c[a])) for s, c in zip(ps, pc)) / INSTANTS, 1)
              for seg, (a, b) in SEGMENTS.items()}
    bassin = max(abs(s["pelvis"][2] / ref_s["pelvis"][2] - c["pelvis"][2] / ref_c["pelvis"][2]) for s, c in zip(ps, pc))
    bas_s = min(min(s[o][2] for o in OS_BAS) for s in ps) * h_c / h_s
    bas_c = min(min(c[o][2] for o in OS_BAS) for c in pc)
    enfonce = bas_s - bas_c
    pire = max((a for a in angles if not a.startswith("avant_bras")), key=lambda a: angles[a])
    ok = (angles[pire] <= ANGLE_MAX and max(angles["avant_bras_g"], angles["avant_bras_d"]) <= ANGLE_AVANT_BRAS_MAX
          and bassin <= BASSIN_ECART_MAX and enfonce <= SOL_MARGE_CM)
    journal(f"{nom} : pire segment {pire} {angles[pire]} °, avant-bras {angles['avant_bras_g']}/{angles['avant_bras_d']} °, "
            f"bassin {bassin:.3f}, enfoncement {enfonce:.1f} cm -> {'VERT' if ok else 'ROUGE'}")
    return {"animation": nom, "angles_moyens_deg": angles, "ecart_bassin": round(bassin, 3), "enfoncement_cm": round(enfonce, 1),
            "vert": ok}


def mesurer():
    sortie = []
    for chemin in OBJETS:
        sm = unreal.load_asset(chemin)
        if sm is None:
            journal(f"objet absent : {chemin}")
            continue
        b = sm.get_bounding_box()
        t = [round(b.max.x - b.min.x, 1), round(b.max.y - b.min.y, 1), round(b.max.z - b.min.z, 1)]
        sortie.append({"objet": chemin, "taille_cm": t})
        journal(f"objet {chemin} : {t[0]} x {t[1]} x {t[2]} cm")
    return sortie


try:
    rapport = {"pack": NOM, "objets": mesurer()}
    m_s, m_c = charger(P["maillage"]), charger(CIBLE_MESH)
    toutes = animations()
    if EAL.does_directory_exist(SORTIE):          # copies d'un essai précédent : elles retiennent le recibleur
        EAL.delete_directory(SORTIE)
    rig_s = ik_rig(f"IK_UE4_{NOM}", m_s)
    rig_c = ik_rig("IK_Manny", m_c, garder=True)
    rtg = recibleur(f"RTG_UE4_{NOM}_vers_Manny", rig_s, rig_c, m_s, m_c)
    rapport["choisies"], rapport["copies"] = len(toutes), lot(rtg, m_s, m_c, toutes)
    sources = {str(d.asset_name): d for d in toutes}
    rapport["controles"] = [controler(n, sources, m_s, m_c) for n in P["temoins"]]
    verts = sum(1 for c in rapport["controles"] if c["vert"])
    journal(f"BILAN : {verts}/{len(P['temoins'])} animations témoins vertes")
    os.makedirs(os.path.dirname(RAPPORT), exist_ok=True)
    with open(RAPPORT, "w", encoding="utf-8") as f:
        json.dump(rapport, f, ensure_ascii=False, indent=1)
finally:
    unreal.SystemLibrary.quit_editor()
