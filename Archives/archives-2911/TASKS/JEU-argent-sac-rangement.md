# Argent, sac à dos et rangement : ce que font les jeux appréciés (06/11)

> **Résumé pour le créateur**
> - **L'argent** : des liasses de billets inventés, d'une seule couleur, le vert. Ni le bleu de la police ni l'orange des bandits. Une légère lueur au sol. L'or reste doré (lingots, bijoux). À vérifier à l'essai : le vert sert déjà à la végétation et à des enseignes (`STYLE.md` §4).
> - **Deux états**, comme dans GTA Online, Jailbreak et The Finals : l'argent qu'on porte peut se perdre, l'argent mis à l'abri en planque ne se perd jamais. Pas de blanchiment dans le prototype.
> - **Le sac** : un sac de sport sur le dos, qui gonfle en 4 tailles, plafonné vers 1 000 pièces. Jailbreak plafonne aussi le sac, mais le chiffre de 1 000 ne vient pas de Jailbreak : il vient de notre hypermarché (900 au plus, chiffre non sourcé). Le sac ne ralentit pas (comme dans Hunt), car il rend déjà recherché.
> - **Poches** : 3 petits objets, de 200 pièces au plus chacun. **Mains** : un seul objet lourd, sans arme ni course. Les caisses et les cartons se portent à 75 % de la marche (palier « lourd » de Payday 2, d'après un seul message de joueur de 2018). Le tableau se porte à vitesse normale.
> - **Coffre de voiture** : 2 places par voiture, 3 par fourgon, saisi avec la voiture. **Planque** : une seule réserve par personnage, la même partout, que personne ne peut toucher, sans plafond. Elle est sauvegardée en version 1 seulement.
> - **Arrêté**, on perd tout ce qu'on porte, sauf le couteau et le pistolet de départ : cela part aux scellés. **À terre**, le sac tombe. Rien n'est détruit, sauf ce qui dépasserait le plafond de 5 000 pièces des scellés (à trancher).
> - **Nos montants actuels** ont été posés sans source. Les écarts entre petits et gros coups sont pourtant proches de ceux des jeux appréciés (entre Jailbreak et Sea of Thieves). On les garde et on les règle à l'essai.

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

**Déjà fixé**

- **Unité de compte** : les « pièces » (`Data/Butin.csv`). Le mot « argent » n'apparaît que deux fois (`GAME_DESIGN.md` §4 « Progression » et §7 « Personnage »). La monnaie n'a pas de nom inventé : les ateliers de noms ne s'en occupent pas (§16).
- **Le sac** : chaque bandit porte son butin dans un sac. Le porter le rend recherché. Mis à terre, il le lâche, et n'importe quel bandit le ramasse (E, 1 s) (§4 point 2 ; §8 « Le statut recherché » : le sac porté est un objet illégal).
  - Un sac au sol disparaît après 180 s (hypothèse de `TASKS/T06a-lieux-fouille-butin.md`).
  - On peut cacher son sac dans une corbeille : E 2 s, 3 min au plus (`TASKS/TM3-fonctions-elements.md`).
- **La poche** : un petit objet volé à un civil va dans une poche, 200 pièces au plus. Tout vol sur un civil rend recherché (§6 « Les civils » ; §16).
- **Les objets lourds**, portés à deux mains (§6 « La carte vivante » ; TM3) :
  - caisse de lingots : 50 kg, marche à 70 %, 2 caisses par coffre de voiture, 3 par fourgon ;
  - carton d'électronique : 25 kg, marche à 85 % ;
  - tableau : 8 kg, marche à 90 %.
  - Ces chiffres sont des hypothèses (§16).
- **Mise à l'abri** : rester 10 s en planque ou au point d'extraction sans être vu par la police (§10). Ce qui est à l'abri est sauvegardé en version 1 ; le prototype ne sauvegarde rien (§4 point 4). En planque, la barre « se faire oublier » va 2 fois plus vite ; porter du butin la ralentit (×0,5) (§5).
- **Arrestation** : le butin et les armes portés sont saisis, et une prime est ajoutée. Le couteau et le pistolet de départ sont rendus. Ce qui est en planque est gardé (§8 « Déroulé », point 4). Personne ne meurt : on est mis à terre (§6 « Mise à terre »).
- **Dépenses** : à la boutique, les pièces n'achètent que des tenues, des masques et des accessoires (§4 point 5).
- **Armes** : 2 au plus, couteau compris. Munitions légères plafonnées à 90, lourdes à 200 (§6 ; déjà codé : `Data/Munitions.csv`, `Source/HotPoint/Weapons/HotPointArmes.h`).
- **Couleurs** : le bleu est réservé à la police, l'orange aux bandits. Ailleurs, pas de grandes surfaces de ces deux couleurs (`STYLE.md` §4). Le vert y sert déjà à la végétation et aux commerces.
- **Contenu** : marques et logos réels ou fictifs autorisés (§13).
- **Montants** : supérette 100 à 300, maison 50 à 150, armurerie 300 à 600 (`Butin.csv`). Bijouterie 800 à 1 500, hypermarché 400 à 900, banque 2 000 à 3 500, banque internationale 6 000 à 9 000, passant 20 à 80 (TM3). Tous ont été posés **sans source**.

**Reste à décider** : les 8 questions de la partie 5, plus ces contradictions.

- Le garage « payant » de TM3 (repeindre la voiture) n'est pas prévu par §4, qui ne parle que de la boutique (tenues, masques, accessoires). §16 cite déjà l'idée d'un « dépanneur payant ». À trancher.
- « Argent » et « pièces » désignent la même chose sans être unifiés.
- Des armes dans le sac (T06a, 20/10) se heurtent à la règle des 2 armes (06/11).
- On ne sait pas où va le contenu d'un sac au sol après 180 s.
- La poche est floue : 200 pièces en tout, ou 200 pièces au plus par objet ?
- Sept objets portés par les civils n'ont pas de valeur : ordinateur, écouteurs, caisse du serveur, sac isotherme, sac banane, radio, poussette (16 objets en tout dans `Data/PNJ/Civils.csv`).
- La salle des scellés est plafonnée à 5 000 pièces (TM3). Que devient le butin saisi au-delà ? Et au prototype, elle n'existe pas encore (priorité « Plus tard ») : le butin saisi disparaît donc.

## 2. L'argent : ce que font les jeux appréciés

| Jeu | Forme | Couleur, repérage | Sale ou propre | Ce qu'on perd | Avis des joueurs | Sources |
|---|---|---|---|---|---|---|
| GTA V (solo) | Sac plastique (supérette), mallette (fourgon) | Point bleu sur le fourgon. GTA IV : lueur jaune-vert de l'argent au sol | Non : banque directe, un compte par personnage | Hôpital : jusqu'à 5 000 $ | Non trouvé | [1][2][3] |
| GTA Online | Sacs, mallettes, sacs de braquage | Croix sur la minicarte après la mort | Poche et banque. Blanchiment (Money Fronts, 2025) : +10 % de « chaleur » par mission | Dès 5 000 $ en poche : 500 $ lâchés, que tout le monde peut ramasser. En dessous, on garde son liquide. 500 $ d'hôpital sont toujours pris sur la banque. La banque ne se perd jamais. Pacific Standard : chaque balle reçue détruit une part du butin | Inflation critiquée. Money Fronts salué par un journaliste (« le plus de plaisir en 12 ans ») | [4][5][6][7][12][14][15][16] |
| Payday 2 | Liasses, sacs qu'on se lance | Le sac porté | 80 % sur un compte bloqué, 20 % à dépenser | Non trouvé | Compte bloqué jugé inutile. L'argent ne sert plus une fois l'équipement acheté | [25][26][27][28] |
| Payday 3 | Liasses et bijoux ramassés vite, grosses piles en sac | Le sac porté | Non trouvé | Non trouvé | Valeur des sacs cachée. Un sac de plus ne rapporte qu'environ 1 800 à 2 550 $ (2 550 selon l'article, 1 800 d'après ses propres exemples) : colère des joueurs. Les avis Steam « plutôt négatifs » de l'époque visaient surtout la progression par défis | [29][30] |
| Red Dead Redemption 2 et Online | Billets sur les corps, lingots | Non trouvé | Le lingot est volé : il se vend seulement chez un receleur | Non trouvé | Red Dead Online : environ 8 h pour un lingot au lancement, fortes critiques | [36][37][38] |
| Jailbreak (Roblox) | Sac de sport rempli pendant le braquage | Non trouvé | Payé à l'arrivée à la base | Arrêté : butin en cours et prime perdus. Le policier touche 400 $ plus la prime | Non trouvé | [41][42][43][45] |
| Serveurs de jeu de rôle GTA (FiveM) | Compte d'argent sale, ou objet « liasses marquées » | Non trouvé | Blanchiment : de 15 à 90 % rendus selon le serveur (réglages par défaut : 65 à 90 %) | Les objets se volent ou se saisissent | Non trouvé | [46][47][48][49] |
| Sea of Thieves | Coffres portés à deux mains | L'objet tenu en main | Vendus aux comptoirs | Coffre coulé ou volé : perdu | Livraison tendue et aimée. Sur le forum officiel, un joueur a perdu plus de 10 000 pièces dans un naufrage | [53][55][56] |
| Escape from Tarkov | Roubles, objets de valeur | Aucun repère | Non trouvé | Tout, sauf le conteneur sécurisé (12 cases au plus, le Kappa) | La tension plaît. La dureté en fait fuir certains | [60][63][97] |
| Rust | Ferraille | Non trouvé | Non trouvé | Tout, dans un sac que tout le monde peut piller | Non trouvé | [67] |
| The Division (zone sombre) | Butin « contaminé » | Sac jaune visible de tous | Extraction par hélicoptère (environ 90 s) | Le butin non extrait. Attaquer les autres est très puni | Risque lourd pour un gain faible : presque personne n'attaque les autres (analyse publiée) | [75][76] |
| The Finals | Boîte d'argent, pièces | Boîte portée, bornes de dépôt | Dépôt à une borne | Bank It : 1 000, plus tout ce qui n'a pas été déposé | Pénalité supprimée : des joueurs se tuent eux-mêmes, et c'est critiqué | [78][79][80] |
| Hunt: Showdown | Jeton de prime | Porteur révélé à tous sur la carte | Extraction | Le jeton se reprend sur le cadavre | Non trouvé | [81][82] |

**Ce qu'on en retient**

1. **On voit le butin.** Sac, mallette, coffre : les joueurs aiment porter un butin visible sous la menace (Payday [32][33], Sea of Thieves [56]).
2. **Deux états, presque partout** : porté (on peut le perdre) et à l'abri (on ne le perd plus). C'est le cas de GTA Online, Payday, FiveM, The Finals, Tarkov et Jailbreak.
3. **La valeur doit être affichée.** La cacher a déclenché la colère dans Payday 3 [29].
4. **L'argent doit servir à quelque chose.** Sinon, les joueurs le jugent inutile (Payday 2 [27][28]).
5. **La punition doit être dosée.**
   - Dans The Division, le risque était lourd et le gain faible : presque plus personne n'attaquait les autres joueurs [76].
   - Dans The Finals, la pénalité a été supprimée : des joueurs se sont tués eux-mêmes pour priver l'adversaire [79].
6. **La couleur** : le seul repère de couleur unique trouvé est la lueur jaune-vert de l'argent au sol dans GTA IV [3]. La couleur de l'argent dans GTA Online n'a pas été trouvée.
   - Autres repères : le code de couleur par valeur venu de Diablo [91] ; l'idée de colorer le sac selon sa valeur (analyse de Division [76]).
   - Les billets en euros ont une couleur par coupure : 5 gris, 10 rouge, 20 bleu, 50 orange, 100 vert, 200 jaune. Le billet grandit avec sa valeur [92].
7. **Écart entre petit et gros coup** (mes calculs, à partir des chiffres ci-dessus ; supérette = 1) :
   - Jailbreak (plafonds avec le passe payant) : station 1 500, bijouterie 5 000, banque 7 500, soit **1 : 3,3 : 5** [41]. Sans le passe, l'écart est le même.
   - GTA V solo (moyennes) : supérette 600 $, fourgon 6 000 $, soit **1 : 10** [1].
   - Sea of Thieves (milieu des fourchettes) : petit coffre 95, coffre du capitaine 830, coffre du roi 3 050, soit **1 : 9 : 32**. Le coffre rare de la fortune (20 000) donne 210 [53].
   - GTA Online : supérette environ 2 000 $, fourgon 25 000 $, Pacific Standard 1 875 000 $ (butin total d'une équipe), soit **1 : 12 : 940** [4][5][6]. Cet écart va avec les plaintes sur l'inflation [16].
   - **POINT CHAUD aujourd'hui** (milieu des fourchettes) : supérette 200, bijouterie 1 150, banque 2 750, banque internationale 7 500, soit **1 : 5,8 : 14 : 37,5**. C'est au-dessus de Jailbreak et proche du haut de Sea of Thieves (32, ou 210 avec le coffre rare), loin de GTA Online. Les fourchettes actuelles peuvent rester ; l'essai les réglera.
   - **Vol sur un passant** : 20 à 80 pièces (TM3), soit 1/4 de supérette. Dans GTA V, un piéton rapporte 1/50 d'une supérette (12 $ contre 600 $) [1]. Chez nous, le petit vol rapporte plus. C'est cohérent : il rend recherché comme un cambriolage (§6).

## 3. Le sac à dos et les poches : ce que font les jeux appréciés

| Jeu | Forme | Capacité | Effet sur le déplacement | Perte | Avis des joueurs | Sources |
|---|---|---|---|---|---|---|
| GTA Online (Cayo Perico) | Sac de sport porté | Un sac. Chaque butin prend une part : liasses 25 %, tableau 50 %, or 66,7 %. Sac plein : on ne ramasse plus rien | Non trouvé | Mode libre : 500 $ lâchés dès 5 000 $ en poche | Les choix sont discutés. Les tableaux sont jugés le pire choix ; liasses et herbe « gâchent » la place. L'or demande deux joueurs. Des joueurs gardent le sac hors braquage par une astuce | [8][9][10][11][12][17] |
| Payday 2 | Sac porté, qu'on peut lancer | Un sac | Léger : 100 %. Lourd : 75 %. Très lourd : 37,5 % (message de joueur, 2018). Pas de sprint avec l'argent ou l'or. Objet d'art très lourd : 25 % (wiki) | Non trouvé | La chaîne de sacs (on se les lance) est saluée. Les sacs sont au cœur du jeu | [22][23][24][32][33][34] |
| Payday 3 | Sac porté | 1 sac, 2 avec un talent (et un malus) | Non trouvé | Non trouvé | Non trouvé | [31] |
| Sea of Thieves | Coffre à deux mains. Les petits objets vont à la ceinture et restent visibles | Un coffre à la fois | Ni objet ni sprint avec un coffre | Lâché sur terre, il reste. Dans l'eau, il coule au bout de 5 min | La livraison est le moment le plus tendu. Des joueurs demandent à porter deux petits objets ou à courir plus vite | [53][54][56][59] |
| Escape from Tarkov | Sacs à dos, grille de cases | 20 à 48 cases | Surcharge vers 40 kg, presque immobile vers 70 kg (2020) | Tout, sauf le conteneur sécurisé | Ranger en grille plaît à certains. La surcharge a mis les joueurs en colère | [60][61][62] |
| DayZ | Vêtements et sac | Selon les vêtements | Au-delà de 6 kg, l'endurance baisse de 1,75 par kg. Le sprint ne change pas | Non trouvé | Non trouvé | [72] |
| Rust | Sac porté | Petit sac : 12 cases. Grand sac : 28 cases | Non trouvé | Tout tombe dans un sac que tout le monde peut piller | Non trouvé | [67][68] |
| Hunt: Showdown | Pas de sac : un jeton | 2 armes et 8 outils | Aucun malus (un trait fait même courir plus vite) | Porteur révélé. Jeton repris sur le cadavre. Absent d'une sortie à la fin : tout est perdu | Le trait « plus vite » est contesté | [81][83][84] |
| Jailbreak | Sac de sport du braquage | Plafond par braquage (banque : 3 750, jusqu'au double avec le passe payant le plus cher, 290 Robux). Le partenaire qui aide touche 10 % | Non trouvé | Arrêté : butin perdu | Non trouvé | [41][42][44] |
| Fortnite | Inventaire | 5 cases | Non trouvé | Tout est lâché | Non trouvé (la source dit seulement que choisir avec 5 cases est difficile) | [85][86] |
| The Division | Sac jaune visible | 6 à 9 objets | Non trouvé | Le butin non extrait | Non trouvé | [75][94] |
| Fallout 4 | Poids en livres | 200 + 10 par point de Force | En surcharge : ni course ni voyage rapide | Non trouvé | Le poids compté au détail lasse | [95][90] |

**Ce qu'on en retient**

- **Les joueurs aiment** :
  - un butin qu'on voit et qu'on rapporte sous la menace [32][33][56] ;
  - un porteur exposé et chassé : c'est le cœur de Hunt [81] (règle du jeu ; aucun avis de joueur relevé).
- **Peu de place oblige à choisir** (Cayo [10][11], Fortnite [85]). Aucune source ne dit que les joueurs aiment ça. À Cayo, ils se plaignent surtout des butins qui « gâchent » la place.
- **Les joueurs détestent** les malus de poids [61][90].
- **Ranger en grille** ne plaît qu'à une partie des joueurs [93].
- **À éviter**, par notre choix (aucun avis de joueur trouvé) : un sac plus grand vendu contre de l'argent réel, comme dans Jailbreak [41].
- **Vitesse** :
  - Hunt : aucun malus.
  - Sea of Thieves : seulement pas de course.
  - Payday 2 : 75 % avec un sac lourd, et jusqu'à 37,5 % ou 25 % pour les très lourds.
  - Tarkov va jusqu'à presque immobiliser, et ses joueurs s'en sont plaints [61].

## 4. Les espaces de rangement : ce que font les jeux appréciés

| Jeu | Lieux | Capacité | Ce qu'on range | Vol ou saisie | Avis des joueurs | Sources |
|---|---|---|---|---|---|---|
| GTA Online | Banque (par le téléphone, partout), garages, entrepôts, casiers à armes | Garages : 2, 6 ou 10 véhicules | Argent, voitures, marchandises, armes | Banque : jamais. Entrepôts attaqués par le jeu, stock perdu. La suppression des attaques a ensuite été vendue (achat dans le jeu) | Un joueur a perdu une semaine de travail dans une vente détruite. Cause non établie : d'autres joueurs, ou les hélicoptères du jeu | [12][13][18][19][20][21] |
| Red Dead Online | Camp, chariot | Chariot : 25, 50 ou 100 | Marchandises, armes (casier du camp) | Chariot attaquable sur la route | Non trouvé (le risque est sur la route : constat de l'étude) | [39][40] |
| Rust | Coffres, petite cache | 6, 18 ou 48 cases | Tout | Tout, même quand le joueur est absent. La petite cache n'a pas de serrure | Le pillage des absents est la grande plainte des joueurs seuls | [69][70][71] |
| DayZ | Caches enterrées | Une cache disparaît après environ 14 jours sans visite | Tout | Si quelqu'un la trouve. Une base est souvent trouvée en suivant un de ses membres | Non trouvé de façon fiable | [73][74] |
| Escape from Tarkov | Réserve personnelle unique, conteneur sécurisé | Réserve : 280 à 680 cases selon l'édition achetée | Tout | Réserve : jamais | Rangées de réserve vendues : certains y voient du « payer pour gagner » | [60][64][65] |
| Sea of Thieves | Le bateau (aucun coffre) | Sans limite | Butin physique | Volable jusqu'à la vente | Embuscades devant les comptoirs. Se faire dépouiller est exaspérant | [57][58] |
| Payday 2 | Planque « vitrine » | Non trouvé | L'argent, montré en tas | Non | L'argent bloqué est jugé inutile | [35][27] |
| Jeu de rôle GTA (ox_inventory) | Le joueur, coffre de voiture, boîte à gants | Joueur : 50 cases et 30 kg. Berline : 41 cases et 328 kg. Fourgon : 61 cases et 488 kg. Boîte à gants : 11 cases | Tout | Saisie par la police, qui peut rendre. Casiers de pièces à conviction | Non trouvé | [50][51][52] |
| Jailbreak | Aucun : on encaisse à la base | Non trouvé | Non trouvé | Non trouvé | Non trouvé | [45] |
| State of Decay 2 | Coffre de voiture | 4 à 8 places, un sac par place | Sacs de ressources | Non trouvé | Conseil d'un guide : toujours venir avec une voiture à grand coffre | [87][88] |
| The Division 2 | Réserve | Plus de place seulement dans l'édition la plus chère | Équipement | Non trouvé | Réserve payante critiquée | [77] |
| Fallout 76 | Coffre | 400 livres (bêta) | Tout | Non trouvé | Avis partagés : « a ruiné le jeu » pour certains, « j'aime la limite » pour d'autres | [89] |

**Ce qu'on en retient**

- **Personne ne touche à l'abri.** La plainte la plus nette vise le pillage des joueurs absents (Rust [71]). Dans GTA Online, on a fini par pouvoir supprimer les attaques d'entrepôts contre un achat dans le jeu [18] (aucune plainte citée).
- **Le butin se vole, il ne se détruit pas.** Repère mince : un joueur a perdu une semaine de travail dans une vente détruite [19].
- **Pas de place de rangement vendue contre de l'argent réel** : critiquée dans Tarkov et The Division [65][77].
- **Le risque est sur la route**, pas dans la planque (règle du chariot de Red Dead Online [39], embuscades de Sea of Thieves [58]).
- **Le coffre de voiture** est un rangement qui roule, pas un abri (State of Decay 2 [87], jeu de rôle GTA [51][52]).

## 5. Les décisions à prendre

### 5.1 Forme et couleur de l'argent

**Option A : des liasses de billets inventés, d'une seule couleur, le vert, sous trois formes selon la taille du coup.**
- **Vient de** :
  - la lueur jaune-vert de l'argent au sol dans GTA IV [3] ;
  - le billet de 100 €, qui est vert [92] ;
  - le butin en vrac de Payday 3, ramassé vite [30] ;
  - les sacs de Payday 2 [22] ;
  - les coffres à deux mains de Sea of Thieves [53].
- **Avis des joueurs** : ils aiment voir et porter le butin (chaîne de sacs de Payday [32][33], livraison de Sea of Thieves [56]).
- **Dans POINT CHAUD** :
  - Trois formes :
    - un petit vol donne une liasse ou un objet en poche ;
    - un coup moyen ou une banque remplit le sac sur le dos (TM3 : banques en « sac à traceur ») ;
    - certains grands coups (yacht, conteneur, villa) donnent un objet lourd à deux mains (TM3).
  - Le vert ne prend ni le bleu de la police ni l'orange des bandits (`STYLE.md` §4). Mais il sert déjà à la végétation et à des commerces (même section) : la lueur doit s'en distinguer, à vérifier à l'essai.
  - L'or reste doré pour les lingots et les bijoux : la couleur dit la valeur d'un coup d'œil (code de couleur de Diablo [91]).

**Option B : des billets de couleurs différentes selon la coupure, comme l'euro.**
- **Vient de** : l'euro (5 gris, 10 rouge, 20 bleu, 50 orange, 100 vert, 200 jaune) [92].
- **Avis des joueurs** : rien trouvé dans un jeu.
- **Dans POINT CHAUD** : plus « vrai ». Mais le 20 bleu et le 50 orange prendraient les couleurs des camps (`STYLE.md` §4), et plusieurs couleurs se lisent moins bien de loin.

**Option C : des pièces d'or, comme le nom de notre unité.**
- **Vient de** : Sea of Thieves (coffres de 60 à 20 000 pièces d'or) [53].
- **Avis des joueurs** : aucune plainte relevée sur la monnaie elle-même. Les plaintes portent sur la perte des coffres [55].
- **Dans POINT CHAUD** : peu crédible dans une ville moderne. On les confondrait avec les lingots.

**Recommandé : A.**
- Une seule couleur se lit de loin et respecte les couleurs des camps.
- Les trois formes existent déjà en partie dans nos règles (sac §4, lingots §6).
- Le mot « pièces » peut rester au compteur, ou les ateliers trouvent un nom inventé (§16).
- On garde seulement l'idée d'un repère lumineux.

### 5.2 Argent sale ou argent propre

**Option A : deux états, « porté » et « à l'abri », sans commission.**
- **Vient de** :
  - GTA Online : poche et banque ; dépôt par le téléphone, partout ; la banque ne se perd jamais [12][13] ;
  - Jailbreak : payé à l'arrivée à la base [45] ;
  - The Finals : dépôt à une borne [78] ;
  - Payday 2 : seuls les sacs livrés paient [34].
- **Avis des joueurs** : le trajet risqué jusqu'à l'abri est le moment aimé (Sea of Thieves [56]).
- **Dans POINT CHAUD** :
  - C'est déjà notre règle : mise à l'abri en 10 s (§10), sauvegarde en version 1 (§4).
  - Les objets volés (mallette, montre…) deviennent des pièces à la mise à l'abri, comme la vente au comptoir de Sea of Thieves [53].

**Option B : de l'argent sale à blanchir chez un receleur, contre une commission.**
- **Vient de** :
  - RDR2 : un lingot vaut environ 500 $ et ne se vend que chez un receleur [36] ;
  - serveurs FiveM : de 15 à 90 % rendus selon les réglages, soit 10 à 85 % de commission ; les réglages par défaut rendent 65 à 90 % [47][48][49] ;
  - GTA Online Money Fronts : environ 35 000 $ par mission, +10 % de « chaleur » par mission, descente à 100 % [14].
- **Avis des joueurs** : Money Fronts a été salué par un journaliste de GamesRadar [15]. Aucun avis plus large n'a été trouvé.
- **Dans POINT CHAUD** : un second trajet risqué et un lieu de plus. Cela fait des règles en plus avant la première boucle de jeu (J1, J2).

**Option C : une partie de l'argent bloquée.**
- **Vient de** : Payday 2 (80 % sur un compte qu'on ne peut pas retirer, 20 % à dépenser) [26].
- **Avis des joueurs** : beaucoup jugent ce compte inutile [27]. L'argent ne sert plus une fois l'équipement acheté [28].
- **Dans POINT CHAUD** : à éviter.

**Recommandé : A pour le prototype ; B à reprendre en version 1** si les joueurs manquent de buts.
- Point à surveiller : l'argent à l'abri doit servir (leçon de Payday [27][28]).
- Aujourd'hui, il n'achète à la boutique que des tenues, des masques et des accessoires (§4). Le garage « payant » de TM3 n'est pas prévu par cette règle : à trancher.

### 5.3 Forme et capacité du sac

**Option A : un sac de sport sur le dos, plafonné en pièces, qui ne ralentit pas.**
- **Vient de** :
  - Jailbreak : le sac a un plafond par braquage (banque : 3 750, jusqu'à 7 500 avec le passe payant) [41] ;
  - Cayo Perico : sac plein, on ne ramasse plus rien [8] ;
  - Hunt : porter le butin ne ralentit pas, mais le porteur est révélé à tous [81][82].
- **Chiffre : environ 1 000 pièces.**
  - Ce n'est pas un chiffre de Jailbreak. Là-bas, un sac contient tout un braquage, même la banque [41].
  - Chez nous, le chiffre vient du plus gros lieu ordinaire de TM3 : l'hypermarché, 900 pièces au plus (chiffre non sourcé). On arrondit à 1 000. C'est une adaptation.
  - Une bijouterie (800 à 1 500, TM3 ; c'est un grand coup en §6) peut donc remplir 2 sacs.
  - Une banque (2 000 à 3 500, TM3) remplit 2 à 4 sacs : il faut 2 à 4 bandits.
  - La banque internationale (6 000 à 9 000) remplit 6 à 9 sacs, plus que nos 5 bandits : il faut aussi les coffres de voiture.
  - Cayo Perico montre aussi qu'une équipe complète emporte plus [8][9].
- **Aspect** :
  - un sac sombre qui gonfle en 4 tailles, comme le remplissage par parts de Cayo [8] ;
  - des liasses vertes dépassent quand il est plein ;
  - visible de tous : la police doit le voir, c'est un objet illégal (§8).
- **Avis des joueurs** :
  - la place limitée oblige à choisir (Cayo [10][11], Fortnite [85]). Aucune source ne dit que les joueurs aiment ça ; à Cayo, ils se plaignent des butins qui « gâchent » la place ;
  - la vitesse normale évite la colère contre les malus de poids (Tarkov [61], PC Gamer [90]).

**Option B : un sac en 4 parts, chaque objet en prenant un nombre fixe.**
- **Vient de** : Cayo Perico (liasses 25 %, tableau 50 %, or 66,7 %) [8].
- **Avis des joueurs** : les choix sont discutés, et certains butins sont jugés gâcher la place [10][11].
- **Dans POINT CHAUD** : il faudrait fixer une part pour chacun des 16 objets que portent les civils. Beaucoup de réglages.

**Option C : un sac lourd qui ralentit.**
- **Vient de** : Payday 2 (pas de sprint avec un sac d'argent ou d'or [22] ; 75 % de la vitesse avec un sac lourd [23]).
- **Avis des joueurs** : la chaîne de sacs plaît [32][33], mais les malus de poids sont détestés ailleurs [61][90].
- **Dans POINT CHAUD** : le sac rend déjà recherché (§8) et ralentit déjà l'oubli (×0,5, §5). Un malus de vitesse ferait une troisième punition. Repère : dans Division, un risque lourd pour un gain faible a fait disparaître les attaques entre joueurs [76].

**Recommandé : A.** C'est simple, lisible, et cela pousse les 5 bandits à faire les grands coups ensemble.
- Cela règle aussi deux points :
  - **pas d'arme dans le sac** : la règle des 2 armes s'applique (§6), comme les 2 armes de Hunt [83] ;
  - les munitions trouvées vont directement dans la réserve des armes, déjà codée (plafonds 90 et 200, §6).
- Lancer son sac à un allié (Payday [24][32]) : à essayer après T06a.

### 5.4 Les poches

**Option A : 3 petites poches, un objet par poche, 200 pièces au plus par objet.**
- **Vient de** :
  - Fortnite : 5 cases en tout [85]. On retire nos 2 armes (§6) : il reste 3 cases. Le 3 est donc un calcul de notre part, pas un chiffre de Fortnite ;
  - Sea of Thieves : les objets tenus d'une main vont à la ceinture et restent visibles [54].
- **Le chiffre de 200** (§6) devient la valeur la plus haute d'un objet de poche.
  - Il correspond au plus gros vol sur un passant dans TM3 : l'homme d'affaires, 80 à 200 pièces.
  - Au-dessus, l'objet va dans le sac (exemple : la montre du milliardaire, 400 pièces).
- **Avis des joueurs** : non trouvé. Fortnite dit seulement que choisir avec 5 cases est difficile [85].
- **Dans POINT CHAUD** :
  - après 3 civils volés, il faut un sac ou passer à la planque ;
  - à terre, on garde ses poches. Dans GTA Online, on garde son liquide sous 5 000 $, mais 500 $ d'hôpital sont pris sur la banque [12] ;
  - arrêté, on perd ses poches (§8 : le butin porté est saisi).

**Option B : pas de poche, tout va dans le sac.**
- **Vient de** : Jailbreak (le sac seul) [41].
- **Dans POINT CHAUD** : voler un téléphone ferait porter un sac, objet illégal visible. C'est trop pour un petit vol, et cela contredit §6.

**Option C : une poche « sûre » que la police ne saisit pas.**
- **Vient de** :
  - Tarkov : conteneur gardé à la mort, 12 cases au plus avec le Kappa [60][97] ;
  - Arc Raiders : 1 case, jusqu'à 3 avec des améliorations [66].
- **Avis des joueurs** : aucune source sur le conteneur lui-même. La colère de 2024 contre l'édition la plus chère de Tarkov visait surtout un mode coopératif réservé à ses acheteurs [96].
- **Dans POINT CHAUD** : l'arrestation compterait moins. C'est contraire au but de 50 % de victoires par camp (§10).

**Recommandé : A.**

### 5.5 Ce qui va dans les mains (objets lourds)

**Option A : un seul objet lourd à la fois, sans arme ni course ; caisses et cartons en marchant à 75 %.**
- **Vient de** :
  - Sea of Thieves : un coffre à la fois, ni objet ni sprint [53] ;
  - Payday 2 : 75 % de la vitesse avec un sac lourd, d'après un seul message de joueur de 2018 [23].
- **Chiffre** :
  - 75 % remplace le 70 % de la caisse de lingots, écrit dans `GAME_DESIGN.md` §6 (hypothèse sans source). Il faut l'accord du créateur. Le 75 % vaut pour tous les objets lourds : caisses, cartons.
  - Le tableau (8 kg, TM3) se porte à vitesse normale, mais sans course. C'est la règle du coffre de Sea of Thieves, qui ne parle que du sprint [53]. Il y a donc deux vitesses (100 % et 75 %), pas une.
- **Lâché** : l'objet reste au sol, comme un coffre sur terre dans Sea of Thieves [53]. Un bandit le reprend en E 2 s (TM3).
- **Avis des joueurs** : la livraison d'un coffre est le moment le plus tendu, et il plaît [56]. Des joueurs demandent à courir un peu plus vite [59].

**Option B : trois vitesses selon le poids (règle actuelle de TM3 : 70, 85 et 90 %).**
- **Vient de** : Payday 2 a trois paliers, 100, 75 et 37,5 % [23] (25 % pour un objet d'art très lourd, d'après le wiki [24]).
- **Dans POINT CHAUD** : 70 %, 85 % et 90 % n'ont aucune source, et ce sont trois chiffres de plus à régler. Les paliers à 37,5 % ou 25 % rappellent la surcharge de Tarkov, mal reçue [61].

**Recommandé : A.** Une règle courte, appuyée sur Sea of Thieves et sur un message de joueur de Payday 2. Elle donne un vrai choix : fuir vite sans la caisse, ou lentement avec.

### 5.6 Le coffre de voiture

**Option A : des places. Une place = un sac ou un objet lourd. 2 places par voiture, 3 par fourgon.**
- **Vient de** :
  - State of Decay 2 : coffres de 4 à 8 places, un sac par place [87] ;
  - jeu de rôle GTA : le fourgon a environ 1,5 fois la place d'une berline (61 cases contre 41) [51]. C'est le même rapport que nos 3 contre 2 (TM3).
- **Pourquoi moins de places que State of Decay 2** : nos objets sont gros (caisse de 50 kg), et le coffre ne doit pas devenir un abri.
- **Avis des joueurs** : un guide conseille de toujours venir avec une voiture à grand coffre [88]. Le coffre donne un vrai rôle à la voiture.
- **Dans POINT CHAUD** :
  - Le coffre est saisi avec la voiture (TM3 ; §10).
  - Un sac rangé dans le coffre n'est plus porté. Comme pour la corbeille (TM3), il n'est donc plus une raison d'être recherché. Le statut déjà gagné reste jusqu'à chaleur 0 (§8), et la voiture peut être signalée (§5). À mesurer à l'essai.
  - Si la voiture est cassée, le contenu du coffre tombe au sol : rien n'est détruit (repère mince de GTA [19]).

**Option B : des cases et des kilos.**
- **Vient de** : ox_inventory (berline : 41 cases et 328 kg ; fourgon : 61 cases et 488 kg) [51].
- **Avis des joueurs** : compter le poids au détail lasse [90].

**Option C : coffre réservé aux objets lourds (règle actuelle).**
- **Dans POINT CHAUD** : le sac reste sur le dos. La voiture ne sert pas à emporter un gros coup en argent (la banque internationale ne tient pas dans 5 sacs).

**Recommandé : A.**

### 5.7 Planque et rangement dédié : où, combien, quoi

**Option A : une seule réserve par personnage, la même dans toutes les planques, que personne ne peut toucher, sans plafond.**
- **Où** :
  - on dépose son butin dans les 6 planques et aux 4 points d'extraction déjà placés (`Lieux_VilleNeuve.csv`) ;
  - on reprend ses affaires seulement en planque ;
  - comme la banque de GTA Online, joignable partout [13], et la réserve unique de Tarkov [64] ;
  - au prototype, rien n'est sauvegardé (§4 point 4) : la réserve ne dure que le temps de la partie. Elle est sauvegardée en version 1.
- **Combien** : pas de plafond pour l'argent.
  - La limite du coffre de Fallout 76 (400 livres à la bêta) a fâché une partie des joueurs ; d'autres l'aimaient [89].
  - La place vendue dans Tarkov et The Division est critiquée [65][77].
- **Quoi** :
  - **l'argent**, montré en tas qui grossit dans la planque (comme dans Payday 2 [35]). Il ne ressort pas en liquide : il se dépense à la boutique ;
  - **les armes en plus** : on choisit ses 2 armes parmi celles qu'on a rangées, comme le casier à armes du camp de Red Dead Online [40]. Les casiers de GTA Online ne servent qu'à retirer des armes de la roue de choix, sans limite d'armes portées [20]. Pas de plafond (le prototype n'a que 4 armes, §6) ;
  - **les tenues**, puisqu'on peut changer de tenue en planque (§5).
- **Personne n'y touche** : ni la police ni les autres joueurs, même quand le joueur est absent.
  - §8 garde déjà la planque lors d'une arrestation ; cette règle l'étend aux autres joueurs et aux absents.
  - Le bandit, lui, peut toujours être vu et arrêté en planque (§5 : « la planque n'est pas invincible »).
  - Repère : le pillage des absents est la grande plainte de Rust [71].
  - Repère : GTA Online a fini par vendre (dans le jeu) la suppression des attaques d'entrepôt [18].
- **Cache temporaire** en ville : la corbeille de TM3 (E 2 s, 3 min) suffit. Elle joue le rôle de la petite cache sans serrure de Rust [69].

**Option B : un coffre dans chaque planque, que les autres peuvent piller.**
- **Vient de** :
  - Rust : coffres de 18 et 48 cases, petite cache de 6 cases sans serrure [69][70] ;
  - DayZ : une base est souvent trouvée en suivant un de ses membres [74].
- **Avis des joueurs** : le pillage des joueurs absents est détesté [71].
- **Dans POINT CHAUD** : contraire à « on entre et on sort quand on veut », et contraire à §8.

**Option C : un coffre commun à une bande.**
- **Dans POINT CHAUD** : à voir en version 1, avec les alliances (§7). Les études n'ont trouvé aucun chiffre de référence.

**Recommandé : A.**

### 5.8 Ce qui se perd à terre et à l'arrestation

**Option A : tout ce qu'on porte change de mains ; rien n'est détruit.**
- **À terre** : le sac et l'objet porté à deux mains tombent.
  - N'importe quel bandit les reprend (E 1 s pour un sac, §4 ; E 2 s pour une caisse, TM3).
  - La police, elle, les saisit.
  - On garde ses poches.
- **Arrêté** :
  - le sac, l'objet porté et les poches sont saisis ;
  - le couteau et le pistolet de départ sont rendus ;
  - la planque est gardée (§8).
- **Les scellés** : tout ce qui est saisi va aux scellés du commissariat. Un grand coup peut aller l'y reprendre (salle des scellés, TM3).
  - Un sac resté au sol plus de 180 s (T06a) y part aussi.
  - Limites :
    - la salle est plafonnée à 5 000 pièces (TM3) : il faut relever le plafond ou accepter une perte au-delà ;
    - la salle vient « plus tard » (TM3) : au prototype, le butin saisi disparaît.
- **Vient de** :
  - Jailbreak : arrêté, on perd le butin en cours et la prime ; le policier touche 400 $ plus la prime [42][43] ;
  - Hunt : le jeton se reprend sur le cadavre [81] ;
  - Fortnite : tout est lâché [86] ;
  - jeu de rôle GTA : la saisie est mise à part et peut être rendue ; casiers de pièces à conviction [50][52] ;
  - GTA Online : on garde son liquide sous 5 000 $ en poche, mais 500 $ d'hôpital sont pris sur la banque [12].
- **Avis des joueurs** : les sources sont minces.
  - Un joueur a perdu une semaine de travail dans une vente détruite [19].
  - Un journaliste raconte avec plaisir ses embuscades pour voler le butin des autres [58].
  - À confirmer à l'essai.
- **Déconnexion pendant une fuite** : on la traite comme une mise à terre, le sac tombe.
  - Repère : dans Hunt, un joueur qui n'est pas à une sortie à la fin du chrono perd tout [81]. Hunt parle du chrono, pas de la déconnexion.
  - Sans cette règle, quitter le jeu sauverait le butin.
  - À montrer au créateur : cette règle limite « on sort quand on veut » pendant une fuite.

**Option B : une perte partielle.**
- **Vient de** : GTA Online (500 $ lâchés dès 5 000 $ en poche, soit 10 % au seuil) [12].
- **Dans POINT CHAUD** : l'arrestation compterait peu, et la police gagnerait peu.

**Option C : une poche sûre jamais saisie** (voir 5.4, option C).

**Recommandé : A.** C'est notre règle actuelle (§4, §8), complétée.
- La perte reste dosée : on ne perd jamais ce qui est à l'abri. Repère de Division : quand le risque pèse plus que le gain, les joueurs évitent l'action risquée (là-bas, attaquer les autres) [76].
- Personne ne meurt (§6 « Mise à terre ») : le piège de The Finals, où l'on se tue pour priver l'adversaire [79], ne se pose pas. Seule la déconnexion pourrait servir à échapper à la saisie, d'où la règle ci-dessus.
- **Prime du policier** : le principe est déjà écrit (§5, version 1). Repère pour le montant : Jailbreak donne 400 $ par arrestation, pour des sacs de 750 à 8 000 $ [41][42]. Le chiffre est à fixer à l'essai.

## 6. Sources

**Limites**
- La limite de recherches web a été atteinte pendant les études, et de nouveau pendant cette vérification.
- Mad City : rien de fiable trouvé.
- Pages qui n'ont pas pu être lues en entier : les pages Fandom (Jailbreak, Payday, Red Dead), la page d'aide de Rockstar, Sportskeeda (Pacific Standard) et PC Gamer [43][56]. Leurs chiffres viennent des extraits des moteurs de recherche et n'ont pas été revérifiés.
- Les vitesses de Payday 2 viennent d'un message de joueur du 15/01/2018 (vérifié).
- La part dépensable de Payday 2 est de 20 % selon un guide, 10 % selon une note officielle de 2013.
- Les chiffres de Tarkov datent de 2020, sauf le conteneur Kappa [97].
- Pour [49], la page parle d'un « taux de change » (65 par défaut, de 15 à 80) sans dire s'il s'agit de la part rendue ou de la taxe.
- La plupart des chiffres viennent de wikis et de guides de joueurs : ils ont pu changer depuis.

**GTA V et GTA Online**
1. https://www.grandtheftwiki.com/Armed_Robbery_in_GTA_V
2. https://www.grandtheftwiki.com/Hospitals
3. http://www.grandtheftwiki.com/$
4. https://gta.wiki/w/Robberies
5. https://www.gtabase.com/gta-online/jobs/armored-truck-robberies
6. https://www.sportskeeda.com/gta/what-pacific-standard-heist-payout-gta-online
7. https://support.rockstargames.com/articles/5WKW0Tzi4Igw8JnbCWntA0/payout-not-decreasing-when-shot-in-the-pacific-standard-finale-with-double-gta-active-in-gta-online
8. https://sportskeeda.com/gta/how-many-secondary-targets-can-carry-gta-online-s-cayo-perico-heist
9. https://www.gtaboom.com/Cayo_Perico_Heist:_Secondary_Targets_Guide
10. https://gfuel.com/blogs/news/gta-online-cayo-perico-heist-payout-guide
11. https://steamcommunity.com/app/271590/discussions/0/4626981323674804806/
12. https://mein-mmo.de/en/gta-online-how-much-money-do-you-lose-when-you-die,657907
13. https://www.gamepressure.com/gtaonline/protect-your-money-against-other-players/zf5c1f
14. https://www.gtaboom.com/money-fronts-guide-eb4f
15. https://www.gamesradar.com/games/action/gta-onlines-new-money-fronts-update-is-a-solo-friendly-breaking-bad-fantasy-and-its-the-most-fun-ive-had-in-the-games-12-year-run
16. https://www.usgamer.net/articles/gta-online-has-an-inflation-problem
17. https://www.sportskeeda.com/gta/how-get-duffel-bag-gta-online-exploit
18. https://gta.wiki/w/Warehouses/Raids
19. https://www.gfinityesports.com/article/gta-online-week-of-grinding-sale
20. https://leo3418.github.io/collections/gta-online-guides/gun-lockers
21. https://www.gtabase.com/grand-theft-auto-v/guides/property-types/garages

**Payday 2 et 3**

22. https://steamcommunity.com/app/218620/discussions/8/627457521176416338
23. https://steamcommunity.com/app/218620/discussions/8/2595630410189673547/
24. https://payday.fandom.com/wiki/Transporter
25. https://steamcommunity.com/app/218620/discussions/8/35220315665337778/?ctp=2
26. https://gamertweak.com/what-is-offshore-account-payday-2
27. https://steamcommunity.com/app/218620/discussions/8/1489992713706566550
28. https://tvtropes.org/pmwiki/pmwiki.php/Payday2/TropesMToZ
29. https://www.dexerto.com/gaming/payday-3-players-outraged-after-uncovering-hidden-value-of-money-bags-2317014/
30. https://payday.fandom.com/wiki/Loot_(Payday_3)
31. https://www.paydaythegame.com/news/payday3/2025/09/new-skill-system-preview
32. https://www.gamesradar.com/payday-2-essentials-guide-walkthrough/2
33. https://www.inkl.com/news/payday-2-crimewave-edition-review-wildly-violent-heartwarmingly-co-operative
34. https://www.gameskinny.com/reviews/bag-the-loot-a-payday-2-review/
35. https://steamcommunity.com/app/218620/discussions/8/2333276539600874003

**Red Dead Redemption 2 et Red Dead Online**

36. https://primagames.com/tips/how-sell-gold-bars-red-dead-redemption-2
37. https://reddead.fandom.com/wiki/Money
38. https://kotaku.com/red-dead-onlines-economy-is-broken-1830751794
39. https://www.rdr2.org/guides/red-dead-online-trader-role-guide/
40. https://finalboss.io/1200-hours-later-the-hidden-weapon-locker-in

**Jailbreak (Roblox)**

41. https://jailbreak.fandom.com/wiki/Gamepasses
42. https://jailbreak.fandom.com/wiki/Arrest
43. https://pcgamer.com/roblox-jailbreak-guide
44. https://driffle.com/blog/how-to-make-money-fast-in-jailbreak/
45. https://progameguides.com/roblox/best-locations-to-rob-in-roblox-jailbreak/

**Serveurs de jeu de rôle GTA (FiveM)**

46. https://rex-studio.gitbook.io/rex-studio-docs/fivem-low-cost/wash-machine
47. https://forum.cfx.re/t/esx-qb-black-money-wash-high-configurable/5314386
48. https://echoscripts.tebex.io/package/7139214
49. https://forum.cfx.re/t/esx-advanced-money-wash/4965386
50. https://overextended.dev/docs/ox_inventory
51. https://raw.githubusercontent.com/overextended/ox_inventory/main/data/vehicles.lua
52. https://overextended.dev/docs/ox_inventory/Functions/Server

**Sea of Thieves**

53. https://seaofthieves.wiki.gg/wiki/Treasure_Chests
54. https://mp1st.com/news/sea-of-thieves-update-1-338-626-released-this-september-19
55. https://www.seaofthieves.com/pt-br/community/forums/post/607501
56. https://pcgamer.com/the-best-moments-from-the-sea-of-thieves-beta
57. https://www.gameinformer.com/games/sea_of_thieves/b/xboxone/archive/2018/03/23/game-informer-sea-of-thieves-xbox-one-review.aspx
58. https://www.pcgamer.com/uk/ive-become-the-worst-kind-of-sea-of-thieves-pirate-the-outpost-ambusher/
59. https://www.seaofthieves.com/ru/community/forums/post/1622119

**Escape from Tarkov et Arc Raiders**

60. https://www.gamepressure.com/escape-from-tarkov/how-do-i-keep-my-items-after-death/zdcfd0
61. https://mein-mmo.de/en/escape-from-tarkov-looting-in-the-looter-shooter-is-now-punished-players-are-angry,481351
62. https://pcgamer.com/escape-from-tarkov-is-a-daunting-and-savage-evolution-of-battle-royale
63. https://gamingbolt.com/escape-from-tarkov-1-0-must-reward-its-players-or-lose-them
64. https://primagames.com/tips/how-to-upgrade-stash-space-in-escape-from-tarkov
65. https://mein-mmo.de/en/escape-from-tarkov-now-sells-expansions-for-your-stash-some-players-fear-its-pay2win,1096300/
66. https://allthings.how/arc-raiders-safe-pockets-increase-slots-and-keep-loot-on-death

**Rust**

67. https://gamerempire.net/rust-what-happens-when-you-die/
68. https://rust.facepunch.com/news/bags-to-riches
69. https://rusthelp.com/items/small-stash
70. https://rusthelp.com/items/large-wood-box
71. https://devtrackers.gg/rust/p/da080db2-open-letter-to-facepunch-if-you-don-t-like-bunkers-you-should-nerf-offline-raiding

**DayZ**

72. https://dayz.wiki.gg/wiki/Stamina
73. https://guildorder.com/hi/games/dayz/guides/stash-burial-cache-discipline
74. https://guildorder.com/games/dayz/wiki/base-building-and-raiding

**The Division**

75. https://thedivision.wiki.fextralife.com/Dark+Zone
76. https://www.gamedeveloper.com/design/the-dark-zone-versus-the-prisoner-s-dilemma
77. https://mp1st.com/news/the-division-2-stash-space-locked-behind-the-ultimate-edition

**The Finals**

78. https://www.videogamer.com/news/the-finals-update-3-6-0-patch-notes
79. https://www.videogamer.com/?p=1086305
80. https://www.thefinals.wiki/wiki/Bank-It

**Hunt: Showdown**

81. https://huntshowdown.wiki.gg/wiki/Bounty
82. https://huntshowdown.wiki.gg/wiki/HUD
83. https://www.huntshowdown.com/player-guide
84. https://steamcommunity.com/app/594650/discussions/8/4691153621053047625

**Fortnite**

85. https://mein-mmo.de/en/fortnite-waffen-items-mitnehmen-inventar,441142
86. https://dev.epicgames.com/documentation/fortnite/item-drop?lang=en-US

**State of Decay 2**

87. https://gosunoob.com/?p=115645
88. https://almarsguides.com/computer/games/stateofdecay2/walkthrough/scavenging/

**Fallout**

89. https://www.rpgsite.net/news/7941-fallout-76-s-beta-limits-how-many-items-you-can-stash-away-and-frustrated-players-are-already-hitting-the-cap
95. https://fallout.wiki/wiki/Carry_Weight_(Fallout_4)

**Repères généraux**

90. https://www.pcgamer.com/encumbrance-sucks-so-why-is-it-still-so-common
91. https://en.wikipedia.org/wiki/Loot_system
92. https://www.centralbankmalta.org/en/euro-banknotes
93. https://www.reddit.com/r/gamedesign/comments/1hwqe8y/rpgsurvival_inventory_why_grids

**Compléments**

94. https://mein-mmo.de/en/the-division-alle-40-perks,66559/ (The Division)
96. https://www.pcgamesn.com/escape-from-tarkov/unheard-edition-new-mode (Escape from Tarkov ; la colère visait le mode coopératif)
97. https://eft-ammo.com/wiki/tarkov-secure-container (Escape from Tarkov : Kappa 4×3, 12 cases ; Gamma 3×3, 9 cases)

## Vérification

**Corrigé**

- Payday 3 : la source donne 2 550 $ par sac, mais ses propres exemples donnent environ 1 800 $ (10 800 $ pour 6 sacs) ; la fourchette est notée.
- Payday 3 : les avis Steam « plutôt négatifs » viennent surtout de la progression par défis, pas des sacs cachés (Dexerto [29]).
- Tarkov : le plus grand conteneur sécurisé a 12 cases (Kappa 4×3, source [97], déjà citée par l'étude), pas 9.
- Tarkov [96] : la colère contre l'édition la plus chère visait un mode coopératif réservé, pas un conteneur ; la source ne parle d'aucun conteneur.
- FiveM [49] : réglage de 15 à 80 (65 par défaut). La plage passe de « 65 à 90 % rendus » à « 15 à 90 % (65 à 90 % par défaut) », et la commission de « 10 à 35 % » à « 10 à 85 % ».
- GTA Online [12] : « rien n'est perdu sous 5 000 $ » devient « on garde son liquide, mais 500 $ d'hôpital sont pris sur la banque ».
- GTA Online [19] : il s'agit d'un seul joueur, et la cause n'est pas établie (peut-être les hélicoptères du jeu). Retiré : « détruites par d'autres joueurs » et « les joueurs en colère ».
- Money Fronts [15] : « très salué » devient « salué par un journaliste » ; c'est l'avis d'une seule personne.
- Division [76] : l'analyse dit que presque personne n'attaque les autres (gros risque, gain faible), pas que « plus personne ne prend de risque ». Corrigé en 2, 5.3 et 5.8.
- Fallout 76 [89] : les avis sont partagés (« ruiné le jeu » contre « j'aime la limite »), pas une colère générale.
- Fortnite [85] et Cayo [10][11] : aucune source ne dit que les joueurs aiment choisir avec peu de place. « Ça plaît » est retiré en 3, 5.3 et 5.4.
- Avis de Division [75][94], de Red Dead Online, de DayZ et de Jailbreak (sac payant) : ce sont des wikis, des guides ou un constat de l'étude, pas des avis de joueurs. Passés en « non trouvé » ou en « à éviter (notre choix) ».
- Casiers à armes de GTA Online [20] : ils cachent des armes de la roue, sans limite d'armes portées. Ce n'est plus un repère pour la réserve d'armes ; il reste celui de Red Dead Online.
- Jailbreak : « banque 3 750 à 7 500, doublé par un passe » comptait le doublement deux fois ; c'est 3 750, ou 7 500 avec le passe.
- Plafond de 1 000 pièces : il était présenté « comme dans Jailbreak ». C'est une adaptation à partir de l'hypermarché (non sourcé), et la bijouterie (800 à 1 500) peut dépasser un sac.
- Mains : le résumé disait « 75 % pour tout objet lourd », alors que 5.5 met le tableau à 100 %. Les deux vitesses sont maintenant écrites. Le 75 % repose sur un seul message de joueur et change le 70 % de `GAME_DESIGN.md` §6 : il faut l'accord du créateur.
- 5.1 A : « un gros coup donne un objet lourd » contredisait TM3, où les banques paient en sac. Seuls yacht, conteneur et villa donnent un objet lourd.
- « Rien n'est jamais détruit » contredisait le plafond de 5 000 pièces des scellés (TM3) et l'absence de scellés au prototype. C'est ajouté aux points à trancher.
- Garage payant : §4 ne parle que de la boutique ; c'est un point à trancher plutôt qu'une contradiction stricte (§16 cite déjà un « dépanneur payant »).
- Planque intouchable : §8 ne la protège qu'à l'arrestation. La règle est présentée comme une extension, avec le rappel de §5 (le bandit peut être vu en planque).
- Prototype : la réserve de planque n'est sauvegardée qu'en version 1 (§4 point 4) ; c'est ajouté.
- Sac dans le coffre : il n'est plus une raison d'être recherché, mais le statut reste jusqu'à chaleur 0 (§8).
- Couleur : « aucun jeu n'impose une couleur unique » devient « seul repère trouvé : la lueur jaune-vert de GTA IV ». Le vert est aussi utilisé pour la végétation et des commerces (`STYLE.md` §4) : c'est un risque de lisibilité, ajouté.
- Écarts : POINT CHAUD (37,5) dépasse le coffre du roi de Sea of Thieves (32) ; formulé « proche du haut de Sea of Thieves ».
- Vitesse : « seul Tarkov va jusqu'à presque immobiliser » oubliait les 37,5 % et 25 % de Payday 2.
- Rust [71] : la plainte vient des joueurs seuls. DayZ [74] : c'est une base qu'on trouve en suivant ses membres, pas une cache.
- Déconnexion : le repère de Hunt porte sur le chrono, pas sur la déconnexion. La règle limite « on sort quand on veut » pendant une fuite : à montrer au créateur.
- Poches : le chiffre 3 (5 cases de Fortnite moins nos 2 armes) est signalé comme un calcul, pas un chiffre de Fortnite.

**Confirmé** (projet ou web) :
- dans le projet : `GAME_DESIGN.md` §4, §5, §6, §8, §10, §13 et §16 ; `Butin.csv` ; les montants de TM3 ; 6 planques et 4 extractions ; 16 objets de civils, dont 7 sans valeur ; plafonds de munitions déjà codés ; sac au sol 180 s et armes dans le sac (T06a, 20/10) ;
- sur le web : valeurs des coffres de Sea of Thieves (petit 60 à 130, capitaine 560 à 1 100, roi 3 000 à 3 100, fortune 20 000 ; pas de sprint ; coule après 5 min) ; ox_inventory (41 cases / 328 kg, 61 / 488, boîte à gants 11) ; Money Fronts (35 000 $, +10 %, coffre de 100 000 $, +8 % toutes les 48 min) ; vitesses de Payday 2 (100 / 75 / 37,5 %, message du 15/01/2018) ; lueur jaune-vert de GTA IV et un compte par personnage dans GTA V ; Arc Raiders (1 à 3 cases) ; The Finals (pénalité de groupe supprimée, suicide pour priver des 500 $) ; analyse de Division (sac coloré selon la valeur).

**Non revérifié** (pages bloquées ou limite de recherches atteinte) :
- les chiffres de Jailbreak (400 $, 290 Robux, plafonds) ;
- les montants du Pacific Standard ;
- l'avis de PC Gamer sur Sea of Thieves [56].

Aucun fichier du projet n'a été modifié.

## 7. Complément du 06/11 (session argent-sac, fiche `TASKS/T06s-argent-sac-rangement.md`)

> Les 8 décisions de la partie 5 ne changent pas. Ce complément ajoute ce qui manquait pour écrire la fiche : la valeur de chaque objet, la méthode technique dans UE 5.8 et six points restés ouverts.

### 7.1 La valeur de chaque objet (catalogue de `Data/Sac.csv`)

**Méthode.** Aucun montant nouveau n'est inventé. Chaque objet reprend une fourchette déjà écrite :
- d'abord celle de la carte vivante (`TASKS/TM3-fonctions-elements.md`, validée le 06/11 ; fourchettes des civils l.187-193, des grands coups l.218, l.257, l.265, l.287, l.305) ;
- sinon la fourchette du civil ou du lieu le plus proche, dite à chaque ligne.
- Ces montants ont été posés sans source, mais leur échelle reste entre Jailbreak et Sea of Thieves (partie 2, point 7) ; l'essai du créateur les règle (CSV).
- **Rangement** : la règle de la partie 5.4 A. Un objet de 200 pièces au plus va dans une poche ; au-dessus, dans le sac ; un objet lourd, dans les mains (5.5 A).

| Objet (`Civils.csv`, `Butin.csv`, TMF) | Qui le porte ou où on le trouve | Valeur (pièces) | Rangement | D'où vient la valeur |
|---|---|---|---|---|
| Liasses (`PIECES`) | fouille, caisses, coffres | le montant tiré | sac | `Butin.csv` |
| Téléphone | 10 civils | 20 à 50 | poche | TMF l.190 (jeune : téléphone, sacoche) |
| Sacoche | jeune de cité | 20 à 50 | poche | TMF l.190 |
| Écouteurs | joggeuse | 20 à 50 | poche | même fourchette que le téléphone (accessoire du téléphone) |
| Radio | vigile (`CIVIL_15`, si le créateur le garde comme civil : L0) | 20 à 50 | poche | même fourchette que le téléphone (appareil de poche) |
| Portefeuille | 4 civils | 20 à 80 | poche | TMF l.189 (passant). TMF l.187 donne 80 à 200 pour « la mallette ou le portefeuille » de l'homme d'affaires : chez lui, la mallette et la montre portent ce montant |
| Sac à main, cabas | passants | 20 à 80 | poche | TMF l.189 |
| Sac isotherme | livreur | 20 à 80 | poche | fourchette du cabas (sac tenu à la main, même passant de rue) |
| Caisse (`caisse`) | serveur de café (`CIVIL_14`) | 10 à 40 | poche | TMF l.165 (terrasses de café : même lieu) |
| Appareil photo, sac à dos, sac banane | touriste, étudiant | 30 à 80 | poche | TMF l.188 (touriste) |
| Mallette, montre | homme d'affaires, homme en qamis | 80 à 200 | poche | TMF l.187 |
| Ordinateur | étudiant | 80 à 200 | poche | fourchette de la mallette (objet de travail de valeur, logique du réel de GD §3) |
| Poussette | mère de famille | — | — | question au créateur (fiche T06s) |
| Montre en or | milliardaire | 400 | sac | TMF l.193 ; partie 5.4 |
| Bijoux | bijouterie (V1) | le montant tiré (800 à 1 500 par lieu) | sac, traceur | TMF l.77 |
| Liasses tracées | banque (TB1) | le montant tiré (2 000 à 3 500 par lieu) | sac, traceur | TMF l.75 |
| Cartouches | bar-tabac (J2, selon la décision 5 du plan) | 9 l'unité, 10 à 30 par bar-tabac | sac | `TASKS/JEU-commerces.md` §7 (réel : une vingtaine de cartouches ≈ 1 300 € ; 1 pièce ≈ 7,5 €) |
| Aliments (achetés) | commerces ouverts (J2) | petit 1, moyen 2 (prix d'achat) ; pas changés en pièces à l'abri | poche | `TASKS/JEU-commerces.md` §7 (snacks de GTA V) |
| Distributeur forcé | distributeur (J2, selon la décision 5 du plan) | 60 à 190 (en pièces) | sac | `TASKS/JEU-distributeurs.md` §8 |
| Liasse d'un retrait (carte volée) | distributeur (J3, T06d-2) | 60 à 200 | poche | `TASKS/JEU-distributeurs.md` §8 |
| Sac de billets | fourgon blindé (V1) | 600 (10 kg) | sac, traceur | TMF l.265 |
| Caisse de lingots | yacht (J2) | 1 500 (50 kg) | mains, traceur | TMF l.218 |
| Carton d'électronique | conteneur (V1) | 400 (25 kg) | mains | TMF l.257 |
| Tableau | villa (V1) | 1 500 (8 kg) | mains, traceur | TMF l.305, l.307 |
| Voiture d'exposition | concession (V1) | 2 000 | la voiture elle-même | TMF l.287 |
| Sacoche à outils (`sacoche_outils`) | ouvrier (`CIVIL_08`, ajouté par pnj-civils le 06/11) | donne un pied-de-biche | poche | TMF l.191 |
| Équipement : pied-de-biche, badge, carte bancaire, manifeste, disqueuse | civils, port | 0 (il sert, il ne se vend pas) | poche | TMF l.187, l.191, l.257 ; GD §4 |

**Liens.** Le serveur tire la valeur au moment du vol, dans la fourchette, et l'objet la garde : le joueur voit toujours ce que vaut ce qu'il porte (leçon de Payday 3, partie 2, point 3). Les durées et distances du vol sur un civil restent dans `Data/PNJ/ObjetsPortes.csv` (session pnj-civils, TM2) ; les valeurs sont seulement dans `Data/Sac.csv`. Les colonnes `valeur_pieces`, `poids_kg` et `vitesse_porteur_pct` de `Fonctions.csv` (TMF §5) lisent le même catalogue.

### 7.2 La méthode technique dans UE 5.8

Les en-têtes sont dans `C:\Program Files\Epic Games\UE_5.8\Engine\Source\`, lignes relues le 06/11.

| Besoin | Méthode retenue | Sources |
|---|---|---|
| Le sac, les poches et les mains d'un joueur | Un composant `UHotPointSac` sur le personnage, créé par le serveur quand le personnage apparaît (crochet d'apparition du monde). Aucun changement dans le code qui crée le personnage | `Runtime/Engine/Classes/Engine/World.h` l.3055 `AddOnActorSpawnedHandler` ; `Runtime/Engine/Classes/GameFramework/Actor.h` l.4348 `AddInstanceComponent` ; `Runtime/Engine/Classes/Components/ActorComponent.h` l.634 `SetIsReplicated`, l.1322 `RegisterComponent` |
| Qui voit quoi | Ce que tout le monde voit (taille du sac de 0 à 4, objet dans les mains) : réplication simple. Le détail (montant, poches, valeur de chaque objet) : au propriétaire seulement. Des tableaux répliqués simples, pas de `FFastArraySerializer` (il demande le module NetCore, absent de `HotPoint.Build.cs`) | `Runtime/CoreUObject/Public/UObject/CoreNetTypes.h` l.18 `COND_None`, l.20 `COND_OwnerOnly` ; `Runtime/Engine/Public/Net/UnrealNetwork.h` l.277 `DOREPLIFETIME_CONDITION` ; mémoire de l'outillage (06/11) |
| Parler aux autres modules | Règle du projet : un module ne dépend que de Core et de Data. La fouille (même module `Crime/`) appelle le sac directement ; les autres passent par Core : deux interfaces demandées à Ibrahim, `IHotPointPorteur` (sac : recevoir un objet, poser) et `IHotPointBourse` (réserve : solde, payer), trouvées par `FindComponentByInterface`, et des événements (`OnObjetLourd`, `OnMisALAbri`, `OnMunitionsTrouvees`, `OnArmeTrouvee`, `OnEpaveRetiree`, `OnButinSaisi`, `OnButinRange`) ; `OnBalise` est demandé par la piste | `ARCHITECTURE.md` §2 point 4, l.70 ; `Source/HotPoint/Core/HotPointEvenements.h` l.1-8 ; `Runtime/Engine/Classes/GameFramework/Actor.h` l.3818 `FindComponentByInterface` |
| Ramasser, ranger, cacher | Par la touche E qui existe : chaque chose posée implémente `IHotPointInteractif`. Le serveur vérifie distance, camp et état, comme pour la voiture | `Source/HotPoint/Player/HotPointInteractif.h` l.39 `DonnerInfoInteraction`, l.42 `Interagir` ; `HotPointPersonnage.cpp` l.343 `TrouverCibleInteraction` |
| Poser son sac (G, question 4 de la fiche) | Une seule demande au serveur, vérifiée (cadence, état) | `Runtime/CoreUObject/Public/UObject/ObjectMacros.h` l.1060 `WithValidation` (JEU-COMPLET §8) |
| Sac et objet lourd au sol | Un acteur répliqué posé par le serveur, endormi tant qu'il ne change pas ; disparition par minuterie du serveur | `Actor.h` l.3174 `SetNetDormancy`, l.3178 `FlushNetDormancy` ; `Runtime/Engine/Public/TimerManager.h` l.107 |
| Le sac visible sur le dos, la caisse dans les mains | Un maillage attaché à une prise du squelette ; 4 maillages pour les 4 tailles | `Runtime/Engine/Classes/Components/SceneComponent.h` l.752 `AttachToComponent` ; `Runtime/Engine/Classes/Components/StaticMeshComponent.h` l.450 `SetStaticMesh` |
| Marcher à 75 %, ni course ni arme | Le personnage règle sa vitesse à chaque image (`HotPointPersonnage.cpp` l.290) : la course n'y est appliquée que chez le joueur (défaut relevé par la session arrestation). Le sac diffuse `OnObjetLourd(Joueur, bPorte, FacteurVitesse)` ; le composant de mouvement prédit de T08a l'applique au serveur et au joueur (ni course ni saut) ; l'arme écoute le même événement | `Runtime/Engine/Classes/GameFramework/CharacterMovementComponent.h` l.275 `MaxWalkSpeed` |
| Coffre de voiture | Un acteur « coffre » de `Crime/Sac`, attaché par le serveur à chaque voiture qui porte l'étiquette `HotPoint.Voiture` (même crochet d'apparition ; étiquettes demandées à la session conduite). Il implémente `IHotPointInteractif` ; derrière l'essieu arrière (`essieu_arriere_cm` de `Carrosseries.csv`), la cible « coffre » l'emporte sur la voiture (point d'accroche dans `Player/`) | `World.h` l.3055 ; `Data/Carrosseries.csv` ; `Source/HotPoint/Core/HotPointEvenements.h` l.28 `OnVoitureSaisie` |
| Réserve de planque | Sur le serveur, une réserve par identifiant de joueur, gardée tant que le serveur tourne (une reconnexion la retrouve). Le propriétaire la voit par un composant posé sur son état de joueur. Version 1 : sauvegarde Nakama (session progression) | `Runtime/Engine/Classes/GameFramework/PlayerState.h` l.411 `GetUniqueId` ; JEU-COMPLET §8 (Nakama, `USaveGame`) |
| Déconnexion pendant une fuite | Le moteur détruit le personnage **avant** d'appeler `Logout` : le sac doit tomber dans la fin de vie du composant (`EndPlay`, raison « détruit »), quand le contrôleur est lui aussi en train de disparaître | `Runtime/Engine/Private/PlayerController.cpp` l.1633, l.1640 (`PawnLeavingGame` avant `Super::Destroyed`), l.1572 ; `Runtime/Engine/Private/Controller.cpp` l.595, l.603 (`Logout`) ; `ActorComponent.h` l.949 `EndPlay` ; `Actor.h` l.2152 `IsActorBeingDestroyed` |
| Scellés | Un registre sur le serveur (objets et pièces saisis). Version 1 : sauvegardé avec le monde (TR1) | `Runtime/Engine/Classes/Kismet/GameplayStatics.h` l.1155 `AsyncSaveGameToSlot` (JEU-COMPLET §8) |
| Ce qu'on ne prend pas | Inventaire en grille, poids au kilo (partie 3 : rejetés par les joueurs) ; GAS et l'inventaire de Lyra (JEU-COMPLET §8) | — |

### 7.3 Six points qui restaient ouverts, et leur suite

1. **La poche et la chaleur.** Une poche ne se voit pas : elle ne rend pas recherché par elle-même (GD §8 : le sac porté est l'objet illégal) ; le vol rend déjà recherché (GD §6). Pour l'oubli, GD §5 dit « porter du butin × 0,5 » sans distinguer : question au créateur (Q5 de la fiche ; recommandé : la poche ne compte pas, comme le liquide de GTA Online que personne ne voit [12]). **Tranché le 06/11 au soir** (« Oui, toutes ») : la poche ne compte pas (Q5 A).
2. **Le coffre et le butin des autres.** Chaque place du coffre retient qui l'a rangée ; à la mise à l'abri de la voiture, elle va dans la réserve de celui-là. Un autre bandit peut la sortir avant : c'est alors lui qui la porte (trahison permise, GD §7).
3. **Acheter à manger** (session commerces, J2) : on paie depuis sa réserve, comme la carte bancaire de GTA Online paie depuis la banque [13]. L'argent à l'abri ne ressort jamais en liquide (5.7 A).
4. **La police n'a pas de pièces** avant la prime de la version 1 (GD §5). Si elle doit acheter à manger, c'est à la session commerces de le dire (message envoyé le 06/11). **Tranché le 06/11** (réponse du créateur aux questions des commerces) : la police est servie gratuitement, aucune solde.
5. **Le pied-de-biche** n'avait pas de porteur dans `Data/PNJ/Civils.csv` (TMF l.191 le donne au gilet jaune, qui n'a qu'un téléphone et un portefeuille). Fait le 06/11 par la session pnj-civils : l'ouvrier (`CIVIL_08`) porte une `sacoche_outils` ; la voler donne le pied-de-biche.
6. **La poussette** n'a pas de valeur, et la voler pose une question de contenu : question au créateur dans la fiche T06s. **Tranché le 06/11 au soir** (« Oui, toutes ») : la poussette ne se vole pas (Q4 A).

### 7.4 Combien de temps le butin reste au sol (ajouté après la relecture du 06/11)

Le délai de 180 s venait d'une hypothèse de T06a, sans source. Ce que font les jeux appréciés :

| Jeu | Butin lâché | Combien de temps | Sources |
|---|---|---|---|
| Rust | Le corps reste, puis devient un sac que tout le monde peut piller | Corps : 5 min (note de mise à jour de 2017). Sac : selon l'objet le plus précieux, de 10 à 65 min environ (guides de joueurs ; réglable par serveur) | https://www.rustafied.com/updates/2017/6/29/quality-of-life ; https://tradeit.gg/blog/rust-despawn-timer/ |
| Sea of Thieves | Coffre posé à terre, ou tombé à l'eau | Sur terre : environ 2 h (messages de joueurs du forum officiel, pas de chiffre officiel). Dans l'eau : environ 5 min [53] | https://www.seaofthieves.com/forum/post/830012 ; https://www.seaofthieves.com/community/forums/post/1396239 |
| Payday 2 | Sac posé dans le niveau | Aucune disparition trouvée ; dans « Cook Off », les ennemis emportent les sacs laissés sans garde | https://steamcommunity.com/app/218620/discussions/14/530646080864642917 |

**Ce qu'on en retient** : aucun de ces jeux ne fait disparaître le butin en moins de 5 min ; Rust, le plus proche du nôtre (monde ouvert, pillage entre joueurs), garde le corps 5 min. Chez nous, la police peut saisir un sac au sol, et un sac qui dure trop devient une cachette (5.6, 5.7). Proposition : **5 min** (Q7 de la fiche), et la corbeille de TMF (3 min aujourd'hui) passe aussi à 5 min, pour qu'un sac caché ne disparaisse pas avant un sac laissé à la vue. Limites : chiffres de joueurs et de guides, non officiels ; ils ont pu changer.

**Choix du créateur (06/11 au soir, question 6 de la session arrestation)** : un sac au sol reste **20 min**, puis disparaît (« ça évite de saturer le jeu »). La fiche T06s l'applique à tout ce qui reste au sol (S2) ; la proposition de 5 min ci-dessus est remplacée. **Le 07/11, le créateur ramène le délai à 5 min** (Q10 de la fiche : « on redescend à 5 min »), avec une protection : un joueur de haut rang ne prend le sac que d'un joueur de niveau 16 ou plus. La corbeille : **9 min**, choix du créateur du 06/11 au soir (Q7), avec un avertissement « naturel et cohérent » : les textos du guetteur, puis les éboueurs qui remettent le sac à la police (fiche T06s, S4).

### 7.5 Repères du 07/11 : argent porté qui expose, points de dépôt, sac visible (règles du QG du 07/11)

Recherche du 07/11 (agent de recherche de la session argent-sac). Les pages marquées « résumé » n'ont pas pu être ouvertes (wikis Fandom refusés, pages bloquées) : à revérifier avant d'en tirer un chiffre.

**Argent porté qui expose son porteur** (AS1)

| Jeu | Ce qui se passe | Chiffre | Source | Avis des joueurs |
|---|---|---|---|---|
| Warzone, mode Plunder | les 2 équipes qui portent le plus d'argent non déposé sont entourées d'un cercle sur la carte de tous, plus petit quand elles en portent plus ; l'argent déposé ne risque rien | rien n'est montré avant 200 000 $, sur un objectif de 1 000 000 $ (20 %) | https://blog.activision.com/call-of-duty/2020-03/Warzone-Mode-Recon-Plunder | pas trouvé |
| Hunt: Showdown | ramasser la prime montre le porteur sur la carte de tous | rythme : pas trouvé | https://en.wikipedia.org/wiki/Hunt:_Showdown | pas trouvé |
| Sea of Thieves | le coffre du Faucheur est visible à tout moment sur la carte de tous, sa colonne de lumière suit le porteur ; l'enterrer le cache | 20 à 50 doublons | https://seaofthieves.wiki.gg/wiki/Reaper%27s_Chest ; https://seaofthieves.wiki.gg/wiki/Emissary | forum officiel (résumé) : être visible tout le temps fait chasser par des joueurs « qui n'ont rien à perdre » ; d'autres veulent garder la chasse : https://www.seaofthieves.com/community/forums/post/1592216 |
| GTA Online | argent liquide perdu à la mort, plafonné en octobre 2013 ; pendant une vente, les autres joueurs sont prévenus, plus de marchandise = plus de véhicules à protéger | 2 000 $ puis 500 $ au plus ; 1 véhicule jusqu'à 25 unités, jusqu'à 3 stock plein | https://www.gamewatcher.com/2013-18-10-gta-online-title-update-releases-first-250k-deposit-next-week ; https://www.gtaboss.gg/guides/how-to-complete-bunker-sell-missions-gunrunning-in-gta-online/ | pas trouvé |
| The Division | appeler l'hélicoptère prévient tous les joueurs de la Zone sombre | — | https://primagames.com/tips/division-how-extract-loot-dark-zone (résumé) | pas trouvé |

Ce qu'on en retient : « plus d'argent porté, plus on est repérable » est courant et accepté, à condition d'avoir toujours un moyen de s'en défaire (déposer, enterrer) : nos mises à l'abri et nos points de dépôt jouent ce rôle. On garde ÷ 400 et le plafond de 50 (hypothèses du QG), avec un **seuil sous lequel rien ne compte** (Warzone : rien avant 20 % de l'objectif) ; chez nous, le seuil du butin visible (200 $, Q12 de la fiche) en tient lieu. Les chiffres en dollars se règlent à l'essai.

**Points de dépôt** (D1)

| Jeu | Les points | Durée | Source | Avis des joueurs |
|---|---|---|---|---|
| Hunt: Showdown | 3 points actifs par partie (3 ou 4 selon PC Gamer) ; depuis le 18/03/2026, cachés jusqu'à la prime, au boss ou à une carte d'éclaireur | 30 s dans la zone | https://steamcommunity.com/app/594650/discussions/8/1747898210754922561 ; https://finalboss.io/hunt-showdown-will-hide-extraction-points-crytek-wants | le studio : les joueurs avaient appris les sorties, il veut des fuites moins prévisibles |
| The Division | zones fixes ; une fusée appelle l'hélicoptère ; la corde peut être coupée | environ 90 s | https://thedivision.wiki.fextralife.com/Dark+Zone | Reddit (résumé) : des « campeurs près des hélicos » |
| Warzone, Plunder | héliports fixes, ouverts à partir de 300 000 $ ; la fumée prévient les autres ; ballons de dépôt partout | — | blog Activision ci-dessus | les guides : aucun abri autour des héliports |
| DMZ (Call of Duty) | une fois appelé, le point de sortie est marqué pour toutes les équipes | 35 s à 2 min, puis 20 à 30 s à bord (guides en désaccord) | https://www.esports.net/wiki/guides/how-to-escape-warzone-dmz/ | « extraction site campers are the absolute worst » : https://ggrecon.com/articles/call-of-duty-players-hate-poisonous-dmz-campers |
| Arc Raiders | ascenseurs de sortie ; l'appel fait du bruit | 30 à 90 s | https://allthings.how/arc-raiders-extraction-elevators-hatches-and-timers-explained/ | camping « très courant » ; un joueur a barricadé un ascenseur : https://mein-mmo.de/en/extraction-camping-is-too-boring-for-a-player-in-arc-raiders-making-the-elevator-a-fortress,1538550 |
| Escape from Tarkov | sorties selon la carte, le point d'apparition et le rôle | de quelques secondes à quelques minutes | https://www.alphr.com/escape-from-tarkov-find-exits/ | pas trouvé |

Ce qu'on en retient : 3 points ouverts à la fois (comme Hunt) et la rotation de 10 min limitent le camping, dont les joueurs se plaignent partout où les points sont fixes et connus. Le dépôt de 10 s est plus court que Hunt (30 s) ou Division (90 s), mais il est interdit quand on est poursuivi : on le garde. **Conseil** : ne montrer le quartier (400 m) à la police **qu'au début d'un dépôt** (comme la fusée de Division, l'appel de DMZ ou la fumée de Plunder), pas en permanence. Pour le scellé de la police (15 s, 5 min), aucun repère trouvé : un point fermé doit rouvrir ailleurs (le QG le prévoit).

**Le sac qui se voit selon le butin** (S1)

| Jeu | Ce qui se voit | Chiffre | Source | Avis des joueurs |
|---|---|---|---|---|
| Payday 2 | un sac sur le dos ; 4 catégories selon le type de butin (légère à très lourde) | objet d'art : 25 % de la vitesse (42 % avec la compétence) | https://payday.fandom.com/wiki/Transporter (résumé) ; https://modworkshop.net/mod/54970 | on court mal avec un sac lourd |
| GTA Online, Cayo Perico | le sac se remplit en pourcentage, à l'écran | billets 25 % par pile, or 66,7 % | https://www.gtaboom.com/cayo-perico-heist-payout-list-cooldowns-bonus-payouts-and-all-targets-035d | pas trouvé |
| The Division 2 | un sac jaune apparaît sous le sac à dos dès qu'on ramasse du butin ; les joueurs s'en servent pour repérer qui vaut la peine | — | https://www.tentonhammer.com/guides/how-to-survive-dark-zone-extractions-the-division ; https://www.gamerevolution.com/guides/507637-the-division-2-contaminated-items-decontaminate-dark-zone-loot (résumé) | le sac visible sert à repérer les voleurs |
| GTA V en jeu de rôle (FiveM) | demande de script : un sac sur le joueur au-delà d'une somme | 10 000 $ | https://forum.cfx.re/t/help-adding-bag-props-onto-player-when-carrying-many-items/2692374 | — |

Ce qu'on en retient : on garde 4 tailles ; aucun jeu trouvé ne fait grandir le sac par paliers d'argent : les jeux montrent un seul signe (Division, FiveM) ou des catégories (Payday). Nos seuils (500, 1 500, 4 000 $) n'ont pas de source : ils se règlent à l'essai. Le seul seuil chiffré (10 000 $, FiveM) est plus haut que notre dernier palier. Division montre que le sac visible aide la police et les autres bandits à choisir qui poursuivre : c'est voulu.
