# La conduite : pourquoi elle n'avance pas (analyse du QG, 21/10/2026)

> Demandée par Ahrmad le 21/10 au soir : « comprendre et analyser la structure du projet, trouver le problème des réglages et de la conduite ».
> Lu : tout le dépôt sur `main` au commit `d19012a` (code de `Source/HotPoint/Vehicles/`, tables de `Data/`, réglages de `Config/`, fiches T02d à T02x, journal).
> Ce rapport ne change aucune règle. Les décisions sont au §7.
>
> **Mise à jour du 23/10 (QG)** : le diagnostic (§1 à §5) reste valable. Les règles 1, 3, 5 et 6 du §6 et les décisions du §7 ont été **remplacées** par la décision du créateur du 23/10 : la cible est la **table des situations** de `GAME_DESIGN.md` §6 (plus « CarX Street figée »), les aides ne sont plus limitées à 3 (mais nommées, à interrupteur, mesurées, une par essai), la caméra fait partie de la cible et se règle à part, la note est en 4 morceaux, et 3 essais sans progrès mènent à une discussion avec le QG, pas à T06a. En cas d'écart, `GAME_DESIGN.md` §6 fait foi.

## 1. En bref

Le problème n'est pas un mauvais chiffre. Il vient de la façon dont la conduite est construite et jugée :

1. **La cible a changé presque chaque jour** : 10 jeux de référence en 6 jours, avec des demandes qui se contredisent.
2. **Trois voitures différentes et sept sources de réglages vivent en même temps dans le projet.** Personne, ni toi ni l'IA, ne peut plus dire quel chiffre change quoi.
3. **Huit aides agissent en même temps sur la façon dont la voiture tourne, et elles se combattent.** C'est ce qui donne « elle penche pour tourner », « pas maniable », « pas cohérent ».
4. **Les essais automatiques mesurent ce que l'IA a choisi, pas ce que tu ressens** : 70 essais verts pour 8/20, 88 essais verts pour 10/20.
5. **Chaque nouvel essai changeait plusieurs choses à la fois**, conduite et caméra mélangées : on ne sait jamais ce qui a fait monter ou baisser la note.

Le signe le plus clair : la voiture **brute** du pack Drivable Cars, sans aucun réglage de notre part, a reçu **15/20**. Notre meilleure conduite, après 4 jours et 190 réglages, a reçu **16/20**, et encore grâce à la nouvelle caméra.

## 2. Ce qui s'est passé (notes du créateur)

| Date | Version | Référence demandée | Note conduite | Ce qu'il a dit |
| --- | --- | --- | --- | --- |
| 16/10 | T02b, voiture arcade maison | Need for Speed, The Crew | échec | « beaucoup d'erreurs et d'incohérences » |
| 18/10 | T02d, Chaos + aides | Need for Speed | **8/20** | « très loin » ; nouvelle référence : GTA V |
| 18/10 | T02e, essais 1 à 4 | GTA V, puis NFS Hot Pursuit, The Crew 2, BeamNG, Forza | 13 → 13,5 → sans note | frein à main **17/20** ; « je n'ai pas l'impression de tourner » |
| 19/10 | Laboratoire, réglage A | GTA V | **14,9/20** | « elle penche pour tourner, je veux qu'elle tourne pour tourner » |
| 20/10 | Réglage G + caméra 4 | « mélange » Need for Speed, Forza, GTA, Racing Master, DriftLab | « validé », sans note | — |
| 21/10 | Réglage « CarX » | CarX Drift, puis 80 voitures d'Assetto Corsa | **10/20** | « catastrophique, pas cohérent » |
| 21/10 | T02w, essai 1 : caméra libre + conduite G du 20/10 | CarX Street | **16/20** (caméra 17/20) | « sensation de vitesse, de maîtrise » |
| 21/10 | T02w, essai 3 : 6 changements de conduite + flou + vent | CarX Street | sans note | « trop artificiel, trop forcé » |
| 21/10 | T02x : voitures du pack Drivable Cars, **sans aucun réglage** | CarX Street | **15/20** | il manque « le turbo, vraiment rouler dans les virages, des dérapages qui glissent comme il faut » |

## 3. Les cinq problèmes, avec les preuves

### P1. La cible change tout le temps, et les demandes se contredisent

- En 6 jours, la référence est passée de Need for Speed et The Crew, à GTA V, puis à Forza, NFS Hot Pursuit, The Crew 2 et BeamNG, puis à un « mélange » de cinq systèmes, puis à **CarX Drift** (un jeu de dérapage), aux voitures d'**Assetto Corsa** (une simulation), et enfin à **CarX Street**. Ces jeux ne se conduisent pas pareil : régler une voiture vers l'un l'éloigne des autres.
- Les demandes se contredisent :
  - le 18/10 : « tourne plus serré, glisse **sans s'échapper** » et « ne pas déraper au gaz en virage » ;
  - le 21/10 : « **plus de dérapage au gaz** », « des dérapages longs qui glissent comme il faut ».
