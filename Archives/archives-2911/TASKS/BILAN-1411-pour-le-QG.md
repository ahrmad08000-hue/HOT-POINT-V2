# Bilan du 14/11 à midi, pour le QG

> Écrit par la session chef (Claude Code, Fable 5.2) à la demande du créateur : « fais le gros point, un gros bilan ; je vais demander au QG de tout trier et de guider le travail ; dire ce qui a été fait et comment dans GitHub pour que le QG critique, car j'ai l'impression que les sessions et notre travail se mélangent trop ».
>
> Tout est **en pause** depuis le 14/11 à 11 h 52 (le créateur a écrit « pause » aux sessions). Aucun Unreal ouvert. Branche lue ici : `agent/claude/TM3-ville-neuve` (321 commits d'avance sur `main`, qui date du 13/11 à 06 h 33).
>
> Ce document dit ce qui est vrai aujourd'hui, ce qui est prouvé et ce qui ne l'est pas. Les avis du chef sont marqués « avis du chef ». Rien n'a été supprimé pour l'écrire.

## 1. En dix lignes

1. **Conduite** : validée 20/20 par le créateur le 13/11 (base DriftVehicleKit). Réglages gelés.
2. **Carte** : refaite de zéro le 13/11 au soir d'après un plan d'une page validé par le créateur (ville basse des 8 images, 1,61 km²). C'est un squelette : monuments en volumes simples.
3. **Rue témoin** : une ruelle de la vieille ville montée au niveau d'une image cible. Avis du chef : 9/20 le 13 au soir, 13/20 le 14 à midi. **Note du créateur non donnée.**
4. **Joueur à pied et armes** : troisième base en un mois. Le créateur a arrêté le système bâti sur Narrative Pro (13/11, 22 h 51) et fourni des packs. Le pack `FPSMultiplayerTemplate6` **se lance dans la ville** (14/11, 11 h 33) ; il n'est branché à rien de notre jeu (ni voiture, ni arrestation, ni sac).
5. **Lanceur unique** `Tools\Jouer.bat` : existe, lance encore l'ancien joueur. La version « 1 = nouveau pack, 2 = ancien » est en brouillon, non installée.
6. **Nettoyage** : 40,1 Go de packs inutilisés mis en quarantaine le 13/11 (rien effacé). Le 14/11 au matin, **22 Go de nouveaux packs** sont entrés dans `Content/` et 5 plugins dans le moteur.
7. **Moteur** : passé de 5.8.3 à **5.8.4** le 14/11 à 11 h. Projet recompilé vert une fois ; un plugin du moteur installé en double gêne les compilations suivantes.
8. **Essais rouges connus** : relevé de la carte (109 erreurs), objets cassables de la nouvelle ville, 3 essais d'avant (T02c ×2, TP1.Donnees.Armes), circulation.
9. **Usage** : 71 % de la semaine consommés le 14/11 à 12 h 15, remise à zéro le 17/11 à 23 h. Le matin du 14 a coûté 5 % en une heure avec 5 sessions.
10. **Organisation** : 19 sessions ouvertes en tout, un seul dossier, un seul Unreal, un seul index Git. C'est là que ça se mélange (section 6).

## 2. État du jeu, système par système

« Prouvé » veut dire : capture du vrai jeu regardée par le chef, ou essai automatique vert. Le reste est écrit « non vérifié ».

| Système | État au 14/11 midi | Prouvé | Manque ou défaut | Session |
|---|---|---|---|---|
| Conduite | Validée 20/20 par le créateur ; traînée rouge des feux retirée à sa demande | Captures dans la nouvelle ville ; 25 essais verts sur 26 puis 26 | Monter à pied dans une voiture garée puis rouler, dans `Jouer.bat` : jamais capturé ; 2 essais T02c rouges | S17 |
| Carte | Reconstruite de zéro par programme (`Data/VilleNeuve` → `Tools/ville_neuve`), 1,61 km², 3 à 6 niveaux | Photos aux points de vue des images (`Saved/Claude/S9/photos_jeu_1311p`) | Relevé rouge, casse rouge ; basilique, arc, ponts, halle, gare, grues en volumes simples ; bijouterie et supérette sans bâtiment | S9 |
| Rue témoin | 15 maisons de pierre, ruelle de 4,5 m, pavés de granit, lumière de 18 h 30, lanternes, bornes | `Saved/Claude/S9/photos_1411a/51_rue_temoin_mi_pente.png` à côté de `cible_3` | Lointain (basilique cachée), arbre sur la rue, lierre, voiture et scooter garés, ciel pâle ; marches qui débordent sur 2 ruelles voisines | S9, S15, S19 |
| Bâtiments | Kit de façades local, version A couleurs vives choisie par le créateur ; pierre de la vieille ville | Centre refait (324 immeubles), coques de l'armurerie et de la banque | Coques de la bijouterie et de la supérette ; monuments | S19 |
| Lumière | Lumière dorée de fin d'après-midi par défaut, sans coût mesurable | Captures `Saved/Claude/S15/lumiere` | Réglage final sur la rue témoin non compilé (bloqué, section 7) ; nuit = ancien ciel | S15 |
| Joueur à pied, armes | Ancien système (Narrative Pro + nos 7 armes) **arrêté par le créateur**. Nouveau pack posé tel quel, lancé seul avec son propre mode de jeu | Apparition, tir, visée : `Saved/Claude/S16/photos_fps` | Corps invisible à la 3e personne ; touches ZQSD compilées mais non vues ; rien de notre jeu branché ; non enregistré dans Git | S16 |
| Sons d'armes | Rien de branché. Le créateur : « le pack possède déjà son son, ne touche pas » | — | Son des tirs jamais entendu par personne, sur aucun système | S8 (à l'arrêt) |
| Lieux à braquer | Armurerie légère (4 maillages au lieu de 1 154 objets) et banque dans leurs coques ; bijouterie en données ; 18 bijoux faits par programme | Captures armurerie et banque ; essais T03/T06a verts | Bijouterie et supérette en plein air ; bijoux peu lisibles ; vitesse mesurée entre 41 et 132 images/s selon la capture, non expliquée | S13 |
| Police | Policiers IA à pied (lot A), animations de plaquage et de menottes reciblées ou adaptées | Essais réseau verts ; planches d'images fixes | Aucune capture du vrai jeu ; animations non branchées ; dépend de la base du joueur | S10 (à l'arrêt) |
| Civils | **En pause sur décision du créateur** (« pas assez nombreux ») | — | Pack `civiliannpcsai` fourni, non intégré | S11 |
| Circulation | Rouge avant la nouvelle carte ; à refaire sur le tracé neuf | — | Tout | S3 (à l'arrêt) |
| Interface | Menu ÉCHAP en français, vu dans le vrai jeu | Capture | Boussole, mini-carte, munitions : celles du pack ; le nouveau pack apporte les siennes, en anglais | S14 |
| Voitures garées | 5 voitures des packs, 31 rares corrigées | — | Toutes identiques sur les captures, tache noire sur une portière ; « pas belles » (créateur) | S2 |
| Multijoueur | Essais réseau automatiques par système ; **aucun essai sur 2 PC** | Essais verts de plusieurs systèmes | 14 joueurs jamais prouvé ; le nouveau pack annonce un tir décidé par le serveur d'après sa structure, **rien n'a tourné en réseau** | — |

## 3. Ce qui s'est passé les 13 et 14/11, et comment

- **13/11, 9 h** : reprise après une nuit d'arrêt. 12 sessions relancées.
- **13/11, journée** : ciel Good SKY, sols lisses, centre refait au kit de façades, filtre « dessin animé » essayé puis abandonné (taches sur les sols).
- **13/11, 19 h, essai du créateur** : conduite 20/20 ; tir : mauvais (écran en anglais sur V, pas de son, il veut viser dans le viseur) ; carte trop grande, tours trop hautes ; armurerie buggée ; trop de `.bat` ; « supprimer l'inutile » ; il envoie 8 images : « voici ce à quoi doit ressembler le jeu final ».
- **13/11, soir** : plan d'une page (validé : « oui on reconstruit tout ») ; tours baissées sur l'ancienne carte à 19 h 44 **puis carte entière reconstruite à 20 h 42** (la baisse des tours a donc été du travail perdu) ; quarantaine de 40 Go ; `Jouer.bat` créé ; visée dans le viseur réussie sur l'ancien système ; rue témoin posée.
- **13/11, 21 h 50 puis 22 h 51** : le créateur écrit à la session du joueur que ce système est faux, puis « ne continue pas ce système, un asset a été donné ». Cinq packs arrivent dans `D:\\Hot Point\\Assette\\nouve`.
- **13/11, 22 h 25** : étude des packs sans Unreal. Base proposée : `FPSMultiplayerTemplate6` plutôt que `RPG_Engine` (désigné par le créateur comme « le très complet »). Accord du créateur : « Oui, FPS Template ».
- **14/11, 11 h** : moteur mis à jour en 5.8.4 pendant le lancement des sessions (arrêt d'urgence, puis recompilation). Le créateur ajoute lui-même des packs par le lanceur Epic. Session S20 créée pour les gratuits de sa bibliothèque Fab.
- **14/11, 11 h 33** : le nouveau pack se lance dans la ville. **11 h 49** : deuxième passage de la rue témoin. **11 h 52** : pause.

**Comment on travaille** (pour que le QG puisse critiquer la méthode) :
- Une session « chef » distribue le travail par messages et par un document de consigne (`TASKS/SOUS-SESSIONS-ASSETS-1111.md`, 446 lignes, 27 sections, dont 10 écrites en 24 heures).
- Chaque sous-session a un domaine et une fiche dans `TASKS/` (74 fichiers).
- Un seul Unreal à la fois : une « file » (fichier de notes hors dépôt) où chacun écrit avant de compiler ou de lancer ; les reconstructions de carte sont des « gels » qui bloquent tout le monde.
- Git sans `checkout` : outil `Tools/ville_neuve/enregistrer.py`, qui n'enregistre que les chemins autorisés par session, sur une seule branche.
- Preuve exigée : capture du vrai lanceur regardée par le chef avant de dire « prêt » au créateur.

## 4. Les décisions du créateur encore en vigueur (ses mots)

| Date | Décision | Où c'est écrit |
|---|---|---|
| 13/11 | Cible : dessin animé stylisé comme Fortnite et ROB RUN ; 8 images de la cible finale | `STYLE.md` §1, `Saved/Claude/Style/references_createur_1311` |
| 13/11 | Carte de 1,5 km², basse, la ville des images ; « oui on reconstruit tout » | `GAME_DESIGN.md` §2, consigne §18, §20 |
| 13/11 | Conduite 20/20 ; « les phares oui c'est la traînée rouge » | consigne §20 |
| 13/11 | Un seul lanceur au lieu de plusieurs `.bat` | consigne §18, §24 |
| 13/11 | « Oui tu peux supprimer tous les fichiers inutiles » | consigne §19 |
| 13/11 | Civils : « ne pas s'en occuper pour l'instant » | consigne §18 |
| 13/11 | « Lorsque je te donne une suggestion, il faut que tu me dises si mon idée et ma façon de faire est la bonne et me proposer les meilleures solutions » | mémoire du chef |
| 13/11 | Animations par reciblage ; « Game Animation Sample ou Quaternius avant » | consigne §21, §23 |
| 13/11 | Bijoux « faits par nous », par une IA peu gourmande | consigne §23 |
| 13/11 | « Ne continue pas ce système, un asset a été donné » ; « Oui, FPS Template » ; « le pack possède déjà son son, ne touche pas » | consigne §24 à §26 |
| 14/11 | Gratuits de la bibliothèque Fab par une session dédiée et peu gourmande | consigne §27 |
| 14/11 | `DataDrivenVehicle` : « très important » | ce bilan, section 5 |

Garde-fous inchangés (`AGENTS.md` §7) : aucune dépense sans son oui écrit, dépôt privé, pas de fichier non suivi supprimé sans accord, ses assets s'intègrent sans chercher leur provenance.

## 5. Les packs : inventaire et tri proposé

Aucun fichier n'a été supprimé ni déplacé pour ce tri. `Content/` pèse 66,8 Go le 14/11 à midi.

### 5.1 Ajoutés le 14/11 au matin par le créateur (lanceur Epic)

| Dossier dans `Content/` | Taille | Ce que c'est | Tri proposé (avis du chef) |
|---|---|---|---|
| `FPS` | 1,13 Go | Le pack de tir retenu comme base du joueur | **Garder** : c'est l'essai en cours |
| `StylizedBridge` | 1,13 Go | Pont stylisé | **Garder** : le plan a 4 ponts de pierre, aujourd'hui en volumes simples (S9, S19) |
| `MoStreetProps` | 0,05 Go | Mobilier de rue | **Garder** : rue témoin (S9) |
| `Nanite_Plants_Sample_Collection` | 0,10 Go | Plantes | **Garder** : rue témoin (S9) |
| `Construction_VOL1`, `Construction_VOL2` | 1,10 Go | Chantier | **Garder** : port et chantier du plan (S9, S13) |
| `Modern_Gas_Station` | 1,81 Go | Station-service avec intérieur | **Garder si le style passe** : lieu à braquer (S13). Style non vu |
| `Deko_MatrixDemo` | **8,56 Go** | Objets de rue réalistes (City Street Props) | **Garder les pièces utilisées, sortir le reste** : très lourd pour des poubelles et des boîtes aux lettres |
| `Uniblocks` | 3,69 Go | Blocs de construction modulaires | **À regarder avant de décider** : peut servir aux bâtiments manquants ; style non vu ; la session des gratuits l'avait écarté |
| `FC_Coastal_Landscape` | 1,88 Go | Paysage côtier de 4 × 4 km | **Réserve** : notre carte est fabriquée par programme ; utile seulement comme décor lointain |
| `FreeAnimationLibrary`, `SampleAnimationPack`, `Free_Idle_Animation_Pack_anim`, `FreeAnimationsPack2`, `FreeSampleAnimationSet` | 1,37 Go | 5 packs d'animations | **Réserve** : Game Animation Sample d'abord (520 animations dans le projet, 54 utilisées) ; on pioche au besoin |
| `Interaction` | 0,10 Go | Interactions entre personnages | **Réserve** : arrestation, menottes (S10) |
| `Mercenary_Male_WaveforceStudio` | 0,52 Go | Personnage modulaire | **Réserve** : voleur ou militaire ; style à voir à côté des personnages actuels |
| `QuantumCharacter` | 0,84 Go | Personnage | **Réserve** : style à voir |

Total entré : environ 22 Go. **16 de ces dossiers ne sont pas dans `.gitignore`** au moment d'écrire ; le chef les y ajoute avec ce bilan, pour qu'aucun ne parte par erreur sur GitHub. À la racine du projet, le lanceur a aussi posé `Readme.txt`, `Construction_VOL1.png` et `Construction_VOL2.png` (non suivis, à ranger).

« Dine & Dash FREE », cité par le créateur : non trouvé sous ce nom dans `Content/` à 12 h 12 (il est peut-être de type « Créer projet »).

### 5.2 Installés dans le moteur le 14/11 (`Engine/Plugins/Marketplace`)

| Plugin | Taille | Tri proposé |
|---|---|---|
| `DataDrivenVehicleSystem` | 0,10 Go | **Garder. Le créateur le juge très important.** Non étudié à ce jour. Avis du chef : l'étudier pour les voitures de la circulation et de la police IA, **sans remplacer la conduite du joueur validée 20/20** tant qu'un essai du créateur ne le demande pas |
| `AdvancedShooterSystem` (deux versions : 14/10 et 14/11) | 0,18 + 0,58 Go | **Retirer l'ancienne** : le doublon provoque des erreurs de compilation depuis la 5.8.4. La nouvelle : réserve. Ce serait un cinquième système de tir |
| `AnimGenExample` | 1,89 Go | **Réserve ou retirer** : exemple de génération d'animations, pas un besoin du jeu |
| `PolygonflowContentBrowserPlugin` (Dash) | 2,30 Go | **Retirer sauf si le créateur s'en sert lui-même dans l'éditeur** : outil de rangement pour une personne, inutile aux sessions |

Le chef ne touche pas à l'installation du moteur : ces retraits se font par le lanceur Epic.

### 5.3 Les cinq packs du 13/11 (`D:\\Hot Point\\Assette\\nouve`)

| Pack | Tri |
|---|---|
| `FPSMultiplayerTemplate6-ue-5.7` | **Base du joueur à l'essai** (copié dans `Content/FPS`) |
| `RPG_Engine_Ultimate_Multiplayer_Framework_5.5` | **Réserve**. D'après sa structure : bâti pour un joueur (29 éléments répliqués sur 872). On y prendrait plus tard nage, échelles, grenades, boutiques, dialogues |
| `multiplayer-fps-kit--game-dev-pro-5.6` | **Réserve de pièces** : bras, recul, glissade, lunettes |
| `Modern_Weapons_Sound_System_-_ALL-IN-ONE_5.5` | **Réserve** : le créateur ne veut pas qu'on touche au son du pack de tir |
| `civiliannpcsai-ue-5.6` | **En attente** : civils en pause |

### 5.4 Déjà dans le projet avant le 13/11

- **Servent** : `CityStreets` (routes, sols), `DZ_Assets`, `Crime_Scenes`, `Vehicles_Vol1`, `Gun_Shop`, `ModularBank`, `Modular_Police`, `Soldier_03`, `GoodSkyV3`, `Characters` (Game Animation Sample), plugins `DriftVehicleKit` et `NarrativePro`.
- **Narrative Pro** (6,6 Go, plugin à code) : notre contrôleur et notre état de joueur en héritent depuis le 13/11 au soir. Si le nouveau pack devient la base, il faudra décider ce que Narrative garde (inventaire, dialogues, capacités) ou perd. **Question pour le QG.**
- **En quarantaine depuis le 13/11** (`D:\\Hot Point\\HorsProjet\\quarantaine_1311`, 40,1 Go, rien effacé) : parties non utilisées de `City` (28 Go), `Calysto`, `PoliceAI` sauf la poursuite et les sirènes, `WindowCubeMaps`, 78 cartes de démonstration. 72 journaux relus depuis : aucun fichier manquant. L'effacement définitif attend un ordre du chef, non donné.
- **Autres lignes de l'inventaire du 13/11 jamais traitées** (`Saved/Claude/Nettoyage/inutile_1311.md`) : armes non utilisées, entrepôt, mobilier, intérieurs de commerces, mannequins, animations en trop, soit environ 10 Go « moyens ».

### 5.5 Avis du chef sur le tri

En deux jours on a sorti 40 Go et fait entrer 30 Go. Le projet a aujourd'hui **quatre squelettes de jeu pour le joueur** sur le disque (Narrative Pro, FPS Template, RPG Engine, FPS Kit), un cinquième dans le moteur (Advanced Shooter), et **trois systèmes de véhicules** possibles (DriftVehicleKit validé, DataDrivenVehicle, les voitures de CitySample). Tant qu'on n'a pas écrit **une ligne par système : « la base est X, le reste est en réserve »**, chaque session risque de brancher son travail sur une base différente.

## 6. Où ça se mélange (constats du chef, sans ménagement)

1. **Trop de sessions pour un seul Unreal.** 19 sessions existent, jusqu'à 12 ont travaillé en même temps. Elles passent une grande partie de leur temps à s'attendre dans la file. Le 13/11, la file s'est bloquée plusieurs fois : un éditeur resté ouvert a retenu cinq sessions un quart d'heure.
2. **Un seul index Git pour tous.** Quand deux sessions enregistrent au même moment, les fichiers de l'une partent dans le commit de l'autre. Exemple du 14/11 à 11 h 14 : la consigne du chef est partie dans un commit de la session des bâtiments, qui porte un autre message. L'historique ne dit donc pas toujours qui a fait quoi.
3. **Deux voix donnent des ordres.** Le chef distribue le travail ; le créateur écrit aussi directement aux sous-sessions (« ne continue pas ce système », « pause », demande d'espace disque à la session « scène de crime »). C'est son droit, mais le chef l'apprend après coup, et deux consignes se croisent : le soir du 13/11, le chef avait demandé une dernière capture de l'ancien système quelques minutes avant que le créateur ne l'arrête.
4. **La consigne grossit plus vite qu'on ne la lit.** 27 sections, dont 10 en 24 heures ; plusieurs s'annulent entre elles (les sons d'armes ont été lancés, annulés, relancés pour demain, puis interdits en six heures).
5. **Le socle change sous les pieds.** Base du joueur changée deux fois en un mois ; carte reconstruite quatre fois en 24 heures ; moteur mis à jour pendant le travail ; packs ajoutés par le lanceur pendant qu'une session compile. Chaque changement jette une partie du travail de la veille : la visée dans le viseur réussie le 13/11 au soir sur l'ancien système n'aura servi qu'une heure.
6. **Les sessions se réveillent entre elles.** Le chef avait fixé 3 sessions le 14/11 au matin ; il y en a eu 5, parce que deux d'entre elles en ont appelé une troisième. La jauge a pris 5 % en une heure.
7. **Des domaines qui se recouvrent.** La rue témoin a quatre mains (carte, bâtiments, lumière, gratuits) ; les lieux dépendent de la carte, des bâtiments et du joueur ; l'ancienne session « ambiances sonores » est devenue celle des bâtiments et garde son ancien nom dans l'outil.
8. **Des erreurs du chef lui-même** : heures écrites fausses dans les documents puis corrigées (trois fois) ; une reconstruction annoncée sans avoir été vérifiée ; la baisse des tours ordonnée une heure avant une reconstruction complète ; un bilan chiffré « 45 Go » devenu 40.
9. **Ce qui n'est jamais fait faute de place** : un essai sur 2 PC, la circulation, les civils, les fiches périmées (74 fichiers dans `TASKS/`), la remise à jour de `main` (321 commits de retard).

## 7. Problèmes ouverts, à trancher ou à réparer

| # | Problème | Gravité | Qui peut le lever |
|---|---|---|---|
| 1 | Plugin `AdvancedShooterSystem` en double dans le moteur : erreurs à chaque compilation, compilation refusée d'après la session de la lumière | **Bloquant pour compiler** | Le créateur, dans le lanceur Epic |
| 2 | Travail du 14/11 de la session du joueur non enregistré dans Git (`Config/DefaultEngine.ini`, 3 fichiers de code, fiche) | Élevée : perdu si le dossier bouge | S16, à la reprise |
| 3 | Aucune base du joueur n'est « la » base : l'ancien système est arrêté, le nouveau n'est branché à rien | Élevée | Décision après l'essai du créateur |
| 4 | Relevé de la carte rouge (109 erreurs), casse rouge | Moyenne | S9, S19 |
| 5 | Bijouterie et supérette sans bâtiment | Moyenne | S9, S19, S13 |
| 6 | 16 dossiers de packs hors `.gitignore` | Réglé avec ce bilan | Chef |
| 7 | Usage : 71 %, 3 jours et demi avant la remise à zéro | Élevée : environ 6 heures de travail à 5 sessions | Organisation |
| 8 | `main` a 321 commits de retard | Moyenne | À décider |
| 9 | Son des tirs jamais entendu ; multijoueur jamais essayé sur 2 PC | Élevée pour un jeu multijoueur | À planifier |
| 10 | Vitesse : mesures entre 37 et 132 images/s selon l'endroit, la fenêtre et la méthode ; plus de référence commune depuis la 5.8.4 | Moyenne | S15 |

## 8. Ce que le chef recommande (à critiquer par le QG)

1. **Geler le socle une semaine** : moteur 5.8.4, une base par système écrite dans `ARCHITECTURE.md`, plus aucun pack ajouté sans passer par une seule session.
2. **Passer de 19 sessions à 4 ou 5**, chacune propriétaire d'un domaine sans recouvrement : (a) joueur et armes, (b) carte et bâtiments, (c) lumière, matières et vitesse, (d) lieux et police, (e) rangement et packs. Les autres sont archivées, leur fiche fermée.
3. **Une file à sens unique** : une seule session a Unreal par tranche d'une heure ; les autres travaillent sans Unreal.
4. **Un seul canal d'ordres** : quand le créateur écrit à une sous-session, elle le recopie aussitôt au chef, mot pour mot, avant d'agir.
5. **Une consigne d'une page**, réécrite, à la place des 27 sections ; l'ancienne devient une archive.
6. **Deux preuves avant tout nouveau chantier** : le son des tirs entendu par le créateur, et deux joueurs dans la même partie sur 2 PC.
7. **L'essai du créateur décide de la base du joueur** : le pack de tir tel quel dans `Jouer.bat`, sa note, puis seulement le rebranchement (5 à 8 jours estimés).
8. **Finir une chose à la fois** : la rue témoin jusqu'à sa note, avant d'habiller un autre quartier.

## 9. Questions pour le QG

1. Faut-il garder Narrative Pro (inventaire, dialogues, capacités) si le pack de tir devient la base, ou repartir entièrement de ce pack ?
2. `DataDrivenVehicle` : pour quoi faire, sachant que la conduite du joueur est validée sur DriftVehicleKit ? Circulation et police IA seulement ?
3. Combien de sessions, et quels domaines, pour ne plus se marcher dessus ?
4. La rue témoin est-elle la bonne méthode, ou vaut-il mieux acheter ou générer les bâtiments (le créateur est prêt à payer un abonnement) ?
5. Faut-il remettre `main` à jour maintenant, et purger l'historique des gros fichiers ?
6. Quel ordre pour les deux semaines qui viennent, avec 30 % d'usage restant cette semaine ?
7. Les 10 Go « moyens » de l'ancien inventaire et les 22 Go entrés le 14/11 : quel tri final ?

## 10. Où regarder

- Règles du jeu : `GAME_DESIGN.md` ; style : `STYLE.md` §1 ; marche à suivre : `PROCEDURE.md` ; index des fiches : `TASKS/_INDEX.md`.
- Consigne des sessions : `TASKS/SOUS-SESSIONS-ASSETS-1111.md` (§18 à §27 pour les 13 et 14/11).
- Journal du chef : `TASKS/_JOURNAL.md` (bloc « Tâche en cours ») ; journal des sessions : `TASKS/_JOURNAL_TM3.md`.
- Étude des packs du joueur : `TASKS/TS16-systemes-complets.md` §13 et §14.
- Inventaire de l'inutile : `Saved/Claude/Nettoyage/inutile_1311.md` (hors Git, sur le PC).
- Sélection des gratuits : `Saved/Claude/Ressources/Selection_Fab_1411.md` (hors Git, sur le PC).
- Images : `Saved/Claude/` n'est pas dans Git ; les captures citées ici sont sur le PC du créateur.
- Chiffres du 13 et du 14/11 : 186 commits sur la branche, dont 13 le 14 ; disque D: 451 Go libres sur 954.
