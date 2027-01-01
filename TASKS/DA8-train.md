# DA8 — Le train qui fait le tour de la ville (plan, à valider avant de construire)

**Demande du créateur (31/12) :** « place la gare à sa place, dans les bâtiments qui ne servent à rien enlève-les et crée une gare spécialement conçue pour ça ; les rails font le tour de la map, pourquoi pas il passe sous un tunnel où les joueurs ne peuvent pas aller ? créer un plan solide avant ; les rails peuvent même être construits en l'air ; trouve la meilleure façon en comparant avec les jeux célèbres. »

**État : plan E approuvé (« oui, le plan E », 31/12) et construit pour les étapes 1 et 2 (voir « Construction » en bas). On ne monte pas encore à bord.** Skill appliqué : `ue-networking` (le serveur décide ; on réplique un état, pas des messages ; essai serveur dédié avec faux retard `net.PktLag 120`).

## Ce que font les jeux

- **GTA San Andreas et GTA V** : une voie en boucle, un train qui roule sans le joueur.
- **GTA IV** : métro en hauteur en boucle, gares avec escaliers ([Algonquin Inner Line](https://gta.fandom.com/wiki/Algonquin_Inner_Line), [Schottler Station](https://gta.fandom.com/wiki/Schottler_Station)).
- **Watch Dogs** : monter dans le métro aérien sert à semer la police ([L Train](https://watchdogs.fandom.com/wiki/L_Train), [page Ubisoft](https://www.ubisoft.com/en-us/game/watch-dogs/watch-dogs)).
- **Fortnite, chapitre 5 saison 1** : un train fait le tour de l'île sans s'arrêter, on monte à tout moment, coffre à prendre à bord ([Dexerto](https://dexerto.com/fortnite/fortnite-chapter-5-season-1-train-explained-how-to-heist-locations-more-2414315), [GameSpot](https://gamespot.com/articles/fortnite-map-changes-in-chapter-5-season-1-trains-bosses-and-more/1100-6519643/)).
- **ROB RUN** : aucune voie ferrée trouvée dans les sources lues.

Ce qui marche : une boucle qu'on voit, peu de gares, du butin à bord, et une fuite que l'adversaire peut contrer. Jamais un refuge intouchable.

## Quatre tracés mesurés sur la carte (croquis `Saved/Claude/DA8/train_quatre_traces.jpg`)

| Tracé | Long. | Immeubles ôtés | Lieux utiles touchés | Note |
|---|---|---|---|---|
| A : tout au sol, autour | 4,8 km | 0 | la cathédrale ; coupe plage et mer | 11/20 |
| B : métro en l'air sur les boulevards | 3,4 km | 26 | 12 échoppes des Halles ; 31 rues enjambées, virages de 33 m | 10/20 |
| **C : tour complet, gare gardée, tunnel au nord** | **4,9 km** | **10** | **aucun** | **17/20** |
| D : tour par le bord, gare déplacée à l'est | 4,9 km | 0 | aucun ; gare loin de la ville | 14/20 |

« En l'air au-dessus des immeubles » (idée du créateur) : jugé à part, 8/20 : ils montent à 16 m (jusqu'à 48 m), il faudrait une voie à 25-50 m, gares à huit étages d'escaliers, ciel barré. **En l'air oui, mais à 6-9 m**, au bord de mer et dans le quartier de la gare.

## Ajout du 31/12 au soir : un pont qui traverse la ville (plan E)

Demande du créateur : « ça serait bien qu'il y ait un pont qui passe par-dessus la map avec le train aussi, peut-être mettre 2 trains ? »

**Verdict : bonne idée**, à condition de le poser au-dessus des grandes avenues, à 9 m, et non par-dessus les toits (écarté plus haut). Deux tracés mesurés sur la carte, aucun n'enlève d'immeuble ni ne touche un lieu utile :

| Pont | Long. | Virage le plus serré | Ce qu'il apporte | Note |
|---|---|---|---|---|
| **E : du bord ouest à la gare centrale** (avenue du Centre Nord, île, chemin de la Gare) | 1,38 km | 80 m | les deux lignes se rejoignent à la gare ; grand pont sur le fleuve et l'île | **16/20, conseillé** |
| F : d'un bord à l'autre (rue du Pont Sud, avenue de l'Arc) | 1,61 km | 97 m | traverse toute la ville ; mais cache l'Arc au bout de son avenue (voie à 9 m du monument) et ne passe pas à la gare | 13/20 |

Croquis : `Saved/Claude/DA8/trace_E.jpg` et `trace_F.jpg`.

- **Le pont** : voie unique en hauteur (9 m) sur portiques dont les pieds sont sur les trottoirs (ces avenues n'ont pas de terre-plein : aucun pilier sur la chaussée) ; au-dessus du fleuve, un grand ouvrage à arches, repère de la ville. Quelques arbres au pied des piliers seront à déplacer (pas encore comptés).
- **Trains : trois, pas deux.** Deux sur la boucle (un tour de 7 min avec trois arrêts, donc un passage toutes les 3 min 30) et une navette aller-retour sur le pont (un départ de chaque bout toutes les 4 min 20 environ). Avec deux trains en tout, on attendrait 7 minutes sur la boucle : trop pour une partie de 40 minutes.
- **Arrêts** : gare centrale (correspondance), halte du port, halte ouest (nouvelle, correspondance).

| Règle | Un joueur malin en abuse | Ce que vit le perdant | Identité |
|---|---|---|---|
| On ne marche pas sur la voie ni sur le pont : on n'y est que dans le train ou sur un quai | s'en faire un perchoir de tir imprenable → pas d'échelle, garde-corps, voie inaccessible | personne n'est tiré d'en haut sans pouvoir répondre : le quai a ses escaliers | un moyen de fuite, pas une forteresse |
| Deux correspondances (gare, halte ouest) | changer de train pour semer → la police voit les deux trains et choisit la correspondance | le policier semé peut couper à pied : le pont suit les avenues | jeu de piste |

## Le plan conseillé avant le pont (C, toujours la base)

- **Voie** : 3,2 km en hauteur (plage, embouchure, quartier de la gare : aucun passage à niveau), 0,55 km au sol le long du bord est (clôturé), 1,1 km en tunnel au nord, derrière les murs de la zone de jeu.
- **Tunnel** : deux bouches seulement, rien n'est construit dedans ; le train disparaît et revient (environ 80 s).
- **Gare centrale** : le bâtiment refait en DA6 reste (hall et façade) ; derrière, des quais en hauteur sous une grande verrière, escaliers depuis le hall. C'est la gare « conçue pour ça ».
- **Halte du port** : un quai à côté de l'entrepôt (l'entrepôt est refait avec son quai de chargement tourné vers la voie).
- **Démolition** : 10 immeubles de décor du Faubourg de la Gare, sous le couloir de la voie. Aucun lieu utile.
- **Trains** : 2 trains d'une motrice et 4 voitures, 50 km/h, arrêt de 25 s ; un passage toutes les 3 min 20 environ par gare.
- **Points de passage** (x nord : y est, en mètres) :
  - en hauteur : 30:-662 -40:-690 -120:-708 -230:-712 -340:-705 -440:-665 -520:-585 -600:-480 -665:-350 -700:-220 -712:-80 -715:20 -722:150 -735:300 -732:450 -735:600 -755:690 -800:750 -830:840 -800:925 -720:962
  - au sol : -720:962 -620:962 -500:960 -350:962 -250:958 -170:945
  - en hauteur : -170:945 -85:918 -30:852 -6:765 2:650 12:590 21:530 32:470 52:418 90:368 150:328 230:306 312:300
  - tunnel : 312:300 345:260 350:100 348:-150 345:-320 300:-430 200:-520 100:-610 30:-662

## Règles de jeu (décidées, à essayer)

| Règle | Un joueur malin en abuse | Ce que vit le perdant | Identité |
|---|---|---|---|
| On monte seulement aux gares, train à l'arrêt | s'y cacher sans fin → la police voit la position du train tant qu'un suspect est à bord, la recherche ne baisse pas | le policier semé connaît la prochaine gare et l'heure : il y va | course et anticipation |
| La police monte aussi et arrête à bord | attendre à chaque gare → le voleur choisit sa gare, il y en a deux et le tunnel entre | le voleur arrêté avait vu le policier sur le quai | face-à-face |
| Au bord est, un heurt met à terre (décidé par le serveur) | pousser un adversaire → voie clôturée, train annoncé par un klaxon | rare et lisible | ville vivante |
| (étape 3) Wagon d'argent, une fois par partie, ouvrable à la halte du port | camper la halte → alerte police dès son annonce | la police garde les sorties du port | le braquage du train |

## Technique

- Le tracé est une courbe dans un tableau ; la place du train se calcule à partir de l'heure du serveur (`AGameStateBase::GetServerWorldTimeSeconds`, `Engine/Source/Runtime/Engine/Classes/GameFramework/GameStateBase.h:73`), pareil sur chaque machine. Seuls le départ et les arrêts sont répliqués.
- **Risque connu** : un joueur debout sur un plancher qui roule tremble en multijoueur ([forum Epic](https://forums.unrealengine.com/t/multiplayer-player-movement-jittery-on-moving-platforms/477855)). Passagers **assis et attachés** d'abord ; marcher à bord seulement si l'essai à deux avec faux retard est propre.
- Viaduc en modules répétés ; contrôle automatique : aucun pilier sur une chaussée.
- Images par seconde mesurées avant et après.

## Étapes

1. La boucle : voie, viaduc, bouches du tunnel, quais et verrière, deux trains qui roulent (on ne monte pas encore). Preuves : même place du train chez le serveur et deux clients, aucune rue bouchée, photos, images par seconde.
2. Le pont, sa halte et sa navette, mêmes preuves.
3. Monter aux gares (assis), police comprise.
4. Wagon d'argent.

**Le train lui-même** (à créer, sauf s'il en fournit un) : modélisé dans Blender au style du jeu 16/20 ; un pack de sa bibliothèque Fab 15/20 ; objet généré 9/20. Sons : klaxon et roulement, sans voix.

## Vérifié / pas vérifié

- Vérifié par calcul sur les tables de la carte : longueurs, immeubles et lieux dans un couloir de 12 m, rues croisées, relief. La gare actuelle ne mord sur aucune rue (façade au nord, 9 m jusqu'à la chaussée).
- Pas encore : virages les plus serrés (44 m, viser 60 m à la construction), raccord au relief des bouches du tunnel, vue depuis le sol.

## Construction (31/12, étapes 1 et 2)

**Méthode.** Un seul calcul du tracé (`Tools/ville_neuve/voie_train.py` → `Data/VilleNeuve/Train_*.csv`) ; tout le reste le lit : modèles Blender (`blender/train_voie.py`, `blender/train.py`), pose dans la ville (`poser_train.py`, relançable, `TRAIN_ESSAI=1` pour compter sans rien changer), code (`Source/HotPoint/Train/`), photos (`photos_train.py`).

**Ordre pour refaire** : `voie_train.py` → `train_voie.py --fbx` → `train.py --fbx` (même dossier `Saved/Claude/TM3/blender/train`) → `poser_train.py` (verrous LFS d'abord) → `navigation.py` → essais `HotPoint.DA8`.

**Skills appliqués** : `ue-networking` (on ne réplique aucune position : chaque machine calcule la place du train depuis l'heure du serveur, `HotPointTrain.cpp`) ; `ue-assets` (Nanite pour le décor opaque, pas pour le verre ni les voitures ; collision par une coque à part, non Nanite, `poser_train.py`).

**Décisions prises en construisant** :
- Le côté ouest de la boucle est rentré de 18 m : la halte ouest tombait 6 m derrière le mur invisible de la zone, personne n'aurait pu l'atteindre. Toute la boucle est dans la zone, sauf le tunnel.
- L'escalier du quai du pont à la halte ouest descend plus près de la correspondance : une rue passait à son pied.
- Une rue en biais sous le pont est enjambée d'un trait (appuis à moins de 27 m de part et d'autre).
- 60 km/h sur la boucle, 55 sur le pont, arrêt de 25 s.
- Les quais sont droits : un côté de la courbe qui porte un quai reste une droite (`voie_train.py`, contrôle « QUAI TORDU »). Au bout du quai du pont à la halte ouest, le bord est 15 cm en retrait (la voiture y coupe la courbe).
- Au port, la voie passe à côté des pieds de la grue (2,4 m de l'axe au plus près).
- Le noir du tunnel est à 10 m de la bouche : au-delà, à l'ouest, la colline monte dans la galerie, et on ne la voit pas.

**Pièges rencontrés** :
- Réimporté par-dessus lui-même, le modèle de la Gare centrale perd sa forme (l'éditeur tourne en rond ou la gare disparaît) : `poser_train.py` efface chaque maillage avant de le refaire.
- Les murs cuits des immeubles débordent des rectangles des tableaux : la démolition prend chaque morceau à 3,5 m au plus d'un immeuble ôté et plus près de lui que d'un voisin gardé.

**Essais automatiques** (`HotPoint.DA8`) : `Horaire` (arrêts exacts, pas de saut, les deux trains jamais à moins de 200 m), `Reseau` (hôte et invité, 60 ms par sens et 1 % de pertes : même place), `Gabarit` (une voiture parcourt les deux lignes : rien ne dépasse).

**Vérifié (31/12 au soir)** : `HotPoint.DA8` 3 sur 3 (écart hôte / invité : 0,23 m en moyenne, 0,80 m au pire) ; 85 essais de la ville verts ; la police IA va à pied d'un point d'apparition aux quatre quais (95 à 161 m) ; neuf vues regardées (`Saved/Claude/DA8/planche_train.jpg`, `photos_train.py`).

**Points d'apparition (trouvé et corrigé le 31/12 au soir)** : le jeu cherche le sol d'un point depuis 40 m de haut ; le viaduc cachait la rue, et 17 points de réapparition des voleurs le long du pont étaient refusés depuis la première pose. `HotPointPointsApparition.cpp` ignore maintenant le train pour le sol (pas pour la place debout : un pilier gêne). `HotPoint.DA8.Reseau` le vérifie. **Tout outil qui cherche le sol depuis le ciel doit ignorer `/Game/VilleNeuve/Train/`.**

**Images par seconde** (même vue sur la gare, 3440 × 1440) : 74 avec le train, 74 sans (pire 1 % : 53 et 51). Pas de coût mesurable.

**Pas vérifié** : en vraie partie, sur deux PC ; dans la version empaquetée ; jamais jugé par le créateur.

**Enregistré le 01/01 à 17 h** : resté non enregistré depuis le 31/12 ; `HotPoint.DA8` rejoués avant l'enregistrement, 3 sur 3 (`Saved/Claude/DA8/avant_commit`). Les 85 essais de la ville et les photos n'ont pas été refaits.

**Reste à faire** : monter aux gares, police comprise (étape 3) ; wagon d'argent (étape 4) ; sons (klaxon, roulement) ; un heurt qui met à terre au bord est (aujourd'hui des murs invisibles empêchent d'aller sur la voie).

