"""TP1 : photos des personnages pour le jugement du créateur (vérifications 2, 3 et 4 de la méthode). Éditeur AVEC écran :

  TP1_SCENE=peaux       python -I Tools/personnages/lancer.py photos --ecran     les 8 peaux côte à côte (vérification 3)
  TP1_SCENE=tenues      python -I Tools/personnages/lancer.py photos --ecran     chaque tenue en repos, marche, course, saut (vérification 2)
  TP1_SCENE=corpulence  python -I Tools/personnages/lancer.py photos --ecran     5 positions du curseur par tenue (vérification 4)
  TP1_SCENE=cheveux     python -I Tools/personnages/lancer.py photos --ecran     chaque coupe et chaque barbe, couleurs variées
  TP1_SCENE=cout        python -I Tools/personnages/lancer.py photos --ecran     images/s : 15 mannequins simples puis 15 habillés,
                                                                                   en course (vérification 6) → cout.txt
  TP1_SCENE=drapeau     python -I Tools/personnages/lancer.py photos --ecran     pull et veste des bandits de près, avant (matière
                                                                                   noire du pack, drapeau) et après (sans_drapeau.py)
  TP1_SCENE=accessoires python -I Tools/personnages/lancer.py photos --ecran     sacs à dos et gilets des packs portés par un bandit
                                                                                   (07/11 : sac à 6 emplacements, armure), pour les juger
  TP1_SCENE=ecusson     python -I Tools/personnages/lancer.py photos --ecran     épaules de la chemise de police de très près
                                                                                   (GAME_DESIGN §13 : aucun insigne d'un groupe réel)

Crée (ou réutilise) la carte d'essai /Game/Personnages/Tests/L_Personnages_Essai (modèle « Default » du moteur : sol, ciel, lumière),
y pose les personnages en rang, habillés par le code du jeu (UHotPointPersonnagesBibliotheque::Habiller : mêmes pièces, même peau,
même corpulence qu'en partie), et prend les photos dans Saved/Claude/TP1/photos/<scène>/. Méthode des photos reprise de
Tools/pnj/photos_civils.py (session civils) : un rappel à chaque image de l'interface, pas à pas, puis l'éditeur se ferme seul.
"""
import math
import os

import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SCENE = os.environ.get("TP1_SCENE", "peaux")
DOSSIER = os.path.join(RACINE, "Saved", "Claude", "TP1", "photos",
                       SCENE + ("_" + os.environ["TP1_TENUE"].lower() if os.environ.get("TP1_TENUE") else ""))
CARTE = "/Game/Personnages/Tests/L_Personnages_Essai"
MODELE = "/Engine/Maps/Templates/Template_Default"
MANNY = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
ANIMS = "/Game/Characters/Mannequins/Anims/Unarmed"
ECART_CM = 110.0
POSES_REPOS = [("repos", f"{ANIMS}/MM_Idle", 0.3)]
POSES_TOUTES = POSES_REPOS + [
    ("marche", f"{ANIMS}/Walk/MF_Unarmed_Walk_Fwd", 0.25),
    ("course", f"{ANIMS}/Jog/MF_Unarmed_Jog_Fwd", 0.0),
    ("saut", f"{ANIMS}/Jump/MM_Jump", 0.5),
]
etat = {"pas": "carte", "attente": 2.0, "i": 0, "v": 0, "acteurs": [], "faites": []}


def tenues_du_tableau():
    import csv
    with open(os.path.join(RACINE, "Data", "Personnages", "Tenues.csv"), encoding="utf-8") as f:
        return [r["Name"] for r in csv.DictReader(f)]


def pieces_de(emplacement):
    import csv
    with open(os.path.join(RACINE, "Data", "Personnages", "Pieces.csv"), encoding="utf-8") as f:
        return [r["Name"] for r in csv.DictReader(f) if r["emplacement"] == emplacement]


