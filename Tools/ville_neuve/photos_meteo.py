"""Photos de l'heure et de la météo de la ville neuve, prises EN JEU (fiche TM3, TM3g « heure et météo ») :

  python -I Tools/ville_neuve/photos_meteo.py

Lance le jeu sur L_VilleNeuve (comme Tools\\Essayer_ville_neuve.bat), attend la mise en route, puis, au départ du joueur, change
l'heure et la météo par les commandes du serveur (HotPoint.Heure, HotPoint.Meteo <nom> 0 : sans transition) et prend une photo
(HighResShot) pour chaque essai d'ESSAIS. Photos : Saved/Claude/TM3/photos/meteo_<nom>.png. Ferme le jeu. Refuse de démarrer si un
Unreal tourne déjà.
"""
import os
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import lancer_unreal  # noqa: E402

RACINE = lancer_unreal.RACINE
DOSSIER = os.path.join(lancer_unreal.SORTIE, "photos")
ESSAIS = [("1_1830_soleil", 18.5, "SOLEIL"), ("2_1300_soleil", 13.0, "SOLEIL"), ("3_0800_brouillard", 8.0, "BROUILLARD"),
          ("4_1600_pluie", 16.0, "PLUIE"), ("5_1930_orage", 19.5, "ORAGE"), ("6_2300_nuit", 23.0, "SOLEIL")]
SCRIPT = """import unreal
ESSAIS = %(essais)r
DOSSIER = r"%(dossier)s"
etat = {"t": 0.0, "i": 0, "pas": "attendre", "attente": 20.0}
def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)
def tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
    if monde is None:
        etat["attente"] = 2.0
        return
    if etat["i"] >= len(ESSAIS):
        unreal.unregister_slate_post_tick_callback(etat["h"])
        cmd(monde, "quit")
        return
    nom, heure, meteo = ESSAIS[etat["i"]]
    if etat["pas"] in ("attendre", "regler"):
        cmd(monde, "HotPoint.Heure %%s" %% heure)
        cmd(monde, "HotPoint.Meteo %%s 0" %% meteo)
        etat["pas"], etat["attente"] = "photo", (14.0 if heure >= 21.0 or heure < 6.0 else 6.0)   # la nuit : l'œil s'habitue
    elif etat["pas"] == "photo":
        cmd(monde, 'HighResShot 1920x1080 filename="%%s/meteo_%%s.png"' %% (DOSSIER, nom))
        etat["i"] += 1
        etat["pas"], etat["attente"] = "regler", 3.0
etat["h"] = unreal.register_slate_post_tick_callback(tic)
"""
ATTENTE_MAX_S = 420


def main():
    deja = lancer_unreal.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal tourne déjà ({', '.join(deja)}) : on attend qu'il soit fermé")
    os.makedirs(DOSSIER, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="tm3_meteo_")
    script = os.path.join(temp, "meteo.py")
    with open(script, "w", encoding="utf-8") as f:
        f.write(SCRIPT % {"essais": ESSAIS, "dossier": DOSSIER.replace("\\", "/")})
    journal = os.path.join(temp, "jeu.log")
    ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game", "-windowed",
             "-ResX=1920", "-ResY=1080", "-nosplash", "-NoSound", "-asyncstaticmeshcompilation=0",
             "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0", f"-ExecCmds=HotPoint.Personnage.Ecran 0, py {script}",
             f"-abslog={journal}"]
    debut = time.time()
    jeu = subprocess.Popen(ligne)
    try:
        jeu.wait(timeout=ATTENTE_MAX_S)
    except subprocess.TimeoutExpired:
        jeu.kill()
        jeu.wait()
        print("délai dépassé")
    if os.path.exists(journal):                                  # gardé pour vérifier le ciel (nuages couverts sous la pluie)
        import shutil
        shutil.copyfile(journal, os.path.join(lancer_unreal.SORTIE, "photos_meteo.log"))
    faites = [n for n, _, _ in ESSAIS if os.path.exists(os.path.join(DOSSIER, f"meteo_{n}.png"))
              and os.path.getmtime(os.path.join(DOSSIER, f"meteo_{n}.png")) > debut]
    print(f"photos de la météo : {len(faites)} / {len(ESSAIS)} en {time.time() - debut:.0f} s ({', '.join(faites)})")
    return 0 if len(faites) == len(ESSAIS) else 1


if __name__ == "__main__":
    sys.exit(main())
