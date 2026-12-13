"""Photos de la ville neuve (fiche TM3, TM3b tâche 4 ; vues de TM3d). Script d'Unreal, éditeur AVEC écran :

  python -I Tools/ville_neuve/lancer_unreal.py photos --ecran

Ouvre /Game/VilleNeuve/L_VilleNeuve, attend la préparation des matières, pose la caméra de l'éditeur sur chaque vue de VUES,
prend une photo (HighResShot) et ferme l'éditeur. Photos : Saved/Claude/TM3/photos/<nom>.png ; liste : photos.txt.
"""
import math
import os

import unreal

import plan as P

CARTE = "/Game/VilleNeuve/L_VilleNeuve"
DOSSIER = os.path.join(P.SORTIE, "photos")
ATTENTE_DEPART_S = 45.0       # matières et lumière préparées
ATTENTE_VUE_S = 6.0           # images de la vue qui se stabilisent avant la photo
APRES_PHOTO_S = 3.0
RESOLUTION = "1920x1080"


def vise(depuis, vers):
    dx, dy, dz = vers[0] - depuis[0], vers[1] - depuis[1], vers[2] - depuis[2]
    lacet = math.degrees(math.atan2(dy, dx))
    tangage = math.degrees(math.atan2(dz, math.hypot(dx, dy)))
    return depuis, tangage, lacet


def sol(x, y, dessus):
    """(x, y, hauteur du sol + dessus) : pour les vues prises à hauteur d'homme ou de voiture."""
    if "plan" not in _PLAN:
        _PLAN["plan"] = P.Plan()
    return (x, y, _PLAN["plan"].relief.hauteur((x, y)) + dessus)


_PLAN = {}


