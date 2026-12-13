# La banque jouable : ce que font les jeux appréciés (06/11)

> **Résumé pour le créateur**
> - **Ce qui marche ailleurs** : un coffre qui **prend du temps** à ouvrir pendant que la police arrive (GTA Online, Payday, Entry Point), un **guichetier** qui appuie sur l'alarme (Payday, GTA), un **butin piégé** qui trahit le voleur après coup (Payday 3, GTA, vraies banques), et **deux façons de faire** : en silence ou en force (Payday, Entry Point).
> - **Ce que les joueurs détestent** : attendre une perceuse sans rien faire (Payday 2 : 6 min), un mini-jeu raté qui fait tout perdre (GTA), un policier qui attend devant une banque annoncée à tous (Jailbreak).
> - **Ce que je propose** : de jour, la banque est ouverte : on pose une **perceuse de 90 s** sur la porte de la salle des coffres, l'alarme part, la police arrive pendant le perçage et peut l'arrêter. La nuit, elle est fermée : on entre par la porte de service, on prend le **code au bureau du directeur**, et le coffre s'ouvre seul après **90 s de temporisation** (le vrai système des agences françaises), sans alarme si personne ne voit.
> - **Les chiffres** : 6 coffres individuels (déjà dans la ville neuve) et 2 caisses de guichet, 2 000 à 3 500 pièces en tout, recharge 15 min, 2 guichetiers, 2 caméras, 1 garde posté le jour qui ne quitte pas son poste. Le butin du coffre porte une **balise**.
> - **Une surprise sur la carte** : une planque est à **159 m** de la banque. On y court en moins de 30 s : la balise n'aurait même pas le temps de sonner une fois.
> - **5 questions pour toi** (section 7) : la perceuse, la nuit, la planque trop proche, les petites agences, le badge de la banque internationale.

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

**Déjà fixé**

