#!/usr/bin/env python3
"""POINT CHAUD - script de rareté (proposition, T101+).

Lit les tables d'objets, donne à chaque objet une rareté, calibre les chances
de trouvaille par lieu pour que l'argent gagné ne monte pas, puis vérifie par
simulation.

Usage (depuis la racine du depot, le dossier de sortie doit exister) :
  python -I -B Tools/economie/rarete.py Data/Catalogue,Data,Tools/economie Saved/rarete

Entrées  : Objets.csv, Chiffres.csv (Data/Catalogue), Boutique.csv,
           SacObjets.csv, Butin.csv (Data), PrixNeufs.csv (doc 20),
           Descriptions.txt
Sorties  : Rarete.csv (un objet par ligne), Tirage.csv (chances par lieu),
           catalogue.md
"""
import collections
import csv
import os
import random
import re
import sys

DOSSIERS, OUT = sys.argv[1].split(','), sys.argv[2].rstrip('/\\') + '/'

# ---------------------------------------------------------------- réglages
RARETES = ('Commun', 'Peu commun', 'Rare', 'Très rare', 'Légendaire')
SEUILS_BUTIN = (60, 200, 600, 1500)        # valeur de revente
SEUILS_BOUTIQUE = (100, 500, 2000, 10000)  # prix d'achat
# chances de chaque rareté pour un objet de valeur, selon le niveau du lieu
CHANCES = {1: (70, 25, 5, 0, 0), 2: (45, 38, 14, 3, 0),
           3: (25, 35, 27, 11, 2), 4: (15, 28, 32, 19, 6)}
# lieu : (niveau, points de fouille, budget de valeur par visite, ajouté au butin actuel)
LIEUX = {
    'SUPERETTE': (1, 3, 20), 'BOULANGERIE': (1, 2, 15), 'BAR': (1, 2, 15),
    'TABAC': (1, 2, 0), 'SNACK': (1, 2, 10), 'MARCHE': (1, 4, 60), 'GARE': (1, 3, 100),
    'MAISON': (2, 3, 40), 'PHARMACIE': (2, 2, 0), 'BOUTIQUE': (2, 2, 80),
    'ARMURERIE': (3, 4, 100), 'ENTREPOT': (3, 5, 400), 'TOUR_BUREAUX': (3, 4, 250),
    'BIJOUTERIE': (3, 4, 100), 'VILLA': (3, 6, 400),
    'BANQUE': (4, 6, None), 'CATHEDRALE': (4, 9, None),
    'BANQUE_INTERNATIONALE': (4, 8, 600), 'MUSEE': (4, 5, 500),
}
CHANCE_UTILE = 0.45          # chance d'un objet utile à chaque point fouillé
CHANCE_PITIE = 4             # après 4 objets de valeur sans Rare : Rare assuré
MAX_PAR_PARTIE = {'Légendaire': 1, 'Très rare': 4}
PRIX_MAX_TROUVABLE = 200     # au-dessus : seulement en boutique

