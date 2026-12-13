# Argent sale, six emplacements, relais de dépôt, cachettes, mouvements, carte M (07/11)

> Le créateur a donné ses décisions le 07/11 et a demandé au QG de **les réimaginer** pour faire un jeu innovant et aimé de tous. Ce fichier garde les deux : ce qui est **décidé** (écrit dans `GAME_DESIGN.md` §3, §4, §6, §10) et la **version proposée par le QG**, à valider. Rien n'est codé. Les chiffres sont des hypothèses.

## 0. En une page : l'idée du créateur, puis la version du QG

| Sujet | Ce que le créateur a dit | La version du QG (à valider) |
| --- | --- | --- |
| Argent | des billets ; pas limité ; plus on en porte, plus il est sale | **Argent chaud et froid** : celui volé en forçant pèse 4 fois plus que celui volé sans alerte ; un **plancher de chaleur** monte avec l'argent porté |
| Sac | 6 emplacements au départ, améliorables ; les armes à part | les 6 emplacements portent **tout** (soins, outils, objets de valeur) ; **plus de poches** ; 12 emplacements au niveau 80 |
| Dépôt | des points de la carte où le butin va au QG si on n'est pas traqué | **12 relais, 3 ouverts à la fois, qui tournent** : la police ne peut pas en camper un seul ; elle peut en **sceller** un |
| Se cacher | arbres, buissons, conteneurs, grosses bennes | cachette **grillée** si un policier vous voit entrer ; la fouille **s'entend** (vous pouvez filer) ; les policiers IA ne regardent pas dans les arbres |
| Mouvements | accroupi, ramper, sauter, grimper | les **policiers IA ne grimpent ni ne rampent** : les toits et les passages bas sont la réponse du bandit à leur nombre ; un policier humain peut suivre |
| Carte M | la carte, avec des zones « bientôt » | la carte **sans pause** ; les zones « bientôt » sont des **chantiers visibles dans la ville**, avec un niveau d'ouverture : un objectif pour les niveaux 30 à 100 |
| Banque | niveau 20 | confirmé ; les autres lieux suivent (`Progression-niveaux-competences.md` §3) |

## 1. L'argent : des billets, sale, chaud ou froid

**Décidé** : l'argent du jeu, ce sont des **billets**. Unité écrite « $ » en attendant un nom de monnaie inventé (le mot « pièces » des vieux fichiers veut dire « argent »). Il n'a **pas de plafond** et ne prend **aucun emplacement**.

**Proposé** :

- **Chaud ou froid** : chaque liasse garde la marque du coup qui l'a donnée. **Chaud** = volé en forçant, ou avec une alerte. **Froid** = volé en crochetant sans aucune alerte.
- **Plancher de chaleur** (hypothèse) = *argent chaud porté ÷ 400* + *argent froid porté ÷ 1 600*, au plus 50.

| Ce qu'on porte | Plancher |
| --- | --- |
| 300 $ froids (supérette crochetée) | 0 |
| 3 000 $ chauds (banque) | 7 |
| 9 000 $ chauds (banque internationale) | 22 |
| 20 000 $ chauds | 50 (palier 2 au moins) |

- Le plancher est une chaleur que la barre « oubli » ne peut pas faire descendre en dessous. Il disparaît dès que l'argent est **déposé** (il reste chaud dans le coffre : blanchiment, `GAME_DESIGN.md` §16).
- Le sac **gonfle en 4 tailles** et se voit de loin : jusqu'à 500 $, 1 500 $, 4 000 $, plus.
- **Pourquoi c'est mieux qu'un plafond** : le joueur choisit d'être gourmand. Un plafond est un mur ; ici, c'est un pari. Il rend aussi le crochetage discret plus intéressant que le forçage (équilibre discret / bruyant déjà validé le 07/11).
- **Question** : le créateur a écrit « son choix augmente ». J'ai lu **« sa chaleur augmente »**. À confirmer.

## 2. Les six emplacements

**Décidé** : 6 emplacements au départ, améliorables ; les armes (2) ont leurs propres emplacements et ne comptent pas.

**Ne comptent pas** : les 2 armes, le gilet porté, la réserve de munitions (90 légères, 200 lourdes), l'argent, l'objet lourd tenu à deux mains.

**Un emplacement = une pile d'un même objet** :

| Objet | Pile |
| --- | --- |
| Pansement | 5 |
| Autoinjecteur | 3 |
| Plaque de rechange | 3 |
| Dose de relevage | 2 |
| Fumigène, leurre sonore | 2 |
| Trousse de soins, charge de démolition, brouilleur, pied-de-biche, crochets, jumelles, scanner | 1 |
| Objet de valeur (montre, téléphone, bijou, mallette) | 1 |

