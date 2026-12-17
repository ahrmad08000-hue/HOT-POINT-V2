# Mission de Codex : remplacer le joueur à pied (tir, armes, déplacement) par le nouveau système du créateur

> Décision du créateur, 13/12/2026 : le pack `RPG_Engine` (base actuelle du joueur à pied) est remplacé par un nouveau système qu'il fournit, qui contient déjà le multijoueur. Codex fait ce remplacement. Fiche écrite par la session Claude Code de la migration 5.9, d'après l'état du dépôt au 13/12 ; elle ne crée aucune règle : celles qui s'appliquent sont citées avec leur source.

## 1. Le but

Le joueur à pied du jeu (déplacement, saut, visée, armes, tir, rechargement) passe du pack `RPG_Engine` au **nouveau système du créateur**. À la fin :
- le jeu se lance par `Tools\Jouer.bat` avec le nouveau joueur, sur la Ville Neuve ;
- **toutes les règles déjà faites marchent encore avec lui** (liste au §3) ;
- le serveur décide toujours de tout (règle « Multijoueur d'abord », `CLAUDE.md`) ;
- le créateur note la sensation sur 20 (tir, déplacement, saut).

**Hors mission** : la conduite (`Plugins/DriftVehicleKit`, notée 20/20 et gelée), la ville, les voitures, l'interface en dehors des écrans du joueur.

## 2. Ce qui existe aujourd'hui (à lire avant de toucher)

- **Le pack actuel** : `Content/RPG_Engine/` (3,9 Go, sur le PC du créateur, **hors dépôt**). Son animation vient du motion matching d'Epic (`ABP_SandboxCharacter`).
- **Notre code branché dessus** : 28 fichiers de `Source/HotPoint/`, surtout `Player/HotPointJoueurPack.cpp` / `.h` (5 208 lignes). Les autres : `Player/` (ATerrePack, Touches, BancJoueur, CorpsEssai), `ModeleArme/`, `Weapons/HotPointSante.cpp`, `Equipement/HotPointPriseGilet.cpp`, `Sac/HotPointSac.cpp`, `Prison/HotPointSoins.cpp`, `Reseau/HotPointPiloteReseau.*`, `Personnages/HotPointApparenceEtat.cpp`, `UI/` (InterfaceJeu, MenuPause, MenusPack, essai TU1), essais `Tests/HotPointL02*`, `Player/Tests/HotPointTJ1ChaleurTest.cpp`, `ModeleArme/Tests/HotPointTR1ModeleArmeTest.cpp`. Liste exacte : `grep -rl "JoueurPack\|RPG_Engine\|BP_RPG" Source`.
- **Les chiffres** : `Data/Armes*.csv`, `Tir.csv`, `TirTete*.csv`, `Sante.csv`, `ModeleArme*.csv`, `Indices_Armes.csv`, `PortesServeurPack.csv` (liste blanche des appels « - Server » du pack actuel).
- **L'historique du joueur** : `TASKS/TJ1-joueur-rpg-engine.md`, `TASKS/GRILLE-arme-visee-deplacement.md` (65 paramètres), `TASKS/RECHERCHE-arme-fps-1511.md`, `TASKS/AUDIT-joueur-etat-1511.md`, fiche 02 de `TASKS/PRODUCTION-AAA/`. Notes du créateur : `Docs/Passation/memoire-claude/createur-verdict-conduite-style.md`, `hotpoint-joueur-vue-arme-1511.md`, `hotpoint-joueur-reseau-1511.md`.

## 3. Ce qui doit marcher encore à la fin (tout est vert aujourd'hui)

Tir décidé par le serveur (dégâts, chargeur, recharge, dispersion, file de tirs, retard compensé, tête ×1,25) ; client tricheur refusé ; une seule vie, à terre 2 min 30, relever, abandonner, mort, réanimation chez les médecins ; armure (gilet pris à un policier), soins ; plaquage, menottes, délivrance, se rendre, arrestation ; sac et perte de tout à la mort (poche sûre gardée) ; vol d'une voiture garée (la police ne vole pas), monter et descendre des voitures ; écrans d'état (à terre, menotté…), vies, réapparition et écran « Retour en jeu ».

**Les essais qui le prouvent** :
- automatiques : `Tools/lancer_tests.ps1 -Filtre <filtre> -Dossier <d>` avec `HotPoint.L02`, `HotPoint.JoueurPack`, `HotPoint.TL1`, `HotPoint.TR1`, `HotPoint.T06a`, `HotPoint.L03`, `HotPoint.TU1` (relevé de référence 5.9 : `Docs/Migration-5.9/tache6_essais.md`, 368 verts sur 373, rouges expliqués) ;
- réseau (serveur dédié + 2 clients, 100 ms / 1 %) : `Tools/joueur/essai_serveur_dedie.ps1 -Deroule <x> -Retard 100 -Pertes 1 -Port 17777`, bilan `python -I -B Tools/joueur/bilan_<x>.py <dossier>`, pour `tir`, `chargeur`, `rafales`, `dispersion`, `degats`, `tete`, `tricheur`, `unevie`, `aterre`, `perte`, `menottes`, `plaquage`, `reanimation`, `gilet`, `soins`, `sac`, `vol`, `reception` (réglages par déroulé : `tache6_essais.md`). La règle du créateur, toujours en vigueur : essai réseau automatique à chaque changement de tir, d'arrestation ou de police (`CLAUDE.md`).

## 4. Comment travailler (règles existantes, avec leur source)

- **Lire d'abord** : `README.md`, `ETAT-DU-PROJET.md`, `CLAUDE.md`, `AGENTS.md`, `TASKS/CONSIGNE.md`.
- **Le pack du créateur** : on l'intègre, c'est tout ; interdit de chercher sa provenance, d'ouvrir ses `.rar`, de suivre ses liens, de lire ses licences ; l'original n'est jamais modifié, on travaille sur une copie ; dossier ajouté à `.gitignore` ; contrôle du mot interdit `python -I -B Tools/nettoyage/nettoyer_pack.py <dossier>` (`CLAUDE.md`, `TASKS/CONSIGNE.md`). Un pack nouveau arrive d'abord dans `D:\Hot Point\A_trier\` (`TASKS/CONSIGNE.md`).
- **Se renseigner avant de faire** : méthode et sources écrites dans la fiche, une seule mise en œuvre, mesure ; pas d'essais à tâtons (`CLAUDE.md`). Une base par système (`ARCHITECTURE.md` §5) : à la fin, un seul joueur à pied dans le jeu.
- **« Fait »** = essai automatique vert ET preuve regardée ; dire ce qui n'est pas vérifié (`AGENTS.md` §8).
- **Unreal 5.9** (`C:\Users\Ahramd\Epic Games\UE_5.9`) : un seul Unreal à la fois, file `D:\Hot Point\HorsProjet\FILE-UNREAL.md` (ligne de début et de fin) ; compilation éditeur fermé ; une classe Unreal se vérifie dans les en-têtes 5.9, chemin cité (`CLAUDE.md`).
- **Git** : dépôt `ahrmad08000-hue/HOT-POINT-V2`. Travailler sur une branche à soi partie de `origin/main` (par exemple `agent/codex/nouveau-joueur`) ; la copie de travail `D:\Hot Point\Codex-P1-P5-59` porte encore l'ancien historique (repartir du nouveau dépôt). Petits commits en français ; jamais de `push --force` sur `main` ; aucun fichier non suivi par Git effacé : on le déplace en quarantaine dans `D:\Hot Point\HorsProjet\` (`AGENTS.md` §7). Le pack `RPG_Engine` n'est retiré du projet qu'une fois le nouveau joueur vert partout, et par la quarantaine.
- **Parler au créateur** : français simple, court, chaque message finit par « Ce que vous devez faire » (`CLAUDE.md`).

## 5. Ordre proposé

1. Lire le nouveau système : ce qu'il fait en réseau (qui décide des tirs, des dégâts, du déplacement : serveur ou client ?), ses classes, ses entrées. Écrire dans cette fiche le tableau « fonction de notre jeu → où elle se branche dans le nouveau système ».
2. Faire la liste des points où le nouveau système laisse le client décider, et dire comment le serveur reprendra la main (comme `PortesServeurPack.csv` pour l'ancien).
3. Brancher le nouveau personnage et rebrancher nos règles (§3), une famille à la fois, essais du §3 à chaque étape.
4. Faire jouer le créateur : note sur 20 du tir, du déplacement et du saut.
5. Retirer l'ancien pack par la quarantaine ; mettre à jour `ETAT-DU-PROJET.md` et `TASKS/_JOURNAL.md`.

## 6. Première étape du 13/12/2026 — qui décide en réseau ?

**Le serveur ne décide pas de tout.** Sur les armes à feu examinées, le PC du tireur choisit qui il touche et combien de points enlever. Le serveur applique ce résultat. Unreal contrôle le déplacement ordinaire, mais le pack laisse aussi passer une vitesse, un déplacement et une position proposés par le joueur.

Lecture locale des graphes de `Content/MultiplayerFPSKIT/Blueprints` et des fonctions compilées des Blueprints, sans lancer le pack. Les numéros ci-dessous sont les indices d'export des fichiers reçus. Ils permettent de retrouver les liaisons contrôlées avant tout nouvel enregistrement.

| Action | Preuve dans le pack fourni | Décision pour POINT CHAUD |
|---|---|---|
| Tir et rafales | `BP_BaseCharacter` 905 → 411, `IA_Shoot` appelle `BeginFire` côté joueur. 829 → 384 lance `Fire` de l'objet tenu. `BP_BaseAutomaticWeapon` et `BP_BaseShotgun` passent à `AC_Hitscan.BeginFire` puis `Trigger` en local. | Le PC joue le geste immédiatement. Le serveur refait et juge chaque tir. |
| Cible et dégâts | Dans `AC_Hitscan`, les deux graphes d'effets envoient `HitActor` et le choix tête/corps à `ROS_ApplyDamage` (202, 234). Dans le personnage, 828 → 405 relie directement cible, montant, auteur et cause à `ApplyDamage`. Aucun recalcul entre les deux. `ReceiveAnyDamage` réduit ensuite `Health` (920 → 1735 → 1691). | Couper cette voie et la mort du pack. Seul un impact validé par le serveur modifie la santé. |
| Chargeur et recharge | `IA_Reload` (895 → 576) appelle `AC_Hitscan.Reload`. Les branches locales changent `AmmoCount` et `MaxAmmo`. Les appels d'animation ne vérifient pas les réserves. | Le serveur tient les deux comptes et le délai. L'animation lit son résultat. |
| Marche et saut | `BP_BaseCharacter` dérive de `Character`. `IA_Move` → `AddMovementInput` (626, 624), `IA_Jump` → `Jump` / `StopJumping` (390, 651). Le mouvement standard est prévu localement, simulé et corrigé par le serveur. | Conserver ce fonctionnement et tester les corrections sur serveur dédié. |
| Exceptions au déplacement | `ROS_SetWalkSpeed` → `MT_SetWalkSpeed` → `MaxWalkSpeed` (821 → 485, 872 → 1696). La glissade relaie un décalage par `ROS_ActorOffset` → `MT_ActorOffset` → `K2_AddActorWorldOffset` (869, 866, 491). `Load_Transform` → `K2_SetActorTransform` (800 → 680). | Refuser les trois entrées brutes. Le serveur détermine vitesse, distance autorisée et lieu de retour. La sauvegarde locale ne replace jamais un joueur en ligne. |

**Contrôle des appels.** Les fonctions compilées indiquent 33 appels vers le serveur sur `BP_BaseCharacter` et 2 sur `PC_Controller_MP`. Ce décompte concerne ces deux classes. Le nom seul ne suffit pas, par exemple `ROS_Slide` est local. Le filtre actuel `Reseau/HotPointPiloteReseau.h:29` et `.cpp:111` ne couvre que `/Game/RPG_Engine/`. Avant activation, couvrir aussi `/Game/MultiplayerFPSKIT/` et toute classe adaptée. Refus par défaut, autorisations distinctes par classe et fonction, aucune reprise automatique de `PortesServeurPack.csv`. Tester également les appels locaux sur l'hôte.

- Camp, équipement et présence en jeu restent dans les règles de partie. Remplacer les demandes directes de création, de destruction et d'inscription dans les listes de joueurs par les actions autorisées du jeu.
- Pour `ROS_Aim`, `ROS_Run*`, `ROS_IsCrouched` et les postures, recevoir la demande puis vérifier l'état du joueur. Conserver les états durables sur le serveur. Diffuser les effets et les animations après validation, sans leur donner le pouvoir de modifier les règles.
- Lors des essais, vérifier qu'une demande refusée laisse position, santé, sac, équipe et munitions inchangés. Pour un tir honnête, exiger un seul décompte, aucune perte et aucun double dégât. Vérifier un retour en voiture et une arrivée tardive avec les mêmes états sur les deux écrans.

## 7. Tableau de branchement prévu

Une seule base à pied, la copie du nouveau personnage. Les noms C++ ci-dessous repèrent le code à conserver ou à adapter dans `Source/HotPoint/`. Les raccords ne sont pas encore réalisés.

| Fonction de notre jeu | Entrée ou élément du nouveau joueur | Raccord à réaliser |
|---|---|---|
| Lancement, camps, apparition | `BP_BaseCharacter` et apparences d'équipe | Dans `Tools/Jouer.bat:51`, garder Ville Neuve et le titre, remplacer le mode **et** l'instance RPG. Adapter `AHotPointJeuGameMode`, son pion par défaut et `AHotPointControleurJoueur` qui attendent le prototype. Garder `AHotPointEtatJoueur`. Écarter le salon, le score, `ROS_SelectTeam` et `ROS_LoadoutData` de la démo. |
| Présence du joueur, retour de voiture et réapparition | Prise de contrôle de `BP_BaseCharacter` | Remplacer le test du nom RPG de `EstPionDeLaBase` et les lectures de `ComposantDeLaBase`. Reprendre la pose des composants de `UHotPointJoueurPackSysteme::Tick` (4630–4800) une seule fois par pion. Rétablir les commandes à chaque reprise. |
| Touches, regard et caméra | `IMC_Player`, `IA_Look`, `IA_FreeLook`, `IA_Menu` | Adapter `HotPointTouches`, `UHotPointRegardModifier`, `HotPointReglages` et `UHotPointChampDeVision`. Garder sensibilité, inversion, champ de vision et vues. Vérifier la vue de dos et les tenues avec `HotPointApparenceEtat`. |
| Marche, course, position basse, saut, réception et franchissement | `IA_Move`, `IA_Run`, `IA_Crouch`, `IA_Jump`, `OnLanded`, `CharacterMovement` | `UHotPointEnduranceJoueur`, `PeutCourir`, `PeutAgir`, `SuivreDoubleSaut`, `SuivreFranchissement`. Contrôler aussi les états immobilisés et l'endurance côté serveur. |
| Visée, recul, réticule | `IA_Aim`, `Aim`, `IA_LeanLeft/Right`, `AC_ProceduralRecoil` | `UHotPointTireurPersonnage` lit la posture et le regard. `UHotPointTirModele::ReticuleDeg` pilote le réticule. Un seul recul visuel. Le serveur borne l'origine du tir. |
| Équiper, ranger, changer d'arme | `IA_PrimarySlot`, `IA_SecondarySlot`, `IA_MouseWheel`, `SwapWeapon`, `SpawnedItem` | Associer chaque objet autorisé à sa ligne `Armes` et `ModeleArme`. Le serveur vérifie le sac et l'emplacement. Retirer les créations libres `ROS_SpawnItem*`, `ROS_Granade` et les destructions `ROS_Destroy*`. |
| Tir, cadence, rafales, dispersion et retard | `IA_Shoot`, `IA_FireMode`, `BeginFire` / `StopFire` | Raccorder le joueur, même si l'action vient de l'arme, à `TirerLocal` → `ServeurRecevoir` → `OnTirServeur` → `ServeurTirerDuModele` → `ServeurTirer`. Garder file de tirs, historique et obstacles. Pas de second tir par l'ancienne annonce. |
| Chargeur, réserve et rechargement | `IA_Reload`, `PlayReloadAnim`, affichage de `AC_Hitscan` | `UHotPointMunitionsJoueur::ServerRecharger`, `ServeurDemanderRecharge`, `ServeurSuivre` et `ServeurTirer`. Une munition par coup, même avec plusieurs plombs. Interrompre au changement d'arme. |
| Impacts, tête, voitures et chaleur | Effets visuels de `AC_Hitscan` et confirmation de touche | `FHotPointTete` et `Data/TirTete.csv` (×1,25 usuel, précision ×1,5, pompe ×1), `UHotPointSante::RecevoirDegats`, `IHotPointCibleBalle`, `ClientMarqueTouche`. Conserver le moteur cassé et `DeclarerTirSur` pour une seule hausse de chaleur par rafale. |
| Vie unique, gilet et soins | Corps de `BP_BaseCharacter`, `IA_Interact` et touches de soins | `UHotPointSante` seule, `UHotPointArmure`, `UHotPointPriseGilet`, `UHotPointSoins`. Gilet de service selon le camp, prise sur policier selon les règles. Écarter les compteurs concurrents de `AC_HealthStamina`. |
| À terre 2 min 30, relever, abandonner, mourir | Posture du personnage et commandes maintenues | `UHotPointBlessure`, `UHotPointATerrePack`, `ServeurRelever`, `ServeurAbandonner`, `SurMortDuJoueur`. Bloquer tir, saut et interactions incompatibles. |
| Plaquer, menotter, délivrer, se rendre et arrêter | Interaction contextuelle et touches POINT CHAUD | `UHotPointATerrePack` sélectionne le geste, `UHotPointArrestation` et `UHotPointPrison` le valident. `SurArrestationConfirmee` compte une seule perte de vie. |
| Sac, perte et poche sûre | Interaction avec les objets et équipement visible | `UHotPointSac` et `PerdreUneVie` gèrent chute ou saisie, munitions et gilet selon le camp. Garder la poche sûre du voleur et rétablir le kit au retour. |
| Vol, montée et descente | `IA_Interact` redirigée avant `AC_Interaction` | `UHotPointConduitePack` contrôle distance, occupation, durée et camp. Police interdite de vol. Masquer corps et équipement, restituer caméra et commandes à pied à la sortie. Conduite gelée. |
| Médecins, vies et réapparition | Reprise du même personnage ou possession du suivant | `UHotPointReanimation`, `UHotPointViesPartie`, `UHotPointReapparitionPartie`, `SurReapparitionPartie` et `RemettreSurPied`. Respecter le lieu du médecin ou le point sûr et la santé de retour. |
| Écrans du joueur et pause | Remplacer `Create HUD` et les écrans de mort de la démo | Conserver `HotPointInterfaceJeu`, `HotPointMenuPause` et adapter `HotPointMenusPack` pour les états, vies, munitions, réserve et « Retour en jeu ». Vérifier aussi chez un joueur qui rejoint en cours de partie. |

## 8. Méthode, preuves et suite

Skills utilisés

- `ue-networking` — suivi des demandes de tir et de déplacement jusqu'à la décision du serveur (§6).
- `ue-networking-replication` — distinction entre exécution locale, client, serveur et diffusion des effets à partir des fonctions compilées (§6).
- `ue-mcp` — éditeur 5.9 isolé sur le port local 18765, lecture avant écriture, vérification des broches et des propriétés, compilation et sauvegarde des trois fichiers de la copie.

**Preuves locales**
- Références locales sous `UE_5.9/Engine/Source/Runtime/` — `CoreUObject/Public/UObject/Script.h:144–162`, `Engine/Classes/GameFramework/Character.h:378,829`, `CharacterMovementComponent.h:2398–2448,2617`, `Actor.h:1756,1800` et `Engine/Classes/Kismet/GameplayStatics.h:506`. Règles de jeu aux §6, 12 et 18 de `GAME_DESIGN.md`. La décision du 13/12 remplace le choix de pack encore inscrit dans `ARCHITECTURE.md` §5.
- Vérification dans l'éditeur de la copie — `BlueprintToolset.GetNodeInfos` sur 16 nœuds, dont les liaisons directes des dégâts, de la vitesse, du décalage et du placement. Les valeurs par défaut de `BP_BaseCharacter` activent la réplication du personnage et du mouvement. Les options qui ignorent les corrections ou donnent la position au client sont désactivées. Relevé enregistré dans `D:\Hot Point\A_trier\FPSMULTI-Codex-1312\Saved\controle-reseau.json`.
- Copie de travail hors jeu dans `D:\Hot Point\A_trier\FPSMULTI-Codex-1312\Content\MultiplayerFPSKIT`. Seuls les 1 439 fichiers `.uasset` du dossier principal ont été copiés. Cartes de démonstration exclues. Mention supprimée dans la copie de `BP_BaseCharacter` (broche `InString`), `UI_MainMenu` et `UI_SingleMenu` (six champs texte). Les trois Blueprints ont recompilé sans erreur. `Tools/nettoyage/nettoyer_pack.py` a contrôlé 1 439 fichiers, zéro motif et zéro erreur. Comparaison SHA-256 avec les originaux, seuls ces trois fichiers diffèrent. Ne pas intégrer les menus de démonstration au jeu.
- Prochain contrôle avant branchement — recenser les appels sur toutes les dépendances retenues, tester refus et actions honnêtes, puis les sept filtres et les 18 scénarios du §3. Aligner les sondes de `Tools/joueur/controle.ps1` avec le lanceur. Le relevé 5.9 signale déjà un délai trop court pour `aterre`. Vérifier le retour réel et préserver ce constat initial.
- **Journal du 13/12 — en cours.** Analyse et tableau sur `agent/codex/nouveau-joueur`. Relecture indépendante du raccord côté jeu. Le lanceur Graphify local est indisponible, les dépendances ont été vérifiées directement dans le C++ et les Blueprints. Éditeur de la copie fermé. Jeu et pack original inchangés, aucune dépense. Aucun essai en partie ou sur serveur dédié à cette étape. La sensation reste à noter.

## 9. Étape 2 — les décisions à reprendre au joueur (13/12)

**37 fonctions réseau vers le serveur sur quatre classes.** Lecture des 1 439 fichiers de la copie nettoyée, 833 fonctions compilées inspectées, aucun fichier illisible. Le drapeau `FUNC_NetServer` détermine le sens de l'appel. Pour chaque entrée, suivi de ses paramètres et des premières liaisons d'exécution. Un appel déclaré ne prouve pas qu'un joueur peut l'exécuter sur n'importe quel objet. Unreal vérifie aussi qu'il contrôle cet objet. Le personnage et son contrôleur sont prioritaires. Le robot et l'état de partie appartiennent normalement au serveur.

| Classe et nombre | Ce que le pack reçoit ou relaie | Correction |
|---|---|---|
| Personnage (1) | `ROS_ApplyDamage` reçoit le résultat du coup | Refuser. Recalculer le tir avec le modèle serveur, y compris les obstacles, l'auteur, la distance et la tête. Ne plus appeler les dégâts du pack. |
| Personnage (3) | `Load_Transform`, `ROS_ActorOffset`, `ROS_SetWalkSpeed` placent ou déplacent le corps et règlent la vitesse | Laisser Unreal corriger le mouvement. Points de retour, déplacement spécial et vitesse calculés par le serveur. Aucune position issue d'une sauvegarde locale. |
| Personnage (5) | `ROS_Run`, `ROS_RunSprint`, `ROS_IsCrouched`, `ROS_Aim`, `ROSPointToShootChange` déclarent une posture | Demander une action. Valider immobilisation, conduite, souffle, vitesse et équipement avant d'en publier l'état. Accroupissement et saut passent par le mouvement Unreal. |
| Personnage (2) | `ROS_AddToPlayersAliveMap`, `ROS_AddToPlayersSpawnedArray` désignent le joueur vivant ou apparu | Seules la possession et les règles de vies de la partie changent ces listes. |
| Personnage (4) | `ROS_SpawnItem`, `ROS_SpawnItemOnHand`, `ROS_SpawnLaser`, `ROS_Granade` créent un objet, une arme ou un projectile, parfois avec classe, emplacement, accessoires et munitions | Prendre l'identifiant d'emplacement uniquement, vérifier le kit du serveur. Aucun projectile ou accessoire de démonstration. |
| Personnage (3) | `ROS_DestroyActor`, `ROS_DestroyComponent`, `ROS_Ragdoll` détruisent une référence ou font tomber le corps | Le serveur ne retire que les objets dont il suit la possession. La santé et l'arrestation déclenchent les chutes. |
| Personnage (3) | `ROS_AkimboMesh`, `ROS_AttachmentMesh`, `ROS_Offset` modifient modèle, parent ou décalage d'un élément | Reconstituer l'apparence depuis l'équipement accepté. Ne pas prendre de composant arbitraire du joueur. |
| Personnage (7) | `ROS_AimSetup`, `ROS_Lean`, `ROS_LeftHand`, `ROS_PoseLocRot`, `ROS_RunSprintData`, `ROS_SetPitch`, `ROS_SetupWeapon` dictent les poses et orientations | Dériver la pose du regard, du mouvement et de l'arme contrôlés. Les mains et la caméra ne décident pas de l'impact. |
| Personnage (5) | `ROS_AnimMontage`, `ROS_AnimPlayer`, `ROS_Animset`, `ROS_MuzzleEffects`, `ROS_SpawnSystem` diffusent animations, sons et effets choisis | Effets locaux immédiats puis confirmation du serveur. Choix des ressources fixe, aucun mouvement piloté par une animation reçue du client. |
| `PC_Controller_MP` (2) | `ROS_LoadoutData`, `ROS_SelectTeam` écrivent le kit et le camp | Utiliser le contrôleur POINT CHAUD, ses équipes et ses réserves. |
| `GS_GameStateBase` (1) | `SpawnActor` accepte classe, lieu, munitions et accessoires | Exclure le mode de démo. L'état de partie n'accepte aucune création demandée ainsi. |
| `BP_Enemy` (1) | `ROSATTACK` relaie l'action du robot | Exclure l'IA de démo. Conserver la police du jeu. |

**En dehors des 37 appels** — les gestes du tireur, sa cadence locale, sa dispersion, `AC_Hitscan.Reload`, les compteurs d'objets, l'endurance, la santé et le changement de carte de la démo ne font pas foi. Intercepter ces chemins sur la copie, y compris en partie locale où le filtre réseau ne s'exécute pas. Les anciens appels C++ d'annonce de tir et de recharge doivent eux aussi refuser un nouveau pion. Éviter le double retrait de vie, le double tir et la seconde interface. Garder les compteurs et les restrictions de POINT CHAUD.

**Ordre d'intégration et critères**
1. Bloquer les 37 appels dès `UHotPointPiloteReseau::ShouldCallRemoteFunction` (UE 5.9, `Engine/Classes/Engine/NetDriver.h:2108`). Aucun nom du CSV RPG ni mode de diagnostic ne les ouvre. Vérifier les quatre classes réelles et un appel C++ témoin. Garder le contrôle de l'ancienne base pendant la transition.
2. Préparer la copie de travail sans les cartes du pack. Utiliser le personnage réel, ses mouvements Unreal, ses entrées et son animation dans un mode dérivé de `AHotPointJeuGameMode`. Isoler les événements de la démo avant toute partie. Vérifier sur la Ville Neuve avec un serveur dédié et deux joueurs.
3. Raccorder le modèle de tir, la réserve et les états du §7. Contrôler à chaque famille les scénarios du §3, dont les refus et les actions légitimes. Conserver l'ancien lanceur utilisable jusqu'à validation. Le retrait de RPG et la fusion attendent les preuves et la note du créateur.

## 10. Étape 3 en cours — intégration sur la branche de Codex

**Dossier de test** — `C:\Users\Ahramd\.codex\worktrees\nouveau-joueur\HOT-POINT-V2`. Ce dossier séparé préserve le travail de la session sur D et son lanceur RPG. Les dossiers locaux volumineux de l'ancien projet y sont accessibles en lecture par jonctions. Aucune modification de la ville ni de la conduite. La copie du FPS est indépendante. L'original du bureau est intact.

**Préparation sur un autre poste** — Git ne livre aucun des deux packs. Compiler HotPointEditor, éditeur fermé. Copier le répertoire nettoyé du §8 dans `Content/MultiplayerFPSKIT`, sans écraser un dossier existant. Avant de modifier le Blueprint, réserver Unreal et vérifier le verrou LFS de `Content/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter.uasset`. Depuis l'éditeur de cette copie, via MCP, utiliser `BlueprintToolsets.BlueprintToolset.SetParent` sur `/Game/MultiplayerFPSKIT/Blueprints/BP_BaseCharacter.BP_BaseCharacter`, avec `parentClass.refPath = /Script/HotPoint.HotPointJoueurFPS`. Exiger une liste vide au retour de `CompileBlueprint`, puis `EditorToolset.AssetToolset.SaveAsset` et relancer le contrôle de nettoyage. Déjà exécuté dans le dossier de test. Le mode refuse de créer un joueur si le parent ou le pilote réseau est incorrect.

**Ce qui tourne dans la branche**

- `Tools/Jouer.bat` sélectionne la Ville Neuve avec `AHotPointModeFPS`. Le corps, les objets en main et les actions viennent du nouveau pack. Les événements de partie et de dégâts de la démo sont coupés. La partie, la vie, l'équipement autorisé, le registre de munitions et le modèle de tir restent ceux de POINT CHAUD.
- Le serveur vérifie la posture, réévalue la course, autorise la case et crée lui-même l'objet prévu. La ligne d'arme jugée suit le tir en file jusqu'au décompte et à la chaleur. La recharge est interrompue au rangement ou à la neutralisation. Les autres joueurs n'ont besoin que de la case en recharge. La quantité reste privée. La vue du joueur et la sensation restent à contrôler.
- Sources locales UE 5.9 sous `Engine/Source/Runtime/Engine/Classes` — `GameFramework/Actor.h` (SetReplicates, SetOwner, GetActorBounds), `GameFramework/Character.h` (mouvement et saut), `Components/SceneComponent.h` (repères), `Kismet/KismetSystemLibrary.h` (GetComponentBounds). Vérification complémentaire dans les graphes de la copie et les journaux côté serveur et clients.

**Preuves de développement** — chemins relatifs au dossier de test. Les essais suivants ne couvrent pas encore tout le §3.

- `Saved/Codex/Verrou/tests.log` — `HotPoint.JoueurPack.FPS.Appels` et `HotPoint.L02.Tricheur` verts. Les quatre classes réelles donnent 33 + 2 + 1 + 1 appels bloqués. Le mouvement standard est conservé.
- `Saved/Claude/TJ1/FPS01` — avertissement de cycle entre la limite de mouvement à terre, le personnage et le mouvement. Première sonde interrompue chez un client. Corrigés dans la version suivante.
- `FPS02` — `python -I -B Tools/joueur/bilan_fps.py FPS02` vert. Deux joueurs, 100 ms et 1 % de pertes. Marche, saut et réception observés sur les deux postes. Quatre refus effectifs. Cinq tirs au fusil, recharge de 25 à 30, réserve de 120 à 115, puis un tir au pistolet. Capture 3 examinée, objet absent du cadre en visée, à corriger et revérifier.
- `FPS_perte` — `bilan_perte.py` vert avec quatre vies d'essai. Perte du butin, saisie, badge gardé, confidentialité du sac, retour des deux camps avec leur équipement. Journaux et capture examinés. Ces deux derniers essais précèdent la modification du cadrage et de la recharge automatique.
- `FPS03` — la compilation passe et la caméra retrouve l'objet. La capture 3 montre la tête devant la caméra. Le bilan reste rouge sur la distance finale du client 2. Il a parcouru 7 m et sauté de 74 cm, puis le scénario de tir l'a replacé à t+17. Dernière modification à compiler et vérifier — cacher la tête localement en vue subjective, isoler la sonde FPS avec le journal 50 et relever la réception image par image. Aucun seuil du bilan abaissé.
- `FPS_tricheur` — `bilan_tricheur.py` vert. Douze appels différents refusés en partie, aucun changement de vie, d'argent ni de position chez les deux joueurs et trois tirs légitimes acceptés ensuite.

**Point de reprise du 13/12 à la demande du créateur** — branche `agent/codex/nouveau-joueur`. Étape 2 terminée, étape 3 partielle. Reprendre par les résultats des sept filtres sous `Saved/Codex/Regles`, recompiler la dernière correction de caméra et relancer `-Deroule reception` avec `bilan_fps.py` et `bilan_reception.py <dossier> journal_client2.log`. Examiner la visée sur les captures puis poursuivre toute la série du §3, dont rafales, chargeur, dégâts, vie, arrestation et voitures. Les sondes adaptées restent à prouver. Vérifier également l'écran titre, les deux vues, le rendu des animations et les commandes réelles. Pas encore de note sur 20 ni de retrait RPG. L'original sur D garde son ancien lanceur. Le Blueprint préparé hors Git doit rester dans la copie de travail. Verrou LFS à conserver jusqu'à la fusion et la publication de main.

**Suite du 13/12**

- `Saved/Codex/Regles/tests.log` — 118 réussites sur 118 pour les sept filtres du §3 sur la compilation précédant le masquage de la tête. Une nouvelle compilation 5.9 avec ce masquage réussit.
- `V1_reception` — le journal 50 évite le déplacement forcé. Le saut dure 0,70 s. Les relevés à la seconde pouvaient le manquer, la sonde enregistre maintenant les poses à chaque image. Avec les mêmes seuils, `bilan_fps.py` est vert. `bilan_reception.py` indique le retour debout 0,33 s après la réception côté joueur. Chez le témoin le contact est visible à 5,80 s mais la série s'arrêtait à 6 s avant la fin de la pose. Étendue à 10 s pour la prochaine passe. Capture du pistolet examinée, tête masquée.
- `V1_tete` — 16 tirs acceptés sur 16 et 16 impacts. Huit têtes à 12,5 et huit torses à 10, bilan vert. Les captures 2 et 3 montrent encore le fusil devant le centre. Corriger le cadrage d'après les repères visuels réels et vérifier de nouveau les deux armes.

- `V1_rafales` — 150 coups jugés sur 150, cinq groupes de 30, zéro refus. Le dernier registre donne 0 au chargeur et 0 en réserve pour le fusil.
- `V1_unevie` — vert, agonie d'essai de huit secondes et quatre vies initiales. Mort observée des deux côtés, trois vies restantes, retour à 100 après 28,3 s.
- `V1_tir` — les deux sondes terminent. Huit tirs de pistolet et 78 au fusil acceptés, aucun refus. Le dernier passage de 10 à 0 est identique dans les trois journaux. Les deux maillages ont des axes différents. Utiliser les repères visuels réels pour le cadrage, le modificateur de caméra du jeu conserve l'œil sur le personnage.
- `V1_gilet` — rouge, première tentative courte bien interrompue mais seconde invite perdue à 84 cm. La caméra décale le regard de plus de 40° en plongée. Réduire ce décalage quand le joueur regarde vers le sol, conserver les règles de distance et de durée du serveur.
- `V1_soins` — rouge sur vitesse et interruption. L'allure ignorait `Data/Soins.csv`. Appliquer le facteur de `UHotPointSoins` au mouvement, y compris côté serveur. Le tir à la hanche à 13 m a manqué la cible. Effectuer un tir en visée pour vérifier l'interruption sans changer les dégâts ni la dispersion.
- Suite V2 — vérifier le cadre à chaque arme, les cas ci-dessus et les autres scénarios. Le journal de direction locale est commun aux deux chemins pour permettre `bilan_dispersion.py`. Le test de file exige que les quatre coups gardent leur ligne même si le serveur change de case après le premier.

- `V2_reception` — vert. Retour debout vu aussi chez le témoin (0,12 s après réception). Deux visées contrôlées dans le journal et sur les captures 3 et 4. Écart mesuré à 0,0 pixel pour chaque repère. `V2_tete` confirme les 16 impacts sur 16 et les dégâts, capture en visée vérifiée.
- `V2_gilet` — vert, prise en 4,01 s et 50 points de protection. `V2_soins` — vert, 197 à 206 cm/s pendant le soin, pansement interrompu par l'impact. `V2_sac`, `V2_plaquage`, `V2_menottes`, `V2_vol` — verts, dont blocage de course et saut, refus à distance, passage menotté puis emmené et interdiction du vol à la police.
- `V2_reanimation` — le premier bilan attendait une ligne écrite seulement si l'interface devait forcer la caméra. Le serveur l'avait déjà rendue. Le bilan FPS exige maintenant le changement réel de cible du même client, vérifié pendant l'attente puis sur 15 relevés après le retour. Vert. Vie à 50, paiement de 750, chaleur à zéro.
- `V2_aterre` — le serveur et le joueur voient le retour à 100 au point sûr. L'observateur est à 1 265 m, hors du champ réseau. Le contrôle attendait aussi uniquement un retour au départ. Rejouer avec le témoin rapproché après le retour dans le seul scénario 7, sans changer l'apparition de la victime. `V2_degats` — la voiture tombe bien en panne mais le policier est refusé pour son camp avant le contrôle du moteur. Ajouter la demande de l'ancien conducteur et garder celle du policier.
- `V2_chargeur` — 145 tirs acceptés sur 145, neuf recharges. Deux écarts de lecture avec l'ancienne comparaison qui prenait parfois un compte publié plus tard. Lire la version du registre sur le joueur, comparer chargeur, réserve et recharge à la même version sur le serveur et refuser un retard de plus de 0,6 s sur l'état suivant.
- La séquence complète de dispersion demande 160 tirs pour 150 munitions. Conserver les quantités de la partie et refaire les 30 sauts sur un serveur neuf avec un nom de dossier finissant par `_air`.
- `V2_dispersion` — 150 coups jugés sur 150, aucun refus, aucune différence de direction ou de dispersion. 30 à la hanche immobile, 60 en visée, 40 pendant les déplacements et 20 sur la série de sauts avant épuisement. Fin du tireur reçue, limite de cinq minutes atteinte sans la fin du témoin. Complément sur serveur neuf prévu.
- `V3_aterre` — le joueur et le témoin voient tous deux le retour à 100. Capture 11 examinée, écran « Retour en jeu » et vies visibles. La capture de l'invite au début de l'appui a retardé sa transmission, 1,34 s mesurée au lieu de 2 s. Le premier client sorti a aussi coupé l'autre juste avant la fin. Distinguer capture et début d'appui, attendre les deux fins et exiger le retour visible à 100 chez les deux. Seuil de 1,5 à 2,6 s conservé.
- `V3_degats` — vert. Dix impacts, panne à zéro, montée dans l'épave refusée, les deux clients voient l'état du serveur. Contrôle du dossier FPS après compilation 5.9, 1 439 fichiers sans motif ni erreur.
- `V3_chargeur` — vert. 20 relevés de même version sur 20, neuf recharges, aucune demande refusée, 145 tirs acceptés sur 145. `V3_dispersion_air` — les trente tirs concordent mais deux sont déjà au sol à 0,60 s. Le saut mesuré dure 0,70 s. Viser son milieu à 0,40 s et exiger trente mesures en l'air. Scinder le contrôle en deux parties `_sol` (130) et `_air` (30).
- `V3_lanceur` — la ville, les deux vues par C, la marche, le tir et la recharge fonctionnent. La capture 5 et le journal révèlent que le menu des réglages ne s'ouvre plus. L'ancien jeu héritait de l'instance des menus (voir `Tools/joueur/menus_10_socle.py`). Utiliser directement `UMS_GameInstance` du menu existant. Les ambiances hors Git manquent aussi dans la copie, rétablir les sept dossiers par jonctions locales en lecture.
- `Saved/Codex/ReglesFinales/tests.log` — 118 tests réussis sur 118, les sept filtres du §3 sur la dernière compilation. Ces tests comprennent encore des vérifications de compatibilité avec le pack historique. À adapter avant son retrait.
- `V4_aterre` — vert. Relâchement à 1,84 s, secours réussi à 5,02 s avec 50 de santé, ennemi refusé, deux fins reçues et retour visible à 100 chez les deux joueurs. Capture 12 examinée. `V4_dispersion_air` — vert, 30 tirs réellement en vol, 30 acceptés, aucun écart de direction ou de dispersion.
- `V4_lanceur` — l'instance des menus est rétablie sans instance RPG. Le menu s'affiche sur la capture 5 et les sons d'ambiance ne sont plus manquants au chargement. Le contrôle sans fenêtre en mode clavier a cliqué à côté de « Reprendre » pendant l'animation. Utiliser Échap via Slate comme dans `Tools/joueur/controle_regression.py`, relever les ouvertures et fermetures puis la marche et la recharge.
- `V5_lanceur` — `python -I -B Tools/joueur/bilan_lanceur_fps.py V5_lanceur` vert sur les sept points, rouge en contrôle négatif sur V4. Lancement par `Tools/joueur/controle.ps1 -Script controle_lanceur -Dossier V5_lanceur -LigneEnPlus "-Titre -VerifierFPS"`. Les captures 6, 8, 12, 13 montrent le retour au titre, la première personne, le menu de pause et la reprise. En marche 150 cm/s. Un tir, 29 dans le chargeur puis 30 et 119 en réserve. L'essai passe par le clavier simulé, il ne note pas le ressenti et ne valide pas tous les clics à la souris.
- `V4_dispersion_sol` — 130 tirs acceptés sur 130. Le contrôle strict relève un écart sur le tir 56. Entre le 55 et le 56, première heure corrigée par le serveur. Dispersion prévue 0,308°, jugée 0,304°. Écart de direction 0,00319° (0,06 cm à 10 m). Ni la protection du serveur ni le seuil du contrôle n'ont été modifiés. Rejouer à l'identique pour vérifier si cet écart se reproduit.
- `V5_dispersion_sol` — 130 acceptés, deux écarts. Au 82 le serveur recale l'heure et au 95 il corrige l'état du joueur. Sur 40 tirs de déplacement, quatre étaient à l'arrêt. À 350 cm/s un trajet de 9,5 s dépassait l'espace libre. Raccourcir les allers-retours à 3,95 s vers l'avant de la voie et imposer les 40 tirs en mouvement. Conserver les protections et les seuils.
- `V6_lanceur` — la mesure supplémentaire montre que C déclenchait aussi l'accroupissement du pack. Les 150 cm/s étaient la marche accroupie. Le contrôle renforcé détecte le conflit. `HotPointTouches.cpp` donne désormais à `IA_Crouch` la touche configurée pour s'accroupir (Ctrl par défaut) sur clavier. Vérifié dans `Engine/Source/Runtime/InputCore/Classes/InputCoreTypes.h`, `Engine/Plugins/EnhancedInput/Source/EnhancedInput/Public/InputMappingContext.h` et `Engine/Source/Runtime/Engine/Classes/GameFramework/NavMovementComponent.h`.
- `V7_lanceur` — compilation réussie, huit contrôles verts, capture 9 examinée. Marche debout à 350 cm/s en première personne. C bascule les vues et Ctrl baisse puis relève le joueur. Commande du bilan renforcé — `python -I -B Tools/joueur/bilan_lanceur_fps.py V7_lanceur`.

## 11. Bilan du joueur à essayer

**Dispersion.** Pour la série au sol `V7_dispersion_sol`, le serveur juge et accepte 130 tirs sur 130. Les 40 tirs de déplacement sont réellement en mouvement. Aucun état, œil ni trait corrigé au sens du compteur du jeu. Le serveur a recalé dix heures. La concordance stricte ajoutée pendant cette mission donne **non** sur une seule différence. Le compteur passe de 8 à 9 au tir 43 et le 44 attend 0,134 s dans la file. Au tir 44, dispersion locale 0,308°, dispersion serveur 0,310°, écart de direction 0,00128°. Pour la série en vol `V4_dispersion_air`, 30 sur 30 et concordance stricte.

Le bilan distingue désormais la précision de la prévision et les critères du jeu. Le premier diagnostic que j'avais ajouté exigeait 0,001° d'écart maximum même en cas de recalage. Il reste affiché. Pour le verdict, `TASKS/TJ1-joueur-rpg-engine.md` demande ±5 % par rapport à la table et le compte des yeux corrigés. `HotPointTirModele.cpp` compare les directions à 0,01°. Le rapport contrôle les deux côtés. Il accepte un écart au-delà du diagnostic initial seulement sur le deuxième tir en visée d'une paire dont l'heure a été corrigée et dans les deux limites du jeu. La ligne de `Data/ModeleArme.csv` prévoit 0° puis 0,25° + 0,06°. Les deux séries passent, les contre-exemples V3 en vol et V4 et V5 au sol échouent toujours. Aucun changement de la simulation ni des contrôles serveur pour ces mesures.

**Réception et sécurité.** `V7_reception` passe aussi après correction du clavier. Contact puis retour debout à 0,35 s pour le joueur et 0,34 s pour le témoin. Quatre appels du pack refusés, les deux armes fonctionnent, les comptes de munitions concordent. Les captures 3 et 4 ont été examinées. Écart de visée mesuré 0,00°.

**Série réseau du §3.** Essais sur serveur dédié avec deux clients, 100 ms et 1 % de pertes. Les preuves sont cumulées sur les versions de travail, pas toutes rejouées sur la dernière compilation. Dossiers de référence sous `Saved/Claude/TJ1` dans la copie de travail.

| Famille | Dossiers |
|---|---|
| Tir et recharge | `V1_tir`, `V3_chargeur`, `V1_rafales`, `V7_dispersion_sol`, `V4_dispersion_air`, `V2_tete` |
| Autorité serveur et réception | `FPS_tricheur`, `V7_reception` |
| Vie, armure, sac | `V1_unevie`, `V4_aterre`, `FPS_perte`, `V2_reanimation`, `V2_gilet`, `V2_soins`, `V2_sac` |
| Police et voitures | `V2_menottes`, `V2_plaquage`, `V2_vol`, `V3_degats` |

Les deux parties de dispersion utilisent `-Deroule dispersion` avec des noms de dossier finissant par `_sol` puis `_air`. Utiliser `bilan_dispersion.py` sur chacun. Pour la réception, lire `bilan_fps.py` et `bilan_reception.py` pour les deux journaux clients. Le lanceur hors réseau se contrôle avec `-Script controle_lanceur -Dossier V7_lanceur -LigneEnPlus "-Titre -VerifierFPS"` puis `bilan_lanceur_fps.py V7_lanceur`.

**Dernier contrôle du 13/12, 23 h 13** — `Saved/Codex/ReglesClavier/tests.log` donne 118 réussites sur 118 pour les sept filtres après la correction de C et Ctrl. Unreal est fermé et la file libérée.

## 12. Étape 4 — essai du créateur

Lancer `C:\Users\Ahramd\.codex\worktrees\nouveau-joueur\HOT-POINT-V2\Tools\Jouer.bat`, choisir Jouer puis C pour la vue subjective si nécessaire. Notes attendues sur 20 pour le tir, le déplacement et le saut. Aucune note attribuée par Codex.

Au 13/12, cette copie utilise le nouveau joueur et les règles de POINT CHAUD. Le raccord du lanceur sur D est détaillé au §13. La branche principale reste inchangée. Les ressources du pack adapté restent locales hors Git. Les contrôles portent sur le jeu dans Unreal, pas sur une distribution compilée autonome. Le ressenti, la souris physique et l'arrivée tardive dans toutes les situations restent à confirmer.

Après le retour du créateur, traiter les remarques, supprimer les dépendances résiduelles à l'ancien pack, dont les tests, puis prouver le fonctionnement sans lui. Respecter les jonctions de la copie, coordonner la quarantaine du dossier réel et la mise à jour des documents du §5. Aucun retrait de pack ni fusion à cette étape.

## 13. Reprise du 14/12 après l'essai sur D

Le lanceur essayé dans `D:\Hot Point\Codex-P1-P5-59\Tools` appelait le mode RPG de l'ancien historique. Après autorisation, son fichier `Jouer.bat` a été remplacé sur cette machine. Il vérifie le mode FPS, la DLL et le Blueprint puis appelle `C:\Users\Ahramd\.codex\worktrees\nouveau-joueur\HOT-POINT-V2\Tools\Jouer.bat`. Garder cette copie locale avec ses ressources. L'original du lanceur est sauvegardé dans `D:\Hot Point\HorsProjet\Lanceur-avant-FPSMULTI-14122026` sous `Jouer.bat` et `Jouer.original.bak`. Pour le restaurer, recopier la sauvegarde à son emplacement initial. Contrôle réussi par `Jouer.bat --verifier` sur D. Le projet de référence `D:\Hot Point\HotPoint` et le pack source restent intacts.

Comparaison par le MCP intégré d'Unreal 5.9.0, port 18765. Les 1 439 fichiers uasset sont présents dans la copie et dans `D:\FPSMULTI\Content\MultiplayerFPSKIT`. Avant ce travail 1 436 avaient le même SHA-256. Les trois exceptions étaient le joueur déjà reparenté et les deux menus nettoyés. L'annonce de 95 % surestimait la fidélité au pack et ne décrivait pas le lanceur essayé.

Le geste de tir jouait sans le son porté par le graphe de la démo. Le MCP a ajouté un seul marqueur sonore par geste à 0,01 s et l'atténuation prévue par le pack à chaque son. Les séquences ont conservé leurs autres marqueurs. Pour refaire ces opérations sur la copie préparée, réserver les quatre verrous LFS avant de modifier, sous `Content/MultiplayerFPSKIT` — `Character/Animations/WeaponAnims/Rifle/Anim_Arms_AmericanRifle_Fire.uasset`, `Character/Animations/WeaponAnims/Pistol/Anim_Arms_Pistol_Fire.uasset`, `Audio/Rifle/SoundCue_RifleShot.uasset`, `Audio/Pistol/SoundCue_PistolFire.uasset`. Depuis le MCP de l'éditeur 5.9, utiliser `execute_python` pour charger `Tools/joueur/fps_sons_mcp.py` puis `apply_sound(True)` et `apply_sound(False)`. Les ressources restent hors Git. Ne pas appliquer au pack original.

Essai en jeu dans l'éditeur par MCP, Ville Neuve, instance des menus et mode FPS temporaires restaurés ensuite. Première personne enregistrée dans les préférences locales. Quatre animations vues en cours de lecture. Enregistrement de 11 s par le moteur, `Saved/BouncedWavFiles/EssaiFPS_1412.wav` à 48 kHz. Les deux pics les plus forts coïncident avec les tirs à 1,7 s et 6,8 s. Recharges observées, 30 et 119 puis 12 et 59. Il s'agit de mesures du mix du jeu, pas d'une note de qualité sonore.

Le personnage du pack indique 410 cm/s en marche, 500 en course, 150 accroupi, saut à 510 cm/s, gravité ×1,9, contrôle aérien 0,05, accélération et freinage à 2 048. Report dans `Data/Joueur.csv`. Les anciens essais F6 remplaçaient le saut et laissaient choisir une variante au client. Seule la ligne ORIGINE est conservée dans `Data/Corps.csv`, les anciens réglages sont dans l'historique Git. Le code de `HotPointCorpsEssai.cpp` ignore cette ligne et conserve ainsi le seul choix natif, sans bandeau de test.


### Raccord et mesures du 14/12

La touche de course du pack et les commandes de POINT CHAUD pilotent le même joueur. Ctrl en pleine course lance la glissade si le serveur constate l'élan et autorise la posture. Le temps de fin vient du serveur, la vitesse baisse pendant le geste. Le joueur reste soumis aux collisions. La visée lit la vitesse et le champ de vision du pack. B alterne coup par coup et automatique sur le fusil. Les deux armes du jeu utilisent les effets Niagara, le son de tir et les gestes de recharge du pack, avec une animation locale distincte à vide. Le jeu garde ses règles de tir, de munitions et de dégâts sur le serveur.

La caméra utilise les mouvements de marche, course et réception du pack. Les marqueurs des animations assurent déjà les pas ordinaires en marche et en course sur le sol par défaut. Le système de pas conserve les informations de bruit et les sons des autres sols. Les sons de saut, de réception, de début et de fin de glissade viennent de FPSMULTI.

Compilation 5.9 réussie. Après redémarrage, contrôle des deux marqueurs de tir et des deux atténuations, puis contrôle des 1 439 ressources sans motif interdit. Parcours par MCP du serveur dédié et de deux clients dans l'éditeur, 100 ms et 1 % de pertes. `Tools/joueur/fps_parcours_mcp.py` donne VERT. Voir `Saved/Codex/mesure-fps-reseau-1412-final.json`. Serveur à 410 puis 500 cm/s, glissade puis posture basse, saut, visée à 150 cm/s maximum, chargeur à 29 puis 24 puis 30, deuxième arme à 11 puis 12. Le témoin reçoit les états et ne reçoit ni les quantités courantes ni la réserve. Les valeurs 350 cm/s et 0,70 s des relevés précédents décrivent l'ancienne version. Aucun des 18 scénarios distincts du §3 n'est compté comme rejoué par ce seul parcours.


### Vérification finale du 14/12

Après la partie à deux, le premier passage des sept filtres par `AutomationTestToolset` via MCP a donné 117/118. Le cas `HotPoint.TR1.ModeleArme.Personnage` exigeait un personnage sans fournisseur, alors que la partie précédente avait installé les fournisseurs du jeu pour tout le processus. Dans le test uniquement, `TGuardValue` isole ces fournisseurs avant la création des composants et les rétablit à la sortie (UE 5.9, `Engine/Source/Runtime/Core/Public/Templates/UnrealTemplate.h`). Aucune assertion retirée.

Nouvelle compilation réussie. Parcours solo sur Ville Neuve avec `BP_BaseCharacter_C`, caméra 90° puis 80° en visée, course 500 cm/s, chargeurs de retour à 30 et 12. Voir `Saved/Codex/mesure-fps-solo-1412-final.json` et le mix moteur de 17,9 s `Saved/BouncedWavFiles/ParcoursFPS_1412.wav`. Le moteur signale une sortie Windows à 44,1 kHz pour un mix à 48 kHz. Réglages Windows inchangés. Le fichier confirme la présence de son pendant le parcours, sans isoler chaque source ni vérifier le rendu au casque.

Le test isolé a réussi après cette partie, puis les sept filtres ont donné **118/118 en un passage**, sans échec ni test sauté. L02 10, JoueurPack 1, TL1 3, TR1 77, T06a 20, L03 5, TU1 2. Journal local `Saved/Codex/parcours-1412-final-118.log`. Des avertissements subsistent, dont ceux des mondes de test et de l'ancien pack encore chargé par certains essais. Le chemin de lancement depuis D a été contrôlé par `--verifier`, les parties ont été jouées dans l'éditeur par MCP.

Prochaine étape du §5, essai par le créateur avec le même `Jouer.bat` sur D. Les deux armes de POINT CHAUD sont raccordées. Les autres équipements de démonstration ne sont pas activés. La validation du ressenti et la preuve de fonctionnement sans RPG restent à faire avant le retrait et la fusion.

## 14. Réunion au projet principal (17/12, Claude chef)

- **Décision du créateur (17/12)** : « CODEX a fait du bon travail, il a remplacé le système de tir et animation par celui que je voulais, donc faut continuer celui qu'il a créé. » Validation de la sensation ; **note sur 20 encore attendue** (tir, déplacement, saut).
- **Réunion** : `agent/codex/nouveau-joueur` (f568cfff1) réunie dans `agent/claude/TM3-ville-neuve` sans aucun conflit (commit 163c26680), avec le garage de Codex du 15/12 (08.11) et la piste à l'écran (07.11/07.12). La copie adaptée du pack (`Content/MultiplayerFPSKIT`, 1 439 fichiers, 1,16 Go, marqueurs sonores du §13 compris) copiée de la copie de Codex dans le projet, hors Git (`.gitignore`) ; contrôle du mot interdit : 0.
- **Preuves (17/12)** :
  - compilation 5.9 réussie ; `L02 + JoueurPack + TL1 + TR1 + T06a + L03 + TU1 + TC1 + Carrosseries` : **138/138 verts** (`Saved/Claude/FPS1712/essais/tests.log`) ;
  - serveur dédié + 2 clients, 100 ms / 1 %, port 17777 : déroulé `fps` **BILAN VERT** (15 contrôles, dont 4 appels du pack refusés, une balle par coup, recharge et réserve identiques) ; déroulé `tir` : 79 tirs acceptés, 0 refusé, piste à l'écran chez les deux clients (`Saved/Claude/TJ1/fps1712_*`) ;
  - vrai lanceur (`Tools\Jouer.bat`, mode `HotPointModeFPS`) : garage de départ vert avec le nouveau corps (6,02 m, invite, au volant, descente) ; **captures regardées** (`garage_fps/ecran_2.png`, `fps1712_fps/ecran_3.png`, `fps1712_tir/ecran_2.png`).
- **Lanceur** : un seul, `D:\Hot Point\HotPoint\Tools\Jouer.bat`. L'ancien raccourci `D:\Hot Point\Codex-P1-P5-59\Tools\Jouer.bat` renvoie désormais au projet principal (avant : à la copie de Codex) ; sa version précédente est gardée dans `D:\Hot Point\HorsProjet\Lanceur-avant-FPSMULTI-14122026\Jouer_redirige_codex_1712.bat`.
- **Pas vérifié** : la souris et le ressenti réels (créateur) ; la série complète du §11 n'a pas été rejouée (fps et tir seulement).
- **Suite (étape 5 du §5)** : déménager nos fichiers rangés dans l'ancien pack (`/Game/RPG_Engine/HotPoint/Interface` : mini-carte, barres ; `IMC_RPG_Engine` lu par `HotPointTouches` et `HotPointJoueurPack`), retirer les essais et réglages qui le chargent encore (`HotPointL02TricheurTest`, `DirectoriesToAlwaysCook`), prouver le jeu avec `Content/RPG_Engine` mis de côté, puis quarantaine dans `D:\Hot Point\HorsProjet\`.

