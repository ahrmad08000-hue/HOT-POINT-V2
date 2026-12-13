"""Essai « en jouant » des façades stylisées (fiche TASKS/TF1-facades-stylisees.md) : le vrai personnage du jeu, à pied, sur la
carte d'essai, avec la collision du kit :

  python -I -B Tools/facades/parcours.py
  python -I -B Tools/facades/parcours.py 60 rue     seulement la rue en pente (rue.py) : photo à la 3e personne en haut de la rue
                                                    au soleil doré, puis les marches d'une porte et 40 m de descente

1. il entre dans la boutique du témoin par la porte du commerce ;
2. il monte jusqu'au toit par l'escalier extérieur (points de passage : immeuble.chemin_du_toit) ;
3. dans chaque lieu où l'on entre (lieux.temoins : banque, armurerie, maison, villa, entrepôt, tour, commissariat...), il part du
   trottoir, passe la porte de la rue, va au milieu, puis ressort par une autre porte s'il y en a une, sinon par la même
   (lieux.chemin) ; une photo quand il est dedans ;
4. la nuit tombe (paramètre Nuit de la ville, soleil éteint) : photos du toit, de la rue et de la boutique.
Le personnage est poussé par AddMovementInput, comme par le clavier : il marche, bute et tombe comme un joueur. Résultat :
Saved/Claude/TF1/parcours.json (arrivé ou non, où il s'est arrêté) et parcours_*.png. Refuse de démarrer pendant une compilation.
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
import lancer as LA  # noqa: E402
import lancer_unreal as LU  # noqa: E402

SCRIPT = """import json
import math
import unreal
CHEMINS = %(chemins)r
LIEUX = %(lieux)r
RUE = %(rue)r
PENTE = %(pente)r
DOSSIER = r"%(dossier)s"
ARRIVEE_CM = 45.0
etat = {"phase": "attendre", "attente": %(attente)s, "i": 0, "t": 0.0, "sans_progres": 0.0, "mieux": 1e9, "res": {}, "suite": [],
        "erreurs": 0}
def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)
def joueur(monde):
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    return pc, (pc.get_controlled_pawn() if pc else None)
def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    with open(DOSSIER + "/parcours.json", "w", encoding="utf-8") as f:
        json.dump(etat["res"], f, indent=1)
    cmd(monde, "quit")
def photo(monde, nom):
    cmd(monde, 'HighResShot 1920x1080 filename="%%s/parcours_%%s.png"' %% (DOSSIER, nom))
def poser(pion, pc, p, lacet=None):
    pion.set_actor_location(unreal.Vector(p[0], p[1], p[2] + 110.0), False, True)
    if lacet is not None:
        pc.set_control_rotation(unreal.Rotator(roll=0, pitch=-8.0, yaw=lacet))
def nuit(monde):
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.DirectionalLight):
        a.get_component_by_class(unreal.DirectionalLightComponent).set_intensity(0.02)
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.SkyLight):
        a.get_component_by_class(unreal.SkyLightComponent).set_intensity(0.35)
    # le paramètre Nuit de la ville (fenêtres allumées) : UKismetMaterialLibrary s'appelle MaterialLibrary en Python
    mpc = unreal.load_asset("/Game/VilleNeuve/Materiaux/MPC_VN_Meteo")
    bib = getattr(unreal, "MaterialLibrary", None) or getattr(unreal, "KismetMaterialLibrary", None)
    if mpc and bib:
        bib.set_scalar_parameter_value(monde, mpc, "Nuit", 1.0)
    cmd(monde, "r.ExposureOffset -1.0")
def dore(monde):
    tangage, lacet, couleur, force = PENTE["soleil"]
    for a in unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.DirectionalLight):
        a.set_actor_rotation(unreal.Rotator(roll=0, pitch=tangage, yaw=lacet), False)
        c = a.get_component_by_class(unreal.DirectionalLightComponent)
        c.set_light_color(unreal.LinearColor(couleur[0], couleur[1], couleur[2], 1.0), True)
        c.set_intensity(force)