def vues():
    """TM3d : les mêmes coins que les rendus de Blender et la page 3D (repère du plan, m)."""
    return [
        ("01_dessus", (P.CX, P.CY, 2300), -89.9, 0.0),          # étape 1 (12/11) : le centre de la carte de 2 km²
        ("02_ensemble",) + vise((-1750, -150, 1050), (-100, 80, 0)),
        ("03_centre",) + vise((-640, -470, 140), (-420, -230, 10)),
        ("04_ile_et_ponts",) + vise((-430, -260, 230), (-120, 30, 20)),
        ("05_cite_nord",) + vise((170, 380, 170), (450, 650, 30)),
        ("06_port",) + vise((-930, 520, 150), (-700, 820, 10)),
        ("07_corniche",) + vise((-900, -830, 90), (-700, -480, 0)),
        # étape 1 (12/11) : le lac, la voie rapide et son tunnel sont hors de la carte ; à leur place : la plage et ses rampes de
        # cascade, la ceinture est (voie de droite), une ruelle du résidentiel
        ("08_plage_rampes",) + vise((-470, -650, 30), (-610, -430, 0)),
        ("09_avenue_voiture",) + vise((-117.4, -434.5, 1.6), (-102.5, -376.4, 0.8)),
        ("10_cite_voiture",) + vise((6.3, 977.0, 1.6), (65.8, 985.0, 0.8)),
        ("11_quai_voiture",) + vise((-270.0, -181.5, 1.6), (-321.0, -150.0, 0.8)),
        ("12_ceinture_voiture",) + vise(sol(-320.0, 1046.0, 1.6), sol(-260.0, 1046.0, 0.8)),
        ("13_ruelle",) + vise(sol(-60.0, -314.5, 1.7), sol(59.5, -331.3, 1.2)),
        ("14_sous_un_pont",) + vise((-170, -163, -2.0), (-110, -163, -2.5)),
        # TM3g : le cadrage de l'image d'ambiance 1 (de la mer, vers le nord, au soleil couchant) et la côte vers le large
        ("15_comme_image_1",) + vise((-1700, 150, 560), (-100, 40, 0)),
        ("16_vers_le_large",) + vise((-600, -200, 60), (-2500, -900, 0)),
        # TM3g : le cadrage de l'image d'ambiance 4 (sur la corniche, la mer à droite) et une rue du centre (îlots fermés)
        # tourné de 12° vers la mer (juges du tour 13 : « ouvrir le boulevard sur la mer »)
        ("17_comme_image_4",) + vise(sol(-454.0, -559.2, 1.7), sol(-406.5, -669.4, 2.5)),
        ("18_centre_rue",) + vise(sol(-300.0, -560.0, 1.7), sol(-260.0, -480.0, 4.0)),
        # vue 19 : voie du milieu de l'avenue de la zone commerciale, 25 m après un carrefour, vers le rond-point fleuri (le boulevard a
        # un carrefour tous les 60 m : toujours de l'asphalte au premier plan)
        ("19_comme_image_3",) + vise(sol(-203.8, 621.9, 1.7), sol(-348.8, 661.9, 3.0)),
        ("20_face_au_soleil",) + vise((-640, -380, 60), (-1640, -2880, 0)),
        ("21_coucher_sur_la_ville",) + vise((-950, 1300, 260), (-700, -200, 0)),
        # vue 22 : rue de la cité qui monte vers le sommet de sa colline (COLLINE_CITE, image 2), voie de droite
        ("22_rue_de_cite",) + vise(sol(104.0, 178.0, 1.7), sol(104.0, 470.0, 5.0)),
        # vues 23 et 24 (06/11, carte vivante) : le yacht du milliardaire à quai au ponton de la jetée du phare, d'en haut et
        # depuis la racine de la jetée (à pied, devant la guérite)
        ("23_yacht_a_quai",) + vise((-778.7, -119.0, 25.0), (-805.8, -64.0, -4.0)),
        ("24_jetee_a_pied",) + vise((-715.8, -42.5, 1.7), (-809.9, -71.6, -3.0)),
        # vue 25 (06/11) : le commissariat (drapeau, enseigne POLICE, barrières Vauban), que les juges réclamaient sans le voir
        ("25_commissariat",) + vise(sol(-196.8, 371.3, 9.0), sol(-151.8, 351.3, 7.0)),
        # vue 27 (06/11, T08c E8) : la cour du commissariat, ouverte sur la rue, vue depuis le trottoir d'en face, en hauteur
        ("27_cour_commissariat",) + vise(sol(-184.0, 370.0, 11.0), sol(-153.0, 385.0, 0.5)),
        # vues 33 et 34 (13/11) : la rue témoin des packs du créateur (packs.ZONES_TEMOIN) : le quai du centre, platanes, garde-corps
        # du quai et trottoirs, à hauteur d'homme le long du quai, puis d'un peu plus haut vers le carrefour
        ("33_quai_temoin",) + vise(sol(-40.0, -179.0, 1.7), sol(-140.0, -170.0, 2.5)),
        ("34_quai_temoin_haut",) + vise(sol(-55.0, -205.0, 14.0), sol(-130.0, -165.0, 0.0)),
        # 13/11 soir (chef, consigne §20) : la nouvelle ville vue des points de vue des 8 images du créateur
        ("40_colline",) + vise(sol(60.0, -470.0, 8.0), (-220.0, 60.0, 0.0)),                  # image 4 : la ville et le fleuve vus de la colline
        ("41_pente",) + vise(sol(-130.0, -250.0, 1.7), (175.0, -575.0, 45.0)),                # image 3 : rue qui monte vers la basilique
        ("42_fleuve_ponts",) + vise(sol(-430.0, 150.0, 4.0), (40.0, -260.0, 20.0)),           # images 1 et 4 : quai, ponts, colline
        ("43_avenue_arc",) + vise(sol(-310.0, 300.0, 1.7), (-310.0, 700.0, 12.0)),            # image 4 : l'avenue et l'Arc
        ("44_avenue_basilique",) + vise(sol(-310.0, 640.0, 1.7), (175.0, -575.0, 45.0)),      # images 6 et 8 : la basilique au bout
        ("47_port",) + vise(sol(-690.0, 700.0, 3.0), (-790.0, 860.0, 15.0)),                  # images 4, 6, 8 : quai et grues
        ("48_marina",) + vise(sol(-700.0, -250.0, 1.7), (-880.0, -60.0, 10.0)),               # image 5 : promenade, yachts, phare
        ("49_campagne",) + vise(sol(-150.0, 925.0, 1.7), (0.0, 875.0, 1.0)),                  # images 7 et 8 : route de campagne
        ("50_rue_temoin",) + vise(sol(-135.0, -538.0, 1.7), (175.0, -575.0, 45.0)),           # consigne §22 : rue témoin en pente (image 3)
        # consigne §22 (S19) : dans la rue, à mi-pente, la rue descend devant soi (comme l'image 3), et du bas vers la basilique
        ("51_rue_temoin_mi_pente",) + vise(sol(-20.0, -557.0, 1.7), sol(-100.0, -536.0, 1.2)),
        ("52_rue_temoin_montee",) + vise(sol(-110.0, -535.0, 1.7), (175.0, -575.0, 45.0)),
    ] + vues_reperes()


