# TM3 — Chaque élément de la carte sert à quelque chose (proposition de règles de jeu)

| Champ | Valeur |
| --- | --- |
| Statut | **validée par le créateur (06/11, vers 10 h 30)** avec les décisions ci-dessous (elles priment sur le reste de la fiche) ; règles reportées dans `GAME_DESIGN.md` (§6 « La carte vivante », §16) ; rien n'est codé ; la carte (TM3) pose d'abord le ponton du yacht |
| Écrit par | Claude Code (session ville neuve, TM3), d'après `GAME_DESIGN.md`, `T06a`, `TM2`, `TM3` et les tableaux de `Data/VilleNeuve/` |
| Réseau | **Le serveur décide de tout** : contenu, alarme, gardes, caméras, charge portée, cachette. Le client ne fait que demander (touche E) |
| Dépend de | T06a (fouille et sac), T04b (piste), T08a (mise à l'abri, saisie), TM2 (civils qui marchent), TM3e (objets qui cassent) : fiches prêtes, **pas encore codées** |

## Décisions du créateur (06/11, réponses aux 6 questions de la fin)

1. **Écrire ces règles dans `GAME_DESIGN.md`** : **oui** (« Oui, valider »).
2. **Les gardes** : **B, des policiers IA postés** (06/11, matin), pris sur les places de police libres (§3), avec les règles de la police IA ; sans place libre, personne n'est posté : caméras, alarme et appel radio aux policiers humains. **Complétée le 06/11 au soir** (décision du créateur sur `CIVIL_15`, `GAME_DESIGN.md` §6 « Les gardes ») : **deux sortes de gardes**. Les **vigiles** sont des **gardes de sécurité**, PNJ **armés** (`CIVIL_15`), postés aux lieux à surveiller (banque, bijouterie, yacht) : ils défendent le lieu plus souvent qu'un civil, donnent l'alerte, **ne menottent pas** et **ne prennent pas de place de police** ; comme tout PNJ, ils se braquent, se frappent ou se tuent (décision 7). Les **policiers IA postés** restent ceux de la décision du matin. Dans cette fiche, « vigile » se lit donc **« garde de sécurité »** (et non plus « policier IA posté »). **Tranché le 07/11 par la carte** (règle du créateur « Décider soi-même », `TASKS/SESSIONS-SYSTEME.md`) : **les lieux privés n'ont que des vigiles**, sans policier posté en plus (yacht, bijouterie, hypermarchés : 1, port : 2 gardiens, villa : 1 gardien) ; seule la banque garde ses 2 policiers postés en plus de ses 2 vigiles (TB1, QB8). Raison : les places de police sans joueur servent d'abord aux patrouilles et aux appels (GD §3), et un lieu privé est gardé par sa propre sécurité, la police n'arrivant qu'à l'alarme. Repères : *Payday 2* (bijouterie : gardes de sécurité sur place, police à l'alarme), *GTA Online* (Cayo Perico : gardes privés, aucun policier), *Hitman* (sécurité privée des villas).
3. **Le yacht** : dans l'**environnement de validation J2 sur la carte grise** (après T06a et T08a).
4. **Le yacht à quai** : **par moments**, 12 min toutes les 40 min, annoncé à tous (corne de brume, appel radio à la police).
5. **Fuir par la mer** (vedettes pilotables) : **version 1**.
6. **Petit vol sur un civil** : **tout vol remarqué rend « recherché »** (règle du 07/11, GD §6 : en douce, de dos et sans témoin, rien n'est remarqué). Le créateur, mot pour mot : « Oui forcément petit vol d'être civil vont le voir, ils vont signaler la police donc tu seras recherché ». Le vol discret reste plus lent et moins chaud (`VOL_CIVIL_DISCRET` 2 contre `VOL_CIVIL_ARRACHE` 5), et, remarqué, il rend recherché comme l'autre ; un petit objet prend un **emplacement du sac** (6 au départ ; l'argent est hors des emplacements et sans plafond, GD §4, 07/11).
7. **Comme un vrai criminel** (06/11 au soir, `GAME_DESIGN.md` §6, commit fbd88b2, qui remplace « civils jamais blessés » et « pas de civil menacé avec une arme ») : tout civil et tout PNJ peut être **volé**, **menacé arme au poing** (« négocier » : il obéit, donne ce qu'il porte, dit le code de sa carte), **frappé** ou **tué**, toujours sans sang. **Un vol remarqué** (à l'arraché, ou en douce mais vu par un témoin) l'est tout de suite ; en douce, de dos et sans témoin, rien n'est remarqué (07/11) ; **parfois** le volé frappe le voleur ou sort une arme et tire. Fréquences, durées et armes : sessions des civils (TM2) et des lieux ; actes et chaleur : piste (T04b). Les sections 2, 4 et 6 ci-dessous sont mises d'accord.

## La consigne du créateur (06/11, mot pour mot)

« Oublie pas chaque élément qu'il y a sur la map doit être vivant, c'est-à-dire que tout ce que tu as créé peut être volé ou bien servir à quelque chose dans un but précis comme le yacht que tu as créé, doit avoir une fonction qui serait peut-être le mieux d'un milliardaire où dedans il y a des lingots d'or qui peuvent être volés qui est ultra surveillé par exemple ; ceci est un exemple car ça doit vraiment servir à une fonction »

Le même jour : les civils sont des PNJ qui marchent, et tout ce qu'ils portent (sac, mallette, téléphone, appareil photo, cabas…) peut être volé par les bandits (`TM2`, « Consignes du créateur du 06/11 ») ; direction artistique : très beau, semi-réaliste stylisé, pas du réalisme pur.

## 1. Le principe

Chaque élément de la carte fait **au moins une** de ces quatre choses :

1. **Se vole** : on le prend et il va dans le sac (portefeuille, bijoux, voiture, vêtement…), ou on le **porte à deux mains** s'il est lourd (caisse de lingots, cartons, tableau).
2. **Se braque** : on l'ouvre en **crochetant** (E, lent, discret) ou en **forçant** (Maj + E, rapide, alarme), exactement comme les points de fouille de T06a.
3. **Sert** : cacher son sac ou se cacher, bloquer une voiture, couper la vue, se mettre à couvert, grimper pour voir loin, traverser à pied, saboter, distraire, appeler à l'aide.
4. **Réagit** : alarme, caméra, garde, témoin. Chaque réaction est un **signalement** de la piste (§5), jamais une information magique.

**Aucun système à part** : tout passe par les règles qui existent. Ce qu'on vole va dans **le sac** (T06a) et rend **recherché** (§8) ; chaque délit donne des points de **chaleur** (`ChaleurActes.csv`) ; chaque réaction est un **signalement** (`Signalements.csv`, T04b) qui fait un **point chaud** ; on se met à l'abri en **planque** ou au **point d'extraction** (§10) ; les gros coups sont **débloqués par le niveau** (§4, §7, version 1). Les actes proposés ici sont des **délits**, sauf **braquer, frapper ou tuer** quelqu'un, qui sont des **violences** (GD §5) ; une fois une violence signalée, la police IA tire (posture, §5).

### Comment lire les tableaux

- **Qui s'en sert** : B = bandit, P = police, C = civil.
- **Surveillance** (0 à 5) : 0 rien ; 1 des témoins (civils) ; 2 une caméra ; 3 caméra et alarme ; 4 gardes, caméras et alarme ; 5 tout cela et la police tout près.
- **Niveau requis** : niveau bandit de 1 à 10 (**hypothèse** : l'échelle des niveaux est le travail de l'atelier 03). pendant les tests J1/J2, un compte de développement peut contourner le prérequis de niveau ; la règle V1 reste le niveau indiqué pour chaque élément ; « — » = aucun.
- **Priorité** : **J1_TEST / J2_TEST** = jalons de validation internes sur carte d'essai ; **V1** = jeu complet livré ; **PLUS_TARD** = hors périmètre V1.
- **Actes de chaleur** : déjà dans `ChaleurActes.csv` : `CAMBRIOLAGE` 15, `BUTIN_PAR_100_PIECES` 3, `VOL_VOITURE` 10, coups et tirs ; prévu par T06a : `CAMBRIOLAGE_DISCRET` 5. **Proposés** (nouveaux, tous des délits) : `VOL_CIVIL_DISCRET` 2, `VOL_CIVIL_ARRACHE` 5, `DEGRADATION` 2, `SABOTAGE` 10, `ALARME_GRAND_COUP` 20, `CAISSE_LINGOTS` 15 (par caisse).
- **Signalements** (la piste) : prévus par T04b : `ALARME_LIEU`, `ALARME_VOITURE`, `VU_POLICIER_IA`, `VU_POLICIER_HUMAIN`, `COUP_DE_FEU` ; `TEMOIN` arrive avec les civils de TM2 (GD §5) ; en version 1 : `CAMERA_CARREFOUR`, `TRACEUR_VOITURE` ; `TRACEUR_SAC` : yacht (J2), banque (TB1), bijouterie (version 1), comme GD §5. **Adoptés** (GD §5, ligne « Dispositifs d'un lieu », 07/11) : `CAMERA_LIEU` (2 s, 10 m, toutes les 15 s, la tenue est notée) et `VU_VIGILE` (le garde : 0 s, 5 m, toutes les 2 s) ; ceux du yacht en J2.

### Les 9 briques à coder une seule fois

Chaque élément du tableau est fait d'une ou deux briques. Une fois une brique codée, un nouvel élément ne demande **qu'une ligne** de `Fonctions.csv` (section 5).

| Brique | Ce qu'elle fait | S'appuie sur |
| --- | --- | --- |
| **FOUILLE** | Crocheter (E) ou forcer (Maj + E) ; le point est vide ensuite ; le stock revient | T06a |
| **PRENDRE** | Ramasser un petit objet : il va dans le sac | Sac de T06a |
| **PORTER** | Charge lourde à deux mains : ni course, ni saut, ni arme ; marche plus lente ; on la pose (E), on la range dans un coffre de voiture ; mis à terre, on la lâche | Nouveau (même logique que le sac qui tombe) |
| **CACHER** | Cacher son sac (9 min au plus dans une corbeille), ou se cacher soi-même | Sac au sol de T06a ; règle « être vu » (§5) |
| **OBSTACLE** | Bloque une voiture, la vue ou les balles ; casse en voiture | Collisions de la carte, casse de TM3e |
| **GRIMPER** | Échelle, hall traversant, porche, toit : un point de vue ou un passage à pied | Nouveau (léger) |
| **SABOTER** | Couper pour un temps : caméras, radio de la police, lumière, traceur | Nouveau |
| **GUET** | Ce qui voit et prévient : alarme, caméra, vigile, témoin | Piste de T04b, vue du policier IA de T07a |
| **VOL_CIVIL** | Voler ce que porte un civil : discret (E 3 s, de dos, sans être vu) ou à l'arraché (Maj + E 1 s : il crie et appelle) | Civils de TM2 |

### Le coût pour un serveur à 15 joueurs

- Un élément ne coûte **rien** tant qu'aucun joueur n'est à moins de son rayon (`rayon_actif_m`, 60 à 250 m) ; le serveur ne garde l'état **que des éléments touchés** (vidé, caché, cassé), comme la casse de TM3 (état par tuile).
- **Vigiles** (gardes de sécurité armés, décision 2) : 6 au plus par grand coup, 12 au plus sur le serveur, créés seulement quand un bandit approche. Ils **ne prennent pas** les places de police (les policiers IA postés restent limités aux places libres, §3).
- **Caméras** : un calcul toutes les 0,5 s, seulement pour les bandits recherchés ou dans une zone privée, à moins de 40 m.
- **Charges lourdes** : une par caisse portée ou posée (une douzaine au plus sur le serveur).
- **Objets des civils** : dans le budget de TM2 (60 piétons au plus sur le serveur).

## 2. Le grand tableau, quartier par quartier

### Centre-ville (centre, quartier résidentiel, île d'affaires)

| Élément | Fonction | Qui s'en sert | Ce qu'on vole ou ce que ça donne | Surveillance | Chaleur et piste | Niveau requis | Ce qui existe déjà | Système à créer | Priorité |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Banque (`BANQUE_1`) | Braquer | B ; P la défend | 2 000 à 3 500 pièces, sac à traceur | 4 : 1 vigile, 2 caméras, alarme | `CAMBRIOLAGE` ou `_DISCRET`, `BUTIN_PAR_100_PIECES` ; `ALARME_LIEU`, `CAMERA_LIEU`, `TRACEUR_SAC` | 8 | `Lieux_VilleNeuve.csv` (6 points, 3 / 12 s, 900 s) ; bâtiment (`batiments.LIEUX`) | FOUILLE, GUET ; lignes `BANQUE` de `Butin.csv` | TB1 (juste après l'ARRÊT J2) |
| Banque internationale (`BANQUE_INTERNATIONALE_1`, tour de 112 m sur l'île) | Braquer (grand coup, §4) | B ; P | 6 000 à 9 000 pièces | 5 | idem (la chaleur plafonne à 100) | 10 | `Lieux_VilleNeuve.csv` (8 points, 4 / 15 s, 1 200 s) | FOUILLE, GUET, badge volé (VOL_CIVIL) | V1 |
| Bijouteries (`BIJOUTERIE_1` au centre, `_2` sur l'île) | Casser la vitrine ou crocheter | B | 800 à 1 500 pièces en bijoux légers, sac à traceur | 3 : 1 vigile armé (décision 2), caméra, alarme | idem ; `VU_VIGILE`, `TRACEUR_SAC` | 4 | `Lieux_VilleNeuve.csv` (4 points, 3 / 10 s) | FOUILLE (vitrine sur la rue) ; lignes de `Butin.csv` | V1 |
| Boutique (`BOUTIQUE_1`) | Changer de tenue, acheter | B (P : accessoires) | Une tenue : la description ne correspond plus, +1/3 de barre d'oubli | 1 | Aucun acte | — | `Lieux_VilleNeuve.csv` ; règles §4 et §5 | Boutique (déjà prévue en V1) | V1 |
| Maisons (`MAISON_1` à `_5`) | Cambrioler | B | 50 à 150 pièces, munitions, couteau, pistolet | 1 : voisins | `CAMBRIOLAGE` ou `_DISCRET` ; `ALARME_LIEU` | 1 | `Lieux_VilleNeuve.csv`, `Butin.csv` (`MAISON_*`) | FOUILLE (T06a) | J1_TEST |
| Petits commerces des îlots (rez-de-chaussée à store) | Casse-vitrine éclair (Maj + E 2 s) | B | 20 à 80 pièces | 1 : passants | `CAMBRIOLAGE` ; `ALARME_LIEU`, `TEMOIN` | 1 | Boutiques à store des façades (`batiment_anneau`) ; aucune position par boutique | FOUILLE à 1 point ; liste des vitrines (une sur dix « ouverte » à la fois) | V1 |
| Cours des îlots fermés | Couper à pied par un porche ; se cacher de la rue | B ; P | Un raccourci, la vue coupée | 0 | — | — | Cours plantées (`batiments.anneau`) ; aucun porche | GRIMPER (porches ouverts) | V1 |
| Tours de bureaux (île) | Hall gardé ; civils en costume | C ; B | Mallettes et badges (voir « Civils ») | 2 : caméra du hall | `CAMERA_LIEU` | — | Tours à retrait (`batiments.py`) | GUET | V1 |

### Cité Nord

| Élément | Fonction | Qui s'en sert | Ce qu'on vole ou ce que ça donne | Surveillance | Chaleur et piste | Niveau requis | Ce qui existe déjà | Système à créer | Priorité |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Supérettes (`SUPERETTE_3`, `_4` ; les autres en zone commerciale et aux villas) | Braquer la caisse | B | 100 à 300 pièces, 12 munitions, couteau (40 %), mitraillette (15 %) | 1 à 2 | `CAMBRIOLAGE` ou `_DISCRET` ; `ALARME_LIEU` | 1 | `Lieux_VilleNeuve.csv`, `Butin.csv` (`SUPERETTE_*`) | FOUILLE (T06a) | J1_TEST |
| Barres et halls d'entrée | Traverser une barre par son hall (devant, derrière) ; monter par l'escalier | B fuit ; P poursuit | Un passage à pied que la voiture ne prend pas | 0 | — | — | Barres, auvents des halls (`vie_de_cite`) | GRIMPER : un hall sur trois traversant | V1 |
| Linge aux balcons | Prendre un vêtement (E 3 s) | B | Une tenue : compte comme un changement de tenue (§5) | 1 : habitants | `VOL_CIVIL_DISCRET` ; `TEMOIN` | — | Linge de 6 couleurs (`vie_de_cite`) | PRENDRE (tenue) ; étendoirs au rez-de-chaussée (le linge est en étage) | V1 |
| Climatiseurs, paraboles | Se cacher derrière, sur un toit | B | Un couvert | 0 | — | — | `vie_de_cite`, `toiture` | GRIMPER (toits accessibles) | Plus tard |
| City stades (5) | Se retrouver entre alliés ; semer une voiture (grillage, portillons) | B ; P ; C y jouent | Rendez-vous, passage à pied | 1 : joueurs du stade | `TEMOIN` | — | `batiments.city_stade` (5) | Portillons dans le grillage ; « s'allier » (§7) | V1 |
| Murets tagués (123) et murs à graffitis | S'accroupir derrière ; taguer (plus tard) | B ; P | Couvert contre les balles et la vue | 0 | `DEGRADATION` (tag) | — | `murets_de_cite` (123) | Rien (collision) ; tag plus tard | J1_TEST (couvert) |

### Zone commerciale

| Élément | Fonction | Qui s'en sert | Ce qu'on vole ou ce que ça donne | Surveillance | Chaleur et piste | Niveau requis | Ce qui existe déjà | Système à créer | Priorité |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Hypermarchés (15 grandes surfaces) | Braquer l'accueil (coffre de la recette) et les caisses | B | 400 à 900 pièces ; la recette part ensuite dans le fourgon blindé | 3 : 1 vigile (garde de sécurité, décision 2), caméras, alarme | `CAMBRIOLAGE` ou `_DISCRET` ; `CAMERA_LIEU`, `VU_VIGILE` | 3 | 15 grandes surfaces (entrée vitrée, marquise, enseignes inventées) ; aucune ligne dans `Lieux_VilleNeuve.csv` | Type `HYPERMARCHE` dans les lieux et le butin | V1 |
| Parkings (environ 2 765 voitures garées) | Changer de voiture ; se perdre entre les voitures | B | +1/3 de barre d'oubli (§5) | 1 | `VOL_VOITURE` ; `ALARME_VOITURE` | — | Places tracées et voitures (`voitures.py`) | Voir « Voitures garées » | J1_TEST |
| Station-service | Braquer la boutique | B | 100 à 300 pièces | 2 : caméra | `CAMBRIOLAGE` ; `CAMERA_LIEU` | 2 | `batiments.station_service` (auvent, pompes, boutique, totem) | FOUILLE (comme une supérette) ; position à exporter | V1 |
| Restaurant rapide | Braquer le guichet du service au volant **sans descendre** de voiture | B | 50 à 150 pièces | 2 : clients en file | `CAMBRIOLAGE` ; `TEMOIN` | 2 | `batiments.restaurant_rapide` (auvent du guichet) | FOUILLE « depuis la voiture » | V1 |
| Concession automobile | Voler la voiture d'exposition (grand coup, §4) | B | Une sportive à traceur | 3 | `ALARME_LIEU`, `VOL_VOITURE`, `TRACEUR_VOITURE` | 5 | `batiments.concession` ; **absente de la dernière construction** (`maquette.json` : station et restaurant seulement) | La reposer ; baie vitrée cassable | V1 |
| Armureries (`ARMURERIE_1` à `_3`) | Cambrioler | B | 300 à 600 pièces, armes, munitions lourdes | 3 : alarme, caméra | `CAMBRIOLAGE` ou `_DISCRET` ; `ALARME_LIEU` | 3 | `Lieux_VilleNeuve.csv`, `Butin.csv` (`ARMURERIE_*`) | FOUILLE (T06a) | J1_TEST |
| Commissariat (`COMMISSARIAT_1`) | Police : réapparaître, se réarmer, réparer (V1), ranger les saisies ; bandits : la salle des scellés (grand coup, §4) | P ; B | Munitions (police) ; butin saisi (bandits) | 5 | Tout | 9 (scellés) | `Lieux_VilleNeuve.csv` ; drapeau, enseigne « POLICE », 4 barrières Vauban | Intérieur, salle des scellés | J1_TEST (réapparition) ; PLUS_TARD (scellés) |
| Rond-point fleuri | La police y pose son barrage (V1) | P | Un point de contrôle | 0 | — | — | `giratoires.py` | Outil « barrage » (§6, V1) | V1 |

### Port et mer

| Élément | Fonction | Qui s'en sert | Ce qu'on vole ou ce que ça donne | Surveillance | Chaleur et piste | Niveau requis | Ce qui existe déjà | Système à créer | Priorité |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **Yacht du milliardaire** (1, amarré au ponton du phare) | Braquer le coffre (section 3) | B ; P le défend | 3 caisses de 4 lingots d'or | 5 | `ALARME_GRAND_COUP`, `CAISSE_LINGOTS` ; `ALARME_LIEU`, `VU_VIGILE`, `CAMERA_LIEU`, `TRACEUR_SAC` | 8 | Modèle `YACHT` (`Objets3D.csv`) ; 6 yachts au mouillage (`marine.py`) | Ponton, vigiles, PORTER | J2_TEST (en gris) |
| Yachts au mouillage (5) | Ouvrir le coffre de bord (plus tard) ; repère de l'extraction par la mer | B | 300 à 800 pièces | 3 : caméra, alarme | `CAMBRIOLAGE` ; `ALARME_LIEU` | 5 | Positions dans `marine.csv` (dossier `Saved/`, hors Git) | Bateaux ; on ne nage pas encore | Plus tard |
| Porte-conteneurs à quai | Ouvrir le conteneur de valeur (grand coup, §4) | B | Cartons d'électronique (lourds) | 4 | `CAMBRIOLAGE` ou `_DISCRET` ; `ALARME_LIEU`, `VU_VIGILE` | 6 | `marine.cargo` (à quai, devant `EXTRACTION_PORT`) | FOUILLE, PORTER, passerelle | V1 |
| Conteneurs des quais (361) | Semer à pied dans le labyrinthe ; ouvrir un conteneur « marqué » ; se cacher dans un conteneur ouvert | B ; P | 2 à 4 cartons | 3 : 2 gardiens, caméras sur les grues | idem | 6 | `batiments.conteneurs` (361 ; positions non exportées) | FOUILLE, PORTER, CACHER ; positions dans un CSV | V1 |
| Grues du port (5) | Monter dans la cabine (échelle, 15 s) : voir tout le port | B guette ; P aussi | Un point de vue | 2 : caméra | — | — | `batiments.grue` (5) | GRIMPER ; soulever un conteneur : plus tard | V1 |
| Entrepôts (`ENTREPOT_1`, `_2`) et bureau du port | Cambrioler ; voler le manifeste du cargo | B | 5 points ; le manifeste (montre le bon conteneur) | 3 | `CAMBRIOLAGE` ou `_DISCRET` ; `ALARME_LIEU` | 3 | `Lieux_VilleNeuve.csv` (5 points, 2 / 8 s) ; aucune ligne `ENTREPOT` dans `Butin.csv` | FOUILLE ; lignes de butin | V1 |
| Jetée et phare (embouchure) | Seul chemin vers le yacht ; poste de guet (vigile à jumelles) ; point de vue | B ; P | — | 4 quand le yacht est là | `VU_VIGILE` | — | `marine.jetee_et_phare` | GRIMPER, GUET ; dessus de jetée praticable | Avec le yacht |
| Vedettes (5) | Fuir par la mer (plus tard) | B ; P | Un bateau | 1 | `VOL_VOITURE` (même règle) | — | `marine.vedette` et sillages | Conduite de bateau : question 5 | Plus tard |
| Voiliers (16) | Repères au large ; plus tard, s'amarrer à un voilier compte comme une planque en mer (barre d'oubli × 2) | B | — | 0 | — | — | `marine.voilier` (16) | Avec les vedettes | Plus tard |
| Point d'extraction du port (`EXTRACTION_PORT`) | Mettre le butin à l'abri (10 s sans être vu) | B | Butin sauvegardé (V1) | 0 | (abri) | — | `Lieux_VilleNeuve.csv` | T08a | J1_TEST |

### Plage et corniche

| Élément | Fonction | Qui s'en sert | Ce qu'on vole ou ce que ça donne | Surveillance | Chaleur et piste | Niveau requis | Ce qui existe déjà | Système à créer | Priorité |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Serviettes (106) et baigneurs (119) | Voler le sac posé sur la serviette | B | 10 à 60 pièces, un téléphone | 1 : baigneurs | `VOL_CIVIL_DISCRET` ; `TEMOIN` | 1 | `plage.py` (`SERVIETTE_*`, `BAIGNEUR_*`, `ALLONGE_*`) | VOL_CIVIL sur un objet posé | V1 |
| Parasols (158) et transats (316) | S'allonger dessous : sans sac ni arme sortie, on est repéré moins vite | B | Jauge de repérage × 0,7 | 0 | — | — | `Mobilier_VilleNeuve.csv` | Petite règle de repérage ; casse (TM3e) | V1 |
| Postes de secours (2) | Le sauveteur voit loin (jumelles) et appelle vite | C | Témoin rapide : 5 s au lieu de 15 | 1 | `TEMOIN` (rapide) | — | `POSTE_SECOURS` (2) | GUET (témoin posté) | V1 |
| Promenade (parapet, ouvertures, bancs, jardinières) | Couvert ; passage à pied vers la plage que la voiture ne prend pas | B ; P | — | 0 | — | — | `plage.promenade` | Rien | J1_TEST |
| Point d'extraction de la plage (`EXTRACTION_PLAGE`) | Mettre le butin à l'abri | B | Butin sauvegardé (V1) | 0 | (abri) | — | `Lieux_VilleNeuve.csv` (hauteur à reposer au sol, noté en TM3d) | T08a | J1_TEST |
| Palmiers | Petits : cassent en voiture ; gros : couvert | Tous | — | 0 | — | — | `PALMIER*` (`Objets3D.csv`) | Casse (TM3e) | J1_TEST |

### Collines et ouvrages

| Élément | Fonction | Qui s'en sert | Ce qu'on vole ou ce que ça donne | Surveillance | Chaleur et piste | Niveau requis | Ce qui existe déjà | Système à créer | Priorité |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Pylône radio (colline des villas) | Saboter le relais de la police (grand coup, §4) | B ; P le répare | 60 s de radio brouillée | 2 : caméra | `SABOTAGE` ; « panne du relais » au central après 30 s | 6 | `batiments.pylone` | SABOTER, GRIMPER | V1 |
| Château d'eau | Monter : le plus haut point de vue de la ville | B ; P | Voir venir la police | 0 | — | — | `batiments.chateau_d_eau` | GRIMPER (échelle) | V1 |
| Villas | La villa du collectionneur (grand coup, §4) ; une villa sur dix « en vacances » à fouiller | B | Tableau, coffre | 3 | `CAMBRIOLAGE` ou `_DISCRET` ; `ALARME_LIEU` | 5 | `MAISON_5`, `SUPERETTE_5`, villas (`batiments.py`) | FOUILLE, PORTER | V1 |
| Église (village) | Sa cloche sonne quand une alarme part dans le village : tout le monde l'entend | Tous | Un avertissement | 0 | (avec `ALARME_LIEU`) | — | `batiments.eglise` | Le son | Plus tard |
| Barrage | Passage étroit : la police y pose un barrage (V1) | P ; B | — | 0 | — | — | `ouvrages.barrage`, route `BARRAGE` | Outil « barrage » | V1 |
| Tunnel (tube de 665 m) | Sous terre, les traceurs se taisent (réel : pas de GPS) ; aucune caméra : on y change de voiture | B | La piste se refroidit | 0 | Coupe `TRACEUR_VOITURE` et `TRACEUR_SAC` | — | `ouvrages.tunnels` ; `EXTRACTION_TUNNEL` tout près | Règle « sous terre » | V1 (avec les traceurs) |
| Ponts (9) | Goulots pour les barrages de police (V1) ; dessous, à l'abri des regards | P ; B | — | 0 | — | — | `Routes.csv` (niveau `PONT`), piles | Rien | J1_TEST |
| Col en lacets (`EXTRACTION_COL`) | Sortir de la ville, se mettre à l'abri | B | Butin sauvegardé (V1) | 0 | (abri) | — | `Lieux_VilleNeuve.csv` | T08a | J1_TEST |
| Forêts, champs, lac | Se cacher à pied : les arbres coupent la vue | B | — | 0 | — | — | `vegetation.py`, quartiers `FORET_*`, `CHAMPS_*` | Rien (règle « être vu ») | J1_TEST |
| Garages de la zone d'activités | Repeindre la voiture (30 s, payant), enlever un traceur, réparer (§16) | B | La voiture ne correspond plus à la description | 1 | — | 3 | Hangars du quartier `ACTIVITES`, `ARMURERIE_2` à côté | Nouveau lieu « garage » | V1 |
| Grues de chantier | — | — | — | — | — | — | **Aucune sur la carte** (seulement les 5 grues du port ; le chantier de la première version a été abandonné) | À ajouter seulement si le créateur le veut | — |

### Mobilier de rue (positions dans `Mobilier_VilleNeuve.csv`)

| Élément | Fonction | Qui s'en sert | Ce qu'on vole ou ce que ça donne | Surveillance | Chaleur et piste | Niveau requis | Ce qui existe déjà | Système à créer | Priorité |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Corbeilles (1 020) | Cacher son sac (E 2 s), le reprendre plus tard | B ; P fouille si elle a vu | On ne porte plus le sac : plus « recherché » à cause de lui ; **9 min au plus** (réponse du créateur à la Q7 de T06s, 06/11 au soir), puis les éboueurs vident la corbeille et remettent le sac à la police (scellés) ; celui qui l'a caché, et lui seul, reçoit des textos du guetteur (en cachant, 2 min avant les éboueurs, à leur passage : fiche T06s, S4) | 0 | Aucun si personne ne voit ; vu par un policier : la cachette va sur la piste | — | `CORBEILLE` ; sac au sol de T06a | CACHER | J1_TEST (après T06a) |
| Conteneurs à ordures (250) | Se cacher dedans (E 1 s) | B ; P ouvre le couvercle | Invisible si personne ne l'a vu entrer | 0 | — | — | `CONTENEUR` | CACHER (soi-même) | V1 |
| Bancs (255) | S'asseoir : sans sac ni arme sortie, on est repéré moins vite (× 0,7) | B ; C | — | 0 | — | — | `BANC` | Petite règle de repérage | V1 |
| Lampadaires (1 302 simples, 30 doubles) | Cassent en voiture ; la nuit (si l'heure de TM3 est gardée), un lampadaire cassé fait une zone sombre où l'IA voit moins loin | Tous | — | 0 | `DEGRADATION` (si cassé au tir) | — | `LAMPADAIRE`, `halos.csv`, heure de `HotPointCiel` | Casse (TM3e) ; nuit plus tard | J1_TEST ; PLUS_TARD (nuit) |
| Feux (81) | Certains portent une caméra de carrefour ; casser le feu coupe sa caméra | P (piste) ; B | — | 2 : caméra | `CAMERA_CARREFOUR` ; `DEGRADATION` | — | `FEU` ; ligne `CAMERA_CARREFOUR` prévue (T04b) | GUET | V1 |
| Panneaux (180 : STOP, 50, danger) | Cassent en voiture, ralentissent un peu | Tous | — | 0 | — | — | `PANNEAU_*` | Casse (TM3e) | J1_TEST |
| Bornes à incendie (361) | Arrachée en voiture : jet d'eau de 30 s qui coupe la vue | B | Un rideau d'eau | 0 | `DEGRADATION` | — | `BORNE` | OBSTACLE (vue) | V1 |
| Potelets (1 972) | Solides dans les rues piétonnes et devant les halls (la voiture ne passe pas, à pied oui) ; cassables ailleurs | B ; P | — | 0 | — | — | `POTELET` | Colonne « solide » | J1_TEST |
| Blocs de béton (146) | Couvert contre les balles ; la police s'en sert pour fermer une rue (V1) | B ; P | — | 0 | — | — | `BLOC` | Rien | J1_TEST |
| Barrières Vauban (4) et barrières de quai (3 201) | Vauban : la police les déplace pour fermer une rue (le « barrage » du §6) ; quai : on ne tombe pas à l'eau | P | — | 0 | — | — | `BARRIERE_VAUBAN`, `BARRIERE` | Outil « barrage » | V1 |
| Abri couvert (18) | Des civils attendent : cibles et témoins ; l'abri sert de couvert | C ; B | Les objets des civils | 1 | `TEMOIN` | — | `ABRIBUS` | VOL_CIVIL | V1 |
| Terrasses de café (75) | Voler un téléphone ou un sac posé sur une table ; beaucoup de regards | B ; C | 10 à 40 pièces | 1 : beaucoup de témoins | `VOL_CIVIL_DISCRET` ; `TEMOIN` | 1 | `TERRASSE` | VOL_CIVIL (objet posé) | V1 |
| Jardinières (51) | Couvert bas ; cassent en voiture | Tous | — | 0 | — | — | `JARDINIERE` | Casse (TM3e) | J1_TEST |
| Plaques d'égout | Descendre dans l'égout pour fuir à pied | B | — | 0 | — | — | `details.csv` (décor plat) | Égouts | Plus tard |

### Véhicules

| Élément | Fonction | Qui s'en sert | Ce qu'on vole ou ce que ça donne | Surveillance | Chaleur et piste | Niveau requis | Ce qui existe déjà | Système à créer | Priorité |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Voitures garées (3 569 : citadines, berlines, breaks) | Voler (E 2 s : alarme, recherché) ; changer de voiture ; couvert | B ; P | Une voiture ; +1/3 de barre d'oubli | 1 : alarme antivol | `VOL_VOITURE` ; `ALARME_VOITURE` | — | Boîtes solides (`voitures.py` ; liste dans `Saved/`, hors Git) ; le vol existe sur `L_Ville` (T02c) | Une vraie voiture remplace la boîte quand un joueur approche (60 m, 30 au plus sur le serveur) | J1_TEST |
| Sportives et muscles (carrosseries des bandits) | Plus désirables, mais traceur GPS | B | — | 1 | `TRACEUR_VOITURE` | — | Carrosseries (autre session) | Traceur | V1 |
| Scooters garés (145) | Décor statique pour l'ambiance urbaine ; aucune interaction ni conduite en V1 | — | — | 0 | — | — | `SCOOTER` (`Objets3D.csv`) | Aucune fonction en V1 ; conduite deux-roues dans une tâche future distincte | V1 : décor statique |
| Voitures de police | Police : percuter, sirène, coffre pour se réarmer ; un bandit qui la vole commet une violence (§5) | P ; B | Munitions (police) | — | `VOL_VOITURE` (violence) | — | Règles §5 et §6 | — | J1_TEST |
| Circulation civile (TM2) | Témoins sur roues ; on ne la vole pas (§16) | C | — | 1 | `TEMOIN` | — | TM2 (à faire) | — | V1 |
| Fourgon blindé (nouveau) | Le braquer (grand coup, §4) | B ; P l'escorte | Sacs de billets | 4 | `ALARME_GRAND_COUP` ; `ALARME_LIEU`, `TRACEUR_SAC` | 7 | Rien | Voiture sur un trajet fixe | V1 |
| Épaves (moteur cassé) | Obstacle et couvert pendant 3 min | Tous | — | — | — | — | Règle §6 (T02h) | — | J1_TEST |

### Civils (TM2 : ils marchent, tout ce qu'ils portent se vole)

Règles communes (décision 7, « comme un vrai criminel ») : tous sont **témoins** (`TEMOIN`) ; on peut les **voler**, les **menacer arme au poing** pour qu'ils donnent ce qu'ils portent, les **frapper** ou les **tuer** (sans sang) ; **un vol remarqué** (à l'arraché, ou en douce mais vu par un témoin) fait réagir le volé, qui parfois frappe le voleur ou sort une arme et tire (fréquences : TM2) ; en douce, de dos et sans témoin, rien n'est remarqué (07/11). **Vol discret** : E 3 s, de dos : remarqué seulement s'il y a un témoin, chaleur `VOL_CIVIL_DISCRET` 2 ; **vol à l'arraché** : Maj + E 1 s : il crie, s'enfuit et appelle, et les civils à moins de 20 m deviennent témoins aussi (`VOL_CIVIL_ARRACHE` 5). Tout vol remarqué rend « recherché » (décision 6). Un petit objet prend un **emplacement du sac** (GD §4, 07/11).

| Élément | Fonction | Qui s'en sert | Ce qu'on vole ou ce que ça donne | Surveillance | Chaleur et piste | Niveau requis | Ce qui existe déjà | Système à créer | Priorité |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Homme ou femme d'affaires | Voler la mallette ou le portefeuille | B | la **mallette**, objet de valeur (1 emplacement, pas de l'argent ; 80 à 200 $ comme fourchette initiale à confirmer par BL1, 140 dans la ligne d'exemple ; T06s, 07/11) ; parfois un **badge** (porte de service de la banque internationale) | 1 | `VOL_CIVIL_DISCRET` ou `_ARRACHE` ; `TEMOIN` | 1 | `civil_4`, `civil_5` dessinés ; objets portés faits à part (TM2) | VOL_CIVIL ; `Data/PNJ/Civils.csv` | V1 |
| Touriste en polo | Voler l'appareil photo, le sac à dos | B | 30 à 80 pièces | 1 | idem | 1 | `civil_1` | idem | V1 |
| Passant au cabas ou au sac à main | Voler le sac | B | 20 à 80 pièces | 1 | idem | 1 | Objets « cabas », « sac à main » (TM2) ; civil à dessiner | idem | V1 |
| Jeune en survêtement | Voler le téléphone, la sacoche | B | 20 à 50 pièces | 1 | idem | 1 | `civil_2` | idem | V1 |
| Ouvrier en gilet jaune | Voler la sacoche à outils | B | Un pied-de-biche : forcer 25 % plus vite pendant 10 min (équipement, §4) | 1 | idem | 2 | `civil_3` | Équipement « outil » | V1 |
| Sans-abri | Rien à voler ; témoin | C | — | 1 | `TEMOIN` | — | `civil_6` | — | V1 |
| Le milliardaire (sur le yacht) | Voler sa montre en or, gardée de près | B | 400 pièces | 5 | `VOL_CIVIL_DISCRET` ou `_ARRACHE` ; `VU_VIGILE` | 8 | — | Avec le yacht | Avec le yacht |
| Vigiles (nouveaux, `CIVIL_15`) | **Gardes de sécurité armés** (décision 2) : voient, donnent l'alerte et défendent le lieu (parfois ils tirent) ; ne menottent pas ; aucune place de police. S'en prendre à eux est une violence | Personne (ils gardent) | — | — | `VU_VIGILE` | — | — | GUET | Avec chaque grand coup |

## 3. Le yacht du milliardaire (l'exemple du créateur)

**L'idée** : un milliardaire inventé amarre son yacht au port en fin de journée ; dans le coffre du salon, **12 lingots d'or** en 3 caisses. C'est le coup le plus surveillé de la ville après la banque internationale.

**Où.** Un des 6 yachts au mouillage, celui qui est déjà tout près de la côte (−808 ; −90, à environ 75 m), vient s'amarrer à un **ponton neuf, le long de la jetée du phare**, à l'embouchure du fleuve, au bout de la corniche. On y va **à pied** par la jetée. Distances : banque 325 m, `PLANQUE_5` 685 m (déplacée le 06/11 au soir, demande du créateur via la session banque), `PLANQUE_1` 602 m, banque internationale 655 m, commissariat 729 m, `EXTRACTION_PLAGE` 813 m, `EXTRACTION_PORT` 932 m.

**Quand.** Le yacht est à quai **12 minutes toutes les 40 minutes** (question 4) : une corne de brume l'annonce à tous, et la police reçoit un appel radio (« Le yacht du milliardaire est au ponton du phare »). Les policiers humains savent donc où être : le coup se prépare des deux côtés. Le reste du temps, il est au mouillage, gardes à bord, on ne l'atteint pas.

**La surveillance (niveau 5).**
- **4 vigiles** (gardes de sécurité armés, décision 2 ; aucune place de police) : un à la guérite au pied de la jetée, un sur la passerelle, un sur le pont arrière, un dans le salon. Ils défendent le yacht (ils peuvent tirer) et voient comme un policier IA (cône de 90°, 40 m, jauge de 1 à 3 s : `Police.csv`). Le ponton et le yacht sont une **zone privée** : un bandit vu dedans fait monter leur jauge ; pleine, l'alarme part (`VU_VIGILE`, puis `ALARME_LIEU`). Un policier y entre librement.
- **1 guetteur au balcon du phare**, aux jumelles : il voit jusqu'à 80 m, mais sa jauge met 3 s.
- **3 caméras** (pied de la jetée, passerelle, salon) : `CAMERA_LIEU`, la tenue du bandit est notée.
- **L'alarme du coffre** : forcer le coffre la déclenche tout de suite.
- **1 policier IA en faction** au pied de la jetée quand le yacht est à quai, **s'il reste une place de police libre** (§3) ; sinon, ce sont les policiers humains qui gardent. **Retiré** (décision 2 tranchée le 07/11 : vigiles seuls aux lieux privés) : le yacht à quai est gardé par ses 4 vigiles ; la police vient à l'alarme.
- **Le milliardaire** se promène sur le pont : un civil, sa montre en or se vole (400 pièces), sous l'œil des vigiles.

**Trois façons d'entrer.**
1. **Discrète** : passer hors du regard des vigiles, couper les caméras au **coffret électrique** du pied du phare (E 6 s, `SABOTAGE` : 120 s sans caméras, aucune alarme si personne ne voit), crocheter le coffre (E 15 s).
2. **Diversion** : une alarme de voiture volée ou une borne à incendie arrachée à moins de 40 m de la guérite attire le vigile de la guérite pendant 20 s.
3. **En force** : courir jusqu'au salon et forcer le coffre (Maj + E 6 s) : alarme immédiate, tout le monde arrive.

**Les lingots (charge lourde, brique PORTER).**
- Une caisse = 4 lingots, **50 kg**, valeur **1 500 pièces** (les 3 caisses : 4 500, entre la banque et la banque internationale, comme le veut §4).
- Celui qui porte une caisse : **à deux mains**, ni course, ni saut, ni arme ; il marche à **70 %** (350 cm/s × 0,7 ≈ 2,5 m/s : `Joueur.csv`). E pour la poser.
- **Une voiture** : E 2 s à l'arrière pour ranger une caisse dans le coffre ; 2 caisses par voiture, 3 dans un fourgon. La charge **ne change pas la conduite** (une seule conduite, §6).
- **Plusieurs bandits** : chacun prend une caisse, un seul aller. Seul, il faut 3 allers-retours.
- Chaque caisse a une **balise** (`TRACEUR_SAC` : un point de 30 m toutes les 30 s hors planque ; elle se tait dans le tunnel).
- Porteur plaqué ou mis à terre : la caisse tombe (comme le sac, §4) ; n'importe quel bandit la reprend (E 2 s) ; un policier la **saisit** (T08a ; « Butin récupéré » au profil, prime en V1). Voiture saisie (§10) : les caisses du coffre sont saisies. **Mise à l'abri** : 10 s en planque ou au point d'extraction (§10), comme tout butin.

**Le choix qui fait le coup.** Le dessus de la jetée est un **quai étroit, une seule voie** : une voiture peut venir jusqu'au pied du ponton (charger vite), mais si la police ferme la racine de la jetée, c'est un piège. Sinon, on porte les caisses à pied jusqu'au bout de la corniche (environ 150 m, une minute par caisse) où l'on a garé la voiture, avec trois sorties (corniche, pont de l'embouchure, centre).

**La chaleur (le plus on prend, le plus ça chauffe).** Les lingots ne comptent pas dans `BUTIN_PAR_100_PIECES` (sinon une seule caisse ferait 45 points) : chaque caisse sortie du yacht donne `CAISSE_LINGOTS` 15.

| Façon | Points | Palier |
| --- | --- | --- |
| Discrète, jamais vue, 1 caisse | `CAMBRIOLAGE_DISCRET` 5 + 15 = 20 | 1 |
| Discrète, jamais vue, 3 caisses | 5 + 45 = 50 | 2 |
| En force, 1 caisse | `CAMBRIOLAGE` 15 + `ALARME_GRAND_COUP` 20 + 15 = 50 | 2 |
| En force, 3 caisses | 15 + 20 + 45 = 80 | 4 |

**La réponse de la police.** L'alarme est un signalement `ALARME_LIEU` (0 s, 30 m), traité par le central selon le palier (§5) ; les policiers IA arrivent selon le palier (2 / 4 / 6 / 8, un toutes les 3 s, à 60-150 m : `Police.csv`) ; les policiers humains reçoivent l'appel radio. Tant que le bandit ne commet pas de violence (tirer, braquer, frapper ou tuer quelqu'un : GD §5), il est « à interpeller » : plaqué, pas visé ; une fois une violence signalée, la police IA tire.

**Niveau requis** : bandit niveau 8 (version 1). Pendant les tests J1/J2, un compte de développement peut ignorer ce prérequis ; la règle V1 reste le niveau bandit 8. **Retour** : le coffre se remplit à la visite suivante (40 min).

**Ce que la carte doit ajouter.** *(06/11, session carte : points 1 à 5 et 7 posés sur la carte et contrôlés par `Tools/ville_neuve/verifier_yacht.py` (18 tirs VERT) ; positions dans `Data/VilleNeuve/Reperes_VilleNeuve.csv` (`YACHT_QUAI`, `YACHT_MOUILLAGE`, `PONTON_YACHT`, `PASSERELLE_YACHT`, `GUERITE_JETEE`, `CAMERA_*`, `COFFRET_PHARE`, `GUETTEUR_PHARE`, `AIRE_CHARGEMENT_YACHT`) et `Marine_VilleNeuve.csv` ; reste le point 6 : l'intérieur du yacht (porte, salon, coffre) et son déplacement à quai / au mouillage, avec l'environnement de validation J1/J2 en gris)*
1. Un **ponton** de 60 × 8 m le long du flanc ouest de la jetée, à mi-longueur, avec bittes d'amarrage.
2. Une **passerelle** de 6 m du ponton au yacht : la seule entrée.
3. Le **dessus de la jetée praticable** (quai de 6 m, de la racine au ponton). Ce n'est pas une route du plan : aucune impasse n'est ajoutée au plan des routes (règle 1 de TM3).
4. Une **guérite** et des barrières Vauban à la racine de la jetée ; une **aire de chargement** de 4 places au bout de la corniche.
5. **3 caméras** sur mât ; le **coffret électrique** au pied du phare ; une **échelle** et un **balcon** au phare (poste du guetteur).
6. Le yacht déplacé de son mouillage au ponton, avec un **intérieur simple** : une porte, un salon, le coffre (le modèle BlendSwap n'a pas d'intérieur pensé pour le jeu : à vérifier).
7. Les positions dans un fichier de `Data/VilleNeuve/` : aujourd'hui `marine.csv` est fabriqué dans `Saved/` (hors Git) ; proposé : `Marine_VilleNeuve.csv`, avec une ligne `YACHT_QUAI`.

**Les 5 autres yachts, au mouillage.** Ils ont aussi une fonction : (1) le décor annonce le coup (on voit le yacht du milliardaire quitter le groupe et venir au port) ; (2) plus tard, un **coffre de bord** chacun (300 à 800 pièces, une caméra, une alarme, aucun garde), atteint en vedette ; (3) le plus au large (−1 021 ; −181) devient un **point d'extraction par la mer** quand les vedettes existeront (question 5).

**Coût** : 5 vigiles et au plus 1 policier IA, créés seulement quand le yacht est à quai **et** qu'un joueur est à moins de 250 m.

## 4. Huit autres grands coups (avec ce qui est déjà sur la carte)

**Le porte-conteneurs** (port, cargo à quai près de `EXTRACTION_PORT`, à 87 m)
- Voler le **manifeste** au bureau du port (`ENTREPOT_2`, crocheter 6 s) : la carte du bandit marque le conteneur de valeur parmi les 361.
- L'ouvrir à la disqueuse (E 12 s) ou au pied-de-biche (Maj + E 4 s, alarme) ; dedans, 2 à 4 cartons d'électronique (25 kg, 400 pièces chacun, marche à 85 %).
- Surveillance 4 : 2 gardiens du port, caméras sur 2 grues ; la grue sert de poste de guet au complice.
- Le piège : l'extraction du port est à 87 m, mais c'est le premier endroit où la police cherche.
- Niveau 6 ; V1. À ajouter : positions des conteneurs dans un CSV, passerelle du cargo, bureau du port.

**Le fourgon blindé** (la recette de la ville)
- Un fourgon roule sur un **trajet fixe** (hypermarché, station-service, banque, banque internationale), avec un arrêt de 45 s à chaque étape ; même technique que les « voitures de police sur rails » du §16.
- L'immobiliser en le percutant jusqu'au **moteur cassé** (la règle primordiale, le serveur décide ; ses points de vie sont plus hauts) ou le cueillir à l'arrêt.
- Porte arrière : crocheter 20 s ou forcer 8 s (alarme) ; 4 sacs de billets (10 kg, 600 pièces, traceur).
- 2 convoyeurs : ils s'enfuient et appellent tout de suite ; parfois l'un d'eux sort une arme et tire (décision 7) ; les blesser ou les tuer est une violence. Un policier humain peut l'escorter.
- Niveau 7 ; V1. À ajouter : le fourgon (une carrosserie) et ses aires d'arrêt ; le trajet suit `Graphe_VilleNeuve.json`.

**La banque internationale** (tour de 112 m sur l'île, `BANQUE_INTERNATIONALE_1`)
- Le plus gros coup de la ville (§4) : 8 points de fouille (4 / 15 s), stock refait en 20 min.
- Hall gardé : 2 vigiles, 4 caméras. La **porte de service** s'ouvre sans alarme avec un **badge** volé à un homme ou une femme d'affaires de l'île.
- Butin 6 000 à 9 000 pièces, sac à traceur ; la chaleur part au plafond.
- Sortie : 6 ponts de l'île (goulots, barrages de police en V1) ou à pied par le quai bas.
- Niveau 10 ; V1. À ajouter : porte de service, hall, accès au quai bas.

**La bijouterie, casse-vitrine** (`BIJOUTERIE_1` au centre, `_2` sur l'île)
- La vitrine donne sur la rue : la casser (Maj + E 3 s, alarme) et vider 4 présentoirs, ou crocheter la porte (10 s, pas d'alarme tant que personne ne voit).
- Bijoux légers (rien à porter à deux mains), 800 à 1 500 pièces, mais **sac à traceur**.
- Surveillance 3 : 1 vigile armé à l'entrée (décision 2 ; il défend la boutique, donne l'alerte, ne menotte pas), caméra (la tenue est notée), alarme immédiate.
- Le coup éclair idéal : 30 s sur place, la voiture qui attend devant.
- Niveau 4 ; V1. À ajouter : vitrine sur la rue et présentoirs.

**La voiture d'exposition** (concession, zone commerciale)
- Une sportive (une carrosserie des bandits) trône dans le hall vitré.
- Voler les clés au bureau (crocheter 6 s), puis sortir **à travers la baie vitrée** (elle casse comme le mobilier) : `ALARME_LIEU` et `VOL_VOITURE`.
- La sportive a un **traceur GPS** (`TRACEUR_VOITURE`, toutes les 20 s) : le couper au garage de la zone d'activités (E 10 s) ou passer par le tunnel (muet).
- Garée 10 s en planque : 2 000 pièces de butin (la voiture disparaît).
- Niveau 5 ; V1. À ajouter : la concession (absente de la dernière construction), la baie cassable, le bureau.

**Le relais radio** (pylône de la colline des villas, à côté du château d'eau)
- Un coup de **préparation** : grimper (échelle, 20 s) et saboter (E 8 s).
- Pendant **60 s**, dans toute la ville, les signalements arrivent 15 s plus tard et 1,5 fois moins précis ; une fois toutes les 20 min.
- Au bout de 30 s, le central voit « panne du relais » : un policier humain peut monter le réparer (E 10 s). La police a donc une vraie mission.
- `SABOTAGE` (10 points) ; le château d'eau voisin sert de poste de guet.
- Niveau 6 ; V1. À ajouter : échelle, coffret au pied du pylône.

**La salle des scellés** (commissariat, `COMMISSARIAT_1`)
- Tout le butin saisi aux bandits arrêtés depuis le début de la partie y est rangé, sans plafond (Q2 B de T06s, choix du créateur du 06/11 au soir) : le seul moyen de **reprendre ce que la police a saisi** (§8).
- Porte arrière : crocheter 15 s ; aucun forçage possible (porte blindée).
- Surveillance 5 : 3 caméras, et les policiers humains réapparaissent ici, à quelques mètres.
- L'alarme alerte tout le commissariat ; va avec le sauvetage d'un allié (§9).
- Niveau 9 ; plus tard (il faut l'intérieur du commissariat, §2).

**La villa du collectionneur** (colline des villas, `MAISON_5`)
- Un **tableau de maître inventé** au salon : charge à deux mains (8 kg, marche à 90 %, pas d'arme), 1 500 pièces ; un coffre dans la chambre (300 à 600 pièces).
- Surveillance 3 : un gardien (vigile), 2 caméras, alarme.
- Chaleur : discret, 5 + 45 = 50 (palier 2) ; forcé, 15 + 45 = 60 (palier 3) ; le tableau a une balise (`TRACEUR_SAC`).
- Fuite par les lacets ; `PLANQUE_6` est à 244 m : tentante, mais c'est là que la police cherchera d'abord.
- Niveau 5 ; V1. À ajouter : salon et chambre (intérieur simple).

## 5. Le fichier qui règle tout : `Data/VilleNeuve/Fonctions.csv` (proposé)

Une ligne par **sorte** d'élément (pas par objet : les positions restent dans les tableaux de la carte). Une fois les 9 briques codées, ajouter ou régler un élément ne demande **que ce fichier**, sans toucher au code. Les nombres sont des hypothèses.

| Colonne | Ce qu'elle dit | Exemple |
| --- | --- | --- |
| `Name` | Nom unique de la ligne | `YACHT_COFFRE` |
| `type` | Le type dans son tableau d'origine | `CORBEILLE`, `BANQUE`, `YACHT_QUAI` |
| `source` | Où trouver les positions : `LIEU` (`Lieux_VilleNeuve.csv`), `MOBILIER` (`Mobilier_VilleNeuve.csv`), `OBJET3D` (`Objets3D.csv` et `Marine_VilleNeuve.csv`), `CIVIL` (`Civils.csv`), `REPERE` (`Reperes_VilleNeuve.csv`, à créer : station, grues, conteneurs, phare…) | `MOBILIER` |
| `fonction` | La ou les briques (section 1) | `FOUILLE+PORTER` |
| `invite` | Le texte de la touche (« E — … ») | `Cacher le sac` |
| `qui` | `BANDIT`, `POLICE` ou `TOUS` | `BANDIT` |
| `temps_s` / `temps_force_s` | E maintenu (discret) / Maj + E maintenu (forcé) ; vide = impossible | `15` / `6` |
| `butin`, `butin_min`, `butin_max` | Ce qu'on obtient et combien | `CAISSE_LINGOTS`, `3`, `3` |
| `valeur_pieces` | Valeur d'une unité (vide pour les pièces) | `1500` |
| `poids_kg`, `vitesse_porteur_pct` | Poids d'une unité (0 ou vide : va dans le sac) ; vitesse de marche du porteur | `50`, `70` |
| `surveillance`, `gardes`, `cameras` | Niveau de 0 à 5 ; nombre de vigiles et de caméras | `5`, `4`, `3` |
| `alarme_s` | Délai entre le forçage (ou le moment où l'on est vu) et l'alarme ; vide = pas d'alarme | `0` |
| `chaleur_acte`, `chaleur_acte_discret` | Acte de `ChaleurActes.csv` si forcé / si discret | `CAMBRIOLAGE`, `CAMBRIOLAGE_DISCRET` |
| `chaleur_butin` | Acte compté pour le butin emporté | `CAISSE_LINGOTS` |
| `signalement` | Ligne de `Signalements.csv` créée par l'alarme ; la balise n'a plus de colonne (07/11) : sa période vient de `Signalements.csv` (`TRACEUR_SAC`, 30 s, session piste) et « balisé » du type d'objet de `Sac.csv` | `ALARME_LIEU` |
| `niveau` | Niveau bandit requis (0 = aucun ; contournement réservé aux comptes de développement en J1/J2) | `8` |
| `duree_s` | Durée de l'effet (cachette, jet d'eau, sabotage) | `180` |
| `respawn_s` | Temps avant que l'élément serve de nouveau | `2400` |
| `rayon_actif_m` | Le serveur ne s'en occupe que si un joueur est plus près | `250` |
| `priorite` | `J1_TEST`, `J2_TEST`, `V1`, `PLUS_TARD` | `V1` |

Cinq lignes d'exemple (vérifiées : 27 colonnes chacune ; `traceur_s` retirée le 07/11) :

```csv
Name,type,source,fonction,invite,qui,temps_s,temps_force_s,butin,butin_min,butin_max,valeur_pieces,poids_kg,vitesse_porteur_pct,surveillance,gardes,cameras,alarme_s,chaleur_acte,chaleur_acte_discret,chaleur_butin,signalement,niveau,duree_s,respawn_s,rayon_actif_m,priorite
YACHT_COFFRE,YACHT_QUAI,OBJET3D,FOUILLE+PORTER,Ouvrir le coffre du salon,BANDIT,15,6,CAISSE_LINGOTS,3,3,1500,50,70,5,4,3,0,CAMBRIOLAGE+ALARME_GRAND_COUP,CAMBRIOLAGE_DISCRET,CAISSE_LINGOTS,ALARME_LIEU,8,,2400,250,J2_TEST
CORBEILLE_CACHE,CORBEILLE,MOBILIER,CACHER,Cacher le sac,BANDIT,2,,RIEN,,,,,,0,0,0,,,,,,0,540,0,60,J2_TEST
CIVIL_MALLETTE,HOMME_AFFAIRES,CIVIL,VOL_CIVIL,Voler la mallette,BANDIT,3,1,MALLETTE,1,1,140,3,100,1,0,0,0,VOL_CIVIL_ARRACHE,VOL_CIVIL_DISCRET,BUTIN_PAR_100_PIECES,TEMOIN,1,,600,150,V1
BORNE_JET_D_EAU,BORNE,MOBILIER,OBSTACLE,,TOUS,,,RIEN,,,,,,0,0,0,,DEGRADATION,,,,0,30,180,150,V1
CONTENEUR_MARQUE,CONTENEUR_MARITIME,REPERE,FOUILLE+PORTER,Ouvrir le conteneur,BANDIT,12,4,CARTONS,2,4,400,25,85,3,2,2,0,CAMBRIOLAGE,CAMBRIOLAGE_DISCRET,BUTIN_PAR_100_PIECES,ALARME_LIEU,6,,1800,200,V1
```

Lignes à ajouter dans les tableaux qui existent : `ChaleurActes.csv` (les 6 actes proposés, section 1), `Signalements.csv` de T04b (`CAMERA_LIEU`, `VU_VIGILE`), `Butin.csv` (bijouterie, banque, banque internationale, entrepôt, hypermarché, yacht). À fabriquer par les scripts de la carte : `Marine_VilleNeuve.csv` et `Reperes_VilleNeuve.csv` (positions des bateaux, de la station, du restaurant, des grues, des conteneurs, du phare, du pylône, du château d'eau, des city stades), car aujourd'hui elles ne sortent pas de Blender ; les voitures garées (`voitures.csv`) aussi, de `Saved/` vers `Data/VilleNeuve/`.

## 6. Ce qui reste dehors, et les questions

### Ce qui reste dehors (§6 et §13)

- ~~Blesser un civil, un vigile, un sauveteur ; civil menacé avec une arme~~ : **sorti de cette liste le 06/11 au soir** (décision 7, `GAME_DESIGN.md` §6) : tout civil ou PNJ se vole, se menace arme au poing, se frappe ou se tue, sans sang. Prise d'otage : **décidé, aucune**, ni bouclier humain (GD §4 et §6).
- **Explosifs** pour ouvrir un coffre ou un fourgon : non (la question « charge de démolition » du §16 reste ouverte) ; on perce, on crochète, on force. Les pompes de la station n'explosent pas.
- **Drogue, trafic** : rien, nulle part. La cité a les mêmes coups que les autres quartiers (ses supérettes), ni plus ni moins : aucun quartier n'est lié à un crime.
- **Église** : aucun vol, aucune cachette dedans (sujet religieux) ; elle ne fait que sonner.
- **Sans-abri** : rien à voler sur lui (l'humour vient des situations, pas des plus pauvres). Une ligne du CSV suffit si le créateur veut l'inverse.
- **Noms et marques réels** : yacht sans nom réel, milliardaire inventé, concession sans marque, enseignes inventées, tableau inventé .
- **Pas de sang**, pas d'animal (pas de chien de garde).
- **Voler une voiture de la circulation** : version 1 (§16), pas avant.
- **Plus tard** (physique ou coût trop lourds) : grue qui soulève un conteneur, égouts, toits accessibles partout, nage, bateaux pilotables.

### Questions au créateur (une réponse courte suffit) — répondues le 06/11 (section « Décisions du créateur », en haut)

1. On écrit ces règles dans `GAME_DESIGN.md` (§4 : petits coups et grands coups ; §5 : nouveaux actes et signalements ; §6 : les objets de la ville) ? **oui / non**
2. Les gardes : **A** on ne peut pas les blesser, on les évite ou on les distrait (proposé) ; **B** ce sont des policiers IA postés, pris sur les places de police libres ; **C** on peut les mettre à terre (c'est une violence : la police tire ensuite).
3. Le yacht est intégré à J2_TEST sur la carte grise de validation après T06a et T08a ; il fait partie de la V1 complète.
4. Le yacht est à quai : **A** tout le temps ; **B** par moments, 12 min toutes les 40 min, annoncé à tous (proposé).
5. Fuir par la mer (vedettes pilotables, une deuxième conduite toute simple) : **version 1 / plus tard / jamais**
6. Un petit vol sur un civil (poche, 200 pièces au plus) ne rend pas « recherché » tant que personne ne l'a vu ? **oui** (proposé) / **non** (tout vol rend recherché, comme le sac) — **règle du 07/11** : seul un vol remarqué rend recherché ; un petit objet prend un emplacement du sac (GD §4 et §6)