def rang():
    """La liste (étiquette, tenue, peau, corpulence) des personnages à poser, selon la scène."""
    tenues = tenues_du_tableau()
    bandit = os.environ.get("TP1_TENUE", tenues[1] if len(tenues) > 1 else tenues[0])
    coupes, barbes = pieces_de("Cheveux"), pieces_de("Barbe")
    coupe = coupes[0] if coupes else ""
    if SCENE == "peaux":
        return [(f"peau_{p + 1}", bandit, p, 128, coupe, "", 0) for p in range(8)]
    if SCENE == "tenues":
        return [(t.lower(), t, 3, 128, coupe, "", 0) for t in tenues]
    if SCENE == "corpulence":
        # une tenue à la fois (TP1_TENUE, sinon celle des bandits par défaut), pour des photos assez proches pour juger
        return [(f"{bandit.lower()}_{c:+.1f}", bandit, 3, int(round((c + 1) / 2 * 255)), coupe, "", 0) for c in (-1.0, -0.5, 0.0, 0.5, 1.0)]
    if SCENE == "cout":
        return []
    if SCENE == "accessoires":
        return [(nom, "PULL_SOMBRE", 3, 128, coupe, "", 0) for nom in ACCESSOIRES]
    if SCENE == "ecusson":
        return [("uniforme", "UNIFORME", 3, 128, coupe, "", 0)]
    if SCENE == "drapeau":
        # « avant » : la matière noire du pack remise sur la pièce (drapeau) ; « après » : la nôtre (Pieces.csv)
        return [("pull_avant", "PULL_SOMBRE", 3, 128, coupe, "", 0), ("pull_apres", "PULL_SOMBRE", 3, 128, coupe, "", 0),
                ("veste_avant", "CAGOULE", 3, 128, coupe, "", 0), ("veste_apres", "CAGOULE", 3, 128, coupe, "", 0)]
    if SCENE == "cheveux":
        # chaque coupe (couleurs variées), puis chaque barbe (avec la coupe courte), peaux variées
        rang_ = [(f"{c.lower()}", bandit, (2 * k) % 8, 128, c, "", k % 8) for k, c in enumerate(coupes)]
        rang_ += [(f"{b.lower()}", bandit, (2 * k + 5) % 8, 128, coupe, b, (k + 3) % 8) for k, b in enumerate(barbes)]
        return rang_
    raise RuntimeError(f"scène inconnue : {SCENE}")


def vues(n):
    """(nom, lacet des personnages, caméra) : de face (un peu de trois quarts), de profil, de dos ; et un gros plan des visages."""
    largeur = (n - 1) * ECART_CM
    cx = largeur / 2
    d = max(380.0, largeur * 1.1)
    a = math.radians(100.0)
    loin = (unreal.Vector(cx + math.cos(a) * d, math.sin(a) * d, 110.0),
            unreal.Rotator(roll=0.0, pitch=-4.0, yaw=math.degrees(math.atan2(-math.sin(a), -math.cos(a)))))
    gros = (unreal.Vector(cx, max(140.0, largeur * 0.62), 160.0), unreal.Rotator(roll=0.0, pitch=-3.0, yaw=-90.0))
    liste = [("face", 0.0, loin), ("profil", -90.0, loin), ("dos", 180.0, loin)]
    if SCENE in ("peaux", "cheveux"):
        liste.append(("visages", 0.0, gros))
    if SCENE == "ecusson":
        # les deux épaules de très près (70 cm), à leur hauteur
        pres = (unreal.Vector(cx, 70.0, 148.0), unreal.Rotator(roll=0.0, pitch=-4.0, yaw=-90.0))
        return [("profil_gauche", -90.0, pres), ("profil_droit", 90.0, pres), ("face", 0.0, pres)]
    if SCENE == "drapeau":
        # de près, à hauteur d'épaule : les deux manches (profils), la poitrine (face) et le dos
        pres = (unreal.Vector(cx, max(240.0, largeur * 0.72), 135.0), unreal.Rotator(roll=0.0, pitch=-3.0, yaw=-90.0))
        return [("face", 0.0, pres), ("profil_gauche", -90.0, pres), ("profil_droit", 90.0, pres), ("dos", 180.0, pres)]
    if SCENE == "corpulence":
        # de face et de profil, assez près pour voir le ventre, la taille et les bras
        pres = (unreal.Vector(cx, max(260.0, largeur * 0.75), 100.0), unreal.Rotator(roll=0.0, pitch=-2.0, yaw=-90.0))
        liste = [("face", 0.0, pres), ("profil", -90.0, pres), ("trois_quarts", -35.0, pres)]
    return liste


