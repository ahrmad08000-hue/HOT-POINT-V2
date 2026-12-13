"""Lance un script Python de Tools/style dans l'éditeur sans écran (comme Tools/ville_neuve/lancer_unreal.py), et attend la fin.

  python -I Tools/style/lancer.py creer_style

Règle du 12/11 : l'éditeur sans compilation est libre (3 Unreal au plus), jamais pendant une ligne « COMPILATION en cours » de
FILE-UNREAL.md. Journal : Saved/Claude/S15/<script>.log.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(ICI), "ville_neuve"))
sys.dont_write_bytecode = True
import lancer_unreal  # noqa: E402

RACINE = lancer_unreal.RACINE
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S15")
FILE = os.path.join(os.environ.get("LOCALAPPDATA", ""), "Claude-Data", "claude_pzs8sxrjxfjjc", "side-session-notes",
                    "local_3e99d668-fca9-4762-b316-31885720f50b", "FILE-UNREAL.md")


def compilation_en_cours():
    """Vrai si la file dit qu'une compilation, un import de voitures ou une reconstruction de la carte est en cours (gels du
    13/11, consigne §13 : « COMPILATION / S2 IMPORT / S9 CARTE en cours » sans « fini »), ou si UnrealBuildTool tourne.
    Seules comptent les lignes écrites depuis la dernière reprise (« REPRISE » de la session chef annule tout ce qui précède)."""
    try:
        lignes = open(FILE, encoding="utf-8").read().splitlines()
    except OSError:
        lignes = []
    reprises = [i for i, l in enumerate(lignes) if "REPRISE" in l and "(chef)" in l]
    if reprises:
        lignes = lignes[reprises[-1] + 1:]
    # règles citées entre guillemets (« COMPILATION en cours ») : ignorées. Compilation : une rangée du tableau sans « finie ».
    # Gels de S2 / S9 : le dernier « IMPORT en cours » / « CARTE en cours » doit être suivi d'un « IMPORT fini » / « CARTE finie ».
    lignes = [l for l in lignes if "« COMPILATION" not in l and "« S2 IMPORT" not in l and "« S9 CARTE" not in l]
    file = any(l.startswith("|") and "COMPILATION en cours" in l and "fini" not in l.lower() for l in lignes)
    for gel in ("IMPORT", "CARTE"):
        debut = max((i for i, l in enumerate(lignes) if f"{gel} en cours" in l and "fini" not in l.lower()), default=-1)
        fin = max((i for i, l in enumerate(lignes) if f"{gel} fini" in l), default=-1)
        file = file or debut > fin
    # compilation lancée avant que sa ligne soit écrite : UnrealBuildTool tourne sous dotnet.exe, seule sa ligne de commande
    # le dit (Tools/ville_neuve/lancer_unreal.py, genants) ; le 12/11 à 21 h 13, tasklist /V ne l'a pas vu et un jeu ouvert a
    # bloqué l'édition de liens de S16
    r = subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-Command", lancer_unreal.LISTE_PROGRAMMES],
                       capture_output=True, text=True, errors="replace")
    def compile(l):
        nom, _, cmd = l.strip().partition("	")
        nom = nom.lower()
        return nom.startswith(("unrealbuildtool", "ubacontroller")) or (nom == "dotnet.exe" and "unrealbuildtool" in cmd.lower())
    ubt = any(compile(l) for l in r.stdout.splitlines())   # le nom du programme d'abord : nos propres commandes citent le mot
    return file or ubt


def unreal_ouverts():
    """Nombre d'Unreal ouverts (règle du 12/11 : 3 au plus)."""
    t = subprocess.run(["tasklist", "/FO", "CSV", "/NH"], capture_output=True, text=True, errors="replace").stdout.lower()
    return sum(1 for l in t.splitlines() if l.startswith('"unrealeditor'))


def main():
    nom = sys.argv[1]
    script = os.path.join(ICI, nom + ".py")
    if compilation_en_cours():
        raise SystemExit("une compilation est en cours (FILE-UNREAL.md) : on attend")
    if unreal_ouverts() >= 3:
        raise SystemExit("3 Unreal déjà ouverts (règle du 12/11) : on attend")
    os.makedirs(SORTIE, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="s15_")
    amorce = os.path.join(temp, "amorce.py")
    with open(amorce, "w", encoding="utf-8") as f:
        f.write("import sys\nsys.dont_write_bytecode = True\n"
                f"exec(compile(open(r\"{script}\", encoding=\"utf-8\").read(), r\"{script}\", \"exec\"))\n")
    journal = os.path.join(temp, nom + ".log")
    ligne = [os.path.join(lancer_unreal.MOTEUR, "UnrealEditor-Cmd.exe"), os.path.join(RACINE, "HotPoint.uproject"),
             f"-ExecutePythonScript={amorce}", "-nullrhi", "-unattended", "-nosplash", "-nopause", "-NoSound",
             f"-abslog={journal}"]
    debut = time.time()
    code = subprocess.run(ligne).returncode
    texte = open(journal, encoding="utf-8", errors="replace").read() if os.path.exists(journal) else ""
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, nom + ".log"))
    shutil.rmtree(temp, ignore_errors=True)
    erreurs = [l for l in texte.splitlines() if "LogPython: Error" in l]
    print(f"{nom} : code {code} en {time.time() - debut:.0f} s ; journal Saved/Claude/S15/{nom}.log"
          + (" ; ERREURS Python :\n" + "\n".join(erreurs[:20]) if erreurs else ""))
    return 1 if erreurs else 0


if __name__ == "__main__":
    sys.exit(main())
