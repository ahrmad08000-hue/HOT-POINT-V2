# 03 — Chaleur et police

> Session Production, agent du lot 03, 15/11/2026 vers 18 h 30. Lu : `IDEES-CREATEUR-1511-pour-le-QG.md` (en entier), `_SOCLE-COMMUN.md` (en entier), `00_VISION.md`, `GAME_DESIGN.md` (GD) §1, §3, §5, §6 « Mise à terre », §7 points 3 à 6, §8, §9, §16 ; `TL2-salon-maquette.md` §2 à §4, §8.10, §8.11 ; fiches T04b, T04c, T07a, T07s, T08c (en-têtes, statut, décisions), JEU-piste, JEU-commissariat, TIA (survol) ; `Data/` (en-têtes) ; code par `graphify query` puis lignes ciblées. **Corrigée le 15/11 au soir** après la relecture adverse : alignée sur la section L du socle (« L<n> » renvoie à sa ligne), qui prime sur tout le reste. **Puis alignée le 15/11 sur la section M** (règle du créateur de 19 h 49 : un voleur mort ou arrêté perd tout ce qu'il porte ; « M<n> » renvoie à sa ligne), qui **prime sur L** et sur A à K. **Puis alignée le 15/11 sur la section N** (règle du créateur de 21 h 30 : la police fait la loi, mais ne vole pas ; « N<n> » renvoie à sa ligne), qui **prime sur tout** (R13). **Puis alignée le 15/11 après 23 h 20 sur la section P** (verdict du créateur sur le son : aucune voix, annonces en flash info, fil du central et scanner écrits, musique faite par le chef ; « P<n> »).
> **Alignée le 16/11 sur la section Q** du socle (réponses du créateur) : M2 tranché (Q1 : à la mort, ce que portait le voleur tombe au sol 4 min, la police compte 50 % de ce qu'elle ramasse) ; bouclage pour les voleurs seulement (Q2).

Mots utiles, expliqués une fois : **serveur** = l'ordinateur qui fait tourner la partie et décide de tout ; **client** = le jeu sur le PC d'un joueur ; **CSV** = un tableau de chiffres modifiable sans toucher au code ; **IA** = un personnage joué par l'ordinateur ; **place** = une des 7 places de force de l'ordre de la partie ; **point chaud** = le cercle où la police te cherche.

## (a) Ce que le créateur a demandé

| Sujet | Ses mots | Source |
| --- | --- | --- |
| Le principe | « chaque délit laisse une trace chaude sur la carte de la police, et la police suit les traces, pas le bandit » | GD §5, décision du 20/10 |
| Plus recherchés | « avant de lancer, oui, ça serait bien de connaître qui est le plus recherché, avec une prime un peu plus avantagée s'il est arrêté » | IDEES-1511 §3.6 |
| Tuer coûte | « si la police tue un voleur, il y aura un malus de 5 %. Il faut qu'il l'arrête » | IDEES-1511 §3.7 |
| Radar | « des radars à police pour scanner la police […] mais elle doit coûter cher pour ne pas que ce soit accessible à tout le monde » | IDEES-1511 §3.4 |
| Vagues | « les vagues de SWAT doivent attendre qu'une place se libère et elles sont déployées seulement à 20 min, puis les militaires au bout de 30 min » | IDEES-1511 §6, 15/11 16 h 41 |
| SWAT jouable | « un policier a droit de devenir SWAT mais il doit avoir de l'expérience et un titre qui se gagne avec des parties (comme un insigne de SWAT […] valable pour 3 parties), mais suivre toujours une logique » | IDEES-1511 §6 |
| Policiers manquants | « si on ne trouve pas de vrais policiers pour lancer une partie, on le remplace par un policier IA, oui » | IDEES-1511 §6 |
| Novices | « Oui, remplacés par des IA (mais un message doit être diffusé, je pense, type : des policiers novices ont été déployés), pour avoir toujours cette tension de point chaud » | IDEES-1511 §7, 16 h 46 |
| Compter | « dans une partie les joueurs et les policiers doivent connaître leur nombre de joueurs » | IDEES-1511 §6 |
| La police fait la loi | « un policier fait la loi, donc pour lui aucune infraction n'est comme un délit. Par contre, lui, il n'a pas le droit de voler, il faut être logique. » | transmis par le chef, 15/11, 21 h 30 (socle N) |
| Méthode | « Pour chaque décision, se mettre en réflexion pour les prochaines méthodes » | IDEES-1511 §6.5 |

## (b) Les règles proposées

Tout ce qui suit est une **proposition** au QG. Les chiffres du socle sont repris tels quels ; ce lot les détaille.

### R1 — La chaleur (garde GD §5, précisée)

- **0 à 100**, 4 paliers de 25 (palier 1 = 1 à 25 … palier 4 = 76 à 100). Monte par les actes de `ChaleurActes.csv`, **ceux d'un voleur seulement** : une force de l'ordre n'en prend jamais (N1, R13). Redescend par la barre « oubli » (60 s sans être vu = −1 palier ; planque ×2 ; butin ×0,5 ; palier 4 : seulement en planque ou à l'extraction). Raison : déjà décidé, lisible. Repère : *GTA V* (étoiles qui retombent hors de vue), *Hitman* (jauge de repérage).
- **Remise à 0** : arrestation confirmée, réapparition du voleur après l'écran de retour en jeu (socle B, M4). **Inchangée** : délivrance (il reste recherché, socle B).
- **Actes nouveaux** (à ajouter, voir (f)) :

| Acte | Points | Violence | Pourquoi | Repère |
| --- | --- | --- | --- | --- |
| `POLICIER_A_TERRE` (un voleur met à terre un policier, joueur ou IA) | 15 | oui | le plus grave des actes contre la police après le vol de voiture de police | *GTA V* : toucher un policier = étoile de plus |
| `DELIVRANCE` (défaire les menottes d'un arrêté) | 10 | non (délit) | le sauveteur devient recherché « à interpeller », il n'est pas abattu pour ça | *Payday 2* (libérer un otage du camp adverse) |
| `RADAR_POLICE` (allumer le radar) | 5 | non | socle F ; un objet illégal sorti rend recherché (GD §8) | *Warzone* (le drone se voit) |
| `SAC_CHAUD_REPRIS` (un voleur ramasse ou reçoit le sac d'un recherché ; ramassé par un policier, c'est une saisie, sans chaleur : N1, N3) | 5 | non | L33 : la chaleur ne se « lave » pas en passant le sac à un allié froid ; la description « sac signalé » passe au nouveau porteur | *Payday 2* (le sac reste suspect) |

- **Mort par le décor** d'un recherché près d'une force (L8, règle du lot 02) : comptée comme arrestation confirmée, donc chaleur remise à 0, prime versée (R8) **et** tout ce qu'il portait saisi par la police (100 %, M2). Sauter d'un toit n'efface plus le point chaud.
- **Posture** (garde GD §5) : délit = « à interpeller » (la police IA plaque et menotte, ne tire pas) ; violence signalée = « armé » (elle tire). Retombe d'un palier sans nouvelle violence.

### R2 — La piste : la police n'apprend rien par magie (garde GD §5)

- Chaque information est un **signalement** : source réelle, délai, précision, répétition, description. Le tableau des sources de GD §5 est gardé tel quel. Le **central** (le fil écrit de la police, géré par le serveur ; aucune voix, P1) le traite selon le palier : 20 s et ×2 au palier 1 ; 10 s et ×1,5 au 2 ; 5 s et ×1 au 3 ; 2 s et ×0,5 au 4, plus la **traque** (position presque exacte toutes les 5 s, sauf en planque ou à l'extraction). **Exception (L21)** : les **alertes de lieu** (alarme, piège, alarme silencieuse) arrivent **sans délai du central, au lieu exact, à tous les paliers** (règle du lot 04) ; le délai du palier ne vaut que pour les autres sources.
- **Planque longue (L30)** : une planque occupée plus de **3 min** par un recherché, ou avec un sac de plus de **200 $**, donne toutes les **2 min** un signalement « Activité suspecte » au quartier (précision 150 m). Raison : on ne gagne pas en restant caché 30 minutes (pilier « arrêter contre s'échapper »). Repère : *Hunt: Showdown* (rester sur place finit par se voir).
- **Point chaud** : cercle qui grandit à 3 m/s (à pied) ou 12 m/s (en voiture), plafond 400 m, pâlit, **disparaît après 90 s** sans signalement. Jamais de position en continu.
- **Palier 3** : zone de 100 m toutes les 10 s même sans source (la ville est en alerte).
- **Sécurités des lieux** (socle H, détail : lot 04) : un piège déclenché donne à la police **le lieu exact** (nom et bâtiment marqué sur sa carte) ; le **voleur**, lui, n'a que son point chaud ordinaire (30 m × le palier). Le lieu exact sert à savoir où aller, pas à suivre le voleur.
- **Le voleur voit la même chose que la police sur lui** : son point chaud (taille, âge), sa posture, ce qui le trahit (voiture signalée, tenue signalée, sac à balise). **Seule exception (L21)** : une **alarme silencieuse** n'affiche rien chez le voleur ; seul le voyant du boîtier passe au rouge (il peut le voir s'il regarde). Raison : il peut jouer contre la piste. Repère : *Watch Dogs* (on voit le témoin appeler), *Red Dead Redemption 2*.

### R3 — Les appels radio, en fil écrit (policiers joueurs ; socle P2)

- Chaque signalement traité devient un appel **écrit** dans le fil du central, jamais dit (P1) : « [Source] lieu, description, il y a N s ». Exemples : « [Alarme] Bijouterie du quai, à l'instant » (alerte de lieu, sans délai) ; « [Témoin] survêt bleu, sportive rouge, vers le nord, il y a 15 s ».
- **4 appels à l'écran au plus**, gardés **2 min**, les plus frais en haut ; deux appels du même lieu à moins de 20 s sont **fusionnés** (« ×2 »). Raison : ne pas noyer le policier. Repère : réglages publics des serveurs de jeu de rôle GTA (JEU-piste §6).
- **Annonces aux deux camps** (créateur et chef, 15/11) : ce lot **déclenche** celles des forces (novices, SWAT à 20:00, armée à 30:00, bouclage à 44:00) ; textes, durées et préavis vivent dans **une seule table**, `Data/Interface/Annonces.csv` du lot 07 (L23) ; chacune est un **flash info** à l'écran avec un court signal musical (P2). Textes repris de cette table : « Des policiers novices ont été déployés » ; « Le SWAT entre en ville » ; « L'armée boucle la ville » ; « Bouclage : l'armée arrête tous les voleurs ».
- Le fil du central ne s'affiche que chez les policiers. **Le scanner du voleur (L22)**, écrit lui aussi (P2), ne reçoit que les **annonces de phase** et l'état de **sa propre** recherche (palier, piste perdue) ; jamais un appel radio ni un mouvement de patrouille (sauf la radio volée, version 2).

### R4 — Les 7 places : toujours tenues, la chaleur décide qui est engagé

- **7 places de force de l'ordre au plus à la fois** (socle A). Une place = un policier joueur, un policier IA, un novice, un SWAT ou un militaire. Les vigiles et gardes postés des lieux **ne prennent pas de place** (socle A ; détail : lot 04).
- **Les 7 places sont toujours tenues dès 0:00 (L12)** : une place sans joueur est tenue par un policier IA dès le départ (créateur, 15/11) ; avec **moins de 5 voleurs** au départ, les places au-delà de « voleurs + 2 » sont des **novices** (R6) ; un policier joueur qui arrive prend la place d'une IA. Le « voleurs + 2 » de GD §12 est retiré. Raison : « toujours cette tension de point chaud » ; la ville n'est jamais vide, mais 3 voleurs ne font pas face à 7 policiers complets.
- **La chaleur décide combien d'IA sont engagées** sur les points chauds (au plus les places IA) : **2 / 4 / 6 / 7** selon le palier le plus haut parmi les recherchés (`Police.csv`, chiffres actuels gardés). Les IA non engagées **patrouillent** (à pied ; en voiture seulement si la poursuite de l'IA passe l'essai, L36 ; routes et places de la ville), sans rien savoir de plus que le fil du central. Raison : on garde les chiffres de GD §5 sans laisser de places vides. Repère : patrouilles de *GTA V*.
- **Répartition** (garde GD §5) : chaque IA engagée va au point chaud le plus chaud et le plus frais (palier × fraîcheur) ; plusieurs recherchés : au prorata des paliers. La diversion entre voleurs marche donc sans règle spéciale.
- **Une IA mise à terre (L13)** : un collègue la relève en 5 s ; sinon elle est évacuée après 30 s (règle actuelle R1 de T07s) et sa place renaît **hors de vue** (à plus de 150 m de tout voleur) **60 s** après l'évacuation (90 s après la mise à terre), selon la phase. Elle ne rampe pas et n'a pas de compteur d'agonie.

### R5 — L'horloge des forces (socle A) et la chaleur avant 20:00

| Temps | Places tenues par l'IA | Ce qui change | Annonce |
| --- | --- | --- | --- |
| 0:00 → 20:00 | policiers IA (pistolet, mitraillette au palier 2, fusil à pompe aux 3 et 4) | chaleur palier 3 : **1 place IA passe SWAT** par voleur au palier 3 ; palier 4 : **2** ; jamais plus de 7 ; retour au policier 90 s après la perte de la piste | — |
| 20:00 | **SWAT IA** (fusil d'assaut, armure 150, un sur deux au bouclier) | toute place IA passe SWAT à sa prochaine réapparition ; les IA en patrouille **hors de vue de tout voleur** sont relevées dans les 60 s (L14) ; insignes SWAT des joueurs actifs | « Le SWAT entre en ville » |
| 30:00 | **militaires de combat IA** (armure 200, fusil d'assaut ou mitrailleuse) | même relève (L14) ; ils tirent sur les « armés », plaquent et menottent les « à interpeller » comme la police ; ils peuvent être mis à terre | « L'armée boucle la ville » |
| 44:00 | militaires du **bouclage** | les militaires en place deviennent **invincibles** ; une **escouade de bouclage** (proposition : 6, `PoliceForces.csv`) entre par les bords, **hors des 7 places** (L15). Tous arrêtent **les voleurs seulement** (3 m, 2 s) ; les policiers gardent la dernière poursuite. Le bouclage a lieu même avec 7 policiers joueurs | « Bouclage : l'armée arrête tous les voleurs » |

- Raison : l'horloge du créateur (« trois actes ») plus la chaleur déjà écrite ; le voleur violent a les SWAT tôt, le discret ne les voit qu'à 20:00. Repère : vagues de *Payday 2*, étoiles de *GTA V*, pression du temps de *Hunt: Showdown*.
- **Supprimé** (socle) : les escouades SWAT de chaleur hors places (6 au plus), l'assaut de 40:00 (12 SWAT), les 16 militaires du bouclage (remplacés par l'escouade de bouclage de 44:00, seule force hors places, L15). **Annonces sans aucune place IA** (7 policiers joueurs) : « Le SWAT entre en ville » et « L'armée boucle la ville » sont **affichées quand même**, car la phase reste vraie (insignes SWAT actifs, et un policier éliminé ensuite est remplacé par un SWAT ou un militaire) ; le bouclage a lieu (L15).

### R6 — Novices de remplacement (socle B)

- Un **policier joueur éliminé** (4 vies perdues) : sa place est reprise par un **policier IA « novice »** après **90 s** (avant 20:00), un SWAT IA après 20:00, un militaire après 30:00 (L13 ; délai rangé dans `Partie.csv` du lot 01, L24). Flash info à tous : « Des policiers novices ont été déployés » (une fois par minute au plus, regroupée ; texte : lot 07 ; P2).
- **Novice** (socle B) : vue −25 % (30 m au lieu de 40), réaction +0,5 s, **pistolet seulement**, tenue claire « stagiaire » (on le reconnaît). Raison : le créateur dit « novices » ; ils sont moins forts qu'un joueur. Repère : *Payday 2* (les premières vagues sont des agents ordinaires). Le campement du commissariat est fermé par L32 (réapparition à l'intérieur, protégé 10 s, 3 sorties, lot 01) ; voir l'objection en (k).
- Un **policier joueur absent au lancement** est remplacé par un policier IA **normal** (créateur, 15/11), sauf les places au-delà de « voleurs + 2 » quand il y a moins de 5 voleurs : novices (L12 ; départ : lot 01). Un joueur qui rejoint la police avant 15:00 prend la place d'une IA (un novice d'abord, puis une IA non engagée).

### R7 — La police joueur : grades, armoire, solde, budget du jour

- **Grades, points de service, places d'armoire, solde** : règle et chiffres du **lot 06** (`Grades.csv`, L24 ; socle G et TL2 : gardien 0 … commissaire 3 600). Ce lot fournit seulement au serveur les **événements** qui donnent des points : arrestation confirmée, butin repris, **appel radio traité** (= arrivé à moins de 50 m du lieu dans les 2 min ; définition de ce lot, `PoliceService.csv`). Tirer sur un « à interpeller » ne coûte que de l'**Intégrité**, aucun point de service (L20).
- **Armoire** : au salon, le policier range dans ses places d'armoire ce qu'il a acheté (arme 2, gilet, herses, barrage, soins) ; en partie, l'armoire du commissariat (E — « Se réarmer ») **redonne ce contenu** et remet les munitions au plafond. Il ne perd jamais son matériel acheté (GD §7 point 3) : **la règle de perte du voleur (M1) ne vaut pas pour le policier (M7)** ; à chaque retour en jeu il réapparaît au commissariat (L32) avec tout son contenu d'armoire, sans écran de réserve (son risque : temps, vies, malus, réputation). Un voleur qui s'y sert vole un objet au hasard (2 s) et devient recherché (règle actuelle T08c) ; le gilet pris sur un policier à terre est aussi un objet volé (M7) : le policier le retrouve à son prochain retour, le voleur le perd comme le reste s'il meurt ou est arrêté.
- **Saisie à l'arrestation confirmée** (règle : lot 02, M1 et M2 ; compteur : lot 01, M3) : la police saisit **tout** ce que porte le voleur sauf la poche sûre (100 %). Les **armes vont aux scellés** du commissariat (lot 04, chose 22) : jamais rendues à leur propriétaire, jamais mises dans une armoire de police ni au sol ; un voleur peut les y reprendre (elles deviennent alors des objets trouvés en partie, M2). L'argent saisi compte au compteur (R10), au budget du jour et donne le point de service « butin repris ». Délivré à temps : rien n'est saisi. Raison : arrêter doit rapporter plus que tuer, sans armurerie gratuite pour la police. Repère : *Payday 2* (les sacs repris par la police sont perdus), *GTA Online* (arrestation = pertes).
- **Budget du jour** (commun à toute la police du jeu, tous serveurs) : il compte les dollars saisis par la police dans la journée (100 % de l'argent des arrêtés, M2, plus 50 % des sacs de morts ramassés : M2 décidé par le créateur le 16/11) ; quand les saisies du jour atteignent **50 % des dollars extraits par les voleurs** ce jour-là, l'**opération du soir** s'ouvre de 20 h à 21 h (heure de Paris) : solde ×1,5. Remis à zéro à 6 h. Raison : le seuil fixe de 100 000 $ de TL2 serait atteint en minutes avec des milliers de parties. Repère : objectifs communautaires de *Helldivers 2*.
- **Compétences enquête, poursuite, intervention** : l'arbre et ses chiffres sont au lot 06. Ce lot fournit les crochets (voir (e)). « Menottes rapides » : −0,4 s par rang (8 → 6,8 s), tous bonus cumulés **jamais sous 6 s** (L5, lot 06) ; « Garde à vue » : réglage du lot 06.

### R8 — Prime et plus recherchés (socle C)

- **La règle de la prime est celle du lot 06 (L2)** ; ce lot fait le **versement**. Rappel : **+250 $ par extraction réussie, plafond 5 000 $, remise à 0 à l'arrestation confirmée, inchangée par une mort** ; pas de bonus de partie. Chiffres : table du lot 06 (L24).
- **Versée seulement à l'arrestation confirmée**, jamais par une mort (socle C) : menottes non défaites, « Se rendre » (L3) ou mort par le décor près d'une force (L8). En argent propre, partagée entre les policiers joueurs qui ont menotté ou gardé (à moins de 10 m pendant le délai de délivrance) ; sa part d'XP : barème du lot 06. Une arrestation par une IA ne paie aucune prime (mais compte pour le camp, R10). Au même instant, la saisie de R7 (100 %, armes aux scellés, M2) : prime et saisie sont versées ensemble, une seule fois, par le serveur.
- **Les 3 plus recherchés présents** : affichés aux deux camps au départ (mise en place : lot 01 ; écran : lot 07) et au commissariat ; prime majorée **×1,5** pour le n°1, **×1,25** pour les n°2 et 3. En jeu, l'étiquette rouge d'un recherché vu porte « n°1 », « n°2 », « n°3 ». **Aucune position** n'est donnée : le n°1 est connu, pas localisé. Raison : *Hunt: Showdown* (prime connue, cible trouvée par le jeu).
- **Garde-fous (L2)**, vérifiés par le serveur au versement : le voleur portait **au moins 500 $** au menottage **ou** était au **palier 3 ou plus** dans les 2 dernières minutes ; **jamais** entre deux comptes qui ont joué dans le même groupe depuis **30 jours** ; **3 primes par jour au plus** par policier. Raison : sinon deux comptes fabriquent 7 500 $ propres de rien. Repère : primes de *GTA Online* (limitées).

### R9 — SWAT jouable par insigne (socle E)

- **Gagné** au grade **major** et après **3 services de suite sans malus de mort** ; un service ne compte qu'avec **au moins une arrestation confirmée ou un appel radio traité** (L34) ; à partir de la **3e mort** de voleur dans une partie, le policier perd son droit à l'insigne pour 24 h (L20). **Un insigne à la fois** ; valable **3 parties**. Gain, choix au salon (écran 10A) et chiffres : lot 06 (`Salon.csv`, L24) ; ce lot fait l'**activation en jeu** ; consommé seulement si l'on est encore en jeu à 20:00.
- **À 20:00** : « E — Prendre l'équipement SWAT » à l'armoire du commissariat, ou d'office à la prochaine réapparition : armure lourde (+150), bouclier, fusil d'assaut. **2 SWAT joueurs au plus** par partie (les 2 premiers activés ; le 3e garde son insigne pour plus tard). Ses vies ne changent pas ; il garde sa place. Raison : une récompense rare qui se dépense, pas une classe. Repère : la tenue lourde de *Warzone*, les classes d'élite de *Battlefield*.

### R10 — Ce que la police compte (socle D)

- Le compteur de la police (détail et calcul : lot 01, **M3, qui remplace L16** : **100 %** du butin des arrêtés, 50 % d'un sac de mort ramassé par un policier (M2, décidé par le créateur le 16/11 : tout tombe au sol 4 min), butin des voleurs arrêtés au bouclage ou libres à 45:00, + 500 $ par arrestation confirmée) compte **toutes forces comprises** (joueurs, IA, SWAT, militaires du bouclage) ; XP, solde et prime ne vont qu'aux joueurs. Raison : sinon une police à 2 joueurs et 5 IA perd toujours. Compteur des camps (L17, écran : lots 01 et 07) : « Police 6/7 » = forces de l'ordre **debout** (ni à terre ni évacuées) sur les 7 places, sans dire lesquelles sont des IA ; l'escouade de bouclage n'y entre pas. Ce lot envoie au serveur l'état de chaque place.

### R11 — Le radar vu par la police (socle F)

- À l'allumage (20 s) : chaque policier joueur reçoit **« Brouillage détecté — quartier de la Halle »** (son court), le quartier s'éclaire 20 s sur sa carte ; le central en fait un signalement `RADAR` (précision : le quartier, environ 250 m ; une fois). L'acte `RADAR_POLICE` (+5, rend recherché) va au porteur. Le message « Panne du relais radio » reste celui du sabotage du relais (T04b S14) : deux noms différents, pas de confusion.

### R12 — Petites règles gardées ou tranchées

- Sirène allumée à moins de 30 m d'un recherché : **fige sa barre d'oubli** (idée GD §16, tranchée : oui) ; prix : la sirène dit où est le policier. Repère : *GTA V*.
- La police (joueurs et IA) ne menotte et ne touche **que des recherchés** (GD §8, gardé) ; ses balles ne blessent ni un non-recherché ni un civil (N2, R13). Menottage 8 s pour tous, IA comprises (socle B).
- Police IA en voiture (GD §3 ; construction : lot 08 en trois morceaux, L36) : 0 / 1 / 2 / 3 voitures aux paliers 1 à 4, une voiture = une place, renfort toutes les 20 s au plus ; une voiture bloquée 8 s est retirée hors de vue. **Voiture coincée (L7, lot 08)** : un recherché à l'arrêt (< 5 km/h) 5 s avec une voiture de police à moins de 6 m voit sa **voiture saisie** ; il sort à pied du côté libre, plaquable 2 s après ; on ne menotte jamais dans une voiture. Si la poursuite de l'IA est notée moins de 14/20, la version 1 garde la police IA **à pied** (L36).

### R13 — La police fait la loi, mais ne vole pas (socle N1 à N3, créateur 15/11, 21 h 30 ; prime sur R1 à R12)

- **Jamais de délit (N1)** : aucune force de l'ordre (policier joueur, policier IA, novice, SWAT, militaire) ne déclare de délit, ne prend de chaleur ni ne devient recherchée, quoi qu'elle fasse avec son arme ou sa voiture (tir, coup, choc, sirène). **Ce qui la retient (N2)** : son métier, pas la loi : malus de 5 % par voleur mort (L20), Intégrité pour un tir sur un « à interpeller » (R7), et ses balles **ne blessent ni un non-recherché ni un civil** (prolongement de GD §8 « ses armes et outils ne touchent pas un non-recherché ») ; sinon « aucun délit » deviendrait « permis de tuer les civils ». Repère : *GTA Online* (le policier ne peut commettre aucun crime qui le rende recherché).
- **Ne vole rien (N3)** : ce qu'un policier ramasse (sac, arme, objet) est une **saisie** pour son camp (scellés, compteur R10, budget du jour R7), jamais à lui ; il ne fouille ni ne crochète un lieu pour se servir, ne braque ni commerce ni civil, ne prend rien à un civil ; la touche E ne lui propose jamais « Voler » ; il ne prend pas une voiture garée, il conduit les voitures de police (N4, N5 : lot 08). Être servi gratuitement au commerce n'est pas un vol (N6, GD §6). Raison : « il faut être logique », et la différence police / voleur se voit.

## (c) Les trois questions

| Règle | (1) Abus | (2) Vécu du perdant | (3) Identité |
| --- | --- | --- | --- |
| R1 sac chaud, décor | Passer le sac à un allié froid ou sauter d'un toit pour effacer la piste : `SAC_CHAUD_REPRIS` +5 (L33), mort par le décor près d'une force = arrestation (L8) | L'allié sait qu'il devient suspect en prenant le sac | Le point chaud colle au butin et au voleur |
| R2 piste | Changer de voiture et de tenue sans fin pour effacer la description : limité à +1/3 de barre une fois par palier ; rester 30 min en planque : « Activité suspecte » toutes les 2 min après 3 min (L30) | Le voleur voit son cercle : il sait pourquoi on l'a trouvé, jamais « le jeu triche » | Cœur de « le point chaud, c'est toi » |
| R4 places toujours tenues | Tuer les IA en boucle pour vider la ville : chaque IA à terre = +15 de chaleur, revient 90 s plus tard, et passe SWAT au palier 3 | Le policier joueur n'est jamais seul ; le voleur sait qu'il y a toujours 7 forces (compteur) | La ville ne se refroidit jamais |
| R5 SWAT de chaleur | Faire monter un allié au palier 3 pour attirer les SWAT loin de soi : c'est la diversion, voulue, payée par l'allié | Le voleur violent reçoit plus fort que lui, il sait pourquoi (palier affiché) | Plus tu chauffes, plus la réponse est lourde |
| R5 horloge | Attendre 19:59 pour frapper : les places passent SWAT à la réapparition, la frappe tardive est la plus risquée | Annonce claire, rien de caché | Pousse vers l'extraction |
| R6 novices | Abattre les policiers joueurs pour n'avoir que des novices : ils reviennent en 90 s, au SWAT après 20:00 ; chaque policier à terre = +15 de chaleur, donc des SWAT de chaleur sur le tueur ; le commissariat ne se campe pas (L32). Reste un risque : objection en (k) | Le policier éliminé voit sa place tenue, son camp continue ; il peut relancer une partie aussitôt (lot 01) | Aucune minute sans police |
| R7 armoire (M7) | Voleur qui pille l'armoire : un objet au hasard, recherché, au cœur du commissariat ; policier « kamikaze » qui n'a rien à perdre : vies, malus de mort −5 % (L20) et réapparition au commissariat lui coûtent du temps | Le policier ne perd jamais son matériel : son risque est le temps ; le voleur sait que le policier en face ne joue pas son stock | Deux camps, deux enjeux : le voleur risque ce qu'il porte, le policier son temps |
| R7 saisie (M1, M2) | Tuer au lieu d'arrêter pour ramasser : mort = 50 % au plus et malus −5 % ; arrestation = 100 % + prime + 500 $. Garder les armes saisies : scellés, jamais à l'armoire. Deux amis qui se font arrêter pour nourrir le budget : le voleur perd tout ce qu'il porte, garde-fous de la prime (L2) | Le voleur arrêté perd tout sauf la poche sûre, mais voit la liste saisie, et ses alliés ont 2 min 30 s pour le délivrer et tout garder | Jeu d'extraction : l'arrestation est la grande perte, la délivrance la grande action d'équipe |
| R8 prime | Deux comptes qui se passent une prime de 5 000 $ : ≥ 500 $ portés ou palier 3 exigés, jamais entre comptes du même groupe depuis 30 jours, 3 primes par jour par policier (L2) | Le n°1 sait qu'il est chassé ; arrêté, sa prime retombe à 0 et se reconstruit extraction par extraction | La police gagne à arrêter, pas à tuer |
| R9 insigne | Policier inactif qui enchaîne les « services sans malus » : un service ne compte qu'avec une arrestation ou un appel traité (L34), l'inactif est retiré à 180 s (L11, lot 01) | Les voleurs voient arriver 2 SWAT joueurs au plus, à 20:00, annoncés | Le meilleur policier devient plus dur à fuir |
| R10 compteur | Une police IA qui « farme » : l'IA ne touche ni XP ni prime | Petite police humaine non punie | Arrêter compte pour le camp |
| R11 radar | Radar à chaque partie : 1 par partie, 2 500 $ sale, niveau 15 | La police apprend le quartier : elle peut chercher l'utilisateur | Voir la police a un prix |
| R13 la loi (N1 à N3) | « Aucun délit » pris pour un permis de tuer : ses balles ne blessent ni un non-recherché ni un civil, malus −5 % par voleur mort, Intégrité ; policier qui se sert dans un lieu, chez un civil ou dans une voiture garée : E ne lui propose jamais « Voler » et le serveur refuse la demande | Le voleur sait que le policier en face ne pille pas : il ne perd ce qu'il porte que par une saisie, comptée pour le camp ; le policier n'a aucune règle cachée (rien ne le rend recherché) | Oui : la police fait la loi, le voleur vole ; « il faut être logique » |

## (d) Ce qui existe déjà

« Vert d'après la fiche » = essai écrit vert dans la fiche citée, non relancé ici. Rien n'a été vu dans `Tools\Jouer.bat` par cet agent.

| Élément | Où (noms exacts) | État |
| --- | --- | --- |
| Chaleur 0-100, paliers, oubli, statut recherché | `Source/HotPoint/Heat/HotPointChaleur.h` : `UHotPointChaleur` (`SurCrime`, `SurVuParPolice`, `SurPlanque`, `SurButinPorte`, `BaisserUnPalier`) ; `Core/HotPointEtatJoueur.h` : `AHotPointEtatJoueur` (`GetChaleur`, `GetPalier`, `EstRecherche`, `ServeurDefinirChaleur`) | code lu ; essais `HotPoint.T04.Chaleur`, `.Oubli`, `.Recherche`, `.Zone` : vert d'après T04b |
| Zone à période fixe (ancienne règle) | `UHotPointChaleur::DonnerLaZone` (`HotPointChaleur.cpp` l.364) lit `zone_rayon_m`, `zone_periode_s` de `Chaleur.csv` (300 m/60 s … 10 m/5 s) | **existe et contredit la piste** (position donnée à période fixe) |
| Actes et statut | `Data/ChaleurActes.csv` (27 actes ; colonnes `points`, `violence`, `signalement`, `rend_recherche`) ; `FHotPointLigneActeChaleur` (`Data/HotPointLignesJeu.h` l.173) ; `Crime/HotPointCrimes.h` | lu ; `HotPoint.T04b.Tables`, `.Statut` : vert d'après T04b |
| Police sans délit, sans chaleur, sans vol (R13) | `UHotPointCrimes::SurCrime` (`Crime/HotPointCrimes.cpp` l.103-106 : auteur de l'équipe `Police` ignoré, « la police n'est jamais recherchée ») ; `UHotPointChaleur::SurCrime` (`Heat/HotPointChaleur.cpp` l.194-197, « la police n'a jamais de chaleur »), même garde dans `SurMonte` (l.247) et dans la boucle de l.423 ; `AHotPointObjectif::DonnerInfoInteraction` (`Crime/Lieux/HotPointObjectif.cpp` l.106-111, « la police ne fouille pas ») ; `AHotPointCommerce::InfoSurEmploye` (`Ville/Commerces/HotPointCommerce.cpp` l.1328, braquer : `HotPointVille::EstBandit`) | code lu ; ces gardes regardent l'équipe d'un **joueur** (`AHotPointEtatJoueur::GetEquipe`) ; policiers IA, novices, SWAT, militaires : **non vérifié** ; refus revérifié par le serveur dans `Interagir`, tiroir de la banque, vol sur un civil, sac ramassé par un policier : **non vérifié** ; voiture garée proposée à un policier : oui (lot 08, N4) ; aucun essai |
| La piste (central, point chaud, appels radio) | `UHotPointPiste`, `AHotPointCentralRadio` prévus par T04b | **n'existe pas** (aucun fichier trouvé) ; `Signalements.csv` et `Piste.csv` **absents** |
| Central des policiers IA | `Police/HotPointPolice.h` : `UHotPointPolice` (places libres, `ia_palier_*`, `EstArme`, jetons d'attaque, `DefinirPoste`, `AvancerPostes`) | lu ; `HotPoint.T07a.*`, `HotPoint.T07b.*` : vert d'après T07s |
| Policier IA à pied | `Police/HotPointPolicierIA.h` : `AHotPointPolicierIA`, états `Arrivee`, `Recherche`, `Reperage`, `Vu` ; combat `HotPointPolicierIACombat.cpp` | lu ; plaque, menotte, tire (lot A) d'après T07s ; **aucune capture du vrai jeu** (BILAN-1411 §2) |
| État-major (horloge, SWAT, militaires) | `Police/HotPointForces.h` : `UHotPointForces`, `AHotPointForcesEtat`, `EHotPointPhaseForces` = `Normale, Alerte (35:00), Assaut (40:00), Bouclage (44:00), Fin` ; `HotPointMilitaireIA.h` (invincible, ne tire pas) | lu ; **suit l'ancienne horloge** ; `HotPoint.T07s.*` vert d'après T07s sauf `.Charge` rouge (13/11) |
| Données des forces | `Data/PoliceForces.csv` (lignes `POLICE`, `SWAT`, `MILITAIRE` ; colonnes `max`, `max_assaut`, `par_recherche_palier_3`, `entree_partie_s` 2400 et 2640, `intouchable`, `arrete_police`, 13 `combat_*`) ; `Data/Police.csv` (`places_police` 7, `ia_palier_1..4` 2/4/6/7, vue 40 m 90°) | lu |
| Commissariat | `Police/HotPointCommissariat.h` : `UHotPointCommissariat`, `AHotPointArmoirePolice` (munitions au plafond), 10 voitures de la cour, protection 15 s ; `Data/PoliceCommissariat.csv`, `PoliceCommissariat_Points.csv` | lu ; `HotPoint.T08c.*` vert d'après T08c ; armoire et vestiaire **dans la cour** en attendant l'intérieur |
| Scène de crime | `Crime/HotPointIndices*.h/.cpp`, `Data/Indices.csv` | `HotPoint.T04c.*` vert d'après T04c ; essai du créateur attendu |
| Boutique police | `Data/Boutique.csv` (camp `POLICE` : pistolet lourd niv. 2 … fusil de précision niv. 13) | lu |
| Compétences police, grades, budget | TL2 §3-§4 ; `Docs/Style/salon_maquette_1511/competences.js` | **maquette seulement**, aucun code (aucun « Grade », « Prime », « Insigne », « Radar », « Novice » dans `Source/`) |
| IA qui parle (central qui parle) | `Data/IA/*.csv` (`Aiguillage`, `Budget`, `Directeur`, `Relais`…), fiche TIA | données et relais en cours d'après TIA ; côté jeu non vérifié ; **central parlé retiré** (P1) : ne peut servir qu'au fil écrit |
| Police IA en voiture | GD §3 ; T07s lot B | **rien de codé** (attend une voiture de police roulante) |

## (e) Ce qui manque

1. **Le cœur de la piste** : signalement → central → point chaud → vieillissement → piste perdue ; remplacer `DonnerLaZone`. Sans lui, la police reçoit une position périodique : c'est le plus gros manque du lot.
2. Les sources de signalement (alarme de lieu avec lieu exact, voiture, vu IA, vu joueur, coup de feu ; puis témoin, caméra, alarme silencieuse, balise du sac, radar).
3. L'écran de la police (carte des points chauds, appels radio) et ce que voit le voleur (son cercle, sa posture) ; détail : lot 07.
4. Les 7 places toujours tenues, IA engagées / en patrouille, novices, relève de phase.
5. Réécrire l'état-major sur la nouvelle horloge : phases `Normale`, `Swat` (20:00), `Armee` (30:00), `Bouclage` (44:00), `Fin` ; militaires de combat ; plus d'assaut de 40:00 ni de renforts hors places, sauf l'escouade de bouclage de 44:00 qui n'arrête que les voleurs (L15 ; aujourd'hui `arrete_police` les arrête aussi) ; postes de garde retirés des places (`AvancerPostes`).
6. Police IA en voiture (lot B de T07s ; construite par le lot 08, L36 ; ce lot ne donne que les règles).
7. Armoire en jeu selon le grade, événements de points de service, budget du jour (grades et solde : lot 06 ; service commun : lot 08).
8. Versement de la prime, majoration des recherchés présents, garde-fous (règle de la prime : lot 06).
9. Insigne SWAT joueur : activation en jeu (gain au salon : lot 06).
10. Crochets pour les compétences du lot 06 : délai du central (Rapports rapides), rayon du cercle (Zone serrée, Profileur), distance d'étiquette (Œil du limier), marquage d'équipe, délivrance (Garde à vue), prime (Négociateur).
11. Textes du fil écrit du central (ce lot) ; annonces en flash info : lot 07 (L23) ; aucune voix (P1).
12. Planque longue (L30), sac chaud repris (L33), mort par le décor comptée comme arrestation (L8, signal donné au lot 02). Côté police de la saisie (M2) : scellés, budget du jour, bandeau ; armoire rendue entière au retour du policier (M7). Police qui ne vole pas (R13) : refus serveur de tout acte de vol à un policier, sac ramassé = saisie, gardes des forces IA, essais.

## (f) Données

**Un chiffre, une table (L24)** : vies, réapparition, délai des novices de remplacement, déconnexion, inactif → `Partie.csv` (lot 01) ; annonces → `Data/Interface/Annonces.csv` (lot 07) ; grades, prime, insigne, compétences → tables du lot 06 ; voiture saisie → `DegatsVehicules.csv` (lot 08) ; ce qui est perdu à la mort ou à l'arrestation et la part saisie (100 %, M1, M2) → table du lot 02 ; réserve, écran de retour et argent → lot 05 (M4, M11) ; compteur (M3) → lot 01. Ce lot les **lit**, il ne les recopie pas. Aucun « 90 % » ni « 10 % gardés » ne doit rester dans une table de ce lot.

**1. `Data/ChaleurActes.csv` : 5 lignes à ajouter** (table existante, colonnes inchangées ; une seule version, tenue par ce lot : les 4 ci-dessous plus `ALARME_N2` 5 / 0 / vide / 1, proposée par le lot 04, R3)

| Name | points | violence | signalement | rend_recherche |
| --- | --- | --- | --- | --- |
| POLICIER_A_TERRE | 15 | 1 |  | 1 |
| DELIVRANCE | 10 | 0 |  | 1 |
| RADAR_POLICE | 5 | 0 | RADAR | 1 |
| SAC_CHAUD_REPRIS | 5 | 0 |  | 1 |

**2. `Data/Chaleur.csv` : colonnes à retirer** `zone_rayon_m`, `zone_periode_s`, `zone_sur_dernier_delit`, `zone_decalage_pct` (ancienne zone fixe), **remplacées par** la nouvelle table `Piste.csv` :

| Name | palier | delai_s | precision_mult | alerte_rayon_m | alerte_periode_s | traque_periode_s | traque_rayon_m |
| --- | --- | --- | --- | --- | --- | --- | --- |
| PALIER_1 | 1 | 20 | 2 | 0 | 0 | 0 | 0 |
| PALIER_2 | 2 | 10 | 1.5 | 0 | 0 | 0 | 0 |
| PALIER_3 | 3 | 5 | 1 | 100 | 10 | 0 | 0 |
| PALIER_4 | 4 | 2 | 0.5 | 100 | 10 | 5 | 10 |

Ligne commune `POINT_CHAUD` (même fichier, colonnes à part si plus simple) : `croissance_pied_m_s` 3, `croissance_voiture_m_s` 12, `rayon_max_m` 400, `perdu_apres_s` 90, `appels_max` 4, `appel_garde_s` 120, `fusion_s` 20.

**3. `Data/Signalements.csv` : nouvelle table** (une ligne par source)

| Name | delai_s | precision_m | repetition_s | lieu_exact | qui_recoit | quand |
| --- | --- | --- | --- | --- | --- | --- |
| ALARME_LIEU | 0 | 30 | 0 | 1 | POLICE | J1 |
| PIEGE_LIEU | 0 | 30 | 0 | 1 | POLICE | avec lot 04 |
| ALARME_VOITURE | 0 | 30 | 0 | 0 | POLICE | J1 |
| ALARME_SILENCIEUSE | 0 | 30 | 0 | 1 | POLICE | avec lot 04 |
| CAMERA_LIEU | 0 | 10 | 15 | 1 | POLICE | avec lot 04 (délai 2 s lu dans `Dispositifs.csv`, `CAMERA_*` `delai_s`) |
| VU_GARDE | 0 | 5 | 2 | 1 | POLICE | avec lot 04 |
| VU_POLICIER_IA | 0 | 5 | 2 | 0 | POLICE | J1 |
| VU_POLICIER_HUMAIN | 0 | 10 | 5 | 0 | POLICE | J1 |
| COUP_DE_FEU | 0 | 60 | 5 | 0 | POLICE | J1 |
| RAFALE | 0 | 40 | 5 | 0 | POLICE | J1 |
| TEMOIN | 15 | 50 | 30 | 0 | POLICE | avec les civils |
| TRACEUR_SAC | 0 | 30 | 0 | 0 | POLICE | avec lot 04 (répétition 30 s lue dans `Dispositifs.csv`, `BALISE` `revient_s`) |
| TRACEUR_VOITURE | 0 | 20 | 20 | 0 | POLICE | version 1 |
| CAMERA_CARREFOUR | 2 | 10 | 15 | 0 | POLICE | version 1 |
| RADAR | 0 | 250 | 0 | 0 | POLICE | avec lot 05 |
| PLANQUE_LONGUE | 0 | 150 | 120 | 0 | POLICE | J1 (L30 ; seuils `planque_longue_s` 180, `planque_sac_min` 200) |

Colonne `sans_delai_central` = 1 pour `ALARME_LIEU`, `PIEGE_LIEU`, `ALARME_SILENCIEUSE`, `CAMERA_LIEU` (L21 et fiche 04 R3 : tout piège, caméra comprise ; ni délai du palier ni précision ×palier) ; `ALARME_SILENCIEUSE` a aussi `voleur_voit` = 0. Les délais propres aux pièges (alarme silencieuse 20 s, caméra 2 s, balise toutes les 30 s) ne sont **que** dans `Dispositifs.csv` du lot 04 (L24) : plus de `crochete_delai_s` ni de `crochete_precision_mult` ici.

**4. `Data/Police.csv` : colonnes à ajouter** (ligne `POLICE`) : `places_toujours_tenues` 1, `ia_releve_s` 5, (évacuation 30 s et reprise 60 s : `Partie.csv` du lot 01, `ia_evacuation_s` / `ia_reprise_s`, L24), `releve_phase_s` 60 (L14), `voitures_palier_1..4` 0/1/2/3, `voiture_renfort_s` 20, `voiture_bloquee_retrait_s` 8, `sirene_fige_oubli_m` 30, `prime_garde_rayon_m` 10. Sens de `ia_palier_1..4` : **IA engagées** (plus « IA présentes »). Pas de `novice_delai_s` (`Partie.csv`, L24) ni de `voiture_coince_s` (`DegatsVehicules.csv`, `saisie_duree_s` 5, L7).

**5. `Data/PoliceForces.csv` : lignes et colonnes à changer**

| Name | entree_phase | armes | armure | vue_mult | reaction_plus_s | tire | menotte | intouchable_phase | prend_place | max |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| POLICE | NORMALE | (par palier : pistolet, mitraillette, pompe) | 100 | 1 | 0 | 1 | 1 | — | 1 | 7 |
| NOVICE (nouvelle) | NOVICES | PISTOLET | 50 | 0.75 | 0.5 | 1 | 1 | — | 1 | 7 |
| SWAT | **SWAT** | FUSIL_ASSAUT | 150 | 1.25 | 0 | 1 | 1 | — | 1 | 7 |
| MILITAIRE (combat, changée) | **ARMEE** | FUSIL_ASSAUT, MITRAILLEUSE | 200 | 1.25 | 0 | 1 | 1 | **BOUCLAGE** | 1 | 7 |
| BOUCLAGE (nouvelle, L15) | **BOUCLAGE** | aucune (arrête seulement, 3 m, 2 s) | — | 1.25 | 0 | 0 | 1 | BOUCLAGE | **0** | 6 (proposition) |

Tous les militaires à 44:00 : colonne `arrete_police` = 0 (L15). Vue : `vue_distance_m` 0 sur toutes les lignes, le code lit les 40 m de `Police.csv` × `vue_mult` (novice 30 m, SWAT et militaires 50 m), jamais deux fois ; de même, les colonnes `apparition_*` valent 0 ici et se lisent dans `Police.csv` (L24). Instants : aucun ici, `entree_phase` et `intouchable_phase` nomment une ligne de `PolicePhases.csv` ; `fin_partie_s` 0 (fin lue à la ligne FIN). Colonnes à retirer : `max_assaut`, `par_joueur` (assaut et anciens 16 militaires) ; `par_recherche_palier_3` 1 et `_4` 2 gardées (SWAT de chaleur, pris sur les places IA) ; `annonce_s` 300 retiré (plus de sirène à 35:00).

**6. `Data/PolicePhases.csv` : nouvelle table**

| Name | debut_s | force_ia | cle_annonce |
| --- | --- | --- | --- |
| NORMALE | 0 | POLICE |  |
| SWAT | 1200 | SWAT | SWAT |
| ARMEE | 1800 | MILITAIRE | ARMEE |
| BOUCLAGE | 2640 | MILITAIRE | BOUCLAGE |
| FIN | 2700 |  |  |
| NOVICES | -1 | NOVICE | NOVICES |

Pas de texte ni de son ici : `cle_annonce` renvoie à `Data/Interface/Annonces.csv` du lot 07 (L23). Les instants des phases n'ont qu'**une** colonne, `debut_s` ici (phases = ce lot, L25) : l'horloge du lot 01 et `PoliceForces.csv` les lisent ici (l'ancienne colonne `entree_partie_s` de `PoliceForces.csv` devient `entree_phase`, un renvoi à la phase). Tranché par L25 (phases = lot 03) : `Partie.csv` du lot 01 ne garde que `duree_s` et `convoi_s` ; la ligne FIN renvoie à `duree_s` de `Partie.csv`.

**7. Plus de `PoliceGrades.csv` ni de `PolicePrime.csv`** (retirés, L24) : grades, armoire, solde, prime, garde-fous et majorations ×1,5 / ×1,25 sont dans les tables du lot 06.

**8. `Data/PoliceService.csv` : nouvelle table, une ligne `SERVICE`** (seulement ce qui est à ce lot) : `appel_rayon_m` 50, `appel_delai_s` 120 (définition d'un appel traité), `budget_seuil_pct` 50, `operation_debut_h` 20, `operation_fin_h` 21, `operation_solde_mult` 1.5, `budget_remise_h` 6. Pas de `points_*` (barème : lot 06) ni d'`insigne_*` (`Salon.csv`, lot 06, qui porte aussi les 2 SWAT joueurs au plus) ; l'armure du SWAT joueur est celle de la ligne `SWAT` de `PoliceForces.csv`.

## (g) Le serveur décide

| Qui | Envoie | Reçoit |
| --- | --- | --- |
| Client voleur | intentions seulement (« je tire », « je maintiens E », « j'allume le radar ») | sa chaleur, son palier, sa posture, **son** point chaud (rien pour une alarme silencieuse, L21), ce qui le trahit, les annonces de phase (scanner écrit, L22), le compteur, les 3 recherchés présents |
| Client policier | intentions (« je pose une herse », « je relève les douilles », « je prends l'insigne ») | les points chauds de **tous** les recherchés, les appels radio, « Brouillage détecté », le lieu exact des alarmes, les annonces, le compteur |
| Serveur | — | tout le reste : actes, chaleur, signalements, délais, points chauds, répartition des IA, places, phases, novices, prime, points de service, insigne, **saisie à l'arrestation** (inventaire retiré sauf poche sûre, armes aux scellés, somme au compteur et au budget du jour), **armoire rendue au retour du policier** ; **refuse tout acte de vol demandé par un policier** (fouille, crochetage, braquage, vol sur un civil, vol de voiture : N3, N4 ; un sac qu'il ramasse devient une saisie) et **n'ajoute jamais de chaleur ni de statut recherché à une force de l'ordre** (N1) |

- Un client voleur **ne reçoit jamais** les cercles de la police, les appels radio ni la position d'une IA hors de sa vue (le fil du central est envoyé aux seuls policiers). Le radar du voleur : le serveur envoie au porteur et à son groupe la position des forces à moins de 150 m, **rafraîchie chaque seconde** pendant 20 s (L40), rien de plus. Les forces du bouclage de 44:00 sont des forces comme les autres pour le radar.
- Le client n'a **jamais le droit de décider** : sa chaleur, son statut recherché, un signalement, la taille d'un cercle, le nombre ou l'arme des IA, une phase, une prime, un grade, une place d'armoire, l'activation d'un insigne, la majoration d'un recherché, ce qui est saisi ou rendu (une demande du client pour garder une arme saisie est refusée) (socle J).
- Les annonces et l'heure de partie viennent de l'état des forces répliqué (déjà `AHotPointForcesEtat`) : un joueur qui arrive en cours de partie les reçoit.

## (h) Écrans et sons touchés

- **Écran du voleur** (détail : lot 07) : jauge à 4 paliers et icône de posture ; son point chaud sur la mini-carte (cercle qui grandit, pâlit, âge) ; icônes « voiture signalée », « tenue signalée », « sac à balise » ; barre d'oubli ; flash info des annonces ; bandeau de départ « Les plus recherchés » ; étiquette « n°1 » si c'est lui.
- **Écran du policier** : carte des points chauds (couleur du palier, âge) et bâtiments en alerte (lieu exact, en flash info) ; fil écrit du central (4 appels) ; « Brouillage détecté — quartier » ; étiquette rouge et rang des recherchés vus ; compteur « Voleurs 5/7 · Police 6/7 » (L17) ; état de l'insigne (« SWAT disponible à 20:00 ») ; à l'arrestation confirmée, bandeau « Saisi : 1 840 $ · 2 armes aux scellés » (texte : lot 07). Après une vie perdue, le policier n'a **pas** l'écran « Retour en jeu : choisis dans ta réserve » (M4, voleurs seulement) : il réapparaît au commissariat avec son armoire.
- **Salon, écran 10A Commissariat** (maquette TL2, 20/20) : « Les plus recherchés » (3 noms, prime, flammes), armoire selon le grade, grade et barre de points, bouton « Insigne SWAT (2 parties restantes) » à ajouter. Écran 10B Compétences : lot 06. Fin de partie du policier : solde, points, prime, malus (lot 06).
- **Sons** : grésillement court à chaque appel écrit, court signal musical de chaque flash info (table : lot 07 ; signal : chef, P4), sirène et gyrophares des voitures de police (IA et joueurs), bip court « Brouillage détecté », alarme de lieu (lot 04). **Aucune voix** (P1) : ni annonceur, ni central parlé, ni cris des policiers IA.

## (i) Essais automatiques à écrire

Chacun en solo, en réseau (serveur dédié + 2 clients) et avec un client tricheur quand il y a un échange. Preuve : capture du vrai lanceur `Tools\Jouer.bat`, regardée.

| Essai proposé | Ce qu'il vérifie | Preuve attendue à l'écran |
| --- | --- | --- |
| `HotPoint.T04b.PointChaud` | coup de feu au palier 1 → cercle de 120 m (60 m × 2) 20 s plus tard ; il grandit à 3 m/s, pâlit, disparaît à 90 s | carte de la police : le cercle apparaît, grandit, s'efface |
| `HotPoint.T04b.Paliers` | délais et précisions des 4 paliers ; zone de 100 m au palier 3 ; traque au palier 4, coupée en planque | même voleur aux paliers 1 et 4 : deux cercles côte à côte |
| `HotPoint.T04b.LieuExact` | un piège déclenché marque le bâtiment chez la police **à 0 s, à tous les paliers** (L21) ; le cercle du voleur reste à 30 m × palier ; une alarme silencieuse n'affiche rien chez le voleur | bâtiment allumé + cercle séparé |
| `HotPoint.T04b.Planque` | recherché 3 min en planque (ou sac > 200 $) → « Activité suspecte » à 150 m toutes les 2 min ; sac d'un recherché ramassé → +5 au porteur | appel radio chez le policier |
| `HotPoint.T04b.RienAuxVoleurs` | un client voleur ne reçoit aucun cercle, appel ni position d'IA hors de vue ; le tricheur qui en demande n'obtient rien | écran voleur sans carte de police |
| `HotPoint.T04b.Radio` | 4 appels au plus, gardés 2 min, fusion à 20 s | colonne des appels du policier |
| `HotPoint.Police.Places` | jamais plus de 7 forces sur les places ; 7 tenues dès le départ ; 3 voleurs → 2 novices (L12) ; un joueur qui rejoint fait partir un novice ou une IA non engagée ; IA à terre évacuée à 30 s, place reprise 60 s après | compteur « Police 7/7 » puis « 6/7 » |
| `HotPoint.Police.Engagees` | 2 / 4 / 6 / 7 IA engagées selon le palier, les autres patrouillent | IA qui convergent vers le cercle |
| `HotPoint.Police.Novices` | policier joueur éliminé → novice 90 s plus tard, pistolet, vue 30 m, annonce une fois | flash info « Des policiers novices… » et tenue stagiaire |
| `HotPoint.T07s.SwatChaleur` | avant 20:00, palier 3 → 1 place IA passe SWAT, palier 4 → 2 ; retour 90 s après la piste perdue ; jamais de SWAT hors places | un SWAT parmi les policiers, compteur à 7 |
| `HotPoint.T07s.Phases` | 20:00 SWAT, 30:00 militaires de combat (tirent, mis à terre), IA hors de vue des voleurs relevées en 60 s ; 44:00 escouade de bouclage hors places qui arrête les voleurs seulement, même avec 7 policiers joueurs ; 45:00 fin ; instants égaux à ceux du lot 01 | `HotPoint.Forces.AllerA 19:50` puis 29:50 et 43:50 : annonces et relève |
| `HotPoint.Police.Voiture` | (avec le lot 08) voiture de police IA au palier 2, poursuite ; coincé 5 s → voiture saisie, sortie à pied | voiture gyrophares derrière le voleur |
| `HotPoint.Police.Prime` | prime versée à l'arrestation confirmée seulement (menottes, « Se rendre », décor près d'une force) ; ×1,5 pour le n°1 ; refusée sous 500 $ et palier < 3, entre comptes du même groupe, à la 4e du jour ; rien par une IA | fin de partie du policier |
| `HotPoint.Police.Armoire` | l'armoire en jeu redonne le contenu choisi au salon selon le grade (grade : lot 06) ; un policier mis à terre puis revenu a tout son contenu, sans écran de réserve (M7) ; gilet volé par un voleur : rendu au policier à son retour | l'armoire en jeu |
| `HotPoint.Police.Saisie` | arrestation confirmée → tout l'inventaire du voleur retiré sauf la poche sûre, compteur +100 % du butin + 500 $, armes absentes du sol et de toute armoire, budget du jour crédité ; délivré à temps → rien saisi ; client policier tricheur qui demande l'arme saisie → refus | bandeau « Saisi » chez le policier, inventaire vide chez le voleur |
| `HotPoint.Police.Insigne` | insigne actif à 20:00 seulement, 2 au plus, consommé si en jeu à 20:00 | policier joueur en tenue SWAT |
| `HotPoint.Police.Radar` | radar allumé → « Brouillage détecté » + quartier chez tous les policiers, +5 de chaleur au porteur | message chez le policier |
| `HotPoint.T04.PoliceSansDelit` | un policier joueur, puis un policier IA, un novice, un SWAT et un militaire tirent, frappent, percutent, allument la sirène : chaleur 0, jamais recherché, aucun signalement ; une balle de policier sur un non-recherché ou un civil : 0 dégât (N1, N2) | jauge vide et aucune étiquette rouge sur le policier ; civil indemne |
| `HotPoint.L03.PoliceNeVolePas` | policier devant un point de fouille, un employé, un civil, un sac au sol, une voiture garée : E ne propose jamais « Voler », « Crocheter » ni « Braquer » ; le sac ramassé est saisi (compteur, scellés) ; client policier tricheur qui envoie la demande de vol : refusé et noté (N3) | invite E du policier, bandeau « Saisi » |
| `HotPoint.Police.Charge` | 14 clients + 7 IA (+ 6 du bouclage à 44:00), piste active : serveur à 30 mises à jour/s | relevé de mesure (pas d'image) |

## (j) Découpage en choses finies

Ordre conseillé = ordre des numéros. Heures : une session Claude Code avec Unreal, essais réseau (serveur dédié + 2 clients + client tricheur) et capture compris ; les heures de l'IA et du réseau sont comptées larges. Jalons : « 2 PC » = première partie à 2 PC (le policier joueur a besoin de la piste pour trouver le voleur) ; « 7c7 » = partie 7 contre 7 avec IA ; « salon » = salon habillé ; « montrable » = version montrable.

| n° | Chose finie | Heures | Dépend de | Jalon | Question au créateur à son essai (note sur 20) |
| --- | --- | --- | --- | --- | --- |
| 1 | Données : `Piste.csv`, `Signalements.csv`, `PolicePhases.csv`, `PoliceService.csv`, lignes et colonnes changées (CSV seulement, sans Unreal) | 2 | — | 2 PC | aucune (relue par le chef) |
| 2 | Le cœur de la piste : signalement → central → point chaud qui vieillit et se perd ; fin de la zone fixe | 14 | 1 | 2 PC | « La police te trouve-t-elle de façon juste, sans magie ? » |
| 3 | Sources J1 : alarme de lieu sans délai (L21), alarme de voiture, vu par une IA, vu par un joueur, coup de feu | 8 | 2 | 2 PC | « Chaque fois que la police arrive, sais-tu ce qui t'a trahi ? » |
| 4 | Ce que le serveur envoie au policier (points chauds, appels, lieu exact), filtré par camp ; écran : lot 07 n° 12 | 5 | 3, lot 07 n° 12 | 2 PC | « En policier, sais-tu où aller sans réfléchir ? » |
| 5 | Ce que le serveur envoie au voleur (son cercle, posture, trahisons, scanner L22) ; écran : lot 07 n° 11 | 4 | 2, lot 07 n° 11 | 2 PC | « Vois-tu clairement où la police te cherche ? » |
| 6 | Les 7 places toujours tenues, novices du départ (L12), IA engagées, patrouilles, IA à terre (L13), état des places pour le compteur | 14 | 2, lot 01 n° 1 | 7c7 | « La ville te semble-t-elle surveillée sans être injuste ? » |
| 7 | Novices de remplacement (déclenchement de l'annonce, tenue « stagiaire » : 3 choix d'assets demandés au créateur) | 5 | 6, lot 01 n° 3 (vies) | 7c7 | « L'annonce des novices se comprend-elle ? » |
| 8 | Phase SWAT à 20:00, relève en 60 s (L14), SWAT de chaleur ; anciens essais `T07s.Assaut` réécrits | 12 | 6, lot 01 n° 1 | 7c7 | « Sens-tu la pression monter à 20:00 ? » |
| 9 | Phase armée à 30:00 (militaires qui tirent) et bouclage de 44:00 (escouade hors places, voleurs seulement, L15) | 14 | 8 | 7c7 | « La fin de partie pousse-t-elle à extraire ? » |
| 10 | Police IA en voiture : **faite par lot 08 n° 15 (15a à 15c, L36), 0 h** ; ce lot donne les règles (R12) | 0 | lot 08 n° 15 | 7c7 | (question du lot 08) |
| 11 | Armoire en jeu selon le grade, rendue entière à chaque retour du policier, gilet volé rendu (M7), événements de points de service (grades, solde : faits par lot 06 n° 1, 7 et 18, 0 h) | 5 | lot 06 n° 18, lot 01 n° 3 (vies) | salon | « Ton policier progresse-t-il de façon visible ? » |
| 12 | Versement de la prime, majoration, garde-fous (L2), rang sur l'étiquette (règle : lot 06 n° 16) | 6 | lot 02 (arrestation), lot 06 n° 16, lot 08 n° 26 (groupes des 30 jours) | salon | « Avoir envie d'arrêter le n° 1, le sens-tu ? » |
| 13 | Insigne SWAT : activation en jeu à 20:00 (gain au salon : lot 06 n° 21) | 5 | 8, lot 06 n° 21 | salon | « Devenir SWAT à 20:00 est-il une vraie récompense ? » |
| 14 | Radar vu par la police : « Brouillage détecté » (écran : lot 07 n° 15) | 3 | 4, lot 05 (radar), lot 07 n° 15 | salon | « Le radar a-t-il un vrai prix ? » |
| 15 | Sources J2 : témoin, caméra de lieu, alarme silencieuse, garde, balise du sac, piège au lieu exact | 12 | 3, lot 04 | 7c7 | « Les cambriolages bien faits restent-ils discrets ? » |
| 16 | Budget du jour et opération du soir | 6 | 11, lot 08 n° 26 (service commun) | montrable | aucune (vérifiée par essai) |
| 17 | Textes du fil écrit du central (appels radio, sans voix, P1 ; les annonces en flash info : lot 07 n° 1 et 7, 0 h) | 1,5 | — | 2 PC | « Les messages se lisent-ils d'un coup d'œil ? » |
| 18 | Essai de charge : 14 joueurs + 7 IA + bouclage, piste active (banc : lot 08 n° 19) | 4 | 6 à 9, lot 08 n° 19 | 7c7 | aucune (mesure) |
| 19 | Planque longue (L30), sac chaud repris (L33), mort par le décor près d'une force signalée au lot 02 (L8) | 5 | 3, lot 02, lot 05 (sac) | 7c7 | « Peux-tu encore te cacher sans être intouchable ? » |
| 20 | Saisie vue par la police (M2) : armes aux scellés, somme au budget du jour et au point « butin repris », bandeau « Saisi » ; la saisie elle-même : faite par lot 02 (issues, M1), compteur : lot 01 (M3) | 3 | 11, 12, lot 02 (arrestation), lot 07 (bandeau) | 7c7 | « Arrêter un voleur chargé, est-ce une vraie prise ? » |
| 21 | La police fait la loi, mais ne vole pas (R13) : refus serveur de tout acte de vol à un policier (fouille, crochetage, braquage, vol sur un civil ; sac ramassé = saisie), aucune chaleur ni statut pour toutes les forces IA, balles sans effet sur un non-recherché ou un civil (avec le lot 02) ; essais `HotPoint.T04.PoliceSansDelit` et `HotPoint.L03.PoliceNeVolePas` ; voiture garée : lot 08 n° 35 | 4 | — ; balles : lot 02 n° 3 (tir) | 2 PC | « En policier, sens-tu que tu fais la loi sans pouvoir voler ? » |

Total : **132,5 heures** (dont 0 h pour la n° 10 ; 128,5 avant la section N, + 4 h pour la n° 21). Prêts tout de suite sans attendre personne : n° 1 et n° 17 (sans Unreal), puis n° 2 dès que n° 1 est fait.

## (k) Risques

- **La piste n'existe pas encore** alors qu'elle porte l'identité du jeu : tant que `DonnerLaZone` donne une position fixe, chaque essai de police juge autre chose que la règle. C'est le n° 2, à faire avant tout réglage de police.
- **Trop d'indices** : chaque source s'ajoute une par une et se mesure (une partie de test par source) ; sinon la police devient omnisciente, le grand reproche fait à *GTA V* (JEU-piste).
- **7 IA en permanence** sur le serveur : coût à mesurer (n° 18) ; `HotPoint.T07s.Charge` était déjà rouge (habillage de 4,2 à 4,6 ms, 13/11).
- **Police IA en voiture** : construite par le lot 08 en trois morceaux (12 h + 20 h + 14 h, L36), sur DriftVehicleKit ; si la poursuite est notée moins de 14/20, la version 1 garde la police IA à pied et une fuite en voiture n'a contre elle que les policiers joueurs et la voiture saisie (L7).
- **Garde-fous de la prime** (L2) : « jamais entre comptes du même groupe depuis 30 jours » demande l'historique des groupes, qui n'existe qu'avec Nakama (lot 08) ; avant, aucune prime n'est ouverte à un joueur extérieur (L35).
- **Escouade de bouclage hors places** (L15) : 6 agents de plus à 44:00 (nombre proposé, non vérifié) ; coût serveur mesuré au n° 18.
- **Budget du jour** : demande un service commun hors partie (lot 08) ; s'il tarde, il se garde au profil seul, sans effet sur le jeu. Le seuil de 50 % a été pensé avec 90 % saisis : à 100 % (M2), il s'atteint un peu plus vite ; à vérifier avec le simulateur de l'économie (lot 05, 05.1).
- **Point ouvert M2 (question au créateur)** : à la mort, ce que portait le voleur **tombe au sol 4 min** (proposition : un voleur le prend, un policier le saisit, 50 % au compteur) ou **disparaît** (ses mots : rien pour personne, la mort ne nourrit ni le compteur ni le budget du jour). Ce lot est écrit pour les deux : seuls R10, le budget du jour et l'essai `HotPoint.Police.Saisie` changent d'une ligne. Avec « tombe au sol », risque d'un policier qui campe le tas au lieu de chasser (il ne garde rien : armes aux scellés).
- **Tests d'aujourd'hui sur l'ancienne horloge** (`HotPoint.T07s.Assaut` vérifie 35:00, 40:00 et 12 SWAT) : ils deviennent faux et doivent être réécrits avec le n° 8, pas désactivés.
- **Confusion des mots « brouillage »** : radar (« Brouillage détecté ») et sabotage du relais (« Panne du relais radio ») doivent garder deux textes différents.

Objections tranchées par le socle : bouclage « voleurs comme policiers » (**tranché : L15**, voleurs seulement, hors places) ; IA jamais réapparue qui ne passe pas SWAT (**tranché : L14**, relève dans les 60 s hors de vue des voleurs) ; aucun bouclage avec 7 policiers joueurs (**tranché : L15**, le bouclage a lieu). **Objection au socle B (novices)** — un relecteur note qu'abattre les policiers joueurs reste rentable : leurs places passent à des novices plus faibles qu'un humain ou qu'une IA normale. L32 ferme le campement du commissariat, et chaque policier à terre coûte +15 de chaleur, mais l'envie de « vider » la police reste. Proposition au QG : un novice qui remplace un policier **joueur éliminé** a les réglages d'une IA normale (seuls le nom, la tenue et l'annonce changent) ; les réglages affaiblis restent pour les novices du départ (moins de 5 voleurs, L12). Le socle B est gardé dans R6 en attendant le QG.

## (l) Contradictions avec GAME_DESIGN.md

Propriétaires des passages (L25) : places, novices et phases = ce lot ; « Évoluer » et §7 point 5 = lot 06 ; §12 « Matchmaking » = lot 01 (départ). Si une autre fiche propose un texte pour un passage de ce lot, celui-ci fait foi.

**1. §1, puce « SWAT et militaires »** — actuel : « PNJ, jamais jouables […] (12 au plus en même temps pendant l'assaut) […] Les militaires n'entrent qu'à 44:00, ne tirent pas et ne peuvent pas être vaincus ». Remplacer par :
> - **SWAT et militaires** : ils prennent les places de force de l'ordre tenues par l'IA (7 places au plus à la fois, joueurs compris). **20:00** : « Le SWAT entre en ville », les places IA passent au SWAT IA (fusil d'assaut, armure 150, bouclier), celles en patrouille hors de vue des voleurs dans les 60 s ; un policier joueur qui a un **insigne SWAT** peut devenir SWAT (2 au plus par partie). **30:00** : « L'armée boucle la ville », les places IA passent aux **militaires de combat** (armure 200, fusil d'assaut ou mitrailleuse) : ils tirent sur les voleurs « armés », menottent les autres et peuvent être mis à terre. **44:00** : « Bouclage : l'armée arrête tous les voleurs » : les militaires deviennent invincibles, une escouade de bouclage entre **en plus des 7 places**, et tous arrêtent **les voleurs** qu'ils atteignent (à moins de 3 m pendant 2 s) ; les policiers ne sont pas arrêtés. Le bouclage a lieu même avec 7 policiers joueurs. Les militaires ne sont jamais jouables. Détail : `TASKS/PRODUCTION-AAA/03_chaleur-police.md`.

**2. §3, tableau des camps, ligne « Aide de l'ordinateur »** — actuel : « Policiers IA à pied à la place des policiers humains qui manquent (une IA qui conduit en poursuite est trop difficile à faire) ». Remplacer la case par :
> **Policiers IA** à pied (en voiture si l'essai de poursuite de l'IA atteint 14/20) sur toutes les places de police sans joueur ; un policier éliminé est remplacé par un **novice** IA

**3. §3, puce « La police est complétée par l'ordinateur »** — actuel : « Leur nombre et leur équipement suivent la chaleur […] ne dépassent jamais le nombre de places de police libres […] ». Remplacer par :
> - **Les 7 places de force de l'ordre sont toujours tenues dès 0:00** : chaque place sans joueur est tenue par un policier IA (créateur, 15/11) ; avec moins de 5 voleurs, les places au-delà de « voleurs + 2 » sont des **novices**. La **chaleur** décide combien d'IA sont **engagées** sur les points chauds (2 / 4 / 6 / 7 selon le palier le plus haut) ; les autres patrouillent. Un joueur qui rejoint la police prend la place d'une IA. Une IA mise à terre est relevée en 5 s ou évacuée à 30 s, sa place revient 60 s plus tard. Un policier joueur éliminé est remplacé par un **novice** après 90 s, annoncé à tous : « Des policiers novices ont été déployés ». SWAT et militaires prennent ces mêmes places (section 1). Les **vigiles et gardes postés** des lieux ne prennent pas de place.

**4. §3, « Police, SWAT et militaires »**, tableau (lignes SWAT et Militaires) et puces « SWAT IA », « Militaires » — actuel : « SWAT : IA, paliers 3 et 4, puis assaut à 40:00 » ; « 6 au plus […] 12 au plus pendant l'assaut […] Ils s'ajoutent aux 7 places » ; « Ils n'entrent qu'à 44:00 ». Remplacer le tableau par :
> | Force | Qui | Quand | Équipement (hypothèses) |
> | --- | --- | --- | --- |
> | Police | joueurs et IA (novices compris) | dès le départ | pistolet, mitraillette, fusil à pompe |
> | SWAT | IA ; **2 joueurs au plus** avec un insigne | paliers 3 et 4 avant 20:00 (sur les places IA), toutes les places IA dès 20:00 | bouclier, fusil d'assaut, armure 150 |
> | Militaires | **IA seulement** | 30:00 (combat, sur les places) ; 44:00 invincibles + escouade de bouclage hors places | fusil d'assaut ou mitrailleuse, armure 200 |
>
> et les puces par :
> - **SWAT IA** : avant 20:00, 1 place IA passe SWAT par voleur au palier 3 et 2 par voleur au palier 4, jamais au-delà des 7 places ; elle redevient police 90 s après la perte de la piste. Dès 20:00, toutes les places IA passent SWAT. Tout policier et tout SWAT porte « POLICE » dans le dos.
> - **Insigne SWAT** : texte du lot 06 (son nouveau point 7 de la section 7) ; ajouter : un service ne compte qu'avec une arrestation confirmée ou un appel radio traité.
> - **Militaires** : jamais jouables. Militaires de combat à 30:00 sur les places IA ; à 44:00, invincibles, ils arrêtent les voleurs seulement (section 1).
>
> La puce « Évoluer » : texte du lot 06 (l) 2 (kit « équipe de braqueurs » gardé ; le kit « intervention » est retiré, L6).

**5. §5, « La chaleur », puce « Fixe le nombre et l'équipement des policiers IA »** — actuel : « … Aux paliers 3 et 4 s'ajoutent des escouades SWAT IA, hors places de police (section 3). » Remplacer cette dernière phrase par :
> Aux paliers 3 et 4, des places IA passent au **SWAT** (1 puis 2 par voleur), sans jamais dépasser les 7 places (section 3). Ramasser le sac d'un recherché donne +5 de chaleur ; une planque occupée plus de 3 min par un recherché, ou avec plus de 200 $, donne toutes les 2 min un signalement « Activité suspecte » au quartier.

**6. §5, « Le central », puce « Prime (version 1) »** — actuel : « apparaît au palier 3, monte avec le temps passé aux paliers 3 et 4 et le butin porté, partagée entre les policiers qui arrêtent ». Remplacer par (même règle que le lot 06, L2) :
> - **Prime** : +250 $ par extraction réussie, plafond 5 000 $, remise à 0 à l'arrestation confirmée, inchangée par une mort. Versée **seulement à l'arrestation confirmée**, jamais par une mort, en argent propre, partagée entre les policiers joueurs qui ont menotté ou gardé ; majorée ×1,5 pour le n° 1 et ×1,25 pour les n° 2 et 3 des recherchés présents. Versée seulement si le voleur portait au moins 500 $ au menottage ou était au palier 3 ou plus dans les 2 dernières minutes ; jamais entre deux comptes qui ont joué dans le même groupe depuis 30 jours ; 3 primes par jour au plus par policier.

**7. §5, « Le central »** — ajouter deux puces :
> - **Alertes de lieu** (alarme, piège, alarme silencieuse) : sans délai du central, au lieu exact, à tous les paliers ; le délai du palier ne vaut que pour les autres sources. L'alarme silencieuse n'affiche rien chez le voleur ; seul le voyant du boîtier passe au rouge.
> - **Scanner du voleur** (écrit, comme le fil du central ; aucune voix) : il ne reçoit que les annonces de phase et l'état de sa propre recherche (palier, piste perdue), jamais un appel radio ni un mouvement de patrouille.

**8. §7, point 5 « Les plus recherchés »** — texte du lot 06 (l) 5 ; ce lot demande seulement d'y garder : « en jeu, l'étiquette rouge d'un recherché vu porte son rang ; aucune position n'est jamais donnée (créateur, 15/11) ».

**9. §16, ligne « Renforts de police »** — actuel : « Devenu les escouades SWAT IA (section 3, 08/11) ». Remplacer la case « Proposition actuelle » par :
> **Remplacé le 15/11** : plus aucun agent hors des 7 places, sauf l'escouade de bouclage de 44:00 ; la chaleur fait passer des places IA au SWAT (sections 3 et 5).

**10. §16, ligne « Commissariat, receleur et cote du jour »** — actuel : « […] budget du jour commun alimenté par les saisies (opération du soir à un seuil) ». Ajouter après « opération du soir à un seuil » :
> (chiffres du 15/11 : opération du soir de 20 h à 21 h, solde ×1,5, quand les saisies du jour atteignent 50 % des dollars extraits ; grades et armoire : lot 06 ; `TASKS/PRODUCTION-AAA/03_chaleur-police.md`)

**11. §12, « Matchmaking »**, « la police totale est de **voleurs + 2** (7 au plus) » : retiré (L12) ; texte du lot 01 (l) 13.

**12. §7 point 3 (armoire du policier) et §9 (arrestation)** — ce qui est perdu ou gardé par le voleur (« 10 % gardés et armes équipées » retirés) : texte du lot 02 (M1, M2). Ce lot demande seulement d'ajouter au §7 point 3 :
> La règle de perte des voleurs (mort ou arrêté : tout ce qu'il porte, sauf la poche sûre) **ne vaut pas pour le policier** : il retrouve son armoire à chaque retour en jeu (proposition du chef, socle M7, 15/11). À l'arrestation confirmée, la police saisit tout ce que porte le voleur (100 %) ; les armes vont aux scellés, jamais dans une armoire.

**13. §3 tableau des camps, case « Outils » (police), §5 « La chaleur », §8 « Les policiers ne prennent pas le statut « recherché » » et « Ses armes et outils ne touchent pas un non-recherché »** (N1 à N3, ce lot propriétaire ; voitures N4 et N5 : lot 08 ; nourriture N6 : lot 04) — texte exact dans `92_POUR-LE-QG.md` (remplacements et sous-section « La police fait la loi, mais ne vole pas ») ; ce lot demande d'y garder : « aucune force de l'ordre ne prend de chaleur ni le statut recherché ; ses balles ne blessent ni un non-recherché ni un civil ; un policier ne vole rien : ce qu'il ramasse est une saisie pour son camp ».

## (m) `03.21` « la police fait la loi, mais ne vole pas » : méthode écrite avant le code (Développement, 10/12, J2 étape 4)

- **Skills** : `ue-networking` — le serveur seul décide : chaque refus se fait dans la fonction serveur (`Interagir`, `DebutMaintien`, tir), jamais seulement dans l'invite du client ; le client tricheur qui envoie la demande quand même est refusé et noté. (Les deux autres skills de la tâche s'annoncent à son début.)
- **Relevé du code (10/12)** — déjà refusé à un policier : fouille, crochetage, forçage (`HotPointObjectif.cpp:108`, invite seulement), braquage du gérant (`HotPointCommerce.cpp:1327`), vol d'article (`HotPointCommerceObjets.cpp:222`, `HotPointCommerce.cpp:1647`), distributeur et banque, vol sur un civil (`HotPointCivil.cpp:355` et `:364`) ; sac ramassé = saisie déjà faite (`HotPointSacAuSol.cpp:390-442`) ; chaleur et recherché excluent déjà la police (`HotPointChaleur.cpp:194`, `HotPointCrimes.cpp:104`). Camp lu par `AHotPointEtatJoueur::De(A)->GetEquipe()` (attention : `HotPointVille::EstBandit` compte un personnage sans camp comme bandit).
- **À faire (une seule mise en œuvre)** :
  1. objectif de lieu : refus serveur aussi dans `DebutMaintien` / `Interagir` (`HotPointObjectif.cpp:127`, `:150`), et non plus seulement dans l'invite (N3) ;
  2. voiture garée : `AHotPointVoiture::DonnerInfoInteraction` (`HotPointVoiture.cpp:1344`) ne propose plus « Voler » à un policier et `Interagir` (`:1377`) refuse si la voiture est garée et le demandeur policier (le chemin du pack, `VerifierCamp`, le fait déjà) ; une voiture de police reste montable ;
  3. vitre (`CasseVitres.cpp:72`) : refusée à un policier (casser pour voler est un vol) ;
  4. balles : dans `UHotPointArmes::ServeurDemandeTirer_Implementation`, avant l'application des dégâts (`HotPointArmes.cpp:1546`), dégâts à 0 si le tireur est policier et la cible un civil ou un joueur non recherché (impact visible, aucun dégât) ;
  5. tout refus d'une demande serveur est écrit au journal (« refusé : policier »).
- **Les trois questions** : abus — un voleur non recherché colle un policier pour le gêner : il devient recherché au premier délit, et la police peut toujours l'arrêter dès qu'il l'est ; le perdant — un civil ou un voleur sans délit ne meurt jamais d'une balle de police, la police n'a aucune règle cachée ; identité — oui, « la police fait la loi, le voleur vole » (créateur, 15/11).
- **Essais** : `HotPoint.T04.PoliceSansDelit` (policier joueur et IA : aucun crime ni chaleur ni recherché, quoi qu'il fasse) et `HotPoint.L03.PoliceNeVolePas` (chaque acte de vol demandé par un policier, y compris par un client tricheur qui saute l'invite : refusé ; balle de policier sur un civil et sur un voleur non recherché : 0 dégât ; sur un recherché : dégâts normaux) ; puis essai réseau dédié + 2 clients (tir), port 17777.
- **Fait (Développement, 10/12 soir)** — skills : `ue-networking` (refus dans la fonction serveur, jamais seulement dans l'invite) et `ue-networking-replication` (`HasAuthority` revérifié dans `Interagir`, le client tricheur est refusé et noté au journal).
  - **Code** :
    - balles : une seule règle `UHotPointArmes::BalleDePoliceSansEffet(Tireur, Victime)` (policier = état de joueur Police ou pion d'un policier IA ; victime civile ou voleur non recherché → 0 dégât), appliquée aux deux chemins de tir (arme `ServeurDemandeTirer`, joueur du pack `HotPointJoueurPack.cpp`, sans marque de touche) ;
    - voiture : `AHotPointVoiture::PolicierSansVoitureDePolice`, refus dans l'invite et dans `Interagir` (sortir un conducteur reste permis) ;
    - vitre : refusée à un policier (invite, et `Interagir` revérifie l'invite côté serveur) ;
    - fouille : refus serveur dans `DebutMaintien`.
  - **Essais** : `HotPoint.T04.PoliceSansDelit` et `HotPoint.L03.PoliceNeVolePas` verts. Le lot T04, L02, L03, T05, T06a, T08a, T08c et T07s donne 99 verts. `T05b.Pistolet` est adapté à la règle : un policier tire sur un voleur non recherché (aucun dégât), puis sur un recherché (touché). `T07s.Tables` est vert après `Atelier.CreerTablesPolice` (`DT_PoliceCommissariat_Points` verrouillée par `git lfs lock`, 47 lignes, locale : quota LFS). `T04c.Reseau` a échoué une fois sur le ruban (sans lien), puis il est vert relancé seul.
  - **Réseau** : serveur dédié + 2 clients, port 17777 : 2/2 joueurs, 78 tirs acceptés entre voleurs, 0 « sans effet » (aucun tir honnête perdu ; `Saved/Claude/TJ1/L03_reseau_tir`).
  - **Pas vérifié** : la vitre en vrai jeu (sa cible n'existe qu'avec le monde de la casse) ; un policier IA qui tire sur un civil (règle commune, non mise en scène).

## (n) `03.2` cœur de la piste : méthode écrite avant le code (Développement, 10/12 au soir, J2 étape 4)

- **Skills** : `ue-networking`. Le serveur seul signale et traite. Chaque joueur ne reçoit que ses points, par son canal privé `AHotPointPisteJoueur`, déjà en place.
- **Relevé (sans Unreal)** :
  - le cœur de la piste existe : `Piste/HotPointPiste.cpp`, 774 lignes venues de l'atelier B (signalement → central → point chaud → piste perdue), avec son essai `Piste/Tests/HotPointTR1PisteTest.cpp` ;
  - il est allumé (`Data/Partie/Partie.csv` `regles_actives` 1) ;
  - ses tables existent : `Piste.csv`, `PisteReglages.csv` et `Signalements.csv` (17 sources).
- **Ce qui manque** :
  1. Seules deux sources l'alimentent : piège (`HotPointPiege.cpp:350`) et médecin (`HotPointReanimation.cpp:342`). Aucun coup de feu, aucune alarme de voiture ou de lieu, et aucun « vu par un policier ».
  2. L'ancienne zone fixe tourne toujours (`UHotPointChaleur::DonnerLaZone`, `HotPointChaleur.cpp:364`, toutes les `zone_periode_s`). C'est elle qui nourrit la police IA (`UHotPointPolice::SurZoneRecherche` par `OnZoneRecherche`) : la police reçoit donc une position à période fixe, ce que R2 interdit.
- **Une seule mise en œuvre** :
  1. **Pont des crimes** dans `UHotPointPiste`, branché sur `OnCrime` : la colonne `signalement` de `ChaleurActes.csv` (COUP_DE_FEU, RAFALE…) devient `ServeurSignaler` au lieu du crime. Pas de nouvelle table : la donnée existe déjà. `OnVoitureVolee` devient ALARME_VOITURE au lieu de la voiture. L'alarme d'un lieu (`AHotPointLieu`, alarme déclenchée) devient ALARME_LIEU, au lieu exact.
  2. **Vu par la police** : quand la jauge d'un policier IA est pleine, VU_POLICIER_IA (la répétition de 2 s est déjà dans la table). VU_POLICIER_HUMAIN viendra avec l'étiquette rouge du lot 07, pas maintenant.
  3. **Fin de la zone fixe** : quand la piste existe, `DonnerLaZone` ne donne plus rien. `OnSignalementTraite` ou la zone de palier de la piste publient `DiffuserZoneRecherche(point chaud : centre, rayon actuel)`, si bien que la police IA garde son entrée sans changer. Quand la piste est éteinte (`regles_actives` 0), l'ancienne zone reste en repli.
  4. Ensuite, les colonnes `zone_*` de `Chaleur.csv` seront retirées, mais pas tant que le repli existe. Je le note, sans y toucher maintenant.
- **Les trois questions** :
  - **Abus** : tirer en l'air loin pour attirer la police. Le coup de feu dit où l'on a tiré, avec un point chaud qui vieillit et la répétition à 5 s ; la police y trouve une piste vraie, ce qui coûte de la chaleur au tireur. C'est une feinte permise, comme dans *Payday 2*.
  - **Perdant** : un voleur ne se fait trouver que par une source réelle qu'il peut voir, son propre point chaud. Plus de position offerte toutes les N secondes.
  - **Identité** : « le point chaud, c'est toi », oui.
- **Essais** :
  - `HotPoint.L03.PisteSources` : un tir au pistolet fait un signalement COUP_DE_FEU au lieu du crime, puis un point chaud police après le délai du palier ; une voiture volée donne ALARME_VOITURE ; un policier qui tire ne donne rien (N1) ; aucune zone de recherche avant le premier signalement ; zone diffusée = point chaud ; piste perdue au bout de 90 s.
  - Puis les essais voisins `HotPoint.TR1`, `HotPoint.T04`, `HotPoint.T07s` et `HotPoint.T05`, et l'essai réseau dédié + 2 clients (port 17777) : le voleur voit son point, le policier le sien.
- **Résultats du 10/12 au soir (Développement)** :
  - **Branché** :
    - `UHotPointPiste::SurCrimeCore` : un crime devient la source de sa colonne `signalement` (ChaleurActes.csv), et l'alarme d'un lieu devient ALARME_LIEU ;
    - `SurVoitureVoleeCore` : une voiture volée devient ALARME_VOITURE, en voiture ;
    - `AHotPointPolicierIA::Voir` : un voleur vu, jauge pleine, devient VU_POLICIER_IA ;
    - `UHotPointChaleur::DonnerLaZone` se tait **pendant une partie jouée** (`UHotPointPartie::EstJouee`).
  - **Correction après le premier passage** : couper la zone dès que la piste existait vidait la ville de police hors partie (T07a, T07s : 0 policier IA, car le central n'avait aucune zone). Hors partie (jeu libre, salon), la piste refuse tout signalement : l'ancienne zone y reste donc le repli.
  - **Essais** : `HotPoint.L03` (dont PisteSources), `TR1` (dont `TR1.Reseau` : le voleur reçoit son point sans le lieu, le policier le lieu), `T04`, `T05`, `T07` : **129 verts, 0 échec** (`Saved/Claude/L03/piste/tests.log`).
  - **Non vérifié** :
    - dans PisteSources, le voleur du banc n'a pas d'`AHotPointEtatJoueur` : « aucune zone avant le premier point chaud » ne prouve donc pas à lui seul le silence de `DonnerLaZone` en partie ;
    - aucune partie jouée à la main ;
    - VU_POLICIER_HUMAIN attend l'étiquette rouge du lot 07 ;
    - les colonnes `zone_*` de Chaleur.csv sont gardées pour le repli.
  - **Essai réseau** (serveur dédié et 2 clients, port 17777, 100 ms de retard, `Saved/Claude/TJ1/dedie_piste`) :
    - 66 tirs acceptés, 0 refusé : aucun tir honnête perdu ;
    - sur la vraie carte, le serveur a transformé les tirs en signalements COUP_DE_FEU et RAFALE (traités dans 20 s au palier 1, 10 s au palier 2), regardés dans le journal.

## (o) `03.3` sources J1 : méthode écrite avant le code (Développement, 10/12 au soir)

- **Déjà fait en 03.2** : coup de feu et rafale (par `ChaleurActes.csv`), alarme de voiture, vu par une IA, alarme de lieu (sans délai, L21).
- **Ce qui manque** (une seule mise en œuvre, côté serveur, dans `UHotPointPiste`) :
  1. **Le nom du lieu sur l'alarme** : `FHotPointCrime` reçoit `FName NomLieu` (vide par défaut), rempli par `AHotPointLieu::DiffuserCrimeLieu`. La piste le met dans `S.Lieu`, la police voit ainsi le bâtiment, et le voleur non (déjà filtré).
  2. **Vu par un policier joueur** (GD §5, ligne « étiquette rouge 1 s ») : à chaque pas de partie, pour chaque policier joueur vivant et chaque voleur recherché :
     - les conditions : distance ≤ `vu_humain_portee_m` 50 (GD §8) ; dans le cône de son regard (rotation de contrôle) ≤ `vu_humain_demi_angle_deg` 45 (écran de 90°) ; un tracé de visibilité des yeux du policier à la poitrine du voleur, sans obstacle ;
     - si c'est tenu `vu_humain_duree_s` 1 s, on envoie VU_POLICIER_HUMAIN, que la table répète toutes les 5 s ;
     - les chiffres vont dans `PisteReglages.csv`.
  3. **Planque longue** (L30) : la piste note l'heure d'entrée en planque. Si l'occupation dépasse `planque_longue_s` 180 et que le voleur est recherché ou porte un sac de plus de `planque_sac_min` 200 $ (`UHotPointSac::GetValeurButin`), elle envoie PLANQUE_LONGUE au lieu de la planque, à 150 m et toutes les 120 s (Signalements.csv).
  - La description (voiture, tenue) est réservée au jeu complet (GD §217) : pas en J1. Ce qui a trahi le voleur, c'est la `Source` du point, déjà envoyée au voleur. Son affichage relève du lot 07.
- **Les trois questions** :
  - **Abus** : un tricheur ment sur sa rotation de regard. Le serveur ne croit que la distance et la ligne de vue, qu'il calcule lui-même ; le mensonge élargit seulement le cône, jamais au-delà de 50 m ni à travers un mur. Le gain est faible, et la règle est notée.
  - **Abus** : rester en planque pour toujours. C'est justement ce que punit L30.
  - **Perdant** : le voleur trouvé sait pourquoi (« Vu par un policier », « Activité suspecte »), jamais « le jeu triche ».
  - **Identité** : la police trouve par des yeux et des bruits réels, comme dans *Hunt* et *Payday 2*.
- **Essais** (ajoutés à `HotPoint.L03.PisteSources`) :
  - l'alarme d'un lieu porte son nom chez la police et pas chez le voleur ;
  - policier face au voleur à 20 m pendant 1 s : un point ; de dos : rien ; derrière un cube (mur) : rien ; à 60 m : rien ;
  - planque d'un recherché : rien à 179 s, un signal à 181 s, un autre 120 s plus tard ; un non-recherché au sac de 100 $ : rien.
  - Puis `L03`, `TR1`, `T04`, `T05`, `T07`, et l'essai réseau dédié (17777).
- **REPRISE 03.3 (arrêt du 10/12 au soir)** : le code est écrit mais **jamais compilé**. Il est mis de côté dans `D:\Hot Point\HorsProjet\reprise_03.3_non_compile.patch`, et les fichiers du dépôt sont revenus à l'état vert de 97dc3421b.
  - **Contenu du correctif** : `FHotPointCrime::NomLieu`, `UHotPointPiste::SourcesDuPas` / `PolicierVoit`, 5 réglages de `PisteReglages.csv`, et les essais `L03.PisteLieu`, `L03.PisteVuPolicier`, `L03.PlanqueLongue`.
  - **Pour reprendre** :
    1. `git apply "D:\Hot Point\HorsProjet\reprise_03.3_non_compile.patch"` ;
    2. prendre la file, compiler, puis passer `L03`, `TR1`, `T04`, `T05` et `T07`, et l'essai réseau (`essai_serveur_dedie.ps1 -Deroule tir -Port 17777 -Retard 100`) ;
    3. points à surveiller : le mur de l'essai (un cube posé en jeu bloque-t-il le tracé dans le monde d'essai ?) et la répétition de 120 s de la planque, à la limite exacte.

## (p) `03.3` FAITE (Développement 4, 11/12)

- Correctif de reprise appliqué, compilé du premier coup (55 s). **Verts** : `HotPoint.L03.*` (PisteLieu, PisteSources, PisteVuPolicier, PlanqueLongue, PoliceNeVolePas), TL1 + TR1 (80), T04 + T05 + T07 (50), 0 rouge.
- **Réseau** (serveur dédié + 2 clients, port 17777, 100 ms / 1 %, 2 joueurs sur 2, `Saved/Claude/TJ1/dedie_piste_033`) : 66 tirs acceptés, 0 refusé ; le serveur a signalé COUP_DE_FEU puis RAFALE (palier 1, traité dans 20 s) dans son journal, regardé.
- **Skills utilisés** : `ue-networking` (le serveur décide : vu par un policier et planque calculés côté serveur seulement, rien envoyé par le client ; essai à 100 ms / 1 % avant « fait »), `ue-networking-replication` (`NomLieu` ajouté à la structure du crime côté serveur, pas de propriété répliquée nouvelle ; aucun RPC ajouté), `ue-gameplay-framework` (état de partie lu depuis le GameMode / PlayerState du serveur, pas du client).
- **Pas vérifié** : « vu par un policier » et « planque longue » ne sont prouvés que par les essais automatiques (cube comme mur, horloge simulée) ; l'essai réseau de ce soir n'a joué que le tir. Pas de capture (calcul serveur sans image). Étiquette rouge à l'écran : lot 07.

## (q) `03.4` et `03.5` (reste) — ce que voient le policier et le voleur : méthode et décisions (Claude chef, 17/12 au soir)

Déjà fait le 17/12 (fiche 07 (t)) : cercles des points chauds, « REPÉRÉ : ce qui t'a trahi », fil « CENTRAL ». Ce passage ajoute le reste des n° 4 et 5 de (j) (et des n° 11-12 de la fiche 07), d'après GAME_DESIGN §5 :
- **Voleur** : sous « CHALEUR », s'il est recherché, sa **posture** (« RECHERCHÉ · ARMÉ : LA POLICE TIRE » en rouge, « RECHERCHÉ · À INTERPELLER » en ambre) et la barre **« Se faire oublier »** (bleu clair). Un **arc autour du viseur**, tourné vers le policier IA qui le repère, se remplit avec la jauge (jaune → rouge). Repères : *Hitman* (jauge de repérage directionnelle), *Far Cry* (flèche de détection), *GTA V* (étoiles qui clignotent).
- **Police** : à la place de la chaleur, « RECHERCHÉS EN VILLE » et leur nombre, puis 3 noms au plus ; une **alarme de lieu (L21)** s'écrit en grand sous le bandeau, 6 s (`alerte_lieu_s` de `PisteReglages.csv`), seulement si elle a moins de 3 s (jamais une ancienne à l'arrivée).
- **Réseau (le serveur décide)** : la posture (`bArme`) et la place du policier qui repère (`SourceReperage`) vont dans l'état du joueur, **à lui seul** (`COND_OwnerOnly`) ; le central les écrit à chaque image avec les jauges (`UHotPointPolice::EcrireJauges`). La posture part tout de suite (`ForceNetUpdate`). Les noms des recherchés : statut déjà envoyé à tous.
- **Trois questions** : *abus* — l'arc montre au voleur où est un policier IA qui le voit déjà : il ne dit rien des autres ; un policier humain n'a pas d'arc (GD §5 : la jauge est celle de l'IA). *Perdant* — le voleur sait pourquoi la police tire (« ARMÉ ») ou le plaque, et d'où il a été vu. *Identité* — la ville réagit et on le voit (*le point chaud, c'est toi*).
- **Preuves prévues** : `HotPoint.T07a.Reseau` vérifie chez l'invité la place du policier (< 1,5 m) et la posture « armé » reçue ; essais TL1/TR1/L03/T07a ; réseau 100 ms / 1 % ; image du vrai lanceur.
- Skills utilisés : `ue-networking` (règle appliquée : le serveur décide, le client affiche ; propriété répliquée au seul propriétaire pour ce qui ne regarde que lui ; `HotPointEtatJoueur`), `ue-ui-umg-slate` (règle appliquée : dessin Slate dans le même `OnPaint`, aucun widget créé à chaque image ; `HotPointInterfaceJeu.cpp`).
- **Résultat (17/12, 23 h 40)** : fait. Essai réseau `essai_serveur_dedie.ps1 -Deroule ecrans` (100 ms / 1 %, `Saved/Claude/TJ1/ecrans0345e`) : chez le voleur « CHALEUR 26 », « ARMÉ : LA POLICE TIRE », barre d'oubli qui monte, arc de points à droite du viseur (repérage 0,6 venu de sa droite), puis la police IA l'a vraiment abattu (il était armé) ; chez le policier « RECHERCHÉS EN VILLE 1 » + nom et « ALARME : BIJOUTERIE DU CENTRE » en grand. Journal client « ETAT ECRAN » : ce que chaque client reçoit. Captures regardées.
- **Piège trouvé** : les lignes de Slate (`MakeLines`) de l'arc ne se voyaient pas sur l'image alors que le dessin passait (journal) ; l'arc est fait de petites boîtes, comme les panneaux.
- **Pas vérifié** : un vrai policier IA qui repère le joueur en partie normale (l'essai réseau écrit le repérage à la main ; T07a, lui, le fait par un vrai policier IA) ; les noms affichés sont ceux du PC tant que le joueur n'a pas de pseudo.
- **Essais** : T07a 6/6 (2e passe) ; à la 1re passe, `T07a.Arrivee` (ronde des policiers dans la zone, non touché ici) a échoué une fois puis réussi : essai instable à surveiller.