OU_BUTIN = {
    'TABLEAU_PETIT': 'MUSEE VILLA', 'TABLEAU_GRAND': 'MUSEE VILLA',
    'SCULPTURE': 'MUSEE VILLA CATHEDRALE', 'VASE_ANCIEN': 'MUSEE VILLA MAISON CATHEDRALE',
    'COLLIER_DIAMANT': 'BIJOUTERIE VILLA TOUR_BUREAUX BANQUE',
    'BAGUE_ORNEE': 'BIJOUTERIE VILLA MAISON', 'COLLIER_PERLES': 'BIJOUTERIE VILLA MAISON',
    'STYLO_OR': 'BIJOUTERIE TOUR_BUREAUX MAISON',
    'TABLETTE': 'BOUTIQUE TOUR_BUREAUX MAISON SUPERETTE GARE',
    'CONSOLE_JEUX': 'BOUTIQUE MAISON VILLA', 'DISQUE_DUR': 'BOUTIQUE TOUR_BUREAUX',
    'CLE_USB_CRYPTEE': 'TOUR_BUREAUX BANQUE BANQUE_INTERNATIONALE',
    'ENVELOPPE_BANQUE': 'BANQUE BANQUE_INTERNATIONALE TOUR_BUREAUX',
    'CONTRAT': 'BANQUE BANQUE_INTERNATIONALE TOUR_BUREAUX',
    'REGISTRE': 'BANQUE TOUR_BUREAUX CATHEDRALE',
    'PILE_LINGOTS': 'BANQUE BANQUE_INTERNATIONALE',
    'LINGOT': 'BANQUE BANQUE_INTERNATIONALE CATHEDRALE',
    'MONTRE_COLLECTION': 'VILLA BANQUE_INTERNATIONALE',
    'PLAQUE_ARCHIVE': 'VILLA MUSEE CATHEDRALE', 'TROPHEE_PLAQUE': 'VILLA MUSEE',
    'CAISSE_ARMES': 'ENTREPOT ARMURERIE', 'CAISSE_MUNITIONS': 'ENTREPOT ARMURERIE',
    'COLIS_SCELLE': 'ENTREPOT', 'TROUSSE_VOLEE': 'PHARMACIE ENTREPOT',
    'CONTENEUR_PETIT': 'ENTREPOT',
    'TELEPHONE': 'MAISON BAR SNACK GARE SUPERETTE BOUTIQUE MARCHE',
    'SACOCHE': 'BAR SNACK GARE MARCHE', 'ECOUTEURS': 'MAISON GARE BOUTIQUE SNACK',
    'RADIO': 'ENTREPOT GARE', 'APPAREIL_PHOTO': 'MAISON VILLA MUSEE BOUTIQUE',
    'MALLETTE': 'TOUR_BUREAUX BANQUE GARE', 'MONTRE': 'MAISON VILLA TOUR_BUREAUX BAR',
    'ORDINATEUR': 'TOUR_BUREAUX MAISON BOUTIQUE', 'MONTRE_OR': 'VILLA BIJOUTERIE BANQUE',
    'BIJOUX': 'BIJOUTERIE BANQUE MAISON VILLA',
    'BIJOUX_PRESTIGE': 'BIJOUTERIE CATHEDRALE VILLA', 'SAC_BILLETS': 'BANQUE BANQUE_INTERNATIONALE',
    'PORTEFEUILLE': 'BAR SNACK GARE MARCHE BOULANGERIE', 'SAC_A_MAIN': 'GARE MARCHE BOULANGERIE',
    'CABAS': 'SUPERETTE MARCHE BOULANGERIE', 'SAC_ISOTHERME': 'SUPERETTE MARCHE SNACK',
    'SAC_BANANE': 'BAR GARE MARCHE', 'SAC_A_DOS': 'GARE BAR', 'CAISSE': 'ENTREPOT SUPERETTE BOULANGERIE TABAC',
}
# objets utiles sans valeur de revente (clés, badges, repas)
OU_UTILE = {
    'CLE_PORTE': ('Commun', 'MAISON VILLA BAR BOULANGERIE CATHEDRALE'),
    'CLE_COFFRE': ('Très rare', 'BANQUE BIJOUTERIE VILLA'),
    'CLE_VITRINE': ('Rare', 'BIJOUTERIE MUSEE CATHEDRALE'),
    'PASSE_PARTOUT': ('Très rare', 'TOUR_BUREAUX BANQUE_INTERNATIONALE'),
    'BADGE': ('Rare', 'BANQUE TOUR_BUREAUX BANQUE_INTERNATIONALE'),
    'BADGE_NUIT': ('Peu commun', 'TOUR_BUREAUX MUSEE'),
    'MANIFESTE': ('Rare', 'ENTREPOT'),
    'POSTIT_CODE': ('Peu commun', 'MAISON TOUR_BUREAUX BANQUE BAR CATHEDRALE'),
    'CARTE_BANCAIRE': ('Peu commun', 'BANQUE GARE BAR'),
    'CARTOUCHES': ('Commun', 'TABAC BAR'),
    'SACOCHE_OUTILS': ('Peu commun', 'ENTREPOT MAISON'),
    'NOURRITURE_PETIT': ('Commun', 'SUPERETTE BOULANGERIE SNACK BAR MARCHE MAISON'),
    'NOURRITURE_MOYEN': ('Peu commun', 'SUPERETTE SNACK MARCHE'),
}
# familles de boutique qu'on peut aussi trouver (si prix <= PRIX_MAX_TROUVABLE)
OU_FAMILLE = {
    'SOIN': 'PHARMACIE MAISON', 'MUNITION': 'ARMURERIE ENTREPOT', 'MOD': 'ARMURERIE ENTREPOT',
    'OUTIL': 'ENTREPOT BOUTIQUE MAISON', 'PIEGE': 'ENTREPOT BOUTIQUE',
    'PROTECTION': 'ARMURERIE', 'INFORMATION': 'TOUR_BUREAUX BOUTIQUE',
}
PAS_TROUVABLE = {'RADIO_POLICE', 'CARTE_VILLE', 'GILET_SERVICE', 'CLE_VOITURE'}
# objets trouvés qui ne servent qu'à être vendus (le reste a une autre utilité)
VENTE_SEULE = {'CABAS', 'CAISSE', 'SAC_ISOTHERME', 'SAC_BANANE', 'SAC_A_DOS', 'CONSOLE_JEUX',
               'COLLIER_PERLES', 'PLAQUE_ARCHIVE'}


