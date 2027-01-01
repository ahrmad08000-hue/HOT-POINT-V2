# POINT CHAUD — GDD maître

**01/01/2027. Ce document remplace les anciens.** Auteur : Claude (game designer). **§18 validé par Ahrmad le 01/01/2027.**
Les chiffres sont des **hypothèses à tester**. Rien de neuf ici n'est encore codé. Le détail technique reste dans GitHub (`Docs/GDD-COMPLET/`).
Ce qui n'est pas repris ici reste valable : rien n'est retiré du jeu sans ton accord.

## 1. La promesse

**Braque, fuis, trahis. Ou traque, prouve, enferme. La ville se souvient de toi.**
Police contre voleurs, à extraction, en 30 minutes.

| Pilier | Niveau visé |
|---|---|
| Tirer | nerveux et précis comme *Call of Duty* |
| Conduire | vitesse et poursuites comme *Forza Horizon* et *Need for Speed* |
| Vivre la ville | réactive et finie comme *GTA V*, sur 1,5 km², style coloré |
| Ruser | coups bas, bluff, revanche : le sel des joueurs toxiques |

## 2. Autocritique de l'ancien plan

| Problème | Ma réponse |
|---|---|
| Voleur mort = spectateur, parfois 40 min | personne n'attend plus de 90 s (§5) |
| Tir mou : 2 à 5 s pour tuer un policier | dégâts relevés (§9) |
| Arrestation = écran d'attente | prison jouable, évasion, trahison (§5) |
| La police attend les alarmes | le Dossier : elle enquête (§6) |
| SWAT et armée = la police gagne de plus en plus | les voleurs montent aussi (§8) |
| 20 mécaniques + 212 objets d'un coup | ordre en 3 vagues (§15) |
| 14 joueurs jamais tenus | V1 à 4 contre 4 avec IA, puis 7 contre 7 |

## 3. Une partie : 30 minutes, 3 actes

| Temps | Acte | Ce qui se passe |
|---|---|---|
| 0-8 | **Repérage** | petits coups, voler une voiture, observer les lieux |
| 8-20 | **Gros coups** | banque, bijouterie, musée ; yacht ou fourgon blindé annoncé |
| 20-27 | **Ville en feu** | SWAT IA, butin +25 %, cercles de bouclage |
| 27-30 | **Dernière chance** | militaires IA, une seule sortie ouverte, chaos |

Sortir reste possible à tout moment (fourgon, navette, trappe). À la fin, libre et pas sorti = butin perdu.

## 4. Les deux camps

**Voleurs** : voler, grossir leur **Mise**, sortir avec. Entre eux, tout est permis.
**Police** : arrêter, prouver, saisir. Tirer seulement sur un voleur « armé ». Une arrestation rapporte 3 fois plus qu'un mort.

**La Mise** : chaque lieu vidé sans sortir multiplie le sac (×1 → ×2). Arrêté ou mort = perdu.

## 5. Personne ne regarde

### Arrestation
1. Plaquer, menotter : 30 s sur place. Un complice peut libérer.
2. Puis le policier choisit :
   - **Envoi direct** : le voleur arrive en cellule. Prime normale.
   - **Convoi** : il le conduit lui-même. Prime ×1,5, mais le convoi peut être attaqué.
3. En cellule, le voleur **joue** (3 minutes) :
   - **S'évader** : crocheter, sans bruit, au bon moment de la ronde.
   - **Attendre ses complices** : casser le commissariat est un coup à part entière.
   - **Payer la caution** : en argent sale ; la police en garde une part.
   - **Balancer** : donner le quartier d'un complice et sortir tout de suite. Le complice apprend **qui** l'a balancé.
4. Personne ne vient : il perd son sac et revient au bout de 3 minutes, « fiché » (plus vite reconnu).

### Mort
- **Voleur** : retour en 90 s, sac perdu, dette au médecin (doublée à chaque fois). Un complice qui paie le relève en 15 s, sans dette. En attendant, il est **Guetteur** : il regarde les caméras et marque des dangers.
- **Policier** : 2 vies. Ensuite il devient le **Central** : caméras, feux rouges, barrières, renforts IA. Il donne des **zones**, jamais une position exacte.

## 6. Le Dossier (la police enquête)

Pour chaque voleur, 5 preuves séparées : **visage, tenue, voiture, arme, complices**. Icônes visibles par le voleur.
- 1 preuve : zone large. 3 : reconnu de loin. 5 : **mandat** (prime doublée).
- Effacer : masque, changer de tenue, repeindre, jeter l'arme, se séparer.
- **Coup spécial** : cambrioler le commissariat pour brûler son dossier.
- La police gagne des points en **ajoutant** des preuves, même sans arrestation.

## 7. La ville se souvient

Chaque quartier (6) a une **confiance**, remise à zéro à chaque partie.

