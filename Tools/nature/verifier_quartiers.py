"""Après réouverture, comparer le relevé apres.json au plan, indépendamment de l'ordre des instances."""
import json
from collections import Counter
from pathlib import Path

dossier=Path(__file__).resolve().parents[2]/"Saved/Claude/TV5"
def groupes(nom):
    return {(c['p'],c['c']):c for c in json.loads((dossier/nom).read_text(encoding="utf-8")) if c['pos']}

def signature(t):
    return tuple(round(x,3) for x in t[:3]+[t[3]%360]+t[4:])

avant,apres=groupes("ville.json"),groupes("apres.json")
actions=json.loads((dossier/'plan.json').read_text(encoding='utf-8'))
for a in actions:
    c=avant[a['paquet'],a['comp']]
    t=c['pos'][a['index']]
    assert t==a['pose']
    if a['action']=='retirer':
        c['pos'][a['index']]=None
    else:
        t[3]+=180
assert not set(apres)-set(avant)
for k,c in avant.items():
    demande=Counter(signature(t) for t in c['pos'] if t)
    observe=Counter(signature(t) for t in apres.get(k,{}).get('pos',[]))
    assert demande==observe,(c['a'],k,(demande-observe).most_common(2),(observe-demande).most_common(2))
print('TV5 OK',len(avant),'groupes',len(actions),'actions')
