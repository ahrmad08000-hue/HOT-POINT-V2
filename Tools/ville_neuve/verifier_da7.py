"""Audit des prises DA7, avec coordonnées, réglages effectifs et taille native.
python -I Tools/ville_neuve/verifier_da7.py origine facade niveaux
"""
from pathlib import Path
import math
import re
import struct
import sys
import json

BASE = Path(__file__).resolve().parents[2] / "Saved/Claude/DA7"


def controle(lot, base=BASE, serie="DA7"):
    dossier = base / lot
    trajet = json.loads((dossier / "parcours.json").read_text())
    journal = (dossier / "visite.log").read_text(encoding="utf-8", errors="replace")
    assert 'DA7 Budget vidéo dépassé' not in journal, "Dépassement du budget vidéo dans " + lot
    assert 'ressource absente, façade initiale conservée' not in journal, "Pièce de façade absente"
    if lot in ('niveaux', 'etalon'):
        assert 'Fournil DA7 : 7 lampes et 1 sol ajustés' in journal
    if lot.startswith(('reunion','controle')):
        assert 'Fournil DA7 : 7 lampes ajustées' in journal
        assert 'poses, 17 séries sans collision' in journal
    if lot.startswith(('service', 'garniture')):
        attendues = {f'soir_q{q}_{vue}' for q in (0, 3) for vue in ('salle', 'vendeur', 'comptoir')}
        assert len(trajet) == len(attendues) and {v[0] for v in trajet} == attendues, lot
        for nom in attendues:
            assert f'DA7 service {nom} SKM_Civil_14' in journal, nom
    if lot.startswith(('ville_', 'silhouettes')):
        ville = lot.startswith('ville_')
        assert len(trajet) == len({v[0] for v in trajet}) == (26 if ville else 8), lot
        for q in ((0,3) if ville else range(4)):
            for sujet in ('vide', 'joueur'):
                nom = f'visibilite_q{q}_{sujet}'
                assert nom in {v[0] for v in trajet}
                distance = re.search(fr'DA7 cible {nom} distance_cm=([\d.]+) .*modele=BP_BaseCharacter', journal)
                assert distance and abs(float(distance[1])-6000) < 1, nom
    if lot.startswith('clients'):
        assert [v[0] for v in trajet] == ['jour_q3_salle', 'jour_q3_service', 'jour_q0_salle', 'jour_q3_rue_10m']
        assert re.search(r'DA7 attente clients [\d.]+ s \[\(', journal), "Aucun civil observé"
        for nom in ('jour_q3_salle', 'jour_q3_service'):
            assert 'DA7 présence ' + nom + ' [(' in journal, "Civil déjà parti à la prise " + nom
    if lot.startswith('finitions'):
        attendues = {f'{heure}_q{q}_{vue}' for heure in ('soir', 'nuit_pluie')
                     for q in range(4) for vue in ('rue_10m', 'salle')}
        attendues.update(('jour_q0_etal', 'jour_q3_etal'))
        assert len(trajet) == len(attendues) and {v[0] for v in trajet} == attendues, lot
        assert '190 poses, 18 séries sans collision' in journal
        assert 'Fournil DA7 : 7 lampes ajustées' in journal
        assert re.search(r'DA7 finitions : 1 sol, [1-9]\d* chênes',journal)
    if lot.startswith('controle'):
        assert '187 poses, 17 séries sans collision' in journal
        for code in ('12','14','11','17'):
            assert re.search(fr'DA7 aperçu local essai_q3_{code} \S+ SKM_Civil_{code} ',journal), code
    debuts = list(re.finditer(re.escape(serie) + r" (\w+) camera=.*?x: (.*?), y: (.*?), z: (.*?)}.*?pitch: (.*?), yaw: (.*?), roll: .*?fov=(\S+)", journal))
    assert len(trajet) == len(debuts), (lot, len(debuts), len(trajet))
    rapport = {}
    for i, (nom, x, y, z, tangage, lacet, _) in enumerate(trajet):
        prise = debuts[i]
        assert nom == prise[1]
        erreur = math.dist(tuple(float(prise[k]) for k in (2, 3, 4)), (100*x,100*y,100*z))
        assert erreur <= 1, (nom, erreur)
        assert abs(tangage-float(prise[5])) < .01 and abs(math.remainder(lacet-float(prise[6]),360)) < .01
        assert abs(float(prise[7])-90) < .01
        with (dossier / (nom+'00000.png')).open('rb') as f:
            assert struct.unpack('>II', f.read(24)[16:24]) == (3440,1440)
        section = journal[prise.end():debuts[i+1].start() if i+1<len(debuts) else len(journal)]
        valeurs = dict(re.findall(r'\]((?:sg|r|foliage|grass)\.[\w.]+) = "([^"]+)"',section))
        q = re.search('_q([0-3])_',nom)
        niveau = int(q[1]) if q else 3
        for cle, valeur in {'sg.GlobalIlluminationQuality':niveau,'sg.ReflectionQuality':niveau,
                            'r.Lumen.DiffuseIndirect.Allow':int(niveau>=1),'r.Lumen.Reflections.Allow':int(niveau>=2),
                            'r.Shadow.Virtual.Enable':0,'r.Lumen.TraceMeshSDFs':0,'r.AntiAliasingMethod':4}.items():
            assert float(valeurs[cle]) == valeur, (nom, cle, valeurs[cle], valeur)
        if q or lot == 'etalon' or serie == 'DA12':
            assert float(valeurs['r.ScreenPercentage']) == 100
            assert float(valeurs['sg.TextureQuality']) == niveau
            assert float(valeurs['sg.ShadowQuality']) == niveau
            assert 0 < float(valeurs['r.Streaming.PoolSize']) <= (768,1280,1600,2000)[niveau]
            for cle in ('r.ViewDistanceScale','r.LightMaxDrawDistanceScale','foliage.DensityScale'):
                assert float(valeurs[cle]) == 1, (nom,cle,valeurs[cle])
        rapport[nom] = dict(ecart_cm=erreur, variables=valeurs)
    (dossier / "audit.json").write_text(json.dumps(rapport,indent=2))
    print(lot, len(rapport), "prises, erreur maximale en cm", max(v['ecart_cm'] for v in rapport.values()))


if __name__ == '__main__':
    for nom_lot in sys.argv[1:]:
        controle(nom_lot)
