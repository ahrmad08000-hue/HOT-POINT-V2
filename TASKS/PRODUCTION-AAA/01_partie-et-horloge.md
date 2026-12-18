# 01 — Partie et horloge

> Session Production, agent du lot 01, 15/11/2026 vers 18 h 30. Lu : `IDEES-CREATEUR-1511-pour-le-QG.md` (entier), `_SOCLE-COMMUN.md` (entier), `00_VISION.md`, `GAME_DESIGN.md` §1, §3, §6 (mise à terre), §7 (point 6), §8, §9, §10, §12, §14, §16 ; `TL2-salon-maquette.md` §4, §5, §8.8, §8.9 ; `T07s-swat-militaires.md` ; `T08a-arrestation.md` (en-tête) ; `JEU-serveurs.md` ; `JEU-COMPLET.md` §5.5 à §5.12 ; `BILAN-1411` §2 ; `_INDEX.md` ; `Data/Police.csv`, `PoliceForces.csv`, `Salon.csv`, `Sante.csv`, `Arrestation.csv`, `Sac.csv`, `VilleNeuve/Lieux_VilleNeuve.csv` ; code par `graphify` puis lignes trouvées.
>
> **Corrigée le 15/11 au soir** après la relecture adverse : alignée sur la section L du socle (L1 à L41), qui prime sur tout le reste. Les renvois « L<n> » donnent la décision suivie.
>
> **Corrigée le 15/11 après 19 h 49** : alignée sur la section **M** du socle (M1 à M11, règle du créateur sur ce qu'on perd et le retour en jeu), qui **prime sur L** et sur A à K. Les renvois « M<n> » donnent la décision suivie.
>
> **Corrigée le 15/11 après 23 h 20** : alignée sur la section **P** du socle (verdict du créateur sur le son : aucune voix, annonces en flash info, musique faite par le chef), qui prime sur tout ce qui parle de voix ou de musique. Renvois « P<n> ».
>
> **Alignée le 16/11 sur la section Q** du socle (réponses du créateur) : M2 tranché (Q1 : à la mort, ce que portait le voleur tombe au sol avec son sac 4 min ; la police compte 50 % du sac qu'elle ramasse) ; bouclage pour les voleurs seulement confirmé (Q2). L'extraction « à tout moment » (Q8) est **à revoir** : propositions dans `96_EXTRACTION-A-TOUT-MOMENT.md` ; d'ici là, B6 reste la base de travail et aucune heure ne change.

Ce lot est le **chef d'orchestre** de la partie : une seule horloge, tenue par le **serveur** (l'ordinateur qui fait tourner la partie et décide de tout), qui fait passer la partie d'un moment au suivant (une « machine à états » : la liste des moments et les règles pour passer de l'un à l'autre). Il possède aussi les **vies**, la **réapparition**, l'**éliminé**, la **déconnexion**, l'**inactif**, l'**extraction**, le **compteur de victoire** et le **bilan** (L24, L25). Tout est **proposition** : le QG écrit les règles.

## (a) Ce que le créateur a demandé

| Sujet | Ses mots | Source |
| --- | --- | --- |
| Durée, camps | « chaque partie lancée dure 40 min […] 7 voleurs, 7 policiers ; si on ne trouve pas de vrais policiers pour lancer une partie, on le remplace par un policier IA, oui » | IDEES-1511 §6, 16 h 41 |
| Vagues | « les vagues de SWAT doivent attendre qu'une place se libère et elles sont déployées seulement à 20 min, puis les militaires au bout de 30 min » | IDEES-1511 §6 |
| Nombre visible | « dans une partie les joueurs et les policiers doivent connaître leur nombre de joueurs » | IDEES-1511 §6 |
| Vies | « les voleurs possèdent 4 vies, pareil pour les policiers […] soit il retourne au menu, soit il regarde son équipe » | IDEES-1511 §3.1 |
| Arrestation et vie | « une arrestation compte une vie, oui, sauf si le joueur a été délivré par un autre avant le temps qui lui a été donné » | IDEES-1511 §7 |
| Réapparition | « si un policier est mort il utilise sa vie et apparaît au poste de police, et si un voleur est mort […] il apparaît dans un point aléatoire de la carte » | IDEES-1511 §3.2 |
| Spectateur | « un policier ne peut pas voir l'équipe des voleurs, idem pour l'autre » | IDEES-1511 §3.5 |
| Remplacement | « Oui, remplacés par des IA (mais un message doit être diffusé, je pense, type : des policiers novices ont été déployés), pour avoir toujours cette tension de point chaud » | IDEES-1511 §7, 16 h 46 |
| Victoire | « J'accepte le point 2 que tu as proposé » (compteur unique, +20 % d'XP) | IDEES-1511 §1 |
| Perte et retour en jeu | « l'arme équipée sur lui disparaît s'il meurt ou s'il est arrêté par la police, sauf s'il est libéré […] il peut l'équiper sans rentrer dans sa base, via un raccourci rapide, mais ne peut pas acheter d'armes » ; il perd aussi « tout ce qu'il possède sur lui » | IDEES-1511 §9, 19 h 49 ; socle M |
| Méthode | « Pour chaque décision, se mettre en réflexion pour les prochaines méthodes » | IDEES-1511 §6 |
| Serveurs | « Si notre serveur 1 est full, d'autres joueurs pourront lancer une partie sur le serveur 2 » | IDEES-1511 §6 |

## (b) Les règles proposées

### B1. Les moments de la partie (horloge du serveur ; socle A et L, détaillés ici)

