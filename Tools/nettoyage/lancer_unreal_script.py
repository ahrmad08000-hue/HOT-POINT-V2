"""Lance un script Python d'Unreal (dans Tools/nettoyage) sans fenêtre et attend la fin. Journal : Saved/Claude/Nettoyage/<nom>.log

  python -I -B Tools/nettoyage/lancer_unreal_script.py <nom_du_script_sans_.py>

Refuse de se lancer pendant une compilation (UnrealBuildTool) : relancer plus tard. Ne ferme jamais un Unreal existant.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MOTEUR = r"C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64"
SORTIE = os.path.join(RACINE, "Saved", "Claude", "Nettoyage")


def compilation_en_cours():
    r = subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-Command",
                        "Get-CimInstance Win32_Process | ForEach-Object { $_.Name + \"`t\" + $_.CommandLine }"],
                       capture_output=True, text=True, errors="replace")
    for l in r.stdout.splitlines():
        nom, _, cmd = l.strip().partition("\t")
        if nom.lower().startswith("unrealbuildtool") or (nom.lower() == "dotnet.exe" and "unrealbuildtool" in cmd.lower()):
            return True
    return False


def main():
    nom = sys.argv[1]
    if compilation_en_cours():
        print("COMPILATION en cours : je ne lance pas Unreal.")
        return 2
    script = os.path.join(RACINE, "Tools", "nettoyage", nom + ".py")
    os.makedirs(SORTIE, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="nett_")
    amorce = os.path.join(temp, "amorce.py")
    with open(amorce, "w", encoding="utf-8") as f:
        f.write("import sys\nsys.dont_write_bytecode = True\n"
                f"exec(compile(open(r\"{script}\", encoding=\"utf-8\").read(), r\"{script}\", \"exec\"))\n")
    journal = os.path.join(temp, nom + ".log")
    ligne = [os.path.join(MOTEUR, "UnrealEditor-Cmd.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             f"-ExecutePythonScript={amorce}", "-nullrhi", "-unattended", "-nosplash", "-nopause", "-NoSound", f"-abslog={journal}"]
    debut = time.time()
    code = subprocess.run(ligne).returncode
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, nom + ".log"))
    shutil.rmtree(temp, ignore_errors=True)
    print("%s : code %s en %d s ; journal Saved/Claude/Nettoyage/%s.log" % (nom, code, time.time() - debut, nom))
    return 0


if __name__ == "__main__":
    sys.exit(main())
