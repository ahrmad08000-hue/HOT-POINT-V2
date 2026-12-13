"""S5 blessés-menottes : lance un script Python d'Unreal de Tools/arrestation (sans écran, ou --ecran), comme Tools/ville_neuve/lancer_unreal.py.

  python -I Tools/arrestation/unreal.py irap_releve
  python -I Tools/arrestation/unreal.py irap_photos --ecran

Refuse de démarrer si un Unreal ou une compilation tourne déjà (file d'attente partagée). Journal : Saved/Claude/S5/<script>.log.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
import lancer_unreal  # noqa: E402  (unreal_tourne, MOTEUR)

SORTIE = os.path.join(RACINE, "Saved", "Claude", "S5")


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    nom = sys.argv[1]
    ecran = "--ecran" in sys.argv
    script = os.path.join(ICI, nom + ".py")
    if not os.path.exists(script):
        raise SystemExit(f"script absent : {script}")
    deja = lancer_unreal.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal ou une compilation tourne déjà ({', '.join(deja)}) : on attend")
    os.makedirs(SORTIE, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="s5_")
    amorce = os.path.join(temp, "amorce.py")
    with open(amorce, "w", encoding="utf-8") as f:
        f.write("import sys\nsys.dont_write_bytecode = True\n"
                f"sys.path.insert(0, r\"{ICI}\")\n"
                f"exec(compile(open(r\"{script}\", encoding=\"utf-8\").read(), r\"{script}\", \"exec\"))\n")
    journal = os.path.join(temp, nom + ".log")
    projet = os.path.join(RACINE, "HotPoint.uproject")
    commun = ["-unattended", "-nosplash", "-nopause", "-NoSound", f"-abslog={journal}"]
    if ecran:
        ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor.exe"), projet, f"-ExecCmds=py {amorce}", "-windowed", "-ResX=1600", "-ResY=900",
                 "-dpcvars=r.Shadow.Virtual.Enable=0",
                 "-ini:EditorSettings:[/Script/UnrealEd.EditorPerformanceSettings]:bThrottleCPUWhenNotForeground=False"] + commun
    else:
        ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor-Cmd.exe"), projet, f"-ExecutePythonScript={amorce}", "-nullrhi"] + commun
    debut = time.time()
    try:
        code = subprocess.run(ligne, timeout=1800).returncode
    except subprocess.TimeoutExpired:
        code = "délai dépassé"
    texte = ""
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, nom + ".log"))
        texte = open(journal, encoding="utf-8", errors="replace").read()
    shutil.rmtree(temp, ignore_errors=True)
    echec = "S5" in texte and "ERREUR" in texte or code == "délai dépassé"
    print(f"{nom} : code {code} en {time.time() - debut:.0f} s ; journal Saved/Claude/S5/{nom}.log" + (" ; ÉCHEC du script" if echec else ""))
    return 1 if echec else 0


if __name__ == "__main__":
    sys.exit(main())
