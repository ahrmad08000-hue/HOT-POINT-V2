# T04c — La scène de crime : traces, indices, ruban (pack `Crime_Scenes`)

> Fiche écrite le 11/11/2026 par la sous-session **S4 scene-de-crime** (lancée par « POINT CHAUD coordination », `TASKS/SOUS-SESSIONS-ASSETS-1111.md`), au cycle complet (`TASKS/_CYCLE_COMPLET.md`).
> Elle reprend et remplace l'élément **S24 `INDICE`** de `TASKS/T04b-piste.md` (douilles d'une scène de tir), en l'élargissant à tout le pack.
> Règle centrale appliquée d'abord (`CLAUDE.md`, priorité des documents) : **pas de sang** (`STYLE.md` §7 « Pas de représentation graphique du sang ni du gore », repris par `GAME_DESIGN.md` §6). La consigne de sous-session citait « sang » : il est remplacé par des traces sans gore (craie, drap, housse). Le pack ne contient d'ailleurs aucun sang.

| Champ | Valeur |
| --- | --- |
| Statut | étapes 1 à 9 et 11 faites (étude, fiche, données, serveur, contenu, interface, camps, liens écrits, essais verts avec preuve, relecture indépendante) ; **en attente** : l'essai du créateur (étape 10) et les branchements demandés le 11/11 aux autres sessions (« Liens ») ; clôture (étape 12) : `GAME_DESIGN.md` §5 par la session documents |
| Agent | Claude Code d'Ahrmad, sous-session S4 scene-de-crime |
| Modèle | Opus 5.5 |
| Réseau | **le serveur décide de tout** (`UHotPointIndices`) ; les clients reçoivent l'état (famille, nombre, graine, numéro) et dessinent tous la même chose ; le nom d'un tireur ne part qu'aux policiers (carnet répliqué à son seul propriétaire) |
| Fichiers | `Source/HotPoint/Crime/HotPointIndices*` (7 fichiers), `Data/Indices*.csv` (4 fichiers), `Content/Indices/` (tables livrées), cette fiche |
| Dépend de | Core (canal : `OnCrime`, `OnMisATerre`, `OnArrestation`), Weapons (arme du tireur, santé), Police (policiers IA, lecture seule), Player (`IHotPointInteractif`, touche E), Sons (S7, `HotPointSons::JouerPourTous`) |

## Objectif

Chaque crime laisse **des traces physiques** que la police lit pour remonter la piste (`GAME_DESIGN.md` §5 : « la police suit les traces, pas le bandit »). Un tir laisse des douilles ; une personne à terre, une arrestation, un mort laissent une marque. La police relève les indices (plaquettes numérotées, craie, sachets), boucle les scènes graves (ruban, barrières, mallette), et apprend ce que l'indice dit : calibre, nombre, âge, tireur s'il est recherché. Le bandit peut **effacer** ses traces (ramasser ses douilles) et sait quand on a relevé les siennes. Tout disparaît avec la partie (le serveur repart à neuf, `GAME_DESIGN.md` §1 et §12).

## 1. Étude (se renseigner)

### 1.1 Comment les jeux appréciés le font

| Jeu | Ce qu'il fait | Chiffres | Ce qu'on en prend | Source |
| --- | --- | --- | --- | --- |
| *GTA RP* (FiveM, `qb-policejob`) | Une douille **à chaque tir**, posée au hasard à ±1-2 m du tireur ; la police (lampe torche) la ramasse à 1,5 m dans un sachet qui note le calibre et la rue ; `/clearcasings` efface à 10 m en 5 s ; gouttes de sang et empreintes | 1 douille/tir, 1,5 m, 10 m, 5 s | douille à chaque tir, dispersion 1,1 m, sachet, calibre lu, le bandit peut effacer | [J1] [J2] |
| *Police Simulator: Patrol Officers* (mise à jour « Crime Scene ») | Poteaux posés, le ruban les relie seul ; les PNJ évitent la scène ; repères numérotés + photos remplissent une barre ; pleine, l'identité du suspect est révélée | — | ruban entre poteaux, repères numérotés, l'indice révèle le suspect | [J3] |
| *Ready or Not* | Les armes lâchées sont des preuves à sécuriser et à signaler ; « toutes les preuves » pour le rang S | — | chaque indice relevé = une **preuve** comptée | [J4] |
| *SWAT 4* | Score parfait : toutes les armes sécurisées (preuves envoyées au labo) | — | idem | [J5] |
| *Payday 2* | Corps découverts = alarme ; **housses mortuaires** pour cacher les corps (atout payant) | 1 600 à 20 800 $ l'atout | housse (ici par la police), corps qui « parle » | [J6] |
| *Hitman* (Blood Money, 3) | Un corps découvert met tout le monde en alerte ; on cache les corps (2 par placard) ; flaques de sang dans Blood Money | 2 corps/cachette | le bandit est prévenu quand ses traces sont trouvées | [J7] |
| *Red Dead Redemption 2* | Un corps trouvé est signalé, des agents viennent enquêter ; sans témoin, pas de prime | — | la police vient traiter la scène (IA) | [J8] |
| *Dead by Daylight* | Le chasseur suit les marques de griffe (10 s) et les flaques de sang des blessés | 10 s | la **direction de fuite** se lit au sol (empreintes), mais seulement les premiers mètres | [J9] |
| *L.A. Noire* | On fouille la scène, chaque indice va au carnet ; note selon les indices trouvés | 1 à 5 étoiles | le **carnet** du policier | [J10] |
| *GTA V* (solo, GTA Online) | Aucune trace : les étoiles savent tout | — | ce que `GAME_DESIGN.md` §5 refuse ; nos traces font la différence | (jeu) |
| Réel | La craie autour d'un corps est rare aujourd'hui (on évite de contaminer) | — | la silhouette à la craie reste un **symbole stylisé**, non réaliste, sans gore (`STYLE.md`) | [J11] |

