"""Lance un script Python d'Unreal sur le projet, sans fenêtre (fiche TM3, « Git et partage de l'éditeur »), et attend la fin.

  python -I Tools/ville_neuve/lancer_unreal.py construire        Tools/ville_neuve/construire.py (TM3b)
  python -I Tools/ville_neuve/lancer_unreal.py verifier          Tools/ville_neuve/verifier.py
  python -I Tools/ville_neuve/lancer_unreal.py photos --ecran    Tools/ville_neuve/photos.py, éditeur avec écran (le script quitte seul)

Prévient si un Unreal tourne déjà, sans refuser (limite supprimée le 12/11 ; on ne ferme jamais celui d'une autre session). Le chemin du projet a une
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
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3")


GENANTS = ("unrealeditor", "unrealbuildtool", "livecodingconsole")   # un Unreal ou une compilation (de la session conduite)
DELAI_ECRAN_S = 1800


def genants(lignes):
    """Les programmes de `lignes` (« nom<tab>ligne de commande », une par programme) qui interdisent de lancer Unreal maintenant.

    En UE 5.8, Build.bat lance la compilation par « dotnet ...\\UnrealBuildTool\\UnrealBuildTool.dll » (Engine/Build/BatchFiles/
    Build.bat l.48 et 79) : le programme s'appelle dotnet.exe ; seule sa ligne de commande dit que c'est une compilation (06/11 :
    sans ça, un Unreal s'ouvrait au milieu de la compilation de la session personnages et bloquait l'édition de liens)."""
    trouves = []
    for l in lignes:
        nom, _, commande = l.strip().partition("\t")
        if nom.lower().startswith(GENANTS):
            trouves.append(nom)
        elif nom.lower() == "dotnet.exe" and "unrealbuildtool" in commande.lower():
            trouves.append("dotnet.exe (UnrealBuildTool)")
    return trouves


LISTE_PROGRAMMES = "Get-CimInstance Win32_Process | ForEach-Object { $_.Name + \"`t\" + $_.CommandLine }"


def unreal_tourne():
    r = subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-Command", LISTE_PROGRAMMES],
                       capture_output=True, text=True, errors="replace")
    lignes = r.stdout.splitlines()
    if not any(l.strip() for l in lignes):   # PowerShell en échec : les noms seuls, par tasklist (comme avant le 06/11)
        t = subprocess.run(["tasklist", "/FO", "CSV", "/NH"], capture_output=True, text=True, errors="replace")
        lignes = [l.split(",")[0].strip('"') for l in t.stdout.splitlines()]
    return genants(lignes)


def erreur_du_script(journal, nom):
    """Vrai si le journal d'Unreal montre une erreur Python venue de notre script (pas celles des greffons du moteur)."""
    return any(l.startswith("LogPython: Error") or "LogPython: Error" in l for l in journal.splitlines()
               if f"{nom}.py" in l or "TM3" in l and "ERREUR" in l)


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    nom = sys.argv[1]
    ecran = "--ecran" in sys.argv
    script = os.path.join(RACINE, "Tools", "ville_neuve", nom + ".py")
    if not os.path.exists(script):
        raise SystemExit(f"script absent : {script}")
    deja = unreal_tourne()
    if deja:
        print(f"Attention : Unreal ou une compilation tourne déjà ({', '.join(deja)}) ; on ne le ferme pas, on continue (limite supprimée le 12/11).")
    os.makedirs(SORTIE, exist_ok=True)
    temp = tempfile.mkdtemp(prefix="tm3_")
    amorce = os.path.join(temp, "amorce.py")
    with open(amorce, "w", encoding="utf-8") as f:
        f.write("import sys\nsys.dont_write_bytecode = True\n"
                f"sys.path.insert(0, r\"{os.path.dirname(script)}\")\n"
                f"exec(compile(open(r\"{script}\", encoding=\"utf-8\").read(), r\"{script}\", \"exec\"))\n")
    journal = os.path.join(temp, nom + ".log")
    projet = os.path.join(RACINE, "HotPoint.uproject")
    commun = ["-unattended", "-nosplash", "-nopause", "-NoSound", f"-abslog={journal}"]
    if ecran:
        # 06/11 : l'éditeur coupe le rendu de ses vues quand sa fenêtre n'a pas le focus (EditorEngine.cpp l.1803-1815,
        # bThrottleCPUWhenNotForeground) : sans ce réglage, les photos sont vides si le créateur utilise l'ordinateur.
        ligne = [os.path.join(MOTEUR, "UnrealEditor.exe"), projet, f"-ExecCmds=py {amorce}", "-windowed", "-ResX=1600", "-ResY=900",
                 "-dpcvars=r.Shadow.Virtual.Enable=0",
                 "-ini:EditorSettings:[/Script/UnrealEd.EditorPerformanceSettings]:bThrottleCPUWhenNotForeground=False"] + commun
    else:
        # La recompilation des graphes de matériaux nécessite un moteur de rendu en 5.9.
        rendu = ["-AllowCommandletRendering", "-RenderOffScreen"] if "--rendu" in sys.argv else ["-nullrhi"]
        ligne = [os.path.join(MOTEUR, "UnrealEditor-Cmd.exe"), projet, f"-ExecutePythonScript={amorce}"] + rendu + commun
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
    print(f"{nom} : code {code} en {duree:.0f} s ; journal Saved/Claude/TM3/{nom}.log" + (" ; ÉCHEC du script" if echec else ""))
    return 1 if echec else 0


if __name__ == "__main__":
    sys.exit(main())
