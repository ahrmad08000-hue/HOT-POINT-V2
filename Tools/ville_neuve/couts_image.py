"""Ce qui coûte cher à l'image (TG1F, 26/12) : une seule partie, à chaque vue on coupe un élément à la fois et on relève le temps d'une image.

  python -I Tools/ville_neuve/couts_image.py "nom=x,y,z,lacet;nom2=…"

3440 x 1440, sans limite d'images, jeu seul. Écrit Saved/Claude/TM3/couts_image.txt ; la liste détaillée (ProfileGPU) reste dans couts_image.log.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import lancer_unreal  # noqa: E402

# (nom, commandes pour couper, commandes pour remettre) ; "@…" : une action du script (acteur, lampes)
COUPES = json.loads(os.environ["COUPES"]) if os.environ.get("COUPES") else [("tel quel", [], []),
          ("sans la cathédrale", ["@acteur 0"], ["@acteur 1"]),
          ("sans ses lampes", ["@lampes 0"], ["@lampes 1"]),
          ("lampes sans ombre", ["@ombres 0"], ["@ombres 1"]),
          ("sans lumière indirecte (Lumen)", ["r.DynamicGlobalIlluminationMethod 0"], ["r.DynamicGlobalIlluminationMethod 1"]),
          ("sans reflets", ["r.ReflectionMethod 0"], ["r.ReflectionMethod 1"]),
          ("sans herbe ni arbres", ["ShowFlag.InstancedFoliage 0", "ShowFlag.InstancedStaticMeshes 0"], ["ShowFlag.InstancedFoliage 2", "ShowFlag.InstancedStaticMeshes 2"]),
          ("sans aucune ombre", ["ShowFlag.DynamicShadows 0"], ["ShowFlag.DynamicShadows 2"]),
          ("tel quel (fin)", [], [])]
SCRIPT = """import unreal
VUES, COUPES = %(vues)r, %(coupes)r
PLANS, DIAGNOSTIC, CAPTURE = %(plans)r, %(diagnostic)r, %(capture)r
S, GS = unreal.SystemLibrary, unreal.GameplayStatics
etat = {"g": None, "att": 0.0, "n": 0, "t": 0.0}
def monde():
    return unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
def cat():
    return next((a for a in GS.get_all_actors_of_class(monde(), unreal.Actor) if a.get_actor_label() == "VN_Cathedrale"), None)
def fait(c):
    if not c.startswith("@"):
        S.execute_console_command(monde(), c)
        return
    quoi, v = c[1:].split()
    a, v = cat(), v == "1"
    if quoi == "acteur":
        a.set_actor_hidden_in_game(not v)
    for l in a.get_components_by_class(unreal.PointLightComponent):
        if quoi == "lampes":
            l.set_visibility(v)
        elif quoi == "ombres" and (l.get_editor_property("cast_shadows") or l.component_has_tag("OMBRE")):
            l.component_tags = list(l.component_tags) + ["OMBRE"]
            l.set_cast_shadows(v)
def dire(t):
    unreal.log_warning("COUT : " + t)
def tout():
    yield 25.0
    p, pc = GS.get_player_pawn(monde(), 0), GS.get_player_controller(monde(), 0)
    p.set_actor_hidden_in_game(True)
    for c in p.get_components_by_class(unreal.CharacterMovementComponent):
        c.set_movement_mode(unreal.MovementMode.MOVE_FLYING, 0)
    for c in DIAGNOSTIC:
        fait(c)
    for nom, x, y, z, lacet in VUES:
        pitch = 0
        if nom in PLANS:
            h, meteo, pitch = PLANS[nom]
            fait("HotPoint.Heure " + str(h))
            fait("HotPoint.Meteo " + meteo + " 0")
        p.set_actor_location(unreal.Vector(x * 100, y * 100, z * 100), False, True)
        pc.set_control_rotation(unreal.Rotator(roll=0, pitch=pitch, yaw=lacet))
        yield 9.0
        for quoi, couper, remettre in COUPES:
            for c in couper: fait(c)
            yield 2.0
            etat["n"], etat["t"] = 0, 0.0
            if CAPTURE:
                etat["images"] = []
            yield 3.0
            if CAPTURE:
                images = sorted(etat.pop("images"))
                if images:
                    dire("%%s | p99 | %%.2f ms" %% (nom, images[(99 * len(images) - 1) // 100] * 1000))
            dire("%%s | %%s | %%.2f ms | %%.0f images/s" %% (nom, quoi, 1000 * etat["t"] / etat["n"], etat["n"] / etat["t"]))
            for c in remettre: fait(c)
        dire("%%s | DETAIL" %% nom)
        if CAPTURE:
            fait('Shot filename="' + CAPTURE + '/' + nom + '.png"')
        else:
            fait("ProfileGPU")
        yield 3.0
def tic(dt):
    if monde() is None or GS.get_player_pawn(monde(), 0) is None:
        return
    etat["n"] += 1
    etat["t"] += dt
    if "images" in etat:
        etat["images"].append(dt)
    etat["g"] = etat["g"] or tout()
    etat["att"] -= dt
    if etat["att"] > 0:
        return
    try:
        etat["att"] = next(etat["g"])
    except StopIteration:
        dire("FINI")
        unreal.unregister_slate_post_tick_callback(etat["h"])
        S.execute_console_command(monde(), "quit")
    except Exception as e:
        dire("RATE %%s" %% e)
        unreal.unregister_slate_post_tick_callback(etat["h"])
        S.execute_console_command(monde(), "quit")
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""


def main(*, plans=None, diagnostic=(), capture=None, trajet=None, coupes=None):
    deja = lancer_unreal.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal tourne déjà ({', '.join(deja)}) : la mesure se fait seule")
    vues = []
    for v in (trajet if trajet is not None else sys.argv[1]).split(";"):
        nom, c = v.split("=")
        vues.append((nom, *[float(k) for k in c.split(",")]))
    temp = tempfile.mkdtemp(prefix="couts_")
    script, journal = os.path.join(temp, "couts.py"), os.path.join(temp, "jeu.log")
    open(script, "w", encoding="utf-8").write(SCRIPT % {"vues": vues, "coupes": COUPES if coupes is None else coupes,
                                                       "plans": plans or {}, "diagnostic": diagnostic, "capture": capture})
    ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(lancer_unreal.RACINE, "HotPoint.uproject"),
             "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed", "-RenderOffScreen", "-ResX=3440", "-ResY=1440",
             "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0", "-dpcvars=r.Shadow.Virtual.Enable=" + os.environ.get("TM3_OMBRES", "0") + ",Editor.AsyncStaticMeshCompilation=0",
             f"-ExecCmds=HotPoint.Personnage.Ecran 0, t.MaxFPS 0, r.VSync 0, r.ProfileGPU.ShowUI 0, py {script}", f"-abslog={journal}"]
    jeu = subprocess.Popen(ligne)
    try:
        jeu.wait(timeout=80 + 75 * len(vues) + 60)
    except subprocess.TimeoutExpired:
        jeu.kill()
        jeu.wait()
        print("délai dépassé")
    shutil.copy(journal, os.path.join(lancer_unreal.SORTIE, "couts_image.log"))
    time.sleep(1)
    lignes = [m.group(1) for m in re.finditer(r"COUT : (.*)", open(journal, encoding="utf-8", errors="replace").read())]
    open(os.path.join(lancer_unreal.SORTIE, "couts_image.txt"), "w", encoding="utf-8").write("\n".join(lignes) + "\n")
    sys.stdout.reconfigure(encoding="utf-8")
    print("\n".join(lignes))


if __name__ == "__main__":
    main()
