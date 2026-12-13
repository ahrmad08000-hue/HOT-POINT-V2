# S12 ambiances : lance importer_unreal.py dans l'éditeur sans écran (Unreal fermé ; à son tour de la file FILE-UNREAL.md).
#   python -I Tools/ambiances/lancer_import.py
# Même méthode que Tools/ville_neuve/lancer_unreal.py (amorce dans le dossier temporaire : le chemin du projet a une espace) ;
# journal : Saved/Claude/S12/import.log.
import os
import shutil
import subprocess
import sys
import tempfile
import time

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.normpath(os.path.join(ICI, "..", ".."))
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
import lancer_unreal  # noqa: E402

MOTEUR = r"C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64"


def main():
    deja = lancer_unreal.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal ou une compilation tourne déjà ({', '.join(deja)}) : on attend")
    script = os.path.join(ICI, "importer_unreal.py")
    temp = tempfile.mkdtemp(prefix="s12_")
    amorce = os.path.join(temp, "amorce.py")
    with open(amorce, "w", encoding="utf-8") as f:
        f.write("import sys\nsys.dont_write_bytecode = True\n"
                f"exec(compile(open(r\"{script}\", encoding=\"utf-8\").read(), r\"{script}\", \"exec\"))\n")
    journal = os.path.join(temp, "import.log")
    ligne = [os.path.join(MOTEUR, "UnrealEditor-Cmd.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             f"-ExecutePythonScript={amorce}", "-nullrhi", "-unattended", "-nosplash", "-nopause", "-NoSound", f"-abslog={journal}"]
    debut = time.time()
    code = subprocess.run(ligne).returncode
    sortie = os.path.join(RACINE, "Saved", "Claude", "S12")
    os.makedirs(sortie, exist_ok=True)
    texte = ""
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(sortie, "import.log"))
        texte = open(journal, encoding="utf-8", errors="replace").read()
    shutil.rmtree(temp, ignore_errors=True)
    resume = [l for l in texte.splitlines() if "S12" in l]
    print("\n".join(resume[-12:]))
    echec = any("S12 ERREUR" in l or "LogPython: Error" in l for l in texte.splitlines())
    print(f"import : code {code} en {time.time() - debut:.0f} s ; journal Saved/Claude/S12/import.log" + (" ; ÉCHEC" if echec else ""))
    return 1 if echec else 0


if __name__ == "__main__":
    sys.exit(main())
