# Progression : ce qu'on porte, niveaux 1 à 100, compétences (proposition du 07/11)

> Proposition du QG, **à valider par le créateur**. Rien n'est codé. Tous les chiffres sont des **hypothèses** à régler à l'essai (`Data/`). Chaque carrière (bandit, police) a **son propre niveau et ses propres compétences**, sans échange (`GAME_DESIGN.md` §16, « Deux carrières séparées »). Écarts petits : les compétences donnent des **options**, pas de la puissance.

## 1. Résumé

- **Ce qu'on porte** : **6 emplacements au départ** (décision du créateur, 07/11), jusqu'à 12 par le niveau et 14 avec une compétence ; armes, gilet, munitions et argent à part (§2).
- **Niveaux** : 1 à 100, par carrière. Il faut environ **480 heures de bon jeu** pour le niveau 100 dans une carrière (3,8 millions d'XP). Le dernier niveau demande 333 fois l'XP du premier (§3).
- **Compétences** : **24 par carrière, 48 en tout**, en 3 branches de 8. 1 point par niveau (99 points), mais il en faudrait 204 pour tout prendre : on ne peut avoir que la moitié (§5).

## 2. Ce qu'on porte (décision du créateur, 07/11 : six emplacements au départ, améliorables)

Le détail (piles, départ, à terre) est dans `Relais-cachettes-carte.md` §2. Résumé :

- **6 emplacements au départ**, une pile d'un même objet par emplacement (pansements ×5, autoinjecteurs ×3, plaques ×3, doses ×2, fumigènes ×2, le reste ×1).
- **Ne comptent pas** : les 2 armes, le gilet porté, la réserve de munitions (90 / 200), l'argent (billets, sans plafond), l'objet lourd à deux mains.
- Plus de poches séparées, plus de ceinture de soins : tout passe par les emplacements.

### Ce qui grandit avec le niveau (les deux carrières)

| Niveau | 1 | 10 | 20 | 30 | 45 | 60 | 80 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Emplacements | **6** | 7 | 8 | 9 | 10 | 11 | **12** |

La compétence **Dos solide** (bandit) en ajoute 2 : 14 au plus. La police suit la même table (ses outils d'armoire prennent des emplacements).

### Au départ

| | Bandit | Police |
| --- | --- | --- |
| Armes | couteau, pistolet | couteau, pistolet |
| Munitions | 36 | police IA : illimitées ; humain : armoire |
| Gilet | aucun (s'achète à la Planque) | gilet de service neuf, +100 |
| Emplacements remplis | crochets niveau 1, 2 pansements (2 sur 6) | 3 pansements + choix à l'armoire |
| Argent | celui du dernier coup déposé | — |

## 3. Niveaux 1 à 100

**Formule** : XP pour passer du niveau n au suivant = **300 + 65 × (n − 1)^1,6**, arrondi à 10. Elle a été calculée par script (voir « Vérification » plus bas) pour que chaque niveau coûte de plus en plus cher sans jamais être un mur d'un coup.

| Niveau | XP pour y arriver | XP total | Heures de bon jeu (cumul) | Durée de ce niveau |
| --- | --- | --- | --- | --- |
| 2 | 300 | 300 | 0,2 | 11 min |
| 5 | 680 | 1 840 | 1,0 | 21 min |
| 10 | 2 110 | 9 200 | 4,3 | 53 min |
| 20 | 6 930 | 54 940 | 19,5 | 2 h |
| 30 | 13 740 | 160 210 | 46 | 3 h |
| 40 | 22 210 | 342 910 | 83 | 4 h |
| 50 | 32 130 | 618 440 | 129 | 5 h |
| 60 | 43 390 | 1 000 640 | 184 | 6 h |
| 75 | 62 560 | 1 801 590 | 281 | 7 h |
| 90 | 84 260 | 2 910 600 | 395 | 8 h |
| 100 | 100 040 | **3 839 160** | **480** | 8,8 h |

- Le niveau 50 arrive à 129 h, soit 27 % du temps total : **les 50 derniers niveaux prennent 73 % du temps**.
- **Vérification** : tableau calculé par script, avec l'hypothèse « XP par heure de bon jeu = 1 500 + 100 × niveau » (1 600 au début, 11 500 au niveau 100, car les gros coups rapportent plus). C'est **l'hypothèse la plus fragile** : si l'XP réelle par heure est le double, le niveau 100 arrive à 240 h ; la mesure se fait à l'essai (ARRÊT J2).

### D'où vient l'XP

| | Bandit | Police |
| --- | --- | --- |
| Base | **1 XP par $ mis à l'abri** (pas à la prise : un butin perdu ne rapporte rien) | **400 XP** par arrestation menottée et livrée, + 100 par palier du bandit |
| Bonus | ×1,5 pour un coup **sans aucune alerte** ; évasion : +150 / +300 / +600 si la piste est perdue aux paliers 2 / 3 / 4 | Butin repris : 0,5 XP par $ ; poursuite gagnée (60 s ou plus) : +300 |
| Entraide | relever un allié : +40 | relever un collègue : +40 ; témoin interrogé : +30 |
| Jamais | **aucun XP pour avoir tiré sur un policier ou un bandit** ni l'avoir mis à terre | idem : pas de prime à la gâchette |

- **Contre l'élevage** : le même lieu fouillé une 2e fois dans l'heure donne la moitié d'XP (comme *Payday 2*, où l'XP baisse quand on refait le même braquage).
- **Bonus de retour** (option) : la première heure de jeu de la journée donne ×1,5, jusqu'à 3 000 XP. Sans obligation : pas de « corvée quotidienne ».

### Niveau de déblocage des lieux

Décision du créateur (07/11) : la **banque** est un très gros coup, **à partir du niveau 20**. Je range les autres lieux autour, dans l'ordre de leur ancienne échelle de 1 à 10 :

| Lieux | Niveau | Heures de bon jeu |
| --- | --- | --- |
| Maison, supérette | 1 | 0 |
| Pharmacie, station-service, restaurant rapide, bar, bar-tabac | 3 | 0,4 |
| Armurerie, hypermarché, entrepôts, garage | 6 | 1,5 |
| Bijouterie | 10 | 4 |
| Concession, villa du collectionneur | 13 | 8 |
| Porte-conteneurs, relais radio | 16 | 12 |
| Fourgon blindé | 18 | 15,5 |
| **Banque** | **20** | **19,5** |
| Yacht du milliardaire | 22 | 24 |
| Salle des scellés du commissariat | 25 | 31 |
| Banque internationale | 30 | 46 |

- Après le niveau 30, plus aucun lieu de la ville actuelle ne s'ouvre. Les **chantiers** de la carte (`Relais-cachettes-carte.md` §6) ouvrent de nouvelles zones aux niveaux 40, 55, 70 et 85 (hypothèse) : sinon les niveaux 31 à 100 sont de la corvée.
- Une banque au bout de 20 h : un bandit y arrive après quelques soirées, pas après quelques minutes. À mesurer à l'ARRÊT J2.

### Récompenses de palier (en plus des points de compétence)

- Tous les **5 niveaux** : une tenue ou un accessoire (bandit), un insigne inventé (police).
- Niveaux **25, 50, 75** : un titre dans le profil (F2).
- Niveau **100** : titre « Légende ». Pas de prestige pour l'instant (question §7).

## 4. Pourquoi cette courbe (repères)

- *Old School RuneScape* : le niveau 99 demande 13 034 431 XP, l'XP à gagner double environ tous les 7 niveaux, et le niveau 92 est à moitié chemin du 99 [oldschool.runescape.wiki, pages « Experience table » et « XP »]. Notre courbe est **beaucoup plus douce** (polynomiale) : notre niveau 77 est à moitié chemin en XP, le 69 en heures.
- *Arc Raiders* : niveau maximum 75, 1 point de compétence par niveau, 3 branches, 45 nœuds (15 par branche), la plupart jusqu'à 5 rangs ; on ne peut pas tout prendre ; remise à zéro contre 2 000 pièces par point [allthings.how, nerdschalk.com]. Nous reprenons la même structure.
- Le niveau maximum et la lenteur plaisent à ceux qui veulent un but long ; ils lassent ceux qui n'ont pas de récompense en route. D'où les paliers tous les 5 niveaux.

## 5. Compétences

### Règles

- **1 point par niveau** de 2 à 100 : **99 points** par carrière.
- Une compétence a **5 rangs** (la maîtrise : 1 rang). Coût des rangs : **1, 1, 2, 2, 3** (9 points pour les 5 rangs).
- **Porte** : les 3 dernières compétences normales d'une branche demandent **15 points** déjà mis dans cette branche ; la **maîtrise** demande **40 points** dans la branche et coûte 5.
- Total par carrière : 21 compétences normales × 9 + 3 maîtrises × 5 = **204 points** pour tout prendre. Avec 99 points : **49 %**. Au niveau 100, on peut avoir par exemple 2 maîtrises sur 3.
- **Remise à zéro** : la première gratuite, ensuite 300 $ propres par point dépensé (hypothèse).
- Aucune compétence ne donne la position exacte des policiers ni des bandits, ni un tir plus puissant : tout reste dans des écarts de 5 à 30 %.

### Bandit : 24 compétences

**Branche OMBRE** (discrétion et information)

| # | Compétence | Effet par rang | Porte |
| --- | --- | --- | --- |
| 1 | Profil bas | jauge de repérage des IA +6 % plus lente quand on est accroupi ou en train de ramper (max +30 %) | libre |
| 2 | Doigts de fée | crocheter −5 % de temps (6 s → 4,5 s ; jamais sous 3 s) | libre |
| 3 | Œil de lynx | voir les dispositifs d'un lieu : 5 m + 3 m par rang (20 m au rang 5) | libre |
| 4 | Fréquence | retard du scanner radio −4 s (30 s → 10 s) ; il faut l'objet | libre |
| 5 | Faux-semblants | « se faire oublier » +5 % plus rapide après un changement de tenue ou de voiture | 15 points |
| 6 | Mains propres | chaleur des actes discrets −5 % | 15 points |
| 7 | Neutralisation | couper ou brouiller un dispositif −10 % de temps ; il revient 1,5 min plus tard | 15 points |
| M | **Fantôme** (maîtrise) | après un coup sans alerte, la tenue vue par un voisin ou une caméra n'est pas transmise pendant 60 s | 40 points |

**Branche BUTIN** (portage, argent, équipe)

| # | Compétence | Effet par rang | Porte |
| --- | --- | --- | --- |
| 1 | Dos solide | rangs 3 et 5 : +1 emplacement ; autres rangs : +1 objet dans les piles de soins | libre |
| 2 | Billets discrets | plancher de chaleur de l'argent porté −6 % (`Relais-cachettes-carte.md` §1) | libre |
| 3 | Mains fortes | objet lourd : +3 points de vitesse (caisse de lingots 70 % → 85 %) | libre |
| 4 | Marchand | commission du receleur −2 points (25 à 40 % → 15 à 30 %) | libre |
| 5 | Blanchisseur | blanchiment par tranches −5 % de temps (1 min → 45 s pour 500) | 15 points |
| 6 | Flair du butin | l'objet le plus cher d'un lieu brille à 8 m + 2 m par rang | 15 points |
| 7 | Secouriste | relever un allié −0,4 s (5 s → 3 s) ; soins donnés à un allié +5 % | 15 points |
| M | **Chef de bande** (maîtrise) | alliés à moins de 15 m : crochetage −15 % de temps, +10 % d'XP sur le coup | 40 points |

**Branche CAVALE** (mobilité, survie, tir)

| # | Compétence | Effet par rang | Porte |
| --- | --- | --- | --- |
| 1 | Souffle | endurance +5 % | libre |
| 2 | Pieds légers | course +1,5 % (max +7,5 %) | libre |
| 3 | Agilité | franchir un obstacle −10 % de temps ; dégâts d'un saut de voiture −2 (10 → 0) | libre |
| 4 | Peau dure | santé maximale +3 (100 → 115) | libre |
| 5 | Second souffle | se relever seul : 30 s → −3 s (15 s) ; une fois par 30 min (règle `GAME_DESIGN.md` §16) | 15 points |
| 6 | Sixième sens | le policier hors de vue le plus proche, à 15 m + 4 m par rang (35 m au rang 5), fait une flèche tous les 5 s ; **jamais la position exacte de tous** | 15 points |
| 7 | Tireur | rechargement −5 % ; réserve de munitions légères +6 (90 → 120) | 15 points |
| M | **Sursis** (maîtrise) | une fois par 30 min (même délai que Second souffle), mis à terre : on reste debout 3 s avec 1 PV | 40 points |

### Police : 24 compétences

**Branche ENQUÊTE** (information et piste)

| # | Compétence | Effet par rang | Porte |
| --- | --- | --- | --- |
| 1 | Rapports rapides | délai des signalements −5 % | libre |
| 2 | Œil du limier | étiquette rouge visible à 50 m + 4 m ; 20 m + 2 m si la description ne correspond plus | libre |
| 3 | Zone serrée | rayon du point chaud −4 % | libre |
| 4 | Lecteur de plaques | portée 20 m + 5 m ; il faut l'objet | libre |
| 5 | Interrogatoire | interroger un témoin (E maintenu) 3 s − 0,4 s : tenue et direction exactes | 15 points |
| 6 | Pose de balise | balise collante + 30 s (3 → 5 min) ; caméra portable + 20 s | 15 points |
| 7 | Estimation du butin | voir la taille du sac porté à 30 m + 5 m | 15 points |
| M | **Profileur** (maîtrise) | une fois par 20 min, le prochain signalement arrive avec un rayon divisé par 2 | 40 points |

**Branche POURSUITE** (course, voiture, outils de route)

| # | Compétence | Effet par rang | Porte |
| --- | --- | --- | --- |
| 1 | Souffle de flic | endurance +5 % | libre |
| 2 | Sprint | course +1,5 % (max +7,5 %) | libre |
| 3 | Plaqueur | portée du plaquage 1,5 m + 0,1 m (2 m au rang 5) | libre |
| 4 | Herses et barrages | pose de la herse −0,2 s, du barrage −0,4 s ; une herse de plus au rang 5 | libre |
| 5 | Conduite de poursuite | dégâts de choc de la voiture de police −5 % | 15 points |
| 6 | Marquage | un bandit vu reste marqué pour les coéquipiers + 1 s (3 s → 8 s) | 15 points |
| 7 | Turbo de service | recharge du turbo −5 % | 15 points |
| M | **Étau** (maîtrise) | au moins 2 policiers à moins de 30 m du bandit : menottage −1 s | 40 points |

**Branche INTERVENTION** (arrestation et soutien)

| # | Compétence | Effet par rang | Porte |
| --- | --- | --- | --- |
| 1 | Menottes rapides | menotter −0,25 s (4 s → 2,75 s) | libre |
| 2 | Gilet lourd | armure du gilet +4 (100 → 120) | libre |
| 3 | Tireur | rechargement −5 % ; recul −5 % | libre |
| 4 | Secouriste | relever un collègue −0,4 s (5 s → 3 s) ; soins donnés +5 % | libre |
| 5 | Prise ferme | après un plaquage raté, le bandit est insensible au plaquage −0,5 s (5 s → 2,5 s) | 15 points |
| 6 | Corps à corps | couteau + 2 dégâts (25 → 35) | 15 points |
| 7 | Réserve | réserve de munitions légères +6 (90 → 120) | 15 points |
| M | **Chef d'équipe** (maîtrise) | coéquipiers à moins de 15 m : menottage −0,5 s, soins +10 % | 40 points |

## 6. Risques

- **Corvée** : 480 h pour le niveau 100 plaisent à certains, usent les autres. Garde-fou : des paliers tous les 5 niveaux, aucune compétence obligatoire pour jouer.
- **XP par heure inconnue** : toute la durée repose sur l'hypothèse de 1 500 + 100 × niveau XP/h. À mesurer avant de figer la formule.
- **Équilibre 10 policiers / 5 bandits** : les compétences de la police s'ajoutent à son nombre ; on garde les écarts à 5 % par rang et on teste (`GAME_DESIGN.md` §14).
- **Complexité** : 48 compétences, c'est beaucoup à coder. Proposition : au prototype aucune compétence ; version 1 : les 4 premières de chaque branche, puis le reste par vagues.
- **Accroupi, ramper, grimper** (décidés le 07/11) : plusieurs compétences et dispositifs en dépendent ; ils demandent une tâche de déplacement (`Relais-cachettes-carte.md` §5).

## 7. À décider

1. La courbe (480 h pour le niveau 100) ou plus courte (par exemple 250 h) ?
2. Un prestige au niveau 100 (recommencer avec un insigne) ou seulement un titre ?
3. Les niveaux des lieux (§3) : la banque au 20 est décidée, le reste est proposé.
4. Les 48 compétences telles quelles, ou en retirer ?
5. Le bonus de retour (×1,5 la première heure de la journée).