Avis des joueurs retenus : en *GTA RP*, les preuves balistiques sont l'un des outils de police les plus joués (scripts payants entiers dédiés : r14-evidence, gfx-evidence [J2]) ; les joueurs de *Ready or Not* se plaignent quand une preuve est invisible ou ne compte pas [J4] → **chaque indice doit se voir et compter**, sans bogue d'affichage (essais visuels et réseau ci-dessous).

### 1.2 Méthode technique éprouvée dans Unreal 5.8 (en-têtes vérifiés)

| Besoin | Méthode | En-tête (`C:\Program Files\Epic Games\UE_5.8\Engine\Source\Runtime\...`) |
| --- | --- | --- |
| Le serveur décide, à son rythme | `UTickableWorldSubsystem` (comme Police) | `Engine/Public/Subsystems/WorldSubsystem.h` l.89-92 |
| Un acteur par tas, pas par douille | état répliqué (famille, nombre, graine) ; chaque machine refait les places à partir de la graine (`FRandomStream`) | `Core/Public/Math/RandomStream.h` |
| Des dizaines de douilles pour un appel de dessin | `UInstancedStaticMeshComponent::AddInstance` | `Engine/Classes/Components/InstancedStaticMeshComponent.h` l.271, `ClearInstances` l.431 |
| La craie au sol, qui suit trottoirs et marches | `UDecalComponent` (matière du pack en domaine « decal ») : `SetDecalMaterial` l.117, `DecalSize` l.82, `SetFadeScreenSize` l.105 | `Engine/Classes/Components/DecalComponent.h` |
| Réseau léger | acteurs **dormants** (`DORM_DormantAll`, `Engine/Classes/Engine/EngineTypes.h` l.3604), réveillés à chaque changement (`FlushNetDormancy` l.3178), fréquence 2 Hz (`SetNetUpdateFrequency` l.4624), distance de réplication (`SetNetCullDistanceSquared` l.4648), `ForceNetUpdate` l.3723 | `Engine/Classes/GameFramework/Actor.h` |
| Arrivée en cours de partie | un acteur dormant envoie son état courant à toute nouvelle connexion (et à un client qui arrive à portée) | idem |
| Infos réservées à un joueur | un acteur « carnet » par joueur, possédé par son contrôleur, `bOnlyRelevantToOwner` l.329 | `Engine/Classes/GameFramework/Actor.h` |
| Créer un acteur rempli avant `BeginPlay` | `UWorld::SpawnActorDeferred` l.3851 puis `FinishSpawning` | `Engine/Classes/Engine/World.h` |
| Poser au sol, voir un mur | `LineTraceSingleByObjectType` l.2185 (décor fixe seulement) | `Engine/Classes/Engine/World.h` |
| Afficher le carnet | Slate dans la vue : `UGameViewportClient::AddViewportWidgetContent` l.258 | `Engine/Classes/Engine/GameViewportClient.h` |
| Son seulement d'un changement récent | `AGameStateBase::GetServerWorldTimeSeconds` l.72 ; `UGameplayStatics::PlaySoundAtLocation` l.734 | `Engine/Classes/GameFramework/GameStateBase.h`, `Engine/Classes/Kismet/GameplayStatics.h` |
| Tables lisibles | CSV → `UDataTable::GetRowMap` l.107 ; chemins d'assets `FSoftObjectPath::TryLoad` l.308 | `Engine/Classes/Engine/DataTable.h`, `CoreUObject/Public/UObject/SoftObjectPath.h` |

### Sources

- [J1] qb-policejob, `client/evidence.lua` : https://github.com/qbcore-framework/qb-policejob/blob/main/client/evidence.lua
- [J2] Documentation qb-policejob : https://qbcore.org/docs/qbcore-resources/qb-policejob ; r14-evidence : https://forum.cfx.re/t/paid-qb-esx-r14-evidence-an-expanded-and-enhanced-evidence-script-for-fivem/4860062
- [J3] Police Simulator: Patrol Officers, Crime Scene Update : https://www.astragon.com/news/detail/police-simulator-patrol-officers-sirens-on-crime-scene-update-update-11-and-multipurpose-police-vehicle-dlc-available-now-1 ; https://thegg.net/press-releases/police-simulator-patrol-officers-has-just-released-its-crime-scene-update/
- [J4] Ready or Not, preuves : https://steamcommunity.com/app/1144200/discussions/0/4035852725104198716 ; https://www.sportskeeda.com/esports/ready-or-not-s-rank-guide-how-get-highest-mission-rating
- [J5] SWAT 4 : https://en.wikipedia.org/wiki/SWAT_4
- [J6] Payday 2 : https://payday.fandom.com/wiki/Diamond_Store ; https://steamcommunity.com/app/218620/discussions/8/282992646973532727/
- [J7] Hitman : https://www.gamepressure.com/hitman-iii/bodies-how-to-get-rid-of-them/zee225 ; https://tvtropes.org/pmwiki/pmwiki.php/VideoGame/HitmanBloodMoney
- [J8] Red Dead Redemption 2 : https://www.rdr2.org/wiki/wanted-system/ ; https://www.gamesradar.com/red-dead-redemption-2-bounty-and-wanted-level
- [J9] Dead by Daylight : https://deadbydaylight.fandom.com/wiki/Scratch_Marks ; https://deadbydaylight.wiki.gg/wiki/Pools_of_Blood
- [J10] L.A. Noire : https://primagames.com/eguides/la-noire-2017-remaster/basics/detective-work
- [J11] Silhouette à la craie : https://en.wikipedia.org/wiki/Chalk_outline

## 2. Décisions (règle « Décider soi-même », 07/11)

