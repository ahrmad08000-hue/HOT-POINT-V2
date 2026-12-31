# DA8 — Le train qui fait le tour de la ville (plan, à valider avant de construire)

**Demande du créateur (31/12) :** « place la gare à sa place, dans les bâtiments qui ne servent à rien enlève-les et crée une gare spécialement conçue pour ça ; les rails font le tour de la map, pourquoi pas il passe sous un tunnel où les joueurs ne peuvent pas aller ? créer un plan solide avant ; les rails peuvent même être construits en l'air ; trouve la meilleure façon en comparant avec les jeux célèbres. »

**État : plan écrit, rien construit.** Skill appliqué : `ue-networking` (le serveur décide ; on réplique un état, pas des messages ; essai serveur dédié avec faux retard `net.PktLag 120`).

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

## Le plan conseillé (C)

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

1. Voie, viaduc, bouches du tunnel, quais et verrière, trains qui roulent (on ne monte pas encore). Preuves : même place du train chez le serveur et deux clients, aucune rue bouchée, photos, images par seconde.
2. Monter aux gares (assis), police comprise.
3. Wagon d'argent.

**Le train lui-même** (à créer, sauf s'il en fournit un) : modélisé dans Blender au style du jeu 16/20 ; un pack de sa bibliothèque Fab 15/20 ; objet généré 9/20. Sons : klaxon et roulement, sans voix.

## Vérifié / pas vérifié

- Vérifié par calcul sur les tables de la carte : longueurs, immeubles et lieux dans un couloir de 12 m, rues croisées, relief. La gare actuelle ne mord sur aucune rue (façade au nord, 9 m jusqu'à la chaussée).
- Pas encore : virages les plus serrés (44 m, viser 60 m à la construction), raccord au relief des bouches du tunnel, vue depuis le sol.
