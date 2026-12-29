"""DA4. python -I Tools/ville_neuve/parcours_da4.py <dossier neuf>
La scène est replacée entre prises. Dans chaque prise, seules les entrées de jeu font avancer le joueur.
"""
from pathlib import Path
import subprocess
import sys
import tempfile

JEU = '''import math
import unreal as u
etat = {"temps": -30., "i": 0, "image": 0}
def cmd(c):
    u.SystemLibrary.execute_console_command(monde, c)

def pose(x, y, angle):
    pion = pc.get_controlled_pawn()
    pion.set_actor_location(u.Vector(x*100, y*100, 130), False, True)
    pc.set_control_rotation(u.Rotator(yaw=angle, pitch=-3, roll=0))

def marche(distance, sens):
    a = math.radians(11)
    pose(-183.8-distance*math.sin(a)-3*math.cos(a), 71.5+distance*math.cos(a)-3*math.sin(a), 101 if sens else -79)

def preparer():
    centre = u.Vector(-13900, 3900, 0)
    voitures = [v for v in u.GameplayStatics.get_all_actors_of_class(monde, u.Pawn)
                if v.get_class().get_name() == "HotPointVoiture" and not v.get_controller()
                and not v.get_attach_parent_actor() and v.get_velocity().length() < 5]
    v = min(voitures, key=lambda a: (a.get_actor_location()-centre).length())
    p = v.get_actor_location()-v.get_actor_right_vector()*205. + u.Vector(0,0,110)
    pc.get_controlled_pawn().set_actor_location(p, False, True)
    pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(p+u.Vector(0,0,60), v.get_actor_location()))
    u.log_warning(f"DA4 auto {v.get_name()} {v.get_actor_location()}")

def route(aller):
    v = pc.get_controlled_pawn()
    assert v.get_class().get_name() == "HotPointVoiture", "pas au volant"
    pos = u.Vector(-13380, 330, 95) if aller else u.Vector(-14380, 10100, 95)
    angle = 102 if aller else -79
    v.set_actor_location_and_rotation(pos, u.Rotator(yaw=angle, pitch=0, roll=0), False, True)
    pc.set_control_rotation(u.Rotator(yaw=angle, pitch=-4, roll=0))

def touche(t):
    cmd("HotPoint.JoueurPack.Touche "+t)

def prise(nom):
    etat["prise"] = nom
    etat["image"] = 0

def verifier_acces():
    import json
    from pathlib import Path
    plan = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Saved/Claude/TM3/blender/boutiques.json"
    tout = json.loads(plan.read_text(encoding="utf-8"))["boutiques"]
    boutiques = [b for b in tout if b.get("ouverte")]
    nav = u.NavigationSystemV1
    def passage(x, y, nx, ny, z):
        pts = [nav.project_point_to_navigation(monde, u.Vector(100*x+k*nx, 100*y+k*ny, 100*z),
                                               None, None, u.Vector(70, 70, 115)) for k in (-130, 130)]
        if None in pts:
            return False
        trajet = nav.find_path_to_location_synchronously(monde, *pts)
        return trajet is not None and trajet.is_valid() and not trajet.is_partial()
    echecs = []
    for b in boutiques:
        x, y = [x+b["porte"]*t for x, t in zip(b["p0"], b["u"])]
        if not passage(x, y, *b["n"], b["z"]):
            echecs.append(b["nom"])
    u.log_warning(f"DA4 acces {len(boutiques)-len(echecs)}/{len(boutiques)} sur {len(tout)} boutiques, echecs {echecs}")
    a = math.radians(11)
    for k in (-30, 30):
        x, y = -183.8-k*math.sin(a)-3*math.cos(a), 71.5+k*math.cos(a)-3*math.sin(a)
        u.log_warning(f"DA4 porche {k} acces {passage(x,y,-math.sin(a),math.cos(a),.14)}")


def debut():
    cmd("HotPoint.Heure 14")
    cmd("HotPoint.Meteo SOLEIL 0")
    marche(-39, True)
    verifier_acces()

plan = [(0, debut), (3, lambda: prise("01_entree")), (.4, "W tenir"), (4.75, "W lacher"),
        (.6, lambda: prise(None)), (.2, lambda: marche(-24, False)), (1.3, lambda: prise("02_sortie")),
        (.3, "W tenir"), (3.3, "W lacher"), (.6, lambda: prise(None)),
        (.5, lambda: pose(-146.48,10.32,-167.5)), (2, lambda: prise("03_cafe")),
        (.4, "W tenir"), (1.45, "W lacher"), (1.1, lambda: prise(None)),
        (.4, preparer), (1.3, "E tenir"), (4.6, "E lacher"), (2, lambda: route(True)),
        (2., lambda: prise("04_aller")), (.4, "W tenir"), (4.0, "W lacher"), (.1, "S tenir"),
        (1.1, lambda: prise(None)), (.8, "S lacher"), (.1, "SpaceBar tenir"), (2., lambda: route(False)),
        (.1, lambda: cmd("HotPoint.Heure 23")), (.2, lambda: cmd("HotPoint.Meteo PLUIE 0")),
        (4., "SpaceBar lacher"), (.3, lambda: prise("05_retour")), (.5, "W tenir"), (3.9, "W lacher"),
        (.1, "S tenir"), (1.4, "S lacher"), (.1, lambda: prise(None)), (.5, lambda: cmd("quit"))]

def tic(_dt):
    global monde, pc
    monde = u.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if not monde:
        return
    pc = u.GameplayStatics.get_player_controller(monde, 0)
    if not pc or not pc.get_controlled_pawn() or etat["i"] >= len(plan):
        return
    try:
        etat["temps"] += 1./24
        attente, action = plan[etat["i"]]
        if etat["temps"] >= attente:
            etat["temps"] -= attente
            etat["i"] += 1
            if isinstance(action, str):
                touche(action)
            else:
                action()
        nom = etat.get("prise")
        if nom:
            etat["image"] += 1
            if etat["image"] % 10 == 1:
                a = pc.get_controlled_pawn()
                u.log_warning(f"DA4 {nom} {etat['image']} {a.get_actor_location()} {a.get_velocity().length():.1f}")
            cmd(f'Shot filename="@DOSSIER@/{nom}_{etat["image"]:04d}.png"')
    except Exception as e:
        u.log_error("DA4 parcours "+str(e))
        u.unregister_slate_post_tick_callback(etat["h"])
        cmd("quit")

etat["h"] = u.register_slate_post_tick_callback(tic)
'''


