# POINT CHAUD — Règles du jeu

> Titre de travail, modifiable. Ce document contient **les règles en vigueur, et seulement elles**. Quand une règle change, on la corrige ici directement (pas d'historique : Git garde les anciennes versions).
> Tout chiffre est une **hypothèse à tester** en jeu. Style visuel : `STYLE.md`. Plan de production du jeu complet : `PRODUCTION.md`.
> Les décisions de détail sont prises par le QG sur délégation du créateur ; le créateur peut tout changer, surtout après les tests en jeu.
> **20/12/2026** : le **GDD complet** (`Docs/GDD-COMPLET/`, documents `00` à `16`) est **validé par délégation du créateur**. Il entre ici **section par section au fil de la construction** (T58). D'ici là, **une règle validée du GDD complet l'emporte** sur l'ancienne règle de ce document qu'elle remplace (exemple : la sortie à tout moment, `14`, remplace les départs de 10:00, 20:00, 30:00 et « dès 35:00 » dès que T83 est construite).

## 1. Le jeu en une phrase

Un **jeu de tir à extraction** (« extraction shooter », précision du créateur, 12/11) centré sur **police contre bandits** : un jeu en ligne de gendarmes et voleurs **à la troisième ou à la première personne, au choix** (tir ; précision du créateur, 12/11 : « c'est un jeu qui se joue à la 3e personne aussi »), en **parties de 40 minutes, plus 5 minutes bonus**, avec matchmaking (décision du créateur, 08/11), dans un monde ouvert qui **repart de zéro à chaque partie**, fun et arcade : **7 policiers contre 7 voleurs** (14 joueurs au maximum par partie). À 40:00, les **SWAT** donnent l'assaut ; à 45:00, les **militaires** arrêtent tout le monde. Le **profil** du joueur (niveaux, compétences, argent, équipement, tenues, réputation) progresse et est sauvegardé d'une partie à l'autre.

### La partie : 40 minutes plus 5 de bonus (décisions du créateur, 08/11 ; chiffres = hypothèses du QG, à tester)

Repères : *Hunt: Showdown* et *Escape from Tarkov* (parties courtes, butin perdu si l'on n'est pas sorti à temps), *Payday 2* (le butin est un risque), *GTA V* (la réponse de la police grandit avec le désordre).

- **Carte neuve à chaque partie** : lieux pleins, butin remis, voitures à leur place, même heure de départ (18 h 30, décision du 01/01/2027 ; avant : au hasard). Rien ne passe d'une partie à l'autre, sauf le profil.
- **Déroulé** :

| Temps | Ce qui se passe |
| --- | --- |
| 0:00 | Départ : les **équipes de 4** apparaissent ensemble ; voleurs à des points d'entrée tirés au hasard, police au commissariat (section 7, « Équipes et apparition ») |
| jusqu'à 15:00 | On peut **rejoindre en cours** (place libre dans un camp) ; ensuite, plus d'arrivée |
| à tout moment, jusqu'à 44:00 | **Sortir de la ville** : appeler le **fourgon** du passeur ; dès 5:00, une **navette** toutes les 3 min quelque part (section 10) |
| vers 18:00 | Le **yacht** s'amarre 12 minutes, une seule fois par partie (section 6) |
| 35:00 | **Sirène d'état d'urgence**, annoncée à tous : l'assaut approche ; plus que dix minutes pour sortir |
| 40:00 | **Assaut des SWAT** (IA, en force, partout sur la carte) et début du **temps bonus** de 5 minutes : l'extraction reste ouverte et rapporte **25 % de plus** (« dernier convoi ») |
| 44:00 | Les **militaires** bouclent la ville et arrêtent tout joueur qu'ils atteignent |
| 45:00 | Fin : tout joueur encore libre est arrêté, son butin et son équipement emportés sont perdus. Bilan |

- **SWAT et militaires** : PNJ, jamais jouables (section 3). Les SWAT tirent sur les voleurs « armés » comme la police (12 au plus en même temps pendant l'assaut, hypothèse). Les **militaires** n'entrent qu'à 44:00, ne tirent pas et ne peuvent pas être vaincus : ils **arrêtent** tout joueur qu'ils atteignent (à moins de 3 m pendant 2 s), **voleurs comme policiers**. On peut seulement les éviter ou les ralentir (voitures en travers, ruelles). Arrêté par eux = hors de la partie, butin porté et équipement emporté perdus (sauf la poche sûre). Ils arrivent hors de vue près de chaque joueur libre (2 par joueur, 16 au plus) et marchent sur lui à **75 % du sprint** d'un joueur (repère : Mr. X de *Resident Evil 2*, plus lent que le joueur qui court) : on leur échappe en courant tant qu'on a de l'endurance, par les toits, ou en voiture ; une voiture qui roule leur échappe, à l'arrêt (moins de 5 km/h) elle est prise (S10, fiche `TASKS/T07s-swat-militaires.md`).
- **Après la partie** : le **profil** garde l'expérience, les niveaux, les compétences, l'**argent** (sale et propre), les objets débloqués et l'**équipement** qui n'a pas été perdu, les tenues, la réputation, le casier et la prime (section 7, « Progression, équipement et argent »). **Jamais** : le butin porté ou caché, ni les voitures. Pas sorti à 45:00 = butin et équipement emportés perdus.
- **Résultat de partie** : chaque partie produit un bilan individuel et collectif. Les conditions précises de victoire sont définies dans le système de fin de partie et doivent être cohérentes avec les objectifs des deux camps.

### Le risque du butin (décision du créateur, 08/11 : « si ça part directement à la planque, c'est trop facile »)

Le butin ne va **jamais** tout seul au QG. Tant qu'il n'est pas **extrait**, il peut être perdu de sept façons :

| Où est le butin | Ce qui le menace |
| --- | --- |
| **Porté** | Visible ; **ralentit selon sa charge, en 4 paliers** (léger, moyen, lourd, très lourd : plus on est chargé, plus on est lent, jusqu'à ne plus courir ni sauter ; fiche `TASKS/T06s-argent-sac-rangement.md`, D-S6-1 à D-S6-3) ; fait monter le plancher de chaleur (section 4) et rend recherché au-delà de 200 $ (section 8) ; **saisi** si le voleur est arrêté |
| **Voleur à terre** | Le sac tombe **entier** ; n'importe quel voleur le ramasse, la police le saisit (sections 4 et 6) |
| **Arrêté (menotté sur place)** | 90 s pour qu'un voleur le libère ; en attendant, son sac reste sur lui (un voleur peut le lui prendre) ; arrestation confirmée : il perd **tout ce qu'il porte** (butin, argent ramassé, armes, gilet et plaques, objets, soins, outils), saisi par la police ; **seule la poche sûre revient** (créateur, 15/11 ; section 9) |
| **Tué** | Son sac **se détache** et **reste là où il est mort pendant 4 min**, ramassable par n'importe qui (décision du créateur, 11/11, section 4) |
| **Caché** (planque, corbeille, coffre de voiture) | Une cachette, pas un coffre-fort : un sac au plus, trouvée par la police (fouille, scellés) ou par un voleur qui t'a vu le cacher. Rien n'y est sauvegardé |
| **En route vers l'extraction** | L'appel au fourgon donne à la police le **quartier** du voleur, jamais le rendez-vous ; les 3 arrêts de la navette et leurs heures sont connus de tous |
| **À l'extraction** | Monter à l'arrière (**E, 2 s** ; suspendu tant qu'une force debout voit le véhicule à moins de 30 m), puis tenir **350 m de fuite** en fourgon ; le butin sort **sale** (blanchiment : section 7) |
| **Fourgon arrêté ou manqué** | Le voleur garde son sac, sonné 3 s s'il était à bord ; il peut rappeler 2 min après ; pas sorti à 45:00 = **tout est perdu** |

- **Seul le butin extrait** entre dans le profil, comme argent **sale** (section 7). Le **temps bonus** paie **25 % de plus** : le dernier convoi, sous l'assaut des SWAT. Le dépôt direct au QG (décision du 07/11, section 10) est **supprimé**.
- Plus on vole gros, plus on a à perdre : c'est le choix de *Hunt: Showdown* (sortir avec le trophée ou tout perdre) et de *Tarkov*.

**Ambition** (créateur, 12/11) : rassembler les meilleures fonctions des jeux actuels du genre et les réinventer de façon révolutionnaire.

## 2. Cadre

- Une ville **inventée**, inspirée des cités françaises : barres d'immeubles, city stade, snack, scooters, argot, musique, humour de situation.
- Style **3D stylisée semi-cartoon** (« Stylized 3D – Semi-Cartoon Realism », décision du créateur, 12/11), choisi aussi pour **alléger le projet au maximum** (budgets : `STYLE.md` §10): un seul style pour les personnages, les voitures et le décor (`STYLE.md`). Police en **bleu**, bandits en **orange** (pour les bandits, l'orange sert aux repères : pseudo, icône, carte ; leurs vêtements restent libres).
- La ville **vit** : circulation civile légère (décision du créateur, 19/10), **civils qui marchent, qu'on peut voler, braquer ou tuer** (06/11, « comme un vrai criminel »), ambiance sonore de ville, **objets de rue qui cassent** sous les voitures (nuit du 03 au 04/11, puis 05/11), **l'heure qui passe et la météo qui change** (05/11), et **chaque élément de la carte sert à quelque chose** (« carte vivante », 06/11). Tout est dans la section 6.
- Carte de **1,5 km²** (décision du créateur après son essai du 13/11 : « la map est beaucoup trop grande, il faudrait enlever 0,5 km² » ; tolérance de 0,15 km² : de 1,35 à 1,65 km² ; 2 km² du 12/11 au 13/11), d'un seul tenant, sans phase d'agrandissement. **La ville est celle des 8 images du créateur** (13/11 : « la ville qu'on a choisie via les images que j'ai envoyées sera officiellement notre carte » ; « on cherche à reproduire les photos » ; `STYLE.md` §1, `Saved/Claude/Style/references_createur_1311/`) : ville française stylisée et **basse** (« les tours sont trop hautes, on vise quelque chose de léger » : immeubles de 3 à 6 niveaux, aucune tour) [**28/12, secteurs refaits (`TASKS/DA2-ville-par-secteurs.md`)** : le créateur demande des immeubles tous différents ; 3 à 8 niveaux et au plus une tour de 9 à 15 niveaux par îlot (décision du chef, annoncée au créateur, qui peut revenir au plafond)], colline avec un grand édifice visible de partout, fleuve et ponts, vieille ville en pente, marché couvert, gare, avenue à arc, port à grues, marina, campagne au bord. **La carte du jeu est la ville neuve** (décision du créateur, 12/11 : l'ancienne carte, Paris / `L_Ville`, n'est plus la carte du jeu) : une carte faite de zéro pour notre jeu (port, collines, ville sur l'eau, routes très larges façon GTA V, aucune impasse ; fiche `TASKS/TM3-ville-neuve.md`), ramenée à cette taille. Tous les lieux, les horaires et le yacht sont faits sur la ville neuve. Les **bords de la ville** (sol nu) ne sont pas un lieu de jeu : mur invisible, les policiers IA n'y vont pas (décision du créateur, 07/11). **Les ruelles sont pratiques pour les courses et les poursuites**, à pied comme en voiture (créateur, 12/11 ; section 17).
- **Des lieux à braquer** : les **20 lieux** de la section 4, la **pharmacie** (lieu de soins), les **commerces de quartier** (cafés, bars-tabacs, boulangeries, snacks, distributeurs de billets : section 4) et les **grands coups** de la carte vivante (section 6), plus quelques intérieurs utiles (commissariat, planques, boutique). **On entre partout** : un intérieur simple par type de lieu, fait en 4 vagues, avec des croquis avant chaque vague (décisions 5 = A et 8 = A, règle « Décider soi-même » du 07/11 : choix pris par la session documents, `TASKS/JEU-COMPLET.md` §7). **Décision du créateur, 11/11 : tous les bâtiments sont exploitables** (section 17) ; il n'y a plus de simples façades. **Précision du créateur, 12/11** : l'intérieur de **tous** les bâtiments se vole **et sert de cachette aux bandits**. Lieux qu'il cite : boulangeries, armureries, poste de police, pharmacie, magasins, supermarché ; grands coups : **banque centrale** et **musée** (section 6) ; d'autres lieux restent à définir par les sessions. **Ce sont de vrais lieux, pas du remplissage** (créateur, 12/11) : chacun vient d'un asset fourni par le créateur, adapté à la carte et au style dessin animé coloré, comme *ROB RUN* ou *Fortnite* (`STYLE.md` §3) ; un seul **musée**. Les nombres de lieux de la section 4, calculés pour une carte de 4,8 km², ont été **recalculés pour 2 km²** le 12/11 (session carte, étape 1 : zone de jeu de 2,09 km², ruelles, rampes de cascade, emplacement de chaque lieu ; `TASKS/TM3-ville-neuve.md`).
- **Cibles de vol** : les lieux, commerces, employés, civils et leurs objets portés, voitures garées, voitures de police, véhicules prévus pour les grands coups, butin et équipements des joueurs peuvent être volés ou braqués selon les règles de leur système. Les voitures civiles qui roulent dans la circulation ne sont pas volables et ne donnent accès à aucun poste de conduite. Les bus et camions sont exclus de la V1 : aucun modèle, apparition, conducteur PNJ ou système de conduite ne doit être prévu pour eux. Les scooters restent décoratifs et non interactifs tant qu'un système deux-roues n'est pas défini. Le compte du joueur et la protection du débutant restent hors du système de vol.
- **Tout se passe dans le jeu** une fois la partie lancée. Sont permis hors de la partie : l'écran de création du personnage (une fois, section 3) et un **écran de file d'attente** (camp, groupe d'amis, lancer : section 12). La boutique de skins est un lieu de la ville.

## 3. Les deux camps

| | Police | Bandits |
| --- | --- | --- |
| But | Arrêter les bandits recherchés (section 8) | Voler, garder son butin, s'échapper ; s'allier ou trahir |
| Tenue | Uniforme bleu | **Libre** |
| Outils | Couteau et pistolet de départ, percuter, sirène (section 6) ; herse et barrage (version 1). Hors sirène, n'agissent que sur les recherchés | Couteau et pistolet de départ, véhicules, planques, points d'extraction, alliés |
| Aide de l'ordinateur | **Policiers IA à pied** à la place des policiers humains qui manquent (une IA qui conduit en poursuite est trop difficile à faire) | Aucune |

- **À pied : troisième personne (caméra à l'épaule, visée par-dessus l'épaule) ou première personne, au choix du joueur**, touche **V** pour passer de l'une à l'autre, comme *GTA V* ; **troisième personne par défaut** (précision du créateur, 12/11 : « c'est un jeu qui se joue à la 3e personne aussi » ; choix de la coordinatrice : la 3e personne par défaut, comme *GTA Online* et *The Division*). Le serveur décide toujours du tir, quelle que soit la vue. **En voiture : troisième personne**, caméra derrière la voiture, comme GTA V. Passer de l'un à l'autre est **le cœur du jeu** (ci-dessous).
- **Choix du camp en arrivant**, avec des places limitées : **7 voleurs au plus et 7 policiers au plus** (14 joueurs par partie). Si un camp est plein, le jeu propose l'autre. (jeu complet : choix libre.)
- **La police est complétée par l'ordinateur** : chaque place de police sans joueur peut être tenue par un **policier IA à pied**. Leur nombre et leur équipement suivent la chaleur (section 5) et ne dépassent jamais le nombre de places de police libres. Un joueur qui rejoint la police prend la place d'un policier IA. Les **policiers IA postés** (section 6, « La carte vivante ») sont pris sur les mêmes places, **après** la poursuite : ils ne prennent que les places qui restent (décision 7 = B, règle « Décider soi-même » du 07/11 : choix pris par la session documents, `TASKS/JEU-COMPLET.md` §7). Les **vigiles** (section 6), les **escouades SWAT IA** et les **militaires** (ci-dessous) ne prennent pas de place de police.
- **Deux personnages par joueur** (version 1) : un **voleur** dès le départ, un **policier** débloqué au **niveau 12 du voleur** (décision du créateur, 08/11). Niveaux et compétences séparés (section 7).
- Un **policier seul**, sans bandit humain, se balade librement : pas de mission imposée. Il n'attend pas à l'aveugle : chaque **signalement** (alarme, coup de feu, bandit vu…) devient un **appel radio** pour les policiers humains (source, lieu, âge, description : section 5). Réel : le central radio. Les civils ne commettent aucune infraction : ils ne donnent jamais de travail à la police (section 6).
- **Chaque joueur s'habille librement** (tenue, masque, accessoires, déguisement). Seuls certains **objets** sont illégaux (section 8).
- **Personnalisation** (souhait du créateur, 06/11) : chaque joueur **choisit une fois** la tenue, la couleur de peau et la corpulence de son personnage, dans le style du jeu (semi-cartoon, pas de MetaHuman : `STYLE.md`). Méthode à rechercher, puis moment de l'ajouter à décider (`TASKS/TP1-personnages-bandits.md`, note du 06/11).
- **Les objets suivent la logique du réel** : un objet fonctionne comme dans la vraie vie et a des conséquences.
- **Règle pour trancher** une question non prévue : la **logique du réel, simplifiée pour rester arcade et fun**. Pas de simulation réaliste. Tout atelier qui propose une mécanique dit ce qui vient du réel et ce qui est simplifié.

### Police, SWAT et militaires (décision du créateur, 08/11)

Trois forces de l'ordre, comme les étoiles de *GTA V* : plus le désordre est grand, plus la réponse est lourde. **Seule la police est jouable.**

| Force | Qui | Quand | Équipement (hypothèses) |
| --- | --- | --- | --- |
| Police | joueurs et IA | dès le palier 1 | pistolet, mitraillette, fusil à pompe (section 5) ; IA à pied ou **en voiture** |
| SWAT | **IA** | paliers 3 et 4, puis assaut à 40:00 | bouclier, fusil d'assaut, armure plus lourde que le gilet de service |
| Militaires | **IA seulement** | 44:00 | arrêtent tout le monde (section 1) |

- **SWAT IA** : 1 par voleur recherché au palier 3, 2 par voleur recherché au palier 4, **6 au plus** en même temps ; **12 au plus** pendant l'assaut de 40:00. Ils s'ajoutent aux 7 places de police (ce sont les « renforts de police » du 07/11, section 16) et partent 90 s après la perte de la piste. Pendant l'assaut : **2 par voleur libre**, en **ratissage** autour de chaque voleur (sa position à 100 m près, revue toutes les 30 s : ils fouillent le quartier, ils ne voient pas à travers les murs), les pertes remplacées **par vagues toutes les 60 s** (repère : les assauts de *Payday 2*). Tout policier et tout SWAT porte **« POLICE » dans le dos** : jamais confondu avec un voleur cagoulé (S10, fiche `TASKS/T07s-swat-militaires.md` ; tenues tirées au sort, jamais deux allures identiques).
- **Évoluer, pour tout le monde** (décision du créateur, 08/11 : « tout le monde doit pouvoir évoluer, policier ou voleur »). Il n'y a pas de classe SWAT ou militaire à jouer : on **évolue sans changer de rôle**. L'expérience débloque des compétences et des objets (section 7), et les paliers hauts du catalogue donnent un **kit « intervention »** (bouclier, armure lourde, look SWAT) à la police et un **kit « équipe de braqueurs »** (masque, armure, perceuse) aux voleurs. Ouvert à tous, au mérite et au temps de jeu : ni tirage au sort, ni achat avec de l'argent réel.
- **Militaires** : jamais jouables (une armée ne se joue pas à un). Ils n'entrent qu'à 44:00 (section 1).
- **Police IA en voiture** (S10, 13/11, d'après le pack de police IA du créateur) : aux paliers 2 à 4, une partie des policiers IA arrive **en voiture de police** (sirène, gyrophares) et poursuit le recherché qui roule ; quand il est à pied, le conducteur descend et continue à pied. **Une voiture = une place de police** (7 au total, joueurs compris) ; départ : 0 / 1 / 2 / 3 voitures aux paliers 1 à 4, un renfort au plus toutes les 20 s (`Police.csv`). Une voiture de police qui **coince** le recherché à l'arrêt **saisit sa voiture** : il en est sorti et court (section 10, « Voiture saisie » ; il n'est pas arrêté). Le palier rend le conducteur meilleur, jamais la voiture plus rapide ; ni téléportation ni rattrapage caché (fiche `TASKS/T0815-police-voiture.md`, 25/12). Les policiers IA à pied **tirent** (IA de combat de Narrative Pro : à couvert, quelques tireurs à la fois). Raison : sans police en voiture, une fuite en voiture est sans risque. Repères : *GTA V* (patrouilles, poursuite, agents qui descendent), *Need for Speed Most Wanted* (coincer pour arrêter). Détail : `TASKS/T07s-swat-militaires.md`, « Comparaison du 13/11 ».

### À pied et en voiture (le cœur du jeu)

Le jeu alterne sans arrêt : on vole à pied, on fuit en voiture, on saute de la voiture, on se cache à pied. Les deux doivent être aussi agréables l'un que l'autre.

- Le voleur apparaît **à pied, à côté de la voiture qu'il a choisie au salon** (section 7, point 6 ; créateur, 12/11). Il marche, court, saute, **s'accroupit, rampe et grimpe** (décision du créateur, 07/11 : « Un joueur peut s'accroupir, ramper, sauter, grimper »), et **agit sur le monde avec une seule touche : E**, en regardant la chose à moins d'environ 2 m. Deux exceptions : le cri « **À terre !** » d'un bandit arme sortie (touche F, comme dans *Payday 2* et *Ready or Not* ; fiche `TASKS/TP1-personnages-bandits.md`, « Décisions prises », 07/11 ; section 6, « Les civils ») et **poser son sac** (touche G, section 4). Un court message dit ce que fait la touche (« E — Monter », « E — Ouvrir »). Une action longue se fait en **maintenant E** (barre de progression).
- **Ce qu'on peut faire avec E** :

| Action | Quand |
| --- | --- |
| Monter dans une voiture, en descendre, ouvrir une porte | T02c |
| Voler une voiture garée (E maintenu 2 s) : l'alarme se déclenche et le voleur devient recherché | T02c (le vol), T04 (alarme et statut) |
| Crocheter un point de fouille (E 6 s) ou le forcer (Maj + E 2 s), ramasser un sac au sol | T06a |
| Plaquer un recherché (policier), menotter, relever un allié, mettre le butin à l'abri en planque | T08a (section 8) |
| Voler ce que porte un civil : en douce de dos (E maintenu) ou en l'arrachant de face (bandit) | TM2 (section 6, « Les civils ») |
| Boutique, autres objets de la ville | Version 1 ; la « carte vivante » (section 6) en ajoutera après la réponse du créateur |

- **Monter** dans une voiture libre autorisée pour son camp (garage et clés, §7), par la porte conducteur, sans animation (fondu très court, arcade). Une voiture conduite par un joueur est fermée (l'accès à un véhicule occupé suit les règles d'interaction et de sécurité définies par le serveur).
- **Descendre** : touche E. Le personnage sort côté conducteur, ou de l'autre côté si c'est bloqué. Sous **20 km/h** : sortie normale. Au-dessus : il **saute** de la voiture, roule au sol et perd **10 points de santé** ; la voiture continue sur sa lancée. C'est la façon de passer à pied en pleine poursuite (réel : on peut sauter d'une voiture, mais ça fait mal).
- La voiture quittée **reste où elle est**, moteur coupé. Un voleur reprend librement une civile déjà ouverte. Il doit forcer une voiture de service. Un policier reprend une voiture de service sans alarme.
- **Endurance** (les deux camps) : courir la vide ; à vide, on ne fait plus que marcher jusqu'à ce qu'elle remonte. Sans elle, une course à pied ne finit jamais. Réel : on s'essouffle. Chiffres dans `Arrestation.csv` (fiche T08a).
- **Accroupi, ramper, grimper** (décision du créateur, 07/11). Hypothèses : accroupi à 1,8 m/s, la vue des policiers IA sur lui baisse de 30 % ; ramper à 0,9 m/s, de 60 % ; grimper : obstacles jusqu'à 2,5 m (clôture, benne, muret, conteneur, échelle, arbre, toit accessible), 1,2 s. Les **policiers IA ne rampent ni ne grimpent** (navigation) : un bandit leur échappe par les toits et les passages bas, mais un policier **humain** peut le suivre, ce qui compense en partie leur nombre. Détail : `Docs/Propositions/Relais-cachettes-carte.md` §5.
- **Accès aux véhicules** : le serveur valide les droits de conduite selon le camp, le statut du véhicule et les règles de vol. Les voitures jouables peuvent partager une base technique, avec des réglages et comportements adaptés à chaque modèle ou catégorie ; aucun système de conduite unique n'est imposé.

## 4. Boucle de jeu des bandits

1. Cambriolages et braquages dans **13 lieux** (tableau ci-dessous, musée compris ; 20 sur l'ancienne carte de 4,8 km², recalculés pour 2 km² le 12/11 : voir la note sous les tableaux), plus la **pharmacie**, les **commerces de quartier** (second tableau) et les grands coups de la carte vivante (section 6), faits à partir de types réutilisés (un modèle, plusieurs copies avec des variantes). Tous ces lieux, la pharmacie et les grands coups font partie du périmètre du jeu complet ; leur construction suit le plan de production.

| Type | Nombre | Risque (hypothèse) |
| --- | --- | --- |
| Supérette | 3 | Faible |
| Maison ou immeuble | 3 | Faible |
| Armurerie | 2 | Moyen (armes) |
| Bijouterie | 1 | Élevé |
| Entrepôt | 1 | Moyen |
| Banque | 1 | Très élevé |
| Banque centrale | 1 | Maximum (le plus gros coup de la ville ; nom du créateur, 12/11 ; « banque internationale » dans les fiches, `BANQUE_INTERNATIONALE` dans les données) |
| Musée (grand coup, section 6) | 1 | Maximum (un seul musée : créateur, 12/11 ; emplacement réservé `MUSEE_1`, parc de l'Est, en attente de l'asset du créateur) |
| Cathédrale (grand coup, section 6 ; demande du créateur, 25/12) | 1 | Maximum : 6 vigiles le jour, 2 la nuit, 5 caméras, 3 faisceaux mobiles, porte blindée ; entièrement visitable (`TASKS/TG1F-cathedrale.md`) |

| Commerce de quartier | Nombre | Quand | Risque (hypothèse) |
| --- | --- | --- | --- |
| Bar-tabac | 2 | Version complète | Faible |
| Café (le « bar » de la demande du créateur) | 2 | Version complète | Faible |
| Boulangerie | 3 | Version complète | Faible |
| Snack | 1, plus le restaurant rapide (drive) | Version complète | Faible |
| Station-service (boutique) | 1 (la seconde station de la cité reste un décor) | Version 1 | Faible |
| Grande surface braquable | 2 (un supermarché, un hypermarché) | Version 1 | Moyen (vigile, caméras, portique) |
| Distributeur de billets | une grappe par lieu porteur (banque, station, hypermarché, bar-tabac) | Version complète (forcer) | Faible |

   **Nombres recalculés pour la carte de 2 km²** (12/11) : décidés par la session lieux (S13, TBE0 : `TASKS/ASSETS-A-FOURNIR.md`, « Les lieux, recalculés pour 2 km² » : au moins deux de chaque petit lieu, un de chaque grand coup ; repères *GTA Online*, *Payday 2*, *ROB RUN*) et posés sur la carte par la session carte (S9, étape 1 : `TASKS/TM3-ville-neuve.md`) : une supérette dans chacun des quartiers commerces, résidentiel et cité ; **2 pharmacies** (centre, cité) ; **planques : 2** (centre, cité) ; **points d'extraction : 3** (port, plage, rive nord), qui sont ceux qui s'ouvrent aux heures de départ (section 1). Tous les autres bâtiments restent visitables (étape 7). Ces commerces s'ajoutent aux 3 supérettes, dans les proportions de la France réelle (décision du créateur, 06/11 : « Oui, tout A » ; calcul : `TASKS/JEU-commerces.md` §7). Aucun commerce ne rapporte plus qu'un lieu plus surveillé : le café et le bar-tabac restent sous l'armurerie, un distributeur sous la supérette. Chiffres : études `TASKS/JEU-commerces.md` et `TASKS/JEU-distributeurs.md`. Les marques, logos, enseignes, plaques et noms visibles dans le jeu sont exclusivement fictifs et créés pour POINT CHAUD.

   On y trouve de l'**argent** (des billets), de l'**équipement** (objets qui servent à un autre coup : pied-de-biche, badge, carte bancaire, manifeste du cargo ; ils vont dans un emplacement du sac et sont saisis à l'arrestation ; liste et effets : `TASKS/T06s-argent-sac-rangement.md`), des **munitions** et des **armes** plus fortes que le pistolet. Les gros coups sont **débloqués par le niveau** (version 1). Exemple du créateur (07/11) : la **banque** est un très gros coup, ouvert **à partir du niveau 20** ; d'autres zones s'ajouteront au fil du jeu (carte, section 6). Niveau de chaque lieu : `Docs/Propositions/Progression-niveaux-competences.md` §3.

   **Deux façons de fouiller**, un choix à chaque coup : **forcer** (Maj + E maintenu 2 s : alarme tout de suite, un signalement pour la police, section 5) ou **crocheter** (E maintenu 6 s : pas d'alarme tant qu'aucun policier ne voit le bandit, moins de chaleur). Réel : forcer une porte ou crocheter ; comme dans *Payday 2* (furtif ou bruyant). Un point fouillé est vide ; le lieu refait son stock après 10 min. Durées dans `Lieux.csv`.

   **Discret ou bruyant selon le lieu** (décision du créateur, 07/11) : un **petit lieu** (supérette, maison) fouillé en **crochetant** ne prévient pas la police (chaleur +1 ou +2, aucun signalement) ; un **gros lieu** (armurerie du quartier, bijouterie, banque, banque internationale, entrepôt, yacht) a une **alarme silencieuse** qui prévient la police **même en crochetant** : alerte après **20 s** et zone **2 fois plus large** si crocheté, alerte **tout de suite** et zone précise si forcé. Chaque lieu dit s'il a une alarme silencieuse (colonne de `Lieux.csv`). Réel : alarme reliée au central ; comme dans *Payday 2* (banque : alarme silencieuse). Chiffres à mesurer lors de la validation intégrée du système.

   **Dispositifs de surveillance** (décision du créateur, 07/11, système noté 17/20) : chaque lieu a ses **dispositifs** : voisins, caméra, alarme silencieuse, garde, coffre à balise. Chacun est une **source de signalement** (section 5) avec son délai et sa précision, et le bandit peut le **neutraliser** : couper les caméras au coffret, neutraliser le garde, brouiller le relais. Un expert braque une banque sans alerte après avoir neutralisé ses dispositifs. Un voisin ou un garde qui voit le bandit note sa **tenue** (description, section 5). Une supérette a 1 dispositif, une banque 4 ou 5. L'alarme silencieuse ci-dessus est un dispositif parmi d'autres. Données : `Data/Dispositifs.csv` (à créer avec T06a, pour l'ensemble des lieux du jeu). Un dispositif neutralisé revient après un temps réglé (hypothèse : 15 min).

   **Menacer l'employé** (décision du créateur, 07/11 ; idée vue dans *ROB RUN*, remaniée) : dans un lieu qui a un employé (caissier de la supérette, pharmacien, gérant), **braquer une arme sur lui** à moins de **8 m** l'empêche de déclencher l'alarme silencieuse. Au bout de **6 s**, il donne la **clé ou le code** de la réserve (pharmacie) ou du coffre (supérette) : une seule action, deux effets. Si le bandit baisse l'arme, s'éloigne de plus de 8 m ou tire, l'employé appuie sur l'alarme **3 s** plus tard. **Menacer un employé est un braquage, donc une violence** (réponse du créateur du 07/11 à la contradiction relevée ce jour-là : « Vrai criminel gagne ») : même chaleur que le braquage d'un gérant (acte `BRAQUAGE_GERANT`, une violence, proposé par la session piste : fiche `TASKS/T04b-piste.md`, A7 ; à ajouter à `ChaleurActes.csv`), signalée si un témoin la voit (section 5) ; l'employé tenu en joue, lui, n'appuie pas sur l'alarme. L'employé est un civil comme les autres : il peut être frappé, blessé ou tué (« Comme un vrai criminel », section 6) ; blessé ou tué avant la fin des 6 s, il ne donne ni clé ni code (hypothèse, à l'essai). Les employés (caissier, pharmacien, gérant) sont des PNJ dans les commerces de la version complète. Réel : le braqueur qui tient le caissier en joue ; comme dans *Payday 2* (otages). Donnée : colonne `parade` de `Data/Dispositifs.csv`, valeur `MENACE`. Chiffres à mesurer dans des scénarios intégrés du jeu complet.

   **Les commerces ouvrent et ferment** selon l'heure du jeu, sur la ville neuve (horaires de chaque lieu dans `Data/Lieux.csv`, seule source ; horaires usuels en France, `TASKS/JEU-commerces.md` §7 ; la nuit, une supérette, la boutique de la station et le drive restent ouverts ; décision 6 = B, règle « Décider soi-même » du 07/11 : choix pris par la session documents, `TASKS/JEU-COMPLET.md` §7). **Ouvert** : l'employé et des clients sont là. Le bandit vole (à l'étalage, à la caisse, au coffre), **menace l'employé** (ci-dessus), le **braque** arme au poing à portée de E (E maintenu 20 s : il lève les mains et remplit le sac avec la caisse ; le coffre s'ouvre par la clé donnée sous la menace), le **frappe** ou le **tue** (« Comme un vrai criminel », section 6) ; braquer, frapper ou tuer est une **violence** (section 5). **Le bouton** : tenu en joue, l'employé n'appuie pas ; relâché, il appuie 3 s plus tard ; frappé ou blessé, tout de suite ; une seule alarme par visite. Il **riposte** parfois (au plus 10 s après l'acte, jamais contre un policier) : il ne tire que sur un bandit arme en main, s'il a une arme (l'armurier, le buraliste, le gérant de la station et celui de la supérette de nuit ; tout commerce braqué s'arme pendant 1 h ; un étui visible derrière le comptoir le montre), et jamais quand quelqu'un d'autre est sur la ligne de tir ; sinon il frappe. Enfui sans vol, il revient 2 min après le départ du bandit armé. Tué : la scène de crime ne commence que quand on trouve le corps, puis un proche reprend le commerce. Les otages transportés et les boucliers humains sont autorisés comme mécaniques de jeu. Les clients fuient et appellent. Chances et cas : fiche `TASKS/T06c-commerces.md`. **Fermé** : rideau baissé, personne dedans ; on crochète ou on force la porte, comme une fouille ; la caisse est vide, la recette est au coffre du bureau. Après un vol, le rideau reste baissé (« FERMÉ ») pendant la recharge. Le serveur décide de tout. Chaque commerce utilise son horaire de fonctionnement et son état ouvert ou fermé, déterminés par l'horloge du jeu. Les bars sont des **cafés** : on y achète café, soda, sandwich ; **ni alcool ni cigarette consommés** ; les produits de tabac portent uniquement des marques et logos fictifs créés pour POINT CHAUD (section 13).

   **La pharmacie, lieu de soins** (décision du créateur, 07/11 : « il faudra créer un nouveau bâtiment, une pharmacie, où le soin pourra être trouvé »). Un **nouveau type de lieu**, en plus des 20 : c'est là qu'un bandit trouve ses **soins** (section 6). Hypothèses : **2 pharmacies** (centre, cité ; 3 sur l'ancienne carte de 4,8 km², recalculées le 12/11), risque **moyen**, **petit lieu** (crocheté, pas d'alarme), 3 dispositifs (caméra tournante, pharmacien-témoin (il appelle la police s'il voit un délit ; on peut le menacer, voir ci-dessus), détecteur de mouvement dans la réserve fermée : proposition de `Docs/Propositions/Dispositifs-de-surveillance.md`), ouverte de 9 h à 20 h, niveau 2 en version 1, stock refait après **15 min**. Trois points de fouille : la caisse (100-200 pièces), le rayon (pansements, autoinjecteurs) et la réserve (trousses de soins, doses de relevage). **Ouverte** : caisse et rayon, devant le pharmacien ; **fermée** : cambrioler, réserve pleine. Les drogues et médicaments, réels ou fictifs, peuvent être représentés dans le jeu ; leurs usages et effets relèvent de la conception. La police ne s'y sert pas (armoire du commissariat). À construire : le bâtiment de la ville neuve, son intérieur (TM3i-4), ses lignes de `Lieux.csv`, `Butin.csv` et `Dispositifs.csv`. Détail : `Docs/Propositions/Objets-du-jeu.md` §10.
2. Chaque bandit **porte son propre butin** dans un sac. Le porter fait de lui un **recherché** (section 8). **Tué**, son sac **se détache** et **reste là où il est mort pendant 4 min** (argent, objets, outils et soins ; décision du créateur, 11/11, qui remplace « lâché quand il est mis à terre », Q9 A du 07/11) : n'importe qui peut le ramasser (E, 1 s ; un policier le saisit, un voleur le garde), puis il disparaît. **Mis à terre**, il garde son sac. **Arrêté** (arrestation confirmée), il perd tout ce qu'il porte, saisi par la police, sauf la poche sûre (créateur, 15/11 ; section 9). Pour le passer à un allié, il le **pose** (touche G) ou le **lance** (G maintenu : quelques mètres, moins loin s'il est lourd, comme dans *Payday 2* et *Payday 3*) et l'allié le ramasse (E, 1 s) ; un sac posé à la fois par joueur (décision de la session des sacs du 11/11, que le créateur a laissée trancher : sa suggestion du 06/11, Q3 A, était de ne pas le lancer ; raison : passer le butin par-dessus un mur à un allié en pleine poursuite donne un vrai jeu d'équipe face à la police ; fiche `TASKS/T06s-argent-sac-rangement.md`, D-S6-4).
   **Ce qu'on porte** (décisions du créateur, 07/11). L'**argent** du jeu, ce sont des **billets** (« $ » en attendant un nom de monnaie inventé ; le mot « pièces » des anciens documents et de `Data/` veut dire « argent »). Le sac à dos a **six emplacements au départ**, améliorables (niveau, compétences). Les **armes** ont leurs propres emplacements (deux, section 6) et **ne comptent pas** dans les six ; le gilet porté, les munitions et l'argent non plus. Il n'y a plus de « poches » à part : un petit objet volé va dans un emplacement. L'argent n'a **pas de plafond**, mais **plus un bandit transporte de billets, plus c'est de l'argent sale et plus sa chaleur monte** (hypothèse : un plancher de chaleur qui grandit avec l'argent porté). Détail : `Docs/Propositions/Relais-cachettes-carte.md` §1 et §2.
3. Plus on vole gros, plus la **chaleur** monte, plus la police arrive nombreuse et équipée.
4. On **cache** le butin (planque, section 10) pour souffler, et on l'**extrait** pour le garder (section 1, « Le risque du butin ») : seul le butin **extrait** est sauvegardé dans le profil. Il n'y a plus de dépôt direct au QG (décision du créateur, 08/11).
5. L'argent s'emploie hors de la partie, au salon (section 7, « Progression, équipement et argent »). Chaque joueur **réapparaît avec un couteau et un pistolet** (le kit de base, gratuit ; deux armes portées au plus, section 6) ; le reste vient de l'équipement emporté ou se trouve en volant.

**Progression** (version 1) : expérience, niveaux, argent extrait, tenues et réputation forment le **profil**, **sauvegardé sur le serveur** d'une partie à l'autre ; objets et armes ne passent pas d'une partie à l'autre (section 1). Les niveaux **débloquent** les braquages. Un personnage débutant est **limité** (section 7). La police progresse aussi par niveaux.

## 5. La chaleur et la piste (« Le point chaud, c'est toi »)

Décision du créateur (20/10) : **chaque délit laisse une trace chaude sur la carte de la police, et la police suit les traces, pas le bandit.** Trois morceaux : la **chaleur** (combien la ville réagit), la **piste** (où elle te cherche), le **central** (qui fait quoi). Et le bandit **voit la même image que la police**. Genèse et comparaison avec les autres jeux : `Docs/Propositions/Chaleur-point-chaud.md`, `Docs/Recherche/Chaleur-systemes-existants.md`.

### La chaleur (combien la ville réagit)

- **Échelle de 0 à 100**, 4 paliers de 25 points (palier 1 = 1 à 25 … palier 4 = 76 à 100).
- Monte avec chaque acte (points par acte dans `ChaleurActes.csv`) : cambriolage, taille du butin, vol de voiture, coups, tirs.
- **Posture** (réel : « suspect armé et dangereux ») : les actes sont de deux sortes.

| Sorte | Actes | Ce que fait la police IA |
| --- | --- | --- |
| **Délit** | Cambriolage, alarme, butin porté, vol de voiture, vol sur un civil | Le bandit est **« à interpeller »** : elle le poursuit, le plaque et le menotte, **ne tire pas** |
| **Violence** | Coup, tir, percuter un policier, voler une voiture de police ; **braquer, frapper, blesser ou tuer un civil ou un PNJ** (décision du créateur, 06/11 au soir, section 6 « Les civils ») | Dès qu'un acte de violence est **signalé** (vu ou entendu), le bandit est **« armé »** : elle **tire** (armement selon le palier, section 6) |

  La posture « armé » **retombe** quand le bandit perd un palier sans nouvelle violence. Un policier **humain** reste libre de tirer sur tout recherché (version 1 : tirer sur un « à interpeller » coûte de l'Intégrité, section 7).
- Fixe le **nombre et l'équipement des policiers IA** (au plus les places de police libres, section 3) : hypothèse 2 / 4 / 6 / 7 par palier (`Police.csv` ; 7 places de police), pistolet au palier 1, mitraillette au 2, **fusil à pompe** aux 3 et 4 (S10, 11/11 : la mitrailleuse est laissée aux militaires ; repère *GTA V*, où la police monte au fusil à pompe et à la carabine, jamais à la mitrailleuse) ; SWAT au fusil d'assaut ; militaires au fusil d'assaut ou à la mitrailleuse, sans tirer (`Data/PoliceForces.csv`, armes de S8) ; herse (palier 2) et barrage (palier 3) en version 1. Aux paliers 3 et 4 s'ajoutent des **escouades SWAT IA**, hors places de police (section 3).
- À l'écran du bandit : une **jauge à nous, à 4 paliers** (pas d'étoiles comme GTA) et une icône de **posture**.

### La piste (où la police te cherche)

La police n'apprend **jamais** rien par magie : chaque information est un **signalement**, avec une source réelle, un délai, une précision et une répétition. Le bandit peut **éviter chaque source** par son jeu.

| Source | Réel | Délai | Précision | Répétition | Quand |
| --- | --- | --- | --- | --- | --- |
| **Alarme d'un lieu** (fouille bruyante, ou bouton de l'employé sous le comptoir) | L'alarme appelle le central | 0 s | 30 m | une fois | Jeu complet |
| **Alarme d'une voiture volée** | Antivol | 0 s | 30 m | une fois | Jeu complet |
| **Dispositifs d'un lieu** (voisin, caméra, garde, coffre à balise) | Surveillance du lieu, neutralisable (section 4) | selon le dispositif (caméra : 2 s ; garde, vigile ou policier IA posté : 0 s) | selon le dispositif (caméra : 10 m ; garde : 5 m) | selon le dispositif (caméra : toutes les 15 s ; garde : toutes les 2 s tant qu'il voit) | Tous les lieux disposent des dispositifs définis pour leur type ; les données de chaque lieu sont enregistrées dans `Signalements.csv` |
| **Alarme silencieuse d'un gros lieu** | Alarme reliée au central, même si on crochète | 0 s si forcé, 20 s si crocheté | 30 m, × 2 si crocheté | une fois | Les gros lieux concernés utilisent cette alarme dans la version complète ; détails et valeurs dans les données de lieux |
| **Vu par un policier IA** (jauge de repérage pleine) | Il le dit à la radio | 0 s | 5 m | toutes les 2 s tant que vu | Jeu complet |
| **Vu par un policier humain** (étiquette rouge à l'écran 1 s) | Idem, automatique | 0 s | 10 m | toutes les 5 s tant que vu | Jeu complet |
| **Coup de feu** | On l'entend de loin | 0 s | 60 m (pistolet), 40 m (rafale) | à chaque rafale, 5 s au moins | Jeu complet |
| **Témoin civil** (civil à pied ; voiture civile en version 1) | Il appelle avec son téléphone, ça prend du temps ; un civil dont le téléphone a été volé n'appelle pas | 15 s | 50 m + direction | une fois par témoin, 30 s | Avec les civils (TM2), décision du créateur du 06/11 : « petit vol d'être civil vont le voir, ils vont signaler la police » (section 6) |
| **Caméra de carrefour** (voiture recherchée sous un feu) | Vidéosurveillance | 2 s | 10 m + direction | un feu toutes les 15 s | Version 1 |
| **Traceur de la voiture** (sportive, muscle) | GPS antivol | 0 s | 20 m | toutes les 20 s tant qu'on est dedans | Version 1 |
| **Traceur du sac** (balise des caisses du yacht ; bijouterie, banque) | Balise dans le sac | 0 s | 30 m | toutes les 30 s hors planque | Avec le yacht, la banque et les lieux concernés dans la version complète |

- **Un délit discret ne prévient pas la police** (décision du créateur, 07/11) : crochetage d'un petit lieu, vol sur un civil en douce sans témoin. La chaleur monte un peu, aucun signalement. Mais **dès le palier 3**, la ville connaît son visage : **un passant qui le voit** (25 m, 35 m au palier 4 ; 0,6 fois en voiture ou accroupi ; il lui faut un téléphone) **le reconnaît et prévient** : une zone de 60 m toutes les 10 s, 20 m toutes les 5 s au palier 4. **Personne ne le voit : la police ne sait rien** (27/12, demande du créateur : « j'arrive à les semer, mais ils me retrouvent, on ne sait pas comment » ; avant, la position était donnée toute seule). Semer se joue donc en quittant les regards : parc, ruelle, intérieur, planque ; et l'écran dit qui l'a trahi.
- **Le palier décide comment le central traite un signalement** : c'est ainsi que les alertes deviennent de plus en plus précises.

| Palier | Délai de traitement | Précision | Réel |
| --- | --- | --- | --- |
| 1 | 20 s | × 2 | Un appel de routine, mal localisé |
| 2 | 10 s | × 1,5 | Priorité |
| 3 | 5 s | × 1 | Cellule de crise |
| 4 | 2 s | × 0,5 ; chaque passant qui le voit le reconnaît (20 m près, toutes les 5 s), sauf en planque ou point d'extraction | Toute la ville est sur lui |

  Exemple : au palier 1, une alarme de supérette devient un point de 60 m sur la carte de la police **20 s plus tard** (le bandit a eu le temps de partir) ; au palier 4, un point de 15 m en 2 s.
- **Le point chaud** = position, rayon, âge, description. Sans nouveau signalement, son rayon **grandit** à la vitesse présumée du suspect (**3 m/s** à pied, **12 m/s** si le dernier signalement le disait en voiture ; plafond **400 m**) et sa couleur pâlit. Après **90 s** sans signalement, il **disparaît** : la police a perdu la piste, les policiers IA finissent de parcourir le dernier cercle puis s'en vont. La position n'est **jamais donnée en continu**.
- **La description** : chaque signalement note ce qui a été vu : la **voiture et la tenue** dans le jeu complet. Si le bandit ne correspond plus (il a changé de voiture ou de tenue depuis) : la jauge de repérage des policiers IA est **deux fois plus lente**, et l'étiquette rouge n'apparaît aux policiers humains qu'à **20 m** au lieu de 50. Un nouveau signalement rafraîchit la description. Réel : « on cherche une sportive rouge ».
- **Ce que le bandit voit** : son propre **point chaud** (où la police le cherche, à quelle précision, depuis quand), sa posture, et des icônes de ce qui le trahit (voiture signalée ; version 1 : tenue signalée, sac à traceur). **Ce que la police voit** : les points chauds (taille, couleur du palier, âge ; version 1 : flèche de direction et traînée des 30 dernières secondes) et les appels radio.
- Chiffres dans `Chaleur.csv` ; `Signalements.csv` et `Piste.csv` sont à créer par T04b (session piste).

**Les traces** (T04c ; fiche `TASKS/T04c-scene-de-crime.md`). Chaque tir laisse des douilles au sol (10 min), chaque personne à terre, arrêtée ou morte une marque. Un policier relève les douilles (E 2 s) : plaquette numérotée, craie, sachet ; il apprend le calibre, le nombre, l'âge et le nom du tireur s'il est recherché. Le relevé n'est qu'un **rapport** pour la piste : **elle seule décide d'un cercle**, les traces ne donnent aucune zone de recherche. Un bandit peut ramasser ses douilles (E 1 s) et voit quand on a relevé les siennes. Une scène grave est traitée par un relevé (E) ou par un policier **humain ou IA** resté 6 s à moins de 12 m d'une scène sécurisée : elle reçoit alors son ruban ; qui le franchit, sauf la police, le casse. Silhouette à la craie quand la personne est partie ; un mort est couvert d'un drap, mis en housse, emporté. **Aucune trace de sang** (`STYLE.md` §7). Chiffres : `Indices.csv`.

### Le central (qui fait quoi)

- Envoie chaque policier IA sur le point chaud le plus **chaud et le plus frais** (palier × fraîcheur) ; plusieurs bandits recherchés : au prorata des paliers. Conséquence voulue : la **diversion** entre bandits marche sans règle spéciale.
- Fabrique les **appels radio** des policiers humains à partir des signalements : « [Alarme] Supérette du city stade, il y a 20 s » ; « [Témoin] Survêt bleu, sportive rouge, vers le nord, il y a 15 s ». appels radio textuels et vocaux dans le jeu complet.
- **Prime** (version 1) : apparaît au palier 3, monte avec le temps passé aux paliers 3 et 4 et le butin porté, partagée entre les policiers qui arrêtent (section 8). Prime de cavale côté bandit : à définir dans les règles de progression (section 16).

### Redescente : « Se faire oublier »

Réel : la police recherche une description ; quand elle ne la voit plus et qu'on change d'apparence, elle perd la trace. Simplifié en une barre :

- La barre **« oubli »** se remplit quand **aucun policier** (humain ou IA) ne te voit et que tu ne commets pas de délit. Pleine (environ **60 s**) : **−1 palier** (la chaleur redescend en haut du palier inférieur), puis elle repart de zéro.
- **Être vu** : le bandit est dans le champ de vision d'un policier (humain ou IA : un cône, une distance) **et** rien ne bloque la vue (mur, voiture, porte fermée). Pour un policier IA, une **jauge de repérage**, visible du bandit, se remplit en **1 à 3 s** (plus vite de près) ; pleine, il est « vu ». Pour un policier humain, il suffit qu'il le voie à l'écran dans la distance de l'étiquette rouge (section 8). Réel : on remarque quelqu'un en quelques secondes ; simplifié comme dans *Hitman*. Chiffres dans `Police.csv`.
- **Vu par un policier** : la barre se fige. Vu **plus de 3 s** d'affilée : elle retombe à zéro.
- **Nouveau délit** : chaleur en plus et barre à zéro.
- **Plus vite** : en **planque** ×2 ; **changer de voiture** +1/3 de barre (une fois par palier) ; **changer de tenue** (planque ou boutique) +1/3 de barre (une fois par palier).
- **Plus lent** : porter du **butin** ×0,5 : le sac de butin visible (plus de 200 $, section 8) ou un objet lourd à deux mains ; en dessous, rien ne se voit (décision du créateur, 06/11 au soir, fiche `TASKS/T06s-argent-sac-rangement.md`, Q5 A) (le ×0,5 et le traceur du sac sont gardés tous les deux : réponse du créateur à la question Q4 d'argent-sac, A).
- **Palier 4** : la barre ne se remplit **que** dans une planque ou un point d'extraction.
- La **planque n'est pas invincible** : la police garde le dernier point chaud ; si un policier entre et te voit, la règle « vu » s'applique.
- **Chaleur 0** : le statut **recherché** disparaît.

- **Les noms des lieux sont sur la carte, pas sur l'écran** (créateur, 24/12, T89) : M ouvre la carte sans arrêter la partie ; tirer ou viser à pied la range. Elle montre les lieux, les quartiers, les sorties ouvertes à son camp et, pour les voleurs, planques et médecins.
- **Arme sortie = menace locale** (T60, `Docs/GDD-COMPLET/11` §2) : un voleur commence **les mains vides**. Dehors, une arme à feu en main le rend **recherché** (à interpeller, jamais à abattre), **sans signalement, sans chaleur, sans point sur la carte**. Seuls ceux qui la voient réagissent : passant à 15 m (arme baissée : après 3 s ; pointée : 1 s) qui fuit, se couche, lève les mains ou se fige, et n'appelle qu'une fois l'homme armé parti ; caméra (« arme visible ») ; vigile, guichetier et bijoutier, qui laissent 6 s pour la ranger, puis alarme silencieuse ; policier, qui plaque et menotte. Rangée 30 s, hors de vue et sans chaleur : le statut tombe. Au premier tir, coup ou braquage, la règle normale reprend. Chiffres : `Data/PisteReglages.csv` (`arme_*`).

## 6. Armes et objets

- **Chaque joueur réapparaît avec un couteau et un pistolet.** Les autres armes se trouvent **en cambriolant** ; plus le lieu est risqué, meilleures elles sont.
- **Deux armes portées au plus, couteau compris** (décision du créateur, 06/11 : « Modifie cette règle on peut prendre que 2 armes » ; à la question « le couteau compte-t-il ? » : « Couteau compris »). Au départ, le couteau et le pistolet remplissent déjà les deux places. **Touche 1** et **touche 2** prennent en main l'une ou l'autre des deux armes portées (au départ : 1 = couteau, 2 = pistolet). **Prendre une 3e arme remplace l'arme en main**, qui tombe au sol ; n'importe quel joueur peut la ramasser (décision du créateur, 06/11 : « Oui je valide ta proposition »). **Le serveur décide** de tout : ce que porte chacun, ce qui tombe, qui ramasse.
- 4 armes pour la version complète, réglées dans `Armes.csv`. **Noms inventés** (à trouver par les ateliers 04 et 06).
- **Modèles 3D et sons des armes** : pris dans le pack d'armes que le créateur fournira (06/11 : « Nous avons normalement aussi un pack d'armes que je fournirai plus tard ») ; en attendant, le Modern Guns Bundle du projet (`Content/InfimaGames/`, 8 armes, sans son).

| Arme | Où | Dégâts | Cadence | Chargeur | Portée | Chaleur | Particularité |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Couteau | Au départ ; partout (courant) | 25 | 1 coup/s | — | 1,5 m | +1 par coup touché | Silencieux |
| Pistolet | Au départ ; maisons, immeubles | 12 | 3,33 tirs/s | 12 | 40 m | +2 par tir | Rechargement 1,5 s |
| Mitraillette | Supérettes, armurerie (rare) | 7, moins au-delà de 15 m | 10 tirs/s | 30 | 25 m | +4 par rafale | Mêmes munitions que le pistolet |
| Mitrailleuse | Armurerie seulement (très rare) | 9 | 12 tirs/s | Bande de 100 | 50 m | +10 par rafale | Porteur −30 % de vitesse |

- **Armes ajoutées par S8 (11/11, fiche `TASKS/T05c-armes-tir.md`)**, prises dans le pack InfimaGames, noms inventés (couteau « Canif », pistolet « Furet 9 », mitraillette « Guêpe », mitrailleuse « Marteau ») ; le lance-roquettes du pack est écarté (il casse la poursuite) :

| Arme | Où | Dégâts | Cadence | Chargeur | Portée | Chaleur | Particularité |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Pistolet lourd « Taureau » | Maisons (rare), armurerie | 30, −25 % au-delà de 30 m | 1,25 tir/s | 6 | 45 m | +2 par tir | Munitions légères ; 4 balles pour mettre à terre |
| Fusil à pompe « Bélier » | Armurerie, commissariat | 8 plombs de 7, −70 % au-delà de 7 m | 1,1 tir/s | 6 | 20 m | +2 par tir | Munitions lourdes ; 2 tirs à bout portant |
| Fusil d'assaut « Corsaire » | Armurerie (rare), SWAT | 10, −30 % au-delà de 35 m | 9 tirs/s | 30 | 60 m | +10 par rafale | Munitions lourdes ; porteur −5 % |
| Fusil de précision « Faucon » | Armurerie (très rare), garde du yacht | 55 | 0,7 tir/s | 5 | 150 m | +2 par tir | Lunette ; imprécis sans viser ; porteur −10 % ; 3 % d'une voiture par balle |

- **Munitions (S8)** : le stock léger sert au pistolet, au pistolet lourd et à la mitraillette ; le stock lourd à la mitrailleuse, au fusil à pompe, au fusil d'assaut et au fusil de précision. Une arme trouvée en fouille arrive avec un chargeur plein et un chargeur en réserve.
- **Une rafale ne compte qu'une fois** en chaleur (S8) : le premier tir porte l'acte, les suivants sont des coups de feu sans points.
- **Viser** : clic droit maintenu (champ de vision réduit, tir plus précis ; lunette pour le fusil de précision). **Sortir une arme** prend 0,3 à 0,9 s selon l'arme. **Ramasser** une arme au sol : E (un policier la saisit : scellés). La molette passe d'une arme à l'autre. L'arrestation confirmée fait perdre les armes portées, sauf la poche sûre (section 9).

- **Santé** : 100 points, barre visible. Temps pour mettre à terre : environ 3 s au pistolet, 1,5 s à la mitraillette, 1 s à la mitrailleuse (voulu assez long pour que la poursuite continue).
- **Armure** (décision du créateur, 07/11) : une **barre à part** qui absorbe les dégâts **avant** les 100 points de santé. Elle ne se régénère pas et se perd à la mise à terre.
  - **Police** : gilet de service neuf, **+100**, remis à chaque réapparition.
  - **Bandit** : gilet civil acheté à la Planque avec de l'argent propre (niveaux 1, 2, 3 : **+30, +50, +70**), ou **gilet de police récupéré**, **+50** (usé), pris sur un policier mis à terre (E maintenu 4 s) ; le policier en reçoit un neuf à sa réapparition. Un gilet de police est un **objet illégal** (section 8) tant qu'il n'est pas repeint à la Planque. Ce qui se voit : niveaux 1 et 2, le gilet du pack de police ; niveau 3, un gilet lourd militaire ; le gilet de police récupéré devient gris quand il est repeint (fiche `TASKS/TP1-personnages-bandits.md`, « Décisions prises », 07/11).
  - **Améliorer le gilet** : plaques renforcées (**+10 chacune**, 5 au plus, permanentes, atelier de la Planque ou grade de police) et plaques de rechange (**+25 en 3 s**, usage unique). Un seul gilet porté.
  - **Arrestation** (section 8) : le gilet acheté et ses plaques renforcées font partie du kit et sont rendus ; le gilet de police et les plaques de rechange portés sont saisis.
- **Soins** (décision du créateur, 07/11) : pansement **+15 PV en 2 s** ; autoinjecteur **+35 en 3 s** ; trousse de soins **+60 en 8 s**, immobile ; dose de relevage : relève un allié en **2 s** au lieu de 5. Tout soin est interrompu si on est touché. **Touche H** (S5, 12/11, d'après *Apex Legends* et *PUBG*) : le serveur prend le soin du sac qui ne gaspille rien (le plus fort qui ne dépasse pas ce qui manque) ; pendant un pansement ou un autoinjecteur on **marche à 60 %**, sans courir ni sauter ; la trousse se fait **à genoux** ; l'objet ne quitte le sac qu'à la fin réussie (coupé par un coup ou par H : rien n'est perdu) ; pas de soin à terre, en voiture ni les mains prises (fiche T08a, B10 à B13). La **nourriture** des commerces soigne **moins** que les pansements et les médicaments (réponse du créateur du 07/11 : « la nourriture ne soigne pas plus que les bandages et médicaments, elle soigne moins ») ; valeurs dans `Data/Nourriture.csv` (commerces) : petit en-cas **+10**, sandwich ou pizza **+25**, repas **+50** (sur place), plafonné à 100 ; prix **1, 2 et 4 $** ; manger prend **1,6 s**, sans courir ni tirer, et un coup reçu l'arrête ; on peut manger à tout moment (réponse du créateur du 07/11 : « B : plus faible »). Pas de faim. Un aliment occupe un emplacement du sac et n'est pas du butin. On achète ou on vole à manger dans les commerces (section 4) ; un **recherché peut acheter** (le commerçant ne sait pas qu'il est recherché) ; la **police est servie gratuitement** (décisions du créateur, 06/11 : « Oui, tout A »). Ils se portent dans les **six emplacements** du sac, une pile par type (hypothèse : 5 pansements, 3 autoinjecteurs, 1 trousse, 2 doses). On les trouve surtout à la **pharmacie** (section 4), les pansements aussi dans les maisons ; la police les prend gratuitement à l'armoire du commissariat. Les autres objets proposés (effraction, information, véhicules, valeurs) : `Docs/Propositions/Objets-du-jeu.md`, à valider.
- **Rafale** = série de tirs séparés de moins de 1 s.
- **Munitions limitées** : calibre léger (pistolet + mitraillette, un seul stock) **36 au départ** (chargeur plein de 12 + réserve de 24), plafond 90 pour la réserve ; calibre lourd (mitrailleuse) plafond 200. **Boîtes de munitions** : maisons et supérettes +12 léger ; armurerie +36 léger ou +50 lourd. À la réapparition : retour à 36. Police IA : illimitées. Policier humain : se réarme au coffre de sa voiture ou au commissariat. Munitions illimitées avec rechargement : à essayer en T10 (une valeur du CSV).
- **Balles contre les véhicules** : pistolet 0,5 %, mitraillette 0,3 %, mitrailleuse 0,5 % de la vie du véhicule par tir.
- La police IA est équipée selon la chaleur : pistolet au début, mitraillette puis mitrailleuse aux paliers hauts.
- **La violence de gameplay est autorisée** : menacer, frapper, blesser et tuer des personnages. La représentation visuelle du sang et du gore suit la règle graphique de `STYLE.md`.

### Mise à terre

- Santé à zéro = **mis à terre**, pas mort. Le joueur à terre **rampe lentement** vers un abri (S5, 11/11 ; comme *Apex Legends*, *PUBG*, *The Division 2*) : sur le ventre en avant, sur le dos en reculant face à la menace, moins vite qu'en rampant exprès (chiffres dans `Arrestation.csv`) ; il ne rampe plus quand quelqu'un le relève ou le menotte. Un policier IA à terre ne rampe pas.
- **Bandit à terre** : un policier peut le menotter ; un allié le **relève en 5 s** (il repart avec **50** de santé). Il **ne se relève jamais seul** : un compteur d'agonie de **2 min 30** tourne (créateur, 15/11) et, sans relève ni menottes avant la fin, il **meurt**. Un joueur à terre **ne peut plus être frappé**. Les autres voleurs **choisissent** : le relever, l'ignorer ou lui prendre son sac (section 7).
- **Policier à terre** : un collègue le **relève en 5 s** ; sinon il **meurt** au bout de **30 s**. Un policier a **2 vies** par partie (créateur, 10/12) : à sa 1re mort il réapparaît au **commissariat** ; à la 2e il devient **spectateur** de ses collègues, et sa place est tenue par un **policier IA à pied** (section 3), pour que la ville garde toujours 7 policiers. Détails : section 9 bis.
- **Clic gauche** : frapper (couteau) ou tirer. Chiffres dans `Sante.csv`.
- **Touches d'arme** : **1** et **2** pour les deux armes portées (voir plus haut), **R** pour recharger ; le rechargement démarre tout seul quand le chargeur est vide ; changer d'arme annule un rechargement en cours. Un tir raté compte quand même (munition en moins, chaleur, coup de feu entendu). **Pas de tir ni de changement d'arme en voiture** (décision du créateur, 07/11). Les armes et interactions fonctionnent dans les espaces intérieurs et extérieurs du jeu.

### Conduite V2 (base blanche du 24/10 ; source unique décidée le 30/10)

**On repart de zéro.** Tout l'ancien code de conduite et tous ses réglages sortent du projet (les trois anciennes voitures, le pilote de poursuite, les CSV de conduite, le pack Drivable Cars Advanced, la Silvia S15) ; ils restent dans Git au repère `sauvegarde/avant-base-blanche`. Pourquoi : trop d'instructions empilées en 8 jours, l'IA réconciliait au lieu de construire.

**La mission, en entier** : construire un système pour conduire dans la ville neuve. La conduite doit être **très rapide en vitesse et en accélération**, et **tourner très vite dans les virages**. Rendu très dynamique ; système **léger, simple et doux** : peu de réglages, pas de surcharge.

- Les ressources de conduite peuvent venir de `D:\ingenering\PACK_CONDUITE`, d'autres packs fournis, de Fab, de plugins ou d'outils adaptés. Les ressources peuvent être examinées et utilisées ; seuls les garde-fous généraux d'`AGENTS.md` §7 restent applicables. **S'il manque un élément**, il le note dans `TASKS/T02z-MANQUANT.md` (quoi, pourquoi, format attendu) et le créateur le fournit ; un manque bloquant arrête la tâche. Copier des fichiers de ce dossier vers le projet est nécessaire et permis (licences notées dans `Docs/Licences/LISTE.md`). Le reste de `D:\ingenering` (la carte) est le travail d'Ibrahim : on n'y touche pas.
- **Très arcade** (créateur, 12/11 : « ce que je veux, c'est une conduite très arcade » ; 13/11 : « tourner encore mieux », « un vrai drift », turbo « pas enfantin » ; réglée par S17, fiche T02p) : la voiture **pivote et tourne court** dans les rues, même vite (3,5 g en ville, 2,6 g à 200 km/h, comme *Rocket League* : rayon 8 m à 60 km/h, un coin de rue à 80 km/h en 1,2 s) ; **jamais de glisse non demandée** ; le **drift** se lance d'un coup d'Espace en virage, **se tient au gaz** et **se règle au volant** (26° volant au milieu, 38° en braquant dans le virage ; *CarX Street*, *Need for Speed Heat*, *Forza Horizon*) ; contre-braquer ou lâcher le gaz le referme en une demi-seconde ; **le drift recharge le turbo** 2,2 fois plus vite (*Burnout*, *Ridge Racer*) ; le **turbo** (Maj) se voit sans dessin par-dessus l'image, en réalisme stylisé : flammes aux échappements, bords de l'image qui filent, vue qui s'ouvre en douceur.
- **Modèles et conduite** : les modèles de véhicules peuvent être distincts ; aucun système de conduite unique n'est imposé. Les comportements et réglages sont définis par catégorie ou par modèle selon les besoins du jeu.
- **Caméra** : la seule chose conservée. Caméra libre à la souris, 5,25 m derrière, 2,05 m de haut (20/20 du créateur, 23/10). On n'y touche pas.
- **Toute façon de coder est permise** (C++, Blueprint, plugins, packs, autre langage) ; **aucune méthode ni exemple imposés** : Claude Code se débrouille et explique ses choix dans son rapport.
- **Règles de conduite et de réseau** : le serveur fait autorité sur la simulation multijoueur. L'interface de réglage du jeu est réservée au joueur : sensibilité, touches, son, musique et autres paramètres de ce type. Aucune personnalisation de performances en garage n'est prévue sans décision distincte du créateur. La manette, l'aspiration automobile et les véhicules banalisés sont autorisés. Le rapport physique/fréquence d'images, le lien des effets de caméra avec la physique et les effets de ralentissement temporel en réseau sont des choix de conception, pas des interdictions.
- **Jugement** : l'essai du créateur dans la ville neuve (le tour d'essai avec portes et touche R est gardé comme outil de mesure), une note sur 20 et une phrase. **Le brief ne change pas** tant qu'une première version n'a pas été notée ; une nouvelle idée ou vidéo va dans la section 16.

### Véhicules

- **Stationnement.** La Ville Neuve compte 676 places de rue. Les modèles légers restent visibles à distance et les voitures se volent sur place. Les six voitures d’essai près des anciens départs utilisent aussi des modèles de rue. Les 20 modèles du garage restent réservés aux joueurs et au service de police.
- **Rares.** À chaque nouvelle carte, le serveur tire 10 modèles distincts parmi 30 et les répartit entre les quartiers. Les rares n’apparaissent pas dans le stationnement ordinaire.

- **20 carrosseries jouables** : 10 de police et 10 de bandits, chacune avec son propre modèle 3D (`Data/Carrosseries.csv`, `Content/Vehicules/Carrosseries/`). Les voitures jouables peuvent partager une conduite ou avoir des comportements distincts. Les voitures de police peuvent être marquées ou banalisées. Toutes les marques automobiles, tous les logos, emblèmes, inscriptions, plaques et noms de modèles visibles sont fictifs et créés pour POINT CHAUD. Les voitures civiles de circulation sont des véhicules légers pilotés par l'IA : elles ne sont ni volables ni conduisibles par les joueurs. Les voitures garées et les voitures rares restent des objectifs de vol ; aucun camping-car n'est inclus dans la V1. Aucun bus ni camion n'est inclus dans la V1. Les voitures sont rangées dans Git LFS.
- **Règle primordiale (décision du créateur, 19/10) : une voiture trop abîmée devient inutilisable, comme avec un « moteur cassé ».** Toutes les voitures ont les **mêmes points de vie** (`vie_max`) ; la voiture de police s'abîme aussi, mais **moins** que celle des voleurs. Les **chocs** et les **balles** en retirent, et **le serveur décide**. À **0**, le moteur est cassé : la voiture s'arrête sur sa lancée, **personne ne peut la relancer ni y monter**, le conducteur en descend avec E. La règle vaut pour **toutes les voitures**, dans les **deux camps**.
- **L'état se voit et s'entend avant la panne** : fumée de plus en plus épaisse, vitres cassées, carrosserie abîmée, moteur qui tousse. Une voiture ne devient jamais inutilisable sans signal.
- **Percuter** est un outil de la police : quelques chocs bien placés mettent hors service la voiture d'un recherché. Une voiture de police ne retire aucun point de vie à la voiture d'un non-recherché (section 8). Les **balles** seules y arrivent rarement (section 6, « Balles contre les véhicules »).
- **Dégâts des véhicules** : le système peut intégrer des effets progressifs sur la puissance, la tenue et les autres paramètres de conduite, en plus de la panne finale ; les comportements sont définis par le système de dégâts.
- **Épave** : elle reste sur place un temps réglé (hypothèse : 3 min) et sert d'obstacle, puis la voiture revient intacte à son point de départ. Un véhicule de police abîmé est réparé ou remplacé au **commissariat** (30 s ; version 1). Une voiture personnelle détruite est perdue pour la partie. Le modèle gratuit est toujours disponible au prochain départ. Une voiture achetée coûte 10 % de son prix à remettre en état au garage après destruction ou saisie.

### Circulation, civils et ambiance (décisions du créateur, 19/10 et 06/11)

- **Circulation civile** : seules des voitures légères de tourisme roulent dans les rues, sous l'autorité du serveur. Elles servent à donner de la vie à la ville et à créer des obstacles lisibles pendant les poursuites ; elles ne sont pas volables, ne possèdent pas d'interaction E de vol et ne peuvent pas être conduites par un joueur. Elles doivent dégager le passage et ne jamais bloquer durablement une poursuite. Aucun bus ni camion ne circule dans la V1.
- **Klaxon** pour toutes les voitures : touche **F** maintenue (manette : stick gauche enfoncé ; référence *Forza Horizon*, *GTA V*) ; trois voix de klaxon réparties entre les voitures ; tout joueur à moins de 150 m l'entend ; le serveur le coupe si le conducteur descend. **Sirène** : un policier au volant d'une voiture de police l'allume et l'éteint (touche **G** : éteinte, puis **deux-tons** de la police française, puis **hurlement** mécanique, puis éteinte ; klaxonner sirène allumée la fait passer en **yelp**, comme dans *GTA V*). Le serveur refuse la sirène à tout autre conducteur, l'éteint quand le policier descend ou que le moteur casse, et la répète à tous les joueurs (`TASKS/TS-sons-voitures.md`). Elle s'entend jusqu'à **600 m** (plus sourde derrière les immeubles), par tout le monde (les bandits aussi) : c'est le signal « la police arrive ». L'éteindre est un choix (approche discrète ou intimidation). La sirène n'a pas d'effet direct sur la chaleur. **Gyrophares** : faits (rampe et gyrophares bleus avec halos sur les voitures de police, voiture banalisée à gyrophare posé) ; la sirène et son son sont tenus par les sons des voitures, les gyrophares par les voitures (fiche `TASKS/TC1-voitures-3d.md`).
- **Voix des voitures** (décisions de la session sons-voitures, 11/11 ; `TASKS/TS-sons-voitures.md`) : **chacune des 20 voitures jouables a sa propre voix** de moteur (avec turbo, soupape, pets, calage, pneus selon le sol, vent, pluie, nitro, portières, chocs selon la matière). **Deux camps reconnaissables à l'oreille** : la police a un moteur d'usine (voix plus sage, peu de pets), les bandits un moteur préparé à échappement sport (plus de pets) ; références : voitures de flotte de *GTA V*, voitures préparées de *NFS* et *GTA Online*. Le son ne décide rien : chaque machine le calcule d'après l'état que le serveur réplique ; seuls le **klaxon et la sirène** sont des états décidés par le serveur. Un moteur cassé (règle primordiale) s'entend : toux, perte de tours, dernier pet, silence. Aucun camion ni bus en V1 : leurs sons ne sont pas joués.
- **Sons des objets** (décisions de la session sons-interaction, 11/11 ; `TASKS/TS-sons-interaction.md`) : **une bibliothèque commune de 700 sons** (portes de 11 types, tiroirs, caisses, coffres, distributeurs, appareils, radio de police, téléphone, menottes, documents, billets) sert tous les systèmes. **Le serveur décide de l'action ; le son est joué chez chaque joueur proche**, d'après l'état répliqué. Portées : porte 15 à 40 m selon le poids, tiroir ou placard 8 à 12 m, **forçage 60 m** (il trahit le bandit : « comme un vrai criminel »), perceuse 25 m (*Payday 2*), téléphone qui sonne 25 m ; le **crochetage est discret** : 4 m, entendu par le bandit seul. Un mur étouffe les portes et les outils (*Escape from Tarkov*). Un son manquant reste muet ou provisoire jusqu'à sa livraison.

### Ambiance sonore (décisions de la session ambiances, 11/11 ; `TASKS/TS-ambiances.md`)

- **Un fond par quartier, par heure et par météo**, fondu sur environ 35 m de part et d'autre de la limite (centre : rue et passants ; port : grands axes et trains ; résidentiel et parcs : oiseaux ; plage : vagues ; cigales le jour, grillons la nuit). La pluie, l'orage et le vent suivent la météo (section « L'heure et la météo ») ; le tonnerre arrive après l'éclair, retardé selon la distance. **Chaque joueur entend la même ville** : l'heure et la météo viennent du serveur, aucune donnée de plus sur le réseau.
- **Le fond reste sous les sons du jeu** (pas, tirs, sirènes), comme dans *Rainbow Six Siege* ; au plus 14 voix d'ambiance, les sons des joueurs passent d'abord.
- **Décision de la session ambiances qui remplace la consigne d'origine (« sirènes » parmi les bruits lointains) : l'ambiance ne joue ni fausse sirène ni faux coup de feu.** Raison : la sirène est le signal « la police arrive » et un tir un signal de combat ; un faux signal tromperait les deux camps. Références : *Rainbow Six Siege* (rien ne doit masquer ni imiter les sons des joueurs), *Payday 2* (les sirènes sont celles de l'assaut).
- **L'église sonne les heures** (un coup par heure, de 7 h à 21 h, audible à 1,1 km) : comme une heure de jeu dure 12 min (01/01/2027), les joueurs entendent passer le temps.
- **La faune se tait après un bruit fort** (tir, explosion) : oiseaux, foule et enfants baissent dans 120 m, puis reviennent en 25 s ; circulation, vent et pluie continuent (*Red Dead Redemption 2*, *Far Cry*). Le tir appelle `SignalerBruitFort` chez chaque machine qui le joue.
- **Écho selon le lieu** : ruelle, rue bordée, dessous de pont, tunnel, parking, entrepôt, église ; **dedans, la ville s'étouffe** (30 % du volume, voix sourde) et chaque lieu a son fond (brouhaha de bar avec match à la télé, ventilation, pluie sur la tôle) ; **sur un toit**, le vent monte et la rue perd ses aigus. Effet de passage (Doppler) des voitures qui s'approchent.
- **Vie lointaine** : scooters qui passent, perruches des parcs, musicien de rue le soir, fête au loin la nuit, chantier sous les grues le jour, pétards loin dans la cité la nuit (rares, filtrés ; à couper si l'essai du créateur les prend pour des tirs).
- Une partie de ces sons est **fabriquée** (mer, cigales, grillons, cloche) en attendant de vrais enregistrements demandés au créateur.

### Les civils (décisions du créateur, 06/11 ; fiche `TASKS/TM2-circulation-pietons.md`)

Ils remplacent les « quelques piétons » du 19/10. Le créateur, mot pour mot : « il faut tout type de civile […] des SDF tout type de perosnne que on peut trouver dans la vrais vie qui sont facilment identifiable comme les jillet jaine des racaille des hommes daffaire ect... » ; « Fais attention à leur tête, leur corpulence et leurs couleurs, ils doivent être de tout type de couleur avec barbe ou sans barre les cheveux aussi » ; « Faut pas oublier que c'est PNG vont marcher, tous les objets qui tiennent sur eux, peuvent servir à voler ( au bandit) ».

- **Qui** : tout type de civil qu'on reconnaît d'un coup d'œil (homme et femme d'affaires, gilet jaune, jeune de cité, sans-abri, touriste, livreur…), avec **toute la diversité** : couleur de peau, corpulence, âge, cheveux, barbe ou non. La liste vit dans `Data/PNJ/Civils.csv`. La couleur de peau varie à l'intérieur de chaque type : elle n'est liée à aucun type de civil ni à aucun crime (section 13). Style : `STYLE.md`.
- **Ils marchent** sur les trottoirs, apparaissent et disparaissent près des joueurs, hors de leur vue ; le **serveur** les crée et les fait marcher. Ils s'écartent des voitures et **ne bloquent jamais** une voiture de joueur. **Ils peuvent être blessés et tués** (décision du créateur, 06/11 au soir, ci-dessous « Comme un vrai criminel ») ; la violence est autorisée ; le niveau de détail visuel relève de la direction artistique (section 6). Leur nombre se règle par CSV, jusqu'à zéro, d'après la mesure du coût sur un serveur à 14 joueurs (départ : 6 par joueur, 60 au plus, fiche TM2).
- **Ce qu'ils portent se vole** (sac à main, mallette, sacoche, sac à dos, appareil photo, cabas, téléphone ; portefeuille et montre sans modèle 3D). **Deux façons** (choix du créateur, 06/11) : **en douce, de dos** (E maintenu, discret) ou **en arrachant, de face** (rapide ; le civil crie, s'enfuit et appelle la police). Le **serveur décide** (bandit, distance, objet encore porté) ; l'objet volé devient du butin du bandit (dans un emplacement du sac). Un sans-abri ne porte rien à voler (carte vivante, « Ce qui reste dehors », validée le 06/11). La **poussette** d'une mère de famille ne se vole pas, son sac à main si (section 13 ; décision du créateur, 06/11 au soir, fiche `TASKS/T06s-argent-sac-rangement.md`, Q4 A). Durées et distances : `Data/PNJ/ObjetsPortes.csv` (à créer, TM2).
- **Réactions** : un civil qui voit un délit s'alarme, fuit, puis appelle (source « Témoin civil », section 5) ; sans téléphone, il n'appelle pas. Voler un civil sans arme est un **délit** ; le braquer, le frapper, le blesser ou le tuer est une **violence** (section 5). **Tout vol remarqué rend « recherché »**, même petit (décision du créateur, 06/11 : « Oui forcément petit vol d'être civil vont le voir, ils vont signaler la police donc tu seras recherché ») ; **un vol en douce, de dos et sans aucun témoin, n'est pas remarqué** (réponse du créateur du 07/11, posée par la session des civils : « Ne s'aperçoit de rien ») : ni cri, ni fuite, ni appel, aucun signalement, un peu de chaleur seulement (section 5) ; un témoin est un autre civil qui voit le vol (vue, distance et angle : fiche TM2) ; un petit objet va dans un emplacement du sac (les « poches » n'existent plus depuis le 07/11).
- **Comme un vrai criminel** (décision du créateur, 06/11 au soir, qui remplace « ne peuvent pas être blessés » et « pas de civil menacé avec une arme ») : « on s'en fou, modifié la régle on peut eléminé des pnj ou des civile faire en sorte que tout soit possible et optimisé tout ca comme un vrais criminele si il a une arme il peut le faire si il veut négosié ou lé volé il peut mais si il le vole il le pnj s'en rends comte toutes suite et meme parfois le pnj peut sortie une arme et tirer sur la persone qui veut le voler ou il peut le tapé ». Donc, pour **tout civil et tout PNJ** : le bandit peut le **voler**, le **menacer arme au poing pour obtenir ce qu'il veut** (« négocier » : il obéit, donne ce qu'il porte, dit le code de sa carte), le **frapper** ou le **tuer**. **Un vol à l'arraché, ou en douce devant un témoin, est remarqué tout de suite** par le volé (en douce, de dos et sans témoin, il ne s'aperçoit de rien : réponse du créateur du 07/11) ; **parfois** le volé **frappe** le voleur, ou **sort une arme et tire** sur lui (légitime défense de la victime : ce n'est pas une infraction). Fréquences, durées et armes des PNJ : sessions des civils (TM2) et des lieux, avec des chiffres sourcés ; actes et chaleur : piste (T04b). Vol remarqué ou non, et qui devient recherché : voir « Réactions » ci-dessus.
- **« À terre ! »** (décision du créateur, 06/11 au soir, à la banque : « tenir la foule », QB7 = B de `TASKS/TB1-banque.md`) : un bandit arme sortie crie et pointe son arme (touche F ; un cri à la fois : pas de nouveau cri avant la fin du geste) ; les PNJ proches se couchent et n'appellent pas tant qu'un bandit armé reste là ; 10 s après son départ, ils se relèvent, fuient et appellent. Les otages peuvent être emmenés et utilisés comme boucliers humains ; leurs mécaniques sont à concevoir. Dans les commerces et dans la rue, selon les règles des sessions commerces et civils.
- **Les civils sont des victimes** (décision du créateur, 11/11) : ils ne commettent **aucune infraction** et ne sont **jamais recherchés** ; la police ne peut ni les menotter ni les toucher (section 8). Ils peuvent être volés, braqués, pris en otage ou tués par les bandits.

### Les PNJ qui travaillent (décisions du créateur, 06/11 et 07/11)

Le créateur, mot pour mot : « faut des PNJ qui gèrent des bars ou des bars-tabacs, afin qu'ils soient cambriolés ».

- **Qui** : caissiers et caissières, buralistes, cafetiers, boulangers, pharmaciens, guichetiers, vendeurs, et une serveuse de terrasse ; hommes et femmes, avec toute la diversité des civils ; rien n'est lié au commerce ni au quartier (section 13). Les clients sont des civils (0 à 2 à la fois dans un petit commerce).
- **Leurs modèles** : 3 tenues de travail (tablier : café, bar-tabac, boulangerie, snack ; polo de caissier : supérette, station, grande surface ; blouse blanche : pharmacie), chacune en homme et en femme, soit 6 personnes choisies pour couvrir la palette des peaux et des âges, plus la serveuse de terrasse (décision du créateur, 06/11 : « Oui, tout A »). Faits par la chaîne des civils.
- **Leur journée** : ils arrivent et repartent aux heures d'ouverture et travaillent au comptoir (section 4) ; postés **dans la version complète** (section 4, « Menacer l'employé »).
- **Pendant un vol** : section 4. Comme tout civil, ils peuvent être volés, braqués, frappés ou tués (« Comme un vrai criminel », ci-dessus) ; certains ripostent. Ils ont toujours un moyen de prévenir (le bouton, ou un téléphone qu'on ne peut pas voler ; hypothèse). Chaque réaction est un signalement (section 5).
- **Version 1** : le commerçant **reconnaît une tenue signalée** et sonne dès que le bandit entre ; changer de tenue (boutique, planque) l'évite ; la « marque du boucher » le fait refuser de servir (décision du créateur, 06/11 : « Oui, tout A » ; fiche `TASKS/T06c-commerces.md`).
- **Les gardes ne sont pas des PNJ qui travaillent** : vigiles (PNJ armés) et policiers IA postés (« La carte vivante », ci-dessous).
- **Coût** : ils comptent dans le plafond des civils (60) et restent immobiles tant qu'ils ne réagissent pas.
- Détail : `TASKS/T06c-commerces.md` (session commerces) ; modèles : session civils.

### L'heure et la météo (décision du créateur, 05/11)

Le créateur : « mettre l'heur un temps au maps et le faire changé via la météo ». Fait sur la ville neuve (`Source/HotPoint/VilleNeuve/HotPointCiel.*`).

- **L'heure tourne** : une journée de jeu dure **4 h 48** réelles (décision du créateur, 01/01/2027, fiche `TASKS/DA9-duree-du-jour-et-de-la-nuit.md` ; 2 h depuis le 06/11), soit **1 h de jeu = 12 min réelles** : la partie part à 18 h 30, la nuit tombe à la **27e minute** (**13 minutes de nuit** sur 40, 18 avec le bonus) ; **tout joueur voit l'heure de la carte** à l'écran (la même pour tous, décidée par le serveur) ; la partie commence à l'heure dorée (fin de journée, `STYLE.md`). La nuit, les lampadaires et les fenêtres s'allument.
- **La météo change** d'elle-même, au hasard, entre **soleil, nuageux, pluie, orage et brouillard** (chances et durées dans `Data/VilleNeuve/Meteo.csv`) ; le passage de l'une à l'autre prend environ 90 s ; sous la pluie, le sol se mouille.
- **Le serveur décide** l'heure et la suite des météos ; chaque machine en déduit la même heure et le même ciel. Essais `HotPoint.TM3.Ciel.*` ; essai sur 2 machines à faire.
- Pour l'instant, ni l'heure ni la météo ne changent le jeu (conduite, vue des policiers) : section 16.

### Les objets qui cassent (décisions du créateur, nuit du 03 au 04/11 et 05/11)

Le créateur : « J'aimerais vraiment quelque chose comme Forza horizon cinq lorsqu'on fonce sur les arbres ou sur des photos cela nous ralentit, mais on n'est pas stoppé, on voit que c'est détruit » ; « il va y avoir des poubelles des poteaux des objets qui pourront être cassés lorsqu'on roulera dessus comme dans GTA 5 ou dans Forza horizon ».

- **En voiture**, les petits objets de la rue cassent toujours : petits arbres, lampadaires, panneaux, feux, poteaux, barrières, bancs, poubelles, clôtures, cônes, étals. La voiture **ralentit un peu sans s'arrêter**, l'objet part en morceaux, puis il **revient** à sa place (hypothèse : 180 s). La voiture ne prend presque aucun dégât (règle « moteur cassé » : section « Véhicules »).
- **À pied**, ils sont solides. **Restent solides** pour tout le monde : immeubles, gros arbres, murs de pierre, piles de pont, glissières, voitures.
- **Les vitres cassent** (demande du créateur, 07/11 : « les vitres doivent être cassables » ; décision de la coordinatrice) : toutes les vitres (tours vitrées, vitrines, fenêtres des rez-de-chaussée, abribus) cassent d'un coup, aux balles, aux coups et aux chocs de voiture (le mur, lui, arrête la voiture). Le serveur décide et chacun voit la même chose ; une vitre cassée le reste, puis se répare comme le mobilier (180 s, personne à moins de 100 m). Un bris de vitre est un **bruit suspect** : ce que la police en apprend, c'est la session piste qui le décide (comme les gardes qui viennent voir dans *Payday 3*). Détail : `TASKS/TM3e-casse.md`, « Vitres cassables ».
- **Le serveur décide** ce qui casse ; chaque joueur voit la même casse. Réglages par type d'objet : `Data/VilleNeuve/Cassables.csv` (session casse). Sur la ville neuve d'abord (TM3e).

### La carte vivante (décision du créateur, 06/11)

Le créateur, mot pour mot : « Oublie pas chaque élément qu'il y a sur la map doit être vivant, c'est-à-dire que tout ce que tu as créé peut être volé ou bien servir à quelque chose dans un but précis comme le yacht que tu as créé, doit avoir une fonction qui serait peut-être le mieux d'un milliardaire ou dedans il y a des lingots d'or qui peuvent être volé qui est ultra surveillé par exemple ceci est une exemple car ça doit vraiment servir à une fonction ».

- **Le principe** : tout ce qui est posé sur la carte **se vole** ou **sert à quelque chose** dans un but précis (braquer, se cacher, fuir, surveiller…). Un objet sans fonction n'a pas sa place.
- **Les bâtiments** (demande du créateur, 07/11) : chaque bâtiment a au moins son niveau d'entrée utilisable ; quelques grands immeubles de bureaux vitrés, où la police peut entrer (hall, plateaux, escalier, toit accessible) ; intérieurs par kit près du joueur, faux intérieur derrière les vitres plus loin (section 2).
- **Validé par le créateur le 06/11** ; détail (élément par élément, chiffres, colonnes de `Data/VilleNeuve/Fonctions.csv`) : `TASKS/TM3-fonctions-elements.md`. Rien n'est codé.
- **Quatre rôles** : chaque élément **se vole** (dans le sac, ou porté à deux mains s'il est lourd : caisse de lingots, cartons, tableau), **se braque** (crocheter E, lent et discret ; forcer Maj + E, rapide, alarme : comme la fouille), **sert** (cacher son sac dans une poubelle, se cacher dans un conteneur, couper la vue avec le jet d'une borne arrachée, changer de tenue avec le linge des balcons, guetter du haut d'une grue ou du château d'eau, couvert derrière un muret, traverser une barre par son hall…) ou **réagit** (alarme, caméra, garde, témoin : chaque réaction est un **signalement** de la piste, section 5, jamais une information magique).
- **Aucun système à part** : le butin va dans le sac (section 4) et rend recherché (section 8) ; chaque acte donne de la chaleur (nouveaux délits proposés : `VOL_CIVIL_DISCRET` 2, `VOL_CIVIL_ARRACHE` 5, `DEGRADATION` 2, `SABOTAGE` 10, `ALARME_GRAND_COUP` 20, `CAISSE_LINGOTS` 15 par caisse) ; on se met à l'abri en planque ou au point d'extraction (section 10). Ces actes sont des **délits** ; braquer, frapper ou tuer quelqu'un est une **violence** (section 5).
- **Les gardes** (décisions du 06/11 et du 07/11) : **deux sortes**. Les **policiers IA postés**, pris sur les places de police libres (section 3), avec les règles de la police IA ; sans place libre, aucun policier n'est posté : caméras, alarme et appel radio aux policiers humains. **La poursuite passe d'abord** : un policier posté ne prend qu'une place que la poursuite n'utilise pas, et ne quitte pas son poste ; **un seul lieu à la fois reçoit des policiers IA postés** (décision 7 = B, règle « Décider soi-même » du 07/11 : choix pris par la session documents, `TASKS/JEU-COMPLET.md` §7). Les **vigiles** (décision du créateur, 06/11 au soir) : des gardes de sécurité, PNJ **armés**, postés aux lieux à surveiller (banque, bijouterie, yacht) ; ils défendent le lieu plus souvent qu'un civil et donnent l'alerte, mais **ne menottent pas** (ce ne sont pas des policiers) et ne prennent **pas de place de police**. Comme tout PNJ, un vigile peut être braqué, frappé ou tué (« Les civils »). **Qui garde quoi** (tranché le 07/11 par la session carte-tm3, règle « Décider soi-même » ; `TASKS/TM3-fonctions-elements.md`, décision 2) : les lieux privés (yacht, bijouterie, grandes surfaces, port, villa) sont gardés par leurs **seuls vigiles**, sans policier IA posté en plus ; seule la **banque** a, en plus de ses 2 vigiles, **2 policiers IA postés** (`TASKS/TB1-banque.md`, QB8). La police vient à l'alarme. Repères : *Payday 2* (bijouterie), *GTA Online* (Cayo Perico).
- **Le yacht du milliardaire** (événement du jeu complet) : il vient s'amarrer au ponton de la jetée du phare **12 minutes, une seule fois par partie de 40 minutes (vers 18:00)**, annoncé à tous (corne de brume, appel radio à la police) ; on y va à pied par la jetée ; 3 caisses de 4 lingots d'or (50 kg, portées à deux mains, marche à 70 %, 2 par coffre de voiture, balise) ; surveillance maximale (gardes, guetteur au phare, 3 caméras, alarme du coffre) ; trois façons : discrète (couper les caméras au coffret du phare), diversion, en force.
- **La cathédrale** (créateur, 25/12 : « entièrement exploitable, l'un des monuments les plus sécurisés et importants du jeu ») : sur la colline, visible de toute la ville. Tout se visite : nef, clochers jusqu'aux cloches, tribune, galeries, chemins de ronde, sacristie, crypte. **Le trésor est sous l'église** : six reliquaires (750 à 1 050 $ chacun) derrière une porte blindée, au bout d'un couloir à trois faisceaux mobiles. **Trois façons** : discrète (la nuit : le code dans la sacristie, le coffret dans la salle des gardes, passer les faisceaux au bon moment ; **les deux vigiles de nuit se retournent toutes les 12 s** : on passe dans leur dos), par la ruse (en visiteur le jour, puis se cacher), en force (perceuse 180 s, alarme sonore). Cinq sorties : porches, deux portes de côté, sacristie, porte de la crypte. Une fois par partie ; 5 000 à 7 500 $ ; niveau 28 quand les niveaux seront ouverts. Détail : `TASKS/TG1F-cathedrale.md`.
- **Neuf autres grands coups** (version 1) : **musée** (demande du créateur, 12/11 : œuvres inventées, portées à deux mains ; règles à concevoir par la session, 10 jeux regardés d'abord), porte-conteneurs (le bon conteneur parmi des centaines), fourgon blindé sur un trajet fixe, banque centrale (badge volé à un civil), bijouterie (casse-vitrine), voiture d'exposition de la concession (traceur), relais radio de la police (60 s de signalements brouillés), salle des scellés du commissariat (reprendre le butin saisi), villa du collectionneur (tableau inventé).
- **Fuir par la mer** (vedettes pilotables) : version 1.
- **La carte (touche M)** (décision du créateur, 07/11) : la touche **M** affiche la carte de la ville, **sans pause** (on reste dans le monde, visible et vulnérable). Elle montre les quartiers, le QG, les lieux déjà connus, les lieux **verrouillés** avec leur niveau (la banque : niveau 20) et des **zones « bientôt disponibles »** pour montrer aux joueurs que le jeu s'agrandit. Elle ne montre **jamais** la position des autres joueurs ; seul le point chaud s'y affiche (section 5). Version proposée (chantiers visibles dans le monde) : `Docs/Propositions/Relais-cachettes-carte.md` §6.
- **Se cacher** (décision du créateur, 07/11) : un bandit peut se cacher **dans un arbre, dans un buisson, dans un conteneur ou dans une grosse benne à ordures**. On entre sans être vu ; la police peut fouiller les cachettes. Règles proposées : `Docs/Propositions/Relais-cachettes-carte.md` §4.

### Outils de police (jeu complet)

Aucun ne bloque totalement une voiture. Sans effet sur un non-recherché.

| Outil | Effet | Limites |
| --- | --- | --- |
| **Herse** (6 m) | Pneus crevés : −40 % de vitesse max et −30 % de tenue de route pendant 20 s | 2 par voiture ; pose à pied en 2 s ; reste 60 s ; bien visible, donc évitable |
| **Barrage** | 3 barrières en travers de la route | 1 par voiture ; pose en 4 s ; contournable (trottoir, à pied) ou franchissable en prenant des dégâts |

## 7. Personnage, profil, alliances (version 1)

### Personnage

- **Deux personnages par joueur** : voleur dès le départ, policier débloqué au niveau 12 du voleur (section 3). Niveaux et compétences séparés.
- Le joueur peut **supprimer** son personnage **définitivement** : il meurt, avec sa réputation, son expérience, ses niveaux, ses tenues et son argent.
- Un **débutant est limité** : pas de gros braquage (bijouterie, banque…) avant d'avoir le niveau. Détail : atelier 03.

### Progression, équipement et argent (propositions du créateur du 08/11, mélangées et complétées par le QG)

Le créateur donne des **propositions**, pas des ordres : ce qui suit en est le mélange. Repères : *Arc Raiders* et *Escape from Tarkov* (on emporte son équipement et on le risque), *DMZ* de *Modern Warfare 4* (on extrait vers sa base, l'équipement se prépare au hub), *Hunt: Showdown* (primes sur les joueurs), *Payday 2* (argent sale).

**1. Deux carrières, un seul compte**
- Le joueur commence **voleur**. Au **niveau 12** du voleur, il débloque le **policier** (décision du QG sur délégation du créateur : assez de parties pour connaître les règles, pas assez pour priver la police de joueurs ; hypothèse : environ 10 parties ; réglage `Data/Progression.csv`, à monter si la police humaine abonde, à baisser si elle manque). Niveaux, compétences et équipement sont séparés.
- Tant que peu de joueurs ont débloqué la police, ses places sont tenues par des IA (section 3) : la police IA doit être bonne.
- **« Il faut un voleur pour attraper un voleur »** (idée du QG) : le policier hérite d'un bonus de départ selon la spécialité de son voleur (un crocheteur flaire les cachettes et les dispositifs, un pilote démarre plus fort en poursuite). Les deux carrières se nourrissent.

**2. L'expérience sert à tout le monde**
- Elle vient de ce qui compte, pas des kills : voleur = valeur extraite, discrétion, aide aux alliés ; policier = arrestations, butin rendu, civils secourus, aide aux collègues.
- Chaque niveau donne **3 points de compétence** (4 branches par camp, voir « Compétences » plus bas) et **débloque des objets** au catalogue. Les compétences sont des **options plutôt que de la puissance** (écarts petits, plafonnés).
- Il n'y a ni classe SWAT ni classe militaire à jouer : on **évolue sans changer de rôle** (section 3).

**3. L'équipement emporté** (comme *Arc Raiders*)
- Au salon, avant la file d'attente, le joueur compose son équipement avec ce qu'il a débloqué et acheté : armes, gilet, outil, soins, tenue. Il apparaît en partie avec.
- **Kit de base gratuit et illimité** (couteau, pistolet) : personne n'est jamais bloqué.
- **Plafond de valeur** qui monte avec le niveau (hypothèse) : on ne peut pas tout emporter, il faut choisir, et les débutants ne sont pas écrasés. **Précisé le 20/12 (T14)** : une arme de police compte au prix du voleur, pour qu'une arme achetée soit toujours emportable ; un objet seul ne dépasse jamais 60 % du plafond de son niveau.
- **Catalogue** (T14) : tous les objets prévus sont dans `Data/Catalogue/`. La boutique ne vend que ceux qui marchent déjà.
- **Signature** (T65) : chaque action émet de 0 à 3 sur cinq canaux (bruit, vue, mouvement, chaleur, ondes ; `Data/Signature/`). Le lieu et le temps l'étouffent ou la portent. Une arme sortie ne se lit qu'avec les yeux : elle ne donne jamais la position. Seul le serveur connaît la signature d'un joueur.
- **Une poche sûre** : un objet d'**équipement** qui **revient avec toi** après une arrestation ou la fin de partie. Elle est **sur le corps, jamais dans le sac** : elle ne tombe pas avec lui. Elle ne protège pas du vol : tout peut être volé (section 2 ; fiche `TASKS/T06s-argent-sac-rangement.md`, D-S6-5).
- **Le risque** : le sac d'un voleur **tué** (au sol 4 min), **tout ce que porte un arrêté** dont l'arrestation est confirmée (butin, armes, gilet, objets ; saisi par la police, seule la poche sûre revient), ce qui est volé, ou ce qui est encore sur soi à 45:00 est **perdu** (créateur, 15/11). Tout objet au sol est **ramassable par n'importe qui** : un policier qui le ramasse le **saisit** et le porte au commissariat (scellés), un voleur le garde. Après **5 min** au sol, l'objet part aux scellés, que les voleurs peuvent cambrioler (grand coup, section 6). **Extraire avec son équipement, c'est le garder.**
- **Police** : comme pour les voleurs, **tout s'achète à la boutique du salon** selon le niveau (créateur, 12/11 : « absolument tous les équipements s'achètent » ; point 6), avec l'argent propre gagné en service ; le kit de base de police et une voiture de service restent gratuits. L'**armoire** du commissariat redonne pendant la partie ce que le policier a emporté (il réapparaît toujours, section 6) : son équipement acheté n'est pas perdu définitivement. Son risque est le temps et la réputation, pas le stock (choix du chef, à revoir par la session du salon ; repère : *The Finals*, *Rainbow Six Siege* : on achète, on ne perd pas).

**4. Deux argents** (idée du créateur)
- Le butin extrait arrive **sale**. L'argent sale paie le **marché noir** : armes (mitraillette, mitrailleuse), outils illégaux, fausses plaques, masques.
- L'argent **propre** paie la **boutique** : gilets, soins, outils légaux, tenues, accessoires.
- **Blanchir** se fait au salon, tout de suite : l'argent sale devient propre, moins une part perdue de **30 %** ; la salle de blanchiment et les compétences la font baisser, jamais sous **15 %** (T15, chiffres de T101 ; remplace les filières à attendre).
- **Tout a un coût** (T102, 27/12 ; détail : `Docs/GDD-COMPLET/19-ECONOMIE.md`, chiffres : `Data/Economie/Regles.csv`) : le receleur paie la moitié de la valeur d'un objet volé ; au-delà de 2 500 $ sortis par une seule personne, le réseau paie moins ; une voiture a des papiers, une livraison, un entretien, une assurance facultative et une remise en état. Tout est retiré du **gain de la partie**, jamais des économies : rien gagné, rien à payer. Aucun frais jusqu'au niveau 3.
- **Le policier est payé** en argent propre : 10 $ par minute de service, 250 $ par arrestation, 25 % du butin saisi ; bavures et voiture cassée retenues, 30 % au plus.

**5. Les plus recherchés** (idée du QG, comme les primes de *Hunt: Showdown*)
- Chaque extraction réussie fait monter la **prime** du voleur, qui reste d'une partie à l'autre (plafonnée). Un tableau du commissariat affiche les **3 voleurs les plus recherchés de la partie**. La police qui arrête l'un d'eux touche sa prime (expérience et argent propre) ; le voleur qui extrait malgré la chasse touche un bonus. Plus on est connu, plus on est chassé : évoluer a un prix.

**6. Le salon : boutique, inventaire, garage** (rappel du créateur, 12/11 au soir : « les armes et les équipements se font au lobby avant de lancer un matchmaking pour aller sur la map ; pareil, le choix de la voiture se fait dans le lobby ; chaque voiture, chaque arme se fait en fonction des niveaux et se mérite en achetant ; absolument tous les équipements s'achètent et peuvent être stockés au lobby dans son inventaire une fois achetés, dans le shop, comme dans *Arc Raiders* »)
- **Tout se prépare au salon, avant la file d'attente** : les **armes**, l'**équipement** (gilet, outils, soins, tenue) **et la voiture**. On apparaît en partie avec ce qu'on a choisi ; rien ne s'achète pendant la partie.
- **La boutique** (« shop ») vend **tout** : chaque arme, chaque équipement et chaque voiture a un **niveau requis** et un **prix**. On débloque par le niveau, puis on **achète** : rien n'est donné, sauf le kit de base.
- **L'inventaire** (la réserve du salon) garde tout ce qui est acheté ou extrait. Avant chaque partie, le joueur y prend ce qu'il emporte (plafond de valeur, point 3).
- **Le garage** : les voitures achetées y restent. Le joueur en choisit **une** par partie ; c'est sa voiture de départ (propositions : `Docs/Propositions/Voitures-deblocage.md`). Une voiture **volée pendant la partie** n'est jamais gardée (carte neuve à chaque partie, section 1).
- **Jamais bloqué** (choix du chef, comme le kit gratuit d'*Arc Raiders*) : le **kit de base** (couteau, pistolet) et **une voiture de départ** restent gratuits et illimités.
- **Remise en état** du garage après destruction ou saisie selon la règle des véhicules (§6). Les prix, niveaux et devises figurent dans `Data/Boutique.csv`.
- Les **armureries de la carte** restent des lieux à **braquer** (on y vole des armes pendant la partie) : on n'y achète rien.

**6. Équipes et apparition** (décisions du créateur, 08/11)
- Avant la file, on forme une **équipe de 4 au plus** avec ses amis (identifiant `Nom#4821`), voleurs comme policiers. Elle **apparaît ensemble**.
- Par défaut, chaque équipe apparaît à un **point d'entrée tiré au hasard** (au moins 300 m d'une autre équipe, hypothèse) ; la **police apparaît au commissariat**.
- **Une voiture par voleur et par partie.** Le voleur commence à pied face à la voiture de son garage. Le serveur cherche une place libre à 6 m, puis à 8 ou 10 m si nécessaire. Si le choix est indisponible, la Volute Vrille gratuite prend le relais. Une réanimation ne donne aucune nouvelle voiture. En cas de reconnexion, le joueur retrouve les droits qui lui restent.
- **Avant la première conduite**, le propriétaire et les membres de son groupe ouvrent avec E maintenu 0,5 s sans alarme. Un autre voleur doit forcer la porte pendant 2 s et déclenche l’alarme. Après la première conduite, tout voleur peut reprendre la voiture laissée libre. La police utilise uniquement les voitures de service du commissariat ou reprises en ville. Le policier apparaît à pied au commissariat. La cour commence vide. Devant le vestiaire, maintenir **E** sur la borne **Parc auto** fait livrer le modèle choisi au QG à une place libre. La borne rappelle la place si la voiture est déjà garée. Une épave sans conducteur peut être remplacée. Les patrouilles IA gardent leur fonctionnement propre.
- Une équipe complète contre des joueurs seuls peut être injuste : la file regroupe les équipes entre elles quand elle le peut (à tester).

### Identifiant et amis (décision du créateur, 08/11 : « chaque joueur a un identifiant unique et choisit son nom »)

- À la **première connexion**, le joueur **choisit son nom** (3 à 16 caractères). Le jeu y ajoute un **identifiant unique** : `Nom#4821`. L'identifiant ne change jamais ; le nom peut changer (au plus une fois par mois, hypothèse).
- **Ajouter un ami** : taper `Nom#4821`, ou passer par le profil montré avec F2. L'autre doit **accepter** (pas d'ajout forcé). La liste d'amis dit qui est en ligne et dans quelle partie ; on peut **inviter** un ami dans son groupe (4 au plus) pour entrer en file ensemble, **bloquer** et **signaler**.
- Tout cela est géré par **Nakama** (comptes, amis, groupes : `ARCHITECTURE.md` §4 et §7). Le jeu utilise les comptes, amis et groupes gérés par Nakama.

### Carrière (GDD complet `01`, construite le 20/12, T12)

- **Mobile** : chaque joueur choisit pourquoi il joue, un mobile par camp (6 pour le voleur, 5 pour le policier, `Data/Motivations.csv`). Chacun a **4 objectifs de vie** (`ObjectifsVie.csv`) : les trois premiers donnent de l'XP, le dernier **1 point de compétence**. Une récompense ne se touche qu'une fois.
- **Changer de mobile** : au salon seulement ; gratuit la première fois, puis 1 500 $ propres ; les objectifs en cours repartent de zéro, les paliers atteints restent.
- **Rangs** : un nom par tranche de niveaux, de Petite main à Parrain / Marraine, de Gardien à Divisionnaire (`Rangs.csv`, `Grades.csv`).
- **Notoriété** (voleur, 0 à 100 %) : gagnée en jeu, **gardée seulement si on sort libre** ; arrêté, on perd ce qui est en jeu et 5 % de plus ; −1 % par jour réel sans jouer ; un plafond par partie et par source (`Notoriete.csv`, `NotorietePaliers.csv`). *Les gains en jeu seront branchés par T26.*
- **Mérite** (policier) : gagné par les arrestations vivantes, les affaires, les civils secourus ; une bavure en retire toujours (`MeritePolice.csv`). *Gains en jeu : T31, T36.*
- **Bilan** : victoire pleine, victoire amère, défaite honorable, défaite ; sans plan : victoire ou défaite simples (`Bilan.csv`). Le **journal** garde les 50 dernières parties, la liste des **rivaux** les 10 derniers.
- Le serveur décide de tout ; seul le joueur reçoit sa carrière.

### Compétences (GDD complet `06`, construites le 26/12, T13)

- **8 branches de 8** : voleur = Ombre, Butin, Cavale, Réseau ; policier = Enquête, Poursuite, Intervention, Flair. **45 sur 64** ont un effet aujourd'hui ; les autres restent cachées jusqu'à la tâche qui les ouvre (`Data/Competences/`).
- **3 points par niveau** (87 au niveau 30), **+2 par palier de Légende**. Un rang coûte 1, 1, 2, 2 puis 3 points ; une maîtrise 5.
- **Spécialiste d'abord** : les compétences 5 à 7 s'ouvrent à 18 points mis dans la branche, la maîtrise à 50. Tant qu'une branche n'est pas entière, ces portes baissent dans la même proportion.
- **Un plafond par effet**, compétences et planque réunies (`Effets.csv`). Un effet utile à toute la police (zones, signalements) prend le meilleur policier : il ne s'additionne pas.
- **Reprendre ses points** : gratuit la première fois, puis 200 $ propres × niveau ÷ 10, 600 $ au plus ; au salon seulement.

### Planque et commissariat (GDD complet `05`, construits le 26/12, T15)

- **Des installations à construire** : 8 pour le voleur, 6 pour le policier, chacune en 3 ou 4 niveaux (niveau du joueur, prix, parfois des objets volés). Chaque camp a les siennes (`Data/Planque/`).
- **Le logement** du voleur (Loft, Penthouse, Villa, Manoir, Domaine) dit combien d'installations il peut avoir ; il s'ouvre avec la fortune.
- **Les travaux avancent en jouant** : 1 à 3 parties d'au moins 10 min, ou finies par une sortie. Deux à la fois. Finir tout de suite coûte 50 % de plus.
- **Le projet** : l'installation préparée garde à la sortie les objets qui lui manquent au lieu de les vendre. Leur valeur compte quand même pour le camp.
- **« Partir et revenir »** : on garde sa planque, mais une installation dort tant qu'on n'a pas repris son niveau.

### Profil (version 1 complète)

- Rempli **automatiquement** par le jeu à partir des actes du personnage. Le jeu enregistre les actes dès le début de la version 1 ; le profil n'a plus qu'à les montrer.
- **Pas d'affichage permanent.** Un joueur **montre son profil** à un autre avec la touche **F2**, volontairement.
- **6 caractéristiques**, notées de 1 à 5 :

| | Bandit | Police |
| --- | --- | --- |
| 1 | Casier (arrestations subies) | États de service (arrestations faites) |
| 2 | Gros coups (valeur volée) | Butin récupéré |
| 3 | Violence (policiers mis à terre) | Force (bandits mis à terre) |
| 4 | Loyauté (aide ou trahison) | Intégrité (aide aux collègues, pas de tir sur un « à interpeller ») |
| 5 | Cavale (évasions réussies) | Traque (poursuites gagnées) |
| 6 | Discrétion (vols sans être vu) | Flair (bandits retrouvés dans une grande zone) |

- **Titres** à porteur unique, perdus dès que quelqu'un fait mieux, visibles **seulement dans le profil** : « Chef de la ville », « Terreur de la ville », « Fantôme » ; « Commissaire de la ville », « Incorruptible », « Le Chasseur ».
- **Récompenses visibles** (décision du créateur, 07/11 ; idée vue dans *ROB RUN*, où le temps de prison débloque des tatouages) : des **tatouages, brassards et plaques de voiture** offerts aux seuils du profil (exemple : « Gros coups 3 » = plaque dorée). **Purement visuels** : aucun effet sur le jeu, rien à acheter. Le jeu enregistre déjà les seuils dès la version 1 ; les objets viennent en version 2 (section 15). Ce n'est pas le moteur de motivation, seulement un bonus.
- Un groupe peut **exiger un profil** pour braquer ensemble. Un traître n'est pas choisi : il doit se corriger, jouer seul ou supprimer son personnage.

### Alliances et trahisons (décision du créateur, 08/11)

- Entre voleurs, **tout est permis** : s'allier, former un groupe, braquer ensemble, se trahir, se tuer. Repères : *Rust*, *Sea of Thieves*, *Hunt: Showdown*.
- **Groupe** : 4 voleurs au plus (hypothèse ; comme les braquages de *GTA Online* et *Payday 2*). Formé avant la partie avec des amis (« Identifiant et amis ») ou en jeu (viser un voleur, E, il accepte). L'équipe de départ compte dans les 4. Dans un groupe : **pas de tir ami**, la position des membres est visible, le **grand coup** (yacht, banque) se partage à parts égales entre les membres présents. **Quitter** le groupe prend 3 s et prévient les membres. Le **sac reste personnel** : la trahison reste possible.
- **Entre groupes** : aucune règle, seulement la **voix de proximité** (section 11) : se parler, marcher ensemble, se mettre d'accord. Un accord se brise d'un coup de feu.
- **Se tuer entre voleurs** est permis, mais coûte : tirer sur un autre bandit rend **recherché** (section 8), fait du bruit (violence, chaleur de la zone, section 5) et attire la police. Le gain : le sac de la victime (elle le lâche entier, section 4).
- **Un voleur à terre** (section 6) : les autres voleurs **choisissent** de le relever (E, 5 s), de l'ignorer ou de lui prendre son sac. Même choix devant un voleur **menotté** : le libérer (E, 5 s) ou le dépouiller (section 9).
- Négocier avec la police et balancer viennent après les premiers essais (une trahison plaît quand elle est courte et visible ; sinon elle devient du harcèlement).
- Toute trahison est **inscrite dans le profil**. Aucune autre marque.
- **Protection du débutant** (décision du créateur, 07/11 ; constat vu dans *ROB RUN*, où des débutants sont piégés aux points de revente) : le **sac d'un bandit de niveau 3 ou moins ne peut pas être pris à terre par un autre bandit**. La police l'arrête normalement. Le créateur ajoute (07/11, mot pour mot) : « faut etre niveau 16 pour quun jouer de haut range puisse le volé » ; lecture proposée par argent-sac, **à confirmer** : un joueur de niveau 16 ou plus ne prend que le sac d'un joueur de niveau 16 ou plus. À tester (risque : un « mulet » de niveau 3 qui porte pour un ami ; la police garde la parade).

## 8. Arrestation

### Le statut « recherché »

Réel : la police agit sur un signalement. Simplifié : **le jeu fait le signalement** ; aucun policier n'a à juger, donc aucune erreur possible.

- Un joueur devient **recherché** dès qu'il : déclenche une **alarme** (cambriolage, vol de voiture) ; **tire** ou **frappe** quelqu'un ; **sort** une arme à feu ou un objet illégal **dehors** (le couteau, arme de repos, ne compte pas) ; **porte un sac de butin visible** : plus de **200 $** de butin (argent et valeur des objets volés), ou un objet lourd en main (décision du créateur, 07/11, fiche `TASKS/T06s-argent-sac-rangement.md`, Q12 B) ; en dessous, le sac ne rend pas recherché, et un vol en douce sans témoin reste discret ; **vole un civil** et que le vol est **remarqué** (à l'arraché, ou en douce devant un témoin), même un petit objet (décision du créateur, 06/11 ; en douce, de dos et sans témoin, il ne devient pas recherché : 07/11, section 6).
- **Étiquette rouge** au-dessus de la tête, visible seulement quand on le voit et à moins d'environ **50 m** (**20 m** s'il ne correspond plus à la description signalée, section 5). Rien sur la carte, à part le point chaud (section 5).
- La police IA ne **tire** que sur un recherché **« armé »** (posture, section 5) ; un recherché « à interpeller » est plaqué et menotté.
- La police (humains et IA) ne peut **menotter que des recherchés**. Ses **armes et outils ne touchent pas** un non-recherché, et une **voiture de police n'abîme pas** la voiture d'un non-recherché.
- Le statut **disparaît** à chaleur 0. Changer de tenue aide à faire baisser la chaleur, mais n'enlève pas le statut d'un coup.
- Un bandit qui tire sur un autre bandit devient aussi recherché.
- Les policiers ne prennent pas le statut « recherché ».

**Objets illégaux** : arme à feu sortie dehors, sac de butin visible porté (plus de 200 $), objet lourd en main, ou gilet de police porté tant qu'il n'est pas repeint (section 6, « Armure »). Le pistolet de départ **rangé** ne compte pas ; **sorti dehors**, il compte. Le **couteau** en main est l'arme de repos (le joueur l'a en main au départ) : il ne compte pas ; s'en servir pour braquer ou frapper est une violence (section 5) (comme dans le code, `Source/HotPoint/Weapons/HotPointArmes.cpp` ; règle « Décider soi-même » du 07/11 : choix pris par la session documents, `TASKS/JEU-COMPLET.md` §7). Une tenue, un masque ou un profil ne sont **jamais** une raison d'arrêter.

### Déroulé

1. Le bandit recherché est **plaqué** ou **mis à terre** (sa voiture, elle, est **saisie** : section 10).
2. Un policier le **menotte en 4 s** ; un coup ou une balle sur ce policier annule les menottes (un allié peut le sauver).
3. **Menotté, il reste sur place** (décision du créateur, 08/11 : ni fourgon, ni prison), à genoux, vu de tous, avec un **compte à rebours de 90 s** au-dessus de lui (08/12, à régler à l'essai). Il ne peut plus être frappé. Un voleur peut le **libérer** avant la fin ; sinon il **succombe** (section 9). Un bandit plaqué, à terre ou menotté qui **se déconnecte** est arrêté ; le fuyard qui n'est pas tenu suit la règle de l'argent-sac (décision du créateur, 06/11 : « Oui, je valide tout » ; fiche `TASKS/T08a-arrestation.md`).
4. **Menotté, il garde son sac sur lui** pendant les 90 s (un voleur peut le libérer ou lui prendre son sac, section 9). **Arrestation confirmée** : il perd **tout ce qu'il porte** (butin, argent ramassé, armes, gilet et plaques, objets, soins, outils), saisi par la police ; **seule la poche sûre revient** ; rien ne tombe au sol (créateur, 15/11 ; fiches `TASKS/T08a-arrestation.md` et `TASKS/T06s-argent-sac-rangement.md`). Tout ce qui est au sol est **ramassable par n'importe qui** : un policier qui le ramasse le **saisit** et le porte au commissariat (section 7), un voleur le garde. La **prime** du détenu (version 1 ; section 7, « Les plus recherchés ») et les points de service vont aux policiers à la **confirmation** de l'arrestation (fin des 90 s), partagés entre ceux qui l'ont menotté ou gardé. Le couteau et le pistolet du kit de base sont redonnés à la réapparition. Ce qui est en planque est gardé.

Un voleur n'a **pas de vies** : l'arrêté qui n'est pas libéré succombe et devient **spectateur en attente de réanimation** (section 9 bis).

### Plaquage (arrêter sans arme)

**Danger annoncé (T119)**. À pied, le policier se baisse et ses semelles frottent le sol. Le voleur peut encore s’écarter. Le serveur vérifie la portée et l’état des deux personnages au moment de la frappe. Sortir de portée pendant la préparation fait rater le plaquage. Une feinte coûte aussi la récupération.

La préparation dure 0,6 s, la frappe 0,1 s et le repos 0,8 s, à régler dans `Data/Mecaniques/Annonces.csv`. Une frappe ne peut toucher qu’une fois. Pendant le repos, l’attaquant peut être touché et ne peut pas enchaîner un autre geste annoncé. Les tirs des joueurs restent immédiats. Un signal dans le monde ne révèle ni cible ni position sur la carte.

- Un policier (humain ou IA) à pied tente de plaquer un **recherché à pied** qui est à moins de **1,5 m** : touche E pour un humain.
- Le bandit plaqué reste au sol **5 s**. Le policier peut le **menotter** pendant ce temps (**4 s**, E maintenu). S'il n'y arrive pas, le bandit se relève et ne peut plus être plaqué pendant **5 s**.
- Le plaquage ne fait aucun dégât et ne marche pas sur un bandit en voiture.
- La mise à terre par une arme reste possible (section 6).
- L'**endurance** (section 3) décide qui gagne une course à pied. Chiffres de l'endurance et du plaquage dans `Arrestation.csv`, pour les humains comme pour l'IA (fiche T08a, accord de la coordinatrice du 06/11) ; `Police.csv` garde ce qui est propre à l'IA (délai de réaction, vitesse et vue) ; 3 configurations de difficulté comparées dans un scénario représentatif du jeu complet.

## 9. Libération d'un arrêté (version 1)

- **Pas de prison ni de fourgon** (décision du créateur, 08/11) : l'arrêté reste menotté **sur place** (section 8), sous un **compte à rebours de 90 s**.
- **Libération par un voleur** : n'importe quel voleur (allié ou inconnu) peut défaire les menottes avant la fin : **E maintenu 5 s** à moins de 2 m (hypothèse), interrompu s'il est touché. Devant l'arrêté, il **choisit** : le libérer ou lui prendre son sac.
- **Libéré à temps** : l'arrestation est **annulée**. Il est relevé avec **50** de santé, garde ce qui est encore sur lui, reste recherché (sa chaleur ne change pas) et ne peut pas être plaqué pendant **10 s**. Le sauveteur gagne en **Loyauté** (profil, section 7).
- **Pas libéré à temps** : il **succombe à ses blessures** et l'arrestation est **confirmée** : il perd tout ce qu'il porte, saisi par la police ; seule la poche sûre revient ; rien ne tombe sur place (créateur, 15/11, section 8). Il devient **spectateur en attente de réanimation** (section 9 bis) : plus de retour au QG gratuit (créateur, 10/12).
- **Appel de détresse** (idée du QG) : pendant l'attente, l'arrêté envoie sa position à ses alliés et leur parle par la voix de proximité.
- **Garder ou fuir** : la police peut rester près de l'arrêté (c'est un appât : les sauveteurs arrivent), ou le laisser et poursuivre les autres ; elle ne touche ses points et la prime qu'à la confirmation.
- **Balancer** un allié contre sa libération : après les premiers essais (section 7).
- **Arrêté par les militaires** (44:00 à 45:00) : aucune libération possible.

## 9 bis. Mort, réanimation et vies (décision du 10/12)

Suggestion du créateur (10/12) : pas de vies pour les voleurs, spectateurs en attente d'une réanimation chère et difficile à 3-4 lieux ; policiers à 2 vies ; récompenser ceux qui jouent policier. Gardée, précisée par le chef d'après *Apex Legends* (balises de réapparition), *Call of Duty: Warzone* (rachat d'un allié à une station) et *Dead by Daylight* (bonus au rôle qui manque). Elle **remplace** les 4 vies du voleur (01.3) et le retour gratuit au QG.

**Voleur mort** (agonie finie, ou arrêté non libéré) :
- Il n'a **pas de vies** et ne revient pas seul. Il devient **spectateur** : il suit un allié vivant (ou n'importe quel voleur vivant s'il n'en a plus), et voit le prix et les lieux de sa réanimation.
- **Réanimation** chez un **médecin clandestin** : **3 lieux** par partie, tirés au hasard au début parmi 8 emplacements prévus dans la Ville Neuve (arrière-boutiques, garages), montrés aux seuls voleurs sur la carte.
- **N'importe quel voleur** (allié ou inconnu) peut réanimer **n'importe quel voleur mort** : il choisit lequel, paie, puis tient **E 15 s** sur place, interrompu s'il est touché. S'allier ou trahir (section 3) vaut aussi ici.
- **Prix élevé** en argent du payeur : la 1re réanimation d'un même voleur coûte environ **le butin moyen d'un lieu de niveau 2**, puis le prix **double** à chaque fois pour ce voleur. Chiffres dans `Data/Reanimation.csv` (balance-check).
- **Risque** : dès le début des 15 s, la **police reçoit la position** du médecin. Après usage, le lieu **se ferme 3 min**. **Aucune réanimation après 40:00** (arrivée des militaires).
- Le réanimé revient **sur place** avec le **kit de base** (couteau, pistolet de départ, 36 balles), **50** de santé, **chaleur à 0** ; il a déjà perdu ce qu'il portait (sections 8 et 9), sa poche sûre reste.
- **Équipe entière morte** sans réanimation possible : elle est **éliminée**. Ses joueurs regardent la fin ou **quittent sans pénalité**, en gardant l'expérience gagnée et la poche sûre.

**Policier** :
- **2 vies** par partie. 1re mort : réapparition au **commissariat** après **10 s**, kit de service neuf. 2e mort : **spectateur** de ses collègues ; sa place passe à un **policier IA à pied** (section 3).
- Être **relevé** par un collègue (5 s, section 6) ne coûte pas de vie.
- Pas de réanimation pour la police : son renfort, c'est l'IA.

**Bonus de renfort** (pour équilibrer les camps) :
- À l'écran du choix du camp, le camp qui a **le moins de joueurs humains** affiche **RENFORT** : qui le rejoint gagne **+30 % d'expérience et d'argent** pendant toute la partie. En pratique, c'est surtout la police.
- Le policier gagne en plus une **prime d'arrestation** à chaque arrestation confirmée (section 8, déjà prévue) : le bonus s'y ajoute.

**Trois questions** :
- *Abus* : une équipe riche qui réanime sans arrêt ? Le prix double à chaque fois, la police est prévenue et le lieu se ferme 3 min. Un tricheur qui se fait tuer exprès pour changer de place ? Il paie cher et revient sans rien. Choisir la police seulement pour le bonus ? C'est le but : plus de policiers humains.
- *Perdant* : le mort n'est pas puni sans fin. Il regarde ses alliés, voit combien sa réanimation coûte et où, et n'importe quel voleur peut le sauver. Si tout est perdu, il part sans pénalité. Le policier mort deux fois voit l'IA reprendre sa place : son camp n'est pas affaibli.
- *Identité* : chaque mort pèse (comme le butin) ; l'argent sert aussi à sauver un complice ; le médecin clandestin est un nouveau point chaud de la carte, entre voleurs et police.

## 10. Poursuites

- **Cacher le butin** : rester **10 s**, **à pied**, dans une planque sans être vu par la police. C'est une cachette (section 1, « Le risque du butin »), pas une sauvegarde.
- **Extraire le butin** (T79 à T83, construit le 25/12 ; remplace les départs fixes de 10:00, 20:00 et 30:00) : **à tout moment**. Règles complètes : `Docs/GDD-COMPLET/14` ; ce qui a été décidé autrement en construisant : `TASKS/T79-sortie-a-tout-moment.md` (b). Chiffres : `Data/Partie/Extraction.csv`.
  - **Le fourgon.** T maintenue 2 s : le voleur appelle 10 s. Un vrai véhicule vient par les rues (45 à 90 s) à un lieu calme, à plus de 150 m de toute police, attend 60 s, prend 4 passagers (10 s réservées au groupe de l'appelant, puis à qui veut), et fuit sur 350 m. On peut le faire changer de coin une fois. Dernier appel : 44:00.
  - **La police** apprend le quartier de l'appel, puis le lieu exact quand le fourgon y est. Avec un recherché à bord, elle le poursuit et l'arrête comme toute voiture : moteur cassé, ou tenu 5 s. Passagers et sacs sortent alors, et la poursuite continue à pied.
  - **La navette.** Le même véhicule passe à 3 arrêts, toutes les 9 min à chacun, dès 5:00 ; 30 s d'arrêt ; heures sur la carte (M). Partie, elle ne s'arrête plus.
  - **Un sac** posé ou lancé (G) contre le véhicule part sans son voleur, qui reste jouer.
  - **Commission** sur les dollars : 20 % avant 15:00, 10 % jusqu'à 30:00, rien ensuite.
- **Voiture saisie** : à l'arrêt (moins de 5 km/h) avec **au moins un véhicule de police** conduit par un policier à moins de 6 m (ou un policier debout à 2 m) pendant **5 s**, sans mur entre eux. Le bandit **n'est pas arrêté** : il sort et s'enfuit à pied (2 s sans pouvoir être plaqué). Un coup de gaz ne suffit pas à se dégager : il faut s'éloigner de 4 m. Une voiture de police volée est rendue à la police (25/12, 08.15, `DegatsVoitures.csv`).
- Objectif d'équilibre : environ **50 % de victoires par camp** (à mesurer, T10a). Une victoire se compte **par cavale** : arrêté = victoire de la police ; chaleur revenue à 0 = victoire du bandit ; le butin mis à l'abri ou saisi est mesuré à côté (décision du créateur, 06/11).

## 11. Chat vocal

- **Version 1** (dès le test public) : radio d'équipe, **voix de proximité** entendue par tous (la police entend les bandits), muet, signalement. Service existant (EOS Voice ou Vivox), choisi à l'étape V1-A.
- **Communication** : le jeu comprend son propre système de communication prévu par l'architecture ; les joueurs ne dépendent pas de Discord pour les fonctions intégrées.

## 12. Multijoueur

- **Parties en ligne** : matchmaking et serveurs dédiés pour les parties complètes, jusqu'à 14 joueurs (7 policiers et 7 voleurs), avec sauvegarde du profil d'une partie à l'autre.
- **Version 1** : **parties de 40 minutes au plus** sur **serveur dédié**, **14 joueurs au maximum** (7 voleurs, 7 policiers ; les places de police sans joueur sont tenues par des policiers IA à pied, section 3). **Matchmaking** (hypothèses) : le joueur choisit son camp ou « n'importe lequel » et entre en file, seul ou en **équipe de 4 au plus** (elle apparaît ensemble, voleurs comme policiers) ; la partie démarre dès **8 joueurs**, ou après **60 s avec au moins 4** ; la police totale est de **voleurs + 2** (7 au plus), complétée par des IA ; arrivée en cours de partie jusqu'à 15:00. Le camp police n'est ouvert qu'aux joueurs qui ont débloqué le policier (niveau 12 du voleur) ; les autres places de police sont des IA. **Comptes, profils et amis sauvegardés avec Nakama** (serveur de comptes et de sauvegarde, gratuit, hébergé par nous), jamais sur le PC du joueur. Après chaque partie, le serveur redémarre à neuf (`ARCHITECTURE.md` §7).
- **Le multijoueur est primordial** : tout ce qui est écrit doit marcher en ligne. Le code est écrit pour le réseau **dès le début** (le serveur décide).
- **Tir en réseau** : décision du créateur du 11/11 « aucune limite » **remplacée par S8 (11/11, droit donné le 11/11 à 17 h 45)** : des bornes qu'un joueur honnête n'atteint jamais : la position de tir envoyée par le client est remplacée par celle du serveur au-delà de 3 m d'écart, le rembobinage est borné à 0,5 s, la cadence se vérifie sur l'instant annoncé du tir, et c'est le serveur qui tire la dispersion ; aucun tir honnête n'est refusé (essai réseau à 50 ms et 1 % de pertes : 0 refus). Sans borne, un tricheur tirerait depuis l'autre côté d'un mur. Références : *CS2*, *Valorant*, Lyra. Un **anti-triche existant, gratuit, trouvé sur GitHub** (licence vérifiée) pourra s'ajouter ; choix à présenter au créateur avant tout achat ou compte. **Règle (décision du créateur, 07/11) : aucun anti-triche au niveau noyau** (pilote installé dans Windows) ; le serveur qui décide reste la défense principale.
- **Méthode de test** : les **tests réseau automatiques** (2 joueurs simulés dans un seul programme, avec retard et pertes) sont relancés à chaque tâche qui touche à la voiture, au tir ou à l'arrestation ; ils ne coûtent presque rien. Le **premier essai sur 2 vrais PC** reste en T09, puis le test entre amis en T10.

## 13. Règles de contenu (impératives)

- Aucun cliché ni insulte visant une origine. Bandes inventées, membres d'origines variées.
- Le jeu **ne lie jamais** une origine, une couleur de peau ou une religion à un camp ou à un crime. La police arrête sur ce qu'on **fait** et l'**objet illégal** qu'on porte, jamais sur ce qu'on **est**.
- Profil et titres : seulement des **actes passés dans le jeu**.
- Tenues : **déguisements génériques**, aucun drapeau, texte religieux, insigne ou symbole d'un groupe réel.
- Armes : **noms inventés**, aucun nom de modèle ou de marque réels (AK-47, M16…), même si la forme s'en inspire.
- Identité visuelle : toutes les marques, tous les logos, plaques, enseignes, insignes, noms de sociétés, de lieux, de personnages, de véhicules, de produits et d'organisations visibles dans l'univers sont fictifs et créés pour POINT CHAUD. Aucun logo, nom commercial, emblème ou marquage réel ne doit être conservé depuis un modèle, une texture ou un pack.
- Police : noms, décorations, insignes et marquages exclusivement fictifs ; les couleurs et silhouettes peuvent évoquer une police française sans reproduire une identité réelle.
- L'humour vient des situations et des répliques.

## 14. Hypothèses à tester

- Toutes les durées et distances ; les points de chaleur par acte.
- La piste (section 5) : délai et précision par palier (20 s × 2 … 2 s × 0,5), vitesse présumée 3 et 12 m/s, plafond 400 m, piste perdue après 90 s, précision de chaque source, jauge × 2 et étiquette à 20 m quand la description ne correspond plus. Le bandit s'échappe-t-il trop facilement, ou jamais ? Les policiers humains trouvent-ils la description injuste ?
- La posture : un voleur qui ne tire jamais n'est jamais visé par la police IA ; les bandits tirent-ils moins, ou plus ?
- « Se faire oublier » : 60 s par palier, ×2 en planque, ×0,5 avec du butin (sac de butin visible, plus de 200 $, ou objet lourd), +1/3 en changeant de voiture ou de tenue.
- Conduite POINT CHAUD : notes du créateur en 4 morceaux (virages, dérapage, vitesse et turbo, caméra), 16/20 pour retirer l'ancien code ; chaque voiture se reconnaît-elle à sa conduite ? Le turbo (+30 %) rend-il le bandit imprenable ? La police rattrape-t-elle trop facilement, ou pas assez ?
- Sauter d'une voiture en marche : 10 points de santé, trop ou trop peu ?
- Dégâts des voitures : un mur frotté à 60 km/h abîme de quelques pour cent sans jamais casser la voiture ; de face à 100 km/h, gros dégâts ; à 150 km/h, panne pour toutes les voitures (mêmes points de vie, section 6 « Véhicules ») ; 3 à 6 chocs de police mettent hors service la voiture d'un bandit ; les balles de pistolet n'y arrivent presque jamais seules. Temps d'une épave : 3 min. Trop dur ? Trop doux ? Percuter devient-il un outil trop fort pour la police ?
- Circulation : combien de voitures civiles par joueur, et quel coût sur un serveur à 14 joueurs (à mesurer avant de fixer la densité) ? Une voiture civile gâche-t-elle une poursuite ? Sirène : portée fixée à 600 m (section 6) ; les bandits fuient-ils trop tôt ?
- Civils : combien autour de chaque joueur (départ 6, plafond 60), et quel coût à 14 joueurs ? Le vol sur un civil est-il trop facile, trop payant ? Les témoins rendent-ils la vie des bandits impossible ?
- Objets qui cassent : la voiture ralentit-elle assez, ou trop ? 180 s avant le retour d'un objet : trop court ou trop long ? Coût réseau de la casse à 14 joueurs.
- Heure et météo : 13 minutes de nuit par partie, trop ou pas assez ? La nuit et la pluie gênent-elles trop la vue ?
- Munitions : 36 balles, trop ou trop peu ? Faut-il des munitions illimitées ?
- Armure et soins : un policier à 200 points met environ 5,6 s à tomber au pistolet (bandit à 100 : 2,8 s ; avec +50 : 4,2 s). Trop dur pour les bandits ? Repli : gilet neuf de police à +60. Le gilet pris sur un policier mis à terre pousse-t-il à les viser en boule de neige ? Les pansements rendent-ils les poursuites interminables ?
- Pharmacie : 3 lieux, stock refait après 15 min. Les policiers les campent-ils ? Les bandits y retournent-ils trop souvent, ou jamais ?
- Six emplacements au départ : trop peu, ou trop ? Argent sans plafond mais sale : le plancher de chaleur pousse-t-il à déposer vite, ou à tout garder ? Extraction (section 1) : la police campe-t-elle les points ? Cachettes : trouvées trop vite, ou jamais ? Accroupi, ramper, grimper : les policiers IA, qui ne grimpent pas, laissent-ils les bandits trop libres par les toits ?
- Tir en réseau : aucune limite pour le moment (décision du 11/11) ; l'anti-triche suffira-t-il ? À voir après les essais.
- Discret ou bruyant : 20 s d'avance sur un gros lieu crocheté, reconnu par les passants dès le palier 3 : la police rattrape-t-elle trop vite, ou jamais ? Un joueur qui ne fait que de petits coups discrets peut-il s'enrichir sans risque ?
- Bords de la ville (sol nu) : zone hors jeu, mur invisible, policiers IA absents ; un bandit y trouve-t-il une cachette ?
- 14 joueurs par serveur avec voitures, tirs, policiers IA, escouades SWAT, militaires de fin de partie et circulation (test de charge T11).
- Équilibre 7 policiers contre 7 voleurs : trop dur pour les voleurs quand les policiers sont surtout des IA ? Des policiers IA à pied suffisent-ils contre un bandit en voiture ?
- Le pistolet de départ : les bandits tirent-ils trop tôt ?
- Un débutant peut-il s'amuser face à un joueur de 48 heures ? Réponses en test : sac protégé jusqu'au niveau 3 (section 7), relais de dépôt tournants (section 16).
- Risques techniques, du plus gros au moins gros : atteindre le ressenti de conduite voulu par le créateur (critères et leçons regroupés dans `Docs/Recherche/Conduite-analyse-structure.md`) ; la poursuite en réseau ; le tir à la première personne en réseau ; les 14 joueurs avec policiers IA et circulation.
- Plaquage et endurance : avec 7 policiers contre 7 voleurs, la police devient-elle trop forte à pied ? Les essais intégrés du jeu complet permettront de choisir l'équilibrage.
- Jauge de repérage : 1 à 3 s, trop vite ou trop lent ? Policiers IA : 2 / 4 / 6 / 7 par palier, vue à 40 m dans un cône de 90°, arrivée un toutes les 3 s à 60-150 m (`Police.csv`) : 40 m est sans doute trop sur le quartier (dans les tests, 6 policiers sur 6 repèrent un joueur immobile en plein air) ; les essais intégrés du jeu complet tranchent.
- Taille de la carte : le temps moyen entre deux rencontres est mesuré dans un scénario de partie complète ; la carte fait 1,5 km² (décision du créateur, 13/11) : est-ce la bonne taille pour 14 joueurs ? (*Hunt: Showdown* tient 12 joueurs sur environ 1 km²).
- Commerces : horaires (1 h de jeu = 12 min, horaires usuels en France) ; voler ou braquer un bar-tabac ouvert est-il amusant, ou trop facile ? La riposte des PNJ (qui frappe, qui tire, combien de fois) rend-elle le vol trop risqué ? Nourriture (+10, +25, +50 ; 1, 2, 4 $ ; 1,6 s ; à tout moment) : le « snack en plein combat » reste-t-il rare ?
- Partie de 40 minutes (section 1) : assez longue pour un gros coup et une poursuite, assez courte pour recommencer ? La sirène à 35:00 laisse-t-elle le temps de sortir ? Des militaires qui arrêtent sans combat : fin tendue ou ennuyeuse ? Arriver jusqu'à 15:00 : déséquilibre-t-il ?
- Risque du butin (section 1) : un voleur sort-il encore trop facilement ? Trois départs d'extraction (10:00, 20:00, 30:00) : trop, ou pas assez ? 30 s sur le point : la police les campe-t-elle ? Le blanchiment (commission, attente) dégoûte-t-il de sortir ? Tout garder jusqu'à la fin est-il toujours un mauvais choix ?
- 7 contre 7 avec matchmaking : la file est-elle trop vide au début ? Police totale = voleurs + 2 : équilibre avec peu de voleurs ? Groupes de 4 contre voleurs seuls : injuste ? Des voleurs qui s'entretuent font-ils gagner la police trop facilement, ou cela devient-il du harcèlement entre voleurs ?
- Progression et équipement (section 7) : 12 niveaux avant la police, est-ce trop long ou trop court ? La police manque-t-elle de joueurs au début ? Le plafond de valeur et la poche sûre protègent-ils assez les débutants ? Perdre son équipement à l'arrestation dégoûte-t-il de jouer, ou donne-t-il du poids à chaque coup ? Le dernier convoi (+25 %) fait-il rester trop longtemps ? La prime fait-elle de chaque joueur fort une cible, ou une légende ?
- Libération (section 9) : 90 s sur place, est-ce assez pour arriver ? La police garde-t-elle le détenu comme appât, et la libération devient-elle impossible ? Le voleur qui passe préfère-t-il libérer ou voler ? Le détenu s'ennuie-t-il, malgré l'appel de détresse et le choix spectateur ou QG ?
- Seuls le créateur et les joueurs peuvent dire si c'est fun.

## 15. Version 2 (rien à coder avant)

- **Artifice** : feux d'artifice et mortiers utilisables (brûlures, dégâts aux véhicules, chaleur). Ils abîment aussi les voitures de police, mais moins que celles des voleurs. Une brûlure s'éteint seule. Un mortier peut toucher un autre bandit : le tireur devient recherché.
- **Défense de la police** : extincteur (3 usages par voiture, éteint une brûlure) ; bouclier anti-émeute dès le palier 3 (bloque l'artifice, pas les balles).
- **Policier en civil** : brassard obligatoire avant de menotter ; ne porte aucun objet illégal (pas d'appât).
- **Policier corrompu** : vend aux bandits des armes réservées à la police. Sanction : atelier 03.
- **Armes réservées à la police** : pistolet à impulsion (un bandit immobilisé peut être menotté), fusil à pompe, fusil d'assaut, lanceur lacrymogène. Un policier à terre garde son arme réservée. Le pistolet de service reste le pistolet de départ (pas réservé).
- **Armes lourdes des bandits** (fusil d'assaut, fusil de précision), débloquées par le niveau.
- **Drone** et **filet-grappin** (ralentit une voiture, jamais d'arrêt total).
- **2e personnage** par joueur (2 au maximum, un seul joué à la fois).
- **Récompenses visibles du profil** (décision du 07/11, section 7) : tatouages, brassards et plaques de voiture débloqués aux seuils du profil, purement visuels.

## 16. À décider

| Question | Proposition actuelle | Quand |
| --- | --- | --- |
| Qui paie les serveurs ? | Serveurs officiels démarrés à la demande (une partie = un processus), payés par le créateur ; les serveurs communautaires (comme Palworld) ne vont pas avec le matchmaking. Coût à chiffrer après T11 ; accord écrit d'Ahrmad avant toute location | Fin du développement, après le test de charge T11 |
| Victoire d'équipe | Bilan individuel et collectif ; critères de victoire à définir dans le système de fin de partie | Après T10b |
| Progression, équipement, argent et primes | Section 7 (« Progression, équipement et argent ») : décidé dans ses grandes lignes le 08/11 ; chiffres (niveau 12, plafond de valeur, commission de blanchiment, prime) à régler à l'essai | T10b, T10 |
| Libération des détenus | Section 9 : l'arrêté reste menotté sur place 90 s ; un voleur peut le libérer (E 5 s), sinon il succombe (spectateur en attente de réanimation, section 9 bis) ; décidé le 08/11, chiffres à régler à l'essai | T10b, T10 |
| Extraction du butin | Section 1, « Le risque du butin » : principe décidé le 08/11 ; chiffres (3 points, 2 minutes, 30 s, +25 % au temps bonus) à régler à l'essai | T10b, T10 |
| Gilet d'explosifs et déguisement « terroriste » | Les remplacer par un objet sans lien avec le terrorisme (par exemple une charge de démolition pour ouvrir un coffre) : risque fort pour Steam | Avant la version 2 |
| Nitro | **Décidé (section 6)** : c'est le turbo de Maj gauche (+30 % de vitesse, jauge 5 s / 10 s), pour les deux camps. Variante prête si la poussée paraît « forcée » à l'essai : la nitro de CarX (couple × 1,2, régime limite +13 %, 6,7 s de réserve, 33 s de recharge ; dossier de Fable, `04_Nitro_carburant_usure.md`). Le turbo n'utilise pas de carburant ni d'usure dans la conception actuelle | Essai du créateur sur la base de conduite actuelle |
| Propositions du dossier de Fable (`05_Score_de_derapage.md`, `08_IA_circulation_police.md`, `09_Modes_open_world.md`) : score de dérapage en balade, courses de rue comptées comme délits (`COURSE_DE_RUE` 5, `DERAPAGE_DE_RUE` 3), événement « Coup de filet » (police contre pilotes, chaleur 51), police au volant par palier (percuter, étau, PIT sous 110 km/h) | À spécifier dans le périmètre de la version complète avec les autres délits de la route | À définir dans la conception complète |
| Sortir de force le conducteur d'une voiture (comme GTA) | Seulement un policier sur un recherché à l'arrêt. Problème : sans limite, des joueurs se voleraient leurs voitures sans fin (harcèlement) | À préciser dans la conception complète |
| Dégâts qui changent la conduite (puissance ou tenue en baisse, direction qui tire) | La règle actuelle est que seule la panne finale modifie la conduite ; toute évolution de ce comportement doit être spécifiée dans le système complet | À préciser dans la conception complète |
| Réparer la voiture d'un bandit | La réparation des voitures de bandits est à spécifier dans le système complet de véhicules ; l'épave disparaît et la voiture revient à son point de départ selon le cycle prévu | Après T10 |
| Sirène et chaleur | La sirène n'a pas d'effet direct sur la chaleur dans la conception actuelle. Idée : une sirène allumée à portée d'un bandit fige sa barre « oubli » (section 5), ce qui donne un vrai prix à l'intimidation | Après T10 |
| Idées venues du mode « police contre pilotes » de CarX Street (`Docs/Recherche/CarX-dossier-DriftLab-inventaire.md`) | Étourdissement de quelques secondes après un gros choc ; boost de police court et rechargeable ; réparation à une station toutes les 60 s ; « arrestation » quand le bandit reste 20 s à moins de 20 m d'un policier en voiture. Problème : chaque ajout rend la police plus forte ; à évaluer dans des scénarios intégrés de partie complète | À définir dans la conception complète |
| Policiers IA en voiture | La police IA en véhicule fait partie du périmètre à spécifier et à intégrer au système de poursuite complet ; aucune exclusion générale ne la bloque. Piste la plus simple : des voitures de police **sur rails** (patrouilles le long des rues, barrages contournables devant la zone de recherche), comme dans *Need for Speed* ; l'entraînement d'une IA de conduite est possible (`AGENTS.md` §7) | À intégrer au système complet |
| Sources de signalement de la version 1 (témoins en voiture civile, caméras de carrefour, traceurs de voiture, traceur du sac hors yacht et banque, tenue signalée, traînée ; le témoin à pied vient avec les civils de TM2 ; la balise du yacht, les caméras et les gardes du yacht viennent avec lui dans la version complète, section 5) | À intégrer au système de signalements complet, avec des réglages mesurés pour préserver l'équilibre des deux camps | Version complète |
| Prime de cavale (mettre son butin à l'abri au palier 3 ou 4 rapporte + 10 % par palier, plafond + 25 %, sur le butin seulement) | Décision du créateur (20/10) : plus tard, après avoir testé le système. Risque : pousser à faire monter la chaleur pour la prime | Après T10 |
| Tentative de vol d'une voiture de circulation, d'un bus ou d'un camion ; délits de la route (feu grillé, civil percuté) | Voitures de circulation non volables ; bus et camions absents de la V1. Les délits de la route et les collisions avec des piétons restent des mécaniques de jeu, avec leurs effets définis par les systèmes de chaleur, de circulation et de civils | Production complète |
| Effets de l'heure et de la météo sur le jeu | L'heure et la météo existent (décision du créateur du 05/11, section 6) ; l'heure ouvre et ferme les commerces (section 4) ; le reste ne change rien au jeu. Idées : pluie = sol plus glissant pour toutes les voitures ; nuit = policiers IA qui voient moins loin | Après l'essai du créateur sur la ville neuve |
| Petit vol sur un civil : chaleur, emplacement ou sac, « recherché » ou non | **Décidé le 06/11** : tout vol remarqué rend « recherché » (section 6, « Les civils ») ; **07/11** : un vol en douce, de dos et sans témoin, n'est pas remarqué (aucun signalement, un peu de chaleur) ; proposé : actes `VOL_CIVIL_DISCRET` 2 et `VOL_CIVIL_ARRACHE` 5 ; un petit objet va dans un emplacement du sac (plus de « poches » depuis le 07/11) | Chiffres à régler à l'essai |
| Carte vivante : chiffres des grands coups, des gardes et de la surveillance | **Décidée le 06/11** (section 6, « La carte vivante » ; détail `TASKS/TM3-fonctions-elements.md`) ; les chiffres restent des hypothèses | À l'essai |
| Système de conduite | Les voitures peuvent partager un système ou disposer de comportements et réglages distincts selon les modèles ; aucun choix unique n'est imposé | Définition par la conception des véhicules et essais de jeu |
| Idées de jeu de course sur la ville neuve (sauts, rampes, raccourcis, parking souterrain à deux sorties, escaliers) | Demandées par le créateur le 03/11 (« Qu'est-ce qui pourrait avoir dans un jeu de course pour? ») ; prévues puis retirées de la « carte parfaite » sans son avis | Proposition au créateur (session ville neuve) |
| Butin chaud et blanchiment (idée du 07/11, validée par le créateur) | Le butin garde la chaleur du coup ; en planque il est sauvegardé mais reste chaud ; seul l'argent propre achète kit et compétences ; l'argent sale ne paie que la **nourriture** (décision du créateur, 07/11, fiche `TASKS/T06s-argent-sac-rangement.md`, Q11 C). Idée du créateur, à étudier : un **marchand** de la carte qui vend des objets illégaux contre de l'argent sale (question posée par argent-sac : armes ou non). Blanchiment **par tranches** (environ 1 min pour 500 $), signal à la police seulement au-dessus de 1 000 $ et selon le palier, dans **3 filières dont 2 ouvertes à la fois** (« taux du jour »). Perquisition d'une filière par la police : 20 min, une à la fois. Sans filière, l'argent refroidit seul en un jour, avec une forte commission. Reprend l'option B de `TASKS/JEU-argent-sac-rangement.md` §5.2. **Ajout du 07/11 (idée vue dans *ROB RUN*, validée par le créateur)** : la tranche est **déposée dans la filière et tourne seule**, même joueur déconnecté (délai inchangé : 1 min pour 500 $, mais sans devoir rester) ; si la police **perquisitionne** pendant l'attente, la tranche est saisie ; tranche plafonnée à 2 000 $ (hypothèse). **Compteur de billets**, acheté avec de l'argent propre : +15 % de vitesse, 3 au plus. Risque : corvée, et tranche perdue hors ligne (prévenir au dépôt) ; commencer par 3 filières. **Repris le 08/11** : l'argent extrait est sale ; le blanchiment se fait au salon, en minutes réelles, avec une commission qui suit la chaleur du butin (section 7) ; à détailler par la session argent-sac | Version complète |
| Deux carrières séparées (décision du créateur, 07/11) | Chaque joueur a une **Planque** (bandit) et un **Commissariat** (police) comme QG dans la ville : niveau, argent, compétences et objets propres à chaque carrière, aucun échange entre les deux. Compétences par spécialités, écarts petits (options plutôt que puissance). Charge portée en hausse avec le niveau ; « ping radio » à courte portée (jamais la position exacte de tous) ; « revivre » seul une fois par 30 min | Version complète |
| Renforts de police (proposition du créateur, 07/11) | Au palier 4, **+2 policiers IA par bandit**, en plus des 10 places, à pied, retirés 90 s après la perte de la piste ; plafond +6 au total. **Devenu les escouades SWAT IA (section 3, 08/11)** | Version 1, T11 (charge) |
| Commissariat, receleur et cote du jour (décision du créateur, 07/11) | **Commissariat** : grades (points de service), matériel choisi à l'armoire avec emplacements par grade, 3 branches de compétences (enquête, poursuite, intervention), budget du jour commun alimenté par les saisies (opération du soir à un seuil). **Receleur = les 3 filières** (bijoutier, casse auto, galerie-bar) : prix = valeur de base (`Data/SacObjets.csv`) × cote du jour (±30 % par catégorie, −10 % par vente du même objet, remonte en 30 min) × (1 − commission 25 à 40 % selon la chaleur) ; armes en trop rachetées à 20 %. Objets saisis ou sac resté au sol **5 min** : scellés (décision du créateur, 07/11, fiche `TASKS/T06s-argent-sac-rangement.md`, Q10). Liste des objets : `Docs/Propositions/Objets-du-jeu.md` | Version 1, après T10 |
| Relais de dépôt tournants, argent chaud et froid, chantiers sur la carte (version du QG des idées du créateur, 07/11) | **Relais** : 12 points de dépôt, 3 ouverts à la fois, qui tournent toutes les 10 min ; le bandit voit leur place exacte sur la carte, la police seulement le quartier ; la police peut en sceller un 5 min. **Argent chaud / froid** : le butin volé en forçant (alarme) pèse 4 fois plus dans le plancher de chaleur que celui volé en crochetant sans alerte. **Chantiers** : les zones « bientôt » sont des chantiers visibles dans la ville (barrières, grues, panneaux) et sur la carte, avec un niveau d'ouverture prévu. Détail : `Docs/Propositions/Relais-cachettes-carte.md`. **Depuis le 08/11, ces relais sont les points d'extraction** (section 1) | À valider par le créateur |
Clavier, souris et manette sont des moyens d'entrée autorisés ; configuration et essais possibles à tout moment du développement.
| Vente d'armes à la boutique | **Oui** (créateur, 12/11 : tout s'achète à la boutique du salon, section 7 point 6) | Session du salon |
| Munitions limitées ou illimitées | Limitées (section 6) | Après T10 |
| Changer de camp en cours de partie | Seulement à chaleur 0, après une attente (hypothèse sans source) | Question du réseau (Ibrahim) |
| Téléphone dans le jeu ; traduction en anglais | Pas de téléphone (tout à l'écran) ; anglais avant Steam | Questions de l'interface (Ibrahim) |
| Questions des sessions de système | Chaque session tranche les siennes (règle du créateur du 07/11, « Décider soi-même », `TASKS/SESSIONS-SYSTEME.md`), les écrit dans sa fiche et en informe le créateur ; elles entrent ici à son étape 12 | Fiches de système |

**Travail des ateliers en cours** : noms (ville, police, armes), niveaux et expérience, points de chaleur par acte, risque des 20 lieux, ressources manquantes (`STYLE.md` §8).

### Réserve pour la conduite (après la base blanche)

La table des situations écrite le 23/10 d'après cinq vidéos (GTA V, CarX Street). Elle ne fait **pas** partie du brief ; elle servira quand la base blanche roulera et sera notée, ligne par ligne, si le créateur le demande.

| Situation | Ce que fait la voiture | D'où ça vient |
| --- | --- | --- |
| **Ligne droite à fond** | Stable, aucun zigzag ; une touche à haute vitesse = petite correction précise (le braquage se réduit avec la vitesse) ; vitesse de pointe propre à chaque voiture ; **turbo** sur Maj gauche (+30 % environ, jauge vide en 5 s, pleine en 10 s), poussée par les roues, jamais par une force sur la caisse | GTA V, CarX |
| **Virage au gaz seul** | **Elle colle** : tourne serré, s'appuie (roulis visible), **garde sa vitesse** ; plus on va vite, plus elle colle (appui qui monte avec la vitesse) ; aucune glisse non demandée | GTA V (vidéo 1) |
| **Dérapage demandé** (Espace, ou coup de volant + gaz) | Part en **grand angle** (jusqu'à 70° environ), se tient au gaz et au contre-braquage, enchaîne gauche-droite, **garde sa vitesse** ; pas de tête-à-queue tant qu'on reste sur le gaz ; touche lâchée, elle se redresse seule | GTA V (vidéo 2), CarX |
| **Choc** (voiture, mur, poteau) | **Garde son cap**, perd de la vitesse, rebondit un peu ; un mur de ruelle frotté à pleine vitesse ne fait que ralentir (vidéo 4) ; jamais de tête-à-queue sur un simple frottement ; un gros choc peut la retourner. Entre deux joueurs, le choc est le même sur les deux écrans (le serveur décide) | GTA V (vidéos 1 et 3) |
| **En l'air** (tremplin, trottoir, bosse) | Se remet à plat d'elle-même, **retombe sur ses roues**, garde sa vitesse ; même après un tonneau, elle repart dès qu'elle touche le sol. **Contrôle en l'air** (décision du 23/10) : les touches de direction inclinent un peu la voiture pendant le saut ; c'est une règle à interrupteur, faite avec la règle « en l'air » ; si elle gêne la retombée sur les roues, elle sort (pas nécessaire) | GTA V (vidéos 1 et 3) |
| **Sur le toit** | Remise sur roues automatique après 2 s (Retour arrière à la main reste possible) | GTA V |
| **Lever de pied, turbo** | Flammes à l'échappement, moteur qui pétarade | GTA V (vidéo 2), CarX |

## 17. Décisions du créateur du 11/11 (à développer par les sessions)

Détail et idées : `Docs/Propositions/Voitures-deblocage.md` et `Docs/Propositions/Carte-evenements-18-5.md`.

- **Tous les bâtiments sont exploitables** : on peut y entrer, y circuler, les braquer, et chacun a une **fonction** (comme la carte vivante, section 6) ; « mais pas que, encore plus ». Repère cité par le créateur : *ROB RUN* et d'autres jeux.
- **Événements sur la carte, tous les X temps**, pour stimuler les joueurs (fréquence et types à décider, proposition dans `Carte-evenements-18-5.md`). Le yacht (section 6) en est déjà un.
- **Objets** : la carte et les lieux contiennent des objets ayant des fonctions variées ; les idées sont à la session.
- **Interface** : le joueur voit sa **vie** et, s'il porte un gilet, son **bouclier** (barre d'armure, section 6).
- **Voitures de départ et déblocage** : à concevoir avec des idées nouvelles, chacune développée au maximum, pour que chaque joueur sente qu'il progresse, sans que ce soit trop facile (proposition : `Voitures-deblocage.md`). **Précision du créateur (12/11)** : les voitures s'achètent à la boutique selon le niveau, restent au garage du salon et se choisissent avant la partie (section 7, point 6) ; seule une voiture volée pendant la partie n'est jamais gardée.
- **Carte** : lumière, ombres et textures poussées au maximum avec tous les outils du PC ; **rampes de cascade** à des endroits stratégiques pour les poursuites ; **ruelles et bâtiments** où un voleur échappe à la police (comme *ROB RUN*) ; **grands espaces** où circuler (comme *GTA V*). Objectif : faire passer la carte actuelle à **18,5/20**.
- **Qualité** : minimum **18/20** contre un jeu triple A comparable, pour chaque élément ; modèles 3D avec **TRELLIS.2** (`AGENTS.md` §11).
- **Hors partie** : écrans de chargement, de lancement, cinématiques, sons ; **5 langues au plus** pour le moment.

## 18. Décisions du créateur du 14/11 (essai du joueur à 16 h 30 : 12/20)

- **Son** : aucune musique de fond ; aucun bruit qui n'est pas naturel ou qui n'a rien à faire là. On n'entend que la ville et l'action.
- **Champ de vision** : réglable par le joueur, dans les réglages du jeu (section 6). Proposition du QG : de 70° à 110°, 90° par défaut.
- **Interface en jeu** : la vie, le bouclier, l'endurance et les munitions suivent le dessin officiel du QG (https://claude.ai/artifact/371Sg9qaX8bThVCDnBeHdK : écran de jeu, états des barres, réglage du champ de vision). Les images envoyées par le créateur sont des références, pas des modèles à reproduire. Jeux regardés pour ce dessin : *Fortnite*, *Apex Legends*, *Call of Duty: Warzone*, *Arc Raiders*, *The Finals*, *Payday 3*, *GTA Online*, *Hunt: Showdown*, *The Division 2*, *Valorant*.
- **Écran propre** (T86) : le monde garde au moins 90 % de l'image (82 % en combat ou en fuite). Ce qui est plein et au repos pâlit ou s'efface ; ce qui change, ou devient dangereux, s'allume. Pas de minuterie permanente. Un seul message à la fois, une ligne, 4 s au plus. TAB maintenu montre tout. Chiffres : `Data/Interface/RegleEcran.csv`.
- **Carrière** (T22) : l'onglet CARRIÈRE montre la fortune, la réputation, le pouvoir, le mobile, le journal, les titres et les rivaux. À la Légende III, « Partir et revenir » est facultatif : le voleur repart du niveau 1 avec l'argent d'un joueur neuf, sans sa réserve ni ses voitures ; il garde insigne, titres, tenues, carrière de policier, +2 places de sac (une fois) et 1 point de compétence par Légende. La Dette : 20 000 $ ; 1 % par jour d'absence sans versement, 25 % au plus.
- **Plan du coup** (T23) : avant de partir, un voleur choisit un plan (ou aucun), figé à l'entrée en ville et jugé par le serveur. Réussi, il paie une fois, même partie perdue ; raté, il ne coûte rien. Coup propre, Coup en bande et Défi demandent au moins 100 $ extraits d'un coup. La Commande (prix × 1,5) et le Trophée demandent un objet volé dans la partie, dans le bon type de lieu ; ils ouvrent quand le joueur peut fouiller ces lieux. Chiffres : `Data/Plans.csv`, `Data/Commandes.csv`.
- **Notoriété** (T26) : elle se gagne en jeu et n'est gardée qu'en extrayant ; arrêté, mort ou pas sorti à la fin, l'en-jeu est perdu (arrêté : −5 % de plus). Signer un lieu volé (E tenue 2 s, une fois par lieu) donne +1 %, l'annonce à la ville et réduit de 15 % le rayon des signalements pendant 10 min. Paliers : Repéré, le témoin appelle 3 s plus tôt ; Craint, l'employé obéit 1 s plus vite ; Légende vivante, un point chaud de plus au palier 4. Chiffres : `Data/Notoriete.csv`.
- **La touche E** (T26b) : E agit sur ce qu'on regarde à portée de main (E : discret ; Maj + E : forcer, l'alarme part). Lâcher, s'éloigner ou tomber annule. Le serveur compte le temps. Menacer un employé demande de le viser (clic droit).
- **Entendre et observer** (T27) : un bruit (tir, alarme, vitre, porte forcée, pneus, choc, pas) donne à ceux qui sont à portée une flèche et son nom, jamais l'endroit exact (20° d'erreur au plus, 10 s). Maintenir N : on entend 50 % plus loin, sans courir ni tirer. Policier, maintenir V 1,5 s sur un voleur en vue à moins de 60 m : un constat (arme, butin, voiture). Portées : `Data/SonsIndices.csv`.
- **Le dossier du recherché** (T28) : la police rassemble ce qu'elle a trouvé (constats, traces). Deux preuves : « identifié », reconnu à 70 m au lieu de 50, et le voleur l'apprend. Un appel ou une alarme n'est pas une preuve. Arrêté ou mort : le dossier repart de zéro. Policier : maintenir J.
- **Les traces** (T29) : pneus, vitre, serrure forcée ou crochetée, affaires tombées, carte de signature. Policier : E relève (une méthode est une preuve ; une fuite donne une direction). Voleur : E efface en 1 s. Dans un ruban, une trace dure deux fois plus longtemps.
- **La radio du policier** (T30) : T tenue, six appels écrits, sans voix. « Vu » exige un recherché reconnu et marque un endroit, jamais une position suivie ; « Renfort » détourne l'agent IA libre le plus proche ; « Zone sûre » resserre le cercle. Un voleur à 20 m entend l'appel.
- **La procédure** (T31) : F somme un recherché à 15 m (3 s, valable 30 s). Aucun tir n'est refusé, mais un tir injustifié est une bavure (sans sommation, sur un non-recherché, un menotté ou un civil) qui coûte du mérite ; deux en 20 min font un rapport. Menottes 4 s sur un plaqué ; E 2 s sur un menotté le fouille, pour toute la police.
- **Révélation par le niveau** (T91) : le débutant ne voit que l'essentiel ; chaque outil apparaît à son niveau (`Data/Interface/Revelation.csv`). Avant le niveau 3, un voleur repéré le sait, sans la cause. Les 3 premières parties : une seule astuce au chargement, liée à sa dernière erreur.
- **Bouclier** : la barre a la longueur du gilet porté (`Armure.csv`) ; sans gilet, pas de barre.
- **Endurance** : une barre visible ; elle baisse avec la course et les autres mouvements (saut, écart, grimper : section 3, `Arrestation.csv`).
- **Recharger** : la touche de rechargement marche toujours.
- **Changer d'arme** : l'animation est cohérente avec l'arme rangée et l'arme sortie.

## 19. Décisions du créateur du 16/11 (réponses aux 10 questions de `TASKS/PRODUCTION-AAA/91_QUESTIONS-CREATEUR.md`)

- **Extraction : le joueur peut s'extraire à tout moment** (créateur, 16/11). **Fait le 25/12** : fourgon et navette, section 10.
- **Serveurs** : c'est Ahrmad qui les paie. Plafond par mois : non fixé ; le coût est montré avant toute location.
- **Vente** : payant à prix modéré, rien qui donne un avantage contre de l'argent réel (réponse « oui » à la recommandation, question 1).
- **Compte Steamworks** : oui, mais seulement avant le premier essai public (question 2).
- **Outils à compte ou à installation** (Epic lié à GitHub, Docker, voix d'équipe) : oui, après le 21/11 (question 4).
- **Mort ou arrêté sans être délivré** : le voleur perd tout ce qu'il porte (question 6). **Mort**, tout tombe au sol avec son sac 4 minutes ; **arrestation confirmée**, la police saisit tout.
- **Bouclage de 44:00** : n'arrête que les voleurs (question 7).
- **Salon** : scène 3D au crépuscule avec les vrais personnages et la vraie voiture (question 9).

