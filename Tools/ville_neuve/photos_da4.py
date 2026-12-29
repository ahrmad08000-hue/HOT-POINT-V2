"""Captures DA4. python -I Tools/ville_neuve/photos_da4.py avant (ou apres)."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import photos_jeu as pj

RACINE = Path(pj.RACINE)
CLES = ("91_halles_avenue", "94_halles_carrefour", "96_halles_marche_pignon",
        "82_marche_dedans", "85_echoppe", "86_echoppe_dedans")


def lancer(script, dossier):
    with tempfile.TemporaryDirectory(prefix="da4_") as tmp:
        chemin = Path(tmp) / "visite.py"
        chemin.write_text(script, encoding="utf-8")
        subprocess.run([str(Path(pj.lancer_unreal.MOTEUR) / "UnrealEditor.exe"), str(RACINE / "HotPoint.uproject"),
                        "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode",
                        "-game", "-ProfilPersonnage=essai_visuel", "-windowed", "-RenderOffScreen", "-ResX=3440",
                        "-ResY=1440", "-nosplash", "-NoSound", "-unattended", "-asyncstaticmeshcompilation=0",
                        "-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0,r.Streaming.PoolSize=3000",
                        f"-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages,t.MaxFPS 40,r.VSync 0,r.ScreenPercentage 100,py {chemin}",
                        f"-abslog={dossier}/visite.log"], check=True, timeout=600)


def main():
    dossier = RACINE / "Saved" / "Claude" / "DA4" / sys.argv[1]
    dossier.mkdir(exist_ok=True, parents=True)
    if any(dossier.glob("*.png")):
        raise SystemExit("Choisir un nouveau dossier de captures.")
    vues = {n: (p, t, l) for n, p, t, l in pj.vues(pj.P.Plan())}
    liste = []
    for h, ciel, selection in [(14, "SOLEIL", CLES), (23, "SOLEIL", CLES[:3] + CLES[4:5]),
                                (23, "PLUIE", CLES[:3] + CLES[4:5]), (16, "PLUIE", CLES[:2])]:
        for nom in selection:
            p, t, l = vues[nom]
            liste.append((f"{h}_{ciel}_{nom}", *p, t, l, [f"HotPoint.Heure {h}", f"HotPoint.Meteo {ciel} 0"]))
    (dossier / "parcours.json").write_text(json.dumps(liste, indent=2))
    script = pj.SCRIPT % dict(vues=liste, dossier=dossier.as_posix(), heure=14, meteo="SOLEIL", depart=20, pose=5)
    lancer(script.replace("HighResShot 1920x1080", "Shot"), dossier)
    for nom, *_ in liste:
        assert len(list(dossier.glob(nom + "*.png"))) == 1, nom


if __name__ == "__main__":
    main()
