# T05a — Santé, mise à terre, couteau

> Fiche écrite par le Claude Code d'Ibrahim le 19/10/2026 d'après `TASKS/JEU-COMPLET.md` (lots T05 et T08), `GAME_DESIGN.md` §6 (armes, santé, mise à terre) et §8 (bandit contre bandit), `TASKS/_ENCHAINEMENT.md` §2 et §4. Première tâche de code de l'ordinateur d'Ibrahim ; le QG la relit à l'ARRÊT J1.

| Champ | Valeur |
| --- | --- |
| Statut | **terminée côté code (19/10)** : `Build.bat` code 0, 4 tests T05a verts (dont le banc à 2 joueurs), suite `HotPoint` sans régression due à T05a ; à relire par le QG à l'ARRÊT J1 |
| Agent | Claude Code d'Ibrahim (ordinateur d'Ibrahim, `C:\Dev\hot-point`) |
| Modèle | Fable 5.1 (session en cours) ; Opus 5.5 sinon |
| Réseau | **Le serveur décide** : santé, dégâts, mise à terre, relevé, réapparition. Le client ne fait que demander (« je frappe », « je relève »). Banc à 2 joueurs simulés `HotPoint.T05a.Reseau` (retard 50 ms par sens, 1 % de pertes) : un client qui change sa propre santé ou celle d'un autre n'a aucun effet sur le serveur ; 10 demandes de coup en 1 s ne font qu'un coup |
| Branche | `agent/collab/T05a-sante-mise-a-terre-couteau` |
| Dépend de | T00b (fait le 18/10 : `Build.bat` code 0, 46 tests sur 47 verts sur ce PC) |
| Taille | M (2 à 3 séances) ; arrêt bloquant au-delà de 4 h |

## Objectif

Un joueur a **100 points de santé**, décidés par le serveur. À zéro, il est **mis à terre** (pas mort) : il ne bouge plus, ne frappe plus. Un **allié** (même camp) le **relève en 5 s** avec la touche E ; sans aide, un bandit se relève seul après **30 s** avec peu de vie, un policier **réapparaît** après 30 s. Le **couteau** est la première arme : 25 dégâts, 1 coup par seconde, 1,5 m, silencieux, +1 de chaleur **par coup touché**. Sans bras ni modèle 3D : un coup est une trace invisible depuis les yeux. C'est la brique dont T07b (la police IA qui frappe), T08a (plaquage, menottes) et T05b (le pistolet) ont besoin.

## À lire avant

