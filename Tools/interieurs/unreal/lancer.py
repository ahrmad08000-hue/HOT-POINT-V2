"""Lance un script de `Tools/interieurs/unreal/` dans l'éditeur AVEC écran, avec les garde-fous de la session carte
(`Tools/ville_neuve/lancer_unreal.py` : refuse si un Unreal ou une compilation tourne ; amorce dans le dossier temporaire, le
chemin du projet ayant une espace ; délai de 30 min). Même méthode que l'outil de la session banque.

  python -I Tools/interieurs/unreal/lancer.py lire_packs

Journal d'Unreal : Saved/Claude/TM3i/unreal/<script>.log.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(os.path.dirname(ICI)))
sys.path.insert(0, os.path.join(RACINE, "Tools", "ville_neuve"))
sys.dont_write_bytecode = True
import lancer_unreal as L  # noqa: E402

SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3i", "unreal")


def main(nom):
    script = os.path.join(ICI, nom + ".py")
    deja = L.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal ou une compilation tourne déjà ({', '.join(deja)}) : on attend")
    os.makedirs(SORTIE, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="tm3i_")
    amorce = os.path.join(temp, "amorce.py")
    with open(amorce, "w", encoding="utf-8") as f:
        f.write("import sys\nsys.dont_write_bytecode = True\n"
                f"exec(compile(open(r\"{script}\", encoding=\"utf-8\").read(), r\"{script}\", \"exec\"))\n")
    journal = os.path.join(temp, nom + ".log")
    ligne = [os.path.join(L.MOTEUR, "UnrealEditor.exe"), os.path.join(RACINE, "HotPoint.uproject"), f"-ExecCmds=py {amorce}",
             "-windowed", "-ResX=1600", "-ResY=900", "-dpcvars=r.Shadow.Virtual.Enable=0",
             "-ini:EditorSettings:[/Script/UnrealEd.EditorPerformanceSettings]:bThrottleCPUWhenNotForeground=False",
             "-unattended", "-nosplash", "-nopause", "-NoSound", f"-abslog={journal}"]
    debut = time.time()
    try:
        code = subprocess.run(ligne, timeout=L.DELAI_ECRAN_S).returncode
    except subprocess.TimeoutExpired:
        code = "délai dépassé"
    texte = ""
    if os.path.exists(journal):
        shutil.copy(journal, os.path.join(SORTIE, nom + ".log"))
        texte = open(journal, encoding="utf-8", errors="replace").read()
    shutil.rmtree(temp, ignore_errors=True)
    erreurs = [l for l in texte.splitlines() if "LogPython: Error" in l or "TM3i: ERREUR" in l]
    print(f"{nom} : code {code} en {time.time() - debut:.0f} s ; {len(erreurs)} erreur(s) Python ; journal "
          f"Saved/Claude/TM3i/unreal/{nom}.log")
    for l in erreurs[:15]:
        print("  ", l[:300])
    return 1 if erreurs or code == "délai dépassé" else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else "lire_packs"))
