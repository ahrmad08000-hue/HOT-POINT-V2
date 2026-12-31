"""Écarts de luma des mêmes régions. Aucune conversion en cadence ni en luminance HDR."""
import json
from pathlib import Path
import subprocess
import sys

BASE = Path(__file__).resolve().parents[2] / "Saved/Claude/DA7"


def mesurer(dossier):
    mesures = {}
    for image in sorted(dossier.glob('*_q?_*.png')):
        if not any(v in image.stem for v in ('_salle', '_rue_10m')):
            continue
        # Enlever le ciel et les étages. Isole aussi la chaussée hors du passage des phares.
        vue = 'salle' if 'salle' in image.stem else 'rue'
        rects = {'salle': (20, 45, 296, 93), 'rue': (6, 57, 327, 84), 'chaussee': (60, 127, 123, 16)}
        rgb = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', str(image), '-vf',
                                       'scale=344:144:flags=area', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-'])
        for cle in (['rue', 'chaussee'] if vue == 'rue' else ['salle']):
            x,y,w,h = rects[cle]
            indices = [3*(j*344+i) for j in range(y,y+h) for i in range(x,x+w)]
            valeurs = sorted(.2126*rgb[k]+.7152*rgb[k+1]+.0722*rgb[k+2] for k in indices)
            mesures.setdefault(image.stem.split('_q')[0]+'_'+cle, {})[image.stem.split('_q')[1][0]] = [
                round(sum(valeurs)/len(valeurs),1), round(valeurs[len(valeurs)//2],1)]
    for nom, ligne in mesures.items():
        print(nom, ligne)
    (dossier/'luma.json').write_text(json.dumps(mesures, indent=2))


if __name__ == '__main__':
    mesurer(BASE / sys.argv[1])
