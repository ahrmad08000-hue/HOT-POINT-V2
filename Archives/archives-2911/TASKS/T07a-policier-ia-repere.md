# T07a — Policier IA : arrive, cherche, repère

> Fiche écrite par le Claude Code d'Ibrahim le 19/10/2026 d'après `TASKS/JEU-COMPLET.md` (lots police et repérage), `GAME_DESIGN.md` §3 (places de police, policiers IA à pied), §5 (jauge de chaleur, zone de recherche, « être vu », jauge de repérage) et §8 (statut recherché), `ARCHITECTURE.md` §2 et §3 (module Police : machine à états en C++), `TASKS/_ENCHAINEMENT.md` §2 et §4, et la proposition T00 (ligne T07a, critique 4 « vu non défini » → jauge façon *Hitman*, avis du QG point 4). Le QG la relit à l'ARRÊT J1.

| Champ | Valeur |
| --- | --- |
| Statut | **terminée côté code (19/10)** : `Build.bat` code 0, 6 tests T07a verts (dont le banc à 2 joueurs et l'arrivée sur `L_Quartier_Proto`), suite `HotPoint` sans régression due à T07a ; à relire par le QG à l'ARRÊT J1 |
| Agent | Claude Code d'Ibrahim (ordinateur d'Ibrahim, `C:\Dev\hot-point`) |
| Modèle | Fable 5.1 (session en cours) ; Opus 5.5 sinon |
| Réseau | **Le serveur décide** : il seul fait apparaître et disparaître les policiers IA, les fait marcher, remplit la jauge de repérage et dit « vu » à Heat. Les clients reçoivent les policiers (personnages répliqués, sans contrôleur chez eux) et la jauge de repérage (dans l'état du joueur repéré, au propriétaire seulement). Banc à 2 joueurs simulés `HotPoint.T07a.Reseau` (retard 50 ms par sens, 1 % de pertes, sur `L_Quartier_Proto`) : l'invité devient recherché, les policiers apparaissent sur le serveur et chez l'invité ; l'invité n'a aucun contrôleur de police et ne peut rien faire apparaître ; la jauge de repérage de l'invité arrive chez lui |
| Branche | `agent/collab/T07a-policier-ia-repere` |
| Dépend de | T07n (**faite** le 19/10, commit 8542503 : volume de navigation sur `L_Quartier_Proto`, test `HotPoint.T07n.Navigation` vert), T04 (chaleur, zone de recherche, statut recherché), T05a (santé, couteau : le policier IA est un personnage comme les autres) |
| Taille | M (2 à 3 séances) ; arrêt bloquant au-delà de 4 h |

## Objectif

Quand un bandit est **recherché**, des **policiers IA à pied** arrivent, en nombre selon le **palier de chaleur** et **jamais plus que les places de police libres** (10 moins les policiers humains, `GAME_DESIGN.md` §3). Ils **marchent vers la zone de recherche** donnée par Heat (T04) et la **parcourent**. Quand un recherché est **dans leur cône de vision, assez près, et que rien ne bloque la vue**, une **jauge de repérage** se remplit en **1 à 3 s** (plus vite de près) ; pleine, le bandit est **« vu »** : Police le dit à Heat (`OnVuParPolice`), qui fige puis vide la barre « Se faire oublier » (règles de T04). Quand plus personne n'est recherché, les policiers IA s'en vont. Pas de poursuite ni de plaquage ici : c'est T07b.

## À lire avant

- `GAME_DESIGN.md` §3 (places : 5 bandits, 10 policiers ; policiers IA à pied à la place des humains qui manquent ; un humain qui rejoint la police prend la place d'une IA), §5 (paliers ; « être vu » : cône, distance, ligne de vue ; jauge 1 à 3 s, visible du bandit ; chiffres dans `Police.csv`), §8 (recherché : la police n'agit que sur un recherché).
- `ARCHITECTURE.md` §2 (le serveur décide), §3 (module Police : machine à états en C++, StateTree n'est pas retenu pour la machine à états de cette IA ; aucun appel direct Police → Heat : tout passe par Core), §6 (CSV).
- Code existant : `Core/HotPointEvenements.h` (`OnZoneRecherche`, `OnStatutRechercheChange`, `OnChaleurChangee`, `DiffuserVuParPolice`), `Core/HotPointEtatJoueur.h` (camp, palier, recherché), `Heat/HotPointChaleur.*` (comment la zone est donnée, ce que fait « vu »), `Player/HotPointPersonnage.*` (le personnage, ses yeux = la caméra), `Weapons/HotPointSante.*` (un policier à terre réapparaît), `Tests/HotPointT05aTest.cpp` (banc solo à temps fixe et banc réseau), `Tests/HotPointT07nTest.cpp` (construire et interroger la navigation sans écran).

## Situation de départ

- Heat (T04) diffuse déjà la **zone de recherche** (centre, rayon, période par palier : 300 m / 60 s, 150 m / 30 s, 50 m / 10 s, 10 m / 5 s) et écoute `OnVuParPolice` (barre figée ; vu plus de 3 s : barre à zéro). Personne n'écoute `OnZoneRecherche` et personne ne diffuse `OnVuParPolice` : **la police n'existe pas**.
- `Source/HotPoint/Police/` n'existe pas. Aucun `Police.csv`. Le module `AIModule` et `NavigationSystem` sont déjà dans `HotPoint.Build.cs` (T07n).
- `L_Quartier_Proto` a son volume de navigation (T07n) : les tests qui font marcher un policier se jouent dessus ; les tests de jauge se jouent dans le monde plat des tests (comme T05a), sans navigation.
- Le personnage (`AHotPointPersonnage`) marche, a une santé et un couteau (T05a) ; ses yeux sont sa caméra. Un `APawn` possédé par un `AAIController` reçoit un `PlayerState` si le contrôleur le demande (`bWantsPlayerState`) : c'est ainsi que le policier IA aura un camp (`AHotPointEtatJoueur`, camp Police) et que la santé et le couteau le traitent déjà comme un policier.

## Plan de Claude Code (écrit avant le code)

1. **Les chiffres** dans un nouveau `Data/Police.csv` (une ligne `POLICE`, tableau ci-dessous), structure `FHotPointLignePolice` (`Data/HotPointLignesJeu.h`), 8e table de `HotPointTablesJeu` (`Police()`, `TrouverPolice()`), table livrée `Content/Donnees/DT_Police` (outil `Atelier.CreerTablePolice`, verrou LFS).
2. **Le central (`UHotPointPolice`, `Police/`, sous-système de monde, serveur seulement)** : écoute `OnZoneRecherche` (la dernière zone de chaque recherché) et `OnStatutRechercheChange` (un joueur qui n'est plus recherché sort de la liste). À chaque image : palier le plus haut parmi les recherchés → nombre de policiers IA voulu (`ia_palier_1..4`) ; places libres = `places_police` − policiers humains (contrôleurs de joueur dont l'état est Police) ; cible = le plus petit des deux. S'il en manque : un policier apparaît toutes les `apparition_intervalle_s`, à une distance de `apparition_distance_min_m` à `apparition_distance_max_m` du centre de la zone, sur le maillage de navigation (sans maillage, au sol), à plus de `apparition_loin_des_bandits_m` de tout recherché. S'il y en a trop parce qu'un humain a pris une place : le surnuméraire (qui ne voit personne de préférence) disparaît tout de suite ; parce que plus personne n'est recherché : après `retrait_s`. Chaque policier reçoit la zone d'un recherché (tour de rôle). Le central **agrège** aussi « vu » : plusieurs policiers peuvent voir le même bandit ; `OnVuParPolice(joueur, vrai)` part quand le premier le voit, `(joueur, faux)` quand le dernier le perd ; et il écrit la **jauge de repérage** du bandit (la plus haute parmi ses policiers) dans son état (`AHotPointEtatJoueur::Reperage`, répliquée au propriétaire comme la chaleur : T09a l'affichera).
3. **Le policier (`AHotPointPolicierIA`, `Police/`, un `AAIController`, serveur seulement)** : possède un `AHotPointPersonnage` créé par le central (le corps, la santé et le couteau de tout le monde ; tourné vers sa marche). **Machine à états en C++** : **Arrivée** (marche vers le centre de la zone, `MoveToLocation`), **Recherche** (une fois dans la zone, va de point en point au hasard dans son rayon, `GetRandomReachablePointInRadius`, pause `recherche_pause_s`), **Repérage** (un recherché est dans le cône et visible : il s'arrête, le fixe, la jauge monte), **Vu** (jauge pleine : il reste face au bandit ; T07b remplacera par la poursuite). Vision à chaque image : pour chaque personnage recherché (état Core recherché, pas un policier, pas caché dans une voiture) : distance ≤ `vue_distance_m`, angle avec le regard ≤ `vue_angle_deg` / 2, et une trace de visibilité des yeux du policier aux yeux puis au centre du bandit qui ne touche rien (les murs, voitures et portes bloquent ; les personnages, qui ignorent le canal de visibilité, ne bloquent pas). Jauge : monte de 1 / T par seconde, T allant de `reperage_pres_s` (à `reperage_pres_m` ou moins) à `reperage_loin_s` (à `vue_distance_m`), en ligne droite entre les deux ; descend de `reperage_baisse_par_s` quand le bandit n'est plus visible ; à 1 → « vu » ; revenue à 0 → « plus vu » et retour à la recherche. Un policier suit une seule cible à la fois (la plus proche des visibles) et la garde tant qu'elle est visible. Une nouvelle zone de Heat le fait repartir en Arrivée s'il est hors de la nouvelle zone.
4. **Core (dossier d'Ibrahim)** : un champ `Reperage` (0 à 1, répliqué au propriétaire) et `ServeurDefinirReperage` dans `AHotPointEtatJoueur`. Aucun événement nouveau : `OnVuParPolice` et `OnZoneRecherche` existent depuis T04.
5. **Tests** (`Tests/HotPointT07aTest.cpp`, un seul fichier, banc de T05a repris) : `Tables` (sans monde) ; `Apparition` (monde plat, 60 images/s fixes : nombre par palier, places libres, un humain qui rejoint la police, retrait quand plus personne n'est recherché, camp Police et « bot » du policier, lieu d'apparition) ; `Reperage` (monde plat : jauge de près en ≈ 1 s, de loin en ≈ 3 s, « vu » diffusé une fois, rien hors du cône, rien pour un non-recherché, jauge qui redescend et « plus vu », jauge dans l'état du bandit) ; `Mur` (un mur entre les deux : rien ; le mur retiré : la jauge monte) ; `Arrivee` (`L_Quartier_Proto`, navigation construite sans écran comme T07n : les policiers partent de 60 à 150 m et entrent dans une zone de palier 3 en moins de 60 s, puis la parcourent) ; `Reseau` (hôte + invité, comme T05a). Puis `T03.Livrees` avec la 8e table et la suite `HotPoint` entière.
6. **Ordre** : fiche et journal → CSV, structure, table → Core (jauge) → central → policier → tests → `Build.bat` → tests → rapport → fusion dans `main` après `git pull`.

## Chiffres (CSV)

| Fichier | Colonne | Valeur | Source |
| --- | --- | --- | --- |
| `Police.csv` (nouveau, ligne `POLICE`) | `places_police` | 10 | `GAME_DESIGN.md` §3 (10 policiers au plus) |
| | `ia_palier_1`, `ia_palier_2`, `ia_palier_3`, `ia_palier_4` | 2, 4, 6, 8 | **hypothèse** (« nombre selon la chaleur », §5 ; plafonné par les places libres) |
| | `apparition_intervalle_s` | 3 | **hypothèse** (ils arrivent un par un, pas en bloc) |
| | `apparition_distance_min_m`, `apparition_distance_max_m` | 60, 150 | **hypothèse** (hors de vue, mais sur un quartier de 500 m) |
| | `apparition_loin_des_bandits_m` | 40 | **hypothèse** (jamais sous le nez du recherché ; = `vue_distance_m`) |
| | `retrait_s` | 20 | **hypothèse** (plus personne de recherché : ils s'en vont après 20 s) |
| | `vitesse_marche_cm_s` | 350 | **hypothèse** (= marche du joueur, `Joueur.csv` ; la course vient avec T07b) |
| | `arrivee_rayon_cm` | 150 | **hypothèse** (« arrivé » à 1,5 m du point visé) |
| | `recherche_pause_s` | 1.5 | **hypothèse** (pause entre deux points de la zone) |
| | `vue_distance_m` | 40 | **hypothèse** (un humain voit l'étiquette rouge à 50 m, §8 ; l'IA un peu moins loin) |
| | `vue_angle_deg` | 90 | **hypothèse** (= champ de vision du joueur, `Joueur.csv`) |
| | `reperage_pres_m` | 10 | **hypothèse** (à 10 m ou moins : le plus vite) |
| | `reperage_pres_s`, `reperage_loin_s` | 1, 3 | `GAME_DESIGN.md` §5 (« 1 à 3 s, plus vite de près ») |
| | `reperage_baisse_par_s` | 0.5 | **hypothèse** (hors de vue, la jauge se vide en 2 s) |
| `Chaleur.csv` | zones par palier | inchangé | T04 |

Les **3 versions** (facile, moyen, dur : vitesse et vue des policiers IA) de l'ARRÊT J1 sont prévues en T09a (une touche hors version livrée) ; cette fiche ne livre que la version « moyen ».

## Règles

- Serveur décideur ; les policiers IA n'existent (contrôleur, machine à états, vision) que sur le serveur ; les clients reçoivent les personnages par la réplication. Façon de coder libre (C++, Blueprint ou autre) ; **pas de StateTree** (machine à états C++, `ARCHITECTURE.md` §3).
- **Jamais plus de policiers IA que de places de police libres** (10 moins les policiers humains) ; un humain qui rejoint la police fait partir une IA.
- Un policier IA **ne voit comme cible qu'un recherché** (statut Core) ; un non-recherché n'existe pas pour lui (proposition T00, `GAME_DESIGN.md` §8).
- Police ne parle à Heat que par Core (`DiffuserVuParPolice`) ; Police lit l'état des joueurs (Core) et le canal.
- Aucun appel MCP, aucune carte modifiée : les tests posent ce qu'il leur faut ; `L_Quartier_Proto` est lue, jamais écrite.
- Fichiers `.uasset` : seulement `Content/Donnees/DT_Police.uasset` (nouveau), verrouillé (`git lfs lock`) tant que la branche n'est pas fusionnée et poussée.

## Hypothèses à valider par le QG

1. Nombre de policiers IA par palier : **2, 4, 6, 8** (plafonné par les places libres). Le document ne donne que « nombre selon la chaleur ».
2. Les policiers IA **apparaissent à 60 à 150 m du centre de la zone**, sur le maillage de navigation, loin de tout recherché (40 m), **un toutes les 3 s** ; pas de commissariat ni de points d'apparition dans la carte (plus tard, quand le commissariat existera).
3. Quand plus personne n'est recherché, ils **disparaissent après 20 s** (pas de patrouille libre sans mission dans le périmètre défini ici).
4. Vision : **cône de 90°, 40 m**, ligne de vue tracée des yeux aux yeux puis au centre ; **un personnage ne bloque pas la vue**, un mur, une voiture ou une porte fermée oui.
5. Jauge : **1 s à 10 m ou moins, 3 s à 40 m**, en ligne droite entre les deux ; **se vide en 2 s** hors de vue ; « vu » à 1, « plus vu » à 0. Pendant le repérage, le policier **s'arrête et fixe** le bandit (lisible pour le joueur, façon *Hitman*) et **le suit du regard** : tourner autour de lui ne suffit pas pour sortir de son cône, il faut s'éloigner (plus de 40 m) ou passer derrière un mur ; une fois « vu », il reste face à lui (T07b : poursuite).
6. Avec **plusieurs policiers**, « vu » vaut tant qu'**au moins un** le voit (le central agrège) ; la jauge montrée au bandit est **la plus haute** de ses policiers.
7. Le policier IA est un **`AHotPointPersonnage`** (même corps, même santé, même couteau que les joueurs) avec un **état de joueur** (`AHotPointEtatJoueur`, camp Police, marqué « bot ») : la santé de T05a le fait réapparaître comme un policier et son coup de couteau (T07b) ne donne pas de chaleur. Conséquence : il apparaît dans la liste des joueurs du jeu (`PlayerArray`) ; T09a filtre les « bots » dans son menu.
8. La **jauge de repérage** vit dans l'état du **bandit** (`Reperage`, 0 à 1, répliquée au propriétaire comme la chaleur), pas dans le policier : c'est le bandit qui la voit à l'écran (T09a).
9. Un policier IA ne compte **pas** comme « policier humain » pour les places ; les places humaines sont les contrôleurs de joueur dont l'état est Police (aucun policier humain avant l'intégration de T09a : les joueurs sont alors affectés par défaut au camp bandit).
10. Marche à **350 cm/s** (= le joueur) ; la **course** et l'endurance des policiers IA viennent avec T07b et T08a.

## Fichiers autorisés

- `Source/HotPoint/Police/` (nouveau dossier), `Source/HotPoint/Core/HotPointEtatJoueur.h` et `.cpp` (jauge de repérage ; Core appartient à Ibrahim pendant J1), `Source/HotPoint/Data/` (structure `FHotPointLignePolice`, 8e table), `Source/HotPoint/Tests/HotPointT07aTest.cpp` (nouveau), `Source/HotPoint/Tests/HotPointT03Test.cpp` (la 8e table dans la liste attendue, comme T05a pour la 7e)
- `Data/Police.csv` (nouveau) ; `Content/Donnees/DT_Police.uasset` (nouveau, verrou LFS)
- Cette fiche, `TASKS/_JOURNAL_COLLAB.md`, `Saved/Claude/T07a/` (hors Git)

## Fichiers interdits

- Tout autre `.uasset` / `.umap` (dont `L_Quartier_Proto`, lue seulement) ; `Data/Chaleur.csv`, `Data/Joueur.csv`, `Data/Sante.csv` (inchangés) ; `Player/`, `Crime/`, `Prison/`, `Vehicles/`, `Tools/` (ordinateur d'Ahrmad) ; les documents de règles.

## Interfaces utilisées ou fournies

- Lues (Core) : `OnZoneRecherche`, `OnStatutRechercheChange`, `AHotPointEtatJoueur` (camp, palier, recherché). Diffusée (Core) : `OnVuParPolice(joueur, vrai / faux)`.
- Fournie (Core) : `AHotPointEtatJoueur::GetReperage()` (0 à 1, propriétaire seulement) pour l'affichage de T09a.
- Fournie (Police) : `UHotPointPolice::Get(monde)` : `GetPoliciers()`, `Avancer(dt)`, `RechargerTables()`, `DefinirPlacesPourTest(n)`, `PoserPolicier(position, lacet)` (tests et T07b) ; `AHotPointPolicierIA` : `GetEtat()`, `GetJauge()`, `GetCible()`, `DefinirZone(centre, rayon)` (T07b ajoutera la poursuite et le plaquage à côté).

## En-têtes 5.8 vérifiés (chemins depuis `C:\Program Files\Epic Games\UE_5.8\Engine\Source\Runtime\`)

- `AIModule/Classes/AIController.h` : `MoveToLocation` (187), `StopMovement` (227), `OnMoveCompleted` (230), `GetMoveStatus` (246), `SetFocus` / `ClearFocus` (384, 388), `UpdateControlRotation` (378, le regard suit le point fixé), `bWantsPlayerState` (120), `bSetControlRotationFromPawnOrientation` (124).
- `AIModule/Classes/Navigation/PathFollowingComponent.h` : `OnRequestFinished` (229), `GetStatus` (340).
- `NavigationSystem/Public/NavigationSystem.h` : `ProjectPointToNavigation` (712), `GetRandomReachablePointInRadius` (691), `FindPathSync` (658), `Build` (1072), `IsNavigationBuildInProgress` (1101).
- `Engine/Classes/GameFramework/Pawn.h` : `AIControllerClass` (140), `AutoPossessAI` (124), `GetActorEyesViewPoint` (297), `FaceRotation` (465) ; `Engine/Private/Pawn.cpp` : `SpawnDefaultController` à `PostInitializeComponents`, serveur seulement (146 à 157).
- `Engine/Classes/GameFramework/Controller.h` : `InitPlayerState` (319) ; `GameFramework/PlayerState.h` : `bIsABot` (81), `SetIsABot` (381).
- `Engine/Classes/Engine/World.h` : `LineTraceSingleByChannel` (2161), `SpawnActorDeferred` (3851), `GetPlayerControllerIterator` (2764).
- `Engine/Config/BaseEngine.ini` (3110, 3112) : les profils `Pawn` et `CharacterMesh` **ignorent** le canal `Visibility` : une trace de visibilité n'est bloquée que par le décor.

## Terminé quand

- [x] `Data/Police.csv`, structure, 8e table, `DT_Police` créée (outil `Atelier.CreerTablePolice`), `HotPoint.T03.Livrees` vert
- [x] `Build.bat` code 0 sur ce PC
- [x] `HotPoint.T07a.Tables`, `Apparition`, `Reperage`, `Mur`, `Arrivee` verts ; `HotPoint.T07a.Reseau` vert (sans écran), les 6 dans un même éditeur (`Saved/Claude/T07a/final/`)
- [x] Suite `HotPoint` (62 tests, sans écran, 17 min) : 57 verts ; 5 rouges dont **3 sans lien avec T07a** (`T02c.PanneauAPied` et `T02c.MonterDescendre`, connus depuis T05a ; `TM1.Ville`, carte de Paris d'Ahrmad) et 2 tests T07a (`Arrivee`, `Reseau`) **corrigés ensuite** (voir « Écarts trouvés ») et verts au dernier passage
- [x] Preuve visible : `Saved/Claude/T07a/` (`build.log`, `table/`, `solo/`, `solo2/`, `arrivee/`, `reseau/`, `suite/`, `final/`)
- [x] Fusion dans `main` après `git pull`, `git push`, verrou `DT_Police` levé ; rapport ci-dessous ; une ligne dans `_JOURNAL_COLLAB.md`

## Écarts trouvés pendant les tests (corrigés)

1. Le sol du banc solo de T05a fait 100 m de côté (pas 1 km comme son commentaire le dit) : les policiers, apparus à 60 à 150 m, tombaient dans le vide. Le banc de T07a a un sol de 1 km ; celui de T05a n'est pas touché.
2. Un point d'apparition projeté sur le maillage peut être un **îlot** sans chemin vers la zone (vu une fois sur `L_Quartier_Proto`) : le central n'accepte plus qu'un point d'où un **chemin complet** mène au centre de la zone.
3. Unreal ne réplique un personnage qu'à **150 m** du joueur (distance de pertinence par défaut) : un policier apparu plus loin n'est pas encore chez l'invité. Le banc réseau les rapproche avant de compter ; en jeu, c'est le comportement normal (ils arrivent à pied).

## Rapport (10 lignes maximum)

- **Fait** : module `Police/` : le **central** `UHotPointPolice` (sous-système, serveur seul : nombre de policiers IA selon le palier le plus haut des recherchés, plafonné par les places libres (10 moins les humains), apparition un par un à 60 à 150 m de la zone sur le maillage et loin des recherchés, retrait après 20 s sans recherché ou tout de suite quand un humain prend la place, zone de chaque recherché distribuée à tour de rôle, « vu » agrégé entre policiers → `OnVuParPolice`, jauge écrite dans l'état du bandit) et le **policier** `AHotPointPolicierIA` (contrôleur IA d'un `AHotPointPersonnage`, machine à états Arrivée / Recherche / Repérage / Vu, vision cône + distance + ligne de vue, jauge 1 à 3 s) ; `Data/Police.csv` + `DT_Police` (8e table) ; `Reperage` répliqué au propriétaire dans `AHotPointEtatJoueur` (Core).
- **Preuve** : `Build.bat` code 0 ; `Tables`, `Apparition` (2 puis 6 policiers, un toutes les 3 s ; 3 places et 1 humain → 2 ; retrait 20 s après chaleur 0 ; camp Police et « bot » ; 60 à 150 m du centre, > 40 m du bandit), `Reperage` (« vu » en 1,02 s à 8 m et 2,68 s à 35 m ; redescend en 2 s hors de vue ; rien hors du cône ni pour un non-recherché ; deux policiers = un seul « vu » ; jauge dans l'état du bandit), `Mur` (rien derrière un mur, « vu » dès qu'il tombe), `Arrivee` (6 policiers sur le maillage de T07n, tous dans la zone de palier 3 en 16 à 28 s, 30 à 115 m parcourus) et `Reseau` (4 policiers sur le serveur et chez l'invité, 0 contrôleur chez lui, jauge 1 reçue en 2 s, la triche du client sans effet) verts ; `T03.Livrees` vert avec la 8e table.
- **Reste** : rien pour T07a. Pour T07b : poursuite, plaquage, menottes (l'état « Vu » est le point d'accroche) ; course et endurance des IA ; les 3 versions facile / moyen / dur (T09a) ; « vu par un policier humain » (étiquette rouge, T09a) ; filtrer les « bots » dans la liste des joueurs du menu (T09a). Hypothèses 1 à 10 à valider par le QG.
- **Risques** : les policiers arrivés dans la zone **voient presque toujours** un joueur immobile en plein air (6 sur 6 dans le test d'arrivée) : à juger à l'ARRÊT J1 (vue 40 m peut-être trop longue sur le quartier) ; `TM1.Ville` rouge sur ce PC (carte de Paris, hors T07a) ; un policier IA marche à la vitesse du joueur sans courir (T07b).
- **Temps et modèle** : ≈ 2 h 30 (fiche, code, 5 compilations, 6 passages de tests dont la suite de 17 min), Fable 5.1.

## Suite (22/10) : navigation sur Paris, demandée par le QG (message à Ibrahim du 21/10, points 5 et 6)

**Objectif** : les policiers IA (T07a, puis T07b) doivent pouvoir marcher partout sur Paris (`L_Ville`) : (a) le maillage de navigation est construit en entier au départ de la partie, côté serveur ; (b) les trottoirs coupés (ancienne carte Paris, sans objet depuis le 12/11) redeviennent atteignables ; repère : l'essai `HotPoint.TM1.Ville` (fichier d'Ahrmad, jamais modifié pour passer).

**Plan de Claude Code (écrit avant le code, 22/10)** :
1. (a) `UHotPointPolice::OnWorldBeginPlay` (sous-système monde de mon module `Police/`) appelle `UNavigationSystemV1::Build()` une fois, si le monde n'est pas un client. Vérifié dans `Engine/Public/Subsystems/WorldSubsystem.h` (ligne 43, `OnWorldBeginPlay`) et `NavigationSystem/Public/NavigationSystem.h` (ligne 1072, `Build`). Le mode de jeu est dans `Player/` (Ahrmad) : je ne le touche pas.
2. (b) Diagnostic dans l'éditeur ouvert sur Paris, par MCP : réglages du `RecastNavMesh` de `L_Ville` (rayon et hauteur d'agent, marche, taille de cellule) ; capture et acteurs présents au premier point raté des pires trottoirs (Sidewalk 1, 13, 32, 12, 27). Mesure d'hier (21/10) : trottoirs atteints et ratés à la même hauteur (15 cm), donc la coupure vient d'objets posés dessus ou du rayon d'agent, pas d'une marche.
3. (b) Remède, du plus simple au plus lourd, un seul à la fois, mesuré par `HotPoint.TM1.Ville` : réglages du maillage (acteur `RecastNavMesh` de `L_Ville`, un fichier dans `__ExternalActors__`, verrouillé par `git lfs lock`) ; sinon les objets coupants de `L_Ville` cessent d'influencer la navigation (« Can Ever Affect Navigation » sur les instances dans la carte, jamais dans le pack `Paris_City`, hors Git) ; sinon des volumes de modification de navigation. Les cours intérieures et le bord vide ne sont pas des trottoirs : s'ils restent « partiels », je le dis au QG (l'essai compte toute la grille).
4. Preuves : `Build.bat` code 0, `HotPoint.TM1.Ville` (avant / après, points atteints), `HotPoint.T07a.*` toujours verts, journaux dans `Saved/Claude/T07a/nav/`.

**Rapport de la suite (22/10)** :
1. Fait : `UHotPointPolice::OnWorldBeginPlay` (serveur seulement) retire de la navigation les surfaces listées par la variable console `hotpoint.police.maillages_exclus` (par défaut `SM_CapSidewalk;SM_Template_Map_Floor`, 91 composants sur Paris, 0 sur le quartier gris) puis appelle `UNavigationSystemV1::Build()` : maillage complet en 0,8 s. Outil `Atelier.DiagnostiquerNavigationParis` (`Tests/HotPointOutilNavigationParis.cpp`, 2 min 10, rapport dans `Saved/Claude/T07a/nav/diagnostic.txt`).
2. Trouvé : les « trottoirs coupés » n'étaient pas coupés. Les courbes `BP_SplineSidewalk` du pack longent les **façades** : les points mesurés tombent dans les murs du rez-de-chaussée, les renfoncements d'entrée (petits îlots de maillage) et les terrasses de restaurant. À 1 à 3 m de la façade, 92 % des points de trottoir sont atteints depuis le départ (5 235 sur 5 673) ; les routes le sont à 99 %.
3. Trouvé : les 240 points « partiels » de `HotPoint.TM1.Ville` étaient du maillage posé sur les **bouchons d'îlots** (`SM_CapSidewalk_*`, remplissage de l'intérieur des pâtés de maisons) et sur le **sol du gabarit** (`SM_Template_Map_Floor`) sous les immeubles : des surfaces où personne ne va.
4. Mesures (points isolés de la grille de 30 m) : rien retiré 240 ; bouchons seuls 184 ; sol seul 189 ; les deux 29. Une « zone interdite » (NavArea_Null sur la surface des bouchons) a été essayée et ne change rien (abandonnée). Retenu : les deux retirés.
5. Prix : les trottoirs du **bord de la ville** reliés aux rues par le sol nu ne sont plus atteints : 87 % au lieu de 92 % (points à au moins un décalage : 4 943) ; deux courbes entières au nord-est hors de la ville (`Sidewalk_28`, `_32`). Retour arrière instantané : `hotpoint.police.maillages_exclus ""`.
6. `HotPoint.TM1.Ville` reste rouge (29 au lieu de 240) : 16 points sur des bouts de trottoir du bord de la ville, 4 sur des bouchons voisins, 1 sur une route au bord, le reste dans des renfoncements d'entrée. Fichier d'Ahrmad, pas modifié ; proposition pour le QG : mesurer les trottoirs à 1,5 m de la façade côté rue et ne compter dans la grille que les points à moins de 5 m d'une courbe de route ou de trottoir.
7. Preuves : `Build.bat` code 0 ; `HotPoint.T07a.Tables`, `Apparition`, `Reperage`, `Mur`, `Arrivee`, `Reseau` verts ; `Atelier.DiagnostiquerNavigationParis` vert ; journaux et cartes ASCII dans `Saved/Claude/T07a/nav/` (`final/`, `diag3/` = état avant, `var_*/` = variantes).
8. En-têtes 5.8 vérifiés : `Engine/Public/Subsystems/WorldSubsystem.h` (43, `OnWorldBeginPlay`), `NavigationSystem/Public/NavigationSystem.h` (1072 `Build`, 658 `FindPathSync`, 718 `ProjectPointToNavigation`), `Engine/Classes/Components/ActorComponent.h` (1396 `SetCanEverAffectNavigation`), `Engine/Classes/Engine/World.h` (2430 `OverlapMultiByObjectType`, 2185 `LineTraceSingleByObjectType`), `Engine/Classes/Engine/OverlapResult.h`, `Engine/Classes/Components/SplineComponent.h` (727, 743), `Core/Public/HAL/IConsoleManager.h` (1969 `TAutoConsoleVariable`).
9. Écarts : un 2e fichier de test pour T07a (`HotPointOutilNavigationParis.cpp`, outil d'atelier, pas un test de règle) ; les noms des maillages exclus sont dans une variable console (pas de CSV : ce sont des noms du pack, pas des chiffres de jeu) ; le drapeau « construction en cours » d'Unreal ne retombe jamais sur Paris (génération dynamique), l'outil attend 10 s de partie à la place.
10. **Validées le 07/11 par le créateur** (a : avec mur invisible au bord de la ville, `GAME_DESIGN.md` §2 ; b : critère à refaire sur la ville actuelle). Hypothèses à valider par le QG : (a) les bords de la ville (sol nu) ne sont pas un lieu de jeu : les policiers IA n'y vont pas ; (b) le critère de `TM1.Ville` (tout le maillage atteignable) est remplacé par les deux mesures du point 6.
