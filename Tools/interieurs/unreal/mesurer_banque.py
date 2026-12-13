"""TM3i : images par seconde de la banque entière (réponse du créateur à QB9, 07/11) dans la ville neuve, en jeu, sans rien enregistrer.

  python -I Tools/interieurs/unreal/mesurer_banque.py

Trois passages du jeu (même lancement que Tools/ville_neuve/mesurer_fps.py de la session carte : L_VilleNeuve, 3440 x 1440 fenêtré,
sans limite d'images, profileur CsvProfile) :
  A « ville » : la ville seule, le joueur posé à la place du hall de la banque, regard vers les guichets (point de comparaison) ;
  B « dedans » : la carte modèle BankBuild chargée en plus à BANQUE_1 (LevelStreamingDynamic.LoadLevelInstance, en mémoire
    seulement : LevelStreamingDynamic.h l.88-89), même place et même regard ;
  C « dehors » : la banque chargée, le joueur dans la rue, à 35 m de la façade, regard vers elle.
Place et rotation de la banque : son centre sur BANQUE_1 (Data/VilleNeuve/Lieux_VilleNeuve.csv), sa façade (pièces SM_Ext_FrontPiece*)
tournée vers le lacet du lieu, son sol (SM_Floor*) à la hauteur du lieu ; tirés du relevé Saved/Claude/TM3i/unreal/bankbuild_objets.csv.
Écrit Saved/Claude/TM3i/unreal/fps_banque.txt.
"""
import csv
import glob
import json
import math
import os
import shutil
import subprocess
import sys
import tempfile
import time

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(ICI)))
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
sys.dont_write_bytecode = True
import lancer_unreal as L  # noqa: E402

SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3i", "unreal")
CSV_DOSSIER = os.path.join(RACINE, "Saved", "Profiling", "CSV")
IMAGES = 1500
RESOLUTION = ("3440", "1440")
ATTENTE_MAX_S = 480
EN_JEU = """import json, math, unreal
P = %(p)s
etat = {"t": 0.0, "pas": 0}
def monde():
    return unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
def poser_joueur(w):
    pion = unreal.GameplayStatics.get_player_pawn(w, 0)
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    if pion:
        pion.set_actor_location(unreal.Vector(*P["joueur"]), False, True)
    if pc:
        pc.set_control_rotation(unreal.Rotator(roll=0.0, pitch=P["tangage"], yaw=P["lacet_joueur"]))
def tic(dt):
    etat["t"] += dt
    w = monde()
    if w is None:
        return
    if etat["pas"] == 0 and etat["t"] > 10.0:
        res = {"banque": None}
        try:
            if P["banque"]:
                r = unreal.LevelStreamingDynamic.load_level_instance(w, "/Game/ModularBank/Level/BankBuild",
                        unreal.Vector(*P["banque_pos"]), unreal.Rotator(roll=0.0, pitch=0.0, yaw=P["banque_lacet"]))
                res["banque"] = str(r)
        except Exception as e:
            res["erreur_banque"] = repr(e)
        try:
            poser_joueur(w)
        except Exception as e:
            res["erreur_joueur"] = repr(e)
        json.dump(res, open(P["sortie"], "w"))
        etat["pas"], etat["t"] = 1, 0.0
    elif etat["pas"] == 1 and etat["t"] > 12.0:
        res = json.load(open(P["sortie"]))
        try:
            lumieres = [l for l in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Light) if "BankBuild" in l.get_path_name()]
            res["lumieres_banque"] = len(lumieres)
            res["lumieres_banque_ombres"] = sum(1 for l in lumieres if l.light_component.cast_shadows)
            res["types"] = sorted({l.get_class().get_name() for l in lumieres})
            if P.get("sans_lumieres"):
                for l in lumieres:
                    l.light_component.set_visibility(False)
                res["lumieres_eteintes"] = len(lumieres)
        except Exception as e:
            res["erreur_lumieres"] = repr(e)
        try:
            poser_joueur(w)
            pion = unreal.GameplayStatics.get_player_pawn(w, 0)
            res["joueur_z_m"] = pion.get_actor_location().z / 100 if pion else None
        except Exception as e:
            res["erreur_joueur_2"] = repr(e)
        json.dump(res, open(P["sortie"], "w"))
        unreal.SystemLibrary.execute_console_command(w, "CsvProfile Frames=%(images)s")
        etat["pas"] = 2
        unreal.unregister_slate_post_tick_callback(etat["h"])
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""


def place_de_la_banque():
    with open(os.path.join(RACINE, "Data", "VilleNeuve", "Lieux_VilleNeuve.csv"), newline="", encoding="utf-8") as f:
        lieu = next(l for l in csv.DictReader(f) if l["Name"] == "BANQUE_1")
    with open(os.path.join(SORTIE, "bankbuild_objets.csv"), newline="", encoding="utf-8") as f:
        objets = [o for o in csv.DictReader(f) if o["maillage"].startswith(("/Game/ModularBank", "/Game/BankHeistBundlePack"))]
    xs, ys = [float(o["x_cm"]) for o in objets], [float(o["y_cm"]) for o in objets]
    cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    # relevé du 07/11 : les distributeurs (SM_Atm) sont dehors, sur la façade d'entrée, au niveau de la rue ; la salle des
    # coffres est au sous-sol (z = -4,5 m) ; le hall est au niveau 0, avec la file des cordons (SM_Rope_Border) devant les guichets
    atm = [o for o in objets if o["maillage"].endswith("/SM_Atm")]
    sol = min(float(o["z_cm"]) for o in atm) if atm else 0.0
    avant = atm or [o for o in objets if "FrontPiece" in o["maillage"]]
    if avant:
        fx = sum(float(o["x_cm"]) for o in avant) / len(avant) - cx
        fy = sum(float(o["y_cm"]) for o in avant) / len(avant) - cy
    else:
        fx, fy = 1.0, 0.0
    cap_facade = math.degrees(math.atan2(fy, fx))                   # direction de la façade dans la carte du pack
    lacet = float(lieu["lacet_deg"]) - cap_facade                    # la façade regarde la route du lieu
    a = math.radians(lacet)

    def monde(x, y, z):
        dx, dy = x - cx, y - cy
        return (float(lieu["x_m"]) * 100 + dx * math.cos(a) - dy * math.sin(a),
                float(lieu["y_m"]) * 100 + dx * math.sin(a) + dy * math.cos(a), float(lieu["z_m"]) * 100 + z - sol)
    # pivot de la carte du pack (0, 0, 0) : où le poser pour que son centre tombe sur le lieu
    pos = monde(0.0, 0.0, 0.0)
    # hall : 6 m devant le mur des guichets, côté façade, regard vers lui
    murs = [o for o in objets if o["maillage"].rsplit("/", 1)[1] in ("SM_Lobby_Wall1", "SM_LobbyWall2")]
    if murs:
        mx = sum(float(o["x_cm"]) for o in murs) / len(murs)
        my = sum(float(o["y_cm"]) for o in murs) / len(murs)
    else:
        mx, my = cx, cy
    cordons = [o for o in objets if o["maillage"].rsplit("/", 1)[1].startswith("SM_Rope_Border")]
    nf = math.hypot(fx, fy) or 1.0
    if cordons:
        rx = sum(float(o["x_cm"]) for o in cordons) / len(cordons)
        ry = sum(float(o["y_cm"]) for o in cordons) / len(cordons)
        hall = (rx + fx / nf * 250, ry + fy / nf * 250)          # derrière la file, côté entrée
    else:
        hall = (mx + fx / nf * 600, my + fy / nf * 600)
    joueur = monde(hall[0], hall[1], sol + 120)
    mur = monde(mx, my, sol)
    lacet_dedans = math.degrees(math.atan2(mur[1] - joueur[1], mur[0] - joueur[0]))
    centre = monde(cx, cy, sol)
    facade = monde(cx + fx, cy + fy, sol)
    ux, uy = facade[0] - centre[0], facade[1] - centre[1]
    nu = math.hypot(ux, uy) or 1.0
    rue = (facade[0] + ux / nu * 3500, facade[1] + uy / nu * 3500, float(lieu["z_m"]) * 100 + 120)
    lacet_dehors = math.degrees(math.atan2(centre[1] - rue[1], centre[0] - rue[0]))
    info = {"lieu": [lieu["x_m"], lieu["y_m"], lieu["z_m"], lieu["lacet_deg"]], "centre_pack_cm": [cx, cy, sol],
            "cap_facade_pack": round(cap_facade, 1), "banque_pos": pos, "banque_lacet": lacet, "hall": joueur,
            "lacet_dedans": lacet_dedans, "rue": rue, "lacet_dehors": lacet_dehors, "objets": len(objets)}
    return info


def un_passage(nom, p):
    deja = L.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal tourne déjà ({', '.join(deja)})")
    avant = set(glob.glob(os.path.join(CSV_DOSSIER, "*.csv")))
    temp = tempfile.mkdtemp(prefix="tm3i_fps_")
    journal = os.path.join(temp, "jeu.log")
    p = dict(p, sortie=os.path.join(temp, "etat.json").replace("\\", "/"))
    script = os.path.join(temp, "en_jeu.py")
    with open(script, "w", encoding="utf-8") as f:
        f.write(EN_JEU % {"p": repr(p), "images": IMAGES})          # repr : True et False de Python (json écrirait true)
    ligne = [os.path.join(L.MOTEUR, "UnrealEditor.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed",
             f"-ResX={RESOLUTION[0]}", f"-ResY={RESOLUTION[1]}", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
             "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0",
             f"-ExecCmds=HotPoint.Personnage.Ecran 0, t.MaxFPS 0, r.VSync 0, py {script}", f"-abslog={journal}"]
    jeu = subprocess.Popen(ligne)
    fichier, debut = None, time.time()
    try:
        while time.time() - debut < ATTENTE_MAX_S:
            time.sleep(5)
            neufs = [f for f in glob.glob(os.path.join(CSV_DOSSIER, "*.csv")) if f not in avant]
            if neufs:
                try:
                    fini = "[HasHeaderRowAtEnd]" in open(max(neufs, key=os.path.getmtime), encoding="utf-8", errors="replace").read()
                except PermissionError:
                    fini = False
                if fini:
                    fichier = max(neufs, key=os.path.getmtime)
                    break
            if jeu.poll() is not None:
                break
    finally:
        if jeu.poll() is None:
            jeu.kill()
            jeu.wait()
    etat = json.load(open(p["sortie"])) if os.path.exists(p["sortie"]) else {}
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, f"fps_banque_{nom}.log"))
    shutil.rmtree(temp, ignore_errors=True)
    if not fichier:
        return f"{nom} : ÉCHEC (aucun fichier du profileur) ; état {etat}"
    with open(fichier, newline="", encoding="utf-8", errors="replace") as f:
        rangs = list(csv.reader(f))
    entete = [r for r in rangs if r and r[0] == "EVENTS"][-1]
    donnees = [r for r in rangs[1:] if r and r[0] != "EVENTS" and not r[0].startswith("[")]

    def colonne(n):
        if n not in entete:
            return []
        k = entete.index(n)
        return [float(r[k]) for r in donnees if len(r) > k and r[k]]
    temps = colonne("FrameTime")[50:]
    tries = sorted(temps)
    pire = tries[int(0.99 * (len(tries) - 1))]
    morceaux = [f"{nom} : {len(temps)} images, {1000 / (sum(temps) / len(temps)):.0f} images/s en moyenne, "
                f"{1000 / pire:.0f} au pire 1 % ({pire:.1f} ms)"]
    for n in ("GameThreadTime", "RenderThreadTime", "GPUTime", "RHI/DrawCalls", "RHI/PrimitivesDrawn"):
        v = colonne(n)
        if v:
            morceaux.append(f"{n} {sum(v) / len(v):.1f}")
    morceaux.append(f"joueur à z = {etat.get('joueur_z_m')} m ; lumières de la banque : {etat.get('lumieres_banque')} "
                    f"(dont {etat.get('lumieres_banque_ombres')} avec ombres ; {etat.get('types')}) ; éteintes : "
                    f"{etat.get('lumieres_eteintes', 0)} ; erreurs : {[v for k, v in etat.items() if k.startswith('erreur')]} ; "
                    f"{os.path.relpath(fichier, RACINE)}")
    return " ; ".join(morceaux)


def main():
    info = place_de_la_banque()
    lignes = ["Banque entière (BankBuild) dans L_VilleNeuve à BANQUE_1, chargée en mémoire seulement (rien enregistré).",
              f"place : {json.dumps(info)}"]
    passages = [("A_ville", dict(banque=False, banque_pos=info["banque_pos"], banque_lacet=info["banque_lacet"],
                                 joueur=info["hall"], lacet_joueur=info["lacet_dedans"], tangage=-5.0)),
                ("B_dedans", dict(banque=True, banque_pos=info["banque_pos"], banque_lacet=info["banque_lacet"],
                                  joueur=info["hall"], lacet_joueur=info["lacet_dedans"], tangage=-5.0)),
                ("C_dehors", dict(banque=True, banque_pos=info["banque_pos"], banque_lacet=info["banque_lacet"],
                                  joueur=info["rue"], lacet_joueur=info["lacet_dehors"], tangage=2.0)),
                # D et E : les lumières de la carte de démonstration éteintes (chez nous : 2 à 4 lumières sans ombre par lieu, C11)
                ("D_dedans_sans_lumieres", dict(banque=True, sans_lumieres=True, banque_pos=info["banque_pos"],
                                                banque_lacet=info["banque_lacet"], joueur=info["hall"],
                                                lacet_joueur=info["lacet_dedans"], tangage=-5.0)),
                ("E_dehors_sans_lumieres", dict(banque=True, sans_lumieres=True, banque_pos=info["banque_pos"],
                                                banque_lacet=info["banque_lacet"], joueur=info["rue"],
                                                lacet_joueur=info["lacet_dehors"], tangage=2.0))]
    seul = sys.argv[1:]
    for nom, p in passages:
        if seul and nom not in seul:
            continue
        r = un_passage(nom, p)
        print(r, flush=True)
        lignes.append(r)
    lignes.append(f"conditions : {RESOLUTION[0]} x {RESOLUTION[1]} fenêtré, sans limite d'images, {IMAGES} images (50 premières ôtées), "
                  "ombres virtuelles coupées comme dans mesurer_fps.py ; cible C9 : 90 de moyenne, 75 au pire 1 %")
    with open(os.path.join(SORTIE, "fps_banque.txt"), "a" if seul else "w", encoding="utf-8") as f:
        f.write("\n".join(lignes) + "\n")


if __name__ == "__main__":
    main()
