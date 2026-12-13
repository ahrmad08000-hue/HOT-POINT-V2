# Objets du jeu : liste proposée (07/11)

> **Validé par le créateur le 07/11 et écrit dans `GAME_DESIGN.md` §4 et §6 : l'armure (gilet de police neuf +100, gilet récupéré +50, plaques), les soins et la pharmacie.** Tout le reste de cette liste est une proposition à valider par le créateur. Rien n'est codé. Chiffres = hypothèses à tester. Cohérent avec `GAME_DESIGN.md` : 2 armes portées au plus (§6), pas de sang, objets illégaux (§8), contenu (§13). « Armure » = barre qui absorbe les dégâts avant la santé (100 PV), sans régénération.

## 1. Soins

| Objet | Pour | Effet | Où | Vente ($) |
| --- | --- | --- | --- | --- |
| Pansement | tous | +15 PV, 2 s | maisons, pharmacie, coffre de voiture de police | 10 |
| Autoinjecteur de soin | tous | +35 PV, 3 s, interrompu si touché | pharmacie, armoire de police, Planque | 40 |
| Trousse de soins | tous | +60 PV, 8 s, immobile | pharmacie, commissariat | 80 |
| Dose de relevage | tous | relève un allié à terre en 2 s au lieu de 5 s (usage unique) | pharmacie, armoire de police | 60 |
| Boisson tonique | tous | endurance pleine, course +15 % pendant 10 s, puis 5 s de souffle court | supérettes, bars | 15 |

## 2. Protection

| Objet | Pour | Effet | Où | Vente ($) |
| --- | --- | --- | --- | --- |
| Gilet civil, niveaux 1 / 2 / 3 | bandit | armure +30 / +50 / +70 | atelier de la Planque (argent propre) | 100 / 200 / 350 |
| Gilet de service neuf | police | armure +100 | armoire du Commissariat, gratuit au départ et à la réapparition | — |
| Gilet de police récupéré | bandit | armure +50 (usé). Marqué « police » : objet illégal tant qu'il n'est pas repeint à la Planque | pris sur un policier mis à terre (E maintenu 4 s) ; le policier en reçoit un neuf à sa réapparition | 150 |
| Plaque renforcée | tous | **amélioration permanente du gilet** : +10 d'armure par plaque, 5 plaques au plus | atelier de la Planque ; armoire (grade) | 120 |
| Plaque de rechange | tous | +25 d'armure en 3 s (usage unique) | atelier, armoire, armurerie | 50 |

- Un gilet porté fait perdre 5 % de vitesse au niveau 3 et au-delà (hypothèse).
- Arrêté, un bandit garde le gilet acheté et ses plaques renforcées (kit de carrière) ; il perd le gilet de police et les plaques de rechange qu'il porte (saisis, §8). La police ne perd rien. (Correction du 07/11 : saisir aussi le gilet acheté ferait perdre l'argent mis dans les plaques.)
- Temps pour mettre à terre au pistolet (12 dégâts, 3 tirs/s) : 100 PV ≈ 2,8 s ; avec +50 ≈ 4,2 s ; police à 200 ≈ 5,6 s. À régler à l'essai (baisser à +30 / +60 si c'est trop long).

## 3. Armes et munitions (déjà au §6) et outils de tir

Couteau, pistolet, mitraillette, mitrailleuse ; boîtes de munitions légères et lourdes.

| Objet | Pour | Effet | Où | Vente ($) |
| --- | --- | --- | --- | --- |
| Fumigène | bandit | nuage 6 s : coupe la vue, la jauge de repérage ne monte pas | armurerie, entrepôt | 40 |
| Leurre sonore | bandit | posé, fait un faux coup de feu 10 s plus tard : faux signalement à 60 m | armurerie, entrepôt | 70 |

## 4. Effraction et transport