# 07/11 : sacs à dos (sac à 6 emplacements, GAME_DESIGN §4) et gilets (armure, §6) des packs déjà dans le projet, portés par un
# bandit pour les juger ; chacun sur un acteur à part, collé au personnage et mené par son squelette (même méthode que nos pièces)
ACCESSOIRES = {
    "sac_militaire": "/Game/Soldier_03/Mesh/Modular_Parts/SK_Backpack",
    "poche_militaire": "/Game/Soldier_03/Mesh/Modular_Parts/SK_Back_Bag",
    "sac_police_noir": "/Game/Modular_Police/Mesh/Male/Backpacks_Modules/Bacpack_Molly/SKM_Backpack_Molly_1_Black",
    "dos_police_noir": "/Game/Modular_Police/Mesh/Male/Backpacks_Modules/Police_Back/SKM_Police_Back_Black",
    "gilet_noir": "/Game/Modular_Police/Mesh/Male/Chest_Modules/Bulletproof_Vest/SKM_Bulletproof_Vest_Black",
    "gilet_beige": "/Game/Modular_Police/Mesh/Male/Chest_Modules/Bulletproof_Vest/SKM_Bulletproof_Vest_Bege",
    "gilet_lourd": "/Game/Soldier_03/Mesh/Modular_Parts/SK_Armor",
    "gilet_police": "/Game/Modular_Police/Mesh/Male/Chest_Modules/Police_Vest/SKM_Police_Vest",
}


def porter(acteur, chemin):
    """Pose une pièce d'un pack sur le personnage, sans la mettre dans nos tableaux : acteur à part, collé, mené par le squelette."""
    maillage = unreal.load_asset(chemin)
    if not maillage:
        unreal.log_error(f"TP1 PHOTOS ERREUR : introuvable : {chemin}")
        return
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    piece = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, acteur.get_actor_location(), acteur.get_actor_rotation())
    piece.skeletal_mesh_component.set_skeletal_mesh_asset(maillage)
    piece.attach_to_actor(acteur, "", unreal.AttachmentRule.SNAP_TO_TARGET, unreal.AttachmentRule.SNAP_TO_TARGET,
                          unreal.AttachmentRule.KEEP_WORLD, False)
    piece.skeletal_mesh_component.set_leader_pose_component(acteur.skeletal_mesh_component)
    unreal.log(f"TP1 photos : {acteur.get_actor_label()} porte {maillage.get_name()}")
    etat["faites"].append(f"{acteur.get_actor_label()} : {chemin}")


MATIERES_DU_PACK = {   # pièce du pack → sa matière noire d'origine (avec drapeau), pour la photo « avant »
    "SK_Pullover": "/Game/Soldier_03/Materials/Skin_01_Black/MI_Pulover_Black",
    "SK_Jacket": "/Game/Soldier_03/Materials/Skin_01_Black/MI_Jacket_Black",
}


def matieres(acteur, avant):
    """Sur la photo « avant », remet la matière du pack sur le pull ou la veste ; écrit au journal la matière de chaque pièce."""
    for comp in acteur.get_components_by_class(unreal.SkeletalMeshComponent):
        maillage = comp.get_skeletal_mesh_asset()
        nom = maillage.get_name() if maillage else ""
        if nom in MATIERES_DU_PACK:
            if avant:
                mi = unreal.load_asset(MATIERES_DU_PACK[nom])
                for k in range(comp.get_num_materials()):
                    comp.set_material(k, mi)
            noms = [comp.get_material(k).get_path_name() for k in range(comp.get_num_materials())]
            unreal.log(f"TP1 photos : {acteur.get_actor_label()} : {nom} → {', '.join(noms)}")
            etat["faites"].append(f"{acteur.get_actor_label()} : {nom} → {', '.join(noms)}")


def duree_de(anim):
    try:
        return anim.get_play_length()
    except Exception:
        return unreal.AnimationLibrary.get_sequence_length(anim)


