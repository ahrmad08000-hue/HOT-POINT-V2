export TM3_VERSIONS='{"nuit": ["HotPoint.Meteo SOLEIL 0","HotPoint.Heure 23"], "aube": ["HotPoint.Heure 7"], "couchant": ["HotPoint.Heure 20"], "pluie": ["HotPoint.Heure 16","HotPoint.Meteo PLUIE 0"]}'
TM3_HEURE=18.5 timeout 400 python -I Tools/ville_neuve/photos_jeu.py 36,43 2>&1 | tail -1
"/c/Users/Ahramd/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe" -c "
from PIL import Image
o=Image.new('RGB',(1600,1800))
for r,v in enumerate(('nuit','aube','couchant','pluie')):
  for c,n in enumerate(('36_kit_rue_depart','43_avenue_arc')): o.paste(Image.open(f'Saved/Claude/TM3/photos_jeu/{n}_{v}.png').convert('RGB').resize((800,450)),(c*800,r*450))
o.save('Saved/Claude/T10/heures.jpg')"