def chemin(nom):
    return next(p for p in (os.path.join(d, nom) for d in DOSSIERS) if os.path.exists(p))


def lire(nom):
    with open(chemin(nom), encoding='utf-8-sig') as f:
        return list(csv.DictReader(f))


def rarete_de(montant, seuils):
    return RARETES[sum(montant >= s for s in seuils)]


# ---------------------------------------------------------------- objets
desc = dict(l.rstrip('\n').split('|', 1) for l in open(chemin('Descriptions.txt'), encoding='utf-8')
            if l.strip() and not l.startswith('#'))
chiffres = collections.defaultdict(dict)
for l in lire('Chiffres.csv'):
    chiffres[l['objet']][l['cle']] = l['valeur']
prix_neuf = {l['Name']: int(l['prix']) for l in lire('PrixNeufs.csv')}

objets = {}  # id -> dict
for o in lire('Objets.csv'):
    objets[o['Name']] = dict(id=o['Name'], nom=o['nom'], famille=o['famille'], prix=None,
                             monnaie='', valeur=None)


def cle_boutique(b):
    for k in (b['Name'], b['objet'], re.sub(r'_[VP]$', '', b['Name']),
              'OUTIL_' + b['objet'], 'SOIN_' + b['objet']):
        if k in objets:
            return k
    return None


for b in lire('Boutique.csv'):
    k = cle_boutique(b)
    if k is None:
        k = b['Name']
        objets[k] = dict(id=k, nom=b['nom'], famille=b['categorie'], prix=None, monnaie='', valeur=None)
    o = objets[k]
    p, m = prix_neuf[b['Name']], '$ sale' if b['monnaie'] == 'SALE' else '$'
    o.setdefault('offres', []).append((p, m, b['camp']))
    o['prix'] = p if o['prix'] is None else min(o['prix'], p)