| Le camp fait | Le quartier répond |
|---|---|
| Voleur frappe ou tire sur des civils | ils appellent 2 fois plus vite |
| Voleur jette des billets (« Robin des bois ») | ils cachent, mentent à la police, ouvrent des portes |
| Policier fait une bavure | faux renseignements, rue bloquée |
| Policier protège un civil | ils montrent où le voleur est parti |

Les joueurs « terreur » et « héros du peuple » ont chacun leur chemin.

## 8. L'escalade miroir

### Police (au mérite, dès que c'est rempli)

| Unité | Condition | Gilet | Vitesse | Pouvoirs |
|---|---|---|---|---|
| Policier | départ | 100 | 100 % | le chasseur : rapide, grimpe partout |
| SWAT | 2 arrestations à toi | 150 | 90 % | bouclier, brèche, grappin |
| Armée | 5 arrestations d'équipe + SWAT | 200 | 70 % | barrage, fumigène lourd |

### Voleurs (la réponse)

| Rang | Condition d'équipe | Gagne |
|---|---|---|
| Voleur | départ | discrétion, escalade |
| Professionnel | 2 gros coups **sortis** | brouilleur 20 s (cache les icônes) |
| Caïd | 4 gros coups sortis, ou la police a l'armée | grenade anti-blindage, gilet maison +70 |

Règles : une arrestation compte à **l'entrée en cellule** (même si le voleur s'évade ensuite), une fois par policier présent ; compté par le serveur ; changer ne rend ni vie ni santé ; l'armée jouable n'est **pas** invincible (les militaires IA le restent) ; pas de dégâts par balle en plus ; rien à acheter avec de l'argent réel.
Contres : plaquer un bouclier par derrière le fait tomber ; l'armée est lente, bruyante, et lâche des plaques à terre.

## 9. Le tir (niveau Call of Duty)

| Arme | Dégâts (avant) | Temps pour tuer sans gilet |
|---|---|---|
| « Furet 9 » pistolet | 34 (12) | 0,6 s |
| « Taureau » lourd | 55 (30) | 0,8 s |
| « Guêpe » mitraillette | 20 (7) | 0,4 s |
| « Corsaire » fusil d'assaut | 25 (10) | 0,33 s |
| « Marteau » mitrailleuse | 22 (9) | 0,33 s |
| « Bélier » pompe | 8×14 (8×7) | 1 tir de près |
| « Faucon » précision | 80 (55) | tête 1 tir, corps 2 |

**Ressenti obligatoire** : visée en 0,2 s, course puis tir en 0,15 s, glissade, franchissement, recul propre à chaque arme, marque et son de touche, son d'arme différent dedans et dehors, caméra de la mort (3 s), atelier d'accessoires (déjà construit).
**Contre le « tout tirer »** : la police ne tire que sur un « armé » ; un mort vaut moins qu'une arrestation ; chaque tir ajoute au Dossier.
**Test** : 10 duels notés sur 20 par Ahrmad, réseau à 100 ms.

## 10. La conduite (Forza et Need for Speed)

La base actuelle (notée 20/20) **ne change pas**. On ajoute des couches :
- **Vitesse ressentie** : champ de vision qui s'ouvre, caméra qui vibre, vent, fumée des pneus.
- **Turbo gagné au risque** : frôler, contresens, drift, saut.
- **Poursuite** : police qui pousse l'arrière pour faire tourner, herse, barrage ; le voleur a fumée et huile.
- **Chaleur** : plus elle monte, plus les voitures de police sont fortes.
- **Casse visible** : phares, vitres, pneu crevé, fumée, « moteur cassé ».
- **Nuit et pluie** : phares utiles ; on peut les éteindre pour disparaître.
- **Garage** : réglages et style payés en argent du jeu.
- **Moment signature** : saut au ralenti pour soi seul si la police suit (0,8 s, sans freiner le serveur).

## 11. Lieux et grands coups

13 lieux, du petit (supérette) au maximum (banque centrale, musée). Chacun a **une route sûre et une route risquée (gain ×3)**.
**Otages** : à la banque, la police négocie (voiture, temps, argent) en voix de proximité. Entrer en force avec otages = risque de bavure. Bluff garanti.

## 12. Toxiques et joueurs plaisir

**Dans le jeu, on peut être méchant** : trahir, voler le sac d'un allié, balancer, mettre une **prime** sur un rival, laisser une **carte de visite** sur le lieu (la police la ramasse), klaxonner, provoquer.
**La police aussi** : photo d'identité de l'arrêté affichée au commissariat jusqu'à sa prochaine sortie réussie.
**Rivalité** : qui t'a arrêté devient ton rival ; le battre rapporte un bonus. Simple compteur entre vrais joueurs (le système « Némésis » de Warner est breveté : ne pas l'imiter, à faire vérifier).
**Le Journal du soir** : au bilan, un faux journal avec 3 photos de la partie et des titres drôles. À partager.
**Limites** : jamais contre la personne (origine, religion, physique) ; couper la voix en 1 touche, bloquer, signaler ; dessins prédéfinis seulement.
**Matchmaking par style** : les joueurs agressifs se retrouvent plus souvent entre eux (comme *Arc Raiders*), sans mur.

