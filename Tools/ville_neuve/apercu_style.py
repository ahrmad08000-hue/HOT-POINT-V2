"""Photos du style des personnages (fiche TM3, « passants » : le style du jeu est celui des packs police, militaire et SWAT,
consigne du créateur du 06/11). Ouvre les cartes de présentation des packs SANS les modifier ni les enregistrer, vise les premiers
personnages de chacune (de face et de côté) et prend des photos : Saved/Claude/TM3/style/<carte>_<k>_<vue>.png. Sert seulement à
décrire le style pour dessiner des civils inventés (aucun fichier des packs n'est repris dans la carte).

  python -I Tools/ville_neuve/lancer_unreal.py apercu_style --ecran
"""
import math
import os

import unreal

RACINE = unreal.Paths.project_dir()
DOSSIER = os.path.join(RACINE, "Saved", "Claude", "TM3", "style")
CARTES = ["/Game/Modular_Police/Maps/Preview_Presets", "/Game/Soldier_03/Maps/Presentation_Scene"]
PAR_CARTE = 4
etat = {"pas": "charger", "attente": 3.0, "carte": 0, "vues": [], "i": 0, "faites": []}


def personnages():
    acteurs = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    avec = [a for a in acteurs if a.get_components_by_class(unreal.SkeletalMeshComponent)]
    return avec[:PAR_CARTE]


def vues_de(nom_carte):
    sortie = []
    for k, a in enumerate(personnages()):
        origine, etendue = a.get_actor_bounds(False)
        haut = max(120.0, etendue.z * 2.0)
        d = haut * 1.5
        for vue, v in (("cote_y", a.get_actor_right_vector()), ("cote_x", a.get_actor_forward_vector())):
            pos = unreal.Vector(origine.x + v.x * d, origine.y + v.y * d, origine.z + haut * 0.1)
            lacet = math.degrees(math.atan2(-v.y, -v.x))
            sortie.append((f"{nom_carte}_{k + 1}_{vue}", pos, unreal.Rotator(roll=0, pitch=-4.0, yaw=lacet)))
    return sortie


def tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    ed = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if etat["pas"] == "charger":
        if etat["carte"] >= len(CARTES):
            unreal.unregister_slate_post_tick_callback(etat["rappel"])
            with open(os.path.join(DOSSIER, "style.txt"), "w", encoding="utf-8") as f:
                f.write("\n".join(etat["faites"]) + "\n")
            unreal.SystemLibrary.quit_editor()
            return
        etat["pas"], etat["attente"] = "en_chargement", 1e9
        ed.load_level(CARTES[etat["carte"]])
        ed.editor_set_game_view(True)
        etat["pas"], etat["attente"] = "lister", 6.0
    elif etat["pas"] == "lister":
        etat["vues"] = vues_de(CARTES[etat["carte"]].rsplit("/", 1)[1])
        etat["i"] = 0
        etat["pas"], etat["attente"] = "poser", 0.5
    elif etat["pas"] == "poser":
        if etat["i"] >= len(etat["vues"]):
            etat["carte"] += 1
            etat["pas"], etat["attente"] = "charger", 1.0
            return
        nom, pos, rot = etat["vues"][etat["i"]]
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(pos, rot)
        etat["pas"], etat["attente"] = "photo", 3.0
    elif etat["pas"] == "photo":
        nom = etat["vues"][etat["i"]][0]
        chemin = os.path.join(DOSSIER, nom + ".png").replace("\\", "/")
        unreal.SystemLibrary.execute_console_command(None, f'HighResShot 1400x1000 filename="{chemin}"')
        etat["faites"].append(chemin)
        etat["i"] += 1
        etat["pas"], etat["attente"] = "poser", 2.0


os.makedirs(DOSSIER, exist_ok=True)
etat["rappel"] = unreal.register_slate_post_tick_callback(tic)
