"""Lance les scripts d'Unreal des façades stylisées (fiche TASKS/TF1-facades-stylisees.md).

  python -I -B Tools/facades/lancer.py importer    importer.py dans l'éditeur sans écran (pièces, matière, carte d'essai)
  python -I -B Tools/facades/lancer.py photos      le jeu sur la carte d'essai, avec rendu : photos de plein jour et mesure du coût
  python -I -B Tools/facades/lancer.py photos 75 R  seulement les vues dont le nom commence par R (la rue en pente, soleil doré)

Refuse de démarrer pendant une compilation (la DLL du jeu serait verrouillée : règle de FILE-UNREAL.md). Les photos refusent aussi
si un Unreal tourne déjà. Journaux et images : Saved/Claude/TF1/.
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time

ICI = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, ICI)
sys.path.insert(0, os.path.join(os.path.dirname(ICI), "ville_neuve"))
import essai as ES  # noqa: E402
import lancer_unreal as LU  # noqa: E402

RACINE = LU.RACINE
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TF1")
CARTE = "/Game/VilleNeuve/Facades/L_Facades_Essai"
PROJET = os.path.join(RACINE, "HotPoint.uproject")

# Le script joué dans le jeu : pose le joueur (caché) sur chaque vue, mesure le temps d'une image avec puis sans les immeubles du
# kit (acteurs étiquetés TF1_KIT_A cachés), prend la photo ; puis échange la variante A contre la B (plus réaliste) et reprend
# les trois premières vues (jeu_B_*.png).
SCRIPT_PHOTOS = """import json
import unreal
VUES = %(vues)r
SOLEIL_JOUR = %(soleil_jour)r
DOSSIER = r"%(dossier)s"
etat = {"i": 0, "pas": "attendre", "attente": %(attente)s, "erreurs": 0, "dt": [], "mesures": {}}
def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)
def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    with open(DOSSIER + "/cout_jeu.json", "w", encoding="utf-8") as f:
        json.dump(etat["mesures"], f, indent=1)
    cmd(monde, "quit")
def soleil(monde, r):
    tangage, lacet, couleur, force = r or SOLEIL_JOUR
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.DirectionalLight):
        a.set_actor_rotation(unreal.Rotator(roll=0, pitch=tangage, yaw=lacet), False)
        c = a.get_component_by_class(unreal.DirectionalLightComponent)
        c.set_light_color(unreal.LinearColor(couleur[0], couleur[1], couleur[2], 1.0), True)
        c.set_intensity(force)
def kit(monde, visible, variante="A"):
    for a in unreal.GameplayStatics.get_all_actors_with_tag(monde, "TF1_KIT_" + variante):
        a.set_actor_hidden_in_game(not visible)
def tic(dt):
    etat["dt"].append(dt)
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    monde = unreal.find_object(None, "%(carte)s.%(nom_carte)s")
    if monde is None:
        etat["attente"] = 2.0
        return
    try:
        pas(monde)
    except Exception as e:
        unreal.log_error("TF1 photos : %%s" %% e)
        etat["erreurs"] += 1
        etat["attente"] = 2.0
        if etat["erreurs"] > 5:
            fin(monde)