- **La banque existe sur la carte** : `BANQUE_1` dans le quartier du centre, bâtiment de 20 × 15 m et 16 m de haut (`Data/VilleNeuve/Lieux_VilleNeuve.csv`, `Tools/ville_neuve/blender/batiments.py` l.75 et l.87). C'est une **coque fermée**, sans intérieur.
- **Sa ligne de lieu** : 6 points de fouille, forcer 3 s, crocheter 12 s, stock refait en 900 s (15 min) (`Lieux_VilleNeuve.csv`).
- **Son risque** : « Très élevé » (`GAME_DESIGN.md` §4 l.72). Niveau 8 en version 1 (TMF l.75).
- **Son butin** : 2 000 à 3 500 pièces, **sac à traceur** (TMF l.75). Montant posé sans source ; l'étude argent-sac le juge cohérent avec les jeux appréciés (ASR §2 : 1 : 5,8 : 14 : 37,5, entre Jailbreak et Sea of Thieves).
- **Sa surveillance** : niveau 4, « 1 vigile, 2 caméras, alarme » (TMF l.75). Depuis la décision 2 de la carte vivante (06/11), le vigile est un **policier IA posté**, pris sur une place de police libre (GD §6 l.246).
- **Deux façons de fouiller** : crocheter (E, lent, pas d'alarme tant que personne ne voit) ou forcer (Maj + E, rapide, alarme) (GD §4).
- **Les signalements** : `ALARME_LIEU` (0 s, 30 m, une fois), `TRACEUR_SAC` (0 s, 30 m, toutes les 30 s hors planque) (GD §5 l.108-118) ; proposés par la carte vivante : `CAMERA_LIEU` (2 s, 10 m) et `VU_VIGILE` (0 s, 5 m, toutes les 2 s) (TMF l.43).
- **La chaleur** : `CAMBRIOLAGE` 15, `CAMBRIOLAGE_DISCRET` 5 (T06a), `BUTIN_PAR_100_PIECES` 3 (`Data/ChaleurActes.csv`).
- **Les règles des PNJ** : jusqu'au 06/11 au soir, un commerçant n'était jamais blessé, pas d'otage, pas de civil menacé avec une arme (plan §4). **Remplacé par la règle du créateur du 06/11, 21 h 40, « comme un vrai criminel »** (GD §5 et §6, plan §4 et décision 4) : tout PNJ, guichetiers et clients compris, peut être volé, braqué arme au poing, frappé ou tué ; braquer, frapper ou tuer est une violence ; un PNJ volé s'en rend compte tout de suite et parfois frappe ou tire. Le transport d'otages et les boucliers humains sont autorisés et peuvent être intégrés aux interactions de la banque. Chaque réaction reste un signalement.
- **Le plan** (`TASKS/JEU-COMPLET.md` §6) : TB1 vient juste après l'ARRÊT J2 (décision 5), avec des guichetiers (même IA que le gérant), 1 policier IA posté, des caméras, un sac à traceur, des distributeurs en façade ; les agences si tu dis oui. Elle dépend de T07c (gardes et caméras, Ibrahim), T06c (gérant), TM3i-3 (intérieur), T04b (`TRACEUR_SAC`).
- **Horaires** (plan §5.8, si la décision 6 est B) : banques et agences ouvertes de 9 h à 17 h de l'heure du jeu, soit 40 min ouvertes et 80 min fermées par journée de 2 h réelles (1 h de jeu = 5 min réelles, décision du créateur à son essai du 06/11, GD §6 l.226 ; une seule horloge, `HotPointCiel`).

**Contradictions trouvées, et ce qui en est fait**

| Où | Contradiction | Suite |
| --- | --- | --- |
| TMF l.75 | « 1 vigile » | Contredit la décision 2 (policier IA posté) : déjà dans la liste L0 de la session documents. Ici : « 1 policier IA posté » partout |
| `Data/PNJ/Civils.csv`, `CIVIL_15` | « vigile », quartiers `BANQUE|BIJOUTERIE|YACHT` | Même contradiction ; déjà dans L0 (le civil reste un passant, jamais un garde) |
| GD §5 l.118 | Traceur du sac « Version 1 » | La banque le demande en TB1 ; déjà dans L0 (« banque : TB1 ») |
| GD §4 l.77 | « Le lieu refait son stock après 10 min » | La banque a 15 min dans `Lieux_VilleNeuve.csv` et dans le plan (§5.9) : c'est une exception écrite, gardée. Le départ et la règle (« ne s'arrête jamais ») sont ceux de la fouille (R8 de `TASKS/JEU-fouille.md`) |
| GD §4 l.77 | Forcer 2 s, crocheter 6 s | La banque a 3 s et 12 s (`Lieux_VilleNeuve.csv`, TMF l.75) : durées propres au lieu, comme le permet la ligne de lieu (T06a l.77). Gardées |
| `Butin.csv` et l'étude de la fouille (R5) | Le butin est tiré **par objectif** ; la somme d'un lieu garde la fourchette du lieu ; un coffre vaut environ 1,7 fois une caisse | Pour la banque : 2 caisses de guichet de 160 à 280 et 6 coffres de 280 à 490 ; 2 × 160 + 6 × 280 = 2 000 et 2 × 280 + 6 × 490 = 3 500 (TMF l.75) |
| TMF l.75 (priorité « V1 ») et plan (TB1 juste après l'ARRÊT J2) | Date d'entrée de la banque | C'est la décision 5 du plan, posée par la session d'origine |
| TMF l.43 (« la tenue est notée ») et GD §5 l.131 (tenue en version 1) | Ce que note la caméra | Au prototype, la caméra note la voiture ou « à pied » (étude de la piste, `TASKS/JEU-piste.md` §1). Suivi tel quel |
| `PLANQUE_5` à 159 m de la banque (calcul sur `Lieux_VilleNeuve.csv`) | À 6 m/s (`Joueur.csv`, `vitesse_course_cm_s` 600), on y est en moins de 30 s : la balise (une fois toutes les 30 s) ne sonnerait presque jamais | Question QB3 (section 7) |
| Sac plafonné à 1 000 pièces (T06s, ASR 5.3) et banque de 2 000 à 3 500 | Il faut 2 à 4 sacs | Question Q1 de la session argent-sac (`TASKS/T06s-argent-sac-rangement.md`) : elle bloque l'élément « butin » |

## 2. Le braquage de banque dans les jeux appréciés

| Jeu | Joueurs | Temps sur place | Ouvrir le coffre | Surveillance | La police l'apprend | Butin | Recharge | Sources |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| GTA Online, agence Fleeca | 2 | Finale en moins de 5 min 20 (défi « élite »), trajet compris | Piratage, puis perceuse sur un coffre individuel : 30 s ou moins si bien fait, la perceuse surchauffe si on force | 4 caméras ; témoins ; le guichetier sonne si la foule n'est plus tenue | Alarme du guichetier ; 3 étoiles de recherche après l'ouverture du coffre | 100 625 à 251 563 $ pour 2 (60 % / 40 %) | « Court délai », durée officielle non trouvée | [1][2][3][4] |
| GTA Online, « Bank Contract » | 1 à 4 | 6 agences à la suite | Charge thermique d'environ 15 s ; brouilleurs : 2 min avant d'être recherché | Caméras brouillées | 3 étoiles dès la 2e agence, 5 après la 6e | 160 200 $ pour le chef, 50 000 $ par équipier | Non trouvé | [6] |
| GTA Online, Pacific Standard | 4 exactement | Finale en moins de 10 min 15 | Piratage, explosifs | Foule à tenir | Alarme et 5 étoiles dès que l'argent est pris | 750 000 à 1 875 000 $ ; **chaque balle reçue par le porteur détruit une part du butin**, 55 % gardés au moins ; encre dans les liasses, neutralisée par une mission de préparation | Court, durée non donnée | [7][8][9] |
| GTA V (histoire), Paleto | 3 personnages | Mission en moins de 16 min | — | Une caméra, l'alarme sonne | 2 policiers, puis encerclement, hélicoptère, unité d'élite, armée | Environ 8 M$ bruts ; une part se perd toujours dans la fusillade | — | [10] |
| Serveurs FiveM (qb-bankrobbery, Wasabi, Loaf, Eviate) | Équipe libre | Fin forcée à 600 s (Wasabi) | Kit électronique, carte de sécurité, thermite (15 s), perçage des casiers (6 s chacun chez Eviate) | Gardes PNJ armés chez certains (SpecialStos) | Alerte police ; nouvelle alerte possible après 5 min (qb) | 8 casiers par agence ; liasses « marquées » de 2 300 à 3 200 $ (2 à 3 par casier) ; lingots | 30 min par agence, 90 min pour les grandes (qb) ; 1 h pour **toutes** les agences à la fois (Wasabi : une seule à la fois) | [15][16][17][18][19][20][21][22][23][24] |
| Règles de serveurs de jeu de rôle (Oasis, Impulse) | 6 au plus pour une agence (Impulse) | — | — | — | Il faut 3 policiers connectés pour une agence, 4 ou 5 pour une grande banque | — | 30 min à 2 h pour une agence ; 2,5 à 5 h pour les grandes | [26][27] |
| Payday 2, « Bank Heist » | 4 | Perceuse de **360 s** (252 s avec compétence) | Perceuse qui tombe en panne 1 à 3 fois ; coffres individuels : 20 s de crochetage chacun | 5 caméras tenues par un garde ; 2 ou 3 gardes ; **3 boutons d'alarme aux guichets** | Le guichetier appuie dès qu'il se méfie ; 1re vague de police vers 2 min après l'alarme | 4 à 8 sacs d'argent, ou 2 à 5 sacs d'or | — | [61][62] |
| Payday 2, « The Big Bank », « First World Bank » | 4 | Coffre à minuterie de **180 s** ; thermite 5 min | Cartes et piratage (100 s) ; coffre qui s'ouvre seul après le délai | 7 à 9 caméras ; 5 à 8 gardes ; détecteur de métaux | Caméra qui voit un crime : alarme 7 s après | 11 sacs d'argent et 4 d'or (Big Bank) | — | [62][63][64] |
| Payday 3, « No Rest for the Wicked » | 4 | — | Silence : carte, coupure de courant, code ; force : thermite (la police allume des arroseurs) | 5 gardes ; caméras coupées par une carte ; zones publique, privée, sécurisée | Garde ou caméra ; en force, assauts | 8 sacs ; **chaque sac a un pack d'encre** : taché, il vaut environ moitié moins | — | [65][66][67][68][69] |
| Jailbreak (Roblox) | Tous les bandits du serveur | Environ 5 min ouverte | Carte d'accès volée à un policier, lasers, dynamite posée seule | Lasers ; aucun garde | Annonce d'ouverture pour tous ; icône qui clignote sur la carte | Le sac se remplit de 50 toutes les 0,5 s, jusqu'à 2 750 sans achat | Environ 5 min (serveur public) ; 4 braquages ouverts au plus en même temps | [29][30] |
| Mad City (Roblox) | Tous | Non trouvé | Piratage de l'ordinateur de l'accueil, lasers, 2 champs de force, le coffre explose | Lasers | Icône rouge et bleu qui clignote, alarme sur place | 500 à 7 500 | 6 min | [33][34] |
| Entry Point (Roblox, contre l'ordinateur) | 1 à 4 | — | Silence : code et carte du directeur ; force : 2 piratages de 1 min 30, découpe de 1 min 33 | 3 à 6 gardes, 2 opérateurs de caméras ; capteurs du coffre | Police environ 25 s après le signalement d'un garde ou d'un civil ; 25 à 45 s pour couper l'alarme | 1 500 à 4 500 $ par sac | — | [36] |
| Red Dead Redemption 2 | Le joueur et sa bande | Moins de 6 min pour que personne n'attende dehors | Coffres crochetés au cadran, ou dynamite (plus rapide, plus bruyante) | Guichetier | La police arrive après 6 min | 2 500 $ + 10 000 $ pour la bande | Mission unique | [70][71][72] |
| The Finals | Équipes de 3 | Coffre ouvert en 20 s ; dépôt en 2 min | — | — | **Tous les joueurs** sont prévenus ; la boîte d'argent se voit par pulsations | Boîte portée sans arme | — | [73][74][75] |

## 3. Les pièces du braquage, une par une

### 3.1 Ouvrir la salle des coffres

| Jeu ou réel | Moyen | Durée | Ce qui se passe pendant | Sources |
| --- | --- | --- | --- | --- |
| GTA Online (Fleeca) | Perceuse, mini-jeu | 30 s ou moins | Le joueur tient la perceuse ; elle surchauffe s'il force | [3] |
| GTA Online (Bank Contract), FiveM (Eviate) | Charge thermique | Environ 15 s | Rien : on attend | [6][23] |
| Entry Point | Piratage ou découpe | 90 à 93 s | Les autres tiennent la police et les otages | [36] |
| Payday 2 (Big Bank) | Coffre à minuterie | 180 s | On défend la banque | [63] |
| Payday 2 (Bank Heist) | Perceuse | 360 s, 1 à 3 pannes à réparer | On répare et on défend ; les joueurs trouvent l'attente ennuyeuse quand il n'y a rien à faire | [61][62][76] |
| The Finals | Coffre | 20 s | On défend le coffre | [73] |
| Réel (agences françaises) | Coffre **temporisé** | 30 min dans un cas réel (Saint-Priest, 2005) ; en général moins d'une heure | Les braqueurs attendent : ceux de Saint-Priest ont été arrêtés à la sortie | [42][43][44] |

**Ce qu'on en retient** : la durée fait le braquage. Trop courte (15 à 30 s), la police n'arrive qu'après ; trop longue (6 min), les joueurs s'ennuient [76]. Chez nous, la police arrive vite : l'alarme devient un point chaud après 20 s au palier 1 (GD §5), les policiers IA apparaissent à 60 à 150 m et marchent à 3,5 m/s (`Data/Police.csv`). Une porte de **90 s** (Entry Point [36], moitié de la minuterie de Payday [63]) laisse donc à la police le temps d'arriver pendant le perçage, sans l'attente de Payday 2.

### 3.2 Le guichetier et l'alarme

| Jeu ou réel | Ce que fait le guichetier | Sources |
| --- | --- | --- |
| Payday 2 | 3 boutons d'alarme aux guichets ; il appuie dès qu'il se méfie | [61][62] |
| GTA Online (Fleeca) | Il sonne quand les braqueurs ne tiennent plus la foule | [1] |
| Payday 2 (atout « alarme silencieuse ») | La police arrive 20 s plus tard | [61] |
| Réel (États-Unis) | Un bouton d'alarme à chaque poste de guichetier ; consigne de remettre peu d'argent | [50] |
| Réel (France, gendarmerie) | Obéir, ne pas résister, appuyer sur l'alarme si c'est possible ; un braquage dure 2 à 3 min | [51] |

**Ce qu'on en retient** : un bouton par guichet, une alarme **silencieuse** (pas de son) qui part tout de suite. Chez nous, le guichetier appuie quand il voit une arme sortie ou une caisse forcée, puis s'abrite. Depuis la règle du créateur du 06/11 (21 h 40), il peut aussi être braqué : il obéit et remplit le sac (il a déjà appuyé), mais **ne riposte jamais** (consigne réelle : obéir [51]) ; il peut être frappé ou tué. Otages : QB7 ; coffre ouvert sous la menace : QB6.

### 3.3 Les caméras et les gardes

| Jeu | Caméras | Gardes | Comment on les évite | Sources |
| --- | --- | --- | --- | --- |
| GTA Online (Fleeca) | 4 | Aucun | On les détruit au tir | [1] |
| Payday 2 (Bank Heist) | 5 | 2 ou 3, plus 1 en salle de sécurité | Brouilleur de 20 s ; tuer le garde des caméras | [62] |
| Payday 2 (Big Bank) | 7 à 9 | 5 à 7 | Idem ; une caméra qui voit un crime donne l'alarme 7 s plus tard | [62] |
| Payday 3 | — | 5 | Une carte coupe les caméras pour toute la partie ; zone privée : on est raccompagné ; zone sécurisée : arrêté | [66][68] |
| Entry Point | 2 opérateurs | 3 à 6 | Couper les capteurs, éviter les gardes | [36] |
| Hitman 2 | Beaucoup | — | Effacer l'enregistreur coupe tout le système | [77] |
| Watch Dogs | — | — | Le brouillage coupe les appels pour un temps | [78] |
| POINT CHAUD (TMF) | 2 | 1 policier IA posté | Couper au coffret électrique (E 6 s, 120 s, comme le coffret du yacht, TMF l.213) | TMF |

**Ce qu'on en retient** : nos 2 caméras et notre garde restent en dessous de Payday (4 à 10 gardes), car notre banque est petite (20 × 15 m) et la vraie menace, ce sont les policiers joueurs. Les **zones** de Payday 3 (publique, privée, sécurisée) se lisent bien : on les reprend comme idée (hall public, derrière les guichets, salle des coffres).

### 3.4 Le butin piégé

| Jeu ou réel | Piège | Effet | Sources |
| --- | --- | --- | --- |
| Payday 3 | Pack d'encre sur chaque sac | Taché, le sac vaut environ moitié moins (des joueurs croyaient qu'il ne valait rien) | [65][66][67] |
| GTA Online (Pacific Standard) | Encre dans les liasses | Neutralisée avant le coup par une mission de préparation | [9] |
| FiveM (fourgon) | Encre bleue sur le voleur | La police peut la voir ; elle part dans l'eau | [25] |
| Réel | Pack d'encre au guichet | Explose au moins 10 s après la sortie | [46][47] |
| Réel | **Balise GPS** dans une liasse, fine comme un crayon | Position envoyée toutes les quelques secondes ; un cas réel où la police a suivi l'argent | [48][49] |
| POINT CHAUD (GD §5) | Balise dans le sac | Point de 30 m toutes les 30 s hors planque | GD l.118 |

**Ce qu'on en retient** : notre règle (une balise qui trahit, sans détruire le butin) suit le réel [48] et la règle « le butin se vole, il ne se détruit pas » de l'étude argent-sac. Le pack d'encre qui détruit la moitié (Payday 3) n'est pas repris. Comment on enlève la balise : question Q3 de la session piste (elle vaut pour la banque, la bijouterie et le yacht).

### 3.5 Recharge, une banque à la fois, police requise

| Jeu | Recharge | Une à la fois ? | Police requise | Sources |
| --- | --- | --- | --- | --- |
| Jailbreak | Environ 5 min | 4 braquages ouverts au plus | Non | [29][30] |
| Mad City | 6 min | — | Non | [33] |
| FiveM (qb) | 30 min par agence, 90 min les grandes | Non | 3 à 5 dans la documentation, 0 dans le code actuel | [15][16][17] |
| FiveM (Wasabi) | 1 h pour toutes les agences | Oui | 1 | [20] |
| Serveurs de jeu de rôle | 30 min à 5 h | — | 3 à 5 policiers connectés | [26][27] |

**Ce qu'on en retient** : nos 15 min (`Lieux_VilleNeuve.csv`) sont entre Jailbreak (5) et FiveM (30). Aucun policier humain requis : les serveurs FiveM l'exigent parce qu'ils n'ont pas de police IA, alors que chez nous les 10 places de police sont toujours tenues (GD §3 l.31).

### 3.6 Les petites agences

| Jeu | Ce que sont les agences | Sources |
| --- | --- | --- |
| GTA Online | 6 agences Fleeca : petites banques avec un coffre de coffres individuels ; pas braquables en mode libre | [5][6] |
| FiveM (qb) | 8 casiers par agence ; liasses de 2 300 à 3 200 $, contre 4 000 à 6 000 $ dans la grande banque : environ **0,55 fois** la grande ; recharge 30 min contre 90 | [17][18] |
| FiveM (qb) | 6 % de chance qu'un casier d'agence donne la carte qui ouvre la grande banque : une **chaîne** de coups | [17] |
| Serveurs de jeu de rôle | Moins de policiers requis et recharge plus courte que les grandes banques | [26][27] |

**Ce qu'on en retient** : une agence est une petite banque, plus fréquente, qui paie environ la moitié (0,55 [17][18]). L'idée de la chaîne (un coffre qui donne la clé d'un plus gros coup) colle à notre badge de la banque internationale (TMF l.187, l.270).

### 3.7 Avis des joueurs (relevés le 06/11/2026)

Reddit et GameFAQs étaient fermés aux outils de recherche : les avis viennent de Steam, de forums et de la presse.

1. **Attendre la perceuse sans rien faire ennuie** (Payday 2, Steam, 31/08/2019) [76].
2. **Le mini-jeu de perçage de GTA est détesté** : il surchauffe si on appuie trop (Steam, 01/03/2021) [11].
3. **Perdre de l'argent à chaque balle reçue** (Pacific Standard) fait du porteur du sac l'enjeu du coup ; des joueurs en parlent comme du vrai défi, d'autres s'en plaignent (Steam, 2015 et 2021) [12][13][14].
4. **Des joueurs de jeu de rôle veulent un vrai perçage**, comme dans l'histoire de GTA V (forum FiveM, 2019) [28].
5. **Le policier qui attend devant la banque** : dans Jailbreak, la banque annoncée à tous attire des policiers qui arrêtent les bandits dès l'entrée [37] ; la banque y est jugée parmi les lieux les plus durs à cause de la police [39].
6. **Le gain doit suivre la difficulté** : dans Jailbreak, un étage facile qui paie trop et un étage dur qui paie peu sont critiqués [38].
7. **Les sacs plaisent** : ils montrent ce qu'on a pris (Payday 2, Steam, 2015) [79].
8. **Un pack d'encre mal expliqué** : des joueurs de Payday 3 croyaient le sac taché sans valeur (Steam, 23/09/2023) [67].
9. **Se perdre dans la banque** : un joueur de Payday 2 ne savait pas où aller [80] ; un joueur de Crime Boss croyait à un bug parce qu'il n'avait pas fouillé une pièce [81].
10. **Trop d'équipes qui arrivent** : The Finals a reconnu que son coffre annoncé à tous attirait trop d'équipes en même temps (25/07/2024) [75].

**Ce qu'on en retient** : de l'action pendant l'attente (la police arrive, on défend la perceuse), aucun mini-jeu à rater, pas d'annonce publique du braquage (la police l'apprend par l'alarme, GD §5), un butin bien visible, un chemin lisible dans la banque.

## 4. La vraie banque en France (repères de crédibilité)

| Point | Réel | Sources |
| --- | --- | --- |
| Horaires | Amplitude moyenne de 9 h à 17 h, avec une coupure à midi ; environ 30 h d'ouverture par semaine | [82][83] |
| Entrée | **Sas** : 2 portes qui ne s'ouvrent jamais ensemble, détecteur de métal, environ 10 s par personne | [40][41] |
| Guichets | Caisses escamotables ; un bouton d'alarme à chaque poste ; remettre peu | [41][50] |
| Coffre | **Temporisé** (le délai compte plus que la solidité) ; un code sous contrainte lance le délai et une alarme silencieuse | [42][43][44] |
| Efficacité de la temporisation | Braquages de pharmacies au Canada : −80 % à Calgary, −94 % en Colombie-Britannique | [45] |
| Coffres de location | 2 serrures (clé du client, clé de la banque), un registre ; de 65 coffres (petite banque parisienne) à plus de 3 000 (grande agence allemande) | [58][59][60] |
| Butin piégé | Pack d'encre (au moins 10 s), balise GPS dans les liasses | [46][47][48][49] |
| Durée d'un braquage | 2 à 3 min | [51] |
| Police | 9 min en moyenne après un appel (police nationale, 2024) | [52] |
| Combien de braquages | 1 474 attaques d'établissements financiers en 1996, 79 en 2018 ; butin moyen tombé de 70 000 € à 10 000 € (2013) | [53][54][55][56][57][41] |

**Ce qu'on garde** : le coffre temporisé (une vraie idée française, et un moyen d'ouvrir sans bruit), le bouton du guichetier, la balise. **Ce qu'on laisse** : le sas qui bloque (en première personne, il enfermerait bandits et policiers dans une poursuite), la durée réelle de la temporisation (30 min) et de la police (9 min), trop longues pour un jeu où la journée dure 2 h réelles.

## 5. Ce qu'on en retient pour POINT CHAUD (chiffres proposés)

| Élément | Chiffre proposé | D'où il vient |
| --- | --- | --- |
| Ouvert | 9 h - 17 h de l'heure du jeu (40 min réelles), si la décision 6 = B | Crédit Agricole [82] ; plan §5.8 |
| Guichets, guichetiers | 2 et 2 (un homme ou une femme, tirés dans la palette commune) | Bouton à chaque poste [50] ; Payday 2 : 3 guichets pour une banque plus grande [62] |
| Clients | 3 au plus : 1 à chaque guichet et 1 qui attend | Déduit des 2 guichets |
| Alarme du guichetier | Silencieuse, tout de suite (0 s de délai) | Payday 2 (dès qu'il se méfie) [61] ; réel [50][51] |
| Alarme sonore | Entendue à 100 m, sonne 3 min, lampe rouge | R7 de la fouille (GTA Online et réel) |
| Zone privée | Un bandit non recherché vu derrière les guichets ou dans la salle des coffres : jauge du garde ou de la caméra ; pleine, alarme et recherché | TMF l.205 (zone privée du yacht) ; Payday 3 [68] ; GD §8 (la police n'agit que sur un recherché) |
| Caisse d'un guichet (ouvert seulement) | 160 à 280 pièces, forcer 3 s | Réel : remettre peu, caisses escamotables [41][50] ; R5 de la fouille (somme du lieu, coffre ≈ 1,7 caisse) |
| Porte de la salle des coffres, en force | Perceuse posée (Maj + E 3 s), **90 s**, alarme dès la pose ; un policier l'arrête (E 2 s), un bandit la relance (Maj + E 3 s) sans perdre l'avancée | Entry Point 90-93 s [36] ; Payday (pannes à réparer) [62] ; question QB1 |
| Porte de la salle des coffres, sans bruit (fermé) | Code pris au bureau du directeur (crocheter 12 s), entré à la porte (E 3 s), puis **90 s de temporisation**, sans alarme tant que personne ne voit | Réel [42][43] ; Entry Point (code du directeur) [36] ; Payday 2 Big Bank (minuterie) [63] ; question QB2 |
| Coffres individuels | 6 (les 6 points de `Lieux_VilleNeuve.csv`), crocheter 12 s, forcer 3 s | `Lieux_VilleNeuve.csv` ; FiveM 8 casiers [17] ; Payday 2 20 s [62] |
| Contenu d'un coffre | 280 à 490 pièces | TMF l.75 (2 000 à 3 500 pour toute la banque, caisses comprises) ; R5 |
| Badge de la banque internationale (V1) | 6 % par coffre (31 % de chances par braquage complet), si QB5 = B | Chaîne de qb : 6 % [17] |
| Balise | Sur le butin du coffre (pas sur celui des caisses) ; `TRACEUR_SAC` 30 m / 30 s hors planque | TMF l.75 ; GD §5 ; réel [48] |
| Caméras | 2 : hall, salle des coffres ; coupées 120 s au coffret électrique (E 6 s) ; « caméras coupées » vu par le central 30 s après ; remises par un policier (E 10 s) | TMF l.75 ; coffret du yacht (TMF l.213) ; relais radio (TMF l.293) |
| Garde | 1 policier IA posté dans le hall, **le jour seulement** (la banque fermée libère la place) ; il ne quitte pas son poste | TMF l.75, décision 2 ; plan décision 7 B (l.984) |
| Recharge | 15 min, à partir de la première fouille finie, de la perceuse posée ou du code entré ; ne s'arrête jamais ; plaque « FERMÉ » avec le temps restant | `Lieux_VilleNeuve.csv` ; R8 de la fouille ; entre Jailbreak et FiveM [29][17] |
| Chaleur | Aucun acte nouveau : `CAMBRIOLAGE` 15 ou `CAMBRIOLAGE_DISCRET` 5, plus 3 par 100 pièces fouillées. 2 750 pièces fouillées par un seul bandit : 97 (palier 4) ; partagées entre 3 bandits : environ 42 chacun (palier 2) | `ChaleurActes.csv` ; GTA : 3 étoiles (agence), 5 (grande banque) [1][8] |
| Police humaine requise | Aucune | Les places de police sont toujours tenues (GD §3) |
| Annonce publique | Aucune : la police l'apprend par l'alarme (appel radio) | GD §5 ; avis [37][75] |
| Agence (V1, si oui) | 2 agences ; 1 guichet, 3 coffres individuels, 1 caméra, pas de garde ; 1 000 à 1 750 pièces (moitié de la banque) ; recharge 10 min | GTA : 6 agences pour 25 commerces braquables, soit 0,24 par commerce [5][84] ; qb : agences à 0,55 de la grande banque, recharge 3 fois plus courte [17][18] ; GD §4 (10 min au moins) ; question QB4 |

## 6. La méthode technique dans Unreal 5.8 (vérifiée dans les en-têtes)

**Principe** : la banque n'invente aucun système. Elle assemble les briques déjà écrites ou prévues (lieu et points de fouille de T06a, sac de T06s, signalements de T04b, gardes et caméras de T07c, gérant de T06c, état répliqué de la casse), plus trois pièces à elle : **la porte de la salle des coffres**, **la perceuse** et **la temporisation**. Le serveur décide de tout ; un client ne fait que demander (touche E).

Chemins relatifs à `C:\Program Files\Epic Games\UE_5.8\Engine\` (relus le 06/11/2026 ; « l. » = ligne).

| Besoin | Méthode retenue | Pourquoi celle-là | Sources vérifiées |
| --- | --- | --- | --- |
| **La banque** (un acteur par banque, posé par le serveur) | `AHotPointBanque` : acteur répliqué créé par le serveur à la position de `Lieux_VilleNeuve.csv`, comme les lieux de T06a. Il tient l'état (ouverte, fermée, braquée, en recharge), sa porte, son bureau et ses minuteries ; il apprend les fouilles de ses objectifs par Core (`OnCrime`, `OnFouille`), pour démarrer sa recharge au même moment que la fouille (R8). Réveillé seulement quand il change : `SetNetDormancy(DORM_DormantAll)` après la pose, `FlushNetDormancy()` à chaque changement. `bAlwaysRelevant` : il est unique et léger | Une seule classe pour la banque, les agences et la banque internationale (le type vient du CSV) ; méthode des objectifs du plan (§8) | `Source/Runtime/Engine/Classes/GameFramework/Actor.h` l.333 (`bAlwaysRelevant`), l.3174 (`SetNetDormancy`), l.3178 (`FlushNetDormancy`), l.3723 (`ForceNetUpdate`) ; `Source/Runtime/Engine/Classes/Engine/EngineTypes.h` l.3604 (`DORM_DormantAll`), l.3608 (`DORM_Initial`, non retenu : l'acteur est posé par le code) |
| **Les objectifs** (caisses des guichets, coffres individuels) | Les objectifs typés de la fouille (`AHotPointObjectif`, T06a l.391), types `CAISSE` (`disponible_si=OUVERT`) et `COFFRE` (`TOUJOURS`), posés **par la fouille** à partir de la colonne `objectifs` de la ligne de lieu : crocheter (E) ou forcer (Maj + E), un seul joueur à la fois, barre vue de tous à 20 m. La banque ne les appelle pas : la porte fermée les rend inaccessibles par sa collision. Le **bureau du directeur** n'est pas un objectif : c'est un objet de la banque (touche E) qui donne le code, retenu par le serveur pour les bandits qui l'ont lu | Une seule classe d'objectif (plan §8) ; règle du projet : un module ne parle aux autres que par Core (`ARCHITECTURE.md` §1 point 4) | `Source/HotPoint/Player/HotPointInteractif.h` l.33-42 ; `TASKS/T06a-lieux-fouille-butin.md` l.77, l.391, E14 |
| **La porte de la salle des coffres** | Acteur répliqué à 5 états (`Fermee`, `EnPercage`, `EnTemporisation`, `Ouverte`, `Bloquee` pendant la recharge), en `ReplicatedUsing` : chaque client tourne le battant lui-même quand l'état arrive, comme `AHotPointPorte`. Pas de physique, pas de séquence | Seul l'état compte ; le joueur qui arrive la voit dans le bon état | `Source/Runtime/CoreUObject/Public/UObject/ObjectMacros.h` l.1131 (`ReplicatedUsing`) ; `Source/HotPoint/Player/HotPointPorte.h` ; `Source/Runtime/Engine/Classes/Components/TimelineComponent.h` l.437 (gardé en réserve) |
| **La perceuse et la temporisation** (temps long, interrompu) | Le serveur note l'**heure de départ** (temps du serveur), la durée et l'avancée gardée ; il ne réplique que ces nombres. Chaque client calcule la barre. Une minuterie du serveur termine. Un policier qui arrête la perceuse fige l'avancée | Deux nombres au lieu d'une mise à jour par image ; même barre pour tous | `Source/Runtime/Engine/Classes/GameFramework/GameStateBase.h` l.72 (`GetServerWorldTimeSeconds`) ; `Source/Runtime/Engine/Public/TimerManager.h` l.167 (`SetTimer`) ; `Source/HotPoint/VilleNeuve/HotPointCiel.cpp` l.185-193 (même horloge) |
| **Ouvert ou fermé** | L'heure du jeu de `HotPointCiel` (une seule horloge, plan §5.9). Le serveur passe la banque à « fermée » à l'heure dite ; rideau et guichetiers suivent | Pas de deuxième horloge | `Source/HotPoint/VilleNeuve/HotPointCiel.cpp` l.192 |
| **Les zones** (hall, derrière les guichets, salle des coffres) | Trois boîtes de détection posées par le serveur aux repères de l'intérieur ; le serveur lit qui est dedans. Un bandit en zone privée fait monter la jauge des gardes et des caméras (règle de T07c) | La même boîte sert au « dedans ou dehors » de T06b-1 | `Source/Runtime/Engine/Classes/Components/BoxComponent.h` l.18 ; `Source/Runtime/Engine/Classes/Components/PrimitiveComponent.h` l.1358 (`IsOverlappingActor`), l.1369 (`GetOverlappingActors`), l.1468 (`OnComponentBeginOverlap`) |
| **Les caméras** | Un acteur par caméra, aux repères. Le « voir » est celui de T07c (Ibrahim, dossier `Police/`) : toutes les 0,5 s, seulement les bandits recherchés ou en zone privée à moins de 40 m (TMF l.65) ; angle, puis un rayon pour savoir si un mur cache le bandit ; jauge de T07a ; pleine : `CAMERA_LIEU` par la piste. T07c pose les caméras d'après les données (colonne `cameras`, repères `CAMERA_*`) ; le coffret électrique est la brique SABOTER de la carte vivante, qui coupe les caméras et envoie le rapport `COUPURE_CAMERAS` à la piste 30 s après | Pas d'AIPerception : une caméra ne bouge pas (plan §8) | `Source/Runtime/Engine/Classes/Engine/World.h` l.2161 (`LineTraceSingleByChannel`) ; `Source/Runtime/AIModule/Classes/Perception/AISense_Sight.h` l.204 (non retenu) ; `Source/HotPoint/Police/HotPointPolicierIA.h` (`PeutVoir`, jauge) |
| **Le garde posté** | Un policier IA de T07a/T07c, posté dans le hall, pris sur une place de police libre (décision 7). **T07c le poste d'après les données** (colonne `gardes` et heures d'ouverture de la ligne de lieu, repère `GARDE_1`) : la banque n'appelle pas `Police/` | Décision 2 de la carte vivante ; un module ne parle aux autres que par Core (`ARCHITECTURE.md` §1 point 4) | `Source/HotPoint/Police/HotPointPolicierIA.h` ; `Data/Police.csv` ; `TASKS/T06a-lieux-fouille-butin.md` l.77 |
| **Les guichetiers** | La même IA que le gérant de T06c (contrôleur d'IA sur le serveur, qui réagit aux événements). Sa réaction : alarme silencieuse, puis à l'abri sous le comptoir | Une seule IA de commerçant (plan §4, §8) | `Source/Runtime/AIModule/Classes/AIController.h` l.87, l.187 (`MoveToLocation`) |
| **Les clients du hall** | Civils de TM2 qui entrent, attendent et ressortent ; ils fuient et appellent (`TEMOIN`). Places d'attente : Smart Objects, sur le serveur seulement | Les clients sont des civils de TM2 (plan §4) | `Engine/Plugins/Runtime/SmartObjects/Source/SmartObjectsModule/Public/SmartObjectSubsystem.h` l.473 (`FindSmartObjects`) |
| **La balise** | Les liasses du coffre sont des objets **balisés par leur type** (`PIECES_TRACEES`, colonne `traceur` de `Data/Sac.csv`, session argent-sac) : la banque les donne au sac par `Ajouter`, sans rien marquer. La session argent-sac diffuse `OnBalise(IdObjet, Porteur, PositionFixe, Etat, bActive)` (événement de Core demandé à Ibrahim par la piste) ; la piste émet le point chaud (30 m toutes les 30 s hors planque). L'icône du porteur : propriété répliquée **au propriétaire** | La balise suit l'objet s'il tombe, change de porteur, va dans un coffre de voiture ou est saisi | `Source/Runtime/CoreUObject/Public/UObject/CoreNetTypes.h` l.20 (`COND_OwnerOnly`) ; `Source/Runtime/Engine/Public/Net/UnrealNetwork.h` l.277 (`DOREPLIFETIME_CONDITION`) ; `TASKS/JEU-piste.md` §7 |
| **Le joueur qui arrive en cours de partie** | Tout l'état est dans des propriétés répliquées : il le reçoit à son arrivée | Méthode de la casse (`AHotPointCasseReseau`) | `Source/HotPoint/VilleNeuve/CasseMonde.h` |
| **La navigation** (policiers IA, guichetiers, clients) | Rien de spécial : les portes de jeu ne coupent pas la navigation (fiche TM3i §2 point 6). Une porte du coffre fermée bloque par sa collision, et aucune cible ne peut se trouver derrière elle tant qu'elle est fermée : aucune IA n'y va. Un modificateur de navigation (`NavArea_Null` sur la porte, navigation en `DynamicModifiersOnly`) a été étudié et **n'est pas retenu** : il contredirait la règle des intérieurs | Une seule règle pour toutes les portes du jeu | `Source/Runtime/NavigationSystem/Public/NavModifierComponent.h` l.22, l.49 ; `Source/Runtime/NavigationSystem/Public/NavAreas/NavArea_Null.h` ; `Source/Runtime/NavigationSystem/Public/NavigationData.h` l.528 (vérifiés, non retenus) ; `TASKS/TM3i-interieurs.md` l.123 |
| **L'intérieur** | Dans le même monde, fait par la session intérieurs (TM3i-3). Les objets de jeu sont posés par le serveur aux repères de `Data/Interieurs/Reperes_Interieurs.csv` | Décision 8 du plan ; la police voit dedans | plan §8 ; `TASKS/TM3i-interieurs.md` l.121, l.129 ; `Source/Runtime/Engine/Public/LevelInstance/LevelInstanceActor.h`, `Source/Runtime/Engine/Public/PackedLevelActor/PackedLevelActor.h` l.25 (choix de la session intérieurs) |
| **Les sons** (alarme, perceuse, porte, temporisation) | Joués chez chaque client quand l'état change (aucun son répliqué) ; portée par l'atténuation. Fabriqués par la session sons (TS3) | Le serveur n'envoie que l'état | `Source/Runtime/Engine/Classes/Kismet/GameplayStatics.h` l.734 (`PlaySoundAtLocation`) ; `Source/Runtime/Engine/Classes/Engine/Attenuation.h` l.95 (`FalloffDistance`) |
| **Les réglages** | `Data/Banque.csv` : une ligne par banque ou agence ; butin dans `Butin.csv` (session fouille) ; signalements dans `Signalements.csv` (session piste) | Un réglage se change sans code | `Source/Runtime/Engine/Classes/Engine/DataTable.h` l.33 (`FTableRowBase`) |
| **Les essais automatiques** | Sur le modèle de `HotPoint.TP1.Reseau` et `HotPoint.TP1.ServeurDedie` : partie dans l'éditeur avec 2 joueurs, retard de 50 ms par sens et 1 % de pertes ; serveur dédié simulé (« Play As Client ») | Méthode déjà verte dans le projet | `Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlayNetworkEmulationSettings.h` l.23, l.31, l.43, l.49 ; `Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlaySettings.h` l.100 (`PIE_Client`), l.380 (`bLaunchSeparateServer`) ; `Source/HotPoint/Personnages/Tests/HotPointTP1ReseauTest.cpp` l.635-675 |

**Ce qu'on ne prend pas**
- **Les systèmes de caméras, de coffres et de portes de Fab** (Security Camera System Unlimited, Interactive Safes and Lockers, Working Safes Minigame) : aucun n'est en réseau (note de la session ressources, 06/11). Seuls leurs modèles 3D peuvent servir, si tu les achètes.
- **Advanced Door Interaction Kit** (35,61 € HT) : `AHotPointPorte` réplique déjà l'état d'une porte.
- **Un mini-jeu** de perçage ou de piratage : détesté dans GTA [11] ; chez nous, E maintenu et une barre, comme toute la fouille.
- **Les pannes au hasard** de la perceuse (Payday 2) : c'est le policier qui l'arrête.
- **GAS, Mass, AIPerception** : exclus par le plan (§8).

## 7. Questions au créateur (en une seule fois)

Les décisions générales du plan (§7) ne sont pas reposées ici. Celles qui **bloquent la banque** : **1** (la carte : la banque n'existe que sur la ville neuve), **4** (le gérant pendant un vol : le guichetier suit la même règle), **5** (quand la banque entre), **6** (horaires : sans eux, pas de banque « fermée » ni de chemin de nuit), **7** (gardes : le garde de la banque), **8** (intérieurs : la banque a besoin du sien). Et des questions d'autres sessions : **Q1 d'argent-sac** (plafond du sac contre 2 000 à 3 500 pièces ; tranchée le 06/11 au soir : A, 1 000 pièces, soit 2 à 4 sacs le jour et 3 à 5 la nuit), **décision n° 8 d'argent-sac** (ce que lâche un joueur qui quitte le jeu), **Q3 de la piste** (comment on enlève la balise), **Q4 des intérieurs** (gratuit ou achat, pour les modèles 3D). Ce que change chaque autre choix des décisions générales : fiche `TASKS/TB1-banque.md` §2.

**QB1. La porte de la salle des coffres, en force (jour ou nuit)**
- A : une perceuse posée sur la porte, **90 s**, alarme dès la pose. La police arrive pendant le perçage ; un policier peut l'arrêter (E 2 s), un bandit la relance sans perdre l'avancée.
- B : **30 s**, comme GTA : un coup éclair, on est parti avant la police.
- C : **180 s**, comme la minuterie de Payday : un vrai siège.
- **Recommandation : A.** Chez nous, la police est là en 40 à 65 s (point chaud en 20 s au palier 1, policiers IA qui apparaissent à 60-150 m et marchent à 3,5 m/s). Avec 90 s, le braquage devient un affrontement sans l'attente que les joueurs reprochent à Payday.
- **Réponse du créateur (06/11, vers 19 h 45) : perceuse oui, mais 160 s** (« Perceuse ok mais on va fixer 160 secondes »). Suite dans la fiche (B12).

**QB2. La nuit, quand la banque est fermée**
- A : un chemin **sans bruit** : crocheter la porte de service, prendre le code au bureau du directeur, l'entrer, et la porte s'ouvre seule après **90 s de temporisation** (le vrai système des banques françaises). Pas d'alarme tant que personne ne voit ; caméras à éviter ou à couper. Plus long (environ 3 min), mais l'alarme ne part pas.
- B : la nuit, la banque est **imprenable** (grille) : on ne la braque que de jour.
- C : la nuit, **la perceuse seulement**, comme le jour, mais sans guichetiers ni clients.
- **Recommandation : A.** Deux façons de jouer (silence ou force), comme Payday et Entry Point, avec les briques qu'on a déjà (crocheter, forcer, caméras).
- **Réponse du créateur (06/11, vers 19 h) : A**, « mais avec un risque de butin un peu plus élevé ». Suite dans la fiche (B13, B14) : la nuit, coffres à 400-700 pièces (+20 %) et alarme silencieuse 60 s après l'ouverture du coffre (Entry Point : 25 à 45 s avant l'alarme [36]).

**QB3. La planque 5 est à 159 m de la banque**
- A : la session carte la **déplace** à 300 m au moins de la banque (autant que la planque 1, qui reste), en la gardant à plus de 180 m du yacht.
- B : on la **garde** : la police l'apprend vite (point chaud) et peut attendre devant.
- **Recommandation : A.** À 6 m/s, on fait 180 m entre deux balises (30 s). À 159 m, on est à l'abri avant la première : la balise ne servirait à rien. À 296 m (planque 1), il en sonne au moins une en route. La planque 5 sert aussi au yacht (354 m, TMF l.200) : 180 m au moins de lui, pour la même raison. Le même écart existe pour la bijouterie 1 (95 m de la planque 1), signalé à la session d'origine ; si tu dis A, c'est la session carte qui déplace les planques.
- **Réponse du créateur (06/11, vers 19 h 45) : A** (« la planque toujours déplacée »), après une explication en mots simples.

**QB4. Les petites agences bancaires**
- A : **oui, en version 1** : 2 agences (1 guichet, 3 coffres individuels, 1 caméra, pas de garde), 1 000 à 1 750 pièces, recharge 10 min ; la session carte les place dans les quartiers COMMERCES et CITE.
- B : oui, **dès TB1**, avec la banque.
- C : **non**.
- **Recommandation : A.** Comme les agences de GTA et des serveurs FiveM, elles donnent un coup moyen plus fréquent entre la bijouterie et la banque, sans retarder la banque.
- **Réponse du créateur (06/11, vers 19 h 45) : oui** (« le petit agence oui »), après une explication en mots simples ; quand : la recommandation A (version 1).

**QB5. Le badge de la banque internationale (version 1)**
- A : seulement sur un homme ou une femme d'affaires de l'île (règle actuelle, TMF l.187).
- B : aussi dans un coffre de la banque, 6 % par coffre (31 % de chances par braquage complet).
- **Recommandation : B.** Braquer la banque prépare le plus gros coup de la ville, comme la chaîne des cartes de sécurité des serveurs FiveM [17].
- **Réponse du créateur (06/11, vers 19 h) : B** (« 5 je valide »).

**QB6. Un guichetier braqué peut-il ouvrir le coffre ?** (posée le 06/11 au soir, après la règle « comme un vrai criminel »)
- A : **oui, avec la temporisation** : il marche jusqu'au boîtier (le bandit le garde en joue, à moins de 10 m), entre le code, la porte s'ouvre après 90 s ; mais il tape le **code de contrainte** : l'alarme silencieuse part aussitôt.
- B : **non** : de jour, seule la perceuse (160 s) ouvre la porte.
- C : **oui, tout de suite**, sans attente.
- **Recommandation : A.** C'est le vrai système des banques : un code sous contrainte lance le délai et une alarme silencieuse [43]. Cela donne une 2e façon d'ouvrir de jour (sans bruit pour les bandits, et aucun policier ne peut l'arrêter), sans rendre la perceuse inutile : il faut un guichetier vivant, tenu en joue, et la police est prévenue tout de suite. Avec C, la perceuse ne servirait plus à rien de jour.
- **Réponse du créateur (06/11, vers 22 h 40) : A** (« 6A »).

**QB7. Les otages** (posée le 06/11 au soir ; la règle du créateur ne les cite pas)
- A : les PNJ braqués obéissent, puis fuient et appellent dès que le bandit s'éloigne ; le transport d'otages et les boucliers humains peuvent s'ajouter aux interactions.
- B : **tenir la foule** : un bandit armé crie « À terre ! » ; clients et guichetiers se couchent, ne fuient pas et n'appellent pas tant qu'un bandit armé reste dans le hall ; 10 s après son départ, ils fuient et appellent.
- C : **vrais otages** : comme B, et un bandit peut emmener un otage devant lui ; la police IA ne tire pas sur celui qui le tient.
- **Recommandation : B.** C'est le classique des braquages de banque dans les jeux : GTA Online, où le guichetier sonne quand la foule n'est plus tenue [1] ; Payday 2, où les civils couchés puis attachés n'appellent pas [85][87]. Le vrai otage (C) existe dans Payday (échange contre du temps ou contre un coéquipier arrêté [85][86]) et sur des serveurs FiveM (un otage exigé pour la grande banque [26]). Mais il demande des animations, de nouvelles règles pour la police IA (Ibrahim), et il pousse au camping face à des policiers humains. À garder pour plus tard.
- **Réponse du créateur (06/11, vers 22 h 40) : B** (« 7B »).

**QB8. Les gardes de la banque : vigile ou policier posté ?** (posée le 06/11 vers 23 h 15, après la décision du créateur sur `CIVIL_15` : le vigile devient un garde de sécurité armé, qui défend le lieu, donne l'alerte, ne menotte pas et ne prend pas de place de police ; la session carte pose la même question pour la bijouterie et le yacht)
- A : **1 vigile à la place** du policier posté (banque internationale : 2 vigiles ; agences : aucun garde).
- B : **1 vigile en plus** du policier posté (banque : 2 gardes).
- C : **2 vigiles à la place** du policier posté.
- **Recommandation : A.** Le policier posté passait en dernier pour les places libres (après la poursuite et le yacht, décision 7 B) : la banque restait souvent sans garde. Le vigile est toujours là et ne retire aucun policier à la poursuite. Et un vigile en costume, c'est ce qu'on voit dans une vraie banque, pas un policier en faction.
- **Réponse du créateur (06/11, vers 23 h 45)** : « la banque faut que ça soit comme le sauter banque 2 policier de bas niveau et des agents de sécurité, je vais envoyé la banque demain elle pourra être intégré à la maps ». Donc 2 policiers postés de bas niveau et des vigiles en plus (2 proposés) ; la banque elle-même arrive le 07/11, à intégrer.

**Les modèles 3D** (porte de chambre forte, coffres, perceuse) ne font pas une question de plus : ils suivent ta réponse à la **Q4 de la session intérieurs** (gratuit d'abord, achat seulement si l'intérieur gris montre un manque). Choix gratuits repérés : porte BlendSwap n° 22395 (CC0), coffres BlendSwap n° 9042 (CC BY) ; la perceuse, introuvable, serait fabriquée par TRELLIS.2.

## 7 bis. Mise à jour du 07/11 (règles du QG et du créateur, packs fournis)

- **Règles du 07/11** (GD §4, §6, §16), qui l'emportent sur cette étude là où elles diffèrent : la banque s'ouvre **au niveau 20** ; c'est un **gros lieu** : son **alarme silencieuse** prévient même quand on crochète (20 s, zone 2 fois plus large ; tout de suite si on force) ; chaque lieu a des **dispositifs de surveillance** neutralisables (catalogue du QG : `Docs/Propositions/Dispositifs-de-surveillance.md`, banque = 7 dispositifs, à valider sauf la parade « menace ») ; **menacer l'employé** (8 m, 6 s : il ne peut pas appuyer, puis il donne le code) ; l'argent, ce sont des **billets sans plafond**, mais plus on en porte, plus la chaleur monte. Détail et conséquences : fiche `TASKS/TB1-banque.md` (B1, B3, B7, B9, B10, B15, B25, B26).
- **Repères qui confirment le choix** : *Payday 2* a une alarme silencieuse à la banque et une serrure à retardement (Big Bank) [63] ; *Entry Point* laisse 25 à 45 s pour couper l'alarme [36], proche des 20 s du QG ; *GTA Online* fait sonner le guichetier quand la foule n'est plus tenue [1], comme « menacer l'employé ».
- **La banque fournie par le créateur** (07/11) : `Content/ModularBank` (façade, hall, guichets, porte de chambre forte, coffres individuels, liasses, lingots, bureaux) et `Content/BankHeistBundlePack` (porte de chambre forte, alarme, caméra, grille). Il ne manque que la **perceuse**. Les objets choisis élément par élément : fiche, B19.

## 8. Sources

Toutes lues le 06/11/2026 (par trois agents de recherche et par la session banque). Les avis sont résumés, pas recopiés.

GTA Online et GTA V
- [1] https://gta.wiki/w/The_Fleeca_Job
- [2] https://www.gtaboom.com/GTA_Online_Heist:_The_Fleeca_Job
- [3] https://www.gfinityesports.com/article/how-to-drill-in-gta-online-heists-fleeca-job-pacific-standard-cayo-perico-rockstar-games-xbox-one-series-x-ps4-ps5-pc
- [4] https://steamcommunity.com/app/271590/discussions/0/385428458170677469
- [5] https://gta.wiki/w/Fleeca
- [6] https://gta.wiki/w/The_Bank_Contract/Finale
- [7] https://www.gtaboss.gg/gta-5-online/guides/how-to-complete-the-pacific-standard-job-in-gta-online
- [8] https://gta.wiki/w/The_Pacific_Standard_Job
- [9] https://gta.wiki/w/Pacific_Standard_-_Signal
- [10] https://gta.wiki/w/The_Paleto_Score
- [11] https://steamcommunity.com/app/271590/discussions/0/3115899349878731492/ (01/03/2021)
- [12] https://steamcommunity.com/app/271590/discussions/0/535151589905650068/ (27/07/2015)
- [13] https://steamcommunity.com/app/271590/discussions/0/617335934143682176 (17/05/2015)
- [14] https://steamcommunity.com/app/271590/discussions/0/3056238497034512057 (06/07/2021)

Serveurs FiveM et de jeu de rôle
- [15] https://qbcore.org/docs/qbcore-resources/qb-bankrobbery
- [16] https://raw.githubusercontent.com/qbcore-framework/qb-bankrobbery/main/cl_config.lua
- [17] https://raw.githubusercontent.com/qbcore-framework/qb-bankrobbery/main/server/main.lua
- [18] https://raw.githubusercontent.com/qbcore-framework/qb-bankrobbery/main/sv_config.lua
- [19] https://gist.github.com/loaf-scripts/c9be90771710216036eed733088c25e8
- [20] https://docs.wasabiscripts.com/crime-series/wasabi-fleecarobberies/configuration
- [21] https://docs.wasabiscripts.com/crime-series/wasabi-paletorobbery/configuration
- [22] https://zevo-scripts.gitbook.io/home/gabz-pacific-heist/config
- [23] https://forum.cfx.re/t/pacific-bank-heist/5278355 (28/10/2024)
- [24] https://forum.cfx.re/t/standalone-pacific-bank-robbery-by-specialstos-v1-0-1/2886540 (15/05/2021)
- [25] https://forum.cfx.re/t/paid-qbcore-esx-bank-truck-robberies-job/4878016 (07/07/2022)
- [26] https://sites.google.com/view/oasis-pd-sops/rules-of-engagement-robberies-heists-etc
- [27] https://impulse-roleplay-1.gitbook.io/impulse-roleplay-rulebook/basics/section-9-heist-and-robbery-conduct
- [28] https://forum.cfx.re/t/preview-new-bank-robbery/603073 (25-26/06/2019)

Roblox
- [29] https://jailbreak.fandom.com/wiki/Rising_City_Bank
- [30] https://jailbreak.fandom.com/wiki/Robberies_%26_Heists
- [31] https://jailbreak.fandom.com/wiki/Handcuffs
- [32] https://jailbreak.fandom.com/wiki/Bounty
- [33] https://mad-city.fandom.com/wiki/Bank
- [34] https://mad-city.fandom.com/wiki/Heists
- [35] https://mad-city.fandom.com/wiki/Handcuffs
- [36] https://entry-point.fandom.com/wiki/The_Deposit
- [37] https://tvtropes.org/pmwiki/pmwiki.php/VideoGame/JailbreakRoblox
- [38] https://www.thetoptens.com/roblox/hardest-roblox-jailbreak-bank-floors/
- [39] https://www.sportskeeda.com/roblox-news/top-5-worst-heist-locations-roblox-jailbreak (18/03/2023)

Banques réelles
- [40] https://www.automatic-systems.com/ier-content/uploads/2017/11/cl635-bpdt-fr-0.pdf
- [41] https://bankeo.info/braquage-de-banque-un-chiffre-en-large-recul.html
- [42] https://www.lyoncapitale.fr/actualite/braquage-rate
- [43] https://en.wikipedia.org/wiki/Time-delay_combination_locks
- [44] https://www.koerber.com/en/insights-and-events/80-years-koerber/timelock-story
- [45] https://cphm.ca/?p=6148
- [46] https://en.wikipedia.org/wiki/Dye_pack
- [47] https://en.wikipedia.org/wiki/Intelligent_banknote_neutralisation_system
- [48] https://phys.org/news/2015-10-hidden-gps-devices-track-legal.html
- [49] https://abc7chicago.com/police-followed-the-money-after-des-plaines-bank-robbery-with-secret-gps-tracker/5719040/
- [50] https://www.dfs.ny.gov/industry_guidance/industry_letters/il20030908_best_practices_prevention_bank_robberies
- [51] https://www.deux-sevres.gouv.fr/contenu/telechargement/17245/144170/file/12%20je%20sais%20comment%20reagir%20en%20cas%20de%20vama.pdf
- [52] https://www.plus.transformation.gouv.fr/police-nationale?print=1
- [53] https://www.moneyvox.fr/banque/actualites/83225/video-braquage-de-banque-ces-5-casses-qui-ont-marque-histoire
- [54] https://www.assemblee-nationale.fr/dyn/13/questions/QANR5L13QE46793
- [55] https://fr.wikipedia.org/wiki/Attaque_%C3%A0_main_arm%C3%A9e
- [56] https://www.franceinfo.fr/economie/emploi/metiers/armee-et-securite/securite-les-braquages-de-moins-en-moins-nombreux_2458282.html
- [57] https://www.ihemi.fr/sites/default/files/publications/files/2019-12/note_38_0.pdf
- [58] https://www.lesclesdelabanque.com/particulier/pourquoi-et-comment-louer-un-coffre-a-la-banque/
- [59] https://www.brut.media/fr/articles/le-directeur-braque-sa-propre-banque-six-ans-de-prison-requis-2
- [60] https://www.verbraucherzentrale.nrw/einbruch-in-der-sparkasse-gelsenkirchen-wer-haftet-fuer-mein-schliessfach-116043

Payday, Red Dead Redemption 2, The Finals, Hitman, Watch Dogs, Crime Boss
- [61] https://wikiwiki.jp/payday2ch/BANK%20HEIST
- [62] https://steamcommunity.com/sharedfiles/filedetails/?id=267214370 (guide « Long Guide », retiré de la communauté mais lisible)
- [63] https://wikiwiki.jp/payday2ch/THE%20BIG%20BANK
- [64] https://wikiwiki.jp/payday2ch/FIRST%20WORLD%20BANK
- [65] https://charlieintel.com/games/payday-3-no-rest-for-the-wicked-heist-guide-274601 (22/09/2023)
- [66] https://www.dexerto.com/gaming/payday-3-no-rest-for-the-wicked-stealth-2301197
- [67] https://steamcommunity.com/app/1272080/discussions/0/3879344463512944701 (23/09/2023)
- [68] https://steamah.com/payday-3-stealth-mechanics-guide/ (29/09/2023)
- [69] https://outof.games/realms/payday-3/guides/319-how-to-complete-no-rest-for-the-wicked-in-payday-3-loud-edition/
- [70] https://gamewith.net/red-dead-redemption2/article/show/1265
- [71] https://www.gamepressure.com/red-dead-redemption-2/sodom-back-to-gomorrah/z4b828
- [72] https://reddeadredemption2.wiki.fextralife.com/Banking,+the+Old+American+Art
- [73] https://www.thefinals.wiki/wiki/Cashout
- [74] https://www.thefinals.wiki/wiki/Cash_Box
- [75] https://www.videogamer.com/?p=1086305 (25/07/2024)
- [76] https://steamcommunity.com/app/218620/discussions/8/1638669204743627985 (31/08/2019)
- [77] https://www.gamepressure.com/hitman-2/cameras-how-to-avoid/z3b908
- [78] https://www.gamepressure.com/watchdogs/description-of-the-available-skills/ze632c
- [79] https://steamcommunity.com/app/218620/discussions/8/530645446316104445/ (26/06/2015)
- [80] https://steamcommunity.com/app/218620/discussions/8/1744517965168733268 (01/02/2020)
- [81] https://steamcommunity.com/app/2933080/discussions/0/4409669206924104404 (03/07/2024)

Horaires des banques
- [82] https://presse.credit-agricole.com/download-pdf/5bc0d9846267e511111b102f
- [83] https://www.moneyvox.fr/banque/actualites/84576/ces-departements-ou-les-agences-ouvrent-moins-de-5-heures-par-jour

Ajoutée pendant la relecture
- [84] https://gta.wiki/w/Shop_Robbery (25 lieux de braquage de commerces)

Ajoutées le 06/11 au soir (otages, QB7 ; trouvées par recherche web, pages de wiki fermées aux outils)
- [85] https://payday.fandom.com/wiki/Hostage_Taker (Payday 2 : les otages retardent l'assaut et s'échangent contre un coéquipier ; liens de serrage)
- [86] https://primagames.com/?p=179482 (Payday 3 : échange d'otages contre du temps)
- [87] https://gameinformer.com/b/features/archive/2013/08/13/payday-2-strategy-guide (attacher les civils pour qu'ils n'appellent pas)

**Non trouvé** (recherche du 06/11) : avis Reddit (fermé aux outils), règles de NoPixel (site protégé), durée officielle de recharge des braquages de GTA Online, durée du pack d'encre de Payday 3, temps de réparation d'une perceuse de Payday 2, durée exacte d'ouverture de la banque de Mad City, chiffres de braquages en France après 2018.