| Objet | Pour | Effet | Où | Vente ($) |
| --- | --- | --- | --- | --- |
| Crochets, niveaux 1 / 2 / 3 | bandit | crocheter en 5 / 4 / 3 s au lieu de 6 | casse auto, Planque | 30 / 60 / 100 |
| Pied-de-biche | bandit | forcer en 1,5 s au lieu de 2 | entrepôt, casse auto | 30 |
| Brouilleur | bandit | neutralise un dispositif de lieu pendant 60 s (usage unique) | entrepôt, Planque | 120 |
| Badge d'accès | bandit | ouvre la porte réservée d'une banque ; reste 10 min | pris sur un civil ou un gérant | 200 |
| Charge de démolition | bandit | ouvre un coffre, bruyante (remplace le gilet d'explosifs du §16) | armurerie, entrepôt | 150 |
| Diable | bandit | porter une caisse lourde à 90 % de la marche au lieu de 70 % | entrepôt, port | 80 |

## 5. Information

| Objet | Pour | Effet | Où | Vente ($) |
| --- | --- | --- | --- | --- |
| Scanner radio | bandit | lit les appels radio de la police avec 30 s de retard | bars, armurerie | 90 |
| Jumelles | tous | zoom ; montrent les dispositifs d'un lieu à 60 m | armoire, magasins | 60 |
| Plan du lieu | tous | liste les dispositifs d'un lieu. **Se vend au receleur ou se remet à la police contre une prime** | bureau d'un gérant, Tuyau | 250 |
| Lecteur de plaques | police | dit si une voiture à 20 m correspond à la description | armoire, grade lieutenant | — |
| Balise collante | police | posée sur une voiture : source « traceur » (20 m, toutes les 20 s) pendant 3 min ; le bandit voit l'icône | armoire | — |
| Caméra portable | police | posée 2 min : source « caméra » (10 m) ; détectable | armoire, grade capitaine | — |
| Brouilleur de traceur | bandit | coupe un traceur de voiture ou de sac 60 s | casse auto | 100 |

## 6. Véhicules

| Objet | Pour | Effet | Où | Vente ($) |
| --- | --- | --- | --- | --- |
| Bombe de peinture | bandit | repeint la voiture en 10 s : la description ne correspond plus (jauge IA ×2 plus lente) | garage, Planque | 40 |
| Trousse d'atelier | tous | répare 30 % de la vie d'une voiture en 6 s | garage, coffre | 60 |
| Démarreur universel | bandit | voler une voiture en 1 s au lieu de 2 (l'alarme reste) | casse auto | 90 |
| Herse, barrage | police | voir `GAME_DESIGN.md` §6 (version 1) | armoire | — |

## 7. Objets de valeur (vente au receleur, voir §16)

Billets (l'argent n'est pas un objet), téléphone 60, montre 150, mallette 400, bijoux, lingot 500, caisse de 4 lingots 2 000, tableau 1 200, carton d'électronique 600.

## 8. Pièges de lieux (pas des objets portés)

| Piège | Effet |
| --- | --- |
| Sac à encre (banques) | la tenue du bandit est signalée 5 min ; se nettoie à la Planque |

## 9. Objets originaux (idées à juger)

1. **Leurre sonore** : le bandit fabrique un faux signalement, ce qui détourne la police.
2. **Bombe de peinture** : il change la description de sa voiture.
3. **Plan du lieu** : le même objet se vend aux bandits ou se rend à la police. Dilemme de trahison.
4. **Balise collante** et **caméra portable** : la police fabrique ses propres sources de signalement.
5. **Sac à encre** : la banque marque le bandit par sa tenue.

## 10. La pharmacie : le lieu de soins à construire (décision du créateur, 07/11)

**Pourquoi** : les soins doivent se trouver quelque part, et un bandit blessé doit avoir un endroit où aller, avec un risque. La police se soigne gratuitement à l'armoire du commissariat. Les bandits ont la pharmacie (la meilleure source), les maisons (pansements) et l'atelier de la Planque (argent propre).

**Chiffres proposés** (hypothèses, à l'essai) :

| Réglage | Valeur |
| --- | --- |
| Nombre | 3 : centre, cité, résidentiel (les sessions carte et ville neuve choisissent les positions) |
| Risque, niveau | Moyen ; niveau 2 en version 1 |
| Petit lieu | crocheté : aucune alarme ; forcé : alarme tout de suite |
| Dispositifs | 3 : caméra tournante (coupable au coffret), pharmacien-témoin (appelle la police s'il voit un délit ; menaçable pour avoir la clé de la réserve), détecteur de mouvement dans la réserve fermée (voir `Dispositifs-de-surveillance.md`) |
| Horaires | 9 h - 20 h |
| Stock refait | 15 min (`restock_s` = 900) |
| Points de fouille | 3 : caisse, rayon, réserve |

**Lignes proposées pour `Data/Butin.csv`** (à ajouter par T06a ou la session commerces ; la catégorie `SOIN` est nouvelle) :

| Point | Objet | Quantité | Chance |
| --- | --- | --- | --- |
| Caisse | argent | 100-200 $ | 100 % |
| Rayon (ouverte ou fermée) | pansement | 2-4 | 100 % |
| Rayon | autoinjecteur | 1-2 | 70 % |
| Réserve (fermée seulement) | autoinjecteur | 1-2 | 50 % |
| Réserve | trousse de soins | 1 | 60 % |
| Réserve | dose de relevage | 1 | 40 % |

- Les soins vont dans les **six emplacements** du sac (une pile par type) ; les prendre ne rend pas recherché, le cambriolage, si.
- Contenu : aucune drogue, aucun médicament réel, boîtes sans marque, croix de pharmacie générique (`GAME_DESIGN.md` §13).

**À construire, et par qui** :

1. **Le bâtiment** (façade, vitrine, rideau, enseigne) : session **ville neuve** (TM3) ; ajouter 3 lignes `PHARMACIE` à `Data/VilleNeuve/LieuxPlan.csv`.
2. **L'intérieur** (comptoir, rayons, réserve, point de fouille) : TM3i-4 (version 1).
3. **Le pharmacien et ses horaires** : session **commerces** (T06c).
4. **Les lignes de données** (`Lieux.csv`, `Butin.csv`, `Dispositifs.csv`) : T06a (Ibrahim).

**Risques** : les policiers peuvent camper les 3 pharmacies, qui deviennent des pièges prévisibles (d'où les autres sources de soins) ; un bandit peut les vider en boucle (d'où 15 min) ; les soins vendus au receleur rapportent peu (10 à 80), sans danger.

