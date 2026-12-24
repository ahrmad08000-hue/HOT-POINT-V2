"""24/12 : une vraie voiture du jeu lancée à 100 km/h contre le décor ajouté (VN_Marina) : arbre, banc, massif, et un témoin sans obstacle.
Attendu : le témoin passe (plus de 25 m en 1,5 s), les trois autres sont arrêtés ou nettement freinés par l'obstacle.

  python -I -B Tools/ville_neuve/choc_decor.py      (Unreal fermé ; environ une minute) -> Saved/Claude/TM3/choc_decor.json
"""
import json
import math
import os
import subprocess
import sys
import tempfile
import time

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import lancer_unreal  # noqa: E402
import rives  # noqa: E402

SORTIE = os.path.join(lancer_unreal.SORTIE, "choc_decor.json")
RECUL_CM = 1500.0
SCRIPT = """import unreal, json
CAS = %(cas)r
etat = {"i": 0, "pas": "voiture", "attente": 25.0, "v": None, "res": [], "t": 0.0, "n": 0}
def tic(dt):
    etat["attente"] -= dt
    etat["t"] += dt
    if etat["attente"] > 0:
        return
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None:
        etat["attente"] = 2.0
        return
    try:
        pas(monde)
    except Exception as e:
        etat["res"].append(["erreur", str(e)])
        fin(monde)
def fin(monde):
    unreal.unregister_slate_post_tick_callback(etat["h"])
    json.dump(etat["res"], open(r"%(sortie)s", "w"))
    unreal.SystemLibrary.execute_console_command(monde, "quit")
def pas(monde):
    if etat["pas"] == "voiture":
        v = unreal.GameplayStatics.get_all_actors_of_class(monde, unreal.HotPointVoiture)
        etat["n"] += 1
        if not v:
            etat["attente"] = 2.0
            if etat["n"] > 15:
                etat["res"].append(["erreur", "aucune voiture"])
                fin(monde)
            return
        etat["v"] = v[0]
        etat["pas"] = "poser"
    if etat["i"] >= len(CAS):
        fin(monde)
        return
    nom, x, y, z, lacet, cible = CAS[etat["i"]]
    v = etat["v"]
    c = v.root_component
    f = unreal.Rotator(roll=0, pitch=0, yaw=lacet).get_forward_vector()
    pc = unreal.GameplayStatics.get_player_controller(monde, 0)
    if etat["pas"] == "poser":
        pion = pc.get_controlled_pawn()
        for m in pion.get_components_by_class(unreal.CharacterMovementComponent):
            m.set_movement_mode(unreal.MovementMode.MOVE_FLYING, 0)
        pion.set_actor_location(unreal.Vector(x - f.y * 1200, y + f.x * 1200, z + 600), False, True)
        v.set_actor_location_and_rotation(unreal.Vector(x, y, z + 60), unreal.Rotator(roll=0, pitch=0, yaw=lacet), False, True)
        c.set_physics_linear_velocity(unreal.Vector(0, 0, 0))
        c.set_physics_angular_velocity_in_degrees(unreal.Vector(0, 0, 0))
        etat["pas"], etat["attente"] = "lancer", 3.0
    elif etat["pas"] == "lancer":
        p = v.get_actor_location()
        etat["p0"] = p
        c.wake_all_rigid_bodies()
        c.set_physics_linear_velocity(unreal.Vector(f.x * 2778, f.y * 2778, 0))
        etat["pas"], etat["t"], etat["max"], etat["vit"] = "suivre", 0.0, 0.0, []
    elif etat["pas"] == "suivre":
        p, q = v.get_actor_location(), etat["p0"]
        d = (p.x - q.x) * f.x + (p.y - q.y) * f.y
        s = v.get_velocity()
        etat["vit"].append([round(etat["t"], 2), round(d / 100, 1), round((s.x * f.x + s.y * f.y) * 0.036)])
        if etat["t"] >= 1.5:
            etat["res"].append([nom, round(cible / 100, 1), round(d / 100, 1), etat["vit"][::max(1, len(etat["vit"]) // 12)]])
            etat["i"] += 1
            etat["pas"] = "poser"
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""


def choisir():
    """Un cas par genre : l'obstacle bien en face, 15 m d'élan dégagés ; le témoin : 45 m dégagés."""
    lire = lambda n: json.load(open(os.path.join(rives.DOSSIER, n + ".json")))      # noqa: E731
    obj, sol, marina, berges = lire("obj"), rives.Sol(lire("sol")), lire("marina"), lire("rives")
    tous = [tuple(p[:2]) for n, g in obj.items() if n.startswith(("VN_Arbre_", "VN_Mob_")) and "Herbe_rue" not in n for q in g for p in q[4]]
    tous += [tuple(p[:2]) for m in (marina, berges) for p in m["obstacle"]]

    def libre(x, y, a, de, a_, sauf=None):
        ux, uy = math.cos(a), math.sin(a)
        for p in tous:
            if sauf and math.dist(p, sauf) < 60:
                continue
            l, t = (p[0] - x) * ux + (p[1] - y) * uy, -(p[0] - x) * uy + (p[1] - y) * ux
            if de < l < a_ and abs(t) < 300:
                return False
        return all((s := sol.en(x + ux * d, y + uy * d)) and s[0] == "MI_VN_Herbe" for d in range(int(de), int(a_), 200))
    cas = []
    genres = {"arbre": lambda b: b[4] < 0.5, "banc": lambda b: 1.7 < b[5] < 1.8, "massif": lambda b: b[4] > 2.0}
    for nom, test in genres.items():
        for b in (b for b in marina["obstacle"] if test(b)):
            # de face : le petit côté pour un banc, le travers pour un massif
            a = next((a for a in ([math.radians(b[3] + k) for k in ((90, 270) if nom == "massif" else (0, 180))] if nom != "arbre"
                                  else [math.radians(k) for k in range(0, 360, 15)])
                      if libre(b[0], b[1], a, -RECUL_CM - 300, -50, b[:2])), None)
            if a is not None:
                x, y = b[0] - math.cos(a) * RECUL_CM, b[1] - math.sin(a) * RECUL_CM
                cas.append((nom, x, y, sol.en(x, y)[1], math.degrees(a), RECUL_CM))
                break
    for x, y in ((x, y) for x in range(-78000, -70000, 500) for y in range(10000, 68000, 500)):
        a = next((a for a in (math.radians(k) for k in range(0, 360, 30)) if libre(x, y, a, -300, 4800)), None)
        if a is not None:
            cas.insert(0, ("temoin", x, y, sol.en(x, y)[1], math.degrees(a), 0.0))
            break
    return cas


def main():
    deja = lancer_unreal.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal tourne déjà ({', '.join(deja)})")
    cas = choisir()
    assert len(cas) == 4, cas
    if os.path.exists(SORTIE):
        os.remove(SORTIE)
    temp = tempfile.mkdtemp(prefix="tm3_choc_")
    script = os.path.join(temp, "choc.py")
    with open(script, "w", encoding="utf-8") as f:
        f.write(SCRIPT % {"cas": cas, "sortie": SORTIE.replace("\\", "/")})
    jeu = subprocess.Popen([os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(lancer_unreal.RACINE, "HotPoint.uproject"),
                            "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed", "-RenderOffScreen",
                            "-ResX=1280", "-ResY=720", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
                            "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0",
                            f"-ExecCmds=HotPoint.Personnage.Ecran 0, py {script}", f"-abslog={os.path.join(temp, 'jeu.log')}"])
    debut = time.time()
    try:
        jeu.wait(timeout=240)
    except subprocess.TimeoutExpired:
        jeu.kill()
        jeu.wait()
        print("délai dépassé")
    res = json.load(open(SORTIE)) if os.path.exists(SORTIE) else []
    bon = len(res) == 4
    for r in res:
        if len(r) < 4:
            print(r)
            bon = False
            continue
        nom, cible, d, suite = r
        ok = d > 25 if nom == "temoin" else d < cible + 5
        bon = bon and ok
        print(nom, "OK" if ok else "ÉCHEC", f"obstacle à {cible} m, parcouru {d} m en 1,5 s ;", suite)
    print("VERT" if bon else "ROUGE", f"{time.time() - debut:.0f} s")
    return 0 if bon else 1


if __name__ == "__main__":
    sys.exit(main())
