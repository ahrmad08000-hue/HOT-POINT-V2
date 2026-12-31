"""Prises muettes du Fournil et de la rue avec les entrées de jeu DA4.
python -I Tools/ville_neuve/parcours_da7.py marche_avant
Les prises sont à pas fixe pour comparer des images. Ne pas en déduire une cadence réelle.
"""
from pathlib import Path
import subprocess
import sys
import tempfile
sys.path.insert(0, str(Path(__file__).parent))
import parcours_da4
import lancer_unreal as ue
import fournil as F
import photos_jeu as J


def main():
    racine = Path(ue.RACINE)
    dossier = racine / "Saved/Claude/DA7" / sys.argv[1]
    dossier.mkdir(parents=True)
    depart, cible = F.monde(-4.48, -3.86), F.monde(-.77, 1.9)
    angle = J.vise(depart+(0,), cible+(0,))[2]
    jeu = parcours_da4.JEU.replace('pose(-146.48,10.32,-167.5)', f'pose({depart[0]},{depart[1]},{angle})')
    jeu = jeu.replace('03_cafe', '03_fournil').replace('1.45, "W lacher"', '2.1, "W lacher"')
    # Les cinq plans d'origine restent inchangés. Pour la comparaison, refaire
    # l'entrée à pied à chaque niveau, en pluie de nuit, avant de prendre la voiture.
    if "--niveaux" in sys.argv:
        ajout = """
def entree(n):
    cmd("HotPoint.MenusPack.Reglage QualiteGenerale " + str(n))
    cmd("HotPoint.MenusPack.Reglage ModeTSR 0")
    cmd("HotPoint.Heure 23")
    cmd("HotPoint.Meteo PLUIE 0")
    pose(POINT)
def demarrer(n):
    cmd("sg.GlobalIlluminationQuality")
    cmd("r.ScreenPercentage")
    prise("q"+str(n)+"_seuil")
def retablir():
    cmd("HotPoint.MenusPack.Reglage QualiteGenerale 3")
    cmd("HotPoint.MenusPack.Reglage ModeTSR 0")
    cmd("HotPoint.Heure 14")
    cmd("HotPoint.Meteo SOLEIL 0")
avant_auto = next(i for i, (_, f) in enumerate(plan) if f == preparer)
suite = []
for n in range(4):
    suite.extend([(.4,lambda n=n: entree(n)),(3.2,lambda n=n: demarrer(n)),(.2,"W tenir"),
                  (2.1,"W lacher"),(.65,lambda: prise(None))])
suite.extend([(.25,retablir),(2.5,lambda: None)])
plan[avant_auto:avant_auto]=suite
""".replace("POINT", f"{depart[0]},{depart[1]},{angle}")
        jeu = jeu.replace("def tic(_dt):", ajout + "\ndef tic(_dt):")
    if "--soir" in sys.argv:
        # Prolonger la marche de 1,1 s pour faire passer aussi la caméra d'épaule.
        jeu = jeu.replace('2.1, "W lacher"', '3.2, "W lacher"').replace('2.1,"W lacher"', '3.2,"W lacher"')
        jeu = jeu.replace('                a = pc.get_controlled_pawn()', '''                a = pc.get_controlled_pawn()
                if nom.endswith("_seuil") or nom == "03_fournil":
                    u.log_warning(f"DA7 vue {nom} {etat['image']} {pc.player_camera_manager.get_camera_location()}")''')
        # Soleil tourné en DA5, face au boulevard au départ à 18 h 30.
        jeu = jeu.replace("def preparer():", 'def preparer():\n    cmd("HotPoint.Heure 18.5")')
    if "--porte" in sys.argv:
        # Conserver le départ à pied et la prise du Fournil, sans le trajet en voiture.
        if "--niveaux" in sys.argv:
            raise ValueError("Choisir --porte ou --niveaux")
        # Comme sur le trajet entier, l'heure ne change qu'une fois au volant.
        if parcours_da4.JEU.count('(.5, lambda: pose(-146.48,10.32,-167.5))') != 1:
            raise ValueError("Départ DA4 à vérifier")
        debut = jeu.index("(.5, lambda: pose(", jeu.index("plan = ["))
        fin = jeu.index("(.4, preparer)", debut)
        jeu = jeu[:jeu.index("(3, lambda: prise(")] + jeu[debut:fin] + jeu[jeu.index('(.5, lambda: cmd("quit"))', fin):]
    jeu = jeu.replace('@DOSSIER@', dossier.as_posix())
    compile(jeu, "trajet.py", "exec")
    with tempfile.TemporaryDirectory(prefix='da7_film_') as tmp:
        script = Path(tmp) / 'trajet.py'
        script.write_text(jeu, encoding='utf8')
        subprocess.run([str(Path(ue.MOTEUR) / "UnrealEditor.exe"), str(racine / "HotPoint.uproject"),
                        "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS",
                        "-game", "-UseFixedTimeStep", "-FPS=24", "-ProfilPersonnage=essai_da4", "-windowed",
                        "-RenderOffScreen", "-ResX=1920", "-ResY=1080", "-nosplash", "-NoSound", "-unattended",
                        f"-GameUserSettingsINI={dossier}/Film.ini", "-asyncstaticmeshcompilation=0",
                        f"-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages,t.MaxFPS 24,r.VSync 0,py {script}",
                        f"-abslog={dossier}/parcours.log"], check=True, timeout=600)
    with (dossier/'liste.txt').open('w',encoding='utf8') as liste:
        for i in ([3] if "--porte" in sys.argv else range(1,6)):
            frames = sorted(dossier.glob(f'0{i}_*.png'))
            assert len(frames) > 45, i
            for frame in frames:
                print(f"file '{frame.name}'",file=liste)
    subprocess.run(['ffmpeg','-loglevel','error','-f','concat','-safe','1','-r','24','-i','liste.txt',
                    '-an','-c:v','libx264','-threads','6','-pix_fmt','yuv420p','-preset','veryfast','-crf','16',
                    '-movflags','+faststart','parcours.mp4'],cwd=dossier,check=True)
    if "--niveaux" in sys.argv:
        sources = []
        for n in range(4):
            images = sorted(dossier.glob(f'q{n}_seuil_*.png'))
            assert len(images) >= 68, (n, len(images))
            sources.extend(['-framerate', '24', '-start_number', '1', '-i', f'q{n}_seuil_%04d00000.png'])
        filtres = ''.join(f'[{i}:v]scale=960:540[a{i}];' for i in range(4))
        filtres += '[a0][a1][a2][a3]xstack=inputs=4:layout=0_0|960_0|0_540|960_540:shortest=1'
        subprocess.run(['ffmpeg','-loglevel','error',*sources,'-filter_complex',filtres,
                        '-an','-c:v','libx264','-threads','6','-pix_fmt','yuv420p','-preset','veryfast','-crf','16',
                        '-movflags','+faststart','seuil.mp4'],cwd=dossier,check=True)


if __name__ == '__main__':
    main()
