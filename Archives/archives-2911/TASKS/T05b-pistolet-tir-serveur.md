# T05b — Pistolet, tir vérifié par le serveur malgré le retard

> **Note du 06/11/2026 (décision du créateur ; ajoutée par la session documents)** : le créateur fournira plus tard un **pack d'armes**. Mot pour mot : « Nous avons normalement aussi un pack d'armes que je fournirai plus tard ». Quand il arrivera, les **modèles 3D et les sons des armes** seront pris dans ce pack ; on l'intègre seulement, **sans recherche de provenance** (`AGENTS.md` §7). En attendant, `Content/InfimaGames/ModernGunsBundle` (8 armes 3D, sans son) reste la référence de cette fiche.
> **Règle du créateur (06/11)** : **deux armes portées au plus, couteau compris** (« Modifie cette règle on peut prendre que 2 armes » ; « Couteau compris »). Au départ, couteau et pistolet remplissent les deux places ; touche 1 et touche 2 = les deux armes portées (ce que prévoit déjà cette fiche : 1 = couteau, 2 = pistolet). Une 3e arme ramassée remplace celle en main, qui tombe au sol et que n'importe qui peut ramasser ; le serveur décide de tout (validé par le créateur, 06/11 : « Oui je valide ta proposition »). Détail : `GAME_DESIGN.md` §6.

> Fiche écrite par le Claude Code d'Ibrahim le 22/10/2026 d'après `TASKS/JEU-COMPLET.md` (lot T05b), `GAME_DESIGN.md` §6 (armes, munitions, balles contre les véhicules, « clic gauche : frapper ou tirer ») et §8 (objets illégaux : « le pistolet de départ rangé ne compte pas ; sorti dehors, il compte »), `ARCHITECTURE.md` §2 (le serveur décide), §3 (module Weapons : tirs vérifiés par le serveur malgré le retard) et §9 (Lyra : lecture pour la méthode), `TASKS/_ENCHAINEMENT.md` §2 et §4, la fiche T05a (validée par le QG le 20/10) et le message du QG du 21/10 (T04b transforme le coup de feu en signalement « dès T05b » : T05b diffuse donc le crime `Tir` sur le canal Core, comme T05a le fait pour le coup). Le QG la relit à l'ARRÊT J2.

| Champ | Valeur |
| --- | --- |
| Statut | **terminée côté code (22/10)** : `Build.bat` code 0, 4 tests T05b verts (dont le banc à 2 joueurs : 6 touchés sur 6 sur une cible qui court), suite `HotPoint` sans régression due à T05b ; à relire par le QG à l'ARRÊT J2 |
| Agent | Claude Code d'Ibrahim (ordinateur d'Ibrahim, `C:\Dev\hot-point`) |
| Modèle | Fable 5.1 (session en cours) ; Opus 5.5 sinon |
| Réseau | **Le serveur décide** : l'arme en main, les munitions, le chargeur, le rechargement, chaque tir (cadence, portée, mur, cible), les dégâts, la chaleur et le statut « recherché ». Le client ne fait que **demander** : « je sors le pistolet », « je recharge », « je tire » (avec **l'instant où il a tiré** et **sa visée**). Pour le tir, le serveur **rejoue la position des cibles à l'instant du tir** (le client voit les autres avec un retard : ce qu'il a touché à l'écran doit être touché sur le serveur), puis fait sa propre trace, bloquée par les murs. Banc à 2 joueurs simulés `HotPoint.T05b.Reseau` (retard 50 ms par sens = 100 ms aller-retour, 1 % de pertes, sur `L_Quartier_Proto` comme T05a) : un tir qui touche à l'écran du tireur (cible qui court en travers) touche sur le serveur ; un tir impossible (mur côté serveur) est refusé ; un client qui écrit ses munitions ou sa santé chez lui n'a aucun effet |
| Branche | `agent/collab/T05b-pistolet-tir-serveur` |
| Dépend de | T05a (fusionnée le 19/10, commit ae7db37 ; hypothèses validées par le QG le 20/10) |
| Taille | M (2 à 3 séances) ; arrêt bloquant au-delà de 4 h |

## Objectif

