"""Lance un script Python d'Unreal de Tools/personnages (TP1), sans fenêtre, et attend la fin.

  python -I Tools/personnages/lancer.py inventaire          Tools/personnages/inventaire.py
  python -I Tools/personnages/lancer.py photos --ecran      éditeur avec écran (le script quitte seul)

Même règle que Tools/ville_neuve/lancer_unreal.py (dont il est repris) :

Refuse de démarrer si un Unreal tourne déjà (une autre session peut s'en servir : on ne le ferme jamais). Le chemin du projet a une
espace : le script est lancé par une amorce posée dans le dossier temporaire (sans espace), qui l'exécute. Journal d'Unreal :
Saved/Claude/TM3/<script>.log.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MOTEUR = r"C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64"
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TP1")


# la vérification « un Unreal ou une compilation tourne » est celle de Tools/ville_neuve/lancer_unreal.py (une seule règle pour
# toutes les sessions ; elle voit aussi la compilation lancée par dotnet.exe en UE 5.8)
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
from lancer_unreal import DELAI_ECRAN_S, unreal_tourne  # noqa: E402


def erreur_du_script(journal, nom):
    """Vrai si le journal d'Unreal montre une erreur Python venue de notre script (pas celles des greffons du moteur)."""
    return any(l.startswith("LogPython: Error") or "LogPython: Error" in l for l in journal.splitlines()
               if f"{nom}.py" in l or "TP1" in l and "ERREUR" in l)


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    nom = sys.argv[1]
    ecran = "--ecran" in sys.argv
    script = os.path.join(RACINE, "Tools", "personnages", nom + ".py")
    if not os.path.exists(script):
        raise SystemExit(f"script absent : {script}")
    deja = unreal_tourne()
    if deja:
        print(f"Attention : Unreal ou une compilation tourne déjà ({', '.join(deja)}) ; on ne le ferme pas, on continue (limite supprimée le 12/11).")
    os.makedirs(SORTIE, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="tp1_")
    amorce = os.path.join(temp, "amorce.py")
    with open(amorce, "w", encoding="utf-8") as f:
        f.write("import sys\nsys.dont_write_bytecode = True\n"
                f"sys.path.insert(0, r\"{os.path.dirname(script)}\")\n"
                f"exec(compile(open(r\"{script}\", encoding=\"utf-8\").read(), r\"{script}\", \"exec\"))\n")
    journal = os.path.join(temp, nom + ".log")
    projet = os.path.join(RACINE, "HotPoint.uproject")
    commun = ["-unattended", "-nosplash", "-nopause", "-NoSound", f"-abslog={journal}"]
    if ecran:
        # TP1_CARTE : la carte où l'éditeur s'ouvre (au lieu de la grande carte de démarrage, encore en chargement quand le script
        # en demande une autre : plantage « UpdateLevelStreaming » du 06/11)
        carte = [os.environ["TP1_CARTE"]] if os.environ.get("TP1_CARTE") else []
        # l'éditeur ne dessine plus ses vues quand sa fenêtre n'a pas le focus (« Use Less CPU when in Background ») : les photos
        # ne se font pas si quelqu'un se sert de l'ordinateur pendant ce temps (06/11 au soir) ; on coupe ce réglage pour ce lancement
        # (Engine/Source/Editor/UnrealEd/Private/EditorEngine.cpp l.1803-1815, 5.8)
        fond = "-ini:EditorSettings:[/Script/UnrealEd.EditorPerformanceSettings]:bThrottleCPUWhenNotForeground=False"
        ligne = [os.path.join(MOTEUR, "UnrealEditor.exe"), projet] + carte + [f"-ExecCmds=py {amorce}", "-windowed", "-ResX=1600", "-ResY=900",
                 "-dpcvars=r.Shadow.Virtual.Enable=0", fond] + commun
    else:
        ligne = [os.path.join(MOTEUR, "UnrealEditor-Cmd.exe"), projet, f"-ExecutePythonScript={amorce}", "-nullrhi"] + commun
    debut = time.time()
    try:
        r = subprocess.run(ligne, timeout=DELAI_ECRAN_S if ecran else None)
        code = r.returncode
    except subprocess.TimeoutExpired:
        code = "délai dépassé"
    duree = time.time() - debut
    texte = ""
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, nom + ".log"))
        texte = open(journal, encoding="utf-8", errors="replace").read()
    shutil.rmtree(temp, ignore_errors=True)
    echec = erreur_du_script(texte, nom) or code == "délai dépassé"
    print(f"{nom} : code {code} en {duree:.0f} s ; journal Saved/Claude/TP1/{nom}.log" + (" ; ÉCHEC du script" if echec else ""))
    return 1 if echec else 0


if __name__ == "__main__":
    sys.exit(main())