def moyenne():
    d = etat["dt"][len(etat["dt"]) // 3:]
    return round(1000.0 * sum(d) / max(1, len(d)), 2)
def pas(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    pion = pc.get_controlled_pawn() if pc else None
    if pion is None:
        etat["attente"] = 2.0
        return
    if etat["pas"] == "attendre":
        pion.set_actor_hidden_in_game(True)
        pion.set_actor_enable_collision(False)
        cmd(monde, "t.MaxFPS 0")
        cmd(monde, "r.VSync 0")
        etat["pas"], etat["attente"] = "poser", 1.0
        return
    if etat["i"] >= len(VUES) + %(nb_b)s:
        fin(monde)
        return
    if etat["i"] >= len(VUES):                               # variante B : les trois premières vues, sans mesure
        nom, pos, tangage, lacet = VUES[etat["i"] - len(VUES)][:4]
        if etat["pas"] == "poser":
            kit(monde, False, "A")
            kit(monde, True, "B")
            pion.set_actor_location(unreal.Vector(*pos), False, True)
            pc.set_control_rotation(unreal.Rotator(roll=0, pitch=tangage, yaw=lacet))
            etat["pas"], etat["attente"] = "photo_b", 5.0
        else:
            cmd(monde, 'HighResShot 1920x1080 filename="%%s/jeu_B_%%s.png"' %% (DOSSIER, nom))
            etat["i"] += 1
            etat["pas"], etat["attente"] = "poser", 3.0
        return
    nom, pos, tangage, lacet = VUES[etat["i"]][:4]
    if etat["pas"] == "poser":
        r = VUES[etat["i"]][4] if len(VUES[etat["i"]]) > 4 else None
        soleil(monde, r)
        pion.set_actor_location(unreal.Vector(*pos), False, True)
        pc.set_control_rotation(unreal.Rotator(roll=0, pitch=tangage, yaw=lacet))
        # le soleil vient de changer : on laisse à l'exposition du jeu le temps de s'y faire (sinon photo brûlée, en aplats)
        etat["pas"], etat["attente"], etat["dt"] = "mesure", (6.0 if r == etat.get("soleil") else 16.0), []
        etat["soleil"] = r
    elif etat["pas"] == "mesure":
        cmd(monde, 'HighResShot 1920x1080 filename="%%s/jeu_%%s.png"' %% (DOSSIER, nom))
        if nom[0].isdigit():
            etat["mesures"][nom] = {"ms_avec_kit": moyenne()}
            etat["pas"], etat["attente"] = "cacher", 3.0
        else:
            etat["i"] += 1
            etat["pas"], etat["attente"] = "poser", 3.0
    elif etat["pas"] == "cacher":
        kit(monde, False)
        etat["pas"], etat["attente"], etat["dt"] = "mesure_sans", 5.0, []
    elif etat["pas"] == "mesure_sans":
        etat["mesures"][nom]["ms_sans_kit"] = moyenne()
        kit(monde, True)
        etat["i"] += 1
        etat["pas"], etat["attente"] = "poser", 2.0
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""


def compilation_en_cours():
    return [g for g in LU.unreal_tourne() if "buildtool" in g.lower()]


def importer():
    if compilation_en_cours():
        raise SystemExit("une compilation tourne : on attend sa fin (FILE-UNREAL.md)")
    temp = tempfile.mkdtemp(prefix="tf1_")
    amorce = os.path.join(temp, "amorce.py")
    script = os.path.join(ICI, "importer.py")
    with open(amorce, "w", encoding="utf-8") as f:
        f.write("import sys\nsys.dont_write_bytecode = True\n"
                f"sys.path.insert(0, r\"{ICI}\")\n"
                f"exec(compile(open(r\"{script}\", encoding=\"utf-8\").read(), r\"{script}\", \"exec\"))\n")
    journal = os.path.join(temp, "importer.log")
    bilan = os.path.join(SORTIE, "import.json")
    if os.path.exists(bilan):
        os.remove(bilan)
    debut = time.time()
    r = subprocess.run([os.path.join(LU.MOTEUR, "UnrealEditor-Cmd.exe"), PROJET, f"-ExecutePythonScript={amorce}", "-nullrhi",
                        "-unattended", "-nosplash", "-nopause", "-NoSound", f"-abslog={journal}"])
    os.makedirs(SORTIE, exist_ok=True)
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, "importer.log"))
    shutil.rmtree(temp, ignore_errors=True)
    b = json.load(open(bilan, encoding="utf-8")) if os.path.exists(bilan) else {"erreur": "aucun bilan écrit"}
    ok = "erreur" not in b and (b.get("notes") or [""])[-1] == "terminé"
    print(f"importer : code {r.returncode} en {time.time() - debut:.0f} s ; " + ("OK" if ok else f"ECHEC : {b.get('erreur')}"))
    for n in b.get("notes", []):
        print("  ", n)
    return 0 if ok else 1


def photos(attente=75.0, seules=""):
    """seules : ne prendre que les vues dont le nom commence ainsi (« R » : la rue en pente ; « R,P » : la rue et la rangée
    de maisons de pierre)."""
    deja = LU.unreal_tourne()
    editeurs = [d for d in deja if d.lower().startswith("unrealeditor")]
    if compilation_en_cours() or len(editeurs) >= 3:         # FILE-UNREAL.md : jamais pendant une compilation, 3 Unreal au plus
        raise SystemExit(f"compilation en cours ou deja 3 Unreal ({', '.join(deja)}) : on attend")
    if deja:
        print(f"Attention : {len(deja)} Unreal tournent deja (mesure du cout moins fiable)")
    vues = [(v[0], list(v[1])) + tuple(v[2:]) for v in ES.Scene().vues() + ES.SceneFamilles().vues() + ES.SceneRue().vues()
            + ES.ScenePierre().vues() if v[0].startswith(tuple(seules.split(",")))]
    os.makedirs(SORTIE, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="tf1_photos_")
    script = os.path.join(temp, "photos.py")
    with open(script, "w", encoding="utf-8") as f:
        f.write(SCRIPT_PHOTOS % {"vues": vues, "dossier": SORTIE.replace("\\", "/"), "carte": CARTE,
                                 "nom_carte": CARTE.rsplit("/", 1)[1], "attente": attente, "nb_b": 0,
                                 "soleil_jour": ES.soleil_jour()})
    journal = os.path.join(temp, "jeu.log")
    ligne = [os.path.join(LU.MOTEUR, "UnrealEditor.exe"), PROJET, CARTE + "?game=/Script/Engine.GameModeBase", "-game",
             "-windowed", "-ResX=1920", "-ResY=1080", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
             "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0", f"-ExecCmds=py {script}",
             f"-abslog={journal}"]
    debut = time.time()
    jeu = subprocess.Popen(ligne)
    try:
        jeu.wait(timeout=600)
    except subprocess.TimeoutExpired:
        jeu.kill()
        jeu.wait()
        print("delai depasse")
    if os.path.exists(journal):
        shutil.copyfile(journal, os.path.join(SORTIE, "photos.log"))
    shutil.rmtree(temp, ignore_errors=True)
    faites = [v[0] for v in vues if os.path.exists(os.path.join(SORTIE, f"jeu_{v[0]}.png"))
              and os.path.getmtime(os.path.join(SORTIE, f"jeu_{v[0]}.png")) > debut]
    print(f"photos en jeu : {len(faites)} / {len(vues)} en {time.time() - debut:.0f} s ({', '.join(faites)})")
    return 0 if len(faites) == len(vues) else 1


if __name__ == "__main__":
    quoi = sys.argv[1] if len(sys.argv) > 1 else ""
    if quoi == "importer":
        sys.exit(importer())
    if quoi == "photos":
        sys.exit(photos(float(sys.argv[2]) if len(sys.argv) > 2 else 75.0, sys.argv[3] if len(sys.argv) > 3 else ""))
    raise SystemExit(__doc__)