def poser(i):
    nom, chemin, moment = (POSES_TOUTES if SCENE == "tenues" else POSES_REPOS)[i]
    anim = unreal.load_asset(chemin)
    for a in etat["acteurs"]:
        comp = a.skeletal_mesh_component
        comp.set_update_animation_in_editor(True)
        comp.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        comp.set_animation(anim)
        comp.set_position(moment * duree_de(anim), False)
        comp.override_animation_data(anim, False, False, moment * duree_de(anim), 0.0)
    return nom


COUT_SECONDES = 8.0


def _tic_cout(dt):
    """Vérification 6 : 15 personnages qui courent ; images/s mesurées 8 s en mannequins simples, puis 8 s habillés."""
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    c = etat.setdefault("cout", {"pas": "pose", "attente": 0.0})
    c["attente"] -= dt
    if c["pas"] == "pose":
        manny = unreal.load_asset(MANNY)
        course = unreal.load_asset(f"{ANIMS}/Jog/MF_Unarmed_Jog_Fwd")
        for k in range(15):
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector((k % 5) * 120.0, (k // 5) * 140.0, 0.0),
                                           unreal.Rotator(0.0, 0.0, 0.0))
            comp = a.skeletal_mesh_component
            comp.set_skeletal_mesh_asset(manny)
            comp.set_update_animation_in_editor(True)
            comp.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
            comp.set_animation(course)
            comp.play(True)
            etat["acteurs"].append(a)
        pos = unreal.Vector(240.0, 900.0, 220.0)
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(
            pos, unreal.Rotator(roll=0.0, pitch=-12.0, yaw=-90.0))
        unreal.SystemLibrary.execute_console_command(None, "t.MaxFPS 0")
        unreal.SystemLibrary.execute_console_command(None, "r.VSync 0")   # sinon plafond de l'écran (120 images/s le 06/11)
        c.update(pas="attente_nus", attente=4.0)
    elif c["pas"] == "attente_nus" and c["attente"] <= 0:
        c.update(pas="mesure_nus", temps=0.0, images=0)
    elif c["pas"] in ("mesure_nus", "mesure_habilles"):
        c["temps"] += dt
        c["images"] += 1
        if c["temps"] >= COUT_SECONDES:
            c[c["pas"]] = c["images"] / c["temps"]
            if c["pas"] == "mesure_nus":
                tenues = tenues_du_tableau()
                coupes, barbes = pieces_de("Cheveux"), pieces_de("Barbe")
                for k, a in enumerate(etat["acteurs"]):
                    n = unreal.HotPointPersonnagesBibliotheque.habiller(
                        a.skeletal_mesh_component, tenues[k % len(tenues)], k % 8, (k * 37) % 256,
                        coupes[k % len(coupes)] if coupes else "", barbes[k % len(barbes)] if k % 2 and barbes else "", k % 8)
                    etat.setdefault("pieces", []).append(n)
                c.update(pas="attente_habilles", attente=4.0)
            else:
                nus, habilles = c["mesure_nus"], c["mesure_habilles"]
                perte = 100.0 * (nus - habilles) / nus if nus > 0 else 0.0
                texte = (f"15 mannequins simples : {nus:.1f} images/s\n15 personnages habillés : {habilles:.1f} images/s "
                         f"({sum(etat.get('pieces', []))} pièces)\nperte : {perte:.1f} % (seuil de la méthode : 10 %)\n")
                with open(os.path.join(DOSSIER, "cout.txt"), "w", encoding="utf-8") as f:
                    f.write(texte)
                unreal.log("TP1 photos : coût : " + texte.replace("\n", " ; "))
                chemin = os.path.join(DOSSIER, "cout.png").replace("\\", "/")
                unreal.SystemLibrary.execute_console_command(None, f'HighResShot 1800x900 filename="{chemin}"')
                c.update(pas="fin", attente=3.0)
    elif c["pas"] == "attente_habilles" and c["attente"] <= 0:
        c.update(pas="mesure_habilles", temps=0.0, images=0)
    elif c["pas"] == "fin" and c["attente"] <= 0:
        unreal.unregister_slate_post_tick_callback(etat["rappel"])
        unreal.SystemLibrary.quit_editor()


def tic(dt):
    try:
        _tic(dt)
    except Exception:
        import traceback
        unreal.log_error("TP1 PHOTOS ERREUR : " + traceback.format_exc())
        unreal.unregister_slate_post_tick_callback(etat["rappel"])
        unreal.SystemLibrary.quit_editor()


def _tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if etat["pas"] == "carte":
        # le chargement d'une carte fait tourner l'interface, qui rappelle ce même tic : on le neutralise d'abord (photos_civils.py)
        etat["pas"], etat["attente"] = "en_chargement", 1e9
        neuve = not unreal.EditorAssetLibrary.does_asset_exist(CARTE)
        monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if neuve:
            les.new_level_from_template(CARTE, MODELE)
        elif not monde.get_path_name().startswith(CARTE):
            # mieux : ouvrir l'éditeur directement sur la carte (TP1_CARTE, lancer.py) ; changer de carte pendant le chargement
            # de la carte de démarrage fait planter le moteur
            les.load_level(CARTE)
        monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if not monde.get_path_name().startswith(CARTE):
            raise RuntimeError(f"carte ouverte {monde.get_path_name()} au lieu de {CARTE} : arrêt sans rien poser ni enregistrer")
        for vieux in eas.get_all_level_actors():
            if isinstance(vieux, unreal.SkeletalMeshActor):
                eas.destroy_actor(vieux)
        manny = unreal.load_asset(MANNY)
        for k, (etiquette, tenue, peau, corpulence, cheveux, barbe, couleur) in enumerate(rang()):
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(k * ECART_CM, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
            a.skeletal_mesh_component.set_skeletal_mesh_asset(manny)
            a.set_actor_label(etiquette)
            n = unreal.HotPointPersonnagesBibliotheque.habiller(a.skeletal_mesh_component, tenue, peau, corpulence, cheveux, barbe, couleur)
            unreal.log(f"TP1 photos : {etiquette} : {n} pièce(s)")
            if n == 0:
                unreal.log_error(f"TP1 PHOTOS ERREUR : aucune pièce pour {etiquette} ({tenue})")
            if SCENE == "drapeau":
                matieres(a, etiquette.endswith("_avant"))
            if SCENE == "accessoires" and etiquette in ACCESSOIRES:
                porter(a, ACCESSOIRES[etiquette])
            etat["acteurs"].append(a)
        if neuve:                      # enregistrer juste après destroy_actor fait planter l'éditeur (photos_civils.py)
            les.save_current_level()
        les.editor_set_game_view(True)
        if SCENE == "cout":
            etat["pas"], etat["attente"] = "cout", 2.0
            return
        etat["vues"] = vues(len(etat["acteurs"]))
        etat["pas"], etat["attente"] = "pose", 8.0
    elif etat["pas"] == "cout":
        _tic_cout(dt)
    elif etat["pas"] == "pose":
        poses = POSES_TOUTES if SCENE == "tenues" else POSES_REPOS
        if etat["i"] >= len(poses):
            unreal.unregister_slate_post_tick_callback(etat["rappel"])
            with open(os.path.join(DOSSIER, "photos.txt"), "w", encoding="utf-8") as f:
                f.write("\n".join(etat["faites"]) + "\n")
            unreal.SystemLibrary.quit_editor()
            return
        etat["nom_pose"] = poser(etat["i"])
        etat["v"] = 0
        etat["pas"], etat["attente"] = "camera", 2.0
    elif etat["pas"] == "camera":
        if etat["v"] >= len(etat["vues"]):
            etat["i"] += 1
            etat["pas"], etat["attente"] = "pose", 0.5
            return
        nom, lacet, (pos, rot) = etat["vues"][etat["v"]]
        for a in etat["acteurs"]:
            a.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=lacet), False)
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(pos, rot)
        etat["pas"], etat["attente"] = "photo", 2.5
    elif etat["pas"] == "photo":
        nom = f"{etat['nom_pose']}_{etat['vues'][etat['v']][0]}"
        chemin = os.path.join(DOSSIER, nom + ".png").replace("\\", "/")
        unreal.SystemLibrary.execute_console_command(None, f'HighResShot 1800x900 filename="{chemin}"')
        etat["faites"].append(chemin)
        etat["v"] += 1
        etat["pas"], etat["attente"] = "camera", 2.0


os.makedirs(DOSSIER, exist_ok=True)
etat["rappel"] = unreal.register_slate_post_tick_callback(tic)
