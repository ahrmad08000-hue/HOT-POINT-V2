"""Gestes des joueurs autour des voitures (fiche TC1 E21, S2, 12/11) : mesure NOS copies reciblées sur Manny
(/Game/Animations/Reciblees/CIA, faites par Tools/pnj/recibler_pack.py avec PNJ_PACK=CIA) pour les poser sur nos voitures :
durée, mouvement racine, trajet du bassin, de la tête et des mains (repère du composant, cm) à 25 instants. Sans écran :

  python -I Tools/voitures_3d/lancer_unreal_tc1.py mesurer_gestes

Sortie : Saved/Claude/S2/gestes/mesures.json et une ligne « TC1 GESTES » par animation dans le journal d'Unreal.
"""
import json
import os

import unreal

DOSSIER = "/Game/Animations/Reciblees/CIA"
MANNY = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
SORTIE = os.path.join(unreal.Paths.project_dir(), "Saved", "Claude", "S2", "gestes", "mesures.json")
OS = ["root", "pelvis", "head", "hand_l", "hand_r", "foot_l", "foot_r"]
INSTANTS = 25
APE = unreal.AnimPoseExtensions


def journal(texte):
    unreal.log_warning(f"TC1 GESTES : {texte}")


def premier(r, type_):
    return next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, type_))


def xyz(v):
    return [round(v.x, 1), round(v.y, 1), round(v.z, 1)]


def mesurer(anim, manny):
    opts = unreal.AnimPoseEvaluationOptions()
    opts.set_editor_property("optional_skeletal_mesh", manny)
    d = anim.get_play_length()
    trajets = {o: [] for o in OS}
    p = None
    for k in range(INSTANTS):
        t = d * k / (INSTANTS - 1)
        p = premier(APE.get_anim_pose_at_time(anim, min(t, d - 1e-3), opts), unreal.AnimPose)
        for o in OS:
            tr = APE.get_bone_pose(p, o, unreal.AnimPoseSpaces.WORLD)
            trajets[o].append(xyz(tr.translation) + [round(tr.rotation.rotator().yaw, 1)])
    debout = {o: xyz(APE.get_ref_bone_pose(p, o, unreal.AnimPoseSpaces.WORLD).translation) for o in ("pelvis", "head")}
    racine = None
    try:
        racine = bool(anim.get_editor_property("enable_root_motion"))
    except Exception:
        pass
    return {"duree_s": round(d, 3), "mouvement_racine": racine, "debout": debout, "trajets": trajets}


# Les gestes joués par le personnage lui-même restent sur place : mouvement racine activé sur nos copies, que le jeu joue en
# « IgnoreRootMotion » (méthode des blessés de S5) ; l'entrée (doublure) garde son bassin dans le maillage.
SUR_PLACE = ["CIA_Car_Exit_Driver", "CIA_Car_Exit_Passenger_Left_Door", "CIA_Car_Exit_Passenger_Right_Door", "CIA_Car_Steal",
             "CIA_Car_Try_Open_Left", "CIA_Car_Try_Open_Right"]


def racine_sur_place():
    for nom in SUR_PLACE:
        anim = unreal.load_asset(f"{DOSSIER}/{nom}")
        if anim is None:
            journal(f"{nom} : absente")
            continue
        anim.set_editor_property("enable_root_motion", True)
        unreal.EditorAssetLibrary.save_loaded_asset(anim, False)
        journal(f"{nom} : mouvement racine activé")


rapport = {"dossier": DOSSIER, "instants": INSTANTS, "os": OS, "animations": {}}
try:
    racine_sur_place()
    manny = unreal.load_asset(MANNY)
    registre = unreal.AssetRegistryHelpers.get_asset_registry()
    for d in sorted(registre.get_assets_by_path(DOSSIER, recursive=True), key=lambda x: str(x.asset_name)):
        if str(d.asset_class_path.asset_name) != "AnimSequence":
            continue
        nom = str(d.asset_name)
        try:
            m = mesurer(d.get_asset(), manny)
        except Exception as ex:
            journal(f"{nom} : ERREUR {ex!r}")
            continue
        rapport["animations"][nom] = m
        b = m["trajets"]["pelvis"]
        r = m["trajets"]["root"]
        journal(f"{nom} : {m['duree_s']} s, racine {m['mouvement_racine']}, bassin {b[0][:3]} -> {b[-1][:3]}, racine {r[0][:3]} -> {r[-1][:3]}")
    os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
    with open(SORTIE, "w", encoding="utf-8") as f:
        json.dump(rapport, f, ensure_ascii=False, indent=1)
    journal(f"FIN {len(rapport['animations'])} animations mesurées -> {SORTIE}")
finally:
    unreal.SystemLibrary.quit_editor()
