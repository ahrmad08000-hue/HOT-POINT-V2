# Idées et notes du créateur du 15/11 : pour le QG

> Écrit par la session chef le 15/11/2026 à 16 h 00, après l'essai du créateur (`Tools\Jouer.bat`, paliers d4f25efe2 et 911892598) et sa lecture de la maquette du salon. Le créateur a dit : « normalement ce que je dis est noté par le QG » et « tout ce que je dis, ce sont des suggestions et une méthode […] faire un bilan général afin de comprendre vraiment le système et le guider le plus possible vers quelque chose qui ressemble à ce que je veux créer ». Cette page recopie ses mots, donne l'avis du chef sur chaque idée (sa règle du 13/11 : verdict, pourquoi, meilleure solution), et dit ce qui contredit `GAME_DESIGN.md`. **Rien de ce qui est règle de jeu n'est codé avant que le QG l'ait écrit.**

## 1. Ses notes

| Sujet | Note | Ses mots |
| --- | --- | --- |
| Maquette du salon (12 écrans, style du 15/11) | **20/20** | « La maquette (20/20) » |
| Victoire par compteur (argent extrait contre argent saisi + 500 $ par arrestation, +20 % d'expérience au camp gagnant) | **acceptée** | « J'accepte le point 2 que tu as proposé » |
| Essai du jeu (lecture du chef : note d'ensemble, à confirmer par lui) | **19/20** | « note 19/20 » |
| Pistolet (visée par la hausse et le guidon, recul) | **19,5/20** | « la note du pistolet 19.5/20 » |
| Fusil, « la grosse arme principale » | **14/20** | « le viseur doit seulement avoir un point rouge dans le viseur, pas dans l'écran ; elle n'est pas stable » |

## 2. Ce qui part tout de suite à la session Joueur (réglages, pas des règles nouvelles)

1. **Fusil : un seul point rouge, dans le viseur.** Aujourd'hui on voit deux choses : l'anneau du viseur du pack sur sa vitre et notre point rouge dessiné sur l'écran. Il veut un seul point rouge, sur la vitre du viseur, et rien sur l'écran. Avis du chef : il a raison, c'est ce que font les vrais points rouges (un point fin sur la lentille, pas de dessin d'écran).
2. **Fusil : pas stable.** L'arme bouge trop en visée. À stabiliser : au repos le point ne doit pas bouger, en marche très peu.
3. **Tir et saut** (précision de sa règle du 14/11). Ses mots : « le joueur doit pouvoir tirer et recharger lors d'un saut normal, mais lors du double saut il ne peut pas tirer au moment même où le double saut se fait, mais il peut tirer dès que le double saut est fini, même s'il est en l'air ». Donc : saut simple = tir et recharge permis ; double saut = tir bloqué seulement pendant l'impulsion, permis ensuite, encore en l'air. Avis du chef : bonne règle, plus généreuse et plus lisible que « interdit pendant tout le double saut ».

## 3. Ses idées de règles, avec l'avis du chef

### 3.1 Quatre vies par joueur, voleur comme policier
Ses mots : « les voleurs possèdent 4 vies, pareil pour les policiers […] si un joueur a été tué définitivement avec ses 4 vies, soit il retourne au menu, soit il regarde son équipe ».
- **Avis : bonne idée.** La mort compte enfin ; c'est ce qui fait la tension des jeux d'extraction. Repères : *Call of Duty: Warzone* (Résurgence), *The Finals* (jetons de retour), *Apex Legends*.
- **Contredit aujourd'hui** : §8 « Il n'y a pas de vies » ; §6 « Policier […] sans limite de réapparitions : la police ne perd jamais un joueur ».
- **Deux risques** : un joueur éliminé à la 10e minute attend 30 minutes ; et si les policiers sont éliminés, les voleurs n'ont plus personne en face.
- **Meilleure version proposée** : 4 vies pour tous ; un policier éliminé est remplacé par un **policier IA** (la règle existe déjà : les places de police sans joueur sont tenues par l'IA) ; l'éliminé peut regarder son équipe ou **repartir tout de suite dans une autre partie** sans pénalité, en gardant ce qu'il a gagné.
- **À trancher** : une **arrestation** coûte-t-elle une vie ? Proposition : oui, comme une mort ; la différence est pour le policier (prime s'il arrête, malus s'il tue).

### 3.2 Où l'on réapparaît
Ses mots : « si un policier est mort il utilise sa vie et apparaît au poste de police, et si un voleur est mort, s'il utilise sa vie, il apparaît dans un point aléatoire de la carte ».
- **Avis : bon, et déjà presque écrit** (§6 : commissariat ; §9 : planque tirée au hasard, sans policier à moins de 50 m). À garder : jamais à côté d'un policier ni de l'endroit où l'on vient de mourir.

### 3.3 Sécurité et pièges dans chaque lieu
Ses mots : « chaque lieu qui est cambriolé a des systèmes de sécurité […] divers pièges plus ou moins complexes ; si elle se déclenche, la police reçoit une alerte du lieu exact ».
- **Avis : très bonne idée, c'est le cœur d'un jeu de braquage.** Repères : *Payday 2* (caméras, lasers, alarme silencieuse), *GTA Online* (casino), *Thief Simulator*.
- **Existe déjà** : l'alarme quand on force, le crochetage sans alarme, l'appel radio aux policiers (§3, §4).
- **Proposition** : trois niveaux selon le risque du lieu. Niveau 1 (supérette) : contact de porte, caméra. Niveau 2 (bijouterie) : caméras, vitrines sous alarme, bouton d'alerte du vendeur. Niveau 3 (banque, yacht) : faisceaux, coffre minuté, alarme silencieuse. Chaque piège se **voit**, se **contourne** ou se **coupe** avec un outil ou une compétence (« Coupe-circuit » est déjà dans l'arbre du voleur). Déclenché : alerte à la police avec le **lieu exact**, comme il le demande.

### 3.4 Radar à police, acheté sur le « darkweb », très cher
Ses mots : « les voleurs pourront acheter sur eux, via le darkweb, des radars à police pour scanner la police, connaître leur emplacement, mais elle doit coûter cher pour ne pas que ce soit accessible à tout le monde ».
- **Avis : bonne idée si l'objet reste rare et court.** Repères : le drone de repérage de *Warzone*, le scanner de *GTA*.
- **Risque** : un radar permanent tue le métier du policier (plus de surprise).
- **Proposition** : objet à usage unique du marché noir (l'écran « Marché » de la maquette), niveau 15 au moins, environ 2 500 $ d'argent sale ; il montre les policiers à moins de 150 m pendant 20 secondes sur la mini-carte ; s'en servir est un objet illégal (chaleur).

### 3.5 Éliminé : menu ou spectateur de son camp seulement
Ses mots : « soit il retourne au menu, soit il regarde son équipe, voleur ou policier ; un policier ne peut pas voir l'équipe des voleurs, idem pour l'autre ».
- **Avis : bon, c'est la règle de tous les jeux d'équipe** (*Valorant*, *Counter-Strike*). Déjà écrit en partie (§9 : spectateur de ses alliés). Rien à inventer.

### 3.6 Les plus recherchés, vus avant de lancer, avec une prime plus forte
Ses mots : « avant de lancer, oui, ça serait bien de connaître qui est le plus recherché, avec une prime un peu plus avantagée s'il est arrêté ».
- **Avis : bon, et déjà dans la maquette** (écran de la police « Les plus recherchés », écran du voleur « Ta prime, n°2 des recherchés »). Repères : la prime de *GTA Online*, *Hunt: Showdown*.
- **Précision proposée** : montrer aussi, au début de chaque partie, les recherchés **présents dans cette partie** (sinon la liste ne sert à rien). Prime touchée seulement par une **arrestation**, jamais par une mort.

### 3.7 Tuer un voleur : malus de 5 % ; il faut l'arrêter
Ses mots : « si la police tue un voleur, il y aura un malus de 5 %. Il faut qu'il l'arrête ».
- **Avis : bonne règle, elle donne son identité au camp de la police.** À préciser : 5 % de quoi ? Proposition : −5 % sur l'expérience et la solde de fin de service **par voleur tué**, plafonné à −25 %, et aucune prime sur ce voleur. Remplace le « −100 XP » proposé dans la fiche TL2.

### 3.8 À terre, mort, arrêté
Ses mots : « lorsqu'il le met à terre, chaque personne possède 100 points de vie ; une fois à terre, le point de vie met 2 minutes 30 à tomber à 0. Une fois à 0, le joueur meurt. Mais pendant ces 2 minutes 30, le policier peut le menotter. Une fois menotté, il est considéré comme arrêté. Le menottage prend 8 secondes. »
- **Avis : plus simple et plus clair que la règle actuelle.** Tout le monde connaît l'état « à terre » (*Warzone*, *Apex*). Le policier a deux fins possibles : il **menotte** (8 s, à découvert) et il est récompensé, ou il laisse mourir et il est pénalisé (3.7).
- **Ce que ça change dans `GAME_DESIGN.md`** : menottage **8 s** au lieu de 4 (§8) ; l'arrestation compte **dès les menottes** au lieu d'attendre 2 min 30 (§8, §9) ; les 2 min 30 deviennent le temps d'agonie du joueur à terre, plus le temps d'attente du menotté.
- **Ce qu'on perd et qu'il faut décider** : aujourd'hui un voleur peut **libérer** un menotté pendant 2 min 30 (la police le garde comme appât). Proposition : garder l'esprit autrement : pendant qu'il est à terre, un allié peut le **relever** (5 s) ; le menottage de 8 s est **annulé si le policier est touché**. Une fois menotté, c'est fini.
- **Plaquage** (arrêter sans tirer, §8) : aujourd'hui le voleur plaqué reste 5 s au sol, ce qui ne laisse pas 8 s pour menotter. Proposition : plaqué = 10 s au sol, menottage 8 s partout.

## 4. Bilan : la partie telle qu'il la décrit maintenant

1. **Avant** : le salon (maquette 20/20). On choisit son camp, son équipement, sa voiture ; on voit sa prime et les plus recherchés ; « Lancer la partie ».
2. **Pendant** (40 minutes + 5) : 7 voleurs contre 7 policiers, **4 vies chacun**. Les voleurs cambriolent des lieux protégés par des **sécurités et des pièges** ; un piège déclenché donne le lieu exact à la police. La **chaleur** monte avec chaque délit. Les voleurs riches peuvent acheter un **radar** pour voir la police un court instant.
3. **Le face-à-face** : un joueur touché tombe **à terre** et a 2 min 30. Un allié peut le relever. Un policier peut **menotter** un voleur à terre en 8 s : il est **arrêté**. Sinon il meurt. Mort ou arrêté : une vie en moins ; le policier revient au poste, le voleur à un point au hasard.
4. **La police gagne à arrêter, pas à tuer** : prime plus forte pour les plus recherchés, malus de 5 % par voleur tué.
5. **Éliminé** (4 vies perdues) : menu ou spectateur de son camp.
6. **La fin** : le butin n'est gardé qu'à l'**extraction** ; le camp au plus gros compteur gagne (+20 % d'expérience) ; écran de fin de partie de la maquette.

**Avis d'ensemble du chef** : ces idées vont toutes dans le même sens et rendent le jeu plus lisible : la mort compte (vies), le cambriolage devient un métier (sécurités), la police a une raison d'arrêter plutôt que de tirer (prime et malus). Le seul vrai choix à faire est celui du 3.8 : garder ou non la libération d'un menotté.

## 5. Liste pour le QG (à écrire dans `GAME_DESIGN.md` ou à trancher)

1. Vies : §8 « Il n'y a pas de vies » et §6 « sans limite de réapparitions » à remplacer par 4 vies ; dire si l'arrestation coûte une vie ; policier éliminé remplacé par une IA ?
2. À terre, menottes, arrestation : §8 et §9 à réécrire (8 s, arrestation immédiate, 2 min 30 d'agonie) ; sort de la libération d'un menotté ; durée du plaquage.
3. Malus de 5 % : sur quoi, et plafond.
4. Sécurités et pièges : liste par lieu, outils et compétences qui les coupent.
5. Radar à police : prix, niveau, durée, portée.
6. Recherchés présents dans la partie : affichage au début.
7. Tir et saut : remplacer la règle du 14/11 par celle du 15/11 (bloqué seulement pendant l'impulsion du double saut ; recharge permise au saut simple).
8. Fusil : un seul point rouge, dans le viseur.
9. Maquette : ajouter les **vies** à l'écran de jeu et aux écrans de fin ; les 31 points déjà listés dans `TASKS/TL2-salon-maquette.md` (§5 et §8.12).
10. Rappels du 14/11 toujours à écrire : le jeu doit ressembler à ses images ; endurance stricte ; viser dans le viseur ; vue 3e ou 1re personne ; réglages par son pack de menus. Et du 15/11 : style des menus (`Docs/Style/salon_maquette_1511/style_reference/accueil_style_valide.png`) ; bâtiments au style de ROB RUN, mais chaque bâtiment exploitable.

## 6. Complément du 15/11 à 16 h 41 : vagues de SWAT et de militaires, SWAT jouable, serveurs, nombre de joueurs

Ses mots (dans l’ordre, il se corrige lui-même en cours de message) : « chaque partie lancée dure 40 min […] 7 voleurs, 7 policiers ; si on ne trouve pas de vrais policiers pour lancer une partie, on le remplace par un policier IA, oui. Mais si tous les policiers sont morts au bout de 10 min, on envoie la vague de SWAT, puis si elles sont mortes la vague de militaires, qui sont encore plus puissants. Ça force les voleurs à jouer moins agressif. Un policier a droit de devenir SWAT mais il doit avoir de l’expérience et un titre qui se gagne avec des parties (comme un insigne de SWAT par exemple, qu’il pourra utiliser pour être SWAT, valable pour 3 parties), mais suivre toujours une logique. Si notre serveur 1 est full, d’autres joueurs pourront lancer une partie sur le serveur 2. Ce sera un jeu grand public, il y aura probablement des milliers de parties simultanément. Mais les vagues de SWAT doivent attendre qu’une place se libère et elles sont déployées seulement à 20 min, puis les militaires au bout de 30 min ; donc si au bout de 10 min tous les policiers sont éliminés, ne rien faire du tout car les voleurs ont bien joué. Mais dans une partie les joueurs et les policiers doivent connaître leur nombre de joueurs. Ma logique est-elle meilleure ? Pour chaque décision, se mettre en réflexion pour les prochaines méthodes. »

### 6.1 Les vagues : SWAT à 20:00, militaires à 30:00, sur les places libérées
- **Ce qui est meilleur dans sa seconde version** : une horloge connue de tous (trois actes : police, puis SWAT à 20:00, puis militaires à 30:00) et jamais plus de **7 forces de l’ordre** à la fois (une place = un policier, un SWAT ou un militaire). C’est juste pour les voleurs, lisible, et léger pour le serveur. Repères : les vagues d’assaut de *Payday 2*, les étoiles de *GTA*, la pression du temps de *Hunt: Showdown*.
- **Ce qui cloche : « ne rien faire du tout » si tous les policiers sont éliminés à 10 min.** Méthode de réflexion du chef, à appliquer à chaque règle : (1) que fait un joueur malin pour en abuser ? (2) que vit le joueur éliminé ou perdant ? (3) est-ce que ça sert l’identité du jeu (arrêter contre s’échapper) ? Ici : (1) la meilleure tactique des voleurs devient de **chasser les policiers** d’abord, pour avoir dix minutes de ville vide : c’est plus d’agressivité, l’inverse du but qu’il donne (« ça force les voleurs à jouer moins agressif ») ; (2) sept joueurs policiers sont sortis de la partie à la dixième minute et les voleurs jouent dix minutes sans adversaire, alarmes et pièges ne servent plus à rien ; (3) « bien jouer » pour un voleur, c’est voler sans se faire prendre, pas vider la police.
- **Ce que `GAME_DESIGN.md` dit déjà et qui répond à son but** (sa décision du 08/11, §3 et §5) : des SWAT IA viennent pour un voleur dont la **chaleur** atteint les paliers 3 et 4 (1 puis 2 par voleur, 6 au plus). Tuer un policier fait monter la chaleur. Donc le voleur violent a déjà les SWAT sur lui, et le voleur discret ne les voit pas.
- **Proposition du chef (les deux logiques ensemble)** : (a) l’**horloge** du créateur : à 20:00 les places de police tenues par l’IA ou libérées passent au SWAT, à 30:00 aux militaires ; (b) la **chaleur**, déjà écrite : avant 20:00, les SWAT ne viennent que pour les voleurs violents (paliers 3 et 4), en prenant les places libérées ; (c) une place de policier éliminé est reprise par un **policier IA** après 90 secondes tant que l’horloge n’a pas sonné, pour que la ville ne soit jamais vide. Résultat : les voleurs qui « ont bien joué » (sans tuer) sont tranquilles, ceux qui ont tué tous les policiers ont les SWAT, et l’horloge pousse tout le monde vers l’extraction.
- **À revoir avec** : l’assaut SWAT de 40:00 et les militaires de 44:00 qui arrêtent tout le monde (§1). Proposition : garder le balayage final de 44:00 (personne ne reste après 45:00), et remplacer « assaut à 40:00 » par ses deux paliers de 20:00 et 30:00.

### 6.2 Un policier expérimenté peut jouer SWAT, avec un insigne valable 3 parties
- **Contredit aujourd’hui** : §1 et §3 « SWAT et militaires : PNJ, jamais jouables », « pas de classe SWAT à jouer : on évolue sans changer de rôle » (ses décisions du 08/11).
- **Avis : bonne idée sous cette forme**, parce que ce n’est pas une classe mais une **récompense rare qui se dépense** : elle donne un but au policier sur la durée. Repères : la tenue lourde de *Warzone*, les classes d’élite ramassées de *Battlefield*.
- **Pour « suivre toujours une logique »** : l’insigne se gagne par le grade (proposition : à partir de major) et par des services sans tir injustifié ; il vaut 3 parties ; il ne s’active qu’à **20:00**, quand la phase SWAT s’ouvre (avant, tout le monde est policier) ; **2 SWAT joueurs au plus** par partie ; équipement : armure lourde, bouclier, fusil d’assaut. Les militaires restent à l’IA.

### 6.3 Serveurs : une partie par serveur, des milliers de parties
- **Avis : c’est le bon modèle, et c’est déjà notre cible** (serveur dédié de 14 joueurs, mise en relation qui remplit une partie puis en ouvre une autre : *Fortnite*, *Warzone*). Rien à changer dans le jeu. À prévoir plus tard, à l’étape de la mise en ligne : l’outil qui démarre et arrête les serveurs à la demande, et son coût par partie (argent : décision du créateur).

### 6.4 Chacun connaît le nombre de joueurs
- **Avis : bon et simple.** En haut de l’écran, près du chrono : « Voleurs 5/7 · Police 6/7 », et ses propres vies. Ses images de référence montraient déjà un compteur de joueurs. Proposition : on montre le nombre de chaque camp encore en jeu, pas qui est un joueur et qui est une IA. À ajouter au dessin officiel de l’interface.

### 6.5 Sa demande de méthode
« Pour chaque décision, se mettre en réflexion pour les prochaines méthodes » : le chef applique désormais les trois questions du 6.1 à chaque règle proposée, et les écrit.

### 6.6 À ajouter à la liste du QG (section 5)
11. Horloge des vagues (20:00 SWAT, 30:00 militaires, 7 places au plus) et sort de l’assaut de 40:00 ; cas « tous les policiers éliminés tôt » : rien, ou policiers IA de remplacement et SWAT selon la chaleur.
12. SWAT jouable par insigne (3 parties) : conditions, nombre par partie, équipement.
13. Compteur des deux camps à l’écran.
14. Policier IA à la place d’un policier manquant au lancement : confirmé par le créateur le 15/11.

## 7. Réponses du créateur (15/11, 16 h 41)

**Une arrestation coûte-t-elle une vie ?** Ses mots : « une arrestation compte une vie, oui, sauf si le joueur a été délivré par un autre avant le temps qui lui a été donné ».

Ce que ça tranche :
- **Arrêté = une vie perdue**, comme une mort (question du 3.1).
- **La libération d’un menotté est gardée** (question ouverte du 3.8) : menotté, le voleur a encore un temps donné pendant lequel un allié peut le délivrer ; délivré à temps, il ne perd pas sa vie ; sinon l’arrestation est confirmée (une vie en moins, 90 % du butin saisi, comme §8 et §9 aujourd’hui).

La suite complète devient donc : touché → **à terre** (2 min 30 pour être relevé par un allié, menotté par un policier, ou mourir) → **menotté** en 8 s → **temps de délivrance** → délivré (rien de perdu) ou **arrêté** (une vie).

Avis du chef (les trois questions) : (1) abus : un policier peut garder le menotté comme appât, c’est voulu et c’est déjà écrit (§9) ; (2) vécu : deux attentes de suite (à terre, puis menotté) peuvent faire jusqu’à 5 minutes sans jouer si on garde 2 min 30 pour chacune ; (3) identité : la délivrance est une des meilleures scènes du jeu (un voleur revient chercher son ami), à garder. **Proposition** : temps de délivrance plus court que le temps à terre, par exemple **90 secondes**, pour que l’attente totale reste supportable ; chiffre à régler à l’essai.

**Policiers tous éliminés avant 20:00 (16 h 46).** Ses mots : « Oui, remplacés par des IA (mais un message doit être diffusé, je pense, type : des policiers novices ont été déployés), pour avoir toujours cette tension de point chaud. »

Ce que ça tranche : un policier éliminé est **remplacé par un policier IA**, et tous les joueurs en sont **prévenus par une annonce**.

Avis du chef (les trois questions) : (1) abus : aucun, tuer les policiers ne vide plus la ville ; (2) vécu : l’annonce dit aux voleurs que la pression revient et aux policiers restants qu’ils ne sont pas seuls ; (3) identité : oui, la ville ne se refroidit jamais. Le mot « novices » est juste : ces remplaçants sont moins forts qu’un joueur, la force monte ensuite avec l’horloge.
**Proposition** : une annonce courte à chaque marche, à l’écran et à la radio, la même pour les deux camps : « Des policiers novices ont été déployés » (remplacement), « Le SWAT entre en ville » (20:00), « L’armée boucle la ville » (30:00), « Dernier convoi » (temps bonus). Les voix peuvent être faites avec l’abonnement ElevenLabs du créateur quand les sons sortiront de la réserve.

## 8. Relevé pendant le travail du 15/11 (19 h 18) : un chiffre de `GAME_DESIGN.md` à mettre à jour

- **Cadence du pistolet** : §6 dit « pistolet 3 tirs/s, environ 3 s pour mettre à terre ». Le pistolet que le créateur a noté **19,5/20** tire à **200 coups par minute (3,33 tirs/s)**. Décision du chef (sa note est le juge) : on ne touche pas à l’arme ; la règle et `Data/Armes.csv` passeront à 3,33 (environ 2,7 s pour mettre à terre). Fait par la session Joueur à son prochain créneau d’Unreal (table livrée et 4 essais à régénérer). Le fusil, lui, est aligné sur la table (9 tirs/s).
- **Le serveur décide des tirs du joueur** (15/11) : le joueur annonce d’où et vers où il tire, le serveur vérifie et applique les dégâts de `Armes.csv` ; tolérance de cadence : table + 5 %.

## 9. Ce qu’on perd en mourant ou en étant arrêté, et comment on se rééquipe (15/11, 19 h 49)

Ses mots : « lorsqu’un joueur meurt, il a le choix de choisir les armes qui sont dans son QG, qu’il a achetées, mais l’arme équipée sur lui disparaît s’il meurt ou s’il est arrêté par la police, sauf s’il est libéré. Si un joueur meurt il peut seulement équiper les armes dont il dispose dans sa base, mais il peut l’équiper sans rentrer dans sa base, via un raccourci rapide, mais ne peut pas acheter d’armes. Il peut acheter des armes seulement dans le menu, et ne perd pas seulement son arme, mais aussi tout ce qu’il possède sur lui : tous les équipements qu’il a pu récolter et objets, ainsi que son argent. »

La règle, dite simplement :
- **Mort, ou arrêté sans être délivré : on perd tout ce qu’on porte** : armes équipées, équipement, objets récoltés, argent ramassé pendant la partie. Délivré à temps : on garde tout.
- **Au retour en jeu** (une vie en moins) : on choisit ses armes parmi celles de sa **réserve** (ce qu’on possède à sa base), par un **raccourci**, sans retourner à la base.
- **On n’achète rien pendant la partie** : les achats se font seulement au menu (le salon), entre deux parties.

Avis du chef (les trois questions) :
1. **Abus** : un raccourci utilisable à tout moment ferait de la réserve une armurerie de poche (changer d’arme en plein combat). Proposition : le choix se fait **seulement à l’écran de retour en jeu**, en 20 secondes, sous le **plafond de valeur** de son niveau. Autre abus possible : mourir exprès pour changer d’arme ou de place ; il coûte une vie et tout ce qu’on porte, donc il se punit seul.
2. **Vécu du perdant** : c’est dur, mais juste et lisible, et personne ne reste sans rien : le **kit de base** (couteau et pistolet) est gratuit et toujours disponible. Chaque mort use la réserve : c’est ce qui donne envie de gagner de l’argent pour racheter.
3. **Identité** : c’est exactement un jeu d’extraction (« le butin n’est gardé qu’à l’extraction ») ; ça donne tout son sens à la **poche sûre** (le seul objet qui revient toujours). Repères : *Escape from Tarkov*, *ARC Raiders* (tout ce qu’on porte est en jeu), *Warzone* (équipement choisi à l’avance).

Ce que ça remplace dans `GAME_DESIGN.md` : §8 et §9, décision du 11/11 « l’arrêté garde 10 % de son butin et les armes qu’il avait équipées » ; §9 « il réapparaît avec le kit de base » (il réapparaît maintenant avec ce qu’il choisit dans sa réserve, ou le kit de base). Dans la maquette : le bloc « Ce que tu risques » de l’écran d’équipement et la fiche TL2 (« ses 2 armes et son gilet acheté reviennent ») sont à corriger ; il faut un nouvel écran « retour en jeu : choisis dans ta réserve ».

À préciser :
- **Ce que le mort portait disparaît-il, ou tombe-t-il au sol ?** Il dit « disparaît ». La règle actuelle (§4) fait tomber le sac, qui reste 4 minutes : un voleur peut le prendre, un policier le saisir (ça nourrit le compteur de la police). Proposition du chef : tout tombe avec le sac, armes comprises, et reste 4 minutes ; question posée au créateur.
- **L’argent perdu** : seulement celui ramassé pendant la partie et porté sur soi ; l’argent déjà rangé au salon ne bouge pas (proposition).
- **Les policiers** : la maquette dit que le policier retrouve son armoire à chaque retour (« la police ne perd pas son matériel, elle risque son temps »). Proposition : on garde cette différence, la règle de perte ne vaut que pour les voleurs.