def vues_reperes():
    """Vues posées d'après Data/VilleNeuve/Reperes_VilleNeuve.csv (écrit par la maquette) : 26 = la concession, de face."""
    import csv
    chemin = os.path.join(P.DATA, "Reperes_VilleNeuve.csv")
    if not os.path.exists(chemin):
        return []
    sortie = []
    for r in csv.DictReader(open(chemin, encoding="utf-8")):
        if r["type"] == "CONCESSION":
            x, y, l = float(r["x_m"]), float(r["y_m"]), math.radians(float(r["lacet_deg"]))
            fx, fy = math.sin(l), -math.cos(l)              # la façade à enseigne : le -y local de batiments.concession
            sortie.append(("26_concession",) + vise(sol(x + fx * 38, y + fy * 38, 62.0), sol(x, y, 3.0)))   # plongée raide : une grande surface est devant
    # 12/11 au soir : les bâtiments des packs du créateur (kits.py), vus de la rue, de trois quarts
    vues_kits = {"MAISON_1": "28_maison", "VILLA_1": "29_villa", "ARMURERIE_1": "30_armurerie", "ENTREPOT_2": "31_entrepot",
                 "BANQUE_1": "32_banque", "GARE_1": "45_gare", "MARCHE_1": "46_marche"}
    chemin = os.path.join(P.DATA, "Lieux_VilleNeuve.csv")
    if os.path.exists(chemin):
        for r in csv.DictReader(open(chemin, encoding="utf-8")):
            if r["Name"] in vues_kits:
                x, y, l = float(r["x_m"]), float(r["y_m"]), math.radians(float(r["lacet_deg"]))
                fx, fy = math.cos(l), math.sin(l)                   # le lieu regarde sa route
                d = float(r["largeur_m"]) / 2 + 24.0
                sortie.append((vues_kits[r["Name"]],) + vise(sol(x + fx * d - fy * 12, y + fy * d + fx * 12, 7.0), sol(x, y, 3.0)))
    return sortie


etat = {"t": 0.0, "pas": "charger", "i": 0, "attente": 10.0, "vues": [], "faites": []}   # 10 s avant d'ouvrir la carte : ouverte dès la 1re image, l'éditeur plantait parfois (Map_Check)


def poser_camera(vue):
    nom, pos, tangage, lacet = vue
    unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(
        unreal.Vector(pos[0] * 100, pos[1] * 100, pos[2] * 100), unreal.Rotator(roll=0, pitch=tangage, yaw=lacet))