def marcher(monde, dt):
    pc, pion = joueur(monde)
    nom = etat["chemin"]
    pts = CHEMINS[nom]
    p = pion.get_actor_location()
    c = pts[etat["i"]]
    dx, dy = c[0] - p.x, c[1] - p.y
    d = math.hypot(dx, dy)
    etat["t"] += dt
    if d < ARRIVEE_CM:
        etat["i"] += 1
        etat["mieux"], etat["sans_progres"] = 1e9, 0.0
        if nom in LIEUX and etat["i"] == 3:                  # il est dedans : une photo, sans s'arrêter
            photo(monde, nom + "_dedans")
        if nom == "rue_pente" and etat["i"] in (4, 7):       # sur le palier de la porte, puis en descendant la rue
            photo(monde, "rue_pente_palier" if etat["i"] == 4 else "rue_pente_descente")
        if etat["i"] >= len(pts):
            return finir_chemin(monde, True, p)
        return
    if d < etat["mieux"] - 5.0:
        etat["mieux"], etat["sans_progres"] = d, 0.0
    else:
        etat["sans_progres"] += dt
    if etat["sans_progres"] > 6.0 or etat["t"] > 240.0:
        return finir_chemin(monde, False, p)
    pion.add_movement_input(unreal.Vector(dx / d, dy / d, 0.0), 1.0, False)
    pc.set_control_rotation(unreal.Rotator(roll=0, pitch=-12.0, yaw=math.degrees(math.atan2(dy, dx))))
def finir_chemin(monde, arrive, p):
    nom = etat["chemin"]
    pts = CHEMINS[nom]
    etat["res"][nom] = {"arrive": arrive, "point": etat["i"], "points": len(pts), "duree_s": round(etat["t"], 1),
                        "fin_cm": [round(p.x), round(p.y), round(p.z)], "but_cm": [round(v) for v in pts[-1]]}
    unreal.log("TF1 parcours %%s : %%s" %% (nom, etat["res"][nom]))
    etat["phase"], etat["attente"] = "suite", 2.0
def tic(dt):
    monde = unreal.find_object(None, "%(carte)s.%(nom_carte)s")
    if monde is None:
        return
    try:
        if etat["phase"] == "marche":
            return marcher(monde, dt)
        etat["attente"] -= dt
        if etat["attente"] > 0:
            return
        pas(monde)
    except Exception as e:
        unreal.log_error("TF1 parcours : %%s" %% e)
        etat["erreurs"] += 1
        etat["attente"] = 2.0
        if etat["erreurs"] > 5:
            etat["res"]["erreur"] = str(e)
            fin(monde)
def partir(monde, nom):
    pc, pion = joueur(monde)
    poser(pion, pc, CHEMINS[nom][0])
    etat.update(chemin=nom, i=1, t=0.0, sans_progres=0.0, mieux=1e9, phase="marche")
def pas(monde):
    pc, pion = joueur(monde)
    if pion is None:
        etat["attente"] = 2.0
        return
    if etat["phase"] == "attendre":
        etat["res"]["pion"] = pion.get_class().get_name()
        cmd(monde, "DisableAllScreenMessages")
        etat["suite"] = ["boutique", "photo:boutique_jour", "toit", "photo:toit_jour"] + list(LIEUX) + [
            "controle_mur", "retour", "nuit", "photo:toit_nuit", "rue", "photo:rue_nuit", "dedans", "photo:boutique_nuit", "fin"]
        if PENTE["seule"]:
            etat["suite"] = ["dore", "haut_de_la_rue", "photo:rue_pente_personnage", "rue_pente", "fin"]
        etat["phase"] = "suite"
    quoi = etat["suite"].pop(0)
    if quoi in CHEMINS:
        partir(monde, quoi)
    elif quoi.startswith("photo:"):
        photo(monde, quoi[6:])
        etat["attente"] = 3.0
    elif quoi == "retour":                                   # retour sur le toit du témoin avant la nuit
        poser(pion, pc, CHEMINS["toit"][-1], RUE[1])
        etat["attente"] = 3.0
    elif quoi == "nuit":
        nuit(monde)
        etat["attente"] = 6.0
    elif quoi == "dore":
        dore(monde)
        etat["attente"] = 1.0
    elif quoi == "haut_de_la_rue":
        poser(pion, pc, PENTE["depart"][0], PENTE["depart"][1])
        etat["attente"] = 8.0
    elif quoi == "rue":
        poser(pion, pc, RUE[0], RUE[1])
        etat["attente"] = 5.0
    elif quoi == "dedans":
        poser(pion, pc, CHEMINS["boutique"][-1], RUE[1] + 90.0)
        etat["attente"] = 5.0
    elif quoi == "fin":
        fin(monde)
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""


