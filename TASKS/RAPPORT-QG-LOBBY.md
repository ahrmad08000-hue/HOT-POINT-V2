# Rapport pour le QG : le lobby de POINT CHAUD (19/12/2026)

> **À qui** : le QG, qui écrit les règles (`GAME_DESIGN.md`).
> **Pourquoi** : le créateur veut le lobby complet (jouer en solo, duo, trio ou quatuor, s'armer, inventaire, tous les objets). Une session y travaille dès maintenant. Ce rapport dit ce qui existe, ce qui est prévu, ce qui n'est écrit nulle part, et les décisions à prendre.
> **Comment c'est vérifié** : lecture du code, des tableaux de chiffres (`Data/`) et des fiches. **[V]** = lu dans un fichier aujourd'hui. **[S]** = supposé, pas essayé. Aucun essai dans le jeu n'a été lancé pour ce rapport.
> « Lobby », « salon » et « launcher » veulent dire la même chose ici.

## En cinq lignes

1. Aujourd'hui, « JOUER » mène **directement dans la ville** : aucun lobby n'apparaît. **[V]**
2. Le calcul derrière le lobby existe déjà (argent, niveau, réserve, achat, garage : 51 articles), mais il est caché et date de l'ancien joueur. **[V]**
3. **Le plus gros manque** : avec le joueur actuel, l'arme, le gilet et les soins choisis **n'arrivent pas dans la partie**. Seule la voiture arrive. **[V]**
4. Le choix **solo, duo, trio ou quatuor n'est écrit nulle part**, ni dans les règles ni dans les tâches. **[V]**
5. Environ **15 objets** dont le jeu parle n'ont ni règle complète, ni prix.

---

## 1. Ce qui existe et marche

| Élément | État | Détail |
| --- | --- | --- |
| Écran titre (JOUER, RÉGLAGES, QUITTER) | **existe [V]** | Mène droit dans la ville |
| Écran de chargement | **existe [V]** | Étapes et conseils |
| Réglages | **existe [V]** | Menu d'un pack du créateur |
| Boutique : 51 articles avec prix, niveau, camp, monnaie | **existe [V]** | `Data/Boutique.csv`. Décidé par le serveur |
| Argent sale, argent propre, niveau et expérience par camp | **existe [V]** | Écrits par le serveur à la fin de chaque partie, relus ensuite (18/12) |
| Réserve (ce qu'on possède) | **existe en partie [V]** | Sans limite de place, sans revente |
| Plafond de valeur emportée (300 $ au niveau 1, 3 000 $ au plus) | **existe [V]** | `Data/Salon.csv` |
| Garage : 20 voitures, voiture de départ gratuite, remise en état 10 % | **existe [V]** | La voiture choisie apparaît près du joueur |
| Écran du lobby | **brouillon [V]** | Deux listes simples, ouvertes par une commande de développeur seulement |
| Écran « retour en jeu » avec choix dans la réserve | **existe [V]** | En partie |
| Bilan de fin de partie | **existe [V]** | Puis une nouvelle partie démarre : **aucun retour au lobby** |
| 12 images d'écrans du lobby | **validées 20/20** | `Docs/Style/salon_maquette_1511/images_v2/` |

### Ce qui est cassé ou coupé (constaté dans le code) [V]

- L'équipement choisi est donné à **l'ancien** joueur seulement. Le nouveau reçoit la voiture et rien d'autre.
- Le nouveau joueur ne sait tenir que **2 armes** : un pistolet et un fusil d'assaut. Les 5 autres armes à feu se vendent mais ne peuvent pas être tenues en main. *(Réglé le 19/12 au soir : les 7 armes se tiennent, fiche `T11-armes-lobby.md`.)*
- Ce qu'on rapporte d'une partie (arme, gilet, objets) **ne revient pas dans la réserve**. Seul l'argent revient.
- Aucun groupe ne se forme dans le vrai jeu : le calcul du groupe n'existe que dans les essais automatiques.
- Aucun écran ne laisse choisir son camp (voleur ou policier).

## 2. Ce qui est prévu dans une fiche, mais pas construit

Heures **estimées par les fiches**, pas mesurées. Les numéros renvoient à `TASKS/PRODUCTION-AAA/`.

| Élément | Fiche et numéro | Heures |
| --- | --- | --- |
| Départ avec l'équipement choisi | 05, n° 4 | 8 |
| Ce qu'on perd, ce qui revient dans la réserve | 05, n° 6 | 9 |
| Réserve à places limitées (100, puis 160 au niveau 30) | 05, n° 7 ; 06, n° 10 | 15 |
| Accueil du lobby | 06, n° 6 | 12 |
| Écran Équipement, avec poche sûre et « ce que tu risques » | 06, n° 9 | 12 |
| Boutique et marché noir | 06, n° 11 | 8 |
| Garage | 06, n° 12 ; 05, n° 8 | 16 |
| Receleur et blanchiment | 06, n° 22 ; 05, n° 10 et 11 | 25 |
| Radar à police | 05, n° 12 | 10 |
| Compétences | 06, n° 13, 14, 17 | voir fiche |
| Contrats du jour et prime | 06, n° 15 et 16 | 18 |
| Écrans du policier (commissariat, armoire, grades, insigne) | 06, n° 18 à 21 | voir fiche |
| Carrière, saisons, terrain d'entraînement | 06, n° 23, 26, 27 | 52 |
| Scène 3D au crépuscule avec le vrai personnage et la vraie voiture | 06, n° 5 | 16 |
| Amis et invitation dans un groupe | 08, n° 34 | 12 |
| File d'attente qui réunit les joueurs | 08, n° 27 | 24 |
| Comptes et sauvegarde en ligne, serveurs loués | 08, n° 26 et 30 | **attend un « oui » du créateur (compte, argent)** |

Total des fiches pour le lobby : environ 315 h.

## 3. Ce qui manque : écrit nulle part

1. **Le choix solo, duo, trio, quatuor.** On sait seulement « équipes de 4 au plus » et « file seul ou en équipe ».
2. **Ce que devient une équipe incomplète** : la complète-t-on avec des inconnus ou la laisse-t-on seule ?
3. **Le départ du groupe** : qui appuie sur LANCER, qui doit être « prêt », ce qui arrive si un membre part.
4. **Le retour au lobby** après le bilan, et le groupe qui reste ensemble.
5. **Quitter la file**, ou quitter une partie exprès. (La coupure est déjà réglée et codée : 30 s sur place, place gardée 120 s.)
6. **Plusieurs tenues prêtes** (« équipement 1, 2, 3 ») pour relancer vite.
7. **Le premier lancement** : ce que voit un joueur tout neuf, et ce qu'il peut faire sans argent.
8. **Les objets du tableau 4** marqués « absent ».
9. **Les accessoires d'armes** (viseur, silencieux, poignée) : des modèles existent dans un pack, aucune règle ne les nomme.
10. **Peinture et apparence** : les images montrent des couleurs de voiture, sans prix ni règle.

### Textes de règles qui se contredisent

| Où | Contradiction | Proposition |
| --- | --- | --- |
| Section 2 contre section 7 | La section 2 n'autorise hors partie que la création du personnage et une file ; la section 7 décrit un lobby complet | La section 7 gagne |
| Section 2 | Le magasin d'apparences est un lieu de la ville | Le mettre dans le lobby |
| Section 12 contre fiche 08 | « Policiers = voleurs + 2 » contre « 7 contre 7 » | 7 contre 7, places vides tenues par des policiers du jeu |
| Section 9 bis contre fiches 05 et 06 | Une vie pour le voleur (10/12) contre « 4 vies » | Une vie pour le voleur, deux pour le policier (déjà dans `Data/`) : corriger les fiches |
| Section 16 contre fiche 05 | Compteur de billets à 800 $ contre 400 $ | 400 $ |
| Image « Équipement » | « Arrêté : 90 % du butin saisi » ; la règle dit qu'il perd tout sauf la poche sûre | Suivre la règle, corriger le texte |
| Images du marché | Mitraillette 1 600 $, trousse 350 $ ; le tableau dit 300 $ et 70 $ | Le tableau gagne |
| `Data/Boutique.csv` | Crochets 1 (150 $) plus chers que crochets 2 (120 $), alors que le voleur reçoit des crochets 1 gratuits | Voir décision 9 |

## 4. Tous les objets du lobby

**Existe** = article dans la boutique ET effet trouvé dans le code. **En partie** = il manque un des deux. **Absent** = ni l'un ni l'autre. « Modèle » = un modèle 3D a été trouvé dans nos dossiers. **Aucune image d'objet du jeu n'existe** pour les écrans : elles se photographieront à partir des modèles.

### Armes (7, plus le couteau)

| Objet | Boutique : niveau et prix (voleur / policier) | État | Ce qui manque |
| --- | --- | --- | --- |
| Couteau | gratuit | **en partie** | Absent des mains du nouveau joueur |
| Pistolet | gratuit | **existe** | — |
| Pistolet lourd | niv. 3, 180 $ sale / niv. 2, 700 $ | **en partie** | Ne se tient pas en main. Modèle oui |
| Mitraillette | niv. 5, 300 $ / niv. 4, 1 400 $ | **en partie** | Idem. Modèle oui |
| Fusil à pompe | niv. 7, 450 $ / niv. 6, 1 900 $ | **en partie** | Idem. Modèle oui |
| Fusil d'assaut | niv. 10, 750 $ / niv. 9, 3 400 $ | **en partie** | Se tient en main, mais tout joueur l'a **gratuitement** au départ aujourd'hui |
| Fusil de précision | niv. 14, 1 050 $ / niv. 13, 4 800 $ | **en partie** | Ne se tient pas en main. Modèle oui |
| Mitrailleuse | niv. 18, 1 500 $ / aucune | **en partie** | Idem. Modèle oui |
| Accessoires (viseur, silencieux, laser, poignée) | — | **absent** | Règle, prix, effet. Modèles oui |

### Munitions, protection, soins

| Objet | Niveau et prix | État | Ce qui manque |
| --- | --- | --- | --- |
| Munitions légères (36) et lourdes (50) | 10 $ et 30 $ sale / 40 $ et 100 $ | **existe** | Règle du nombre de boîtes au plus |
| Gilet de service (police) | gratuit | **existe** | — |
| Gilets civils +30, +50, +70 | niv. 2, 6, 11 : 80, 200, 500 $ | **existe** | — |
| Plaque renforcée, plaque de rechange | niv. 8 : 120 $ ; niv. 4 : 30 $ | **existe** | — |
| Pansement, auto-injecteur, dose de relevage, trousse | niv. 1, 4, 6, 9 : 10, 20, 50, 70 $ | **existe** | Modèles oui |

### Grenades

| Objet | Niveau et prix | État | Ce qui manque |
| --- | --- | --- | --- |
| Fumigène (1 porté) | — | **en partie** | Le code et les chiffres existent pour l'ancien joueur. Aucun prix, aucune règle |
| Aveuglante (2 portées) | — | **en partie** | Idem ; interdite aux joueurs dans le tableau |
| Explosive (2 portées) | — | **en partie** | Idem ; interdite aux joueurs dans le tableau |

### Outils du voleur

| Objet | Niveau et prix | État | Ce qui manque |
| --- | --- | --- | --- |
| Pied-de-biche | niv. 1, 20 $ | **existe** | Modèle non trouvé |
| Crochets 1, 2, 3 | niv. 2, 7, 15 : 150, 120, 350 $ sale | **en partie** | Aucune différence d'effet trouvée dans le code entre 1, 2 et 3. Un modèle |
| Disqueuse | niv. 12, 500 $ sale | **en partie** | Aucun effet trouvé dans le code. Modèle non trouvé |
| Perceuse | — | **en partie** | Utilisée par la banque, pas vendue. Modèle non trouvé |
| Masque ou cagoule | — | **en partie** | Cité comme parade aux caméras. Ni prix, ni effet. Modèle oui |
| Bombe de peinture, brouilleur, ventouse | — | **absent** | Cités comme parades aux alarmes. Ni prix, ni effet, ni modèle |
| Radar à police | niv. 15, 2 500 $ sale | **prévu** (05, n° 12) | Règle écrite, rien de construit |
| Fausses plaques de voiture | — | **absent** | Citées section 7. Ni prix, ni effet |
| Sac plus grand | — | **absent** | Le sac a 6 places. Modèle oui (sac à dos) |
| Trousse de mécanicien | — | **absent** | Citée dans les textes en attente |
| Compteur de billets | 400 ou 800 $ | **prévu** | Prix à trancher |

### Équipement du policier

| Objet | Niveau et prix | État | Ce qui manque |
| --- | --- | --- | --- |
| Menottes | gratuit | **existe** en partie | Pas montrées au lobby |
| Herse (2 par voiture) | — | **absent** | Règle section 6. Ni code, ni article, ni modèle |
| Barrage (1 par voiture) | — | **absent** | Règle section 6. Modèles de barrières oui |
| Bouclier | — | **absent** | La fiche 06 propose de le retirer |
| Armement non mortel | — | **absent** | Écrit nulle part |

### Voitures et apparence

| Objet | État | Ce qui manque |
| --- | --- | --- |
| 10 voitures de voleur (niv. 1 à 28, 0 à 2 150 $) et 10 de police (0 à 7 600 $) | **existe** | Photos, et notes de vitesse à montrer |
| Peinture de voiture | **absent** | Règle, prix, effet |
| Tenues | **en partie** | 6 tenues dans un tableau, faites pour l'ancien joueur ; pas vendues |
| Tatouages, brassards, plaques de récompense | **prévu** (version complète) | Tout |

## 5. Décisions attendues du QG

Pour chacune, **la session avance avec la proposition** si le QG ne répond pas : rien n'est bloqué. Tous les chiffres sont des propositions à régler à l'essai.

| N° | Question | Proposition et raison |
| --- | --- | --- |
| **1** | Solo, duo, trio, quatuor : comment choisir ? | Quatre boutons : **Solo, Duo, Trio, Quatuor**. Raison : simple et connu (*Arc Raiders*, *Hunt*). |
| **2** | Équipe incomplète : on complète avec des inconnus ? | Une case **« Compléter mon équipe »**, cochée par défaut sauf en Solo. Décochée, on joue à moins. Un solo peut toujours s'allier dans la ville (règle déjà écrite). |
| **3** | Les solos contre les équipes de 4 ? | Même partie pour tous : 14 places, trop peu de joueurs pour séparer. Pour protéger le solo : les points d'entrée restent à 300 m au moins, et la file évite plus d'une équipe de 4 voleurs par partie. |
| **4** | Qui lance ? | Le chef de groupe, quand **tous sont prêts**. Changer d'équipement enlève « prêt ». Si le chef part, le plus ancien devient chef. |
| **5** | Quitter une partie exprès ? | Même règle que la coupure déjà codée (30 s sur place, place gardée 120 s), puis équipement emporté perdu, sauf la poche sûre. Sinon un malin quitte avant d'être arrêté. |
| **6** | Après la partie ? | Bilan, puis **retour au lobby avec le même groupe**. Boutons : « Rejouer avec le même équipement » (si la réserve le permet) et « Changer ». |
| **7** | Joueur ruiné ? | Le kit gratuit revient toujours : couteau, pistolet, crochets simples, 2 pansements, voiture de départ. On peut toujours rejouer. |
| **8** | Fusil d'assaut gratuit au départ ? | **Non.** Il coûte 750 $ au niveau 10. Le kit gratuit garde le seul pistolet, dès que les autres armes se tiennent en main. |
| **9** | Crochets | Crochets 1 : 30 $ propre, niveau 1. Crochets 2 : 150 $ sale. Crochets 3 : 350 $ sale. Chaque niveau ouvre des serrures plus dures. |
| **10** | Grenades | **Fumigène** : les deux camps, niveau 4, 60 $, 1 au plus (sert à fuir). **Aveuglante** : police, niveau 5, 120 $, 1 au plus (sert à arrêter vivant). **Explosive** : pas pour les joueurs, elle tue sans viser et ruine l'arrestation. |
| **11** | Masque | Cagoule gratuite au niveau 1 ; la mettre empêche les caméras de t'identifier mais te rend suspect à la vue d'un policier. |
| **12** | Parades aux alarmes | Bombe de peinture : niveau 3, 25 $, aveugle une caméra. Brouilleur : niveau 10, 300 $ sale, coupe une alarme 20 s, une fois. Ventouse : niveau 9, 150 $ sale, ouvre une vitrine sans bruit. Perceuse : niveau 8, 600 $ sale, coffres. |
| **13** | Fausses plaques | Niveau 6, 150 $ sale, une partie : la voiture n'est plus reconnue au-delà de 30 m. Un délit vu efface l'effet. |
| **14** | Sac plus grand | Niveau 10, 250 $ : 8 places au lieu de 6, mais visible de loin et course un peu plus lente. |
| **15** | Trousse de mécanicien | Niveau 5, 100 $ : répare une voiture une fois, 10 s à l'arrêt. Ne ranime pas un « moteur cassé ». |
| **16** | Herse et barrage | Dans l'onglet de la voiture de police : barrage offert dès le niveau 1, herse niveau 3, 80 $ pièce, 2 par voiture. |
| **17** | Bouclier, armement non mortel | Non pour la version 1 : les menottes sont le cœur du jeu. |
| **18** | Accessoires d'armes | Après la version 1, sans avantage payant. D'abord tenir les 7 armes en main. |
| **19** | Peinture de voiture | 6 couleurs, 50 $ propre. La couleur choisie se voit en partie, mais la police peut la signaler. |
| **20** | Nombre d'équipements prêts | 3, enregistrés par camp. |
| **21** | Monnaie, niveau maximum | Le dollar ($), niveau 30 (déjà dans les tableaux). |
| **22** | Grosse question ouverte : sortir avec le butin à tout moment, ou à heures fixes ? | Garder les heures fixes (10, 20, 30 min, puis libre après 35), déjà en place ; à juger par le créateur en jouant. |

## 6. Ordre de travail proposé

1. **Chemin complet, simple** : titre, lobby, camp, taille d'équipe, équipement, sac, voiture, LANCER, partie avec exactement ce qu'on a choisi, bilan, retour au lobby avec les gains et les pertes.
2. **Le groupe** : chef, membres, prêt, départ ensemble, une seule équipe dans la ville.
3. **Les 7 armes tenues en main** par le nouveau joueur (avec la session principale, qui tient ces fichiers).
4. **Réserve, boutique, marché noir, garage** habillés d'après les images validées.
5. **Les objets nouveaux** décidés au point 5 : masque, fumigène, aveuglante, herse, barrage, puis le reste.
6. **Receleur, blanchiment, radar**.
7. **Compétences, contrats, carrière, écrans du policier**.
8. **Scène 3D au crépuscule**.
9. **Plus tard, avec l'accord du créateur** : comptes en ligne, amis, file d'attente sur serveurs loués.

## Ce que le QG doit faire

1. Répondre aux 22 décisions : « oui » ou une autre règle.
2. Écrire dans `GAME_DESIGN.md` : la taille d'équipe et le groupe (1 à 6), et les objets (7 à 20).
3. Corriger les textes contradictoires du point 3.