| Moment | Temps | Ce qui se passe | Annonce (clé de B4) |
| --- | --- | --- | --- |
| **Attente** | avant 0:00 | Le serveur reçoit les joueurs. Règles de départ et de file : `MiseEnRelation.csv` (lot 08, L24) | — |
| **Mise en place** | 20 s avant 0:00 | Écran de départ : carte, son groupe, ses 4 vies, **les 3 plus recherchés présents** (données : lot 06 ; écran : lot 07 n° 19). Personne ne bouge encore | DEPART |
| **Acte 1 : la police** | 0:00 → 20:00 | Apparition (B12). 7 places tenues dès 0:00 (L12, B3). Arrivées permises jusqu'à 15:00 | — |
| Fenêtres d'extraction | 10:00, 20:00, 30:00 | 3 points ouverts 2 min (B6) | EXTRACTION_VOLEURS / _POLICE |
| Pré-annonce | 19:00 | | SWAT_BIENTOT |
| **Acte 2 : le SWAT** | 20:00 → 30:00 | Chaque place IA (ou libre) passe au SWAT IA à sa réapparition ; les IA en patrouille **hors de vue de tout voleur** sont relevées dans les 60 s (L14). Insignes SWAT des joueurs actifs (lot 06). Détail : lot 03 | SWAT |
| Pré-annonce | 29:00 | | ARMEE_BIENTOT |
| **Acte 3 : l'armée** | 30:00 → 40:00 | Même relève vers les militaires de combat IA (L14, lot 03) | ARMEE |
| Extraction continue | 35:00 → 45:00 | 3 points ouverts jusqu'à la fin, **tirés à nouveau toutes les 3 min** (L31) ; « Partir avec le convoi » permis (L1, B6) | CONTINU, ROTATION_BIENTOT |
| **Dernier convoi** | 40:00 → 45:00 | Extraction +25 % (`Sac.csv`, `extraction_bonus_pct`) | CONVOI |
| Pré-annonce | 43:00 | | BOUCLAGE_BIENTOT |
| **Bouclage** | 44:00 → 45:00 | Des militaires intouchables arrivent **en plus des 7 places** (L15) et arrêtent les **voleurs seulement** qu'ils atteignent (3 m pendant 2 s). Il a lieu même avec 7 policiers joueurs | BOUCLAGE |
| **Bilan** | 45:00 → +60 s | Tout s'arrête. Voleur encore libre : il perd tout ce qu'il porte (sauf la poche sûre, M1). Bilan (B8) | FIN |
| **Fermeture** | après le bilan | Le serveur envoie les résultats au service des profils (en local tant que Nakama n'est pas là, L35), puis repart à neuf | — |

- **Aucune place tenue par l'IA** (7 policiers joueurs) : à 20:00 et 30:00, « Le SWAT entre en ville » et « L'armée boucle la ville » sont affichées quand même, car la phase reste vraie (règle : lot 03 R5). Le bouclage de 44:00, lui, a toujours lieu (L15). Raison : ne jamais annoncer une chose qui n'arrive pas.
- **Événements du monde** : l'horloge donne leur heure au yacht (~18:00, socle A, lot 04) et aux deux passages du fourgon blindé (06:00 et 34:00, L28, lots 04 et 08) ; ces lots les jouent.
- **Fin plus tôt** : après 15:00, s'il ne reste **aucun voleur en jeu** (tous éliminés ou partis avec le convoi), le bilan s'ouvre **30 s** plus tard. Repère : *Hunt: Showdown* (la partie finit quand tout le monde est sorti).
- **Une seule horloge** : le serveur envoie à tous le moment et l'heure de départ ; chaque écran calcule le chrono depuis l'heure du serveur. Écart toléré entre deux joueurs : 0,2 s. `UHotPointForces` lit cette horloge, il n'en tient plus une à lui.
- Commande d'essai pour le créateur : `HotPoint.Partie.AllerA 19:50` (saute à un instant ; remplace `HotPoint.Forces.AllerA`).

### B2. Les vies (socle B, L3, L8 ; ce lot en est propriétaire, L25)

| Règle | Chiffre | Raison, repère |
| --- | --- | --- |
| Vies par joueur et par partie, deux camps | **4** | créateur ; *Warzone* (Résurgence), *The Finals* |
| Ce qui coûte une vie | **mort** (fin du compteur d'agonie, « Abandonner », eau, chute, explosion) ou **arrestation confirmée** (menotté non délivré en 90 s ; « Se rendre », X maintenue 3 s après 30 s menotté, L3 et L4 ; déconnexion tenue ; mort par le décor d'un recherché près d'une force capable de menotter, L8). Gestes et chiffres : lot 02 | créateur, 15/11 |
| Ce qui coûte aussi tout ce qu'on porte (voleurs, M1) | la même mort ou arrestation confirmée : armes équipées, gilet, objets, soins, outils, sac, argent ramassé ; seule la poche sûre revient. Règle et circuit de l'argent : lots 02 et 05 ; ce lot en tire le retour en jeu (B12) | créateur, 15/11, 19 h 49 |
| Ce qui n'en coûte pas | être relevé ; être **délivré** pendant les 90 s (il garde **tout**, M1) ; arrestation par les militaires du bouclage (la partie est finie pour lui de toute façon) ; une déconnexion libre suivie d'un retour à temps (B11) | créateur, 15/11 ; L10 |
| Joueur arrivé en cours | 4 vies | simple ; il a déjà moins de temps |
| Affichage | 4 crans près du chrono, un cran éteint par vie perdue ; « Dernière vie » en bandeau à la 3e perdue | dessin : ici, chose n° 3 (pictogramme : lot 06 n° 2) |
| Places IA | n'ont **pas** de vies : un agent retiré est remplacé (B3) | la ville ne se refroidit jamais |

### B3. Les 7 places des forces de l'ordre (règle : lot 03 ; départ et délais : ici, L12, L13, L24)

- **7 places toujours tenues dès 0:00** (une place = un policier joueur, un policier IA, un SWAT ou un militaire). Vigiles et gardes des lieux : hors places (lot 04). Militaires du bouclage : hors places (L15).
- **Départ** : avec moins de 5 voleurs, les places au-delà de « voleurs + 2 » sont tenues par des **novices** (L12). Un policier joueur qui arrive prend la place d'une IA (l'IA s'en va hors de vue).
- **Reprise d'une place** (délais dans `Partie.csv`) : policier **joueur** éliminé ou parti → novice **90 s** après (SWAT après 20:00, militaire après 30:00) ; agent **IA** à terre → relevé par un collègue en 5 s, sinon **évacué à 30 s**, place reprise **60 s** après l'évacuation (L13).
- Un policier joueur qui perd une vie mais en garde garde sa place (réapparition, B12).
- **Annonce** NOVICES : une seule fois pour les places reprises dans les mêmes 10 s, au plus une fois par minute.
- Force des novices, nombre d'IA en poursuite selon la chaleur, patrouilles : **lot 03**.

### B4. Les annonces en flash info (table unique `Data/Interface/Annonces.csv` du lot 07, L23 ; ce lot lui donne les clés et les instants ; socle P2)

| Clé | Quand | Texte | Bandeau | Signal |
| --- | --- | --- | --- | --- |
| DEPART | mise en place | « La partie commence » | 3 s | court |
| EXTRACTION_VOLEURS | 10:00, 20:00, 30:00 | voleurs : « Extraction ouverte : 3 points, 2 minutes » | 5 s | court |
| EXTRACTION_POLICE | mêmes instants, et à chaque nouveau tirage | police : « Extraction signalée : quartiers X, Y, Z » | 5 s | court |
| EXTRACTION_EN_COURS | un voleur lance les 30 s | police seulement : « Extraction en cours : quartier X » | 4 s | court |
| ROTATION_BIENTOT | 30 s avant chaque tirage, de 35:00 à 45:00 | voleurs : « Nouveaux points d'extraction dans 30 s » | 4 s | court |
| NOVICES | place reprise avant 20:00 | « Des policiers novices ont été déployés » | 4 s | court |
| SWAT_BIENTOT / SWAT | 19:00 / 20:00 | « Le SWAT arrive dans une minute » / « Le SWAT entre en ville » | 4 s / 6 s | court |
| ARMEE_BIENTOT / ARMEE | 29:00 / 30:00 | « L'armée arrive dans une minute » / « L'armée boucle la ville » | 4 s / 6 s | court |
| CONTINU | 35:00 | « Extraction ouverte jusqu'à la fin » | 4 s | court |
| CONVOI | 40:00 | « Dernier convoi : extraction +25 % » | 6 s | court |
| BOUCLAGE_BIENTOT / BOUCLAGE | 43:00 / 44:00 | « Bouclage dans une minute : sortez » / « Bouclage : l'armée arrête tous les voleurs » | 4 s / 6 s | court ; au bouclage, sirène des haut-parleurs militaires (sans voix) |
| DERNIERE_VIE | 3e vie perdue | ce joueur seul : « Dernière vie » | 4 s | court |
| INACTIF | 90 s sans intention | ce joueur seul : « Tu vas être retiré de la partie » | jusqu'au retour | — |
| FIN | 45:00 | « Fin de la partie » | — | court |

- Chaque annonce est un **flash info** à l'écran (verdict du créateur du 15/11, 23 h 20, socle P2) : bandeau façon chaîne d'information, en haut sous le chrono, jamais au centre ; titre court en capitales (fixé par le lot 07) et la ligne de texte ci-dessus ; apparition et disparition nettes ; un **court signal musical** (fait par le chef, P4). Le fil du central (police) et le **scanner du voleur** sont **écrits** ; le scanner ne reçoit **que** les annonces de phase et l'état de sa propre recherche, jamais un appel radio ni un mouvement de patrouille (L22).
- **Aucune voix**, ni maintenant ni plus tard (P1) : ni annonceur, ni central parlé, ni cris des policiers IA. Le chat vocal entre joueurs (lot 08) n'est pas concerné.

### B5. Le compteur des camps (L17 ; dessin : lot 07)

- Près du chrono : **« Voleurs 5/7 · Police 6/7 »**. Voleurs = voleurs encore en jeu (au moins une vie, pas partis avec le convoi). Police = forces de l'ordre **debout** (ni à terre ni évacuées) sur les 7 places, sans dire qui est joueur ou IA.
- La touche Tab montre la liste de **son camp** (nom, vies, état : libre, à terre, menotté, parti, éliminé) et la barre de victoire (B7). Jamais la liste de l'autre camp.

### B6. L'extraction (L1, L31)

| Règle | Chiffre | Raison, repère |
| --- | --- | --- |
| Points sur la carte | **9** (3 existent : Port, Plage, rive nord ; 6 à placer, lot 08) ; chaque tirage en prend 3, un par tiers de la carte, jamais les 3 mêmes que la fois d'avant | *Hunt: Showdown*, *Tarkov* : la sortie se cherche |
| Fenêtres | 10:00, 20:00, 30:00 pendant **2 min** ; puis **35:00 → 45:00** en continu, nouveau tirage **toutes les 3 min**, annoncé aux voleurs 30 s avant (L31) | socle A ; empêche de camper un point 10 min |
| Ce que voit qui | voleur : la place exacte ; police : le quartier, puis « extraction en cours » quand un voleur lance les 30 s | GD §10 |
| Durée | **30 s** dans un cercle de **10 m** ; le bateau ou le fourgon du receleur arrive pendant les 10 dernières secondes (bruit, lumière, visibles à 150 m) | GD §1 |
| Pause | le compteur **s'arrête seulement** tant qu'une force de l'ordre **debout** (ni à terre ni menottée) est à moins de 30 m **et voit** le cercle (L31) | une force à terre ne bloque pas |
| Remise à zéro | sortir du cercle plus de 3 s | lisible |
| Fenêtre qui se ferme | un compteur lancé avant la fermeture (ou le tirage suivant) va jusqu'au bout | juste |
| Groupe | les membres d'un groupe dans le cercle extraient ensemble (groupe formé en jeu : compté après 30 s, L37) | coopération |
| Ce qui sort | tout le butin porté → argent sale du profil, compté pour les voleurs (B7) ; +25 % s'il finit après 40:00 | socle D |
| Après | **avant 35:00** : on dépose et on **continue**, sac vide. **Dès 35:00** : au choix, déposer et continuer, ou **« Partir avec le convoi »** (E maintenu 2 s à la fin des 30 s, L1) : la partie finit pour lui, il garde **tout** ce qu'il porte, qui rentre dans sa réserve (M1) | *Tarkov* (sortir, c'est garder) |
| Qui | les voleurs seulement | |

- Raison du « Partir » : sans lui, un voleur ne pourrait jamais sauver ce qu'il porte (mort, arrêté ou libre à 45:00, il perd tout sauf la poche sûre, M1) ; avec lui, les 10 dernières minutes deviennent une course vers les points.
- **À revoir (Q8)** : le créateur veut l'extraction à tout moment (16/11), propositions dans `96_EXTRACTION-A-TOUT-MOMENT.md`. D'ici là, cette section reste la base de travail ; ni les règles ni les heures ne changent encore.

### B7. La victoire (socle D, M3 qui remplace L16 ; créateur : « accepté »)

- **Voleurs** : dollars extraits (bonus du convoi compris).
- **Police** : **dollars saisis** = **100 %** du butin des arrêtés (M1 : plus rien n'est gardé ni crédité au voleur) + **50 %** du sac d'un voleur mort ramassé par un policier + butin des voleurs arrêtés au bouclage ou libres à 45:00 ; **plus 500 $ par arrestation confirmée** (par un joueur **ou une IA**, mort par le décor comptée en arrestation compris, L8). Le butin du bouclage et de 45:00 ne donne ni les 500 $ ni d'XP. Un sac au sol qui expire ne compte pour personne.
- **Ce que portait le mort (M2, décidé par le créateur le 16/11, socle Q1)** : à la mort, tout tombe avec le sac et reste **4 min** au sol (un voleur le prend, un policier le saisit : 50 % du butin au compteur) ; à l'arrestation confirmée, la police saisit tout. Le compteur lit `sac_mort_saisi_police_pct` (50, lot 02). Armes et gilets saisis **ne comptent pas en dollars** (proposition : le compteur mesure le vol, pas l'équipement, dont le prix dépend du plafond de chacun).
- Plus gros total : **+20 % d'XP de la partie** pour tout le camp gagnant (barème : lot 06), éliminés et partis compris ; pas pour qui a quitté la partie. Égalité (0 contre 0 compris) : personne.
- La barre « Voleurs 3 200 $ · Police 1 500 $ » se voit dans Tab, et en bandeau 4 s à la fin de chaque fenêtre d'extraction. Repère : le compteur d'argent de *The Finals*.

### B8. Fin de partie et bilan (écrans : lot 06 n° 8 ; ce lot fournit le bilan, L25)

- À 45:00 (ou fin plus tôt), le serveur fige tout et envoie à chacun son **bilan** : camp gagnant, deux totaux, vies perdues, butin extrait, arrestations, XP détaillée, argent, prime.
- Boutons : « Rejouer » (file d'attente tout de suite, lot 08) ou « Retour au salon ». L'écran reste 60 s, puis renvoie au salon.

### B9. L'éliminé (4 vies perdues ; règles ici, écrans lot 07 n° 20, L25)

- Choix immédiat : **regarder son camp** ou **retour au salon**, puis rejouer aussitôt, **sans attente** (socle B : « sans pénalité »). Aucune perte de plus : à chaque vie perdue, il a déjà perdu tout ce qu'il portait sauf la poche sûre (M1 ; L18 devenu sans objet) ; pas d'écran de retour. Il garde l'XP, l'argent déjà extrait et sa réserve du salon ; le bonus de victoire lui est versé à la fin de la partie.
- Spectateur : caméra sur un allié de son groupe d'abord, puis de son camp ; il ne voit que ce que voit cet allié ; il lit les flash info et le fil écrit de son camp et ne parle que sur la **radio de son équipe** (chat vocal entre joueurs, lot 08), jamais en voix de proximité (L37) ; jamais l'autre camp.
- Voleur éliminé : place vide, reprise par un nouveau joueur avant 15:00. Policier éliminé : B3.

### B10. L'arrivée en cours de partie

- Permise **jusqu'à 15:00** si une place est libre dans le camp choisi. Le voleur arrive à un point de réapparition (B12) comme au départ : équipement préparé au salon, sans écran de retour, sa voiture de départ à 6 m ; le policier prend la place d'une IA (L12) et arrive au commissariat.
- Il reçoit à l'arrivée l'état de la partie (moment, chrono, compteur, lieux vidés).

### B11. La déconnexion (L10 ; chiffres dans `Partie.csv`)

- **Tenu** (plaqué, à terre, menotté) : arrestation confirmée (socle B, GD §8).
- **Libre** : le personnage reste **30 s sur place sans contrôle** ; on peut le plaquer ou le mettre à terre (il devient alors « tenu »). Ensuite il disparaît et son sac tombe au sol sur place (règle du sac, lot 05). Sa place est **gardée 120 s**. Revenu à temps : il réapparaît par la **règle normale** (B12 : point au hasard ou commissariat), **sans vie perdue** ni écran de retour, avec ce qu'il portait **sauf le sac** (tombé) et avec sa chaleur (se déconnecter ne la lave pas). Sinon : **partie quittée** = comme « pas sorti » (tout ce qu'il porte perdu sauf la poche sûre, M1), place libérée.
- Policier : une IA tient sa place pendant l'absence et la lui rend s'il revient avant 120 s.
- Attente imposée après plusieurs parties quittées : règle de file, lot 08 (`MiseEnRelation.csv`, L24).

### B12. Apparition et réapparition (ce lot en est propriétaire, L25 ; points sur la carte : lot 08 n° 2)

| Cas | Où | Délai | Avec quoi |
| --- | --- | --- | --- |
| Voleur au départ | point d'entrée tiré au hasard, groupe ensemble, **≥ 300 m** d'un autre groupe | 0:00 | à pied, sa voiture choisie au salon à 6 m (`Salon.csv`), l'équipement emporté choisi au salon |
| Policier au départ | commissariat, groupe ensemble | 0:00 | à pied, voiture de service à 6 m |
| Voleur après une vie perdue | point tiré au hasard, **≥ 150 m** de toute force de l'ordre, **≥ 200 m** du lieu de sa mort ou arrestation, jamais au commissariat | dès qu'il **valide** l'écran de retour, **10 s au moins, 20 s au plus** (M4) | **seulement** ce qu'il choisit dans sa **réserve du salon** sous le plafond de valeur, ou le **kit de base** gratuit (M6) ; chaleur 0, sans voiture ; tout ce qu'il portait est perdu sauf la poche sûre (M1, remplace L19) |
| Policier après une vie perdue | **à l'intérieur** du commissariat, hors de vue de la rue (3 sorties, L32) | **10 s** | l'armoire lui redonne son équipement ; aucune perte, aucun écran de retour (M7) |
| Protection | voleur 5 s, policier **10 s** (L32) : sans dégâts ni plaquage, annulée s'il tire | | |

**L'écran « Retour en jeu : choisis dans ta réserve »** (M4 ; règle et réserve : lot 05 ; dessin : lot 07 ; minuteur et réapparition : ici) :
- Il s'ouvre **tout de suite** après la vie perdue, sur la vue d'un allié en fond. Il propose les armes, gilets, soins et outils de **sa réserve du salon** et le kit de base (couteau, pistolet, 36 balles), sous le plafond de valeur de son niveau. **Aucun achat** (M5).
- « Valider » est permis à **10 s** (avant, le choix est gardé et la réapparition a lieu à 10 s) ; à **20 s**, réapparition d'office avec le choix en cours, sinon le dernier choix validé de la partie, sinon le kit de base.
- Le raccourci de la réserve ne marche **que sur cet écran**, jamais en plein jeu. Ce qu'il prend **sort de la réserve** et est de nouveau en jeu.
- Raison du minimum de 10 s : garder le poids d'une vie perdue et laisser la police s'éloigner ; du maximum de 20 s : l'attente la plus longue reste sous 4 min 30 s (M8). Repère : l'écran d'équipement de *Warzone* (Résurgence), compté.

### B13. L'inactif (L11)

- **90 s** sans aucune intention (bouger, viser, tirer, maintenir une touche) : avertissement (annonce INACTIF). **180 s** : retiré comme « partie quittée » (B11), **sans XP de temps** ; côté police, sa place passe à l'IA. Raison : un policier absent ne doit ni gagner l'XP de temps ni des services pour l'insigne.

## (c) Les trois questions

| Règle | (1) Abus | (2) Vécu du perdant | (3) Identité |
| --- | --- | --- | --- |
| 4 vies | Se laisser mourir pour réapparaître loin : « Abandonner » interdit près d'un policier (socle B), et la vie est perdue avec tout ce qu'il porte | Chaque mort compte ; la dernière est annoncée ; jamais plus de **4 min 30 s** sans jouer (M8 : 2 min 30 + 8 s + 90 s + 20 s = 4 min 28 s au pire) | La mort et l'arrestation pèsent : la fuite a un prix |
| Perte de tout ce qu'on porte, retour par la réserve en 10 à 20 s (créateur, M1, M4) | Faire de la réserve une armurerie de poche : le raccourci ne marche que sur l'écran de retour. Mourir exprès pour changer d'arme ou de place : coûte une vie et tout ce qu'il porte. Rester 20 s sur l'écran pour gagner du temps : 20 s au plus, et réapparition d'office. Passer son matériel à un allié avant de mourir : permis, c'est du jeu d'équipe, l'allié le risque à son tour | Dur mais lisible : l'écran dit ce qui est perdu et propose aussitôt la réserve ; le **kit de base** gratuit fait que personne ne repart sans rien ; être délivré à temps sauve tout, donc la délivrance devient précieuse | Jeu d'extraction : seul ce qui sort compte, la poche sûre prend tout son sens. Repères : *Escape from Tarkov*, *ARC Raiders* (tout ce qu'on porte est en jeu), *Warzone* (équipement choisi à l'avance) |
| 7 places, reprise 90 s (joueur) ou 30 + 60 s (IA) | Tuer les policiers pour vider la ville : la place revient, la chaleur monte (lot 03) | Le policier éliminé n'empêche pas son camp de jouer ; l'annonce dit aux voleurs que la pression revient | « La ville ne se refroidit jamais » (créateur) |
| Commissariat à l'intérieur, protégé 10 s | Camper la porte du commissariat : 3 sorties, réapparition hors de vue, 10 s de protection (L32) | Le policier ne perd pas ses 4 vies en une minute | Tuer ne rapporte rien, arrêter si |
| Novices si moins de 5 voleurs | Attendre peu de voleurs pour avoir des novices : aucun gain, ils restent des policiers | 4 voleurs ne se font pas écraser | Équilibre (vision : 40 à 60 % de victoires) |
| SWAT 20:00, armée 30:00, relève hors de vue | Se cacher jusqu'à 44:00 : rien n'est gagné sans extraction ; une planque occupée longtemps donne « Activité suspecte » (L30, lot 03) | Le voleur sait d'avance quand ça durcit (pré-annonce 1 min) | L'horloge pousse vers l'extraction |
| Extraction 30 s, pause par une force debout, tirage toutes les 3 min | Camper les 3 points de 35:00 à 45:00 : ils changent toutes les 3 min (L31) ; une force à terre ne bloque plus | L'extraction ratée n'est pas perdue : on recommence au point suivant | La sortie est le moment « arrêter contre s'échapper » |
| « Partir avec le convoi » dès 35:00 | Partir à 35:00 avec presque rien : il garde ce qu'il porte mais perd le temps de gagner plus | Sortir est une victoire personnelle visible | « Le butin est un risque » : on choisit quand s'arrêter |
| Compteur unique, IA comptée | La police ne fait que garder les points : 3 points tirés sur 9, qui changent | Le perdant garde son gain ; seul le +20 % manque | Arrêter rapporte, tuer non (100 % du butin et +500 $ à l'arrestation, 50 % du sac d'un mort au plus, M3) |
| Restes de 45:00 à la police | Cacher son sac pour ne rien donner : un sac non extrait compte aussi | Le gourmand comprend pourquoi il perd | Le butin n'est gagné qu'extrait |
| Fin plus tôt | Les voleurs partent tous à 36:00 pour finir vite : ils ont choisi, la police garde ses saisies | Personne n'attend 9 minutes dans une ville vide | — |
| Éliminé : spectateur ou salon | Donner la position de l'ennemi : il ne voit que ce que voit son allié et ne parle qu'à son équipe | Il repart aussitôt ; l'élimination pèse par ses 4 pertes déjà subies (M1), sans pénalité de plus | *Valorant*, *CS* : règle connue |
| Déconnexion libre 30 s + 120 s | Débrancher pour fuir : le corps reste 30 s plaquable (tenu = arrestation, il perd tout), le sac tombe sur place, la chaleur est gardée | Une coupure de réseau ne coûte pas une vie | — |
| Inactif 90 s / 180 s | Policier absent qui gagne l'XP de temps : retiré à 180 s, sans XP | Avertissement avant le retrait | — |
| Réapparition 150 m / 200 m | Mourir près d'un point d'extraction pour y revenir : le retour est tiré sur toute la carte | Pas de policier qui attend à la sortie | — |
| Annonces | Aucun : la même chose est affichée aux deux camps, le scanner du voleur ne dit rien de la police (L22) | Le joueur comprend sans manuel | La ville répond, en flash info (sans voix, P1) |

## (d) Ce qui existe déjà

| Élément | Où (noms exacts) | État |
| --- | --- | --- |
| Horloge et phases des forces : `Normale`, `Alerte` (35:00), `Assaut` (40:00), `Bouclage` (44:00), `Fin` (45:00) | `Source/HotPoint/Police/HotPointForces.h` : `EHotPointPhaseForces`, `UHotPointForces` (`ServeurCaler`, `GetHeurePartieS`, `OnPhase`, `OnArreteParMilitaires`, `MettreAJourPhase`), état envoyé à tous `AHotPointForcesEtat` | lu (graphify confirmé le 15/11) ; essais `HotPoint.T07s.Assaut`, `.Reseau` verts **selon la fiche T07s** (11/11), non relancés ; découpage **ancien** (assaut à 40:00) |
| Commande `HotPoint.Forces.AllerA` | `HotPointForces.cpp` L43 | lu, non essayé |
| Chiffres des forces | `Data/PoliceForces.csv` : SWAT `entree_partie_s` 2400, `max` 6, `max_assaut` 12 ; MILITAIRE `entree_partie_s` 2640, `fin_partie_s` 2700, `max` 16, `par_joueur` 2, `arrete_police` 1, `intouchable` 1 | lu ; contredit le socle (20:00, 30:00, 7 places, voleurs seulement) |
| Places de police | `Data/Police.csv` : `places_police` 7, `ia_palier_1` à `4` = 2, 4, 6, 7 | lu |
| Réapparition du policier au commissariat, protégé 15 s ; agent IA remplacé | `Source/HotPoint/Player/HotPointJeuGameMode.cpp` : `AHotPointJeuGameMode::RestartPlayer`, `UHotPointCommissariat::ChoisirReapparition`, `ServeurProteger`, `UHotPointPolice::ServeurRemplacerAgent` | lu ; **mais `Tools/Jouer.bat` lance le mode de jeu du pack (`BP_RPG_Gamemode`, ligne 49)** : ce code n'y sert pas ; réapparition dans `Jouer.bat` **non vérifiée** |
| Réapparition du voleur arrêté (planque au hasard, aucun policier à moins de 50 m) | `Source/HotPoint/Prison/HotPointPrison.h` : `UHotPointPrison` (`Planques`, `SignalerArrestationConfirmee`, `OnLiberationArrete`) | en-tête lu ; T08a vert selon l'index (12/11), non relancé |
| Délai de réapparition | `Data/Sante.csv` `reapparition_police_s` 30 ; `Data/Arrestation.csv` `reapparition_sans_police_m` 50, `arrete_sur_place_s` 180 / 150 / 120 | lu ; contredit le socle (10 s, 150 m, 90 s) |
| Événements communs | `Source/HotPoint/Core/HotPointEvenements.h` : `OnMisATerre`, `OnReleve`, `OnArrestation`, `OnLiberation`, `OnPlanque` | lu ; **aucun événement « mort » ni « vie perdue »** |
| Camp du joueur | `Core/HotPointEtatJoueur.h` : `Equipe` (Police, Bandit), envoyé à tous | lu |
| Points d'extraction | `Data/VilleNeuve/Lieux_VilleNeuve.csv` : `EXTRACTION_PORT`, `EXTRACTION_PLAGE`, `EXTRACTION_NORD` ; 2 `PLANQUE`, 1 `COMMISSARIAT` | lu ; nombre de sorties du commissariat **non vérifié** |
| Extraction dans le code | `Crime/Lieux/HotPointLieu.cpp` L598 : `EstPlanque()` traite `EXTRACTION` comme une planque | lu : aujourd'hui une extraction = une mise à l'abri de 10 s, ni fenêtre, ni 30 s, ni dépôt au profil |
| Bonus du convoi | `Data/Sac.csv` `extraction_bonus_pct` 25 | lu ; aucune ligne C++ ne le lit (recherche faite) |
| Voiture de départ à côté du joueur | `Data/Salon.csv` `voiture_distance_m` 6 | CSV lu ; TL1 vert selon l'index, non vérifié |
| Écrans de fin | maquette TL2 écrans 8 et 9 (`Docs/Style/salon_maquette_1511/images_v2/`) | images seulement, rien en jeu |
| Chrono à l'écran | fiche TJ1 : « Pas dessinés : le chrono et l'argent » | rien |
| Mode de jeu | `AHotPointJeuGameMode` hérite de `AGameModeBase` (pas de moments de partie du moteur) | lu |
| Réserve et choix du salon | `Source/HotPoint/Salon/HotPointSalon.h` : `UHotPointSalon` (l. 69), `FHotPointChoixSalon` (l. 43), `ServeurChoisir` (l. 107) | en-tête lu ; le choix se fait au salon seulement, **aucun écran de retour en jeu** ; non essayé |
| Matchmaking, service des profils | — | non vérifié (aucun code trouvé) |

## (e) Ce qui manque

1. Le **chef d'orchestre** : rien ne tient la partie (moments, arrivées, fin, bilan). Il doit marcher **quel que soit le mode de jeu** (le nôtre ou celui du pack que lance `Jouer.bat`) : dans un service du monde, côté serveur, à côté de `UHotPointForces`, pas dans le mode de jeu.
2. Les **vies** : compteur, événement « vie perdue », lien avec la mort et l'arrestation confirmée (événements fournis par le lot 02).
3. Le nouveau découpage des forces (20:00, 30:00, relève hors de vue, bouclage hors places) : lot 03, sur l'horloge de ce lot.
4. L'**extraction** complète : fenêtres, tirage et rotation, 30 s, pause, dépôt, « Partir », 6 points à placer.
5. Le **compteur de victoire**, le **bilan**, l'envoi des résultats, la remise à neuf du serveur.
6. **Éliminé**, spectateur limité à son camp, arrivée en cours, déconnexion et retour, inactif.
7. La **réapparition** du voleur (point au hasard, 150 m / 200 m, après l'écran de retour de 10 à 20 s qui lit sa réserve, M4) et du policier (intérieur du commissariat, 10 s), qui marche aussi sous le mode de jeu du pack.
8. Chrono, compteur des camps, vies à l'écran, annonces : dessin et table du lot 07.

## (f) Données (tableaux prêts à devenir des CSV ; rien n'est écrit dans `Data/`)

**`Data/Partie.csv`** — nouvelle table, propriétaire des vies, de la réapparition, du remplacement, de la déconnexion et de l'inactif (L24) ; même forme que `Salon.csv` (`Name,valeur,description`) :

| Name | valeur | description |
| --- | --- | --- |
| duree_s | 2700 | Fin de la partie (45:00) |
| mise_en_place_s | 20 | Écran de départ avant 0:00 |
| bilan_s | 60 | Écran de fin avant le retour au salon |
| arrivee_fin_s | 900 | Plus d'arrivée après 15:00 |
| convoi_s | 2400 | Dernier convoi (SWAT 1200, armée 1800, bouclage 2640 et relève de 60 s : `PolicePhases.csv` et `Police.csv`, lot 03) |
| preannonce_s | 60 | Avant 20:00, 30:00, 44:00 |
| vies | 4 | Vies par joueur |
| places_forces | 7 | Forces de l'ordre (hors militaires du bouclage) |
| novices_sous_voleurs / novices_au_dela | 5 / 2 | Moins de 5 voleurs : places au-delà de voleurs + 2 en novices (L12) |
| remplacement_joueur_s | 90 | Policier joueur éliminé ou parti : place reprise |
| ia_evacuation_s / ia_reprise_s | 30 / 60 | IA à terre non relevée : évacuée, puis place reprise (L13) |
| annonce_novices_min_s | 60 | Une annonce « novices » au plus par minute |
| retour_min_s / retour_max_s | 10 / 20 | Écran de retour du voleur : « Valider » permis à 10 s, réapparition d'office à 20 s (M4 ; remplace `Sante.csv` 30) |
| reapparition_police_s | 10 | Policier, sans écran de retour (M7) |
| reapparition_loin_forces_m / reapparition_loin_mort_m | 150 / 200 | Remplace `Arrestation.csv` 50 |
| protection_voleur_s / protection_police_s | 5 / 10 | L32 |
| entree_loin_groupes_m | 300 | Groupes de voleurs au départ |
| deconnexion_sur_place_s / reconnexion_s | 30 / 120 | L10 |
| inactif_avertissement_s / inactif_retrait_s | 90 / 180 | L11 |
| arrestation_dollars | 500 | Compteur de la police |
| fin_tot_s | 30 | Bilan après le dernier voleur en jeu (après 15:00) |
| ecart_chrono_max_s | 0.2 | Tolérance entre deux écrans |

Une ligne double (« a / b ») devient deux lignes dans le CSV. **Retirés** par rapport à la première version : `depart_*` (→ `MiseEnRelation.csv`, lot 08), `victoire_xp_pct` (→ barème d'XP, lot 06), `parties_quittees_max` (→ file, lot 08). Le 50 % du sac d'un mort ramassé par un policier est lu dans `Combat.csv` du lot 02 (`sac_mort_saisi_police_pct` = 50, M2 décidé le 16/11), pas recopié ; la part du butin d'un arrêté comptée pour la police est lue dans `saisie_arrestation_pct` (lot 02, **100** après M1 au lieu de 90). Le plafond de valeur, la réserve et le kit de base sont lus dans `Salon.csv` (lot 05, M4, M6), pas recopiés. **Retiré** (M1) : toute ligne « part gardée » ou « part créditée » à la fin de la partie.

**`Data/Extraction.csv`** — nouvelle table (`Name,valeur,description`) : `fenetres_s` « 600|1200|1800 » ; `fenetre_duree_s` 120 ; `continu_s` 2100 ; `continu_rotation_s` 180 ; `rotation_preavis_s` 30 ; `points_total` 9 ; `points_ouverts` 3 ; `duree_s` 30 ; `rayon_m` 10 ; `pause_forces_m` 30 ; `sortie_remise_s` 3 ; `arrivee_receleur_s` 10 ; `signal_visible_m` 150 ; `partir_des_s` 2100 ; `partir_maintien_s` 2. Le bonus reste dans `Sac.csv` (`extraction_bonus_pct`) : une seule source.

**Annonces** : aucune table ici. Les clés et instants de B4 vont dans `Data/Interface/Annonces.csv` du lot 07 (L23), qui porte aussi la colonne `bandeau_s`.

**Lignes à ajouter** : `Lieux_VilleNeuve.csv` : 6 lignes `EXTRACTION` (placement : lot 08). **Lignes à retirer** (une seule source, L24) : `Sante.csv` `reapparition_police_s` et `Arrestation.csv` `reapparition_sans_police_m`, remplacées par `Partie.csv`. **À changer par le lot 03** : `PoliceForces.csv` (SWAT 1200, militaires de combat 1800, ligne de bouclage 2640 hors places, `arrete_police` 0).

## (g) Le serveur décide

| Le client envoie (une intention) | Le serveur vérifie et décide |
| --- | --- |
| « je suis prêt », « je rejoins ce camp » | place libre, camp ouvert, avant 15:00, ticket valable |
| « je maintiens E dans le cercle d'extraction » | point ouvert, joueur dans le cercle, pause, fin du compteur, montant déposé |
| « je pars avec le convoi » | après 35:00, extraction finie à l'instant |
| « je regarde », « je retourne au salon », « réapparaître » | éliminé ou en attente de réapparition ; caméra limitée à son camp |
| « je prends ces objets de ma réserve », « je valide » (écran de retour) | joueur voleur **sur l'écran de retour** (refusé partout ailleurs) ; chaque objet présent dans **sa réserve** du profil ; total sous le plafond de son niveau ; kit de base toujours permis ; validation prise en compte à 10 s au plus tôt ; à 20 s, le serveur fait réapparaître d'office ; ce qui est pris sort de la réserve |
| — | horloge et moments, vies, places et remplacements, annonces, tirage des points, compteur et victoire, point de réapparition, déconnexion, inactif, résultats envoyés aux profils |

**Le client n'a jamais le droit de décider** : l'heure de la partie, le moment, une vie perdue ou gardée, ce qui est perdu ou gardé (M1), le contenu de sa réserve, le plafond, le délai de l'écran de retour, une place, un point d'extraction, une extraction réussie, un montant, la victoire, le bonus d'XP, le point de réapparition, l'inactivité, la fin. Le chrono affiché est **calculé** depuis l'heure du serveur ; un client qui avance sa propre horloge ne change rien. Le geste (barre d'extraction qui démarre) s'affiche tout de suite chez le joueur, le résultat moins de 100 ms après la réponse du serveur (L39).

## (h) Écrans et sons touchés

- **En jeu** (dessin officiel, lot 07) : chrono et moment en haut ; compteur des camps ; 4 crans de vies ; flash info sous le chrono ; barre d'extraction de 30 s (avec « Pause : police en vue ») ; marques des 3 points ouverts (voleur) ou des quartiers (police) sur la mini-carte, qui changent toutes les 3 min après 35:00 ; liste Tab de son camp et barre de victoire.
- **Hors jeu** : écran de mise en place (20 s) ; écran « Éliminé » (Regarder / Salon) ; bandeau de spectateur (« Tu regardes Ibra_51 ») ; écran « **Retour en jeu : choisis dans ta réserve** » du voleur (M4 ; dessin lot 07, règle lot 05 ; ce lot fournit le minuteur 10 à 20 s, « Valider » grisé avant 10 s, ce qui vient d'être perdu, kit de base toujours en tête) ; écran « Réapparition dans 10 s » du policier ; écrans de fin 8 et 9 de TL2 avec les vies (lot 06 n° 8).
- **Sons** : court signal musical de chaque flash info (B4 ; fait par le chef, P4) ; bateau ou fourgon du receleur ; sirène des haut-parleurs militaires au bouclage (sans voix) ; signal de fin de partie. Aucune voix (P1). Pas de musique de fond en partie : choix du chef d'après la recherche (`TASKS/RECHERCHE-musique-1511.md`, P5). Détail : lot 07.

## (i) Essais automatiques à écrire

Tous en réseau (serveur dédié + 2 clients, 50 ms de retard, 1 % de paquets perdus), comme le banc de T02 ; **temps accéléré** (une partie de 45 min en environ 1 min) **sauf `Partie.Charge`**, en temps réel.

| Essai | Ce qu'il vérifie | Preuve à l'écran (capture de `Tools\Jouer.bat`) |
| --- | --- | --- |
| `HotPoint.Partie.Horloge` | chaque moment à la bonne seconde ; même chrono sur les 2 clients (≤ 0,2 s) ; flash info SWAT/ARMÉE affichés même sans place IA (B1) ; aucun son de voix | chrono et flash info « Le SWAT entre en ville » après `AllerA 19:58` |
| `HotPoint.Partie.Vies` | mort, arrestation confirmée, « Se rendre », mort par le décor près d'une force retirent une vie ; relève et délivrance non ; 4e perdue = éliminé | 4 crans, puis 3 après une mort |
| `HotPoint.Partie.Compteur` | « Voleurs » sans les partis ; « Police » sans les forces à terre ou évacuées ; reprise 90 s (joueur) et 30 + 60 s (IA) | « Police 6/7 » puis « 7/7 » |
| `HotPoint.Partie.Extraction` | fenêtres, 3 points tirés, 30 s, pause par une force debout seulement, remise à zéro, dépôt au profil, rotation toutes les 3 min avec préavis 30 s, +25 % après 40:00 | barre en pause avec un policier debout en vue |
| `HotPoint.Partie.Convoi` | « Partir » refusé avant 35:00, permis après ; tout ce qu'il porte gardé et rendu à la réserve | écran « Parti avec le convoi » |
| `HotPoint.Partie.Victoire` | 100 % du butin des arrêtés + 50 % du sac d'un mort ramassé (M2, 16/11) + restes de 45:00, armes saisies hors compteur, +500 $ par arrestation (IA comprise), sac expiré compté pour personne, +20 % XP, égalité | écrans de fin avec les deux totaux |
| `HotPoint.Partie.Bouclage` | militaires hors des 7 places, voleurs seulement, même avec 7 policiers joueurs | — (journal) |
| `HotPoint.Partie.Elimine` | spectateur limité à la vue et au fil écrit de son camp, et au chat vocal de son équipe ; aucune perte de plus que celle de sa 4e vie ; réserve du salon intacte ; pas d'écran de retour ; bonus versé à la fin | bandeau « Tu regardes… » |
| `HotPoint.Partie.Arrivee` | arrivée avant 15:00 acceptée, après refusée ; policier qui arrive prend une place IA | compteur qui reste à 7/7 |
| `HotPoint.Partie.Deconnexion` | tenu = arrestation ; libre = 30 s sur place plaquable, sac au sol, place gardée 120 s, retour par la règle normale sans vie perdue | — (journal) |
| `HotPoint.Partie.Inactif` | avertissement à 90 s, retrait à 180 s sans XP de temps, place police à l'IA | bandeau INACTIF |
| `HotPoint.Partie.Reapparition` | voleur à ≥ 150 m des forces et ≥ 200 m de sa mort ; policier à l'intérieur du commissariat en 10 s, protégé 10 s, avec son armoire ; marche sous le mode de jeu du pack | capture après une mort |
| `HotPoint.Partie.Retour` | écran ouvert à la vie perdue ; validation à 3 s → réapparition à 10 s ; à 15 s → tout de suite ; rien à 20 s → choix en cours, sinon dernier choix, sinon kit de base ; objet absent de la réserve ou au-delà du plafond refusé ; raccourci refusé hors écran ; objet pris retiré de la réserve ; délivré à temps = rien perdu, pas d'écran | écran « Retour en jeu » avec le minuteur |
| `HotPoint.Partie.AttenteMax` | pire cas chronométré (agonie 2 min 30 + menottage 8 s + 90 s + écran 20 s) ≤ **4 min 30 s** (M8 : 4 min 28 s) | — (journal) |
| `HotPoint.Partie.FinTot` | plus aucun voleur en jeu après 15:00 = bilan 30 s plus tard | écran de fin |
| `HotPoint.Partie.Tricheur` | un faux client appelle les **vrais** appels serveur (extraction, « Partir », réapparition, choix de retour, arrivée) avec de fausses valeurs (heure, point, montant, objet hors réserve, plafond dépassé) | — (journal : 0 accepté) |
| `HotPoint.Partie.Charge` | 14 joueurs simulés + 7 IA, **10 min en temps réel** (comme `HotPoint.Reseau.Partie14` du lot 08) ; 30 mises à jour/s stables | — (relevé du serveur) |

## (j) Découpage en choses finies (ordre conseillé)

| n° | Chose finie | Heures | Dépend de | Jalon | Question au créateur à son essai (note sur 20) |
| --- | --- | --- | --- | --- | --- |
| 0 | Tables `Partie.csv`, `Extraction.csv`, clés et instants pour `Annonces.csv` (sans Unreal) | 1,5 | règles écrites par le QG | première partie à 2 PC | — |
| 1 | Horloge et moments côté serveur, chrono, `HotPoint.Partie.AllerA` ; `UHotPointForces` lit cette horloge | 10 | 0 | première partie à 2 PC | « Le chrono et les moments se comprennent-ils ? » |
| 2 | Annonces en flash info (bandeau et court signal, sans voix, P1 et P2) | **faite par lot 07 n° 7, 0 h** | 0, 1 | première partie à 2 PC | — |
| 3 | Vies : compteur serveur, vie perdue (mort, arrestation confirmée, se rendre, décor), « Dernière vie » ; crans dessinés ici (pictogramme : lot 06 n° 2 ; lot 07 n° 5 renvoie ici) | 6 | 1 ; lot 02 n° 2 bis, 9, 14 | première partie à 2 PC | « Sens-tu que chaque mort compte ? » |
| 4 | Réapparition voleur (point au hasard) et policier (intérieur du commissariat, 10 s), sous le mode de jeu Blueprint du pack (`Jouer.bat`) | 8 | 3 ; lot 08 n° 2 (points) | première partie à 2 PC | « Réapparaître ici est-il juste ? » |
| 4 bis | Retour en jeu du voleur, partie horloge (M4) : minuteur 10 à 20 s, réapparition à la validation ; essais `Retour`, `AttenteMax`. Le choix dans la réserve (plafond, défaut, kit de base, raccourci refusé hors écran, objet retiré de la réserve) est **fait par lot 05 n° 7 bis** ; l'écran par lot 07 n° 20 bis | 2 | 4 ; lot 05 (réserve et plafond en jeu, perte M1) ; lot 07 (écran de retour) ; lot 02 n° 14 (arrestation sans part gardée) | première partie à 2 PC | « Choisir dans ta réserve en 20 s au plus, est-ce rapide et clair ? » |
| 5 | Compteur des camps côté serveur (voleurs en jeu, forces debout), envoyé à tous ; dessin lot 07 n° 6 | 3 | 3 ; lot 03 n° 6 | première partie à 2 PC | « Le compteur te dit-il ce que tu dois savoir ? » |
| 6 | Places, novices, reprise, SWAT à 20:00, armée à 30:00 | **faite par lot 03 n° 6 à 9, 0 h** | 1 | partie 7 c. 7 avec IA | — |
| 7 | Extraction : fenêtres, 3 points tirés, 30 s, pause par une force debout, dépôt au profil | 10 | 1 ; lot 05 n° 5 (sac) ; 6 points placés (lot 08 n° 2) | première partie à 2 PC | « L'extraction est-elle tendue sans être injuste ? » |
| 8 | Extraction continue, rotation toutes les 3 min, « Partir avec le convoi », +25 % après 40:00 | 5 | 7 | première partie à 2 PC | « As-tu envie de rester pour le dernier convoi ? » |
| 9 | Fin 45:00 (pertes, restes saisis) et règle du bouclage 44:00 (voleurs seulement, hors places) ; militaires montrés par lot 03 n° 9 | 5 | 1, 7 | première partie à 2 PC | « La dernière minute fait-elle peur ? » |
| 10 | Éliminé : Regarder / Salon, spectateur de son camp (vue et radio d'équipe), sans perte de plus (la perte est faite à chaque vie, M1, lots 02 et 05) ; écrans lot 07 n° 20 | 5 | 3 ; lot 08 (chat vocal, L37) | première partie à 2 PC | « Être éliminé est-il supportable ? » |
| 11 | Victoire et bilan : compteur (M3 : 100 % du butin des arrêtés, 50 % du sac d'un mort ramassé par un policier, M2 décidé le 16/11), +20 % XP, bilan envoyé ; écrans faits par lot 06 n° 8 | 5 | 7, 9 ; lot 02 n° 14, 15 | première partie à 2 PC | « Sais-tu tout de suite qui a gagné et pourquoi ? » |
| 12 | Mise en place 20 s côté serveur (gel, liste des 3 recherchés présents) ; écran lot 07 n° 19 | 2 | 1 ; lot 06 n° 16 | première partie à 2 PC | « Le départ donne-t-il envie ? » |
| 13 | Arrivée en cours (jusqu'à 15:00), policier qui prend une place IA | 4 | 4 ; lot 03 n° 6 | partie 7 c. 7 avec IA | — (essai automatique) |
| 14 | Déconnexion et retour (30 s sur place, 120 s) | 6 | 4 ; lot 08 n° 19 | partie 7 c. 7 avec IA | — (essai automatique) |
| 15 | Inactif (90 s / 180 s) | 3 | 1, 14 | partie 7 c. 7 avec IA | — (essai automatique) |
| 16 | Fin plus tôt, résultats envoyés (local avant Nakama, L35), serveur remis à neuf, « Rejouer » | 6 | 11 ; lot 08 n° 27 pour « Rejouer » en ligne | première partie à 2 PC | « Rejouer est-il rapide ? » |
| 17 | Partie entière de 45 min jouée par le créateur à 2 PC | 6 | 0 à 12, 16 ; lot 08 n° 23 | première partie à 2 PC | « Note de la partie entière » |
| 18 | Essai de charge 14 joueurs + 7 IA, 10 min en temps réel | 4 | 17 ; lot 08 n° 19 | partie 7 c. 7 avec IA | — (relevé chiffré) |

**Total : 94,5 heures** (85,5 à la première version ; 90,5 après la section L : − 9 h passées aux lots 03 et 07, + 14 h pour le Blueprint binaire du pack, le réseau, la rotation, l'inactif et le compteur ; après la section M : + 5 h pour le n° 4 bis, − 1 h au n° 10 dont la perte est faite ailleurs). Prêt tout de suite : n° 0 (sans Unreal) ; n° 1 dès que le QG a écrit les règles (la base `UHotPointForces` existe déjà). Le n° 4 touche le mode de jeu Blueprint du pack : verrou `git lfs lock` avant, et il ne se fusionne pas.

## (k) Risques

- **Le mode de jeu du pack** : `Jouer.bat` lance `BP_RPG_Gamemode`, pas le nôtre ; notre réapparition au commissariat n'y joue pas. Parade : chef d'orchestre et réapparition dans un service du monde, essayés sous ce mode-là.
- **Aucun événement « mort »** dans `HotPointEvenements.h` : les vies dépendent du lot 02 (fin du compteur d'agonie, portes « - Server » du pack fermées, L38) ; à faire en premier là-bas.
- **Deux horloges** : `UHotPointForces` compte déjà le temps ; si le chef d'orchestre en tient une autre, elles divergeront. Parade : une seule horloge, les forces la lisent.
- **Temps de jeu pour l'essai** : une partie dure 45 min ; sans `AllerA` et temps accéléré, chaque essai coûte cher.
- **Équilibre** : les chiffres (30 s, 90 s, 9 points, rotation 3 min, novices) sont à mesurer (vision : 40 à 60 % de victoires par camp sur 20 parties).
- **Commissariat à 3 sorties** (L32) : le bâtiment actuel n'est **pas vérifié** ; s'il n'en a qu'une, il faut le changer (lot 08).
- **« Point disputé » retiré** : L31 réserve la pause du compteur à une force de l'ordre debout ; deux groupes de voleurs dans le même cercle extraient donc chacun leur tour sans se bloquer. À revoir à l'essai si le QG veut garder les duels entre voleurs.
- **Profils avant Nakama** (L35) : les résultats restent locaux, aucun essai public avant.
- **Réserve absente en jeu** (M4) : aujourd'hui la réserve ne se lit qu'au salon (`UHotPointSalon`). Tant que le lot 05 ne la rend pas lisible par le serveur de la partie, l'écran de retour ne propose que le kit de base. Parade : le n° 4 bis marche d'abord avec le kit de base seul, la réserve s'y branche ensuite.
- **Extraction à tout moment (Q8, créateur, 16/11)** : B6, le n° 8 et l'essai `HotPoint.Partie.Convoi` changeront quand les modalités seront décidées (`96`). Parade : les heures d'ouverture et le départ sont lus dans `Extraction.csv` (`fenetres_s`, `continu_s`, `partir_des_s`) ; la décision changera d'abord des lignes de table, le reste est à chiffrer à ce moment-là (non vérifié).
- **Attente au fil du rasoir** (M8) : 4 min 28 s pour un critère de 4 min 30 s ; allonger n'importe quel délai (agonie, menottes, délivrance, écran) casse le critère. Parade : l'essai `AttenteMax` refait le calcul à chaque changement des tables.
- **Perte totale et envie de rejouer** : perdre tout à chaque vie peut décourager les nouveaux. Parade : kit de base gratuit, simulateur de l'économie du lot 05 (M11 : jamais à court plus de 2 parties), question posée au créateur à l'essai du n° 4 bis.

### Objection au socle

Aucune ouverte. Tranchées : bouclage « voleurs comme policiers » → L15 (confirmée par le créateur le 16/11, Q2) ; relève « à la prochaine réapparition » → L14 ; compteur des voleurs partis → L17 ; compteur de la police → M3 ; attente la plus longue → M8 ; ce que portait le mort → M2, tranché par le créateur le 16/11 (Q1 : tout tombe au sol 4 min).

## (l) Contradictions avec GAME_DESIGN.md

Note du 16/11 : les textes 2, 11 et 15 gardent le départ « dès 35:00 » (L1) ; **à revoir** : le créateur veut l'extraction à tout moment (16/11), propositions dans `96`.

1. **§1, premier paragraphe** — actuel : « À 40:00, les **SWAT** donnent l'assaut ; à 45:00, les **militaires** arrêtent tout le monde. » — remplacer par : « Chaque joueur a **4 vies**. À 20:00, le **SWAT** entre en ville ; à 30:00, l'**armée** ; à 44:00, l'armée **boucle** la ville et arrête les voleurs ; à 45:00, tout voleur encore libre perd son butin. Jamais plus de **7 forces de l'ordre** à la fois, hors militaires du bouclage. »
2. **§1, tableau « Déroulé »**, lignes 35:00, 40:00, 44:00, 45:00 — remplacer par : « | 20:00 | **Le SWAT entre en ville** : les places tenues par l'IA passent au SWAT IA (relève hors de vue en 60 s) ; insignes SWAT des joueurs actifs | » ; « | 30:00 | **L'armée boucle la ville** : les places IA passent aux militaires de combat | » ; « | 35:00 | Les points d'extraction restent ouverts jusqu'à la fin, tirés à nouveau toutes les 3 min ; on peut **partir avec le convoi** | » ; « | 40:00 | **Dernier convoi** : l'extraction rapporte 25 % de plus | » ; « | 44:00 | **Bouclage** : des militaires intouchables, en plus des 7 places, arrêtent les voleurs qu'ils atteignent | » ; « | 45:00 | Fin : tout voleur encore libre perd butin et équipement emporté (sauf poche sûre). Bilan | ».
3. **§1, « SWAT et militaires »** — texte du lot 03, (l) 1 (propriétaire du passage).
4. **§1, « Résultat de partie »** — actuel : « Les conditions précises de victoire sont définies dans le système de fin de partie » — remplacer par : « **Victoire** : voleurs = dollars extraits ; police = 100 % du butin des arrêtés + 50 % des sacs de morts ramassés (ce que portait le mort tombe au sol 4 min : créateur, 16/11) + butin non sorti à 45:00 ou pris au bouclage, plus 500 $ par arrestation confirmée (IA comprises). Le plus gros total donne **+20 % d'XP** à tout le camp ; égalité : personne. »
5. **§1, tableau « Le risque du butin », ligne « À l'extraction »** — actuel : « un policier qui apparaît interrompt » — remplacer par : « le compteur s'arrête tant qu'une force de l'ordre debout à moins de 30 m le voit (section 10) ».
6. **§3, « Police, SWAT et militaires »** (SWAT de chaleur, places, novices, insigne) — textes du lot 03, propriétaire des places, novices et phases (L25). Ce lot demande seulement que ces textes disent : 7 places dès 0:00, militaires du bouclage hors places, reprise 90 s (joueur) ou 30 + 60 s (IA).
7. **§6, « Mise à terre »** — actuel : « sinon il réapparaît au commissariat après **30 s** […] **Sans limite de réapparitions** : la police ne perd jamais un joueur » — remplacer par : « Après une vie perdue, il réapparaît à l'intérieur du commissariat après **10 s**, protégé 10 s. **4 vies**, comme les voleurs ; éliminé, sa place passe à un novice après 90 s. »
8. **§7 point 6, « Équipes et apparition »** — texte du lot 05, (l) 6.
9. **§8, fin de « Déroulé »** — actuel : « Il n'y a pas de vies » — remplacer par : « Une arrestation confirmée coûte **une vie** sur 4 et tout ce que le voleur porte, sauf la poche sûre (créateur, 15/11) ; être délivré à temps ne coûte rien. » (Le texte complet de la perte, qui remplace la décision du 11/11 « l'arrêté garde 10 % de son butin et les armes qu'il avait équipées », est celui des lots 02 et 05, M1.)
10. **§9, « Pas libéré à temps »** — actuel : « planque tirée au hasard, sans policier à moins de 50 m » — remplacer par : « il réapparaît à un **point tiré au hasard**, à plus de 150 m de toute force de l'ordre et à plus de 200 m du lieu de son arrestation, dès qu'il valide l'écran « Retour en jeu : choisis dans ta réserve » (10 s au moins, 20 s au plus), avec ce qu'il y prend sous son plafond, ou le kit de base. Aucun achat pendant la partie. Spectateur seulement s'il n'a plus de vie. » Même phrase pour la mort, et retirer « il réapparaît avec le kit de base » (§9).
11. **§10, « Extraire le butin »** — actuel : « Le voleur y reste **30 s** ; un policier en vue interrompt l'extraction » — remplacer par : « 9 points, 3 tirés à chaque ouverture, puis toutes les 3 min de 35:00 à 45:00 (préavis de 30 s aux voleurs). Le voleur reste **30 s** dans un cercle de 10 m ; le compteur s'arrête si une force de l'ordre debout à moins de 30 m le voit ; il repart à zéro si l'on sort plus de 3 s. Avant 35:00, on dépose et on continue ; dès 35:00, on peut **partir avec le convoi** et garder son équipement. »
12. **§10, dernière puce** — actuel : « Une victoire se compte **par cavale** » — remplacer par : « La victoire se compte au **compteur unique** (section 1) ; les cavales sont mesurées à côté. »
13. **§12, « Matchmaking »** — actuel : « la police totale est de **voleurs + 2** (7 au plus) » — remplacer par : « la police a toujours **7 places** dès 0:00, complétées par des IA ; avec moins de 5 voleurs, les places au-delà de voleurs + 2 sont des **novices**. Déconnexion libre : 30 s sur place, place gardée 120 s. Inactif : retiré à 180 s. »
14. **§14, « Hypothèses à tester »** — remplacer « La sirène à 35:00 » par « Les phases de 20:00 et 30:00 », « Police totale = voleurs + 2 » par « 7 places toujours tenues » et, ligne « Libération (section 9) », « 2 min 30 s » par « 90 s ».
15. **§16, lignes « Victoire d'équipe » et « Extraction du butin »** — remplacer la proposition par : « **Décidé (créateur, 15/11)** : compteur unique, +20 % d'XP (section 1) » et « **Décidé** : 9 points, 3 ouverts, 30 s, rotation toutes les 3 min après 35:00, partir avec le convoi dès 35:00 (section 10) ».
16. **§16, « Changer de camp en cours de partie »** — remplacer par : « Non : le camp est fixé pour la partie (comme *Valorant*) ; on change au salon. »
17. **§14, « Hypothèses à tester »** — `GAME_DESIGN.md` n'a aucun chiffre d'attente la plus longue (recherché) ; ajouter : « Attente la plus longue sans jouer : au pire **4 min 28 s** (2 min 30 d'agonie + 8 s de menottes + 90 s + 20 s d'écran de retour) ; critère : 4 min 30 s (M8). » Les « 4 min 18 s / 4 min 20 s » de L3 ne sont écrits que dans le socle.
18. **§6, tableau des armes, ligne « Pistolet »** (« 3 tirs/s ») : texte du lot 02 (M10 : 3,33 tirs/s) ; ce lot n'y touche pas.

## (m) J2, `01.0` et `01.1` — méthode (06/12, session Développement, ordre du chef)

**Ce qui existe** (lu le 06/12) : les tables sont écrites depuis l'atelier B (`Data/Partie/Partie.csv`, `PartieMoments.csv`, `Extraction.csv`, `Data/Interface/Annonces.csv`), conformes à B1 (0:00 police, 20:00 SWAT, 30:00 armée, 35:00 extraction continue, 40:00 convoi, 44:00 bouclage, 45:00 bilan, soit « 40 min + 5 »). L'horloge du serveur aussi (`UHotPointPartie`, service du monde, indépendant du mode de jeu ; état répliqué `AHotPointPartieEtat` : moment, heure de référence et heure du serveur ; chaque client calcule le chrono depuis l'heure du serveur ; `HotPoint.Partie.AllerA`, `Vitesse`, `Etat` ; `UHotPointForces` recalé dessus, `caler_forces` 1 ; 40 essais `HotPoint.TR1.*` dont `TR1.Partie.Reseau`, serveur dédié + 2 clients, 50 ms par sens et 1 % de pertes). **Ce qui manquait** : (1) la partie ne démarrait jamais seule (`cartes_auto` vide) : dans le vrai jeu, aucune horloge ; (2) rien à l'écran (« chrono : pas encore branché »).

**Décisions** :
1. `01.0` est **faite** (tables présentes et conformes) : rien à réécrire. Une seule source par chiffre.
2. La partie **démarre seule sur la Ville Neuve** (`cartes_auto = L_VilleNeuve`), sur le serveur, au départ du monde : comme *Hunt* ou *The Division* (Dark Zone), le chrono tourne dès qu'on entre ; les cartes d'essai n'en ont pas.
3. **Bandeau de la partie** sous la boussole (dessin officiel, fiche 07 B2) : « VOLEURS 5/7 · 12:34 · POLICE 7/7 », puis le moment et le prochain en or (« ACTE 1 · LA POLICE · SWAT DANS 7:26 ») ; pendant la mise en place « DÉPART DANS 0:12 ». Noir et or, chrono encadré d'or. Calculé à chaque image depuis l'heure du serveur : aucun écran ne tient d'horloge à lui ; hors partie, rien (aucune fausse donnée).
4. **Abus** : un client qui avance sa propre horloge ne change rien (l'heure vient du serveur ; `TR1.Partie.Reseau` le vérifie avec un client tricheur). **Perdant** : il voit combien il reste et quand arrive la suite. **Identité** : la montée en pression par actes (police, SWAT, armée, bouclage) se lit d'un coup d'œil.
5. **Ce qui change pour le créateur** : dans `Tools\Jouer.bat`, la partie compte maintenant ses 4 vies et se termine à 45:00 (bilan). Écrans d'éliminé, de bilan et de mise en place figée : pas encore (01.10, 01.11, 01.12).

**Preuve** : `TR1.*` verts ; essai réel sur serveur dédié + 2 clients à 100 ms et 1 % (`essai_serveur_dedie.ps1 -Deroule partie`, sonde `controle_dedie_partie.py`) : chaque client écrit, aux mêmes instants du PC, le bandeau de son écran ; `bilan_partie.py` compare (écart ≤ `ecart_chrono_max_s` 0,2 s, mêmes textes) ; captures regardées ; en jeu seul, sauts d'horloge 19:50 → SWAT et 43:58 → bouclage (`controle_partie_ecran.py`).

**Fait (06/12, 22 h 50)** : `01.0` (tables déjà là, vérifiées) et `01.1` (départ seul sur la Ville Neuve, bandeau de la partie, commande `HotPoint.Interface.Chrono`). Preuves :
- `HotPoint.TR1.*` : **74/74 verts**.
- Serveur dédié + 2 clients, 100 ms et 1 % de pertes chez les deux (`Saved/Claude/TJ1/partie`, `bilan_partie.py`) : 14 relevés communs, **pire écart 0,056 s** (toléré 0,2), mêmes textes à l'écran chez les deux, **VERT**.
- En jeu seul (`Saved/Claude/TJ1/partie_ecran`, captures regardées) : départ seul (« 0:21 · ACTE 1 · LA POLICE · SWAT DANS 19:39 »), saut à 19:50 (« SWAT DANS 0:09 »), passage à 20:00 (« ACTE 2 · LE SWAT », annonce SWAT dite), saut à 43:58 (« BOUCLAGE · FIN DANS 0:58 »).
- **Non vérifié / à savoir** : sur un serveur dédié la partie part au démarrage du serveur, même sans joueur (le départ à la mise en relation viendra avec `01.12`) ; « POLICE 7/7 » compte les places tenues, IA comprises (règle L12) ; le bandeau « flash info » n'est pas dessiné (lot 07 n° 7). Vu en passant, **hors de ce changement** : sur serveur dédié, un joueur immobile au point de départ tombe à terre 60 s après son arrivée (santé du pack 100 → 0, sans tir ni choc écrit) ; même chose avec la partie éteinte (`Saved/Claude/TJ1/partie_sans`) : signalé au chef.

## (n) Le joueur « tombé tout seul » à 60 s et l'horloge à l'arrivée (06/12, 23 h, session Développement, ordre du chef)

- **Cause de la chute, mesurée** : le journal du serveur dédié dit « le serveur a retiré à notre santé … » à t+49 s, dans les deux essais. C'est le banc lui-même : `controle.ps1 -Role dedie` met toujours `HotPoint.JoueurPack.JournalReseau 1`, scénario « tir » qui abat `Joueurs[0]` à t+49 (`HotPointJoueurPack.cpp`, vers la ligne 2271). Aucun lanceur du joueur (`Jouer.bat`, version jouable) ne met ce réglage : **le jeu n'a pas de chute**. Correction unique : le déroulé `partie` du banc passe `JournalReseau 50` (aucun tir).
- **Défaut trouvé en passant, corrigé** : au premier relevé après l'arrivée du 2e joueur, les deux chronos différaient de 0,73 s (puis 0,20, 0,18, 0,12 s). Cause : le moteur estime l'heure du serveur par une **moyenne** de 250 relevés (`GameStateBase.cpp`, `ServerWorldTimeSecondsDelta`) qui garde ~25 s les relevés reçus en retard pendant le chargement de la carte. Méthode (celle du NTP et des jeux en ligne) : le retard ne peut que rajeunir un relevé, donc le plus grand décalage reçu est le plus juste. `AHotPointPartieEtat` envoie l'heure du serveur à chaque envoi (`PreReplication`, 4 fois/s) ; le client garde le **plus grand** décalage (serveur − local) des 10 dernières secondes ; `HeureServeur()` l'emploie chez le client.
- **Mesure** (`Saved/Claude/TJ1/partie_3min`, serveur dédié + 2 clients, 100 ms / 1 % de pertes, 3 min 05 de relevés) : **0 chute**, 38 relevés communs, **pire écart 0,062 s** (tolérance 0,2 ; avant : 0,732), ensuite 0,001 à 0,019 s. Capture regardée : joueur debout à 4:25, vie 100, bandeau « VOLEURS 1/7 · 4:25 · POLICE 7/7 ».
- Non vérifié : partie de 40 min complète en réseau (le banc tient 3 min).


## (o) J2, `01.3` — les vies (07/12, session Développement)

- **Ce qui existait** (lu le 07/12) : le compte est tenu par le serveur depuis l'atelier B (`UHotPointViesPartie` : 4 vies, `Partie.csv` `vies` ; mort, abandon, arrestation confirmée, se rendre, décor ; éliminé à 0 ; annonce `DERNIERE_VIE` à la 3e perdue) et branché sur le joueur du pack depuis J1 (`UHotPointJoueurPackSysteme::PerdreUneVie`). Le canal privé de chaque joueur porte ses vies (`AHotPointPartieJoueur::GetVies`). **Ce qui manquait** : l'écran (B2 « Affichage »).
- **Méthode** (repères : *Warzone* Résurgence, *The Finals* : vies restantes toujours visibles près du chrono, petite marque par vie) : 4 crans sous le bandeau de la partie, or = vie restante, creux = perdue ; à la dernière, le cran restant pulse en rouge ; à la réception de l'annonce `DERNIERE_VIE` (envoyée par le serveur), bandeau « DERNIÈRE VIE » le temps de `bandeau_s` (4 s). L'écran ne compte rien : il lit le canal envoyé par le serveur. Trois questions : abus : aucun (affichage seul) ; perdant : il sait toujours ce qu'il lui reste, la dernière est criée ; identité : chaque mort compte.
- **Preuve** (`Tools/joueur/controle_vies.py`, vrai lanceur, jeu seul sans fenêtre, `Saved/Claude/TJ1/vies`) : trois morts (santé mise à 0 par le serveur, agonie 6 s) : journal « Vies : … 3 / 2 / 1 restantes », « VIES ECRAN : 4/4 → 3/4 → 2/4 → 1/4 », « bandeau DERNIERE VIE recu du serveur (4 s) » ; captures regardées : 4 crans d'or ; 1 cran rouge, 3 creux et « DERNIÈRE VIE » au-dessus de « HORS DE COMBAT ».
- **Non vérifié** : en réseau sur serveur dédié (le client lit le même canal répliqué qu'au 01.1, mais aucun essai à 100 ms ne tue trois fois un joueur) ; l'éliminé (0 vie : 01.10) ; liste Tab des vies de son camp (pas dessinée). Vu : le joueur revient au point de départ, faute de points de réapparition (08.2).

## (p) J2, `01.4` — réapparition (07/12, session Développement)

- Les règles existaient (`UHotPointReapparitionPartie`) et le joueur du pack y était branché (J1) ; il manquait les points (08.2). **Fait** avec eux.
- **Preuve** (serveur dédié + 2 clients, 100 ms / 1 %, `essai_serveur_dedie.ps1 -Deroule reapparition` et `-Deroule reapparition_police`, déroulé 51 ajouté au banc) :
  - voleur abattu : vie perdue (3 restantes), revenu 20 s après « tiré parmi 167 points sûrs sur 183 », protégé 5 s ; capture regardée : debout au Faubourg du Port, 3 crans ;
  - policier abattu : revenu **10 s** après au commissariat (cour, provisoire), protégé 10 s (journal ; la capture du policier a été écrasée par celle de l'autre client, même nom de fichier).
- **Non fait** : salle intérieure du commissariat (08.2) ; écran de retour du voleur (07.20 bis, 01.4 bis, 05.7 bis).

## (q) J2, `01.4 bis` — « Valider » sur l'écran de retour : méthode (09/12, session Développement)

- **Ce qui existe** : le minuteur est tenu par le serveur (`UHotPointReapparitionPartie` : écran ouvert à la fin de l'agonie, « Valider » permis dès `retour_min_s` 10 s, retour d'office à `retour_max_s` 20 s ; essai `HotPoint.TR1` vert : refus du policier, refus hors écran, pas deux validations). L'écran (07.20 bis) envoie l'intention par le canal privé (`AHotPointPartieJoueur::ServerValiderRetour`, Entrée ou bouton A). **Manquait** : la preuve en réseau.
- **Méthode** (repères : *Warzone* et *Apex*, retour validé par le joueur dans une fenêtre bornée) : une commande `HotPoint.Partie.ValiderRetour` chez le joueur (envoyée au tic suivant : sous un script Python, le moteur joue les appels « Server » en local, `GAllowActorScriptExecutionInEditor`, `Engine/Private/Actor.cpp` `GetFunctionCallspace`) ; le serveur écrit « « Valider » accepté … » ou « refusé ». La sonde `controle_dedie_retour.py` valide à t+50 (pas encore à terre : **refus** attendu) et à t+68 (écran ouvert vers t+55, permis dès +10 s : **accepté**, retour avant les 20 s).
- **Trois questions** : abus : valider plus tôt que 10 s est impossible (serveur) ; un client qui valide pour un autre ne peut pas (le canal n'appartient qu'à lui) ; perdant : il choisit quand revenir entre 10 et 20 s ; identité : rythme tenu, aucune attente morte.
- **État (09/12, 22 h)** : code écrit, **pas encore compilé** (le créateur jouait : rien de lourd sur le PC) ; essai réseau à faire sur le port 17777 (`essai_serveur_dedie.ps1 -Deroule retour -Dossier retour -Retard 100 -Pertes 1 -Port 17777`), qui échoue désormais si le serveur reçoit un autre nombre de joueurs que prévu.
- **VERT (09/12, 22 h 50)** (serveur dédié + 2 clients, 100 ms / 1 %, port 17777, 2 joueurs sur 2 (`Saved/Claude/TJ1/retour`, 09/12 22 h 50)) : « Valider » à t+50 **refusé** pour les deux joueurs (pas sur l'écran) ; à t+68 **accepté** pour le joueur abattu (« à 129,8 s, écran ouvert à 113,1 s, valide dès 123,1 s ») et retour **immédiat** (16,7 s après l'ouverture au lieu de 20) ; le joueur debout : refusé.

## (r) J2, `01.9` — bouclage et fin, vus dans le vrai jeu (18/12, Claude chef)

**Méthode** : les règles (bouclage 44:00, fin 45:00, bilan, militaires) étaient déjà écrites par l'atelier B ; d'abord **mesurer** ce qui se passe dans le vrai jeu (serveur dédié + 2 clients, 100 ms / 1 %), puis corriger seulement ce qui casse. Nouveau déroulé réseau `fin` (55) : à t+10 le 1er joueur devient policier et la partie passe à 43:55 ; sonde `Tools/joueur/controle_dedie_fin.py` (captures toutes les 5 s jusqu'à +97 s).

**Mesure avant** (`Saved/Claude/TJ1/fin0109`) : annonce « BOUCLAGE » chez les deux clients, militaires arrivés, bilan envoyé à 45:00 ; mais **trois défauts** :
1. l'armée a aussi arrêté le **policier** (`arrete_police` = 1 dans `Data/PoliceForces.csv`, d'après GD §1) alors que la décision du créateur (GD §19, 16/11, question 7) dit « n'arrête que les voleurs » ; §19 est postérieur, il l'emporte ;
2. le voleur arrêté perdait toute l'interface (plus de personnage : l'écran se retirait) et voyait le sol, sans savoir pourquoi ;
3. à 45:00, aucun écran de bilan : sol vide.

**Corrigé** :
1. `arrete_police` = 0 (CSV et table livrée `DT_PoliceForces` refaite par `Atelier.CreerTablesPolice`) ; l'essai `HotPoint.Police…` attend 0 et cite §19.
2. et 3. **Écran de fin** plein, noir et or (direction artistique), dessiné même sans personnage (`UHotPointInterfaceJeu::RemplirEcranFin`) : « ARRÊTÉ PAR L'ARMÉE · Le bouclage t'a pris : tu es hors de la partie · Ce que tu portais est saisi par la police (ta poche sûre est gardée) · Bilan de la partie dans m:ss » ; puis au bilan : « FIN DE LA PARTIE · VICTOIRE DE LA POLICE / DES VOLEURS / ÉGALITÉ · butin des voleurs, saisi par la police, arrestations · Toi : … ». C'est une version simple : les vrais écrans de fin (podium, XP, retour au salon) restent `01.11` et `06.8`.

**Trois questions** : *abus* — aucun : l'écran ne montre que ce que le serveur a décidé ; *perdant* — le voleur pris au bouclage sait tout de suite pourquoi et ce qu'il perd, au lieu d'un écran vide ; *identité* — la dernière minute garde sa menace (*Tarkov* : « MIA », l'écran dit clairement qu'on n'est pas sorti).

**Mesure après** (`Saved/Claude/TJ1/fin0109b`) : seul le voleur est arrêté au bouclage ; ses écrans « ARRÊTÉ PAR L'ARMÉE » (compte à rebours) puis « ÉGALITÉ » regardés ; le policier voit le bilan.

**Pas vérifié / reste** : à 45:00 le serveur fige encore tout le monde (« arrêté par la fin de la partie », policier compris, à genoux) : sans effet visible derrière l'écran du bilan ; la caméra du spectateur reste au ras du sol (cachée par l'écran) ; pas de bouton « Rejouer » ni de retour au salon (`01.16`).
- **Aussi corrigé (essais du 18/12)** : les militaires marchaient à 450 cm/s, soit 90 % du sprint du nouveau joueur (500, depuis le 14/12) ; la règle du poursuivant invincible est 70 à 85 % (on lui échappe tant qu'on a de l'endurance : *Mr. X*, RE2) : **400 cm/s (80 %)**, `T07s.Tables` vert. La place du policier qui repère (03.5) part tout de suite quand il a bougé de plus de 3 m (l'état du joueur ne part sinon qu'une fois par seconde) ; `T07a.Reseau` compare la place chez l'invité à celle du serveur. Essais : 101/103 puis T07a + T07s + Police 14/14 deux fois.