sac = {l['Name']: l for l in lire('SacObjets.csv')}
noms_sac = {'TELEPHONE': 'Téléphone', 'SACOCHE': 'Sacoche', 'ECOUTEURS': 'Écouteurs', 'RADIO': 'Radio',
            'APPAREIL_PHOTO': 'Appareil photo', 'MALLETTE': 'Mallette', 'MONTRE': 'Montre',
            'ORDINATEUR': 'Ordinateur', 'MONTRE_OR': 'Montre en or', 'BIJOUX': 'Bijou',
            'BIJOUX_PRESTIGE': 'Parure de bijoux', 'LINGOT': "Lingot d'or", 'SAC_BILLETS': 'Sac de billets',
            'PORTEFEUILLE': 'Portefeuille', 'SAC_A_MAIN': 'Sac à main', 'CABAS': 'Cabas',
            'SAC_ISOTHERME': 'Sac isotherme', 'SAC_BANANE': 'Sac banane', 'SAC_A_DOS': 'Sac à dos',
            'CAISSE': 'Caisse', 'SACOCHE_OUTILS': 'Sacoche à outils', 'CARTE_BANCAIRE': 'Carte bancaire',
            'CARTOUCHES': 'Cartouche de cigarettes', 'NOURRITURE_PETIT': 'En-cas', 'NOURRITURE_MOYEN': 'Repas'}
