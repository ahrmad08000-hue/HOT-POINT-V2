"""TM7. Refaire les points sonores après régénération de Reperes_VilleNeuve.csv.
Depuis la racine, python -B Tools/ville_neuve/ambiance_vitrines.py [--ecrire]
Le plan provient de poser_vitrines.py. Ne touche à aucun repère étranger à TM7.
"""
import argparse
import csv
import json
import math
from pathlib import Path
from implantation_vitrines import decalage

PREFIXE = 'TM7_'
REPERES = Path('Data/VilleNeuve/Reperes_VilleNeuve.csv')
PLAN = Path('Saved/Claude/TM7/plan.json')


def cafes(vitrines):
    # Le café de la colline, puis un échantillon de vitrines éloignées.
    # Le gestionnaire sonore ajoute 1,50 m au-dessus du sol du repère.
    points = []
    for t in sorted(vitrines, key=lambda a: math.dist(a[:2],(-5076,-41272))):
        x,y = decalage(t,122.6*t[4],19)
        if all(math.hypot(x-u,y-v) >= 9000 for u,v,_,_ in points):
            points.append((x,y,t[2]-60.7,t[3]))
    return points


def lignes(plan):
    resultat = [f'{PREFIXE}CAFE_{i:03d},VITRINE_CAFE,{x/100:.2f},{y/100:.2f},{z/100:.2f},{angle:.1f},Clients du café'
            for i,(x,y,z,angle) in enumerate(cafes(plan['Cafe']),1)]
    # Les anciennes sources du stade et de l'église ont disparu du plan.
    # Les portes des bars et du snack sont connues, ainsi que l'axe de la basilique.
    with REPERES.open(encoding='utf-8-sig') as f:
        b, = (r for r in csv.DictReader(f) if r['Name']=='BASILIQUE')
    # 26/12 (TG1F) : les cloches de la cathédrale : 27 m devant le centre, entre les deux clochers, 37 m au-dessus du sol
    a = math.radians(float(b['lacet_deg']))
    resultat.append(f"{PREFIXE}CLOCHER,CLOCHER,{float(b['x_m'])+math.cos(a)*27:.1f},{float(b['y_m'])+math.sin(a)*27:.1f},{float(b['z_m'])+37:.2f},{b['lacet_deg']},Cloches de la cathédrale")
    with REPERES.with_name('Batiments_VilleNeuve.csv').open(encoding='utf-8-sig') as f:
        for r in csv.DictReader(f):
            if r['usage'] not in ('BAR','SNACK'):
                continue
            typ = 'BAR_MATCH' if r['usage']=='BAR' else 'SNACK_PLAGE'
            resultat.append(f"{PREFIXE}{r['Name']},{typ},{r['porte_x_m']},{r['porte_y_m']},{r['z_m']},{r['porte_lacet_deg']},Seuil du commerce")
    return resultat


def main():
    args = argparse.ArgumentParser()
    args.add_argument('--ecrire',action='store_true')
    opt = args.parse_args()
    anciens = REPERES.read_text(encoding='utf-8').splitlines()
    attendus = lignes(json.loads(PLAN.read_text()))
    if not any('VITRINE_CAFE' in s for s in attendus):
        raise ValueError('Plan sans café')
    contenu = [s for s in anciens if not s.startswith(('TM7_CAFE_', 'TM7_CLOCHER,', 'TM7_BAT_'))] + attendus
    if anciens != contenu:
        if not opt.ecrire:
            raise ValueError('Points sonores à recalculer avec --ecrire')
        REPERES.write_bytes(('\n'.join(contenu)+'\n').encode())
    print(len(attendus),'repères sonores TM7')


if __name__ == '__main__':
    main()
