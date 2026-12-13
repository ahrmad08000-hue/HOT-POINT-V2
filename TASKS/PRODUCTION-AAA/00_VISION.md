# POINT CHAUD — La vision (une page)

> Session « Production » (Claude Opus 5.5), 15/11/2026. Ce dossier **propose** ; les règles restent celles que le QG écrit dans `GAME_DESIGN.md`. Chiffres communs à toutes les fiches : `_SOCLE-COMMUN.md`.

## Le jeu en dix lignes

1. Un **jeu de tir à extraction, police contre voleurs** : 7 voleurs contre 7 policiers, parties de **40 minutes plus 5**, serveur dédié, carte neuve à chaque partie.
2. Une **ville française stylisée, basse et dorée** de 1,5 km² (les 8 images du créateur), où **chaque bâtiment s'ouvre** : on y vole, on s'y cache, on y fuit.
3. Le voleur **prépare son coup au salon** (équipement, voiture), **cambriole** des lieux protégés par des **sécurités et des pièges**, et ne garde que ce qu'il **extrait**.
4. Chaque délit laisse **une trace chaude** : la police suit la piste, jamais le voleur par magie. **« Le point chaud, c'est toi. »**
5. Le policier gagne à **arrêter**, pas à tuer : prime à l'arrestation, malus de 5 % par voleur mort.
6. Touché, on tombe **à terre** (2 min 30) ; un allié relève, un policier **menotte** (8 s), un voleur **délivre** (90 s pour venir). La délivrance est la grande scène du jeu.
7. **4 vies** par joueur. Une mort ou une arrestation en coûte une. Éliminé : spectateur de son camp ou nouvelle partie tout de suite.
8. L'horloge serre la ville : **SWAT à 20:00, armée à 30:00, bouclage à 44:00**, jamais plus de 7 forces de l'ordre à la fois ; la ville ne se refroidit jamais.
9. On passe sans arrêt **du pied à la voiture** : conduite arcade (20/20), tir précis dans le viseur (pistolet 19,5/20).
10. Un **compteur unique** décide du camp gagnant : dollars extraits contre dollars saisis + 500 $ par arrestation.

## Les cinq piliers

| Pilier | Ce qu'il veut dire | Ce qui le mesure |
| --- | --- | --- |
| **Arrêter contre s'échapper** | chaque règle met un voleur face à une arrestation possible | une partie sans arrestation tentée est un défaut |
| **Le butin est un risque** | rien n'est gagné avant l'extraction | « ce que tu risques » affiché avant de partir |
| **La ville répond** | sécurités, témoins, chaleur, vagues | chaque délit a une conséquence lisible |
| **Le pied et la voiture** | les deux aussi agréables | note ≥ 18/20 pour chacun |
| **Lisible et juste** | on comprend sans manuel ; le serveur décide | première partie comprise sans aide |

## La barre « triple A », en critères mesurables

| # | Critère | Seuil | Comment on le prouve |
| --- | --- | --- | --- |
| 1 | Sensation, par système (conduite, tir, déplacement, menus, interface, son) | note du créateur **≥ 18/20** | son essai dans `Tools\Jouer.bat` |
| 2 | Fluidité | **≥ 60 images/s au pire 1 %** à 14 joueurs, ville pleine, PC du créateur | relevé `CsvProfile` sur une partie de 10 min |
| 3 | Serveur | **30 mises à jour/s stables** à 14 joueurs + 7 IA ; < 64 ko/s par client | serveur dédié + 14 clients simulés |
| 4 | Finition | **aucun élément provisoire visible** (cube gris, texte anglais, écran vide, son manquant) | tour de capture de chaque écran et chaque lieu |
| 5 | Retour de chaque action | **image et son en moins de 100 ms** (tir, coup reçu, menottes, achat, alarme) | liste des actions cochée dans `07_interface-son-sensation.md` |
| 6 | Compréhension | un nouveau joueur fait sa **première partie sans explication extérieure** | essai par une personne qui n'a jamais joué |
| 7 | Justesse | **zéro décision de jeu prise par le client** (dégâts, argent, butin, vies, chaleur) | essais réseau avec client tricheur simulé |
| 8 | Stabilité | **aucun plantage ni blocage** sur 10 parties complètes de suite | journal des parties de test |
| 9 | Équilibre | victoires entre **40 et 60 %** par camp sur 20 parties | compteur de fin de partie |
| 10 | Attente | **aucun joueur plus de 4 min 30 s sans jouer** (à terre + menottes + menotté + écran de retour), éliminé compris | relevé des états par joueur |

## La méthode des trois questions (créateur, 15/11)

Pour **chaque** règle proposée dans ce dossier, on écrit les réponses à :
1. **Abus** : que fait un joueur malin pour en abuser ?
2. **Vécu du perdant** : que vit le joueur éliminé, arrêté ou perdant ?
3. **Identité** : est-ce que ça sert « arrêter contre s'échapper », « le point chaud, c'est toi » ?

Une règle qui échoue à une question est corrigée **avant** d'être proposée au QG. Les choix sont tranchés d'après de vrais jeux appréciés (*GTA Online*, *Payday 2*, *Warzone*, *ARC Raiders*, *The Finals*, *Hunt: Showdown*, *The Division*, *Tarkov*), avec la raison et le jeu écrits.

## Comment on construit

Un seul Unreal à la fois, **une chose finie à la fois**, la note du créateur comme juge (`PROCEDURE.md` §6). Ordre : `90_ORDRE-DE-CONSTRUCTION.md`. Questions au créateur : `91_QUESTIONS-CREATEUR.md`. Textes pour le QG : `92_POUR-LE-QG.md`.
