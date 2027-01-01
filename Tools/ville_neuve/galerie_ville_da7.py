"""Comparaison des deux séries --ville contrôlées par verifier_da7.py. ffmpeg dans le PATH."""
import json
from pathlib import Path
from statistics import mean, median
import subprocess
import sys

BASE = Path(__file__).resolve().parents[2] / 'Saved/Claude/DA7'
LIEUX = {
    'mer':'Au large des quais', 'plage':'Plage', '48_marina':'Marina', '62_montagnes':'Montagnes',
    '42_fleuve_ponts':'Ponts sur le fleuve', '40_colline':'Colline', 'G0_gare_face':'Gare centrale',
    '70_boulevard':'Boulevard', '76_ruelle_vieille_ville':'Vieille ville', '77_rue_du_port':'Rue du port',
    'A1_cat_parvis':'Parvis', '32_banque':'Banque', 'A2_cat_nef':'Nef de la cathédrale',
    'C1_place_centre_ouest':'Place du centre', 'vide':'60 m · rue vide', 'joueur':'60 m · joueur'
}
CIEL = {'jour':'14 h · soleil', 'soir':'18 h 30 · soleil', 'pluie':'16 h · pluie',
        'nuit_pluie':'23 h · pluie', 'visibilite':'23 h · pluie', 'nuit':'23 h · ciel dégagé'}


def lire(lot, fichier):
    return json.loads((BASE / lot / fichier).read_text(encoding="utf-8"))


def plage(lot, nom, x, y, largeur, hauteur):
    commande = ['ffmpeg','-v','error','-i',str(BASE/lot/(nom+'00000.png')),
                '-vf',f'crop={largeur}:{hauteur}:{x}:{y},format=gray','-f','rawvideo','-']
    donnees = subprocess.check_output(commande)
    assert len(donnees) == largeur*hauteur
    return median(donnees)


def mesures(lot):
    valeurs = {}
    for q in (0,3):
        route = f'nuit_pluie_q{q}_70_boulevard'
        valeurs[route] = plage(lot, route, 1200, 1100, 1040, 280)
        nom = f'visibilite_q{q}_joueur'
        valeurs[nom] = [plage(lot, f'visibilite_q{q}_{sujet}', 1717,709,5,9) for sujet in ('joueur','vide')]
    return valeurs


def nuits(lot, trajet):
    """Échantillon comparable de la rue et des façades, hors haut de ciel."""
    def luminance(nom):
        pixels = subprocess.check_output(['ffmpeg','-v','error','-i',str(BASE/lot/(nom+'00000.png')),
                                          '-vf','scale=344:144:flags=area,crop=300:90:22:44,format=gray',
                                          '-f','rawvideo','-'])
        return round(mean(pixels),1), median(pixels)
    rapport = {}
    for nom,*_ in trajet:
        if nom.startswith('nuit') and '_q0_' in nom:
            bas, epique = luminance(nom), luminance(nom.replace('_q0_','_q3_'))
            rapport[nom] = dict(bas=bas, epique=epique)
            if bas[0] > epique[0]:
                print('Vérifier la clarté du niveau Bas', nom, bas, epique)
    (BASE/lot/'nuits.json').write_text(json.dumps(rapport,indent=2),encoding='utf-8')


def panneau(lot):
    if not lot:
        return ''
    assert lot.isidentifier()
    audit = lire(lot, 'audit.json')
    lignes = []
    for q, nom in enumerate(('Bas','Moyen','Élevé','Épique')):
        images = []
        gris = []
        for sujet in ('vide','joueur'):
            vue = f'visibilite_q{q}_{sujet}'
            assert vue in audit
            source = f'{lot}/{vue}00000.png'
            extrait = f'{lot}/{vue}_centre.png'
            subprocess.run(['ffmpeg','-v','error','-y','-i',str(BASE/source),'-vf','crop=276:144:1582:648',
                            '-frames:v','1',str(BASE/extrait)],check=True)
            images.append(f'<a href="{source}"><img alt="{nom} · {sujet}" src="{extrait}"></a>')
            gris.append(plage(lot, vue, 1717,709,5,9))
        print(nom, gris)
        lignes.append(f'<div><strong>{nom}</strong>{images[0]}{images[1]}</div>')
    return ('<h2>À 60 mètres sous la pluie</h2><p>23 h · Chaque colonne montre la rue vide puis le joueur. '
            'Ouvre une image pour la voir en entier. La pluie varie entre les prises.</p>'
            '<div class="quatre">' + ''.join(lignes) + '</div>')


def main(avant, apres, profils=None):
    trajet = lire(avant,'parcours.json')
    assert trajet == lire(apres,'parcours.json') and len(trajet)==26
    for lot in (avant,apres):
        assert lot.isidentifier()
        assert set(lire(lot,'audit.json')) == {v[0] for v in trajet}
        for nom,*_ in trajet:
            assert (BASE/lot/(nom+'00000.png')).is_file()
    nuits(apres, trajet)
    chiffres = [mesures(lot) for lot in (avant,apres)]
    print(chiffres)
    donnees = []
    for nom,*_ in trajet:
        temps, suite = nom.split('_q')
        q, lieu = suite.split('_',1)
        legende = CIEL[temps] + ' · ' + ('Bas' if q=='0' else 'Épique')
        note = ''
        if lieu=='mer':
            note = 'Blender · 7 557 sommets marins répartis sur trois tuiles. Du turquoise au bleu profond selon le relief du fond.'
        if nom in chiffres[0]:
            a,b = (c[nom] for c in chiffres)
            if lieu == 'joueur':
                note = (f'Au centre du torse et au même endroit dans la rue vide, les niveaux de gris passent de {a[0]:g} et {a[1]:g} à {b[0]:g} et {b[1]:g} sur 255. '
                        'Mesure sur 5 × 9 pixels, sensible aux gouttes de pluie.')
            else:
                note = f'Chaussée au premier plan · niveau de gris médian de {a:g} à {b:g} sur 255. Zone de 1 040 × 280 pixels en bas au centre.'
        donnees.append([nom, LIEUX[lieu], legende, note])
    page = Path(__file__).with_name('galerie_ville_da7.html').read_text(encoding='utf-8-sig')
    page = page.replace('<!--PROFILS-->', panneau(profils))
    (BASE/'ville.html').write_text(page.replace('DONNEES',json.dumps([avant,apres,donnees],ensure_ascii=False)),encoding='utf-8')


if __name__ == '__main__':
    main(*sys.argv[1:])