- `GAME_DESIGN.md` §3 (touche E), §6 (tableau des armes, santé, mise à terre), §8 (statut recherché : un bandit qui frappe un bandit devient recherché ; un policier n'est jamais recherché).
- `ARCHITECTURE.md` §2 (le serveur décide), §3 (modules Core et Weapons), §6 (CSV).
- Code existant : `Player/HotPointPersonnage.*` (santé répliquée, touche E), `Player/HotPointInteractif.h`, `Core/HotPointEvenements.h` (`OnMisATerre`, `OnReleve`, `OnCrime`), `Core/HotPointEtatJoueur.h` (camp), `Data/HotPointTablesJeu.h` (lecture d'`Armes.csv`), `Tests/HotPointT02cTest.cpp` (banc à pied) et `Tests/HotPointT02ReseauTest.cpp` (banc à 2 joueurs).

## Situation de départ

- `AHotPointPersonnage` a déjà une `Sante` répliquée et `RecevoirDegats` (saut d'une voiture : −10) ; rien n'arrive à zéro.
- `Armes.csv` a déjà la ligne `COUTEAU` (25, 1/s, 1,5 m, silencieux, acte `COUP_COUTEAU`) ; `ChaleurActes.csv` donne 1 point à `COUP_COUTEAU`. Aucune arme n'est codée.
- Core a déjà les événements « mis à terre », « relevé » et le type de crime `Coup`. Aucun événement à ajouter.
- `Source/HotPoint/Weapons/` n'existe pas encore.

## Plan de Claude Code (écrit avant le code)

1. **Un composant « santé » (`UHotPointSante`, `Weapons/`)** posé sur le personnage : santé répliquée, « à terre » répliqué, dégâts (serveur seulement), mise à terre (déplacement coupé, mannequin couché chez tout le monde), relevé par un allié ou seul, réapparition d'un policier (nouveau personnage au point de départ : le commissariat n'existe pas encore). Il diffuse « mis à terre » et « relevé » sur le canal Core.
2. **Un composant « armes » (`UHotPointArmes`, `Weapons/`)** sur le personnage : l'arme en main (le couteau pour tout le monde dans cette tâche), le coup : le client appuie sur le bouton gauche de la souris et demande au serveur ; le serveur vérifie la cadence et l'état (debout, pas en voiture), trace une sphère depuis les yeux dans la direction du regard sur la portée de l'arme, bloquée par les murs ; s'il touche un personnage debout, il lui retire les dégâts et diffuse un crime `Coup` (acte `COUP_COUTEAU`) : Heat met la chaleur, Crime met le statut recherché (déjà codés en T04). La police IA (T07b) appellera la même fonction côté serveur.
3. **Le personnage** (`Player/`, dossier d'Ahrmad : changement **minimal**, signalé ici et dans le journal) : porte les deux composants, délègue `GetSante` et `RecevoirDegats` au composant santé (les tests T02c ne changent pas), et répond à la touche E d'un allié (« E — Relever », 5 s) en passant par l'interface `IHotPointInteractif`. T08a (plaquage, menottes) ajoutera ses propres réponses à côté.
4. **Les chiffres** dans un nouveau CSV `Data/Sante.csv` (une ligne `SANTE`) : relevé par un allié 5 s, seul 30 s, réapparition d'un policier 30 s, santé après relevé (hypothèses), largeur du coup. Table livrée `Content/Donnees/DT_Sante` (7e table de `HotPointTablesJeu`, outil `Atelier.CreerTableSante`). `Joueur.csv` n'est pas touché (T08a y mettra l'endurance ; sa table `DT_Joueur` est en lecture seule sur ce PC).
5. **Tests** (`Tests/HotPointT05aTest.cpp`, un seul fichier) : `Tables` (sans monde), `Couteau` et `ATerre` (partie d'essai sur un sol plat, 60 images par seconde fixes, comme T02c), `Reseau` (hôte + invité dans un seul programme, comme T02). Puis la suite `HotPoint` entière pour vérifier que rien n'est cassé (T02c, T03, T04).
6. **Ordre** : fiche et journal → CSV, structure, table → composants → personnage → tests → `Build.bat` → tests → rapport → fusion dans `main` après `git pull`.

## Chiffres (CSV)

| Fichier | Ligne / colonne | Valeur | Source |
| --- | --- | --- | --- |
| `Armes.csv` | `COUTEAU` : `degats`, `cadence_par_s`, `portee_m`, `silencieux`, `acte_chaleur` | 25, 1, 1,5, oui, `COUP_COUTEAU` | `GAME_DESIGN.md` §6 (déjà là, T03) |
| `ChaleurActes.csv` | `COUP_COUTEAU` | 1 | `GAME_DESIGN.md` §6 (déjà là) |
| `Joueur.csv` | `sante_max` | 100 | `GAME_DESIGN.md` §6 (déjà là) |
| `Sante.csv` (nouveau) | `releve_allie_s` | 5 | `GAME_DESIGN.md` §6 |
| | `releve_seul_s` | 30 | `GAME_DESIGN.md` §6 (bandit) |
| | `reapparition_police_s` | 30 | `GAME_DESIGN.md` §6 (policier) |
| | `sante_releve_allie` | 50 | **hypothèse** (le document ne dit rien) |
| | `sante_releve_seul` | 25 | **hypothèse** (« avec peu de vie ») |
| | `coup_rayon_cm` | 20 | **hypothèse** : largeur de la trace du coup (une lame, pas une aiguille) |

## Règles

- Serveur décideur ; le client demande, l'état revient par la réplication. Façon de coder libre (C++, Blueprint ou autre), un Blueprint modifié se verrouille (`git lfs lock`).
- Pas de sang (`GAME_DESIGN.md` §6 et §13) : aucun effet visuel dans cette tâche.
- Un coup de couteau touché par un **bandit** fait +1 de chaleur et le rend recherché, même sur un autre bandit (§8). Un **policier** qui frappe n'a ni chaleur ni statut (déjà vrai en T04).
- Un joueur **à terre** ne bouge pas, ne frappe pas, ne monte pas en voiture, et ne reçoit plus de dégâts (il est déjà à zéro).
- Un joueur **en voiture** ne frappe pas (T05b décidera pour les armes à feu).
- Le relevé par un allié passe par le **seul** système de la touche E (`IHotPointInteractif`, E maintenu 5 s, interrompu si l'allié s'éloigne).
- Fichiers `.uasset` : seulement `Content/Donnees/DT_Sante.uasset` (nouveau), verrouillé (`git lfs lock`) tant que la branche n'est pas fusionnée et poussée.

## Hypothèses à valider par le QG

1. Santé après un relevé par un allié : **50** ; après un relevé seul (bandit, 30 s) : **25**. Le document dit seulement « peu de vie ».
2. Un **policier à terre** non relevé en 30 s **réapparaît au point de départ** de la carte avec toute sa santé (le commissariat viendra avec T08a ou la version 1).
3. Un joueur à terre **ne peut plus être frappé** (pas de dégâts, pas de chaleur) : il est déjà hors jeu, le plaquage et les menottes (T08a) prennent le relais.
4. Le coup de couteau est une **trace en sphère de 20 cm** de large depuis les yeux, sur 1,5 m, bloquée par les murs : touche le premier personnage rencontré.
5. Le couteau est **en main en permanence** dans cette tâche (pas de « sortir / ranger » avant T05b, qui ajoute « arme sortie dehors = recherché »).
6. Les chiffres de la mise à terre vont dans un **nouveau** `Sante.csv` plutôt que dans `Joueur.csv`, pour que l'ordinateur d'Ahrmad (T08a, endurance) et celui d'Ibrahim ne modifient pas la même ligne.
7. Bouton **gauche de la souris** = frapper (aucune touche n'est fixée par les documents).
8. Le personnage à terre est montré **couché** (le mannequin tourné de 90°), sans animation : un repère pour les autres joueurs, rien de plus avant TS2.

## Fichiers autorisés

- `Source/HotPoint/Weapons/` (nouveau dossier), `Source/HotPoint/Data/` (structure de la ligne `Sante`, 7e table), `Source/HotPoint/Tests/HotPointT05aTest.cpp` (nouveau)
- `Source/HotPoint/Player/HotPointPersonnage.h` et `.cpp` : **hors dossier** (Ahrmad), changement minimal : deux composants, deux délégations, l'interface E. Écrit ici et dans le journal.
- `Data/Sante.csv` (nouveau) ; `Content/Donnees/DT_Sante.uasset` (nouveau, verrou LFS)
- Cette fiche, `TASKS/_JOURNAL_COLLAB.md`, `Saved/Claude/T05a/` (hors Git)

## Fichiers interdits

- Tout autre `.uasset` / `.umap` ; `Data/Joueur.csv`, `Data/Armes.csv` (inchangés) ; `Crime/`, `Prison/`, `Vehicles/`, `Tools/` (ordinateur d'Ahrmad) ; les documents de règles.

## En-têtes 5.8 vérifiés (chemins depuis `C:\Program Files\Epic Games\UE_5.8\Engine\Source\Runtime\Engine\`)

- `Classes/GameFramework/Pawn.h` : `ReceiveRestartedDelegate` (ligne 406) pour brancher le bouton de la souris depuis le composant, sans toucher aux entrées du personnage.
- `Classes/GameFramework/CharacterMovementComponent.h` : `DisableMovement()` (1365), `SetMovementMode()` (1276).
- `Classes/GameFramework/GameModeBase.h` : `RestartPlayer(AController*)` (435) pour la réapparition d'un policier.
- `Classes/Engine/World.h` : `SweepSingleByChannel` (2286) pour la trace du coup.
- `Classes/Components/ActorComponent.h` : `SetIsReplicatedByDefault` (1471).
- `Public/TimerManager.h` : `SetTimer` (167).

## Terminé quand

- [x] `Data/Sante.csv`, structure, 7e table, `DT_Sante` créée (outil `Atelier.CreerTableSante`), `HotPoint.T03.Livrees` vert
- [x] `Build.bat` code 0 sur ce PC (97 s)
- [x] `HotPoint.T05a.Tables`, `Couteau`, `ATerre` verts ; `HotPoint.T05a.Reseau` vert (sans écran)
- [x] Suite `HotPoint` (56 tests, sans écran) : 54 verts ; 2 rouges **sans lien avec T05a** : `T02c.PanneauAPied` (table `DT_Joueur` en lecture seule sur ce PC) et `T02c.MonterDescendre` (voir « Écart trouvé »)
- [x] Preuve visible : `Saved/Claude/T05a/` (`build.log`, `tests.log`, `reseau/tests.log`, `suite/tests.log`, `final/`)
- [x] Fusion dans `main` après `git pull`, `git push`, verrou `DT_Sante` levé ; rapport ci-dessous ; une ligne dans `_JOURNAL_COLLAB.md`

## Écart trouvé (pour l'ordinateur d'Ahrmad, pas corrigé ici)



## Rapport (10 lignes maximum)

- **Fait** : composants `UHotPointSante` (santé répliquée, mise à terre, relevé par un allié ou seul, réapparition d'un policier au point de départ, posture couchée chez tout le monde) et `UHotPointArmes` (le couteau : demande du client, vérification et trace sur le serveur, cadence, crime « coup » → chaleur et statut recherché de T04), dans `Source/HotPoint/Weapons/` ; `Data/Sante.csv` + `DT_Sante` (7e table) ; le personnage porte les composants et répond à « E — Relever » (changement minimal dans `Player/`, dossier d'Ahrmad).
- **Preuve** : `Build.bat` code 0 ; `HotPoint.T05a.Tables`, `Couteau` (4 coups = à terre, cadence, portée, mur, +1 de chaleur par coup touché, 0 pour la police), `ATerre` (immobile, relevé par un allié en 5 s à 50, pas par un adversaire, seul après 30 s à 25, policier réapparu après 30 s à 100) et `Reseau` (hôte + invité, 50 ms, 1 % de pertes : le coup de l'invité arrive au serveur, santés écrites chez le client sans effet, 10 demandes = 1 coup, mise à terre et relevé vus des deux côtés en 5,1 s) verts ; `T03.Livrees` vert avec la 7e table.
- **Reste** : rien pour T05a. Hypothèses 1 à 8 de la fiche à valider par le QG (santé après relevé 50 / 25, réapparition au point de départ, bouton gauche).
- **Risques** : `T02c.MonterDescendre` rouge sur `main` à cause du CSV d'Ahrmad (écart ci-dessus) ; `T02c.PanneauAPied` bloqué sur ce PC (table en lecture seule) ; la posture couchée est un simple pivot du mannequin, à remplacer avec le style (TS2).
- **Temps et modèle** : ≈ 1 h 45 (fiche, code, 4 compilations, diagnostic de l'écart), Fable 5.1.
