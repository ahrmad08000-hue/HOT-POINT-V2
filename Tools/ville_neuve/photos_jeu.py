"""Photos de la ville neuve prises EN JEU, en plein jour (13/11 : le chef et le créateur jugent la ville sur des images de plein
jour ; l'outil photos.py, dans l'éditeur, garde le soleil fixe de la carte, celui du soir) :

  python -I Tools/ville_neuve/photos_jeu.py [33,34,18,...]

Lance le jeu sur L_VilleNeuve comme Tools\\Essayer_ville_neuve.bat, règle l'heure par la commande du serveur (HotPoint.Heure 14),
pose une caméra (CameraActor, vue du joueur) sur chaque vue et prend une photo (HighResShot). Vues : celles de photos.py dont le nom
commence par les deux chiffres donnés (toutes les vues de la rue témoin et des bâtiments des packs par défaut). Photos :
Saved/Claude/TM3/photos_jeu/<nom>.png. Ferme le jeu. Refuse de démarrer si un Unreal tourne déjà.
"""
import csv
import json
import math
import os
import subprocess
import sys
import tempfile
import time

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import lancer_unreal  # noqa: E402
import plan as P  # noqa: E402
import vues_rues  # noqa: E402

RACINE = lancer_unreal.RACINE
DOSSIER = os.path.join(lancer_unreal.SORTIE, "photos_jeu")
HEURE = float(os.environ.get("TM3_HEURE", "14.0"))   # 14/11 (chef) : preuves de la rue témoin à 18 h 30 : TM3_HEURE=18.5
PAR_DEFAUT = "02,40,42,47,48,49,53,62,28,29,30,31,32,45,46,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87"
SCRIPT = """import unreal
VUES = %(vues)r
YEUX_CM = 68.0
DOSSIER = r"%(dossier)s"
etat = {"i": 0, "pas": "attendre", "attente": %(depart)s, "erreurs": 0}
def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)
def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    cmd(monde, "quit")
def tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None:
        etat["attente"] = 2.0
        return
    try:
        pas(monde)
    except Exception as e:
        unreal.log_error("photos_jeu : %%s" %% e)
        etat["erreurs"] += 1
        etat["attente"] = 2.0
        if etat["erreurs"] > 5:
            fin(monde)
def pas(monde):
    # Le pion suit le chargement du quartier. Une caméra dédiée tient la position de la photo.
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    pion = pc.get_controlled_pawn() if pc else None
    if etat["pas"] == "attendre":
        cmd(monde, "HotPoint.Heure %(heure)s")
        cmd(monde, "HotPoint.Meteo %(meteo)s 0")
        if pion is None:
            etat["attente"] = 2.0
            return
        pion.set_actor_hidden_in_game(True)
        for c in pion.get_components_by_class(unreal.CharacterMovementComponent):
            c.set_movement_mode(unreal.MovementMode.MOVE_FLYING, 0)
        etat["pas"], etat["attente"] = "poser", 3.0
        return
    if etat["i"] >= len(VUES):
        fin(monde)
        return
    nom, x, y, z, tangage, lacet, cmds = VUES[etat["i"]]
    if etat["pas"] == "poser":
        pion.set_actor_location(unreal.Vector(x * 100, y * 100, z * 100 - YEUX_CM), False, True)
        pc.set_control_rotation(unreal.Rotator(roll=0, pitch=tangage, yaw=lacet))
        if "camera" not in etat:
            avant = unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.CameraActor)
            cmd(monde, "summon /Script/Engine.CameraActor")
            etat["camera"] = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.CameraActor) if a not in avant)
            etat["camera"].get_component_by_class(unreal.CameraComponent).set_constraint_aspect_ratio(False)
        camera = etat["camera"]
        camera.set_actor_location(unreal.Vector(x*100, y*100, z*100), False, True)
        camera.set_actor_rotation(unreal.Rotator(roll=0, pitch=tangage, yaw=lacet), True)
        pc.set_view_target_with_blend(camera)
        for c in cmds:
            cmd(monde, c)
        meme = etat["i"] > 0 and VUES[etat["i"] - 1][1:6] == VUES[etat["i"]][1:6]     # autre version de la même vue : déjà chargée
        etat["pas"], etat["attente"] = "photo", 3.0 if meme else %(pose)s
    elif etat["pas"] == "photo":
        delta = unreal.Vector(x*100, y*100, z*100) - pc.player_camera_manager.get_camera_location()
        if delta.length() > 1.0:
            raise RuntimeError("position caméra impossible " + nom + str(delta))
        cmd(monde, 'HighResShot 1920x1080 filename="%%s/%%s.png"' %% (DOSSIER, nom))
        etat["i"] += 1
        etat["pas"], etat["attente"] = "poser", 3.0
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""
ATTENTE_MAX_S = 900


def vise(depuis, vers):
    dx, dy, dz = vers[0] - depuis[0], vers[1] - depuis[1], vers[2] - depuis[2]
    return depuis, math.degrees(math.atan2(dz, math.hypot(dx, dy))), math.degrees(math.atan2(dy, dx))


def vues(plan):
    """Les mêmes cadrages que photos.py (rue témoin, rue du centre, bâtiments des packs)."""
    def sol(x, y, dessus):
        return (x, y, plan.relief.hauteur((x, y)) + dessus)
    sortie = [("33_quai_temoin",) + vise(sol(-40.0, -179.0, 1.7), sol(-140.0, -170.0, 2.5)),
              ("34_quai_temoin_haut",) + vise(sol(-55.0, -205.0, 14.0), sol(-130.0, -165.0, 0.0)),
              ("18_centre_rue",) + vise(sol(-300.0, -560.0, 1.7), sol(-260.0, -480.0, 4.0)),
              # 13/11 : le haut d'une façade de la rue témoin des reliefs (BAT_0214 : façade en (-284,4 ; -515,9), vers la rue
              # (0,83 ; -0,56), haut du mur à 23,2 m) : corniche sous la mansarde et bandeau au-dessus des boutiques
              ("35_corniche_temoin",) + vise(sol(-284.4 + 0.83 * 22, -515.9 - 0.56 * 22, 1.7), (-284.4, -515.9, 16.0)),
              # 13/11 : la rue témoin du kit de façades de S19 (rue du départ du joueur) : BAT_0342 (façade du kit en (-142,7 ;
              # -477,4), vers la rue (0,95 ; -0,30)), vue du trottoir d'en face, un peu de biais
              ("36_kit_rue_depart",) + vise(sol(-142.7 + 0.95 * 24 + 0.30 * 10, -477.4 - 0.30 * 24 + 0.95 * 10, 1.7),
                                            (-142.7, -477.4, 9.0)),
              # 13/11 soir (consigne §20) : la nouvelle ville vue des points de vue des 8 images du créateur (mêmes cadrages que
              # photos.py) et la rue témoin en pente (consigne §22)
              ("40_colline",) + vise(sol(60.0, -470.0, 8.0), (-220.0, 60.0, 0.0)),
              ("41_pente",) + vise(sol(-130.0, -250.0, 1.7), (175.0, -575.0, 45.0)),
              ("42_fleuve_ponts",) + vise(sol(-430.0, 150.0, 4.0), (40.0, -260.0, 20.0)),
              ("43_avenue_arc",) + vise(sol(-310.0, 300.0, 1.7), (-310.0, 700.0, 12.0)),
              ("44_avenue_basilique",) + vise(sol(-310.0, 640.0, 1.7), (175.0, -575.0, 45.0)),
              ("47_port",) + vise(sol(-690.0, 700.0, 3.0), (-790.0, 860.0, 15.0)),
              ("48_marina",) + vise(sol(-700.0, -250.0, 1.7), (-880.0, -60.0, 10.0)),
              ("49_campagne",) + vise(sol(-150.0, 925.0, 1.7), (0.0, 875.0, 1.0)),
              ("50_rue_temoin",) + vise(sol(-135.0, -538.0, 1.7), (175.0, -575.0, 45.0)),
              # consigne §22 (S19) : dans la rue, à mi-pente, la rue descend devant soi (comme l'image 3), et du bas vers la basilique
              ("51_rue_temoin_mi_pente",) + vise(sol(-20.0, -557.0, 1.7), sol(-100.0, -536.0, 1.2)),
              ("52_rue_temoin_montee",) + vise(sol(-110.0, -535.0, 1.7), (175.0, -575.0, 45.0)),
              ("53_basilique",) + vise(sol(40.0, -470.0, 3.0), (175.0, -575.0, 50.0)),       # contrôle : la basilique de près
              # 24/12 : les berges plantées (rives.py) au fleuve et à la mer ; le toit de la vue 34 vu du dehors ; les moulures du coin
              ("54_rive_fleuve",) + vise(sol(-338.2 + 0.73 * 9 - 0.69 * 16, -39.8 + 0.69 * 9 + 0.73 * 16, 1.7), sol(-338.2, -39.8, 0.6)),
              ("55_rive_mer",) + vise(sol(-732.1 + 12.0, -97.9 - 18.0, 1.7), sol(-732.1, -97.9, 0.6)),
              ("56_toit_dehors",) + vise(sol(-25.0, -170.0, 19.0), sol(-62.0, -204.0, 11.0)),
              ("57_banc",) + vise(sol(-338.2 - 0.73 * -4 - 0.69 * 3, -39.8 + 0.69 * 4 + 0.73 * 3, 1.7), sol(-338.2, -39.8, 0.5)),
              # 24/12 : murs de côté habillés (pignons.py), pelouse du bord de mer (marina.py), forêt des montagnes (foret.py)
              ("58_pignon",) + vise((-384.7 + 0.756 * 38, -622.8 - 0.654 * 38, 24.0), (-384.7, -622.8, 11.0)),
              ("60_marina_rond",) + vise(sol(-751.0 + 13.0, 606.0 - 9.0, 1.7), sol(-751.0, 606.0, 1.2)),
              ("61_marina_route",) + vise(sol(-697.0, 380.0, 1.7), sol(-745.0, 291.0, 2.0)),
              ("62_montagnes",) + vise(sol(-100.0, 100.0, 45.0), (900.0, 300.0, 120.0)),
              ("02_ensemble",) + vise((-1750.0, -150.0, 1050.0), (-100.0, 80.0, 0.0))]
    # 25/12 : les vues posées dans une rue de l'ancien dessin ne servent plus : vues_rues.py les remplace
    perimees = ("18", "33", "34", "35", "36", "41", "43", "44", "50", "51", "52", "54", "55", "56", "57", "58", "60", "61")
    sortie = [v for v in sortie if v[0][:2] not in perimees] + vues_rues.vues(plan, vise)
    # 28/12 (DA2 secteur 1, les Halles) : quatre rues du quartier et une vue d'ensemble
    sortie += [("90_halles_rue",) + vise(sol(-50.0, 20.0, 1.7), sol(-52.0, 100.0, 7.0)),
               ("91_halles_avenue",) + vise(sol(-132.0, 8.0, 1.7), sol(-158.0, 130.0, 8.0)),
               ("92_halles_ruelle",) + vise(sol(-190.0, 34.0, 1.7), sol(-280.0, 48.0, 8.0)),
               ("93_halles_ensemble",) + vise(sol(-390.0, -130.0, 120.0), sol(-190.0, 50.0, 0.0)),
               ("94_halles_carrefour",) + vise(sol(-226.0, -66.0, 1.7), sol(-206.0, 20.0, 8.0)),
               ("95_halles_dessus",) + vise(sol(-171.0, 39.0, 330.0), sol(-170.0, 40.0, 0.0)),
               ("96_halles_marche_pignon",) + vise(sol(-189.0, 117.0, 1.7), sol(-183.8, 71.5, 5.0)),
               ("97_halles_marche_cote",) + vise(sol(-147.0, 58.0, 2.2), sol(-184.0, 72.0, 4.0)),
               ("98_halles_place_nord",) + vise(sol(-196.0, 122.0, 1.7), sol(-182.0, 66.0, 5.0)),
               ("99_halles_nord_air",) + vise(sol(20.0, 330.0, 130.0), sol(-200.0, 80.0, 0.0)),
               ("80_damier_air",) + vise(sol(-370.0, 120.0, 45.0), sol(-430.0, 175.0, 5.0)),
               ("81_dalle_air",) + vise(sol(-20.0, 0.0, 90.0), sol(250.0, 80.0, 20.0)),
               ("82_marche_dedans",) + vise(sol(-178.7, 48.0, 1.7), sol(-188.6, 80.7, 2.5)),
               ("84_boutiques",) + vise(sol(-137.1, -7.7, 1.7), sol(-143.5, -20.4, 3.2)),
               # 28/12 : une échoppe des Halles (HALLES_B042, café) : de la rue, depuis la porte, sa vitrine (cassable)
               ("85_echoppe",) + vise(sol(-143.9, 13.0, 1.65), sol(-152.0, 8.3, 1.4)),
               ("86_echoppe_dedans",) + vise(sol(-150.6, 9.4, 1.65), sol(-155.0, 8.4, 1.2)),
               ("87_vitrine",) + vise(sol(-144.9, 7.6, 1.65), sol(-149.8, 6.5, 1.5)),
               ("83_cour",) + vise(sol(-255.0, 1.0, 2.4), sol(-244.45263157894738, 12.031578947368422, 1.2))]
    # 30/12 (DA6) : la gare centrale, dans son repère (u le long de la façade, v vers la rue ; centre et lacet de GARE_1)
    def gare(u, v, dessus):
        c, s = math.cos(math.radians(9.0)), math.sin(math.radians(9.0))
        return sol(47.9 + v * c - u * s, 594.1 + v * s + u * c, dessus)
    sortie += [("G0_gare_face",) + vise(gare(0.0, 75.0, 8.0), gare(0.0, 20.0, 12.0)),
               ("G1_gare_entree",) + vise(gare(8.0, 37.0, 1.7), gare(-1.0, 20.0, 9.0)),
               ("G2_gare_biais",) + vise(gare(64.0, 62.0, 17.0), gare(8.0, 18.0, 7.0)),
               ("G3_gare_aile",) + vise(gare(27.0, 31.0, 1.7), gare(40.0, 19.0, 3.6)),
               ("G4_gare_air",) + vise(gare(-75.0, 70.0, 48.0), gare(0.0, 0.0, 6.0))]
    kits = {"MAISON_1": "28_maison", "VILLA_1": "29_villa", "ARMURERIE_1": "30_armurerie", "ENTREPOT_2": "31_entrepot",
            "BANQUE_1": "32_banque", "GARE_1": "45_gare", "MARCHE_1": "46_marche"}
    for r in csv.DictReader(open(os.path.join(P.DATA, "Lieux_VilleNeuve.csv"), encoding="utf-8")):
        if r["Name"] in kits:
            x, y, l = float(r["x_m"]), float(r["y_m"]), math.radians(float(r["lacet_deg"]))
            fx, fy = math.cos(l), math.sin(l)
            d = float(r["largeur_m"]) / 2 + 24.0
            sortie.append((kits[r["Name"]],) + vise(sol(x + fx * d - fy * 12, y + fy * d + fx * 12, 7.0), sol(x, y, 3.0)))
    return sortie


def main():
    deja = lancer_unreal.unreal_tourne()
    if deja and not os.environ.get("PHOTOS_QUAND_MEME"):       # une autre copie du projet qui travaille ne gêne pas
        raise SystemExit(f"Unreal tourne déjà ({', '.join(deja)}) : on attend qu'il soit fermé")
    choix = (sys.argv[1] if len(sys.argv) > 1 else PAR_DEFAUT).split(",")
    # T10 (19/12) : plusieurs réglages de la même vue dans une seule partie : TM3_VERSIONS='{"a": ["HotPoint.Lumiere.Bloom 1"], "b": [...]}'
    versions = json.loads(os.environ.get("TM3_VERSIONS", '{"": []}'))
    liste = [(n + ("_" + v if v else ""), p[0], p[1], p[2], t, l, c) for n, p, t, l in vues(P.Plan()) if n[:2] in choix for v, c in versions.items()]
    os.makedirs(DOSSIER, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="tm3_photos_jeu_")
    script = os.path.join(temp, "photos_jeu.py")
    with open(script, "w", encoding="utf-8") as f:
        f.write(SCRIPT % {"vues": liste, "dossier": DOSSIER.replace("\\", "/"), "heure": HEURE, "meteo": os.environ.get("TM3_METEO", "SOLEIL"),
                          # 27/12 : TM3_VITE=1 : essais rapides ; sans lui, les durées prudentes des preuves
                          "depart": 12.0 if os.environ.get("TM3_VITE") else 25.0, "pose": 4.5 if os.environ.get("TM3_VITE") else 7.0})
    journal = os.path.join(temp, "jeu.log")
    ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed", "-RenderOffScreen",   # 13/11 soir (chef) : le créateur travaille sur ce PC : aucune fenêtre ne lui prend clavier et souris
             "-ProfilPersonnage=essai_visuel", "-GameUserSettingsINI=" + os.path.join(temp, "Photo.ini"),
             "-ResX=1920", "-ResY=1080", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
             "-dpcvars=r.Shadow.Virtual.Enable=" + os.environ.get("TM3_OMBRES", "0") + ",Editor.AsyncStaticMeshCompilation=0",
             f"-ExecCmds=HotPoint.Personnage.Ecran 0, t.MaxFPS {os.environ.get('TM3_FPS_MAX', '40')}, py {script}", f"-abslog={journal}"]
    debut = time.time()
    jeu = subprocess.Popen(ligne)
    try:
        jeu.wait(timeout=ATTENTE_MAX_S)
    except subprocess.TimeoutExpired:
        jeu.kill()
        jeu.wait()
        print("délai dépassé")
    if os.path.exists(journal):
        import shutil
        shutil.copyfile(journal, os.path.join(lancer_unreal.SORTIE, "photos_jeu.log"))
    faites = [v[0] for v in liste if os.path.exists(os.path.join(DOSSIER, f"{v[0]}.png"))
              and os.path.getmtime(os.path.join(DOSSIER, f"{v[0]}.png")) > debut]
    print(f"photos en jeu à {HEURE} h : {len(faites)} / {len(liste)} en {time.time() - debut:.0f} s ({', '.join(faites)})")
    return 0 if len(faites) == len(liste) else 1


if __name__ == "__main__":
    sys.exit(main())