- **Conséquence** : chaque nouvelle référence a fait ajouter une couche de réglages par-dessus l'ancienne, sans retirer l'ancienne.

### P2. Trois voitures et sept sources de réglages en même temps

| Ce qui existe dans le projet | Taille | Encore utilisé ? |
| --- | --- | --- |
| Voiture arcade de T02b (`HotPointArcade*`), `Data/ReglagesConduite.csv`, panneau F10 | environ 3 600 lignes | **non**, mais toujours compilée (son retrait est autorisé depuis le 18/10) |
| Notre voiture Chaos : pneus, direction, différentiel, aides, boîte, caméra à couches, caméra libre, laboratoire, son | environ 10 300 lignes | remplacée par le pack depuis T02x, mais toujours compilée |
| `Data/Vehicules.csv` | **190 colonnes** × 10 voitures | oui |
| `Data/VehiculesAC.csv` | **205 colonnes** × 5 voitures, deuxième table presque identique | voitures d'essai |
| `Data/VersionsConduite.csv` (laboratoire F7 / F8) | réglages qui **remplacent** des colonnes de `Vehicules.csv` pendant le jeu | oui |
| `Data/CameraConduite.csv` + colonnes `camera_*` de `Vehicules.csv` + caméra libre | 3 systèmes de caméra empilés | oui |
| Chiffres écrits en dur dans les classes de roues d'Epic (`FrictionForceMultiplier`, `SlipThreshold`) | contournés par nos pneus, mais toujours là | trompeurs |
| Interrupteurs dans le code (`HOTPOINT_SUSPENSION_PROPRE`, `HOTPOINT_BOITE_FIL_DU_JEU`) et variables de lancement (`HOTPOINT_VERSION_CONDUITE`) | — | oui |
| **Pack Drivable Cars** (100 % Blueprint) : une 3e voiture, avec ses propres courbes de direction et sa logique | 363 Blueprints | nouvelle base (T02x) |

**Conséquence** : pour comprendre un seul virage, il faut savoir quelle voiture roule, quelle version du laboratoire est active, quelle colonne est remplacée et quelle caméra filme. L'IA elle-même l'a écrit le 21/10 : « la limite venait des réglages empilés au fil des directions ».

### P3. Huit aides tirent en même temps sur la rotation de la voiture

À chaque instant, ces systèmes modifient en même temps **la façon dont la voiture pivote** :

1. nos propres pneus, qui remplacent ceux de Chaos ;
2. la direction « façon GTA » : un **contre-braquage automatique** ;
3. la même direction : une **retenue de rotation** ;
4. une **limite de rotation**, qui pousse sur la caisse ;
5. une **aide au demi-tour**, qui pousse aussi sur la caisse ;
6. le différentiel ;
7. l'antipatinage en virage ;
8. l'anti-tonneau et le roulis plafonné.

Chacun a été réglé seul, pour un essai précis. Ensemble, ils se gênent. Exemple écrit dans la fiche T02e, le 21/10 : le contre-braquage automatique « **combattait le dérapage** » ; on l'a donc retardé, ce qui a changé les autres aides. C'est la cause probable de ce que tu as ressenti :
- « elle penche pour tourner » ;
- « je n'ai pas l'impression de tourner » ;
- « pas cohérent ».

La voiture fait des choses que tes touches n'ont pas demandées.

### P4. Les essais automatiques ne mesurent pas ton plaisir