- **Départ** (bandit) : crochets niveau 1 et 2 pansements = 2 emplacements, 4 libres. **Police** : 3 pansements, puis ce qu'elle prend à l'armoire (herse, barrage, balise, lecteur de plaques…).
- **Plus de poches** : un petit objet volé à un civil va dans un emplacement. Le portefeuille d'un civil donne de l'argent (hors emplacements).
- **Améliorations** (les deux carrières) : 7 emplacements au niveau 10, 8 au 20, 9 au 30, 10 au 45, 11 au 60, **12 au 80**. La compétence Dos solide en ajoute 2 : **14 au plus**.
- **À terre** (pas arrêté) : on lâche **les billets et les objets de valeur** ; on garde outils et soins (pour que le relevage reste jouable). **Arrêté** : on perd tout sauf le kit (`GAME_DESIGN.md` §8).
- **Le choix qui rend le jeu intéressant** : la pharmacie donne des soins, la bijouterie des objets de valeur, et il n'y a que 6 cases. On décide **avant de partir** de ce qu'on laisse.

## 3. Le dépôt direct : les relais

**Décidé** : plusieurs points de la carte où le butin passe tout de suite au QG, si le bandit n'est pas traqué.

**Proposé : des relais qui tournent.** Un point fixe se campe : la police n'a qu'à l'attendre (même problème que les pharmacies). On fait donc **tourner** les points.

