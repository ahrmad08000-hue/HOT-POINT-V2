"""DA5 : le Fournil pris au même angle que l'image A, dehors et dedans, puis posé à côté d'elle.
  python -I Tools/ville_neuve/comparer_fournil.py <lot> [heure]
Résultat : Saved/Claude/DA5/cote_a_cote/<lot>/ (photos, et une planche « image A | jeu » par vue). Ne modifie aucun paquet Unreal.
Profil d'essai et réglages graphiques à part : le profil du créateur n'est pas touché. Demande ffmpeg."""
import json
import math
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
sys.dont_write_bytecode = True
import fournil as F  # noqa: E402
import photos_jeu as J  # noqa: E402

RACINE = Path(J.RACINE)
CONCEPTS = RACINE / "Saved" / "Claude" / "DA5" / "concepts"
LARGEUR, HAUTEUR = 1920, 1080

# nom, image, caméra (x, d, hauteur au-dessus du sol), visée (x, d, hauteur), champ horizontal en degrés ; repère de fournil.py.
# Dedans : la caméra de l'image est juste après la porte du pan coupé, à hauteur d'homme levé, et regarde le fond.
VUES = (("dehors_1", "A_dehors", (-15.9, -7.3, 1.66), (-3.6, 1.3, 3.6), 65),
        ("dehors_2", "A_dehors", (-12.8, -10.6, 1.66), (-3.0, 1.6, 3.6), 65),
        ("dedans_1", "A_dedans", (*F.salle(-0.5, 0.7), 2.1), (*F.salle(0.1, 7.0), 1.05), 82),
        ("dedans_2", "A_dedans", (*F.salle(0.7, 1.7), 1.9), (*F.salle(-1.4, 7.5), 1.0), 90))


def monde(x, d, z):
    return (*F.monde(x, d), F.Z + z)


def main():
    lot = sys.argv[1]
    heure = float(sys.argv[2]) if len(sys.argv) > 2 else 15.5
    deja = J.lancer_unreal.unreal_tourne()
    if deja:
        raise SystemExit(f"Unreal tourne déjà ({', '.join(deja)}) : on attend qu'il soit fermé")
    sortie = RACINE / "Saved" / "Claude" / "DA5" / "cote_a_cote" / lot
    sortie.mkdir(parents=True)
    cmds = [f"HotPoint.Heure {heure}", "HotPoint.Meteo SOLEIL 0",
            "HotPoint.MenusPack.Reglage QualiteGenerale 3", "HotPoint.MenusPack.Reglage ModeTSR 0"]
    vues = [(nom,) + J.vise(monde(*de), monde(*vers)) + (cmds,) for nom, _, de, vers, _ in VUES]
    vues = [(n, p[0], p[1], p[2], t, l, c) for n, p, t, l, c in vues]
    champs = {v[0]: v[4] for v in VUES}
    script = J.SCRIPT % dict(vues=vues, dossier=sortie.as_posix(), heure=heure, meteo="SOLEIL", depart=14, pose=6.0)
    pose = "        camera.set_actor_rotation(unreal.Rotator(roll=0, pitch=tangage, yaw=lacet), True)\n"
    assert pose in script, "photos_jeu.py n'a plus de caméra à part"
    script = script.replace(pose, pose + f"        camera.get_component_by_class(unreal.CameraComponent).set_field_of_view({champs!r}[nom])\n")
    with tempfile.TemporaryDirectory(prefix="da5_") as tmp:
        chemin = Path(tmp) / "visite.py"
        chemin.write_text(script, encoding="utf-8")
        subprocess.run([str(Path(J.lancer_unreal.MOTEUR) / "UnrealEditor.exe"), str(RACINE / "HotPoint.uproject"),
                        "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode", "-game",
                        "-ProfilPersonnage=essai_visuel", "-windowed", "-RenderOffScreen", f"-ResX={LARGEUR}", f"-ResY={HAUTEUR}",
                        "-nosplash", "-NoSound", "-unattended", "-NoLoadingScreen", "-asyncstaticmeshcompilation=0",
                        f"-GameUserSettingsINI={sortie.as_posix()}/Photo.ini",
                        f"-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages,t.MaxFPS 40,r.VSync 0,py {chemin}",
                        f"-abslog={sortie.as_posix()}/jeu.log"], check=True, timeout=600)
    (sortie / "vues.json").write_text(json.dumps(vues, indent=2), encoding="utf-8")
    police = "C\\:/Windows/Fonts/arialbd.ttf"
    for nom, image, *_ in VUES:
        photo = sortie / f"{nom}.png"
        if not photo.exists():
            raise SystemExit(f"photo manquante : {nom}")
        titres = (f"drawtext=fontfile='{police}':text='IMAGE A':x=16:y=16:fontsize=34:fontcolor=white:box=1:boxcolor=black@0.6:boxborderw=10",
                  f"drawtext=fontfile='{police}':text='JEU':x=16:y=16:fontsize=34:fontcolor=white:box=1:boxcolor=black@0.6:boxborderw=10")
        filtre = (f"[0:v]scale=1280:720:force_original_aspect_ratio=increase,crop=1280:720,{titres[0]}[a];"
                  f"[1:v]scale=1280:720,{titres[1]}[b];[a]pad=iw+8:ih:0:0:white[g];[g][b]hstack")
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(CONCEPTS / f"{image}.png"), "-i", str(photo),
                        "-filter_complex", filtre, "-frames:v", "1", "-q:v", "2", str(sortie / f"planche_{nom}.jpg")], check=True)
    print(f"{len(VUES)} planches : {sortie}")


if __name__ == "__main__":
    main()