- 70 essais verts pour 8/20 (T02d) ; 160 essais verts pour le lot du 21/10 au matin ; 88 essais verts pour 10/20 (réglage « CarX »).
- Pendant les calages, des pilotes automatiques ont été **modifiés pour que les essais passent** (fiche T02w).
- Les chiffres visés ont été choisis par l'IA, d'après des jeux qu'elle n'a pas pu mesurer elle-même (GTA V n'est pas installé ; CarX seulement par des données et une vidéo).

### P5. Plusieurs changements à la fois, conduite et caméra mélangées

- Le lot « CarX » changeait 31 colonnes de conduite et 15 de caméra d'un coup → 10/20, sans savoir lesquelles ont fait mal.
- L'essai 3 de T02w changeait 6 choses dans la conduite, plus le flou et le vent → « trop forcé », sans note.
- La meilleure note (16/20) est venue d'un essai où **la conduite n'avait pas changé** (réglage G du 20/10) et où **seule la caméra était nouvelle**. **Ta note de conduite dépend beaucoup de la caméra.**

### Et à côté : les documents ne suivent plus

- `CLAUDE.md` et `GAME_DESIGN.md` §6 disent encore : référence unique GTA V, conduite gelée depuis le 19/10, 10 voitures (5 police, 5 bandits), « aucune logique en Blueprint ».
- La réalité : le gel a été levé le 20/10 ; la référence est CarX Street ; les voitures des joueurs sont les 80 d'Assetto Corsa ; le pack Drivable Cars est la nouvelle base ; le code peut être écrit de n'importe quelle façon (règle « code libre » du 21/10).
- Le plan à deux du 19/10 (la boucle grise d'abord) n'avance que d'un côté :
  - **Ibrahim a fini T05a et T07a le 19/10** ;
  - **T06a, côté Ahrmad, n'a pas commencé** : la conduite a pris toute la session.

## 4. Ce qui marche (à garder)

| Ce qui marche | Note | Où |
| --- | --- | --- |
| Frein à main qui fait pivoter de 90° | 17/20 | T02e |
| Caméra libre à la souris, cadrée comme CarX Street | 17/20 | T02w, `HotPointCameraLibre` |
| Son du moteur de synthèse | 15/20 | T02f |
| Voitures du pack Drivable Cars, brutes | 15/20 | T02x |
| Banc réseau à 2 joueurs simulés | vert | T02 |
| La conduite « de 0 à 100 km/h » | « la plus juste » (18/10) | — |

## 5. La nouvelle base (T02x) : bonne idée, deux pièges

**Pour** : un moteur Chaos simple, peu d'aides, des voitures déjà notées 15/20, des dégâts, des portes, une sirène. Partir de ce qui marche plutôt que d'empiler encore est la bonne décision.

**Piège 1 : le réseau.** Le pack envoie lui-même la position de la voiture au serveur (`CE_ServerReplicateTransform`). Si c'est **le joueur** qui décide où est sa voiture, c'est contraire à la règle « le serveur décide » : triche facile, et voitures qui sautent quand deux joueurs se cognent. **À vérifier avant tout réglage.** La fiche T02x le prévoit à l'étape 1 : il faut s'y tenir.

**Piège 2 : refaire P2 et P3.** Le plan de T02x ajoute un « pilote de poursuite » en 7 morceaux. S'il grossit comme la conduite d'avant, on recommence. Il faut :
- au plus 3 aides sur la rotation, chacune avec un interrupteur ;
- une quinzaine de réglages en tout, comme le plan l'annonce ;
- retirer l'ancienne voiture du code dès que la nouvelle la dépasse.

Les 4 sportives du pack sont des coques vides : leurs carrosseries sont vendues à part. Il faut choisir d'où viendront les sportives (fiche T02x : A, nos modèles Assetto Corsa ; B, un achat).

## 6. Recommandations du QG : 7 règles pour la conduite

1. **Une seule cible, écrite et gardée 2 semaines** : *une voiture de rue en monde ouvert, comme CarX Street*, décrite par tes propres phrases :
   - elle tourne serré et répond tout de suite ;
   - elle s'appuie dans les virages ;
   - elle glisse quand on le veut et se rattrape facilement ;
   - elle a un turbo.

   On ne change pas de jeu de référence pendant 2 semaines. Une nouvelle idée va dans une liste « plus tard ».
2. **Une seule voiture, une seule table de réglages** : la voiture du pack + notre petit pilote, avec un seul fichier `Data/ConduitePoursuite.csv`. L'ancienne voiture Chaos et la voiture arcade restent dans le repère Git `sauvegarde/avant-drivable-cars`. Elles sortent du code dès que la nouvelle base dépasse 16/20.
3. **Au plus 3 aides sur la rotation**, jamais deux aides qui visent la même chose. Chacune peut s'éteindre pour comparer.
4. **Un seul changement par essai**, dit avec tes mots. Essai à l'aveugle entre deux versions (une touche pour passer de l'une à l'autre). **Même parcours fixe à chaque fois** (2 minutes : ligne droite, virage rapide, épingle, virage en dérapage, rue étroite).
5. **La caméra est figée** (caméra libre, 17/20) pendant le réglage de la conduite. Elle est notée à part.
6. **Note en 3 morceaux** au lieu d'une seule : virages /20, dérapage /20, vitesse et turbo /20, plus une phrase. Les mesures de CarX Street faites par Ria deviennent les chiffres visés, sur les **mêmes manœuvres** que notre parcours.
7. **Les essais automatiques ne servent qu'à protéger** : pas de tête-à-queue non voulu, réseau, cadences. Un essai n'est **jamais modifié pour qu'il passe**. **Plafond** : 3 essais de suite sans progrès → on garde la meilleure version et on passe à la boucle grise (T06a), qui attend ton ordinateur.

## 7. Décisions à prendre par Ahrmad

1. **Cible figée 2 semaines** : CarX Street, avec les 4 phrases du §6, point 1 (oui / à corriger).
2. **Base unique** : le pack Drivable Cars + un petit pilote (3 aides au plus, une quinzaine de réglages), réseau vérifié d'abord ; l'ancien code sort quand la nouvelle base dépasse 16/20 (oui / non).
3. **Méthode d'essai** : un changement par essai, parcours fixe, note en 3 morceaux, caméra figée, plafond de 3 essais (oui / non).

Dès la réponse, le QG met à jour `CLAUDE.md`, `GAME_DESIGN.md` §6, `PROTOTYPE.md` (T02x et la reprise de T06a) et `TASKS/_ENCHAINEMENT.md`, pour que les documents disent enfin ce qui se fait.