## 13. Progression et économie

- Un profil, deux carrières (voleur, police). Police au niveau 12, ou 5 par l'examen.
- Compétences = **nouvelles options**, pas plus de force.
- Argent sale et propre ; kit de base gratuit ; chaque objet a un prix, une rareté, une utilité (documents 19 à 21).
- Aucun avantage contre argent réel.
- Les unités et rangs de partie ne touchent ni XP ni argent.

## 14. « Qualité GTA V » : comment on la mesure

Honnêtement : GTA V, c'est des centaines de personnes et des années. On ne copie pas sa taille, on copie sa **finition** sur 1,5 km².
1. 60 images/s au réglage choisi (DLSS ou équivalent).
2. Chaque porte visible des 13 lieux s'ouvre.
3. Les civils réagissent : fuient, filment, appellent, mentent.
4. Chaque quartier a sa lumière et son son.
5. Aucun objet provisoire à l'écran.
6. Chaque action a une réponse image et son en moins de 0,1 s.

## 15. Les 20 mécaniques (aucune supprimée)

| Vague | Mécaniques (détail : document 22) |
|---|---|
| **V1, le cœur** | bonne porte, La Mise, danger annoncé, geste net (crochetage, recharge, plaquage), bouclage (de 20 à 27 min), dernier mètre, lois de la ville (feu, eau, verre) |
| **V2, les choix** | atouts, mélanges, contres (fondus dans l'escalade), coup de pouce, clac du coffre, passages, grappin |
| **V3, la maîtrise** | combo, sang-froid, valise noire, reprise, fantôme, souffle |

## 16. Ordre de construction

1. Tir : dégâts, ressenti, 10 duels notés.
2. Conduite : couches, poursuite police.
3. Arrestation : cellule, évasion, convoi, retour du mort.
4. Dossier, puis escalade miroir.
5. Partie complète à 2 PC, notée sur 20.
6. Ville qui se souvient, otages, Journal du soir.
7. Vagues 2 et 3.

Une étape n'est finie que jouée et notée.

## 17. Réglages à surveiller

| Mesure | Cible |
|---|---|
| Parties gagnées par chaque camp | 45 à 55 % |
| Temps sans jouer | 90 s au plus |
| SWAT débloqué | 1 partie sur 2 |
| Armée débloquée | moins de 1 sur 6 |
| Évasion réussie | 1 partie sur 3 |
| Cellule « balance » | 10 à 25 % des arrêtés (sinon régler) |

## 18. Ce que je change par rapport à avant (validé le 01/01/2027)

| Avant | Maintenant | Pourquoi |
|---|---|---|
| 45 min | 30 min | moins d'attente, plus de « encore une » |
| 14 joueurs d'abord | 8 d'abord | 14 jamais tenu |
| menotté 90 s, ni fourgon ni prison | 30 s puis cellule ou convoi | ta demande « prison », et du jeu |
| voleur mort = spectateur | retour en 90 s | personne ne regarde |
| dégâts bas | dégâts relevés | niveau Call of Duty |
| armée à 5 arrestations | 5 d'équipe + SWAT | 5 à soi : presque impossible |
| annonces « SWAT » à heure fixe | « renforts en alerte » | le SWAT peut venir tôt |

## 19. Risques

1. **Trop gros pour 2 personnes** : finir V1 avant le reste.
2. **Tir rapide** : les arrestations peuvent disparaître. Mesurer.
3. **Balance** : peut casser une équipe d'amis. Option pour les groupes : le complice balancé reçoit une revanche.
4. **Cellule et convoi** : beaucoup de réseau à tester.
5. **Rien n'a été joué à 2 PC.**

## 20. Jeux regardés

| Jeu | Ce qu'on prend |
|---|---|
| Call of Duty | tir, glissade, accessoires, caméra de mort |
| Forza Horizon | sensation de vitesse, garage |
| Need for Speed | poursuites et chaleur |
| GTA V et VI | ville réactive ; preuves séparées (visage, tenue, voiture) |
| Hunt: Showdown | sortir avec le butin, la tension |
| Arc Raiders | matchmaking selon le style |
| Payday 2 | coups à plusieurs routes, otages |
| Rainbow Six Siege | brèche, bouclier, négociation |
| Dead by Daylight | être pris reste du jeu |
| Sea of Thieves | trahison et prison du navire |
| Red Dead Redemption 2 | la réputation change les gens |
| Battlefield | géant pour équilibrer le camp qui perd |