def finir():
    unreal.unregister_slate_post_tick_callback(etat["rappel"])
    with open(os.path.join(P.SORTIE, "photos.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(etat["faites"]) + "\n")
    unreal.SystemLibrary.quit_editor()


def tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    if etat["pas"] == "charger":
        # la carte est lourde : pendant son chargement l'éditeur rappelle tic ; on change d'étape AVANT de la charger, sinon
        # load_level est relancé de l'intérieur de lui-même et l'éditeur plante (WorldPartition InitState, 05/11)
        etat["pas"], etat["attente"] = "en_chargement", 1e9
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(CARTE)
        os.makedirs(DOSSIER, exist_ok=True)
        choix = [c for c in os.environ.get("TM3_VUES", "").split(",") if c]     # « 02,09,15 » : seulement ces vues
        etat["vues"] = [v for v in vues() if not choix or v[0][:2] in choix]
        # S9 (11/11, diagnostic) : TM3_CACHES="|/Game/A/|/Game/B/" : chaque vue est prise une fois par jeu de préfixes (le 1er vide :
        # tout visible), avec les instances dont le maillage commence par ce préfixe cachées (photo seulement, rien n'est enregistré)
        caches = os.environ.get("TM3_CACHES")
        if caches is not None:
            jeux = caches.split("|")
            etat["vues"] = [(f"{v[0]}__{k}",) + tuple(v[1:]) for v in etat["vues"] for k in range(len(jeux))]
            etat["caches"] = [jeux[int(v[0].rsplit("__", 1)[1])] for v in etat["vues"]]
        # vue « jeu » : ni grille de l'éditeur (visible dans le ciel sous un pont, juges du 06/11), ni repère d'axes, ni icônes
        # (LevelEditorSubsystem.h, UE 5.8 : EditorSetGameView)
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_set_game_view(True)
        # diagnostic (06/11, ombres absentes) : TM3_DIAG=nuages0,dfs0 coupe pour la photo seulement (rien n'est enregistré)
        # les ombres des nuages et/ou les ombres par champs de distance du soleil
        diag = [d for d in os.environ.get("TM3_DIAG", "").split(",") if d]
        if diag:
            for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
                if isinstance(a, unreal.DirectionalLight):
                    c = a.get_component_by_class(unreal.DirectionalLightComponent)
                    if "nuages0" in diag:
                        c.set_editor_property("cast_cloud_shadows", False)
                    if "dfs0" in diag:
                        c.set_editor_property("use_ray_traced_distance_field_shadows", False)
                    try:
                        c.mark_render_state_dirty()
                    except Exception:  # noqa: BLE001
                        pass
        # S9 (11/11, diagnostic) : TM3_CVARS="r.Streaming.PoolSize 3000;…" : réglages de la console pour ces photos seulement
        for cv in [c.strip() for c in os.environ.get("TM3_CVARS", "").split(";") if c.strip()]:
            unreal.SystemLibrary.execute_console_command(None, cv)
        etat["pas"], etat["attente"] = "poser", ATTENTE_DEPART_S
    elif etat["pas"] == "poser":
        if etat["i"] >= len(etat["vues"]):
            finir()
            return
        if "caches" in etat:
            prefixe = etat["caches"][etat["i"]]
            for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
                for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
                    m = c.get_editor_property("static_mesh")
                    c.set_visibility(not (prefixe and m and m.get_path_name().startswith(prefixe)))
        poser_camera(etat["vues"][etat["i"]])
        etat["pas"], etat["attente"] = "photo", ATTENTE_VUE_S
    elif etat["pas"] == "photo":
        nom = etat["vues"][etat["i"]][0]
        chemin = os.path.join(DOSSIER, nom + ".png").replace("\\", "/")
        if os.path.exists(chemin):
            os.remove(chemin)                                # (tour 21) l'image d'avant ne doit pas passer pour la nouvelle
        unreal.SystemLibrary.execute_console_command(None, f'HighResShot {RESOLUTION} filename="{chemin}"')
        etat["faites"].append(chemin)
        etat["fichier"], etat["taille"], etat["delai"] = chemin, -1, 60.0
        etat["pas"], etat["attente"] = "ecrite", 0.5
    elif etat["pas"] == "ecrite":
        # tour 21 : au tour 19 la vue 03 a été prise avec la caméra de la vue 04 (machine chargée : la caméra a bougé avant que
        # la capture ne soit rendue) ; on attend que l'image soit écrite et que sa taille ne bouge plus avant la vue suivante
        etat["delai"] -= 0.5 + dt                            # une vérification toutes les 0,5 s
        taille = os.path.getsize(etat["fichier"]) if os.path.exists(etat["fichier"]) else -1
        if (taille > 0 and taille == etat["taille"]) or etat["delai"] < 0:
            etat["i"] += 1
            etat["pas"], etat["attente"] = "poser", APRES_PHOTO_S
        else:
            etat["taille"], etat["attente"] = taille, 0.5


etat["rappel"] = unreal.register_slate_post_tick_callback(tic)