- **12 relais** dans la ville (hypothèse), cachés dans des éléments vivants de la carte : camionnette de livraison, casier de consigne, garage fermé, boîte de relais postal, atelier du port…
- **3 sont ouverts à la fois** ; chaque relais reste ouvert 10 min, puis un autre le remplace. Le bandit voit sur la carte M **les 3 relais ouverts, leur place exacte et le temps restant**, ainsi que le prochain qui ouvre dans 2 min.
- **La police ne voit que le quartier** (un grand cercle de 400 m) de chaque relais ouvert, et reçoit un appel radio à l'ouverture. Elle sait donc **où chercher**, pas **où attendre**.
- **La police peut en sceller un** : rester 15 s dessus (E maintenu) le ferme pour 5 min et un autre s'ouvre aussitôt. Elle ne peut pas fermer tout le réseau.
- **Pour déposer** : être **non traqué** (aucune piste active sur soi, aucun policier en vue), rester 10 s, être interrompu si un policier apparaît. Alors les billets et les objets passent au coffre de la Planque (chauds, sauvegardés en version 1). Le sac reste porté, vidé.
- **Différence avec la planque** : la planque est le QG (coffre, atelier, changement de tenue) et reste toujours ouverte ; le relais ne fait que **déposer**.
- **Prototype** : aucun (rien n'est sauvegardé). Version 1.
- **Pourquoi c'est mieux** : on ne rentre plus à la maison avec un sac trop chaud, on cherche le relais ouvert qui est près et on doit **d'abord semer la police**. Le dépôt devient un but de poursuite, pas une formalité.

## 4. Se cacher

**Décidé** : arbres, buissons, conteneurs, grosses bennes à ordures.

| Cachette | Places | Invisible pour | Ce qui la trahit |
| --- | --- | --- | --- |
| Buisson | 1 | tout le monde à plus de 4 m | un policier qui passe à moins de 4 m |
| Arbre (grimper) | 1 | les policiers IA ; les humains à plus de 12 m | un humain qui lève les yeux près de l'arbre ; une IA qui vous a vu grimper |
| Conteneur | 2 | tout le monde | la fouille |
| Grosse benne | 2 | tout le monde | la fouille |

- **Entrer** : E (1 s), seulement si la jauge de repérage est à zéro et qu'aucun policier à moins de 15 m ne regarde. S'il vous voit entrer, la cachette est **grillée** : la police vient la fouiller en premier.
- **Caché** : pas d'étiquette rouge ; la barre « oubli » se remplit **1,5 fois plus vite** (hypothèse). Au palier 4, rien ne change : la barre ne se remplit que dans une planque ou un point d'extraction (`GAME_DESIGN.md` §5).
- **La police fouille** : une fois la piste perdue, un policier IA va au dernier point connu, puis ouvre les cachettes à moins de 25 m, une par une (3 s chacune). La fouille d'un conteneur ou d'une benne **s'entend à 20 m** : le bandit caché peut sortir de l'autre côté. C'est la **réponse du joueur** à la fouille.
- **L'arbre est aussi un poste de guet** : un allié qui y grimpe voit loin et le dit au chat vocal.
- On peut se cacher **avec son sac** : l'oubli reste ralenti par le butin (×0,5, cumulé).

## 5. Accroupi, ramper, sauter, grimper

**Décidé** : un joueur peut s'accroupir, ramper, sauter, grimper. Touches à choisir à la tâche de déplacement.

| Posture | Vitesse | Bruit (rayon où un civil, un garde ou un détecteur réagit) | Vue des policiers IA sur le joueur |
| --- | --- | --- | --- |
| Course | 6,0 m/s | 15 m | 100 % |
| Marche | 3,5 m/s | 6 m | 100 % |
| Accroupi | 1,8 m/s | 2 m | 70 % |
| Ramper | 0,9 m/s | 0 m | 40 % |

- **Grimper** : obstacles jusqu'à 2,5 m (clôture, benne, muret, camionnette, échelle, arbre à branches, toit accessible), 1,2 s, coûte de l'endurance. Chute de plus de 4 m : dégâts comme le saut de voiture.
- **L'asymétrie voulue** : les **policiers IA ne rampent ni ne grimpent** (navigation). Contre 10 policiers surtout IA, le bandit a la **verticalité** et les passages bas. Un policier humain peut le suivre. C'est une compensation naturelle de leur nombre, sans rien changer à leurs chiffres.
- **Avec les dispositifs** (`Dispositifs-de-surveillance.md`) : le détecteur de mouvement réagit au-dessus de 1,8 m/s ; les lasers ont des hauteurs (rayons bas : sauter ; rayons hauts : passer accroupi ou en rampant).
- **À coder** : une tâche de déplacement (capsule, animations, serveur qui décide de la posture, test réseau). Coût moyen.

## 6. La carte (touche M) et les chantiers

**Décidé** : M affiche la carte ; des zones « bientôt disponibles » montrent que le jeu s'agrandit.

**Proposé** :

- **Sans pause** : la carte s'ouvre par-dessus le jeu. On reste visible et vulnérable (en poursuite, on ne la lit pas).
- **Elle montre** : les quartiers (noms inventés), le QG, les lieux **découverts** (passé à moins de 30 m, ou vu sur un plan du lieu), les lieux **verrouillés** en gris avec leur niveau (« Banque : niveau 20 »), les relais ouverts (§3), le point chaud (`GAME_DESIGN.md` §5), le compte à rebours du yacht.
- **Elle ne montre jamais** : les autres joueurs, les policiers, la valeur des coups.
- **Les zones à venir, des chantiers dans le monde** : au bord de la ville (là où il y a le mur invisible, `GAME_DESIGN.md` §2), de vraies **barrières de chantier, des grues et des panneaux** « Ouverture prochainement ». Sur la carte M, ces zones sont hachurées avec leur nom et un **niveau d'ouverture prévu** (par exemple 40, 55, 70, 85).
- **Pourquoi** : l'effet « le studio est investi » devient une scène que les joueurs croisent, et une **réponse au risque** de la progression : après le niveau 30, plus aucun lieu ne s'ouvrait (`Progression-niveaux-competences.md` §3). Les chantiers donnent un but jusqu'au niveau 100.
- **Risque** : un « bientôt » jamais livré fait rire les joueurs. On n'affiche que des zones **réellement prévues**, sans date.
- **À construire** : l'écran de carte (version 1), les barrières et panneaux (session ville neuve, éléments décoratifs).

## 7. Risques

- Les relais tournants demandent un **tirage côté serveur** et un affichage sur la carte pour tous : à tester sur 15 joueurs (T11).
- Le plancher de chaleur peut sembler injuste si le joueur ne comprend pas d'où vient sa chaleur : afficher « argent sale : +7 » sur la barre.
- Accroupi / ramper / grimper multiplient les cas de collision : tout passe par le serveur.
- Les policiers IA qui ne grimpent pas : si les bandits y gagnent trop, on leur ajoute des échelles qu'ils savent prendre (hypothèse à tester à l'ARRÊT J1).

## 8. À décider

1. « Son choix augmente » = **sa chaleur**, oui ?
2. Argent chaud / froid (4 fois) et plancher de chaleur : oui, ou plafond simple de sac ?
3. Relais tournants (12, 3 ouverts, scellés par la police) : oui, ou points fixes ?
4. Chantiers comme zones « bientôt » : oui ?
5. Les policiers IA ne grimpent ni ne rampent : oui ?
