"""Pack du poste de police : copie et passages dans Unreal (fiche TASKS/T08c-commissariat.md, E18).

  python -I Tools/commissariat/lancer.py copier                    copie le pack dans Content/QAPoliceStation, sans les .tga
  python -I Tools/commissariat/lancer.py unreal verifier tailles   lance Tools/commissariat/pack_police.py sans fenêtre

Refuse si un Unreal ou une compilation tourne (même règle que Tools/ville_neuve/lancer_unreal.py : on ne ferme jamais celui
d'une autre session). Règle du créateur pour ce pack : aucun .rar, aucun fichier texte du pack lu, aucune recherche de provenance.
Journal d'Unreal : Saved/Claude/Commissariat/pack_police.log.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

sys.stdout.reconfigure(encoding="utf-8", errors="replace")   # la console Windows n'est pas en UTF-8
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
from lancer_unreal import MOTEUR, unreal_tourne   # noqa: E402

SOURCE = r"D:\Hot Point\Assette\QAPoliceStation"
CIBLE = os.path.join(RACINE, "Content", "QAPoliceStation")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "Commissariat")


def refuser_si_occupe():
    deja = unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal ou une compilation tourne déjà ({', '.join(deja)}) : on attend")


def copier():
    refuser_si_occupe()
    # robocopy : /E sous-dossiers ; /XF *.tga *.rar sans images sources ni archives ; /XC /XN /XO rien d'existant écrasé
    r = subprocess.run(["robocopy", SOURCE, CIBLE, "/E", "/XF", "*.tga", "*.rar", "/XC", "/XN", "/XO",
                        "/NFL", "/NDL", "/NJH", "/NP"], capture_output=True, text=True, errors="replace")
    print(r.stdout.strip())
    if r.returncode >= 8:                               # robocopy : 0 à 7 = réussite
        raise SystemExit(f"robocopy en échec (code {r.returncode})")
    n = sum(1 for _, _, fs in os.walk(CIBLE) for f in fs if f.lower().endswith(".uasset"))
    print(f"copier : {n} .uasset dans Content/QAPoliceStation")
    return 0 if n == 915 else 1


def unreal(commandes):
    refuser_si_occupe()
    script = os.path.join(RACINE, "Tools", "commissariat", "pack_police.py")
    os.makedirs(SORTIE, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="t08c_")
    amorce = os.path.join(temp, "amorce.py")
    with open(amorce, "w", encoding="utf-8") as f:
        f.write("import sys\nsys.dont_write_bytecode = True\n"
                f"sys.argv = ['pack_police.py'] + {commandes!r}\n"
                f"exec(compile(open(r\"{script}\", encoding=\"utf-8\").read(), r\"{script}\", \"exec\"))\n")
    journal = os.path.join(temp, "pack_police.log")
    ligne = [os.path.join(MOTEUR, "UnrealEditor-Cmd.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             f"-ExecutePythonScript={amorce}", "-nullrhi", "-unattended", "-nosplash", "-nopause", "-NoSound",
             f"-abslog={journal}"]
    debut = time.time()
    code = subprocess.run(ligne).returncode
    texte = ""
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, "pack_police.log"))
        texte = open(journal, encoding="utf-8", errors="replace").read()
    shutil.rmtree(temp, ignore_errors=True)
    for l in texte.splitlines():
        if "COMMISSARIAT" in l:
            print(l.split("COMMISSARIAT", 1)[1].strip())
    echec = "COMMISSARIAT ERREUR" in texte or any("LogPython: Error" in l and ("pack_police" in l or "amorce" in l)
                                                  for l in texte.splitlines())
    print(f"unreal {' '.join(commandes)} : code {code} en {time.time() - debut:.0f} s" + (" ; ÉCHEC" if echec else ""))
    return 1 if echec else 0


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    if sys.argv[1] == "copier":
        sys.exit(copier())
    if sys.argv[1] == "unreal":
        sys.exit(unreal(sys.argv[2:] or ["verifier"]))
    raise SystemExit(__doc__)
