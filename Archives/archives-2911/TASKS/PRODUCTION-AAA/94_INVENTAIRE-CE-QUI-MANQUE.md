# Inventaire : tout ce qui manque pour un jeu « triple A »

> Écrit par la session chef le 15/11/2026 à 22 h 49, à la demande du créateur : « Fais l'inventaire de tout ce qui manque pour faire le jeu triple A, digne des plus grands jeux. » Sources : les 8 fiches de ce dossier (sections « ce qui manque »), `90_ORDRE-DE-CONSTRUCTION.md`, `00_VISION.md`, et l'état réel du jeu ce soir. Les heures sont des **estimations non mesurées** du dossier (travail d'une session avec Unreal), à lire avec une marge de 50 %.

## En une phrase

Ce soir, POINT CHAUD a de **très bonnes briques** (la conduite, le pistolet, le tir décidé par le serveur, la maquette du salon), mais **aucune partie complète n'a encore été jouée**. Il manque surtout : la partie elle-même, la ville qui répond, le salon réel, l'habillage, le réseau en vrai, et tout ce qui prouve la qualité.

## 1. Ce qui est déjà au niveau

| Brique | État | Note du créateur |
| --- | --- | --- |
| Conduite (DriftVehicleKit) | finie, gelée | 20/20 |
| Son du moteur | fini | 20/20 |
| Pistolet (visée, recul) | fini | 19,5/20 |
| Fusil (un seul point rouge dans le viseur, stable) | corrigé le 15/11 | 14/20 avant correction, à renoter |
| Tir en réseau | le serveur décide des tirs, dégâts, munitions, recharge ; retard compensé ; prouvé avec un serveur et 2 joueurs | — |
| Une seule vie, décidée par le serveur | faite le 15/11 | — |
| Barre de chaleur | affichée, monte au tir | — |
| Menu des réglages (pack du créateur) | en service, allure encore grise | — |
| Maquette du salon (12 écrans) | images validées, rien de construit | 20/20 |
| Ville (1,6 km²) | construite ; rue témoin environ 13/20 selon le chef ; relevé encore rouge | pas notée |
| Dossier de production | règles chiffrées, ordre, heures | — |

## 2. La barre « triple A » : où on en est sur les 10 critères

| # | Critère | Aujourd'hui |
| --- | --- | --- |
| 1 | Sensation notée ≥ 18/20 par système | conduite et pistolet : oui ; fusil : à renoter ; déplacement, interface, sons, salon réel : **pas notés** |
| 2 | 60 images/s au pire à 14 joueurs | **jamais mesuré à 14 joueurs** |
| 3 | Serveur stable à 14 joueurs + 7 IA | **jamais essayé** (2 joueurs seulement) |
| 4 | Rien de provisoire à l'écran | **loin** : personnage du pack, bouton en anglais, bâtiments sans intérieur, menu gris |
| 5 | Chaque action a son image et son son en moins de 0,1 s | **pas mesuré** ; beaucoup de sons manquent |
| 6 | Première partie comprise sans explication | **jamais essayé** (pas de partie) |
| 7 | Zéro décision prise par le joueur | tir, dégâts, munitions, vie : fait ; sac, argent, inventaire du pack : **à fermer** ; essai du tricheur à écrire |
| 8 | Aucun plantage sur 10 parties de suite | **impossible à dire** (pas de partie) |
| 9 | Équilibre entre 40 et 60 % par camp | **impossible à dire** |
| 10 | Personne plus de 4 min 30 sans jouer | règle écrite, **pas construite** |

**Deux critères sur dix sont en partie tenus.** C'est le vrai état des lieux.

## 3. Ce qui manque, famille par famille

### A. Les règles écrites (QG) — condition de tout le reste
- 116 textes à coller dans `GAME_DESIGN.md` (`92_POUR-LE-QG.md`) : vies, à terre, menottes en 8 s, délivrance, perte de tout ce qu'on porte, vagues à 20:00 et 30:00, police qui ne commet pas de délit et ne vole pas, pièges, radar, victoire au compteur.
- Les 10 questions au créateur (`91_QUESTIONS-CREATEUR.md`), dont 4 d'argent ou de comptes.

### B. Un joueur complet (jalon 1 : environ 205 h restantes)
- Fermer les dernières décisions laissées au joueur par le pack (inventaire, réserve de munitions) et écrire l'essai du tricheur.
- Le lien entre l'inventaire du pack et notre sac ; la touche E (ramasser, ouvrir) qui ne marche pas.
- Gilet et barre de bouclier, soins, tirs à la tête.
- À terre (2 min 30), relever, abandonner, mort.
- Plaquage, menottes (8 s), délivrance, arrestation, perte de tout ce qu'on porte.
- Monter dans une voiture, voler une voiture garée, avec le nouveau joueur.
- **Dégâts des voitures et « moteur cassé »** : règle primordiale du jeu, jamais commencée.
- Notre voleur à la place du personnage du pack.
- Essai à 14 joueurs + 7 IA.

### C. La partie elle-même (jalon 2 : environ 350 h) — le plus gros manque
- Le **chef d'orchestre** de la partie : rien ne tient aujourd'hui les 45 minutes (début, moments, fin, bilan).
- Les **4 vies**, la réapparition (voleur au hasard, policier au poste), l'écran « retour en jeu : choisis dans ta réserve ».
- L'**extraction** et le dernier convoi (6 points à placer sur la carte).
- Le **compteur des camps**, la victoire, le bilan, l'expérience gagnée.
- Éliminé, spectateur de son camp, déconnexion, joueur inactif.
- La **piste** : aujourd'hui la police reçoit une position de temps en temps ; il manque signalement, central, point chaud qui vieillit, piste perdue.
- Un premier lieu complet avec ses pièges (la supérette), et son bâtiment.
- Le départ équipé depuis le salon.
- Lanceur, écran titre, chargements, annonces.
- Le premier essai sur **deux PC**.

### D. La ville qui répond (jalon 3 : environ 400 h)
- Les 7 places de police toujours tenues, les novices, le SWAT à 20:00, l'armée à 30:00, le bouclage.
- La police IA en voiture (46 h, risquée).
- Les pièges de niveau 2 et 3 et les lieux : pharmacie, armurerie, bijouterie, banque, fourgon blindé.
- Les **bâtiments exploitables** (halls traversants, toits, appartements à crocheter), au style de ROB RUN.
- Vigiles et gardes qui font leur ronde.
- La circulation, le radar à police.
- L'essai de charge à 14 joueurs.

### E. Le salon et la progression (jalon 4 : environ 305 h)
- Les 12 écrans de la maquette, construits pour de vrai, avec la scène 3D au crépuscule.
- L'expérience et les niveaux calculés par le serveur ; les **42 compétences** branchées chacune dans son système.
- Receleur, cote du jour, blanchiment, garage, prime et rang, grades, insigne SWAT, commissariat, contrats du jour, récompenses visibles.
- Un **seul profil** par joueur, tenu par le serveur (aujourd'hui deux sauvegardes séparées).
- Un simulateur de l'économie pour vérifier les prix avant de les montrer.

### F. L'habillage : interface, sons, voix, musique, images
- Interface de partie complète : vies, compteurs, annonces, radio, états (à terre, menotté, éliminé), marques de touche, flèches de dégâts, étiquettes.
- **Sons manquants** : armes (un pack sans son), alarmes, pièges, chute du corps, menottes, radar, impacts.
- Voix : 50 faites le 15/11, **aucune écoutée**.
- Musique : style choisi, lot commandé, **rien d'écouté en version complète**.
- Chargements, lanceur, cinématiques : premières images faites, rien de monté dans le jeu.
- Le menu des réglages à mettre au style validé.

### G. L'art en 3D — en grande partie **hors des heures comptées**
- **Personnages** au style validé (stylisé adulte) : voleurs, policiers, novices, SWAT, militaires, civils, marchands ; tenues et récompenses.
- **Animations** : menotter, être menotté, relever, à terre, plaquer, crocheter, porter un sac lourd.
- **Armes** aux formes et aux noms inventés ; **voitures** aux carrosseries inventées (aucune vraie marque).
- **Intérieurs** : supérette, bijouterie, banque, commissariat, musée, yacht.
- **Effets** : flammes de canon, impacts selon la matière, vitres, feu et explosion de voiture, fumée.
- La lumière : le salon validé est au crépuscule, la ville est en lumière dorée de fin d'après-midi : à accorder.
- Presque tout cela dépend des **packs que le créateur fournit** (règle : 3 choix par besoin).

### H. Le réseau en vrai (jalon 5 et après)
- Un **serveur dédié autonome** (il faut compiler le moteur depuis son code source), puis sous Linux.
- Comptes des joueurs, profils sauvegardés en ligne, **mise en relation**, amis, groupe, retour dans la même partie.
- **Chat vocal** d'équipe et de proximité.
- Des serveurs démarrés à la demande, et leur coût.

### I. La preuve de la qualité
- Aucune partie n'a été jouée avec de vrais joueurs : ni à 2 PC, ni à 14.
- Mesures de fluidité sur le PC du créateur et sur un PC moyen ; configuration minimale.
- Dix parties de suite sans plantage ; équilibre des camps sur vingt parties.
- Un nouveau joueur qui comprend sans aide.

### J. Ce qu'il faut pour le sortir
- Version finale emballée (installateur), mises à jour.
- Page de vente (Steam), classification d'âge, bande-annonce, captures.
- 5 langues, accessibilité (daltonisme, sous-titres, taille des textes), manette.
- Ces points touchent à l'argent, aux comptes ou au droit : ils sont à la décision du créateur.

## 4. Ce que le dossier ne compte pas encore (angles morts relevés par le chef)

1. **Apprendre à jouer** : aucune première partie guidée, aucun terrain d'entraînement. Les grands jeux en ont tous un.
2. **Tricheurs et mauvais comportements** : le serveur décide (c'est la base), mais il manque le signalement d'un joueur, les exclusions, la modération du chat vocal.
3. **Savoir ce qui se passe** : aucun relevé automatique des parties (durées, morts, lieux braqués, abandons), aucun envoi des plantages. Sans cela on règle l'équilibre à l'aveugle.
4. **Faire durer** : au-delà du niveau 30, peu de raisons de revenir (saisons, événements, nouveaux lieux). La « passe de saison » de l'exemple du créateur est une décision à prendre.
5. **Les essais automatiques instables** : 2 essais d'arrestation en réseau passent seuls et échouent en lot ; à réparer avant d'empiler.
6. **La carte** : le relevé est encore rouge et la casse aussi ; la rue témoin n'a pas sa note.
7. **Le gel jusqu'au 21/11** : interface, sons, salon, SWAT, circulation et civils restent en réserve jusque-là.

## 5. Les cinq plus gros manques, dans l'ordre

1. **Les règles collées par le QG** : sans elles, on code des règles déjà remplacées.
2. **La partie de 45 minutes** : chef d'orchestre, vies, extraction, fin. C'est ce qui transforme des briques en jeu.
3. **Arrêter et s'échapper** : à terre, menottes, délivrance, piste. C'est l'identité du jeu, et rien n'en est branché sur le nouveau joueur.
4. **Voitures : dégâts et « moteur cassé »** : règle primordiale, jamais commencée.
5. **Le premier essai à deux PC** : le réseau n'a jamais été vu en vrai ; plus on attend, plus les surprises coûtent.

## 6. Les heures, dites franchement

| Jusqu'à… | Heures estimées | Avec la marge |
| --- | --- | --- |
| un joueur complet | environ 205 | 310 |
| la première partie complète à 2 PC | environ 560 | 840 |
| une partie 7 contre 7 avec IA | environ 960 | 1 440 |
| le salon construit | environ 1 270 | 1 900 |
| une version montrable | environ 1 540 | 2 310 |

À 6 heures de travail d'Unreal par jour, la première partie complète est à environ **quatre mois et demi**, la version montrable à plus d'un an. L'art en 3D (famille G), les essais avec de vrais joueurs et la sortie (famille J) ne sont pas dans ces heures.

**Un mot franc sur « triple A »** : les plus grands jeux sont faits par des centaines de personnes pendant des années. Ce qu'on peut viser honnêtement, c'est la **qualité** triple A sur un jeu **plus petit** : une ville, deux camps, une boucle de 45 minutes, où chaque chose montrée est finie. C'est le sens des 10 critères.

## 7. Ce qui peut faire gagner du temps

- **Le PC d'Ibrahim** : deuxième ordinateur, donc deuxième file d'Unreal ; c'est le seul moyen de doubler le rythme du code.
- **Le QG colle les règles cette semaine.**
- **Le créateur répond aux 10 questions** et fournit les packs demandés (liste unique à venir : `TASKS/ASSETS-A-FOURNIR.md`).
- **Tout ce qui se prépare sans Unreal** avance en parallèle : tables de données, textes, images, voix, musique, simulateur de l'économie.
- **Un essai du soir qui regroupe 3 à 5 choses**, pour que ses notes ne ralentissent pas la file.

## 8. Ce qui dépend du créateur seul

Ses notes sur 20 à chaque essai ; les 10 questions ; les packs (personnages, intérieurs, animations, sons) ; l'argent (serveurs, compte de vente) ; la décision de faire travailler le PC d'Ibrahim ; l'écoute des voix et des musiques (aucune session ne peut les entendre).