def main():
    sys.path.insert(0, str(Path(__file__).parent))
    import lancer_unreal as ue
    racine = Path(ue.RACINE)
    dossier = racine / "Saved" / "Claude" / "DA4" / sys.argv[1]
    dossier.mkdir(parents=True)
    with tempfile.TemporaryDirectory(prefix="da4_trajet_") as tmp:
        script = Path(tmp) / "parcours.py"
        script.write_text(JEU.replace("@DOSSIER@", dossier.as_posix()), encoding="utf-8")
        subprocess.run([str(Path(ue.MOTEUR) / "UnrealEditor.exe"), str(racine / "HotPoint.uproject"),
                        "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS",
                        "-game", "-UseFixedTimeStep", "-FPS=24", "-ProfilPersonnage=essai_da4", "-windowed", "-RenderOffScreen", "-ResX=1280",
                        "-ResY=720", "-nosplash", "-NoSound", "-unattended", "-asyncstaticmeshcompilation=0",
                        "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0,r.Streaming.PoolSize=3000",
                        f"-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages,t.MaxFPS 24,r.VSync 0,py {script}",
                        f"-abslog={dossier}/parcours.log"], check=True, timeout=360)
    for i in range(1, 6):
        assert len(list(dossier.glob(f"0{i}_*.png"))) > 45, i


if __name__ == "__main__":
    main()