def main(attente=60.0, seul=""):
    deja = LU.unreal_tourne()
    if LA.compilation_en_cours() or len([d for d in deja if d.lower().startswith("unrealeditor")]) >= 3:
        raise SystemExit(f"compilation en cours ou deja 3 Unreal ({', '.join(deja)}) : on attend")
    scene = ES.Scene()
    v = scene.vues()[0]
    chemins = {"boutique": [list(p) for p in scene.chemin_de_la_boutique()], "toit": [list(p) for p in scene.chemin_du_toit()]}
    lieux = ES.SceneFamilles().chemins()
    chemins.update(lieux)
    chemins["controle_mur"] = ES.SceneFamilles().controle()      # contre-épreuve : un mur plein doit arrêter le personnage
    pente = ES.SceneRue()
    chemins["rue_pente"] = pente.chemin()
    os.makedirs(LA.SORTIE, exist_ok=True)
    resultat = os.path.join(LA.SORTIE, "parcours.json")
    if os.path.exists(resultat):
        os.remove(resultat)
    temp = tempfile.mkdtemp(prefix="tf1_parcours_")
    script = os.path.join(temp, "parcours.py")
    with open(script, "w", encoding="utf-8") as f:
        f.write(SCRIPT % {"chemins": chemins, "lieux": sorted(lieux), "rue": [list(v[1]), v[3]],
                          "pente": {"seule": seul == "rue", "soleil": pente.soleil(), "depart": pente.depart()},
                          "dossier": LA.SORTIE.replace("\\", "/"),
                          "carte": LA.CARTE, "nom_carte": LA.CARTE.rsplit("/", 1)[1], "attente": attente})
    journal = os.path.join(temp, "jeu.log")
    ligne = [os.path.join(LU.MOTEUR, "UnrealEditor.exe"), LA.PROJET, LA.CARTE + "?game=/Script/HotPoint.HotPointJeuGameMode",
             "-game", "-windowed", "-ResX=1920", "-ResY=1080", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
             "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0",
             f"-ExecCmds=HotPoint.Personnage.Ecran 0, py {script}", f"-abslog={journal}"]
    debut = time.time()
    jeu = subprocess.Popen(ligne)
    try:
        jeu.wait(timeout=1200)
    except subprocess.TimeoutExpired:
        jeu.kill()
        jeu.wait()
        print("delai depasse")
    if os.path.exists(journal):
        shutil.copyfile(journal, os.path.join(LA.SORTIE, "parcours.log"))
    shutil.rmtree(temp, ignore_errors=True)
    if not os.path.exists(resultat):
        print(f"parcours : aucun resultat en {time.time() - debut:.0f} s (voir Saved/Claude/TF1/parcours.log)")
        return 1
    r = json.load(open(resultat, encoding="utf-8"))
    if seul == "rue":
        x = r.get("rue_pente") or {}
        print(f"rue_pente      {'ARRIVE' if x.get('arrive') else 'BLOQUE'}  point {x.get('point')} / {x.get('points')}  "
              f"{x.get('duree_s')} s  fin {x.get('fin_cm')} ; pion : {r.get('pion')} ; erreur : {r.get('erreur')}")
        return 0 if x.get("arrive") else 1
    for nom in ["boutique", "toit"] + sorted(lieux):
        x = r.get(nom) or {}
        print(f"{nom:14s} {'ARRIVE' if x.get('arrive') else 'BLOQUE'}  point {x.get('point')} / {x.get('points')}  "
              f"{x.get('duree_s')} s  fin {x.get('fin_cm')}")
    mur = r.get("controle_mur") or {}
    arrete = mur.get("arrive") is False
    print(f"controle_mur   {'ARRETE par le mur (attendu)' if arrete else 'TRAVERSE : les murs ne retiennent pas !'}  fin {mur.get('fin_cm')}")
    print("pion :", r.get("pion"), "; erreur :", r.get("erreur"))
    return 0 if arrete and all((r.get(n) or {}).get("arrive") for n in ["boutique", "toit"] + sorted(lieux)) else 1


if __name__ == "__main__":
    sys.exit(main(float(sys.argv[1]) if len(sys.argv) > 1 else 60.0, sys.argv[2] if len(sys.argv) > 2 else ""))
