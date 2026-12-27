"""TG7 (27/12) : filme le vrai jeu image par image, à pas de temps fixe, pour chercher scintillements et mouvements faux.

  python -I -B Tools/graphismes/filmer.py <nom> <vue> <genre> [heure] [météo]
  vue : numéro d'une vue de photos_jeu.py (70…) ; genre : fixe (caméra immobile, 2 s), marche (avance à 1,6 m/s), voiture (avance à 14 m/s),
  pano (tourne de 40 degrés). 30 images/s, 1280 x 720, 60 images gardées après 6 s de mise en place.
Sorties : Saved/Claude/TG7/film/<nom>/000.png… et rapport.txt (images qui changent sans raison : écart à la moyenne des deux voisines).
"""
import glob
import math
import os
import shutil
import subprocess
import sys
import tempfile

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(ICI), "ville_neuve"))
sys.dont_write_bytecode = True
import lancer_unreal  # noqa: E402
import photos_jeu as PJ  # noqa: E402
import plan as P  # noqa: E402

SCRIPT = """import unreal, math
D = %(d)r
etat = {"t": 0, "n": 0}
def cmd(m, c): unreal.SystemLibrary.execute_console_command(m, c)
def tic(dt):
    m = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    pc = unreal.GameplayStatics.get_player_controller(m, 0) if m else None
    p = pc.get_controlled_pawn() if pc else None
    if not p: return
    k = etat["n"]; etat["n"] += 1
    if k == 0:
        cmd(m, "HotPoint.Heure %%s" %% D["heure"]); cmd(m, "HotPoint.Meteo %%s 0" %% D["meteo"])
        p.set_actor_hidden_in_game(True)
    t = max(0, k - D["mise"]) / 30.0
    l = math.radians(D["lacet"]); s = D["vitesse"] * t
    for c in p.get_components_by_class(unreal.CharacterMovementComponent):        # sinon la gravité et l'élan du joueur font trembler la caméra
        c.set_movement_mode(unreal.MovementMode.MOVE_NONE, 0); c.stop_movement_immediately()
    if k == 0 or s > 0: p.set_actor_location(unreal.Vector(D["x"] + math.cos(l) * s, D["y"] + math.sin(l) * s, D["z"] - 160.0), False, True)
    pc.set_control_rotation(unreal.Rotator(roll=0, pitch=D["tangage"], yaw=D["lacet"] + D["pano"] * t))
    if k > D["mise"] + D["images"] + 4:
        unreal.unregister_slate_post_tick_callback(etat["h"]); cmd(m, "quit")
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""


def main():
    nom, vue, genre = sys.argv[1:4]
    heure, meteo = (sys.argv[4] if len(sys.argv) > 4 else "16"), (sys.argv[5] if len(sys.argv) > 5 else "SOLEIL")
    if lancer_unreal.unreal_tourne():
        raise SystemExit("Unreal tourne déjà")
    v = next(v for v in PJ.vues(P.Plan()) if v[0].startswith(vue))
    d = dict(x=v[1][0] * 100, y=v[1][1] * 100, z=v[1][2] * 100, tangage=v[2], lacet=v[3], heure=heure, meteo=meteo, mise=180, images=60,
             vitesse={"marche": 160.0, "voiture": 1400.0}.get(genre, 0.0), pano=20.0 if genre == "pano" else 0.0)
    temp = tempfile.mkdtemp(prefix="tg7_film_")
    script = os.path.join(temp, "film.py")
    open(script, "w", encoding="utf-8").write(SCRIPT % {"d": d})
    brut = os.path.join(lancer_unreal.RACINE, "Saved", "Screenshots", "WindowsEditor")
    avant = set(glob.glob(os.path.join(brut, "MovieFrame*")))
    ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(lancer_unreal.RACINE, "HotPoint.uproject"),
             "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed", "-RenderOffScreen", "-ResX=1280", "-ResY=720",
             "-nosplash", "-NoSound", "-UseFixedTimeStep", "-FPS=30", "-DUMPMOVIE", "-asyncstaticmeshcompilation=0", "-dpcvars=r.Shadow.Virtual.Enable=0",
             f"-ExecCmds=HotPoint.Personnage.Ecran 0, py {script}", f"-abslog={os.path.join(temp, 'jeu.log')}"]
    jeu = subprocess.Popen(ligne)
    try:
        jeu.wait(timeout=300)
    except subprocess.TimeoutExpired:
        jeu.kill()
        print("délai dépassé")
    neufs = sorted(set(glob.glob(os.path.join(brut, "MovieFrame*"))) - avant)
    sortie = os.path.join(lancer_unreal.RACINE, "Saved", "Claude", "TG7", "film", nom)
    shutil.rmtree(sortie, ignore_errors=True)
    os.makedirs(sortie)
    for i, f in enumerate(neufs[-(d["images"] + 6):][:d["images"]]):
        shutil.move(f, os.path.join(sortie, f"{i:03}{os.path.splitext(f)[1]}"))
    for f in glob.glob(os.path.join(brut, "MovieFrame*")):      # les images de mise en place, faites par ce lancement seulement
        if f not in avant:
            os.remove(f)
    print(f"{nom} : {len(neufs)} images, {len(os.listdir(sortie))} gardées dans {sortie}")


if __name__ == "__main__":
    main()