Chaque joueur **réapparaît avec un pistolet** (`GAME_DESIGN.md` §6). Il l'a **rangé** au départ (le couteau est en main, comme en T05a) ; une touche le **sort** : dehors, c'est un objet illégal, il devient **recherché** (§8). Le pistolet fait **12 dégâts**, **3 tirs par seconde**, **chargeur de 12**, **rechargement 1,5 s**, **40 m** de portée, **+2 de chaleur par tir** (acte `TIR_PISTOLET`), **0,5 % de la vie d'une voiture** par balle (point d'accroche pour T02h). Munitions **légères** : **36 au départ**, **plafond 90**, retour à **36 à la réapparition**. Le **tir est vérifié par le serveur malgré le retard** : le client envoie l'instant et la visée, le serveur rejoue la position des cibles à cet instant. **Sans bras ni modèle 3D** : au plus un trait provisoire ; les visuels et les sons sont T05d (Ahrmad). C'est la brique de T05c (mitraillette, mitrailleuse, boîtes de munitions, police IA armée) et de T07b (la police IA ne tire que sur un recherché « armé »).

## À lire avant

- `GAME_DESIGN.md` §6 (tableau des armes : pistolet ; santé « environ 3 s au pistolet » ; munitions limitées ; balles contre les véhicules ; « clic gauche : frapper ou tirer »), §8 (objets illégaux ; un bandit qui tire sur un bandit devient recherché ; la police n'est jamais recherchée).
- `ARCHITECTURE.md` §2 (le serveur décide), §3 (modules Core et Weapons), §6 (CSV), §9 (Lyra : lecture seulement ; Advanced Shooter System : à inventorier).
- Code existant : `Weapons/HotPointArmes.*` (le couteau : demande du client, vérification et trace sur le serveur, cadence, crime `Coup`), `Weapons/HotPointSante.*` (dégâts, mise à terre, réapparition), `Core/HotPointEvenements.h` (`OnObjetIllegalSorti`, `DiffuserObjetIllegalSorti`, `OnCrime`, type `ObjetIllegalSorti` et `Tir` dans `Core/HotPointTypes.h`), `Crime/HotPointCrimes.cpp` (un crime rend recherché, sauf la police), `Heat/HotPointChaleur.cpp` (les points de l'acte du crime ; `ObjetIllegalSorti` sans acte = 0 point), `Data/HotPointLignesJeu.h` (`FHotPointLigneArme`, `FHotPointLigneMunitions`), `Tests/HotPointT05aTest.cpp` (banc solo à temps fixe, banc réseau à 2 joueurs).
- `Docs/Licences/LISTE.md` ligne 12 : Modern Guns Bundle (Infima Games), `Content/InfimaGames/` (hors Git).

## Situation de départ

- `UHotPointArmes` (T05a) connaît une seule arme, le couteau, toujours en main ; `Armes.csv` a déjà la ligne `PISTOLET` (12, 3/s, chargeur 12, 40 m, 1,5 s, `LEGER`, `TIR_PISTOLET`, 0,5 % de véhicule) et `Munitions.csv` la ligne `LEGER` (36, 36, 90) depuis T03. `ChaleurActes.csv` donne 2 points à `TIR_PISTOLET`. Aucun tir n'est codé, aucune munition n'est comptée.
- Core a déjà tout ce qu'il faut : l'événement `OnObjetIllegalSorti` (personne ne le diffuse ni ne l'écoute, à part le test T03), les types de crime `Tir` et `ObjetIllegalSorti`. **Aucun événement ni structure « signalement » de T04b n'existe dans Core** (T04b n'est pas faite chez Ahrmad au `git pull` du 22/10) : T05b diffuse le crime `Tir` sur le canal, T04b l'écoutera. **Aucun événement n'est ajouté à Core.**
- Crime (T04) rend recherché l'auteur de tout crime (sauf la police) ; Heat ajoute les points de l'acte. Un crime `ObjetIllegalSorti` sans acte donne donc le statut recherché **sans chaleur** (ce que le commentaire de `HotPointCrimes.h` prévoit pour T05).
- La vie des voitures n'existe pas (T02h, plus tard sur cet ordinateur) : le pistolet ne peut qu'offrir un **point d'accroche**.
- `Content/InfimaGames/ModernGunsBundle/` ne contient **aucun son** (dossiers `Materials`, `Meshes`, `Textures` seulement, vérifié le 22/10) : pas de son provisoire possible depuis ce pack ; rien n'est repris, `Docs/Licences/LISTE.md` ne change pas.
- Lyra n'est pas installé sur cet ordinateur (`D:\Hot Point\References\` n'existe pas ici) : la méthode est décrite ci-dessous de mémoire (hypothèse 1), à confirmer par le QG ou par une lecture sur le PC d'Ahrmad.

## Plan de Claude Code (écrit avant le code)

1. **Les chiffres propres au tir** dans un nouveau `Data/Tir.csv` (une ligne `TIR`, tableau ci-dessous), structure `FHotPointLigneTir` (`Data/HotPointLignesJeu.h`), 9e table de `HotPointTablesJeu` (`Tir()`, `TrouverTir()`), table livrée `Content/Donnees/DT_Tir` (outil `Atelier.CreerTableTir`, verrou LFS). `Armes.csv` et `Munitions.csv` ne changent pas (leurs tables livrées sont en lecture seule et déjà justes).
2. **L'arme en main et le pistolet rangé / sorti** (`UHotPointArmes`, étendu, une seule classe réglée par `Armes.csv`) : l'arme en main reste `Arme` (répliquée) ; **touche 1 = couteau, touche 2 = pistolet** (hypothèse 2). Le client demande (`ServeurDemandeChoisirArme`), le serveur vérifie (une arme d'`Armes.csv`, à pied, debout) et change. **Sortir une arme à feu** (chargeur > 0 dans le CSV) **dehors** : le serveur diffuse `OnObjetIllegalSorti(joueur, "PISTOLET")` **et** un crime `ObjetIllegalSorti` (sans acte : Crime rend recherché, Heat n'ajoute rien). Revenir au couteau = ranger le pistolet : rien n'est diffusé (le statut reste jusqu'à chaleur 0, §8). « Dehors » : pendant J1, tous les lieux sont traités comme extérieurs tant que T06a n'a pas intégré les volumes intérieurs, fonction `EstDehors()` à brancher plus tard (hypothèse 3).
3. **Les munitions** (serveur seulement, répliquées au propriétaire) : une **réserve** par calibre léger et un **chargeur** : à l'apparition, chargeur plein (12) et réserve = `depart` − 12 = 24, soit 36 balles en tout (hypothèse 4) ; le plafond (90) s'applique à la réserve (`ServeurAjouterMunitions`, pour les boîtes de T05c). **Rechargement** : touche R, ou automatique quand le chargeur est vide au moment de tirer (hypothèse 5) ; dure `rechargement_s` (1,5 s) sur un chronomètre du serveur ; remplit le chargeur depuis la réserve ; changer d'arme l'annule. **Police IA** (un `AAIController` possède le personnage) : munitions illimitées (`GAME_DESIGN.md` §6), la réserve ne baisse pas.
4. **Le tir, vérifié par le serveur malgré le retard** (méthode de Lyra, hypothèse 1) :
   - **Client** (clic gauche, pistolet en main) : il prend ses yeux et son regard (`GetActorEyesViewPoint`), et **l'instant auquel il voit les autres** : `TempsVue` = heure du serveur estimée chez lui (`AGameStateBase::GetServerWorldTimeSeconds`) − `vue_delai_s`. **Corrigé pendant les tests (22/10)** : le plan prévoyait de retirer aussi la moitié du ping, mais la lecture de `GameStateBase.cpp` (`OnRep_ReplicatedWorldTimeSecondsDouble`) montre que l'heure estimée chez le client n'est **pas corrigée du ping** : elle est en retard d'un aller simple, exactement comme la position des autres joueurs chez lui. Retirer le ping en plus faisait rejouer trop loin dans le passé (2 touchés sur 6 au banc) ; avec l'heure estimée telle quelle, 6 sur 6. Il envoie `ServeurDemandeTirer(Oeil, Direction, TempsVue)` (RPC fiable : avec 1 % de pertes, une demande n'est pas perdue, la cadence côté serveur empêche tout abus).
   - **Historique** : sur le serveur, chaque `UHotPointArmes` note à chaque image la position de son personnage (anneau de `historique_s` = 1 s). `PositionA(Temps)` interpole entre deux positions notées.
   - **Serveur** (`ServeurTirer`) : vérifie debout, à pied, pistolet en main, pas en rechargement, cadence (3/s), chargeur > 0 (sinon rechargement automatique et refus) ; **l'œil** : si l'œil envoyé par le client est à plus de `oeil_tolerance_cm` de l'œil connu du serveur, il prend le sien ; **l'instant** : `TempsVue` borné entre maintenant − `rembobinage_max_s` et maintenant (un client ne peut pas tirer « dans le passé » au-delà de 0,3 s, ni dans le futur). Puis deux traces : (a) **le monde** : une ligne depuis l'œil, sur la portée (40 m), qui ignore les personnages : elle donne la distance du premier mur (et, si elle touche un acteur qui porte l'interface `IHotPointCibleBalle`, une voiture) ; (b) **les personnages** : pour chaque personnage debout (pas le tireur), sa **capsule à l'instant `TempsVue`** (position rejouée depuis l'historique, rayon et demi-hauteur de sa capsule) est testée contre le rayon de tir (distance segment à segment ≤ rayon de la capsule + `balle_rayon_cm`). La cible retenue est la plus proche **avant le mur**. Le tir compte dans tous les cas (chargeur − 1, cadence, crime `Tir` avec l'acte `TIR_PISTOLET` : +2 de chaleur **par tir**, touché ou non, §6 ; silencieux = non) ; s'il touche un personnage : `RecevoirDegats(12)` et la victime dans le crime ; s'il touche une voiture : `RecevoirBalle(0,5 % de la vie)` via l'interface (T02h l'implémentera sur la voiture du pack).
   - **Trait provisoire** : un multicast non fiable `MulticastTrait(Debut, Fin)` dessine une ligne de `trait_duree_s` (`DrawDebugLine`, absent du jeu livré) chez tout le monde : le seul visuel de cette tâche. Pas de son (aucun dans le pack).
5. **Le clic gauche** : une seule entrée `ActionPrincipale` : couteau en main → `Frapper` (T05a, inchangé ; `ServeurFrapper` refuse désormais une arme à feu en main) ; pistolet en main → `Tirer`. Le personnage (`Player/`, Ahrmad) **n'est pas modifié** : les touches 1, 2 et R sont branchées par le composant, comme le clic gauche en T05a.
6. **Point d'accroche pour les voitures** : interface `IHotPointCibleBalle` (`Weapons/HotPointCibleBalle.h`) : `RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact)`. T02h la pose sur la voiture du pack ; T05b la teste avec un acteur d'essai.
7. **Tests** (`Tests/HotPointT05bTest.cpp`, un seul fichier, banc de T05a repris) : `Tables` (sans monde), `Pistolet` (monde plat, 60 images/s fixes), `Rembobinage` (monde plat : la cible court, le tir vise là où elle était 0,1 s plus tôt ; avec l'instant juste : touché ; avec « maintenant » : raté ; au-delà de 0,3 s : refusé), `Reseau` (hôte + invité sur `L_Quartier_Proto`). Puis `T03.Livrees` avec la 9e table et la suite `HotPoint` entière. Les personnages posés par les tests sont tenus par un **contrôleur d'IA** (comme les policiers de T07a) : sans contrôleur, un personnage ne bouge pas, même avec les touches simulées (vu pendant les tests). La « voiture » d'essai est un bloc `AHotPointCibleBalleEssai` (`Weapons/`, pas utilisé par le jeu) qui compte les balles reçues.
8. **Ordre** : fiche et journal → CSV, structure, table → interface → composant (arme en main, munitions, historique, tir) → tests → `Build.bat` → tests → rapport → fusion dans `main` après `git pull`.

## Chiffres (CSV)

| Fichier | Ligne / colonne | Valeur | Source |
| --- | --- | --- | --- |
| `Armes.csv` | `PISTOLET` : `degats`, `cadence_par_s`, `chargeur`, `portee_m`, `rechargement_s`, `calibre`, `acte_chaleur`, `silencieux`, `degats_vehicule_pct` | 12, 3, 12, 40, 1,5, `LEGER`, `TIR_PISTOLET`, non, 0,5 | `GAME_DESIGN.md` §6 (déjà là, T03) |
| `ChaleurActes.csv` | `TIR_PISTOLET` | 2 | `GAME_DESIGN.md` §6 (déjà là) |
| `Munitions.csv` | `LEGER` : `depart`, `reapparition`, `plafond` | 36, 36, 90 | `GAME_DESIGN.md` §6 (déjà là) |
| `Joueur.csv` | `sante_max` | 100 → 9 tirs, 3 s au pistolet | `GAME_DESIGN.md` §6 (« environ 3 s ») |
| `Tir.csv` (nouveau, ligne `TIR`) | `historique_s` | 1 | **hypothèse** : une seconde de positions gardées par personnage |
| | `rembobinage_max_s` | 0,3 | **hypothèse** : au-delà, le tir est rejoué à 0,3 s (un ping de 600 ms n'est pas un cas à servir) |
| | `vue_delai_s` | 0 | **hypothèse** : réglage fin de l'instant de vue (retiré à l'heure du serveur estimée chez le client, déjà en retard d'un aller simple) ; mesuré au banc : rembobinage de 150 à 165 ms pour un ping de 134 ms, 6 touchés sur 6 ; un chiffre négatif rejoue moins loin |
| | `oeil_tolerance_cm` | 150 | **hypothèse** : écart admis entre l'œil envoyé par le client et l'œil connu du serveur (prédiction du déplacement) |
| | `balle_rayon_cm` | 5 | **hypothèse** : épaisseur du tir (une balle, pas une lame : le couteau garde `coup_rayon_cm` = 20) |
| | `trait_duree_s` | 0,15 | **hypothèse** : durée du trait provisoire |
| | `rechargement_auto` | oui | **hypothèse 5** |

## Règles

- Serveur décideur ; le client demande, l'état revient par la réplication. Façon de coder libre (C++, Blueprint ou autre) ; un Blueprint modifié se verrouille (`git lfs lock`).
- Pas de sang (`GAME_DESIGN.md` §6 et §13) : aucun effet visuel à l'impact ; le trait provisoire est une ligne de débogage, absente du jeu livré.
- **Un tir est un crime** `Tir` (acte `TIR_PISTOLET`, +2 de chaleur par tir, touché ou non) : un **bandit** devient recherché, même en tirant sur un bandit (§8) ; un **policier** qui tire n'a ni chaleur ni statut (Crime et Heat ignorent la police, déjà vrai en T04).
- **Sortir le pistolet dehors** = crime `ObjetIllegalSorti` (statut recherché, 0 point de chaleur) + événement `OnObjetIllegalSorti`. **Rangé, il ne compte pas** ; au départ il est rangé. La police qui sort son arme n'est pas recherchée (Crime).
- Un joueur **à terre** ne tire pas, ne change pas d'arme, ne recharge pas, et ne reçoit plus de balles (déjà à zéro). Un joueur **en voiture** ne tire pas, ne change pas d'arme (hypothèse 6 ; la règle de T05a pour le couteau est étendue).
- Un tir **passe à travers rien** : le premier mur arrête la balle ; un personnage ou une voiture derrière un mur n'est pas touché.
- Un test n'écrit jamais de `.uasset`, de `.umap` ni de CSV de `Data/` (règle du 20/10) ; `L_Quartier_Proto` est lue, jamais écrite (mode de jeu remis après le banc, comme T05a).
- Fichiers `.uasset` : seulement `Content/Donnees/DT_Tir.uasset` (nouveau), verrouillé (`git lfs lock`) tant que la branche n'est pas fusionnée et poussée.

## Hypothèses à valider par le QG

> **Validées le 07/11 par le créateur** (avec l'avis du QG) : les 10, sauf la 6 (confirmée : pas de tir en voiture) et la 9 (corrigée, ci-dessous).

1. **Méthode de Lyra** (décrite de mémoire, Lyra n'étant pas sur cet ordinateur) : dans Lyra, le client fait sa visée et envoie au serveur des « données de cible » (ce qu'il a touché, avec l'instant) ; le serveur vérifie et applique, et confirme ou non les touches au client. Chez nous : le client envoie **l'instant où il voit les autres** (son heure du serveur estimée, voir le plan, point 4) et **sa visée** ; le serveur **rejoue la position des cibles à cet instant** à partir d'un historique d'une seconde, et fait **sa propre trace** (il ne croit pas la touche du client). Le rembobinage est borné à **0,3 s**. Mesuré au banc (ping 134 ms, cible à 5 à 6 m/s en travers, visée au centre) : 6 touchés sur 6 avec le rembobinage (150 à 165 ms), 2 sur 6 avec un rembobinage faux de 40 ms de plus.
2. **Touches** : **1** = couteau, **2** = pistolet, **R** = recharger, clic gauche = frapper ou tirer (`GAME_DESIGN.md` §6). Aucune touche n'est fixée par les documents pour le changement d'arme et le rechargement.
3. **Dehors** : en J1, tous les espaces sont traités comme extérieurs tant que T06a n'a pas intégré les volumes intérieurs ; `UHotPointArmes::EstDehors()` renvoie vrai et sera branché sur les lieux de T06a.
4. **36 munitions au départ = chargeur plein (12) + réserve de 24** (trois chargeurs) ; le **plafond de 90** vaut pour la réserve (ce qu'on porte en plus de l'arme). À la réapparition, même chose (`reapparition` = `depart` = 36 ; le composant lit `depart` à chaque nouveau personnage, la distinction viendra avec l'arrestation de T08a si le QG sépare les deux valeurs).
5. **Rechargement automatique** quand on tire chargeur vide (le tir est refusé, le rechargement démarre) ; R recharge à tout moment si le chargeur n'est pas plein et que la réserve n'est pas vide ; changer d'arme annule un rechargement en cours.
6. **En voiture** : ni tir, ni changement d'arme (comme le couteau en T05a). **Décidé par le créateur le 07/11 : pas de tir en voiture** (`GAME_DESIGN.md` §6).
7. **Police IA** : munitions illimitées (§6) reconnues par le contrôleur (`AAIController`) ; le policier humain se réarme plus tard (coffre, commissariat : T05c ou version 1).
8. **Balle contre une voiture** : 0,5 % de la vie par balle, remis à la voiture par l'interface `IHotPointCibleBalle` ; tant que T02h n'est pas faite, aucune voiture ne la porte : la balle s'arrête sur la carrosserie sans effet.
9. **L'œil envoyé par le client** sert à la trace, **sans limite de distance** (corrigé par le créateur le 07/11 : la limite de 1,5 m est retirée ; un anti-triche existant, trouvé sur GitHub, sera branché : `GAME_DESIGN.md` §12).
10. **Un tir raté compte quand même** : chargeur − 1, +2 de chaleur, crime `Tir` (le coup de feu s'entend : signalement de T04b), aucune victime.

## Fichiers autorisés

- `Source/HotPoint/Weapons/` (`HotPointArmes.h/.cpp` étendus, `HotPointCibleBalle.h` nouveau, `HotPointCibleBalleEssai.h` nouveau : la cible d'essai des tests), `Source/HotPoint/Data/` (structure `FHotPointLigneTir`, 9e table), `Source/HotPoint/Tests/HotPointT05bTest.cpp` (nouveau)
- `Source/HotPoint/Tests/HotPointT03Test.cpp` (fichier de T03, Ahrmad) : **changement minimal** signalé, la 9e table `Tir` (1 ligne) ajoutée à la liste attendue, comme T05a et T07a l'ont fait pour `Sante` et `Police`.
- `Data/Tir.csv` (nouveau) ; `Content/Donnees/DT_Tir.uasset` (nouveau, verrou LFS)
- Cette fiche, `TASKS/_JOURNAL_COLLAB.md`, `Saved/Claude/T05b/` (hors Git)

## Fichiers interdits

- Tout autre `.uasset` / `.umap` ; `Data/Armes.csv`, `Data/Munitions.csv`, `Data/ChaleurActes.csv`, `Data/Joueur.csv` (inchangés) ; `Player/`, `Crime/`, `Heat/`, `Prison/`, `Vehicles/` (hors `Degats/` et `Sirene/`), `Tools/` (ordinateur d'Ahrmad) ; `Core/` (rien à y ajouter) ; les documents de règles ; `Docs/Licences/LISTE.md` (rien repris).

## Interfaces utilisées ou fournies

- **Utilisées (Core)** : `UHotPointEvenements::DiffuserObjetIllegalSorti`, `DiffuserCrime` (types `ObjetIllegalSorti` et `Tir`), `AHotPointEtatJoueur` (camp). **Aucun ajout à Core.**
- **Fournies (Weapons)** : `UHotPointArmes::ChoisirArme(FName)`, `Tirer()`, `Recharger()`, `ServeurChoisirArme`, `ServeurTirer(Oeil, Direction, TempsVue)`, `ServeurRecharger`, `ServeurAjouterMunitions(Calibre, Nombre)` (boîtes de T05c), `GetChargeur()`, `GetReserve()`, `EstEnRechargement()`, `EstArmeAFeu()`, `PositionA(Temps)` (historique) ; interface `IHotPointCibleBalle::RecevoirBalle` (T02h).
- **Pour T07b** : la police IA appelle `ServeurChoisirArme(PISTOLET)` puis `ServeurTirer` avec ses propres yeux et « maintenant » (pas de retard pour une IA) ; T05c y mettra la mitraillette et la mitrailleuse selon le palier.

## En-têtes 5.8 vérifiés (chemins depuis `C:\Program Files\Epic Games\UE_5.8\Engine\Source\Runtime\`)

- `Engine/Classes/GameFramework/GameStateBase.h` : `GetServerWorldTimeSeconds()` (ligne 72) : l'heure du serveur estimée chez le client.
- `Engine/Private/GameStateBase.cpp` : `OnRep_ReplicatedWorldTimeSecondsDouble` (164 à 194) : l'heure du serveur estimée chez le client = heure reçue − heure locale, **sans correction du ping** (d'où le calcul de `TempsVue` ci-dessus) ; `ServerWorldTimeSecondsUpdateFrequency` = 0,1 s (36).
- `Engine/Classes/GameFramework/PlayerState.h` : `GetPingInMilliseconds()` (351) : lu seulement par le test réseau, pour écrire le ping dans le journal (`Engine/Private/NetConnection.cpp` 3135 : le ping est mesuré sur les accusés de réception et donné au `PlayerState`).
- `Engine/Private/Components/CharacterMovementComponent.cpp` (1750) : un personnage sans contrôleur ne bouge pas (sauf `bRunPhysicsWithNoController`) : les tests donnent un `AAIController` aux personnages posés.
- `Engine/Classes/Engine/World.h` : `LineTraceSingleByChannel` (2161) pour le mur et les voitures, `SweepSingleByChannel` (2286, déjà utilisé par le couteau), `GetTimeSeconds` (2847), `GetGameState<>` (3891).
- `Core/Public/Math/UnrealMathUtility.h` : `SegmentDistToSegmentSafe` (2054) : distance entre le rayon de tir et l'axe de la capsule rejouée.
- `Engine/Classes/Components/CapsuleComponent.h` : `GetScaledCapsuleRadius` (99), `GetScaledCapsuleHalfHeight` (106).
- `Engine/Public/DrawDebugHelpers.h` : `DrawDebugLine` (22 ; vide dans le jeu livré, 185) : le trait provisoire.
- `Engine/Public/Net/UnrealNetwork.h` : `DOREPLIFETIME_CONDITION` (277) avec `COND_OwnerOnly` : chargeur, réserve et rechargement répliqués au propriétaire seulement.
- `Engine/Classes/Components/ActorComponent.h` : `TickComponent` (976), `SetComponentTickEnabled` (1002) : l'historique des positions, sur le serveur seulement.
- `Engine/Classes/GameFramework/Pawn.h` : `GetController()` (264), `ReceiveRestartedDelegate` (32, déjà utilisé par T05a pour brancher les touches).
- `AIModule/Classes/AIController.h` : `AAIController` (87) : reconnaître un policier IA (munitions illimitées).
- `InputCore/Classes/InputCoreTypes.h` : `EKeys::One` (384), `EKeys::Two` (385), `EKeys::R` (411).
- `CoreUObject/Public/UObject/Interface.h` : `UINTERFACE` (17) ; `CoreUObject/Public/UObject/Class.h` : `ImplementsInterface` (4716) : l'interface des cibles de balles.
- `Public/TimerManager.h` : `SetTimer` (167, déjà utilisé par T05a) : le rechargement.

## Terminé quand

- [x] `Data/Tir.csv`, structure, 9e table, `DT_Tir` créée (outil `Atelier.CreerTableTir`), `HotPoint.T03.Livrees` vert
- [x] `Build.bat` code 0 sur ce PC (57 s, puis 30 s)
- [x] `HotPoint.T05b.Tables`, `Pistolet`, `Rembobinage` verts ; `HotPoint.T05b.Reseau` vert (sans écran)
- [x] `HotPoint.T05a.*` (4) et `HotPoint.T07a.*` (6) toujours verts ; suite `HotPoint` sans écran : **107 tests, 101 verts, 6 rouges sans lien avec T05b** (voir « Rouges de la suite »)
- [x] Preuve visible : `Saved/Claude/T05b/` (`build.log`, `tests.log` : les 4 tests T05b avec le journal détaillé des tirs, `table/`, `suite/tests.log` et `suite/resume.txt`)
- [x] Fusion dans `main` après `git pull`, `git push`, verrou `DT_Tir` levé ; rapport ci-dessous ; une ligne dans `_JOURNAL_COLLAB.md`

## Rouges de la suite (22/10, aucun lié à T05b : aucun ne met un personnage ni une arme en jeu)

- `T02c.PanneauAPied` (table `DT_Joueur` en lecture seule sur ce PC) et `T02c.MonterDescendre` (0-100 en 3,8 s dans `Vehicules.csv`, sol d'essai trop court) : connus depuis T05a, fichiers d'Ahrmad.
- `TM1.Ville` : 29 points de trottoir isolés, critère à revoir par le QG (fiche T07a, suite du 22/10).
- 

## Rapport (10 lignes maximum)

- **Fait** : `UHotPointArmes` étendu (une seule classe, `Armes.csv`) : arme en main répliquée (1 = couteau, 2 = pistolet, R = recharger, clic gauche = frapper ou tirer) ; sortir le pistolet dehors = `OnObjetIllegalSorti` + crime `ObjetIllegalSorti` (recherché, 0 chaleur), rangé = rien ; munitions légères (chargeur 12 + réserve 24 = 36, plafond 90, `ServeurAjouterMunitions` pour les boîtes de T05c), rechargement 1,5 s (R ou automatique), police IA illimitée ; **tir vérifié par le serveur** : le client envoie yeux, visée et l'instant où il voit les autres, le serveur garde 1 s de positions par personnage, rejoue les capsules à cet instant (borné à 0,3 s), trace le monde (le premier mur arrête la balle), applique 12 dégâts, crime `Tir` (+2 par tir, touché ou non), balle sur une voiture par l'interface `IHotPointCibleBalle` (0,5 %, pour T02h) ; trait provisoire (ligne de débogage). `Data/Tir.csv` + `DT_Tir` (9e table).
- **Preuve** : `Build.bat` code 0 ; `HotPoint.T05b.Tables`, `Pistolet` (sortie = recherché, 12 tirs = 24 de chaleur, cadence, portée, mur, voiture d'essai 0,5 %, chargeur vide → rechargement, R, plafond 90, police sans chaleur, police IA illimitée, à terre), `Rembobinage` (cible à 6 m/s : instant juste touché, « maintenant » raté, 0,5 s borné à 0,3 raté, futur ramené à maintenant, œil menteur remplacé) et `Reseau` (50 ms par sens, 1 % de pertes : pistolet sorti → recherché sur le serveur ; tir de l'invité → −12 sur le serveur et chez lui ; triche sans effet ; mur côté serveur refuse ; hôte qui court : **6 touchés sur 6**, rembobinage 150 à 165 ms pour un ping de 134 ms) verts ; `T03.Livrees` vert avec la 9e table ; suite : 101 verts sur 107.
- **Reste** : rien pour T05b. Hypothèses 1 à 10 à valider par le QG. Pour T07b : `ServeurChoisirArme(PISTOLET)` + `ServeurTirer(yeux, regard, maintenant)` ; pour T02h : implémenter `IHotPointCibleBalle` sur la voiture du pack ; pour T05c : mitraillette et mitrailleuse dans la même classe (rafales, stock lourd).
- **Risques** : l'instant de vue repose sur l'heure du serveur estimée chez le client (non corrigée du ping par Unreal) : si Epic change ce calcul, `vue_delai_s` est là pour recaler ; pas de son de tir (aucun dans le pack Modern Guns) ; le changement minimal dans `Tests/HotPointT03Test.cpp` (fichier d'Ahrmad : 9e table attendue) ; 3 tests de conduite rouges à confirmer par Ahrmad (ci-dessus).
- **Temps et modèle** : ≈ 2 h 30 (fiche, code, 3 compilations, 2 tours de tests, suite complète de 20 min), Fable 5.1.
