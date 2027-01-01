"""Joue une petite séance en jeu, sans fenêtre, et prend des photos (27/12) : pour regarder un geste ou un lieu soi-même.

  python -I -B Tools/joueur/seance_photos.py seance.json [nom_du_dossier]

seance.json : liste de pas, dans l'ordre :
  ["cmd", "commande de console"]            ["attendre", secondes]          ["photo", "nom"]
  ["aller", x_m, y_m, z_m, tangage, lacet]  pose le joueur, les yeux à cette place (z = null : garde sa hauteur, au sol)
  ["regard", tangage, lacet]                tourne le regard
  ["attendre_fin", "fichier", max_s]        attend qu'un script lancé par « cmd py » écrive FIN (ou ERR) à la fin de son fichier
  ["voler"]                                 joueur caché et en vol (caméra libre) ; ["marcher"] : le contraire
Le vrai joueur de Jouer.bat (HotPointModeFPS), sans le lobby. Photos : Saved/Claude/seances/<dossier>/. Refuse de démarrer si un Unreal tourne déjà.
Essais de rendu (DA11), sans toucher au projet, par variables d'environnement :
  HP_SEANCE_CVARS  réglages de lancement « a=1,b=0 » à la place de « r.Shadow.Virtual.Enable=0 » (celui de Jouer.bat)
  HP_SEANCE_ARGS   arguments en plus, séparés par « | » (par exemple un -ini:Engine:…)
  HP_SEANCE_DELAI  durée au plus, en secondes (600)
"""
import json
import os
import subprocess
import sys
import tempfile
import time

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
import lancer_unreal  # noqa: E402

SCRIPT = """import json, unreal
PAS = json.loads(%(pas)r)
DOSSIER = %(dossier)r
etat = {"i": 0, "attente": 12.0, "erreurs": 0}
def cmd(m, c):
    unreal.SystemLibrary.execute_console_command(m, c)
def tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    m = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    pc = unreal.GameplayStatics.get_player_controller(m, 0) if m else None
    pion = pc.get_controlled_pawn() if pc else None
    if pion is None:
        etat["attente"] = 2.0
        return
    if etat["i"] >= len(PAS):
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(m, "quit")
        return
    p = PAS[etat["i"]]
    etat["i"] += 1
    etat["attente"] = 0.02
    try:
        if p[0] == "cmd":
            cmd(m, p[1])
        elif p[0] == "attendre":
            etat["attente"] = float(p[1])
        elif p[0] == "attendre_fin":        # le script écrit FIN ou ERR à la fin de ce fichier
            try:
                fini = open(p[1], encoding="utf-8").read().rstrip().split("\\n")[-1][:3] in ("FIN", "ERR")
            except OSError:
                fini = False
            p[2] -= 0.25
            if not fini and p[2] > 0:
                etat["i"] -= 1
                etat["attente"] = 0.25
                return
        elif p[0] == "photo":
            cmd(m, 'HighResShot 1920x1080 filename="%%s/%%s.png"' %% (DOSSIER, p[1]))
            etat["attente"] = 0.05
        elif p[0] == "aller":
            z = pion.get_actor_location().z if p[3] is None else p[3] * 100 - 60.0
            pion.set_actor_location(unreal.Vector(p[1] * 100, p[2] * 100, z), False, True)
            pc.set_control_rotation(unreal.Rotator(roll=0, pitch=p[4], yaw=p[5]))
        elif p[0] == "regard":
            pc.set_control_rotation(unreal.Rotator(roll=0, pitch=p[1], yaw=p[2]))
        elif p[0] in ("voler", "marcher"):
            pion.set_actor_hidden_in_game(p[0] == "voler")
            for c in pion.get_components_by_class(unreal.CharacterMovementComponent):
                c.set_movement_mode(unreal.MovementMode.MOVE_FLYING if p[0] == "voler" else unreal.MovementMode.MOVE_FALLING, 0)
        unreal.log("SEANCE %%s | joueur %%s" %% (p, pion.get_actor_location()))
    except Exception as e:
        unreal.log_error("SEANCE %%s : %%s" %% (p, e))
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""


def main():
    deja = lancer_unreal.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal tourne déjà ({', '.join(deja)}) : on attend qu'il soit fermé")
    pas = json.load(open(sys.argv[1], encoding="utf-8"))
    dossier = os.path.join(RACINE, "Saved", "Claude", "seances", sys.argv[2] if len(sys.argv) > 2 else "essai")
    os.makedirs(dossier, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="seance_")
    script = os.path.join(temp, "seance.py")
    with open(script, "w", encoding="utf-8") as f:
        f.write(SCRIPT % dict(pas=json.dumps(pas), dossier=dossier.replace("\\", "/")))
    journal = os.path.join(dossier, "jeu.log")
    ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS", "-game", "-windowed", "-RenderOffScreen",
             "-ResX=1920", "-ResY=1080", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
             # profil et réglages à part : sans eux les photos écrivent dans le profil du créateur (20, 26 et 27/12, HotPointSalon.cpp)
             "-ProfilPersonnage=essai_seance", f"-GameUserSettingsINI={dossier.replace(os.sep, '/')}/Photo.ini",
             "-dpcvars=" + os.environ.get("HP_SEANCE_CVARS", "r.Shadow.Virtual.Enable=0") + ",Editor.AsyncStaticMeshCompilation=0",
             f"-ExecCmds=HotPoint.Personnage.Ecran 0, t.MaxFPS 40, py {script}", f"-abslog={journal}"]
    ligne += [a for a in os.environ.get("HP_SEANCE_ARGS", "").split("|") if a]
    debut = time.time()
    jeu = subprocess.Popen(ligne)
    try:
        jeu.wait(timeout=int(os.environ.get("HP_SEANCE_DELAI", "600")))
    except subprocess.TimeoutExpired:
        jeu.kill()
        jeu.wait()
        print("délai dépassé")
    voulues = [p[1] for p in pas if p[0] == "photo"]
    faites = [n for n in voulues if os.path.exists(os.path.join(dossier, n + ".png")) and os.path.getmtime(os.path.join(dossier, n + ".png")) > debut]
    print(f"{len(faites)} / {len(voulues)} photos en {time.time() - debut:.0f} s : {dossier}")
    return 0 if len(faites) == len(voulues) else 1


if __name__ == "__main__":
    sys.exit(main())
