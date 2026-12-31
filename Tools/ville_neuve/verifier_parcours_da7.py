"""Vérifier le passage physique et celui de la caméra dans le parcours --niveaux --soir."""
from pathlib import Path
import math
import re
import sys
import subprocess
sys.path.insert(0, str(Path(__file__).parent))
import fournil as F


def verifier(dossier):
    journal = (dossier/'parcours.log').read_text(encoding='utf-8', errors='replace')
    assert "DA7 Budget vidéo dépassé" not in journal
    assert "DA4 acces 108/108" in journal and journal.count("acces True") >= 2
    assert re.findall(r'\]sg.GlobalIlluminationQuality = "(\d)"', journal)[-4:] == list("0123")
    texte = []
    for plan in ["03_fournil", *(f"q{i}_seuil" for i in range(4))]:
        for sujet in ["DA4", "DA7 vue"]:
            prises = re.findall(sujet + ' ' + plan + r' (\d+) .*?{x: (.*?), y: (.*?), z: (.*?)}', journal)
            assert len(prises) >= 8, (plan, sujet, len(prises))
            points = [F.en_salle(*F.local(float(x)*.01, float(y)*.01)) for i,x,y,z in prises]
            assert points[0][1] < -4 and points[-1][1] > 0, (plan, sujet, points)
            texte.append(f"{plan} {'joueur' if sujet=='DA4' else 'caméra'} · {points[0][1]:.2f} m à {points[-1][1]:.2f} m du seuil, positif dans la salle")
    for plan in ('04_aller', '05_retour'):
        poses = re.findall(r'DA4 '+plan+r' \d+ .*?{x: (.*?), y: (.*?), z: .*?}', journal)
        distance = math.dist(*[tuple(map(float,p)) for p in (poses[0],poses[-1])]) / 100
        assert distance > 10, plan
        texte.append(f"{plan} · déplacement entre les deux relevés extrêmes {distance:.1f} m")
    for film, images in [('parcours', len((dossier/'liste.txt').read_text().splitlines())),
                          ('seuil', min(len(list(dossier.glob(f'q{i}_seuil_*.png'))) for i in range(4)))]:
        reel = subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries',
                                         'stream=nb_frames','-of','csv=p=0',dossier/(film+'.mp4')])
        assert int(reel) == images
        texte.append(f"{film} · {images} images à pas fixe, {images/24:.2f} s")
    rapport = '\n'.join(texte)
    print(rapport)
    (dossier/'passages.txt').write_text(rapport, encoding='utf-8-sig')


if __name__ == '__main__':
    verifier(Path(__file__).resolve().parents[2] / "Saved/Claude/DA7" / sys.argv[1])
