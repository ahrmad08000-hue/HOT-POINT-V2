# TL2 — Le salon complet : maquette en images et règles proposées

| Champ | Valeur |
| --- | --- |
| Statut | **à relire** (15/11, 16 h) : les 12 écrans au style validé sont faits (`Docs/Style/salon_maquette_1511/images_v2/`, vue d'ensemble `00_ensemble.png`) ; attend la note du créateur |
| Date | 15/11/2026, 13 h 20 |
| Agent | session « Maquettes » (lancée par la session chef) |
| Règles | `GAME_DESIGN.md` §3 à §9 et §16 (le QG les écrit ; cette fiche **propose**, elle ne modifie rien) |
| Code existant | `TASKS/TL1-salon-boutique.md`, `Source/HotPoint/Salon`, `Data/Salon.csv`, `Data/Boutique.csv` |
| Fichiers | `Docs/Style/salon_maquette_1511/` (14 écrans + planche d'ensemble), cette fiche |

**Retouches du chef (15/11, 13 h 40)** : accueil A (case « Inviter » lisible, panneaux à fond plein), accueil C (étiquettes d'une seule taille, traits de rappel nets), équipement (noms d'armes sur une ligne, légende agrandie), plus aucun texte sous 14 px, écrans police en bleu (onglet, sélection, boutons), étirement pour l'écran 3440 × 1440 décrit dans le `LISEZMOI.md` de la maquette.
**Fait** : 14 écrans en 1920 × 1080 et la planche d'ensemble, regardés un par un ; les règles de compétences, de progression et de récompenses de fin de partie, chiffrées et tranchées ; la liste des contradictions pour le QG ; l'ordre de construction.
**Pas vérifié** : rien n'est essayé en jeu (aucun Unreal, aucun code) ; les chiffres (XP, prix, commissions, durées) sont des hypothèses à mesurer ; les personnages et la voiture des images sont des dessins SVG faits pour la maquette (les captures du projet sont réalistes, pas dans le style dessin animé), pas les vrais modèles ; la police des images est Bahnschrift (déjà sur le PC), proche de Barlow du dessin officiel.

## 0. Verdict du créateur (15/11, transmis par la session chef)

Ses mots : « C'est bien le A mais le style et le design ne respectent pas ce qu'on veut produire, nous on cherche quelque chose de plus animé comme les styles de photos que je t'ai envoyées. »

- **Gardé** : la disposition A, les 14 écrans et leurs contenus, les règles de cette fiche.
- **Refusé** : l'habillage. La maquette prolongeait le dessin de l'interface **en jeu** (panneaux presque noirs, traits fins, beaucoup de chiffres, silhouettes plates) : effet « tactique ».
- **Voulu au premier verdict** (planches `cible_7` et `cible_8` de `Saved/Claude/Style/references_createur_1311/` : cases Personnalisation, Inventaire, Carte, les 4 personnages) : des menus façon *Fortnite*, avec un fond bleu roi en dégradé, des cartes arrondies à bord lumineux, des personnages et objets en **rendu 3D dessin animé**, grands et lumineux, des titres gras en italique, peu de texte à la fois et une scène claire en lumière dorée.
- **Second verdict (15/11, vers 15 h)**, sur les deux images façon *Fortnite* de la session chef : « L'interface que tu as générée je n'aime pas, trop enfantin, le rendu pas assez affiné et mature, voici ce que je propose comme exemple. » Son exemple : `Saved/Claude/Style/references_createur_1511_salon/exemple_createur_salon.png`. **C'est la cible** : ambiance de cinéma au crépuscule (ciel violet et orangé, sol mouillé, gyrophares au loin, tours de cité), trois personnages adultes au rendu soigné devant une voiture, panneaux noirs translucides, une seule couleur d'accent jaune d'or, titres blancs gras en italique, cartes illustrées pour le choix du camp, gros bouton jaune « LANCER LA PARTIE » en bas au centre ; colonne gauche (préparation, choix du camp, groupe), colonne droite (argent, équipement, véhicule), onglets en haut. Les images de `style_reference/` ne sont plus la cible. Ce que son exemple ajoute à nos règles : liste pour le QG au §8.12.
- **Suite** (décision de la session chef, 15/11) : pour la maquette, chaque écran est généré **en entier** dans le style validé, d'après les descriptions du §8 (11 écrans, environ 2 600 crédits). Les images séparées du §7 ne seront commandées qu'à la construction dans Unreal, et seulement celles que les packs du créateur ne fournissent pas ; les 20 voitures sont capturées dans le jeu.

## 1. Les images

Planche d'ensemble : `Docs/Style/salon_maquette_1511/images/00_ensemble.png`. Mode d'emploi : `Docs/Style/salon_maquette_1511/LISEZMOI.md`.

| N° | Écran | Ce qu'on y voit |
| --- | --- | --- |
| 1A | Accueil A, **le héros au centre** (conseillé) | personnage et équipe sur l'estrade de la planque, contrats du jour, dernière partie, prime et butin chaud, « je pars avec », JOUER dans le coin, bascule policier verrouillée (« encore 3 niveaux ») |
| 1B | Accueil B, le menu en colonne | grand JOUER en haut à gauche, les 6 rubriques en liste avec leur résumé, équipe à droite |
| 1C | Accueil C, la planque vivante | chaque rubrique est un objet du décor (établi, coffre, penderie, receleur, garage, tableau du coup) |
| 2 | Équipement emporté | armes 1 et 2, gilet et plaque, objets G et H, munitions, sac à 6 cases, poche sûre, valeur emportée sous le plafond, **ce que tu risques** (extrait, arrêté, tué, pas sorti), comparaison d'armes |
| 3 | Réserve | 47 objets sur 100 places, tri, filtres (butin chaud, illégal), fiche comparée à l'arme équipée, revente |
| 4A | Boutique et marché noir | deux marchands côte à côte : « Chez Dédé » (argent propre) et « Le Garagiste » (argent sale), niveaux et verrous, achat |
| 4B | Receleur et blanchiment | cote du jour par catégorie, 3 filières dont une perquisitionnée, calcul du prix de chaque objet chaud, tranche de blanchiment, minuterie |
| 5 | Garage | 10 voitures du voleur, choisie, à réparer, verrouillées ; ce que la voiture dit à la police (traceur) ; assurance |
| 6 | Compétences du voleur | 3 branches, 7 nœuds chacune, portes, détail du nœud choisi |
| 7 | Personnage | tenues, tatouages, plaques, profil (6 caractéristiques), titres |
| 8 | Fin de partie, voleur | extrait, victoire du camp, butin, XP détaillée, montée de niveau, **courbe de chaleur de la partie**, prime, équipe (dont l'arrêté) |
| 9 | Fin de partie, policier | arrestations (dont une annulée), XP, solde et primes, points de service, budget du commissariat, service sans arrestation |
| 10A | Commissariat | les 3 plus recherchés et leur prime, grades, armoire par grade, budget du jour, héritage du voleur |
| 10B | Compétences du policier | enquête, poursuite, intervention |

**Où compte la chaleur** (« Le point chaud, c'est toi ») : prime et rang sur l'accueil, objets de butin chaud (flammes) dans la réserve, commission du receleur et du blanchiment, chaleur des armes (rafale contre tir), traceur des voitures, tenue qui trompe la description, courbe de chaleur et prime dans le bilan, tableau des recherchés au commissariat.

**Style** : couleurs, fond à 72 %, coins de 4 et blocs collés aux bords du dessin officiel du 14/11. Un seul ajout : la couleur de l'argent sale (`#D9A441`, billet taché), distincte de l'ambre de sélection. Voleur en orange, police en bleu (`GAME_DESIGN.md` §2).

## 2. Décisions (règle « décider soi-même »)

| # | Décision | Raison | Jeu de référence |
| --- | --- | --- | --- |
| D1 | **Accueil A** : le personnage au centre, l'équipe autour, JOUER dans le coin bas droit | on voit d'abord son personnage et ses amis ; c'est la forme que les joueurs connaissent ; elle s'habille sur l'écran simple de TL1 sans décor à construire. C coûte un décor 3D complet, B montre peu le personnage | *ARC Raiders*, *Fortnite* |
| D2 | **Une seule grille** pour les autres écrans : barre du haut (logo, bascule de camp, 7 onglets, niveau, argent propre et sale), barre du bas (équipe, touches, JOUER), panneaux collés aux bords | la consigne « exploite les bordures » ; JOUER toujours à la même place | *The Finals*, *Valorant* |
| D3 | **Couteau fixe en arme 1**, le salon choisit l'arme 2 (déjà le choix de TL1 L4) | règle « deux armes, couteau compris » ; on trouve la deuxième arme à feu en volant | — |
| D4 | **« Ce que tu risques »** affiché à côté de l'équipement, avec la somme en jeu | l'extraction n'a d'intérêt que si le risque est clair avant de partir | *Escape from Tarkov*, *ARC Raiders* |
| D5 | **Réserve de 100 places**, +10 tous les 5 niveaux ; le kit de base ne compte pas | assez pour ne pas être une corvée, assez peu pour vendre | *ARC Raiders* (coffre limité), plaintes de *Tarkov* sur le coffre trop petit |
| D6 | **Deux marchands** côte à côte : propre chez Dédé (gilets, soins, outils légaux), sale au marché noir (armes, munitions, crochets, disqueuse) | c'est `Boutique.csv` tel quel ; on comprend d'un coup d'œil quel argent sert à quoi | *Payday 2* (deux argents), *Tarkov* (un marchand par spécialité) |
| D7 | **Receleur** : prix = valeur × cote du jour × (1 − commission) ; commission **25 / 30 / 35 / 40 %** pour 1 à 4 flammes ; la filière spécialisée retire 2 points ; un objet perd **une flamme par jour** en réserve | garder un objet chaud devient un choix, pas une corvée | *Sea of Thieves* (comptoirs), *GTA Online* (receleur) |
| D8 | **Blanchiment** : 20 % pour l'argent froid, jusqu'à 40 % pour le plus chaud, au prorata ; 1 min pour 500 $, 2 000 $ par tranche, **2 tranches à la fois**, compteur de billets +15 % (3 au plus, 800 $ propres) | reprend `GAME_DESIGN.md` §7 point 4 et §16 avec des chiffres simples | *GTA Online* (affaires qui tournent hors ligne) |
| D9 | **Voiture détruite ou saisie : 10 % du prix** (TL1 L7) ; peinture gratuite (8 couleurs) | perdre une voiture achetée est vécu comme injuste ; la couleur ne doit rien coûter car elle sert à la description (chaleur) | *GTA Online* (assurance) |
| D10 | **Tenues et récompenses sans aucun effet** ; récompenses jamais à vendre | équité ; l'envie vient de les montrer | *ROB RUN* (tatouages), *Hunt: Showdown* |
| D11 | **Compétences** : section 3 | — | *ARC Raiders*, *Payday 2* |
| D12 | **Récompenses de fin de partie** : section 4 | — | *The Finals*, *Hunt: Showdown* |

## 3. Compétences

### Règles

- **Niveau maximum : 30 par carrière** (voleur et policier séparés). **1 point par niveau** du niveau 2 au niveau 30 : **29 points**. Après le niveau 30 : des **paliers de réputation** sans fin, tous les 10 000 XP, qui ne donnent que des récompenses visibles (repère : le prestige de *Hunt: Showdown*). Raison : la boutique s'arrête au niveau 28 et les lieux au niveau 30 (`Docs/Propositions/Progression-niveaux-competences.md` §3) ; au-delà, des niveaux sans rien à ouvrir sont une corvée (ce document le reconnaît lui-même).
- **Chaque branche : 7 nœuds**, en 3 rangées de 2 plus une **maîtrise**. Un rang coûte **1 point** ; la maîtrise coûte **3 points**. Une branche pleine coûte **15 points**, les trois **45**.
- **Portes** : rangée 2 = 3 points dans la branche **et** niveau 6 ; rangée 3 = 6 points et niveau 12 ; maîtrise = 10 points et niveau 20.
- **Ce que 29 points permettent** : une branche pleine et une autre presque pleine (exemple : crochetage 15 + force 14), jamais les trois. Au niveau 12 (11 points, déblocage du policier) : une branche jusqu'à sa rangée 3, ou deux branches à mi-chemin.
- **Rien sur le tir** : aucune compétence ne change les dégâts, la vie, le recul ou la précision ; les écarts restent de 5 à 30 % sur des **durées, des distances et des détections**. Repère : *Payday 2* (les compétences changent la façon de jouer).
- **Remise à zéro** : la première gratuite, puis **200 $ propres par point**.
- **Héritage** (« il faut un voleur pour attraper un voleur », §7 point 1) : la branche du voleur où il a mis le plus de points offre 1 rang au policier : crochetage → Œil du limier, conduite → Conduite de poursuite, force → Souffle de flic.
- Données : `Docs/Style/salon_maquette_1511/competences.js` (à recopier plus tard en `Data/Competences.csv`).

### Voleur

| Branche | Nœud | Rangs | Effet | Niveau |
| --- | --- | --- | --- | --- |
| **Crochetage** (la discrétion) | Doigts de fée | 3 | crocheter −0,5 s par rang (6 → 4,5 s) | 2 |
| | Œil de lynx | 2 | voir les dispositifs d'un lieu à 8 m, puis 15 m | 2 |
| | Pas de velours | 2 | accroupi : repérage des policiers IA 10 % plus lent par rang | 6 |
| | Coupe-circuit | 2 | neutraliser un dispositif −20 % de temps par rang | 6 |
| | Mains propres | 2 | chaleur des actes discrets −10 % par rang | 12 |
| | Vol à la tire | 1 | vol en douce sur un civil : 1 s au lieu de 2 | 12 |
| | **Fantôme** (maîtrise, 3 pts) | 1 | après un coup sans alerte, la tenue n'est pas signalée pendant 60 s | 20 |
| **Conduite** (la fuite) | Démarreur | 3 | voler une voiture garée −0,4 s par rang (2 → 0,8 s) | 2 |
| | Turbo nerveux | 2 | recharge du turbo +8 % par rang | 2 |
| | Carrosserie | 2 | la voiture encaisse 8 % de chocs en plus par rang ; la règle « moteur cassé » reste | 6 |
| | Cascadeur | 2 | sauter d'une voiture lancée : −5 de dégâts par rang (10 → 0) | 6 |
| | Fausses plaques | 1 | changer de voiture remplit la moitié de la barre « oubli » (au lieu d'un tiers) | 12 |
| | Antivol coupé | 2 | traceur d'une voiture volée coupé après 20 s, puis 10 s | 12 |
| | **Échappée belle** (maîtrise) | 1 | hors de vue 10 s en voiture : caméras de carrefour muettes 30 s | 20 |
| **Force** (le portage et l'équipe) | Dos solide | 2 | +1 case de sac par rang (6 → 8) | 2 |
| | Souffle | 3 | endurance +5 % par rang | 2 |
| | Mains fortes | 2 | objet lourd en main : vitesse 70 → 78 → 85 % | 6 |
| | Pince-monseigneur | 2 | forcer −0,4 s par rang (2 → 1,2 s) | 6 |
| | Lanceur | 1 | lancer son sac 40 % plus loin | 12 |
| | Frère d'armes | 2 | libérer ou relever un allié −1 s par rang (5 → 3 s) | 12 |
| | **Chef de bande** (maîtrise) | 1 | alliés à moins de 15 m : +10 % d'XP sur le coup, crochetage −15 % | 20 |

### Policier

| Branche | Nœud | Rangs | Effet | Niveau |
| --- | --- | --- | --- | --- |
| **Enquête** (la piste) | Rapports rapides | 3 | signalements traités 10 % plus vite par rang | 2 |
| | Œil du limier | 2 | étiquette rouge vue à 55 m, puis 60 m (50 de base) | 2 |
| | Zone serrée | 2 | cercle du point chaud −5 % par rang ; jamais la position exacte | 6 |
| | Interrogatoire | 2 | interroger un témoin : 3 → 2 → 1 s (tenue et direction) | 6 |
| | Relevé express | 1 | douilles relevées en 1 s au lieu de 2 | 12 |
| | Lecteur de plaques | 2 | lit la plaque d'une voiture signalée à 20 m, puis 30 m | 12 |
| | **Profileur** (maîtrise) | 1 | une fois par 20 min, le prochain signalement a un rayon divisé par 2 | 20 |
| **Poursuite** (la course) | Souffle de flic | 3 | endurance +5 % par rang | 2 |
| | Plaqueur | 2 | portée du plaquage 1,5 → 1,7 → 1,9 m | 2 |
| | Herses | 2 | pose −0,5 s par rang ; 3e herse au rang 2 | 6 |
| | Conduite de poursuite | 2 | recharge du turbo de service +8 % par rang | 6 |
| | Marquage | 1 | un bandit vu reste marqué 6 s pour l'équipe (3 de base) | 12 |
| | Barrage éclair | 2 | pose du barrage 4 → 3 → 2 s | 12 |
| | **Étau** (maîtrise) | 1 | 2 policiers à moins de 30 m du bandit : menottage −1 s | 20 |
| **Intervention** (l'arrestation) | Menottes rapides | 3 | menotter −0,4 s par rang (4 → 2,8 s) | 2 |
| | Secouriste | 2 | relever un collègue −1 s par rang (5 → 3 s) | 2 |
| | Prise ferme | 2 | après un plaquage raté, le bandit redevient plaquable 1 s plus tôt par rang | 6 |
| | Plaques ajustées | 2 | plaque de rechange posée en 2,5 s, puis 2 s (3 de base) | 6 |
| | Garde à vue | 1 | à 10 m d'un menotté : un voleur met 7 s à le libérer au lieu de 5 | 12 |
| | Négociateur | 2 | prime d'arrestation +10 % par rang | 12 |
| | **Chef d'équipe** (maîtrise) | 1 | coéquipiers à moins de 15 m : menottage −0,5 s, soins +10 % | 20 |

Ce qui change par rapport à `Docs/Propositions/Progression-niveaux-competences.md` (07/11) : les noms de branches de `GAME_DESIGN.md` §7 (au lieu d'ombre, butin, cavale), 21 nœuds au lieu de 24 par carrière, plus de rangs en 5 paliers, plus aucune compétence de vie, de rechargement ou de dégâts (« Peau dure », « Tireur », « Corps à corps », « Gilet lourd » sont retirées : elles touchent l'équilibre du tir).

## 4. Progression et récompenses de fin de partie

### Expérience par niveau

- XP pour passer du niveau n au niveau n + 1 : **800 + 250 × (n − 1)**. Niveau 12 (policier débloqué) : **22 550 XP**, soit **9 à 10 parties** réussies (le « environ 10 parties » de §7 point 1). Niveau 30 : **124 700 XP**, environ 55 parties, une quarantaine d'heures.

### Victoire du camp (§16 « Victoire d'équipe »)

- **Un seul compteur par partie** : les voleurs comptent les **dollars extraits** ; la police compte les **dollars saisis plus 500 $ par arrestation confirmée**. Le camp au plus gros total gagne : **+20 % d'XP** pour tous ses joueurs. Le perdant garde tout le reste. Repère : le compteur d'argent de *The Finals*.

### Voleur

| Source | Gain |
| --- | --- |
| Butin extrait | **1 XP pour 2 $** ; billets → argent **sale** ; objets → réserve (à écouler au receleur) |
| Coup sans aucune alerte | +50 % de l'XP de ce coup |
| Extraction réussie | +300 XP |
| Temps bonus (40:00 à 45:00) | +25 % sur le butin (§1, « dernier convoi ») |
| Allié libéré / relevé | +200 / +75 XP |
| Police semée au palier 2 / 3 / 4 | +100 / +200 / +400 XP |
| Temps en partie | 10 XP par minute (450 au plus) : **même un arrêté progresse** |
| Contrats du jour (3, renouvelés chaque jour) | 300 à 600 XP ou 300 à 400 $ |
| Être parmi les 3 plus recherchés et extraire | la **prime monte** (+250 $) et le rang aussi ; **pas d'argent en plus** (sinon le plus fort devient toujours plus fort ; c'est la police qui touche la prime : *Hunt: Showdown*) |
| Tirer, mettre à terre | **0 XP** (aucune prime à la gâchette) |

- **Arrêté** (confirmé) : garde l'XP de ses actes et du temps, la victoire du camp s'il y a lieu ; ses **10 % de butin sont crédités à la fin** en argent sale (sinon ces 10 % ne servent à rien) ; ses 2 armes et son gilet acheté reviennent ; le reste du sac est saisi.
- **Tué** : son sac reste 4 min au sol ; il garde ses 2 armes équipées et son gilet (pas plus dur qu'une arrestation) ; il réapparaît comme l'arrêté qui succombe (§9 : planque au hasard, kit de base, chaleur 0).
- **Pas sorti à 45:00** : équipement emporté et butin perdus, sauf la poche sûre ; XP des actes et du temps gardée.
- **Partie quittée** : comme « pas sorti » ; s'il était plaqué ou menotté, comme un arrêté (§8). Trois départs dans la journée : 10 minutes d'attente avant la file suivante.

### Policier

| Source | Gain |
| --- | --- |
| Arrestation confirmée | **400 + 100 × palier** du bandit en XP ; **10 points de service** |
| Prime d'un des 3 plus recherchés | la prime en **argent propre**, partagée entre ceux qui ont menotté ou gardé ; la moitié de la prime en XP |
| Butin repris | 1 XP pour 2 $ ; **10 % en argent propre** ; 1 point de service par 100 $ |
| Poursuite gagnée, collègue relevé, scène relevée, civil secouru | +300, +75, +50, +50 XP |
| Appel radio traité | 1 point de service |
| Solde de service | **300 $ + 100 $ par grade** au-dessus de gardien (brigadier 400 $, commissaire 1 000 $) |
| Temps de service | 10 XP par minute (450 au plus) |
| Tirer sur un « à interpeller » | −100 XP, −5 points de service, Intégrité en baisse (§5) |

- **Grades** (points de service) : gardien de la paix 0, brigadier 100, brigadier-chef 250, major 500, lieutenant 900, capitaine 1 500, commandant 2 400, commissaire 3 600 ; **places d'armoire** 2, 3, 4, 4, 5, 5, 6, 6.
- **Budget du jour** commun à toute la police, alimenté par les saisies ; à 100 000 $ : « opération du soir », solde ×1,5 pendant 1 h ; remis à zéro à 6 h.
- **Policier sans arrestation** : solde, temps, appels et aides : environ 1 000 XP et 400 $ ; jamais zéro.

### Exemples chiffrés

| | Partie moyenne | Bonne partie (écrans 8 et 9) |
| --- | --- | --- |
| **Voleur niveau 9** | extrait 1 200 $ en un coup bruyant, 32 min : 600 + 300 + 320 = 1 220 XP (1 464 si victoire) ; +1 200 $ sale ; **≈ 1 partie pour un pistolet lourd, moins de 2 pour une mitraillette** | extrait 2 340 $, un allié libéré, police semée : **+2 754 XP** (niveau 10), +1 290 $ sale, 2 objets chauds (1 050 $), contrat +300 $ propres ; consommés 350 $ |
| **Policier niveau 6** | 1 arrestation au palier 2 (600), 400 $ repris (200), 45 min (450), 6 appels : ≈ 1 250 XP ; 400 + 40 = 440 $ propres ; 20 points de service | 2 arrestations dont le n°1, 2 106 $ repris : **+3 928 XP** (niveau 7), +1 061 $ propres, +54 points de service |

Vérification avec `Boutique.csv` : une arme moyenne coûte 1 à 2 bonnes sorties (TL1 L2) ; la mitraillette (1 600 $ sale) demande 1,3 partie moyenne. Cohérent.

## 5. Ce qui manque ou se contredit dans `GAME_DESIGN.md` (pour le QG)

1. **Argent sale** : §16 « Butin chaud et blanchiment » dit qu'il ne paie que la nourriture ; §7 point 4 (plus récent) dit qu'il paie le marché noir (armes). TL1 et la maquette suivent §7 : retirer la phrase du §16.
2. **Où s'achète le gilet** : §6 « Armure » dit « à la Planque » ; §7 point 6 dit « tout au salon ».
3. **Hors de la partie** : §2 ne permet que la création du personnage et la file d'attente, et place la boutique de skins dans la ville ; §7 point 6 décrit un salon complet. Mettre §2 à jour.
4. **Touche G** : §3 = poser le sac ; dessin officiel du 14/11 = case d'objet G (grenade) ; `Armure.csv` = plaque de rechange sur la touche 4. La maquette met la plaque de rechange en G : à trancher.
5. **Branches de compétences** : §7 (crochetage, conduite, force / enquête, poursuite, intervention) contre `Progression-niveaux-competences.md` (ombre, butin, cavale ; niveau 100 ; 24 compétences). Proposition section 3 : noms du §7, niveau 30.
6. **Récompenses visibles** : §7 les décrit, §15 les met en version 2 ; la maquette les montre. Dire quand elles arrivent.
7. **« Brassard »** a deux sens : récompense de profil (§7) et brassard obligatoire du policier en civil (§15). Renommer l'un des deux.
8. **Voleur tué** : seul le sac est dit ; rien sur les armes équipées ni la réapparition. Proposition section 4.
9. **Les 10 % gardés par l'arrêté** : sur lui (à extraire) ou crédités ? Proposition : crédités en fin de partie.
10. **« Le voleur qui extrait malgré la chasse touche un bonus »** (§7 point 5) : non chiffré. Proposition : la prime monte, pas d'argent.
11. **Victoire d'équipe** (§16) : non définie. Proposition : le compteur unique de la section 4.
12. **Plafond de valeur** : les munitions comptent-elles ? (`Salon.csv` ne le dit pas.) La maquette : les 36 de départ sont gratuites, les boîtes achetées comptent.
13. **Perquisition d'une filière** (§16) : faite par qui ? Proposition : un événement automatique, plus fréquent quand le budget du jour de la police est haut.
14. **Cases du sac** : le document de progression les fait grandir avec le niveau (6 → 12) ; la maquette ne les fait grandir que par « Dos solide » (6 → 8). À choisir (proposition : compétence seulement, pour garder le choix).
15. **Police IA** : §6 « mitraillette puis mitrailleuse aux paliers hauts » contre §5 « fusil à pompe aux paliers 3 et 4 » (hors salon, relevé en passant).
16. **Niveau de la police au départ** : une fois débloqué au niveau 12 du voleur, le policier commence-t-il au niveau 1 ? (La maquette : oui, avec l'héritage d'un rang.)

## 6. Comment ça se construira

| Écran | Sur le code existant (TL1) | Nouveau |
| --- | --- | --- |
| Accueil A | salon du joueur, lancer, équipe (`HotPoint.Salon.Ecran`) | contrats du jour, résumé de la dernière partie, prime et rang |
| Équipement | E3 choix (arme 2, gilet, plaques, soins, outils, munitions, voiture), plafond (`Salon.csv`) | poche sûre à l'écran, tableau « ce que tu risques » (calculé depuis le choix) |
| Réserve | E2 (contenu envoyé au seul propriétaire) | places (100 + 10 par 5 niveaux), tri, filtres, comparaison, revente d'arme à 20 % |
| Boutique | E1 achat vérifié par le serveur (`Boutique.csv`) | habillage seulement |
| Receleur, blanchiment | — | cote du jour, filières, flammes des objets, minuteries qui tournent hors ligne (côté serveur, puis Nakama) |
| Garage | E2, E6 remise en état | peinture, plaque de récompense, fiche « ce qu'elle dit à la police » |
| Compétences | — | `Data/Competences.csv`, points par niveau, chaque effet branché dans son système (crochetage, conduite, sac, arrestation, piste) |
| Personnage | — | tenues (TP1), seuils du profil, récompenses |
| Fins de partie | `UHotPointSalon::ServeurRendre` (retour par l'extraction) | bilan T10b : compteur des camps, XP détaillée, chaleur relevée toutes les 30 s pour la courbe |
| Commissariat | gilet de service, voiture de service | grades, armoire par grade, budget commun (serveur), tableau des recherchés |

**Ordre conseillé** : 1) accueil A et équipement (habillage de TL1, le créateur peut jouer avec) ; 2) réserve, boutique, garage ; 3) fins de partie (avec T10b, sans elles l'extraction n'a pas de sens) ; 4) compétences, rangée 1 d'abord ; 5) receleur et blanchiment ; 6) commissariat ; 7) personnage et récompenses. Habillage avec la bibliothèque de menus choisie par la session chef (EasyGameUI dans TL1, ou le pack de menus du créateur mis de côté le 14/11) ; écrans en CommonUI déjà actif (Narrative Pro).

## 7. Images à commander pour le nouvel habillage

Format : PNG à **fond transparent** (sauf les décors), rendu 3D soigné et adulte comme l'exemple du créateur du 15/11 (§8.0), lumière de crépuscule, même caméra pour toute une famille. Tailles **pour l'écran 1920 × 1080, à livrer au double** (indiqué) pour l'écran 3440 × 1440 du créateur. Noms, marques et plaques : fictifs.

### 7.1 Liste unique (88 images : 68 à commander, 20 voitures à capturer dans le jeu)

| Code | Image | Taille livrée | Notes |
| --- | --- | --- | --- |
| **Personnages en pied** (pose debout héroïque, de trois quarts, mains vides) | | | |
| P1 | Voleur, le joueur (blouson sombre, sweat clair, sac à dos ; vêtements sans marque) | 800 × 1600 | le personnage central de l'accueil |
| P2 | Voleuse (blouson rouge, chignon) | 800 × 1600 | équipière |
| P3 | Voleur cagoulé (veste kaki) | 800 × 1600 | équipier ; aussi « Nox » des fins de partie |
| P4 | Voleur en survêtement bleu, casquette | 800 × 1600 | « Vipère », le plus recherché |
| P5 | Policier, le joueur (uniforme bleu, gilet « POLICE », képi) | 800 × 1600 | accueil police |
| P6 | Policière | 800 × 1600 | équipière police |
| P7 | Policier, deuxième visage | 800 × 1600 | équipier police |
| P8 | Voleur victorieux (P1, bras levé, sac plein) | 800 × 1600 | fin de partie, extrait |
| P9 | Voleur menotté à genoux (P3) | 800 × 1200 | fin de partie, arrêté |
| **Marchands** (buste, de face) | | | |
| M1 | Dédé, quincaillier de la cité (souriant, blouse) | 600 × 600 | boutique, argent propre |
| M2 | Le Garagiste (capuche, mains dans l'ombre) | 600 × 600 | marché noir, argent sale |
| M3 | Le bijoutier (lunettes, loupe) | 600 × 600 | receleur et blanchiment |
| **Armes** (de profil, canon à droite) | | | |
| A1 à A8 | Couteau « Canif », pistolet « Furet 9 », pistolet lourd « Taureau », mitraillette « Guêpe », fusil à pompe « Bélier », fusil d'assaut « Corsaire », fusil de précision « Faucon », mitrailleuse « Marteau » | 1024 × 384 chacune | ou captures des 8 armes du jeu dans le style, si la session armes peut les faire |
| **Équipement** | | | |
| E1 à E5 | Gilet civil léger, gilet civil, gilet lourd, gilet de service police, gilet de police récupéré (gris) | 512 × 512 | |
| E6, E7 | Plaque renforcée, plaque de rechange | 512 × 512 | |
| E8 à E11 | Pansement, auto-injecteur, dose de relevage, trousse de soins | 512 × 512 | |
| E12 à E16 | Pied-de-biche, crochets simples, crochets de précision, crochets électroniques, disqueuse | 512 × 512 | |
| E17, E18 | Boîte de munitions légères, boîte de munitions lourdes | 512 × 512 | |
| E19 | Sac à dos (vide, de face) | 512 × 512 | aussi l'icône « sac » |
| E20 | Poche sûre (pochette dorée fermée) | 512 × 512 | |
| E21, E22 | Herse, barrage | 512 × 512 | armoire de la police |
| **Butin et argent** | | | |
| B1 à B5 | Tableau encadré, collier en or, montre de luxe, lot de bijoux, lingot | 512 × 512 | butin chaud |
| B6, B7 | Liasse de billets propres (verts), liasse de billets sales (tachés, froissés) | 512 × 512 | aussi en petit pour les compteurs d'argent |
| B8 | Badge d'accès | 512 × 512 | objet de coup |
| **Voitures** (de profil, nez à droite) | | | |
| V1 à V20 | Les 10 voitures du voleur et les 10 de la police (`Data/Boutique.csv`) | 1600 × 700 | **mieux : captures des modèles déjà dans le jeu** (session voitures), même angle, fond transparent : pas de crédits, et ce sont les vraies voitures |
| **Décors** (pleins, sans personnage) | | | |
| D1 | La planque : loft en lumière dorée, grande verrière sur la ville, estrade au centre, place libre à gauche et à droite | 3840 × 1620 | accueil A ; assez large pour l'écran 3440 × 1440 |
| D2 | Le commissariat : même cadrage, bleu et lumière dorée | 3840 × 1620 | accueil police |
| D3 | Le garage : plateau tournant, néon | 3840 × 1620 | écran garage |
| D4 | Le port au coucher du soleil (point d'extraction) | 3840 × 1620 | fond des fins de partie |
| **Récompenses** | | | |
| R1 à R4 | Tatouages : chaîne brisée, hirondelle, étoile du fantôme, rose des vents | 512 × 512 | |
| R5, R6 | Plaque de voiture argentée, dorée | 768 × 256 | |
| R7, R8 | Brassard bleu « Traque », brassard doré | 512 × 512 | police |
| **Tenues** (vêtement seul, de face) | | | |
| T1 à T6 | Blouson et sweat, sweat orange, survêtement bleu, veste kaki, doudoune rouge, chemise à fleurs | 512 × 512 | |

Je fais moi-même en SVG, au nouveau style, tous les **pictogrammes de l'interface** : onglets, cadenas, flamme de chaleur, XP, touches, flèches, grades. Ils restent nets à toutes les tailles et ne coûtent aucun crédit.

### 7.2 Par écran (ce qui sert où)

| Écran | Images |
| --- | --- |
| 1A accueil | D1, P1, P2, P3 ; A2 et A4 (« je pars avec »), E2, E19 ; B1 à B3 (butin chaud) ; B6, B7 ; V2 en vignette |
| 1B, 1C accueils | non retenus : rien |
| 2 équipement | P1 ; A1, A2, A3, A4, A5, A6 ; E2, E6, E7, E8, E9, E10, E12, E14, E17, E18, E19, E20 ; V2 en vignette |
| 3 réserve | toutes les armes, E1 à E20, B1 à B8 |
| 4A boutique | M1, M2 ; A3 à A8 ; E1 à E3, E6 à E18 |
| 4B receleur | M3 ; B1 à B7 |
| 5 garage | D3 ; V1 à V10 (voleur) ; R5, R6 |
| 6 compétences | rien (pictogrammes SVG) |
| 7 personnage | P1 ; T1 à T6 ; R1 à R6 |
| 8 fin voleur | D4 ; P8, P2, P9 ; B1 à B3, B6, B8 ; R2 |
| 9 fin policier | D4 (ou D2) ; P5, P6 ; P3, P4, P2 en portraits recadrés ; R7 |
| 10A commissariat | D2, P5, P6, P7 ; P4, P1, P3 en portraits recadrés ; A1, A5, E4, E10, E21, E22 |
| 10B compétences police | rien (pictogrammes SVG) |

Les portraits (équipe, recherchés, arrestations) sont **recadrés dans les personnages en pied** : aucune image de plus.

## 8. Descriptions pour les images (commande de la session chef, mises à jour le 15/11 vers 15 h 30)

Cible : **l'exemple du créateur** `Saved/Claude/Style/references_createur_1511_salon/exemple_createur_salon.png`. Les deux images de `style_reference/` (façon *Fortnite*) ne sont plus la cible.

**Accueil B et C : à ne pas générer** (le créateur a choisi A). La session chef refait l'accueil ; il reste **11 écrans** : 2, 3, 4A, 4B, 5, 6, 7, 8, 9, 10A, 10B.

### 8.0 Règles communes (d'après l'exemple du créateur)

- **Ambiance** : cinéma au crépuscule. Ciel violet et orangé, sol mouillé qui reflète les lumières, tours de cité, lampadaires, gyrophares flous au loin. Rendu 3D soigné et adulte, proportions réalistes, aucun air enfantin.
- **Personnages** : adultes, tenues de rue sombres (sweats, blousons, pantalons cargo), poses calmes et assurées. Mêmes trois visages sur tous les écrans voleur : **Ahrmad** au centre (chef de groupe, couronne dorée au-dessus du nom), **Ibra_51** (voleuse, chignon) et **Nox** (cagoule).
- **Aucune vraie marque** : pas de bandes ni de virgule sur les vêtements et les chaussures, pas de calandre ou de phares reconnaissables sur les voitures, pas de nom d'arme réel. Les voitures sont nos voitures fictives : capture de la vraie voiture du jeu quand c'est possible.
- **Couleurs** : panneaux **noirs translucides** à coins arrondis, fin bord gris ; **une seule couleur d'accent, le jaune d'or**, pour l'élément choisi, l'onglet actif et le gros bouton. Titres **blancs, gras, en italique**, avec un trait jaune sous le titre de la page. La chaleur garde sa flamme orange-rouge : c'est un état, pas un accent.
- **Grille de chaque écran** :
  - barre d'onglets en haut ;
  - **colonne gauche** (environ 30 % de la largeur), panneaux empilés ;
  - **scène au centre** (personnages, voiture ou objet), noms au-dessus des têtes ;
  - **colonne droite** (environ 25 %) ;
  - **gros bouton jaune en bas au centre**, avec dessous une ligne de rappel à trois cases ;
  - touches d'aide sur toute la largeur, tout en bas.
- **Barre d'onglets** (voleur) : logo « POINT CHAUD » à gauche ; onglets « JOUER · ÉQUIPEMENT · RÉSERVE · MARCHÉ · GARAGE · COMPÉTENCES · PERSONNAGE » (l'onglet de l'écran en jaune, avec son icône) ; à droite, groupe « 3/4 », réglages, portrait et « Niv. 9 » avec une barre jaune.
- **Argent** : jamais en euros. Deux montants, « Propre 3 240 $ » (liasse verte) et « Sale 7 850 $ » (liasse dorée), en haut de la colonne droite quand l'écran en parle.
- **Camp police** (écrans 9, 10A, 10B) : décor **bleu nuit**, gyrophares bleus et rouges, uniformes de gendarmerie stylisés avec « POLICE » sur le gilet ; **même accent jaune** pour les boutons (une seule couleur dans tout le jeu, comme l'exemple). Le camp se lit au décor et à la carte « POLICIER » cochée. Onglets police : « SERVICE · ARMOIRE · RÉSERVE · BOUTIQUE · GARAGE · COMPÉTENCES · PERSONNAGE ».
- **Texte** : français, court, gros ; cinq éléments par panneau au plus. Tout le texte à afficher est entre guillemets ci-dessous ; rien d'autre.

### 8.A Accueil (rappel du contenu pour la session chef)

- Colonne gauche : « PRÉPARATION DE PARTIE » ; « CHOIX DU CAMP » avec deux cartes illustrées, « VOLEUR · Cambriolages · Braquages · Extractions » (cochée) et « POLICIER » verrouillée (cadenas, « Niveau 12 du voleur · encore 3 ») ; « CONTRATS DU JOUR » (trois lignes, avec leur barre) ; « GROUPE (3/4) » (Ahrmad couronne Niv. 9, Ibra_51 Niv. 14 « Prêt », Nox Niv. 6, « Inviter un joueur »).
- Colonne droite : « ARGENT » (propre et sale) ; « TA PRIME 1 450 $ » avec 3 flammes et « n°2 des recherchés » ; « JE PARS AVEC » (couteau, mitraillette, gilet 60, sac 4/6, « Modifier l'équipement ») ; « VÉHICULE » (Violane Riff, « Changer de véhicule »).
- Bouton : « LANCER LA PARTIE » ; dessous « Voleur · Ville · Groupe 3/4 ».

### 8.1 Écran 2 — Équipement

- Décor : parking de la cité au crépuscule, sol mouillé, la voiture du joueur de dos au fond.
- Centre : Ahrmad en pied, grand, de trois quarts, sac à dos visible.
- Colonne gauche, titre de page « ÉQUIPEMENT » : panneau « ARMES » avec deux cartes illustrées, « 1 · Couteau » (« Gratuit ») et « 2 · Mitraillette Guêpe » (bord jaune : choisie) ; panneau « PROTECTION » : « Gilet +50 », barre « 60 ».
- Colonne droite : panneau « MON SAC 4/6 » (grille de 3 × 2 : pansement « ×3 », auto-injecteur « ×2 », dose de relevage, pied-de-biche, deux cases vides « Butin ») ; carte « POCHE SÛRE », « Revient toujours avec toi ».
- Sous la colonne droite, panneau à bord rouge « CE QUE TU RISQUES » : « Extrait : tu gardes tout » ; « Arrêté : 90 % du butin saisi » ; « Tué : ton sac tombe » ; « Pas sorti à 45:00 : tout est perdu ».
- Bouton : « LANCER LA PARTIE » ; dessous « Valeur 4 740 / 5 500 $ · Voleur · Groupe 3/4 ».
- **Coupé** : la comparaison d'armes (deuxième page, en ouvrant une arme), les munitions et les objets G et H (infobulles), « au départ » (infobulle du bouton), le détail de chaque risque (infobulle).

### 8.2 Écran 3 — Réserve

- Décor : un box de garage fermé, néon blanc, étagères métalliques et caisses, sol mouillé à l'entrée.
- Centre : grille de 5 × 3 cartes noires translucides, objets 3D réalistes, un prix par carte : tableau (3 flammes) « 2 100 $ », fusil à pompe « 2 200 $ », mitraillette (« Équipé »), collier en or (3 flammes) « 1 400 $ », gilet (« Équipé »), pistolet lourd (bord jaune : choisi) « ×2 », montre (2 flammes) « 650 $ », plaque renforcée « ×3 », crochets (« Poche sûre »), trousse de soins, dose de relevage « ×2 », plaque de rechange « ×4 », pansement « ×9 », munitions, pied-de-biche « ×2 ». Au-dessus de la grille : « 47 / 100 places ».
- Colonne gauche, titre « RÉSERVE » : six lignes de catégorie avec icône, « Tout » (jaune), « Armes », « Protection », « Soins », « Outils », « Butin chaud » (flamme).
- Colonne droite : fiche « PISTOLET LOURD TAUREAU », grande image de l'arme, trois barres « Dégâts », « Cadence », « Portée » (trait jaune = arme équipée) ; boutons larges « Équiper en arme 2 » et « Revendre · 180 $ ».
- Bouton : « LANCER LA PARTIE » ; dessous « Voleur · Ville · Groupe 3/4 ».
- **Coupé** : le tri et la recherche (petite ligne « Trier : Valeur »), la chaleur et la valeur emportée de la comparaison (infobulle), les filtres « Illégal » et « Objets de coup » (deuxième page), l'explication du butin chaud (infobulle des flammes).

### 8.3 Écran 4A — Boutique et marché noir

- Décor : une rue de la cité au crépuscule ; au fond, la devanture éclairée d'une quincaillerie « CHEZ DÉDÉ » et, à côté, un rideau de garage à moitié levé, lumière rouge dedans, « LE GARAGISTE ».
- Sous les onglets, quatre sous-onglets : « Boutique · Marché noir · Receleur · Blanchiment ».
- Colonne gauche, titre « CHEZ DÉDÉ », « Argent propre » : Dédé en buste (homme d'âge mûr, souriant) ; cinq lignes, « Gilet +30 · 400 $ », « Gilet +50 · 1 100 $ », « Trousse de soins · 350 $ » (« Nouveau », bord jaune : choisie), « Auto-injecteur · 120 $ », « Plaque de rechange · 150 $ ».
- Colonne droite, titre « LE GARAGISTE », « Argent sale » : le Garagiste en buste (capuche, visage dans l'ombre) ; cinq lignes, « Pistolet lourd · 900 $ », « Mitraillette · 1 600 $ », « Fusil à pompe · 2 200 $ », « Fusil d'assaut » (cadenas « Niveau 10 »), « Crochets de précision · 600 $ ».
- Centre : l'article choisi en grand, posé sur un comptoir, « TROUSSE DE SOINS », « +60 de vie ».
- Bouton : « ACHETER · 350 $ » ; dessous « Propre 3 240 $ · Sale 7 850 $ ».
- **Coupé** : la liste complète (défilement), le niveau de chaque article (seulement sur les cadenas), ce que devient l'objet si on est arrêté ou extrait (infobulle), l'argent après l'achat (infobulle du bouton).

### 8.4 Écran 4B — Receleur et blanchiment

- Décor : l'arrière-salle d'une bijouterie le soir, store baissé, lampe de bureau, gyrophare qui passe derrière le store.
- Sous-onglets : « Boutique · Marché noir · Receleur · Blanchiment » (les deux derniers en jaune).
- Centre : le bijoutier (homme âgé, loupe à l'œil) derrière son comptoir, le collier en or posé sur un velours.
- Colonne gauche, titre « RECELEUR » : bandeau « COTE DU JOUR », « Bijoux +18 % » (vert), « Montres +6 % » (vert), « Tableaux −12 % » (rouge) ; trois lignes à vendre, « Tableau Les Pins · 1 201 $ » (3 flammes), « Collier en or · 1 107 $ » (3 flammes), « Montre de luxe · 496 $ » (2 flammes).
- Colonne droite, titre « BLANCHIMENT » : « 2 000 $ » sale → « 1 520 $ » propre, « Prêt dans 3 min 29 », bouton large « Confier au bijoutier » ; dessous une barre « En cours : 960 $ · 2:24 ».
- Bouton : « TOUT VENDRE · 2 804 $ » ; dessous « Propre 3 240 $ · Sale 7 850 $ ».
- **Coupé** : le calcul du prix (infobulle), le tableau des commissions selon les flammes (infobulle des flammes), les trois filières et la perquisition (deuxième page « Filières »), le compteur de billets (deuxième page), la cote des autres catégories (deuxième page).

### 8.5 Écran 5 — Garage

- Décor : le parking de la cité au crépuscule, comme l'exemple : sol mouillé, tours, gyrophares au loin.
- Centre : la voiture choisie, grande, de trois quarts avant, phares allumés ; **capture de la vraie voiture** `car_047` (session voitures), aucune calandre de marque réelle ; au-dessus « VIOLANE RIFF ».
- Colonne gauche, titre « GARAGE » : cinq lignes avec vignette, « Volute Vrille · Gratuite », « Violane Riff » (bord jaune, « Choisie »), « Violane Tremolo » (« À réparer », rouge), « Volute Rebond · 7 000 $ », « Volute Boucle » (cadenas « Niveau 11 »).
- Colonne droite : panneau « SUR LA ROUTE », cinq barres comme l'exemple, « Vitesse », « Accélération », « Freinage », « Maniabilité », « Résistance » ; une pastille « Pas de traceur GPS » ; une rangée de six pastilles de peinture.
- Bouton : « CHOISIR CE VÉHICULE » (ou « Choisie ✓ » s'il l'est déjà) ; dessous « Compacte · 4 places · Voleur ».
- **Coupé** : l'assurance (infobulle « Détruite ou saisie : revient pour 250 $ »), le turbo et les notes chiffrées (infobulle des barres), les dix voitures (défilement), la couleur repérable (infobulle de la peinture), la plaque (écran Personnage).

### 8.6 Écran 6 — Compétences du voleur

- Décor : le mur d'une planque dans la pénombre, couvert du « plan du coup » (photos, plans de bâtiments, punaises et fils rouges), éclairé par une lampe de chantier jaune.
- Centre : trois colonnes de pastilles noires reliées par des fils : « CROCHETAGE », « CONDUITE », « FORCE » ; trois rangées de deux pastilles, puis une grande pastille en losange (la maîtrise).
- Noms sous les pastilles, de haut en bas : Crochetage : « Doigts de fée », « Œil de lynx », « Pas de velours », « Coupe-circuit », « Mains propres », « Vol à la tire », « Fantôme » ; Conduite : « Démarreur », « Turbo nerveux », « Carrosserie », « Cascadeur », « Fausses plaques », « Antivol coupé », « Échappée belle » ; Force : « Dos solide », « Souffle », « Mains fortes », « Pince-monseigneur », « Lanceur », « Frère d'armes », « Chef de bande ».
- États : « Doigts de fée » pleine (jaune), « Œil de lynx » et « Souffle » à moitié, les autres pastilles de la première rangée et « Pas de velours », « Coupe-circuit » cerclées de jaune (disponibles), le reste gris avec un cadenas.
- Colonne gauche, titre « COMPÉTENCES » : gros « 2 POINTS », « 1 point par niveau ».
- Colonne droite : carte de la pastille choisie, « PAS DE VELOURS », « Accroupi, la police te repère moins vite. », « Rang 1 : −10 % · Rang 2 : −20 % ».
- Bouton : « PRENDRE · 1 POINT ».
- **Coupé** : les conditions d'ouverture (infobulle du cadenas : « Niveau 6 · 3 points dans la branche »), les compteurs par branche, la légende, l'héritage pour le policier (infobulle), la remise à zéro (deuxième page).

### 8.7 Écran 7 — Personnage

- Décor : sous un pont de la cité au crépuscule, graffitis, néon, sol mouillé.
- Centre : Ahrmad en pied, très grand, de face ; une étiquette dorée montre l'avant-bras : « Hirondelle ».
- Colonne gauche, titre « PERSONNAGE » : lignes de catégorie, « Tête », « Haut » (jaune), « Bas », « Chaussures », « Masque », « Tatouages », « Plaques ».
- Colonne droite : panneau « HAUT », grille de 3 × 2 vêtements sombres de rue, le blouson coché, deux avec cadenas « Niveau 10 » et « Niveau 15 » ; panneau « RÉCOMPENSES », trois cartes gagnées « Chaîne brisée », « Hirondelle », « Plaque argentée », une verrouillée « Plaque dorée » avec une barre aux deux tiers.
- Petite ligne sous le personnage : « Les tenues ne changent rien au jeu. »
- Bouton : « LANCER LA PARTIE » ; dessous « Voleur · Ville · Groupe 3/4 ».
- **Coupé** : le profil à 6 caractéristiques et les titres (deuxième page « Profil », touche F2), le conseil de chaleur sur la tenue (infobulle), la peau et la taille (deuxième page, choisies une seule fois), la catégorie Accessoires (défilement).

### 8.8 Écran 8 — Fin de partie du voleur

- Décor : le quai du port de nuit tombante, le bateau du receleur qui s'éloigne feux allumés, gyrophares qui arrivent trop tard au loin, sol mouillé.
- Centre : Ahrmad et Ibra_51 debout, sacs pleins posés à leurs pieds, regards vers la caméra ; en haut, grand titre blanc italique « EXTRAIT » avec un trait jaune, et dessous « VICTOIRE DES VOLEURS ».
- Sous le titre, une barre à deux couleurs : « Voleurs 9 450 $ » contre « Police 7 300 $ ».
- Colonne gauche, panneau « BUTIN » : « Billets 1 290 $ », « Montre de luxe » (2 flammes), « Lot de bijoux » (3 flammes), total en gros « 2 340 $ ».
- Colonne droite : panneau « EXPÉRIENCE », gros « +2 754 XP », « Niveau 10 atteint », « +1 point de compétence » ; panneau « TA PRIME », « 1 450 $ », 3 flammes, « n°2 des recherchés ».
- En bas à gauche, panneau « GROUPE » : « Ahrmad · Extrait », « Ibra_51 · Extraite », « Nox · Arrêté ».
- Bandeau discret en haut à droite : « Nouveau tatouage : Hirondelle ».
- Bouton : « REJOUER » ; dessous « Retour au salon · Receleur ».
- **Coupé** : le détail de l'XP (deuxième page « Détail »), la courbe de chaleur de la partie (deuxième page « Ta partie »), les objets utilisés (deuxième page), le contrat réussi (bandeau qui passe), le rang dans la partie.

### 8.9 Écran 9 — Fin de partie du policier (camp police)

- Décor : la cour du commissariat la nuit, bleu nuit, gyrophares, deux voitures de police à livrée fictive, sol mouillé.
- Centre : le policier joueur et la policière, uniformes de gendarmerie stylisés, gilets « POLICE », un voleur menotté à genoux à leurs pieds (Nox) ; en haut, titre blanc italique « FIN DE SERVICE », et dessous « LES VOLEURS L'EMPORTENT ».
- Sous le titre, la même barre : « Voleurs 9 450 $ » contre « Police 7 300 $ ».
- Colonne gauche, panneau « ARRESTATIONS 2 » : « Nox · Confirmée », « Vipère · n°1 · Confirmée », « Kali · Libérée » (grisée).
- Colonne droite : panneau « EXPÉRIENCE », « +3 928 XP », « Niveau 7 atteint » ; panneau « SOLDE », « +1 061 $ », barre « Brigadier → Brigadier-chef ».
- En bas à gauche, panneau « ÉQUIPE » : « Ahrmad · 2 arrestations », « Loïc_P · 1 arrestation », « 5 policiers IA ».
- Bouton : « REPRENDRE LE SERVICE » ; dessous « Retour au commissariat ».
- **Coupé** : le détail de l'XP et du solde (deuxième page), le budget du commissariat (deuxième page), les chiffres du service (deuxième page), le nouveau brassard (bandeau qui passe).

### 8.10 Écran 10A — Commissariat, accueil de la police

- Décor : le parking du commissariat au crépuscule, bleu nuit, façade claire avec drapeau tricolore, une voiture de police à livrée fictive gyrophares allumés, sol mouillé.
- Centre : trois policiers adultes devant la voiture, uniformes de gendarmerie stylisés : « Ahrmad » (couronne, Niv. 7), « Loïc_P · Prêt », « Sam ».
- Colonne gauche, titre « PRISE DE SERVICE » : « CHOIX DU CAMP » avec la carte « POLICIER » cochée et la carte « VOLEUR » à côté ; panneau à bord orange « LES PLUS RECHERCHÉS » : « Vipère · 2 300 $ » (4 flammes), « Rézo_77 · 1 450 $ », « Nox · 900 $ » ; panneau « ÉQUIPE (3/4) ».
- Colonne droite : « SOLDE 5 861 $ » ; panneau « ARMOIRE » (fusil à pompe, gilet « 100 », herse « ×2 », barrage, une case cadenas « Brigadier-chef »), bouton « Modifier l'armoire » ; panneau « GRADE », « BRIGADIER », barre « 186 / 250 ».
- Bouton : « PRENDRE LE SERVICE » ; dessous « Policier · Ville · Équipe 3/4 ».
- **Coupé** : la liste des huit grades (deuxième page de Grade), le budget du jour (infobulle de Grade), l'héritage du voleur (infobulle de l'onglet Compétences), le texte sur l'armoire (infobulle).

### 8.11 Écran 10B — Compétences du policier (camp police)

- Décor : le mur du bureau d'enquête dans la pénombre bleu nuit (carte de la ville, photos, punaises et fils), lumière d'un gyrophare à travers le store.
- Centre : trois colonnes, « ENQUÊTE », « POURSUITE », « INTERVENTION » ; même dessin que l'écran 6.
- Noms : Enquête : « Rapports rapides », « Œil du limier », « Zone serrée », « Interrogatoire », « Relevé express », « Lecteur de plaques », « Profileur » ; Poursuite : « Souffle de flic », « Plaqueur », « Herses », « Conduite de poursuite », « Marquage », « Barrage éclair », « Étau » ; Intervention : « Menottes rapides », « Secouriste », « Prise ferme », « Plaques ajustées », « Garde à vue », « Négociateur », « Chef d'équipe ».
- États : « Œil du limier » pleine (jaune), « Rapports rapides » et « Menottes rapides » à moitié, les autres de la première rangée et « Zone serrée », « Interrogatoire » cerclées de jaune, le reste gris avec un cadenas.
- Colonne gauche : gros « 1 POINT », « 1 point par niveau » ; petite étiquette « Œil du limier offert par ton voleur ».
- Colonne droite : carte « ZONE SERRÉE », « Le cercle où tu cherches est plus petit. », « Rang 1 : −5 % · Rang 2 : −10 % ».
- Bouton : « PRENDRE · 1 POINT ».
- **Coupé** : comme l'écran 6.

### 8.12 Dans l'exemple du créateur mais pas dans nos règles (pour le QG, rien n'est ajouté aux écrans)

| Élément de l'exemple | Ce que disent nos règles | Question pour le QG |
| --- | --- | --- |
| Onglet « Passe de saison » | rien ; récompenses au mérite, rien à acheter avec de l'argent réel (`GAME_DESIGN.md` §3) | un passe gratuit, au mérite seulement ? |
| Onglets « Missions » et « Carrière » | contrats du jour (TL2 §4) et profil (§7) | « Missions » = contrats du jour ? « Carrière » = profil et grades ? |
| Onglet « Casier » | casier = caractéristique du profil (§7) | onglet à part ou page du Personnage ? |
| Choix du **mode de jeu** (« Partie en ligne · Objectifs dynamiques · Jusqu'à 3 joueurs ») | une seule partie de 40 + 5 min, 7 contre 7 (§1) | d'autres modes (entraînement, privé) ? |
| Choix de la **carte** (« Les Hauts-Blocs · 5,0 km² · Jour ») | une seule carte de 1,5 km², heure tirée au hasard (§1, §2) | plusieurs cartes plus tard ? choix de l'heure ? |
| Argent en **euros**, un seul montant | « $ » en attendant une monnaie inventée ; argent propre et sale (§4, §7) | nom de la monnaie ; garder deux montants |
| Groupe « jusqu'à 3 joueurs » | équipes de 4 au plus (§7) | 3 ou 4 ? |
| Niveau 42 | TL2 propose 30, le document de progression 100 | niveau maximum |
| Armes réelles (« AK-74 », « G17 »), « Grenade frag » en emplacement « Utilitaire » | noms inventés ; deux armes, couteau compris ; touche G discutée (TL2 §5 n°4) | confirmer noms inventés ; un emplacement « Utilitaire » ? |
| Équipement « Principal / Secondaire » sans couteau | « deux armes, couteau compris » (§6) | garder la règle du couteau ? |
| Cinq notes de voiture (vitesse, accélération, freinage, maniabilité, résistance) | quatre dans la maquette | adopter les cinq (fait dans le §8.5) |
| Chat vocal et appareil (écran ou manette) dans le groupe, touche F3 « Voix (groupe) » | radio d'équipe et voix de proximité (§11) | déjà prévu : la touche F3 de l'exemple est la radio d'équipe |
| Cloche de notifications, couronne du chef de groupe | rien | à ajouter sans règle (simple confort) |
| « Trafic » dans la carte du voleur | rien ; pas de trafic dans la boucle (§4) | remplacé par « Cambriolages · Braquages · Extractions » dans le §8.A |
| Vraies marques visibles (bandes de pantalon, virgule sur les chaussures, calandre de voiture reconnaissable) | marques fictives seulement (`CLAUDE.md`, §13) | à retirer de toute image du jeu |

## 9. Résultat de la génération (15/11, 16 h)

- Accord du créateur, écrit à la session Maquettes : « tu peux les générer via eleven labs ». Plafond de la session chef : 14 générations, environ 2 600 crédits.
- **Fait** : 11 écrans générés (gpt-image-2, flux `gjZrMyT6c8yphbAUGDy0`, une image chacun), téléchargés dans `images_v2/` et regardés un par un ; `01_accueil.png` est l'image validée par le créateur ; planche d'ensemble refaite. **Aucune reprise. Crédits : 5 024 avant, 7 059 après (2 035), aucun dépassement.**
- **Vérifié sur chaque image** : textes français justes, aucune marque ni virgule ni nom d'arme réel visible, foulards orange des voleurs, police en bleu nuit avec « POLICE » sur les gilets, chaleur (flammes, prime) aux endroits prévus.
- **Défauts gardés** (aucun n'entre dans les cas de reprise : texte illisible, vraie marque, mauvais camp) : « CARRIÈRl » dans la barre de `06_competences` ; plaques de récompense dessinées en plaques militaires et deux bandes de manche sur `07_personnage` ; « Loïc_P » mal dessiné sur `10A_commissariat` ; voiture du garage à silhouette de citadine réelle (sans logo).
- **Pas vérifié** : rien en jeu ; les images font 1280 × 720 (taille rendue par le service), pas 1920 × 1080.