for k, nom in noms_sac.items():
    s = sac[k]
    objets[k] = dict(id=k, nom=nom, famille='BUTIN', prix=None, monnaie='',
                     valeur=(int(s['valeur_min']) + int(s['valeur_max'])) // 2 or None)
for k, o in objets.items():
    if o['famille'] == 'BUTIN' and o['valeur'] is None and 'valeur' in chiffres[k]:
        o['valeur'] = int(chiffres[k]['valeur'])

# ---------------------------------------------------------------- rareté, lieux, utilité
for k, o in objets.items():
    o['lieux'] = []
    if k in OU_UTILE:
        o['rarete'], lieux = OU_UTILE[k]
        o['valeur'] = None if k.startswith('NOURRITURE') else o['valeur']
        o['lieux'] = lieux.split()
    elif k in OU_BUTIN:
        o['rarete'] = rarete_de(o['valeur'], SEUILS_BUTIN)
        o['lieux'] = OU_BUTIN[k].split()
    elif o['famille'] == 'CLE':
        o['rarete'] = (rarete_de(o['prix'], SEUILS_BOUTIQUE) if o['prix']
                       else 'Rare' if k in ('DOUBLE_CLE', 'MANDAT') else 'Commun')
    else:
        o['rarete'] = rarete_de(o['prix'], SEUILS_BOUTIQUE) if o['prix'] else 'Commun'
        lieux = OU_FAMILLE.get(o['famille'])
        if lieux and k not in PAS_TROUVABLE and o['prix'] is not None and 0 < o['prix'] <= PRIX_MAX_TROUVABLE:
            o['lieux'] = lieux.split()
    o['butin'] = k in OU_UTILE or k in OU_BUTIN
    o['utilite'] = 'vente seule' if k in VENTE_SEULE else 'sert à quelque chose'
    if o['famille'] == 'VOITURE':
        camp = 'policier' if o['offres'][0][2] == 'POLICE' else 'voleur'
        o['desc'] = f"Voiture de {camp}. Pour rouler et fuir ; son coffre garde 1 sac."
    else:
        o['desc'] = desc.get(k)
    if o['desc'] and k == 'ARME_FUSIL_PRET':
        o['nom'] = "Fusil d'assaut prêté"

# ---------------------------------------------------------------- budgets des lieux connus
valeurs = {k: o['valeur'] for k, o in objets.items() if o['valeur']}
actuel = collections.Counter()  # valeur d'objets "au hasard" par visite, butin actuel
for l in lire('Butin.csv'):
    if l['categorie'] == 'OBJET' and int(l['chance_pct']) < 100 and l['objet'] in valeurs:
        q = (int(l['quantite_min']) + int(l['quantite_max'])) / 2
        actuel[l['lieu']] += q * int(l['chance_pct']) / 100 * valeurs[l['objet']]
budgets = {n: (b if b is not None else round(actuel[n])) for n, (_, _, b) in LIEUX.items()}

pool_valeur = {n: collections.defaultdict(list) for n in LIEUX}
pool_utile = {n: [] for n in LIEUX}
for k, o in objets.items():
    for n in o['lieux']:
        if k in OU_BUTIN:
            pool_valeur[n][RARETES.index(o['rarete'])].append(k)
        else:
            # objet utile : poids selon la rareté ; les munitions du policier et du voleur comptent une fois
            pool_utile[n].append((k, (100, 40, 14, 4, 1)[RARETES.index(o['rarete'])]))


def tirer_valeur(lieu, rng, pitie, compte):
    niveau = LIEUX[lieu][0]
    pool = pool_valeur[lieu]
    t = rng.choices(range(5), weights=CHANCES[niveau])[0]
    if pitie >= CHANCE_PITIE and t < 2:
        t = 2
    # plafond par partie, puis on descend jusqu'à une rareté qui existe ici
    while t > 0 and (not pool.get(t) or compte[RARETES[t]] >= MAX_PAR_PARTIE.get(RARETES[t], 10 ** 9)):
        t -= 1
    while t < 4 and not pool.get(t):
        t += 1
    return rng.choice(pool[t]), t


def simuler(lieu, p, visites, graine):
    rng = random.Random(graine)
    points = LIEUX[lieu][1]
    total, raretes, pitie, compte = 0, collections.Counter(), 0, collections.Counter()
    for v in range(visites):
        if v % 6 == 0:            # nouvelle partie (environ 6 lieux visités)
            compte.clear()
            pitie = 0
        for _ in range(points):
            if rng.random() < p:
                k, t = tirer_valeur(lieu, rng, pitie, compte)
                total += objets[k]['valeur']
                raretes[t] += 1
                compte[RARETES[t]] += 1
                pitie = 0 if t >= 2 else pitie + 1
    return total / visites, raretes


chance = {}
for n, (niveau, points, _) in LIEUX.items():
    budget = budgets[n]
    if budget == 0 or not pool_valeur[n]:
        chance[n] = 0.0
        continue
    p = 0.2
    for tour in range(6):
        moyenne, _r = simuler(n, p, 6000, 100 + tour)
        p = min(0.9, p * budget / moyenne)
    chance[n] = p

# ---------------------------------------------------------------- vérification (graine différente)
erreurs, lignes_tirage = [], []
for n, (niveau, points, _) in LIEUX.items():
    moyenne, raretes = simuler(n, chance[n], 60000, 7) if chance[n] else (0, collections.Counter())
    n_obj = sum(raretes.values()) or 1
    lignes_tirage.append(dict(lieu=n, niveau=niveau, points=points, budget=budgets[n],
                              obtenu=round(moyenne), chance_valeur_pct=round(chance[n] * 100, 1),
                              chance_utile_pct=round(CHANCE_UTILE * 100) if pool_utile[n] else 0,
                              rare_ou_plus_pct=round(100 * (n_obj - raretes[0] - raretes[1]) / n_obj)
                              if chance[n] else 0))
    if budgets[n] and abs(moyenne - budgets[n]) > max(5, 0.07 * budgets[n]):
        erreurs.append(f"{n} : valeur obtenue {moyenne:.0f} pour un budget de {budgets[n]}")
sans_desc = [k for k, o in objets.items() if not o['desc']]
trouves = [o for o in objets.values() if o['butin']]
utiles = [o for o in trouves if o['utilite'] != 'vente seule']
part = 100 * len(utiles) / len(trouves)
if sans_desc:
    erreurs.append(f"sans description : {sans_desc}")
if part < 80:
    erreurs.append(f"objets trouvés utiles : {part:.0f} % (< 80 %)")
inconnus = [k for k in list(OU_BUTIN) + list(OU_UTILE) if k not in objets]
if inconnus:
    erreurs.append(f"identifiants inconnus : {inconnus}")
if [k for k in OU_BUTIN if k in objets and not objets[k]['valeur']]:
    erreurs.append("butin sans valeur")

# ---------------------------------------------------------------- sorties
with open(OUT + 'Rarete.csv', 'w', newline='', encoding='utf-8') as f:
    w = csv.writer(f)
    w.writerow(['Name', 'nom', 'famille', 'rarete', 'prix_achat', 'valeur_revente', 'trouvable_dans', 'utilite',
                'description'])
    for o in objets.values():
        w.writerow([o['id'], o['nom'], o['famille'], o['rarete'], '' if o['prix'] is None else o['prix'],
                    o['valeur'] or '', ' '.join(o['lieux']), o['utilite'], o['desc']])
with open(OUT + 'Tirage.csv', 'w', newline='', encoding='utf-8') as f:
    w = csv.DictWriter(f, lignes_tirage[0].keys())
    w.writeheader()
    w.writerows(lignes_tirage)

TITRES = [('BUTIN', 'Butin (objets volés)'), ('CLE', 'Clés, badges et codes'), ('MELEE', 'Mêlée'),
          ('ARME', 'Armes à feu'), ('NON_LETAL', 'Armes non létales'), ('MOD', "Accessoires d'arme"),
          ('MUNITION MUNITIONS', 'Munitions et grenades'), ('SOIN', 'Soins'),
          ('PROTECTION GILET PLAQUE', 'Protection'), ('OUTIL', 'Outils'), ('INFORMATION', 'Information'),
          ('PIEGE', 'Pièges'), ('SAC', 'Sacs'), ('TENUE', 'Tenues'), ('VEHICULE', 'Véhicules et équipement'),
          ('VOITURE', 'Voitures'), ('POLICE', 'Police'), ('DECOR', 'Décoration')]


def nombre(x):
    return f"{x:,}".replace(',', ' ')


def etiquette(o):
    bouts = [o['rarete']]
    if o.get('offres'):
        prix = []
        for p, m, _camp in sorted(o['offres']):
            t = 'gratuit' if p == 0 else f"{nombre(p)} {m}"
            if t not in prix:
                prix.append(t)
        bouts.append('achat ' + ' / '.join(prix))
    if o['valeur']:
        bouts.append(f"revente {nombre(o['valeur'])} $")
    if o['lieux']:
        bouts.append('trouvable' if o.get('offres') else 'se trouve')
    if o['butin'] and o['utilite'] == 'vente seule':
        bouts.append('**vente seule**')
    return ' · '.join(bouts)


md, vus = [], set()
for familles, titre in TITRES:
    liste = [o for o in objets.values() if o['famille'] in familles.split()]
    if not liste:
        continue
    liste.sort(key=lambda o: (RARETES.index(o['rarete']), o['valeur'] or o['prix'] or 0, o['nom']))
    md.append(f"\n### {titre} ({len(liste)})\n")
    for o in liste:
        camp = ''
        if sum(x['nom'] == o['nom'] for x in liste) > 1 and o.get('offres'):
            camp = ' (police)' if o['offres'][0][2] == 'POLICE' else ' (voleur)'
        md.append(f"- **{o['nom']}{camp}** — {etiquette(o)}  \n  {o['desc']}")
        vus.add(o['id'])
if len(vus) != len(objets):
    erreurs.append(f"objets hors catalogue : {sorted(set(objets) - vus)}")
open(OUT + 'catalogue.md', 'w', encoding='utf-8').write('\n'.join(md) + '\n')

print(f"objets : {len(objets)} ; trouvés au butin : {len(trouves)} dont utiles {len(utiles)} ({part:.0f} %)")
print('raretés :', dict(collections.Counter(o['rarete'] for o in objets.values())))
print('raretés (butin) :', dict(collections.Counter(o['rarete'] for o in trouves)))
for l in lignes_tirage:
    print(l)
print('actuel (hasard) :', dict(actuel))
print('ERREURS :', erreurs or 'aucune')
sys.exit(1 if erreurs else 0)