| N° | Décision | Raison | Repère |
| --- | --- | --- | --- |
| D1 | **Une douille à chaque tir** d'arme à feu (pas le couteau), rangée dans le **tas** de son tireur (même tireur, moins de 2,5 m, moins de 20 s) ; un tas plein (40) en ouvre un autre à côté ; 10 min au sol après le **dernier** tir (T04b S24) ; les douilles de la police sont du décor (2 min, rien à relever) | c'est ce qui marche en *GTA RP* ; un acteur par tas tient le réseau à 14 joueurs | [J1] |
| D2 | La police **relève** un tas (E maintenu 2 s) ; un bandit le **ramasse** (E 1 s) ; refus serveur s'il est à plus de 4 m, s'il n'a pas le bon camp, si c'est déjà fait | T04b S24 ; contre-jeu du bandit (*GTA RP* `/clearcasings`) | [J1] [J2] |
| D3 | Relevé, le policier apprend **calibre, genre d'arme, nombre, âge** ; le **tireur est nommé seulement s'il est recherché** (sinon « tireur non identifié ») ; **un rapport et une ligne de carnet par tireur et par scène** (les tas suivants du même tireur dans la même scène sont marqués et comptent comme preuves, sans nouvelle ligne) | règle 6 de T04b ; S24 « une fois par scène » et règle 5 (une répétition par source et par bandit) ; *Police Simulator* : l'indice révèle le suspect | [J3] |
| D4 | **Aucune position donnée par T04c** : le relevé est un **rapport** (`OnRapportIndice`) ; c'est la piste qui décide d'un cercle (règle 3 : seulement s'il est plus récent que le point chaud, avec le délai et la précision du palier) | T04b S24 « appel radio seul », règles 1, 2 et 8 (seule la piste donne une position) ; une première version donnait une zone directe : retirée après la relecture indépendante (11/11) | T04b |
| D5 | Chaque indice relevé = **une preuve** contre le bandit (`NbPreuves`) ; l'arrestation et la prime s'en servent (voir « Liens ») | *Ready or Not*, *SWAT 4* : la preuve compte | [J4] [J5] |
| D6 | **Carnet** : chaque policier lit chaque relevé (en haut à droite, 12 s, avec distance et direction depuis lui) ; le bandit lit « Tes douilles ont été relevées par la police (n°3) » | *L.A. Noire* (carnet) ; `GAME_DESIGN.md` §5 « le bandit voit ce qui le trahit » ; *Hitman* (on sait quand un corps est trouvé) | [J10] [J7] |
| D7 | Une **scène** = les traces à moins de 20 m ; **grave** si une personne y est tombée, arrêtée ou morte, ou 12 douilles et plus. La police la **traite** quand un policier relève un tas (E), ou quand un policier (**humain ou IA**) reste **6 s d'affilée** à moins de 12 m d'une scène **sécurisée** (aucun bandit debout à moins de 12 m) ; l'IA relève alors tout. **Chaque élément n'est traité qu'au passage** : une trace arrivée après attend le passage suivant | *Police Simulator* (on sécurise puis on traite sur place), *RDR2* (des agents viennent enquêter) ; à 7 policiers humains il peut n'y avoir aucune IA : les humains traitent aussi | [J3] [J8] |
| D8 | Scène grave traitée : **ruban** sur poteaux autour des traces (4 à 12 m de rayon, un poteau tous les 3 m), **barrières** et **cônes** dehors, **plaquettes de boussole** et **mallette** (boîte ouverte, boîtes, sachets) dedans ; 5 min | *Police Simulator* | [J3] |
| D9 | **Qui franchit le ruban, sauf la police, le casse** : la travée tombe au sol (bouts couchés du pack) et la police l'apprend (« [Scène] Ruban franchi », sans nom, une fois par 30 s) ; les personnages et les voitures des joueurs comptent ; les voitures de circulation et les civils évitent la scène (demandé à S3 et à pnj-civils le 11/11) | *Police Simulator* : les PNJ évitent la scène ; ici un ruban cassé dit à la police que quelqu'un est passé | [J3] |
| D10 | **Silhouette à la craie** là où une personne est tombée, tracée quand elle est partie ; **partielle** si un mur est tout près (haut du corps, jambe ; tête et bras si adossée) ; **double** pour deux personnes tombées l'une contre l'autre ; **mains** à la craie là où quelqu'un a été menotté ; une **lettre** (A, B...) par personne | symbole du polar, stylisé, sans gore (`STYLE.md` §7) | [J11] |
| D11 | **Mort** (PNJ tué, arrêté qui succombe) : au passage de la police, le corps est **couvert d'un drap** (corps sous drap du pack, housse vide à côté, cône « EVIDENCE »), **mis en housse** 60 s plus tard, **emporté** 3 min plus tard ; la craie reste | *Payday 2* (housses), *RDR2* ; PEGI 18 sans gore | [J6] [J8] |
| D12 | **Empreintes de fuite** : on suit le tireur 3 s après son dernier tir (seulement son dernier tas), depuis sa place au moment du tir ; relevé, 4 pas cerclés à la craie et une flèche montrent la direction de ses premiers mètres ; **flèche de trajectoire** vers la personne touchée | *Dead by Daylight* : on lit la fuite au sol, mais ici seulement le départ (jamais de position en continu, `GAME_DESIGN.md` §5) | [J9] |
| D13 | **Pas de sang** (règle centrale) ; pas d'identité réelle : le ruban dit « POLICE LINE / CRIME SCENE », la barrière « POLICE DEPT » (mots génériques, aucune organisation réelle, `GAME_DESIGN.md` §13) ; les barrières sans inscription servent aussi | `STYLE.md` §7, `GAME_DESIGN.md` §13 | — |
| D14 | Plafonds : 96 tas, 24 scènes (les plus vieux partent, la police d'abord ; jamais une scène où un corps est sous drap) ; réplication à 150 m (ruban 250 m) ; poteaux du ruban calculés par le serveur et envoyés | 14 joueurs, 10 tirs/s à la mitraillette : essai de charge ; images par seconde du pire cas mesurées (Rapport) | — |
| D16 | Sons : par la bibliothèque commune de S7 (`HotPointSons::JouerPourTous`), événements `INDICE.RELEVE`, `INDICE.RAMASSE`, `RUBAN.CASSE` joués chez les joueurs proches | une seule bibliothèque de sons d'interaction (S7, `TASKS/SOUS-SESSIONS-ASSETS-1111.md`) | — |
| D17 | `Indices_Armes.csv` : le pistolet lourd (,45) éjecte ses douilles ; pas de revolver (un revolver garde les siennes dans le barillet) | logique du réel (`GAME_DESIGN.md` §3) | — |
| D15 | Le reste du pack sert aussi : **dessins à la craie** posés par la carte (marelle, dessins d'enfants, jeu de piste, cible de billes), avec les formes que la police n'emploie pas (cadres, flèches courbes et coudées, soleil, cœur, feuille, crayon) | carte vivante (`GAME_DESIGN.md` §6 et §17) | — |

Rien n'est demandé au créateur : aucune de ces décisions ne touche ses garde-fous, l'identité du jeu ou une de ses décisions écrites.

### Les chiffres : source ou raison (tous dans `Data/Indices.csv`, hypothèses à confirmer à l'essai du créateur comme tout chiffre de `GAME_DESIGN.md`)

| Chiffre | Valeur | Source ou raison |
| --- | --- | --- |
| Durée d'une douille au sol | 600 s | T04b S24 (10 min) |
| Relever / ramasser | 2 s / 1 s | T04b S24 ; *GTA RP* : ramasser une douille est immédiat, effacer une zone 5 s [J1] |
| Rayon d'une scène | 20 m | T04b S24 |
| Dispersion des douilles | 1,1 m | *GTA RP* : de 1 à 2 m autour du tireur [J1] |
| Douilles debout / abîmées | 12 % / 15 % | moins que la part des variantes du pack (11 debout et 15 abîmées sur 42) : la douille couchée domine, comme au réel |
| Tas : rayon, fenêtre, plein | 2,5 m, 20 s, 40 | un pas de côté reste le même tas ; 20 s = un échange de tirs avant de bouger (*Payday 2* : assauts de 20 à 40 s) ; un tas plein en ouvre un autre |
| Scène grave | 12 douilles | un chargeur de pistolet entier (`Armes.csv` : 12) : au-delà, c'est une fusillade |
| Passage de la police | 6 s à 12 m | *Police Simulator* : poser poteaux et repères prend quelques secondes [J3] ; 12 m = un regard sur une scène de 20 m |
| Marquage, ruban | 300 s | la moitié de la vie d'une douille : la scène reste lisible 5 min après le passage, puis la rue redevient jouable |
| Drap, housse, emporté | 60 s, 180 s | *RDR2* : un corps signalé est enlevé en quelques minutes [J8] ; assez long pour être vu des joueurs qui passent |
| Silhouette | 1,5 m | la personne s'est relevée ou a été déplacée (plus d'une longueur d'épaules) |
| Empreintes | 3 s, 4 pas de 70 cm | *Dead by Daylight* : marques de fuite visibles 10 s [J9] ; ici seulement le départ (3 s de course : 4 enjambées lisibles) |
| Ruban | 4 à 12 m, un poteau tous les 3 m, 84 cm | longueurs du ruban du pack (1, 2, 3 m) ; poteau du pack 90 cm |
| Plafonds | 96 tas, 24 scènes | 14 joueurs × 7 tas ; 24 scènes = toute la ville en pleine fusillade ; pire cas mesuré (Rapport) |
| Réseau | 150 m (ruban 250 m) | une douille (2 cm) ne se voit plus au-delà ; le ruban se voit de loin |
| Carnet | 6 lignes, 12 s | le temps de lire deux lignes en courant (*L.A. Noire* : le carnet se relit [J10]) |

## 3. Le pack entier (`Content/Crime_Scenes`, hors Git)

`Data/Indices_Assets.csv` : **382 lignes**, 49 familles ; chaque maillage (241), chaque décalque de craie (133 instances), les 3 matières mères et les 2 cartes y figurent ; les 236 textures passent par les matières. L'essai `HotPoint.T04c.Tables` vérifie qu'**aucun asset du pack n'est oublié**.

| Familles | Assets | Usage |
| --- | --- | --- |
| `DOUILLE_9MM`, `_556`, `_762`, `_045`, `_50`, `_CHEVROTINE` | 32 douilles (couchées, debout, abîmées) | tas au sol ; `Indices_Armes.csv` donne la famille de chaque arme (pistolet et mitraillette 9 mm, mitrailleuse 7,62 ; fusil d'assaut 5,56 du SWAT, fusil à pompe, revolver ,45, fusil de précision ,50 pour les armes à venir) ; 12 % debout, 15 % abîmées |
| `PLAQUETTE_CLASSIQUE`, `PLAQUETTE_CONE` | 33 + 33 | numéro d'un tas relevé (une famille par scène, au hasard) ; sans numéro au-delà de 32 |
| `PLAQUETTE_DAMIER`, `ETIQUETTE`, `REGLE`, `FLECHE_PREUVE` | 30 + 9 + 4 + 1 | cube d'échelle numéroté, étiquettes là où était chaque douille, règle, flèche-repère |
| `PLAQUETTE_LETTRE`, `BOUSSOLE` | 26 + 4 | lettre d'une personne ; nord, est, sud, ouest au bord du ruban |
| `SACHET_PLAT`, `SACHET_FERME`, `SACHET_OUVERT` | 4 + 5 + 6 | sachet des douilles relevées (taille selon le nombre) ; mallette |
| `BOITE`, `BOITE_COUVERCLE`, `BOITE_OUVERTE` | 5 + 1 + 3 | mallette de scène (et salle des scellés : « Liens ») |
| `CONE_PREUVE`, `CONE_ROUTE`, `BARRIERE` | 1 + 1 + 4 (1 maillage, 4 matières) | cône au pied d'un mort ; signalisation ; barrières |
| `POTEAU`, `RUBAN_1` à `RUBAN_6`, `RUBAN_NOEUD` | 1 + 24 + 3 | ruban de 1, 2 ou 3 m mis bout à bout ; bouts couchés quand une travée est cassée ; nœuds |
| `CORPS_DRAP`, `HOUSSE`, `HOUSSE_VIDE`, `HOUSSE_PLIEE` | 6 + 5 + 2 + 1 | mort couvert, en housse ; housse vide à côté ; housse pliée dans la mallette |
| `CRAIE_SILHOUETTE`, `_DOUBLE`, `_PARTIELLE`, `_MAINS`, `_PAS` | 14 + 1 + 7 + 2 + 2 | silhouettes, partielles, mains (arrestation), empreintes de fuite |
| `CRAIE_CHIFFRE`, `CRAIE_LETTRE`, `CRAIE_CERCLE`, `CRAIE_FLECHE` | 30 + 26 + 32 + 3 | numéro, lettre, ronds autour des douilles, flèches de fuite et de trajectoire |
| `CRAIE_CADRE`, `CRAIE_FLECHE_COURBE`, `CRAIE_FLECHE_ANGLE`, `CRAIE_DESSIN` | 5 + 3 + 4 + 4 | dessins de la carte (`Indices_Dessins.csv`) |
| `MATIERE_MERE`, `VITRINE` | 3 + 2 | matières mères (toutes les instances passent par elles) ; les 2 cartes de démonstration du pack : aucune fonction en partie, gardées telles quelles |

Matières qui pointent vers une texture absente (`/Game/Morgue_Remastered/...`) : 20 assets du pack. Décision : **laissées telles quelles**. Le créateur dit ses assets entièrement fonctionnels (règle du 11/11, 16 h) ; la référence ne sert qu'à un paramètre inutilisé (simple avertissement au chargement) ; les « vider » réécrirait des fichiers du créateur hors Git, sans retour possible (`AGENTS.md` §7, garde-fou 3). Si la coordinatrice tient à les vider : copie du pack d'abord, dite dans le rapport.

## 4. Les éléments

Forme : **Bandit**, **Police**, **PNJ**, **Voit et entend**, **Si ça rate**, **Chiffres**, **Carte**, **Liens**, **Essais**.

### Tableau de suivi (12 étapes)

| Élément | 1 Étude | 2 Fiche | 3 Données | 4 Serveur | 5 Contenu | 6 Interface | 7 Camps, PNJ | 8 Liens | 9 Essais | 10 Créateur | 11 Revue | 12 Clôture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| I1 Douilles au sol | ✅ §1 | ✅ | ✅ `Indices.csv`, `Indices_Armes.csv` | ✅ `TasPourTir` | ✅ pack | ✅ E | ✅ | ✅ Weapons | ✅ 11/11 | ❓ | ✅ relecture indépendante du 11/11 (25 points, tous traités) | ⏳ |
| I2 Relever et marquer | ✅ | ✅ | ✅ | ✅ `Relever` | ✅ | ✅ carnet, E | ✅ | ✅ | ✅ 11/11 | ❓ | | ⏳ |
| I3 Ramasser (bandit) | ✅ | ✅ | ✅ | ✅ `Effacer` | ✅ | ✅ E | ✅ | — | ✅ 11/11 | ❓ | | ⏳ |
| I4 Ce que la police apprend | ✅ | ✅ | ✅ | ✅ rapport, preuves | — | ✅ carnet | ✅ | ❓ demandé le 11/11 : piste (abonnement au rapport), S5 (preuves dans la prime) | ✅ 11/11 | ❓ | ✅ | ⏳ |
| I5 Ce que le bandit apprend | ✅ | ✅ | — | ✅ | — | ✅ carnet | ✅ | — | ✅ 11/11 | ❓ | | ⏳ |
| I6 Chute, arrestation : silhouette, mains | ✅ | ✅ | ✅ | ✅ | ✅ | — | ✅ | ✅ Core | ✅ 11/11 | ❓ | | ⏳ |
| I7 Mort : drap, housse | ✅ | ✅ | ✅ | ✅ `SignalerMort` | ✅ | ✅ carnet | ❓ demandé le 11/11 : pnj-civils (mort d'un PNJ), S5 (arrêté qui succombe) | ❓ idem | ✅ 11/11 | ❓ | ✅ | ⏳ |
| I8 Scène et traitement (humain, IA) | ✅ | ✅ | ✅ | ✅ | — | — | ✅ IA | ✅ Police | ✅ 11/11 | ❓ | | ⏳ |
| I9 Ruban et matériel ; ruban cassé | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ carnet, son S7 | ❓ évitement demandé le 11/11 (S3, pnj-civils) | — | ✅ 11/11 | ❓ | ✅ | ⏳ |
| I10 Empreintes de fuite, trajectoire | ✅ | ✅ | ✅ | ✅ | ✅ | — | ✅ | — | ✅ 11/11 | ❓ | | ⏳ |
| I11 Durées, plafonds, remise à zéro, réseau | ✅ | ✅ | ✅ | ✅ | — | — | — | ✅ partie | ✅ 11/11 | — | | ⏳ |
| I12 Dessins à la craie de la carte | ✅ | ✅ | ✅ `Indices_Dessins.csv` | — (décor) | ✅ | — | — | ❓ pose demandée le 11/11 (carte-tm3) | ✅ 11/11 | ❓ | ✅ | ⏳ |
| I13 Tout le pack, matières | ✅ | ✅ | ✅ `Indices_Assets.csv` | — | ✅ | — | — | — | ✅ 11/11 | — | | ⏳ |
| I14 Sons | ✅ | ✅ | — (bibliothèque S7) | ✅ `JouerPourTous` | ❓ trois lignes demandées à S7 le 11/11 | ✅ | — | ✅ S7 | ✅ 11/11 | ❓ | ✅ | ⏳ |

### I1 — Les douilles au sol

- **Bandit** : chaque tir d'arme à feu laisse une douille à droite de lui (70 cm), dispersée sur 1,1 m. Les tirs suivants au même endroit grossissent le même tas.
- **Police** : ses tirs laissent aussi des douilles (décor, 2 min, rien à relever).
- **PNJ** : aucun (les vigiles et policiers IA tirent comme la police).
- **Voit et entend** : tout le monde voit les douilles (couchées, quelques-unes debout ou écrasées), au calibre de l'arme. Le son de la douille qui tombe appartient au son de l'arme (pack d'armes à venir).
- **Si ça rate** : le tireur n'a plus d'arme à feu en main → l'arme retrouvée par l'acte du tir (colonne `acte` d'`Indices_Armes.csv` ; les actes des armes à venir y sont des noms proposés à la session des armes) ; arme inconnue → ligne `DEFAUT` (9 mm) ; couteau → `AUCUNE` ; plus de 96 tas → les plus vieux partent (police d'abord).
- **Chiffres** : `douille_duree_s` 600 (T04b), `tas_rayon_cm` 250, `tas_fenetre_s` 20, `tas_max_douilles` 40, `douille_dispersion_cm` 110 ([J1] : 1 à 2 m), `part_debout_pct` 12, `part_abimee_pct` 15.
- **Carte** : là où l'on tire. **Liens** : Weapons (`OnCrime` de type `Tir`, arme du tireur). **Essais** : `T04c.Scene` (6 tirs = 1 tas de 6, 8 m plus loin = 2e tas, police = décor), `T04c.Reseau` (le client voit les 3 douilles).

### I2 — Relever et marquer (police)

- **Police** : E maintenu 2 s sur un tas (« E (maintenir) — Relever les douilles »). Le tas devient : plaquette numérotée (1, 2... par scène ; famille classique ou cône), cube d'échelle, étiquettes 1 à 9 là où étaient les douilles, ronds et numéro à la craie, règle, flèche-repère, sachet à plat (petit à grand selon le nombre). 5 min, puis tout part.
- **Bandit** : ne peut plus rien y faire. **PNJ** : aucun.
- **Voit et entend** : tous voient le marquage ; le son de relevé (sachet) est joué chez les joueurs proches (I14).
- **Si ça rate** : déjà relevé, tas de la police, lecteur non policier, ou à plus de 4 m (client tricheur) → refusé par le serveur, rien ne change.
- **Chiffres** : `lecture_police_s` 2 (T04b), `marquage_duree_s` 300.
- **Essais** : `T04c.Scene` (plaquette n°1 puis n°2, dessin complet, refus), `T04c.Reseau` (le client voit la plaquette n°1).

### I3 — Ramasser ses douilles (bandit)

- **Bandit** : E maintenu 1 s (« E (maintenir) — Ramasser les douilles ») : le tas disparaît (n'importe quel bandit peut nettoyer pour un allié). Ce n'est pas un délit.
- **Police** : ne peut pas « ramasser » ; un tas ramassé ne lui dira rien.
- **Si ça rate** : déjà relevé → impossible. **Chiffres** : `effacer_bandit_s` 1 (T04b). **Essais** : `T04c.Scene`, `T04c.Reseau` (client tricheur).

### I4 — Ce que la police apprend

- **Rapport** (`FHotPointRapportIndice`, délégué `OnRapportIndice`) : genre (DOUILLES, CHUTE, ARRESTATION, MORT), lecteur (humain ou IA), **suspect** (l'auteur : le tireur, celui qui a mis à terre, le policier qui a menotté, le tueur s'il est connu) et son état de joueur, recherché ou non, **victime** et son rôle, lieu, heure du fait, âge, calibre, genre d'arme, nombre, numéro, texte. La piste (T04b) s'y abonne comme source `INDICE` et décide seule d'un cercle (D4).
- **Carnet de chaque policier** : « [Indice n°1] Douilles 9 mm (pistolet) ×7, il y a 1 min 10 s — tireur : Renard (recherché) — à 120 m au nord-est » (ou « tireur non identifié » ; « relevé par l'IA » ; « n°1-3 » quand une IA relève plusieurs tas du même tireur). Une ligne par tireur et par scène (D3).
- **Preuves** (D5), rangées par joueur : elles survivent à sa réapparition.
- **Essais** : `T04c.Scene` (rapport, carnet, une seule ligne par tireur et par scène, preuves), `T04c.Reseau` (carnet de la police jamais chez le bandit).

### I5 — Ce que le bandit apprend

- Son carnet : « Tes douilles ont été relevées par la police (n°3) — à 200 m au sud ». Jamais le carnet de la police (réplication au seul propriétaire). **Essais** : `T04c.Scene`, `T04c.Reseau` (aucune ligne de police chez le bandit).

### I6 — Personne à terre, arrestation

- **Tous** : une personne mise à terre (joueur, policier, PNJ) laisse une marque invisible ; quand la scène est traitée **et** que la personne est partie (relevée, réapparue, à plus de 1,5 m), la silhouette apparaît (complète, partielle près d'un mur, double si deux personnes à moins de 1,2 m), avec sa lettre (plaquette et craie). Menotté sur place : les mains à la craie, après son départ.
- **Chiffres** : `silhouette_depart_cm` 150. **Liens** : Core (`OnMisATerre`, `OnArrestation`). **Essais** : `T04c.Scene` (rien avant la police, rien tant qu'elle est là, craie et lettre A ensuite).

### I7 — Un mort

- **PNJ** (civil, commerçant, vigile) ou arrêté qui **succombe** : le système qui le gère appelle `UHotPointIndices::SignalerMort(Mort, Lieu, Lacet, Rôle)`. Au traitement : drap (et `OnCorpsCouvert` : ce système cache son propre corps), carnet « [Scène] Corps (commerçant), lettre B, il y a 2 min », housse à 60 s, emporté à 3 min, la craie reste 5 min.
- **Si ça rate** : personne n'appelle `SignalerMort` → pas de corps couvert (le corps du PNJ reste tel que son système le montre). **Chiffres** : `housse_apres_s` 60, `housse_emportee_s` 180.
- **Liens** : pnj-civils (mort d'un PNJ, `CORPS_TROUVE` de T04b A8 reste à elle), arrestation S5 (succombé). **Essais** : `T04c.Scene` (drap, diffusion, carnet, housse, craie).

### I8 — Scène et traitement

- Une scène réunit les traces à moins de 20 m. Traitée au **relevé d'un tas** par un policier (E), ou par un **policier humain ou IA** resté **6 s d'affilée** à moins de 12 m d'une scène **sécurisée** (aucun bandit debout à moins de 12 m : pas de ruban au milieu d'une fusillade) ; une IA relève alors tous les tas (« relevé par l'IA »). Chaque marque n'est traitée qu'au passage qui suit son arrivée. Les policiers IA y passent souvent : le central les envoie dans les zones des alarmes et des tirs ; quand les 7 places de police sont humaines, ce sont eux.
- **Chiffres** : `scene_rayon_cm` 2000 (T04b), `scene_grave_douilles` 12, `traitement_ia_rayon_cm` 1200, `traitement_ia_s` 6.

### I9 — Le ruban et le matériel

- Scène grave traitée : poteaux sur un cercle autour des traces (rayon des traces + 3 m, entre 4 et 12 m), posés devant un mur s'il y en a un ; ruban (une des 6 familles, bouts de 1, 2 ou 3 m mis à la suite, nœuds) ; 2 barrières et 4 cônes dehors ; plaquettes N, E, S, O ; mallette ouverte, boîte (avec son couvercle ou un sachet dessus), sachets ; housse pliée s'il y a un mort. 5 min.
- **Ruban cassé** : un personnage ou une voiture de joueur qui le franchit (sauf la police) casse la travée (deux bouts au sol, son `RUBAN.CASSE`) ; la police l'apprend au carnet (« [Scène] Ruban franchi », sans nom) ; elle passe dessous sans le casser. Les voitures de circulation (S3) et les civils (pnj-civils) évitent la scène (demande du 11/11).
- **Chiffres** : `perimetre_*`, `ruban_hauteur_cm` 84, `controle_ruban_s` 0,2. **Essais** : `T04c.Scene` (dessin complet, police ne casse pas, bandit casse), `T04c.Reseau` (ruban et travée cassée chez le client).

### I10 — Empreintes de fuite et trajectoire

- Le serveur suit le tireur 3 s après son dernier tir (seul son dernier tas le suit) ; au relevé, s'il s'est éloigné d'au moins 1,5 m de sa place au moment du tir, 4 pas à la craie (empreintes cerclées) et une flèche montrent la direction de départ. Un tir qui a touché quelqu'un : une flèche vers la personne. Les premiers mètres seulement : jamais de position en continu.
- **Chiffres** : `empreintes_suivi_s` 3, `empreintes_nb` 4, `empreintes_pas_cm` 70. **Essais** : `T04c.Scene` (direction notée à moins de 30°).

### I11 — Durées, plafonds, remise à zéro, réseau

- Tout part seul (10 min au sol, 5 min marqué, 5 min de ruban) ; une scène vide disparaît ; plafonds 96 tas / 24 scènes ; `ToutEffacer()` pour une remise à zéro dans le même monde ; à la fin de la partie le serveur repart à neuf (`GAME_DESIGN.md` §12).
- Réseau : un acteur dormant par tas, marque ou ruban (état seulement) ; carnet au seul propriétaire ; 150 m (250 m pour le ruban). **Essais** : `T04c.Scene`, `T04c.Charge`, `T04c.Reseau`, `T04c.ReseauDedie`.

### I12 — Dessins à la craie de la carte

- `AHotPointIndicesDessin` (acteur à poser, propriété `NomDessin`) : `MARELLE`, `DESSINS_ENFANTS`, `JEU_DE_PISTE`, `CIBLE_BILLES` (47 décalques, `Indices_Dessins.csv`). Places : cours d'école, parcs, places de la ville neuve, à poser par la session carte (note envoyée). **Essais** : `T04c.Tables` (chaque décalque existe), `T04c.Scene` (un décalque par ligne).

### I14 — Sons

- Par la bibliothèque commune de S7 (`HotPointSons::JouerPourTous`, appelée par le serveur) : `INDICE.RELEVE` (sachet qui se ferme), `INDICE.RAMASSE` (douilles ramassées), `RUBAN.CASSE` (plastique arraché), entendus par les joueurs proches. Les trois lignes de `Data/SonsInteraction.csv` sont demandées à S7 (note du 11/11 : S7 écoute les Cues de son pack et choisit) ; tant qu'elles manquent, la bibliothèque ne joue rien et ne signale pas d'erreur.

## Liens avec les autres systèmes (demandes écrites dans les notes partagées)

- **Piste (T04b)** : s'abonner à `UHotPointIndices::OnRapportIndice` (source `INDICE` ; un mort couvert : `MORT`) ; c'est elle qui décide d'un cercle. S24 de T04b est repris ici.
- **Arrestation (S5, T08a)** : appeler `SignalerMort(Arrete, Auteur, Lieu, Lacet, TEXT("arrêté"))` quand un arrêté succombe et retirer sa poupée de chiffon à `OnCorpsCouvert` ; lire `NbPreuves(Bandit)` pour la prime et les points de service à la confirmation (proposition : +10 % par preuve, 5 au plus). Demandé le 11/11.
- **pnj-civils** : appeler `SignalerMort` à la mort d'un PNJ ; cacher son corps à `OnCorpsCouvert` ; faire contourner les scènes (rubans) par les civils. Demandé le 11/11.
- **Circulation (S3)** : les voitures de circulation contournent ou s'arrêtent devant un ruban (`UHotPointIndices::GetPerimetres`, rayon `RayonCm`). Demandé le 11/11.
- **Sons (S7)** : les trois lignes `INDICE.RELEVE`, `INDICE.RAMASSE`, `RUBAN.CASSE`. Demandé le 11/11.
- **Commissariat / grands-coups (salle des scellés)** : boîtes (`BOITE_*`, `BOITE_OUVERTE_*`) et sachets fermés du pack pour le décor de la salle.
- **Carte (carte-tm3)** : poser des `AHotPointIndicesDessin` dans les cours, parcs et places.
- **Documents** : `GAME_DESIGN.md` §5, un paragraphe « Les traces » (proposé dans la note à la coordinatrice).

## 10. Essai du créateur (à faire)

Dans la ville neuve : tirer quelques balles, regarder les douilles ; passer en policier et les relever (E) ; tomber à terre près d'un tas puis se relever ; laisser un policier IA approcher ; traverser le ruban. Note sur 20 et une phrase.

## Rapport (11/11/2026, sous-session S4)

**Compilation** : `Build.bat HotPointEditor Win64 Development -DisableAdaptiveUnity`, compilation entière **verte** (code 0) pendant mon tour (17:00-17:16). Une surcharge `SignalerMort(Mort, Lieu, Lacet, Role)` garde la forme déjà appelée par S5 (`Prison/HotPointArrestation.cpp` l.614) ; rien n'a été modifié chez S5.

**Tables livrées** : `Atelier.CreerTablesIndices` → `Content/Indices/Donnees/DT_Indices` (1 ligne), `DT_IndicesArmes` (9), `DT_IndicesAssets` (382), `DT_IndicesDessins` (47).

**Essais** (journaux dans `Saved/Claude/T04c/`) :

| Essai | Résultat | Ce qu'il prouve |
| --- | --- | --- |
| `HotPoint.T04c.Tables` | ✅ | les 4 CSV et leurs tables livrées ; chaque chemin d'`Indices_Assets.csv` se charge ; aucun maillage ni matière du pack oublié ; familles du code, armes, dessins |
| `HotPoint.T04c.Scene` | ✅ | tas (6 tirs = 1 tas ; 8 m = un autre ; plein à 40 = un de plus), douilles de la police en décor ; tricheurs refusés (de loin, mauvais camp) ; relevé n°1 et n°2, rapport (tireur recherché nommé, 7 douilles, 9 mm), une ligne par tireur et par scène, carnets du policier et du bandit, preuves rangées par joueur ; fuite à moins de 10° ; ramassage ; chute (rien avant la police, craie quand la personne part) ; ruban (poteaux, ruban, barrières, cônes, boussole, mallette) ; la police passe sous le ruban, un bandit le casse, la police l'apprend ; mort arrivé après le passage : attend ; scène non sécurisée : attend ; drap, « corps couvert », carnet, rapport MORT (auteur et rôle séparés), housse à 60 s, craie à 3 min ; tout part après 15 min ; plafonds ; remise à zéro ; dessins |
| `HotPoint.T04c.Charge` | ✅ | 14 tireurs × 10 tirs/s × 60 s : 96 tas, 10 scènes ; serveur **0,05 ms** par image en moyenne (pire 0,24 ms) ; pire cas dessiné : 96 tas relevés + 24 rubans = 4 127 composants, posés en 223 ms |
| `HotPoint.T04c.Reseau` (hôte + 1 invité, 50 ms, 1 % de pertes) | ✅ en 20 s | le client voit les 3 douilles ; **client tricheur** : sa demande « E » envoyée de 12 m est refusée, ses appels locaux aussi ; le bandit ramasse avec la **vraie touche E** (1 s chronométrée par le serveur) ; le policier relève avec la vraie touche E (2 s) ; plaquette et craie chez le client ; carnet de la police jamais chez le bandit ; ruban sur les poteaux du serveur, travée cassée vue ; **arrivée à portée** (tas à 250 m non envoyé, reçu dans son état en s'approchant) ; charge de 14 tireurs (71 tas, tous reçus) ; remise à zéro |
| `HotPoint.T04c.ReseauDedie` (serveur dédié + 2 clients) | ✅ en 19 s | la même chose ; rien de dessiné sur le serveur dédié |
| `HotPoint.T04.*`, `HotPoint.T05b.*` | ✅ | non-régression (chaleur, pistolet, rembobinage, réseau) avec la scène de crime branchée |
| `HotPoint.T04c.Photos` (avec écran) | ✅ | 8 photos (`Saved/Claude/T04c/photos/` : douilles au sol, relevées et craie, ruban et silhouette, mort sous drap, housse, dessins à la craie, carnet, pire cas) ; **pire cas** (96 tas relevés, 24 rubans devant la caméra) : 8,40 → 8,75 ms par image (**+0,35 ms**) |

**Preuve en image** : `Saved/Claude/T04c/photos/03_scene_ruban_silhouette.png` (ruban sur poteaux, barrière, cônes, boussole, mallette, silhouette et lettre, douilles relevées, mort sous drap et housse vide), `02_douilles_relevees_craie.png` (ronds et numéro à la craie, empreintes de fuite et flèche, plaquette, étiquettes, sachet). Les anciennes captures de la première version (vue de l'éditeur par erreur) ont été remplacées.

**Relecture indépendante (étape 11)** : un agent neuf a relu fiche, code et essais (25 points). Tous traités : tables livrées fabriquées ; traitement élément par élément au passage de la police, humains compris, scène sécurisée ; plus de zone donnée par T04c (règle 8 de T04b) ; liens notés comme demandes datées ; rapport auteur/victime séparés ; vrai chemin de la touche E et vrai tricheur ; pire cas mesuré ; copies contre la réentrance ; preuves rangées par joueur ; une ligne par tireur et par scène ; ruban franchi signalé ; tas plein et durée après le dernier tir ; présence d'affilée ; sons par S7 ; fuite depuis la place du tir ; composants transitoires ; poteaux envoyés par le serveur ; pistolet lourd au lieu du revolver ; plafond qui épargne un corps couvert ; carnets rangés à la déconnexion.

**Ce qui reste, et à qui** (aucun « plus tard » caché) :
- ❓ **Essai du créateur** (étape 10, ci-dessus) : note sur 20. À regarder en particulier : le corps sous drap paraît sombre sur la photo 03 ; l'orientation des empreintes à la craie (`craie_rotation_deg`).
- ❓ Demandes du 11/11 : piste (s'abonner au rapport), S5 (preuves dans la prime ; la mort est déjà branchée par S5), pnj-civils (mort d'un PNJ, contourner les rubans), S3 (la circulation contourne les rubans), S7 (trois lignes de sons), carte-tm3 (poser les dessins), documents (`GAME_DESIGN.md` §5).
