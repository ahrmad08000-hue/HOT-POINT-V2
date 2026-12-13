# T05c — Armes et tir (sous-session S8 armes-tir, 11/11/2026)

> Lancée par la coordinatrice (`TASKS/SOUS-SESSIONS-ASSETS-1111.md`, section S8). Reprend `T05b-pistolet-tir-serveur.md` (tir vérifié par le serveur, rembobinage) et le pack `Content/InfimaGames` (8 armes, sans son, sans animation de tir). Cycle complet (`TASKS/_CYCLE_COMPLET.md`).
> **Vue (mise à jour 12/11)** : `GAME_DESIGN.md` §3 dit maintenant « à pied : 3e personne (caméra à l'épaule) ou 1re, touche V, 3e par défaut ». Décision du chef (12/11) : **la caméra à l'épaule, la visée et les déplacements 3e personne viennent des packs (CMC, Narrative) et sont faits par S16** ; S8 branche son tir serveur sur la caméra montrée, quelle qu'elle soit (partie « 3e personne » plus bas).

| Champ | Valeur |
| --- | --- |
| Statut | **terminée côté code (11/11, 19 h 36)** : compilation entière verte, `HotPoint.T05c.*` 8/8 verts, non-régression T05a, T05b, T08a, T04c verte ; **attend l'essai du créateur (note sur 20)** |
| Session | S8 armes-tir (Claude Opus 5.5), branche des sessions `agent/claude/TM3-ville-neuve` (enregistré par `Tools/ville_neuve/enregistrer.py`) |
| Réseau | le serveur décide de tout : armes portées, arme en main, munitions, rechargement, chaque tir (cadence, dispersion, plombs, portée, mur, cible), dégâts, chaleur ; le client demande et prédit seulement ce qu'il voit et entend |
| Fichiers | `Source/HotPoint/Weapons/` (sauf `HotPointSante.*`, à S5), `Source/HotPoint/Tests/HotPointT05cTest.cpp`, `Data/Armes*.csv`, `Content/Armes/`, `Plugins/NarrativePro_Contenu/` (hors Git), cette fiche ; changement minimal : `Tests/HotPointT03Test.cpp` (8 armes au lieu de 4), `Tests/HotPointT05bTest.cpp` (règles du 11/11) |

## Tableau de suivi (12 étapes de `_CYCLE_COMPLET.md`)

✅ fait (preuve) · ⏳ en cours · ❓ question au créateur

| Élément | 1 Renseigné | 2 Fiche | 3 Données | 4 Serveur | 5 Contenu | 6 Interface | 7 Camps/PNJ | 8 Liens | 9 Essais | 10 Essai créateur | 11 Revue | 12 Clôture |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| A1 Catalogue des 8 armes | ✅ | ✅ | ✅ `Data/Armes*.csv` | — | ✅ pack InfimaGames, couteau Modular_Police | — | ✅ | ✅ S4 douilles | ✅ `T05c.Tables` | ⏳ | ✅ | ✅ |
| A2 Deux armes portées, ramasser, lâcher, arrestation | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ « E — Ramasser » | ✅ police saisit | ✅ S6 scellés, S5 QG | ✅ `T05c.Inventaire`, `Arrivee` | ⏳ | ✅ | ✅ |
| A3 Munitions léger / lourd, rechargement | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ police IA illimitée | ✅ fouille (S6) | ✅ `Inventaire`, `Reseau`, `T05b.Pistolet` | ⏳ | ✅ | ✅ |
| A4 Tir (cadence, modes, dispersion, plombs, chute des dégâts) | ✅ | ✅ | ✅ | ✅ | — | ✅ | ✅ | ✅ chaleur (rafale), S4 | ✅ `Tir`, `Tricheur`, `Charge14` | ⏳ | ✅ | ✅ |
| A5 Visée (clic droit) et recul | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | — | — | ✅ `Tir` (visée), `Reseau` | ⏳ | ✅ | ✅ |
| A6 Bras et arme à la 1re personne | ✅ | ✅ | ✅ | — | ✅ | ✅ | — | — | ✅ `Reseau` (bras vus de soi seul) | ⏳ | ✅ | ✅ |
| A7 Corps à la 3e personne (main, étui, dos) | ✅ | ✅ | ✅ | — | ✅ | — | — | — | ✅ `Reseau`, `Arrivee` | ⏳ | ✅ | ✅ |
| A8 Éclair, traceur, impacts, douilles | ✅ | ✅ | ✅ | ✅ | ✅ dossier Narrative | — | — | ✅ S4 | ✅ `Reseau` (effets vus de l'hôte) | ⏳ | ✅ | ✅ |
| A9 Sons des armes | ✅ | ✅ | ✅ | — | ✅ dossier Narrative ; ❓ un son par arme (demande d'assets) | — | — | — | ✅ `Tables` (chaque son se charge) | ⏳ | ✅ | ✅ |
| A10 Écran (réticule, munitions, touché) | ✅ | ✅ | ✅ | — | — | ✅ | — | — | ✅ `Reseau` (touches confirmées) | ⏳ | ✅ | ✅ |
| A11 Essais réseau (2 joueurs, dédié, tricheur, arrivée, charge 14) | ✅ | ✅ | — | ✅ | — | — | — | — | ✅ 8/8 | — | ✅ | ✅ |

Étape 11 : relecture indépendante du code (un agent, 11/11 18 h 50) : 1 point de compilation et 12 défauts trouvés, **tous corrigés** (visée gardée au serveur, numéro de tir imposé par le serveur, sortie de l'arme chez le joueur, police IA sans semer d'armes, réticule retiré, chemins introuvables mémorisés, tête recachée, chargeur prédit pendant un changement d'arme, compteur d'octets, contrôle d'essai toujours vrai). Étape 10 : l'essai du créateur reste à faire (ci-dessous, « Pour l'essai du créateur »).

## 1. Se renseigner : comment les jeux appréciés font le tir

| Jeu | Vue | Armes portées | Munitions | Visée, dispersion, recul | Ce qu'on reprend | Source |
|---|---|---|---|---|---|---|
| *GTA V / GTA Online* | 1re et 3e | roue d'armes | par famille | visée au clic droit, réticule qui s'ouvre en bougeant | arme dans le dos et à la cuisse visibles ; une famille de munitions par type d'arme | wiki GTA (fandom), fiches d'armes |
| *Payday 2 / 3* | 1re | principale + secondaire + corps à corps | par arme | précision, stabilité (recul), visée qui resserre | 2 armes, visée nette, recul vertical lisible | wiki Payday 2 (fandom), « Weapon stats » |
| *The Division 2* | 3e | 2 principales + arme de poing | par famille (fusil, PM, fusil à pompe, précision) | temps de mise à terre long | temps long voulu par GD §6 (la poursuite continue) | wiki The Division |
| *Call of Duty DMZ / Warzone* | 1re | 2 armes | par famille | visée en 0,2 à 0,4 s, marqueur de touche, sortie d'arme 0,3 à 0,9 s | **ramasser une arme remplace celle en main, qui tombe** (règle GD §6) ; marqueur de touche ; temps de sortie par classe | callofduty.fandom (« ADS time », « Equip time ») |
| *Apex Legends* | 1re | 2 armes | **léger, lourd** (+ pompe, précision) | ouverture du réticule au tir, coût du mouvement | 2 stocks lisibles (GD §6) ; 4 armes lourdes mises sur le stock lourd | apexlegends.fandom (« Ammo ») |
| *Counter-Strike 2 / Valorant* | 1re | principale + pistolet + couteau | par arme | premier tir précis, imprécision en mouvement, recul qui monte puis revient | dispersion décidée par le serveur ; premier tir précis ; retour du recul | wiki Valorant (« Spread »), blog CS2 « sub-tick » |
| *Rust* | 1re | barre d'accès rapide | par calibre | recul fort, armes trouvées | armes rares dans les lieux risqués (GD §6) | rust.fandom |
| *DayZ* | 1re et 3e | arme dans le dos visible | par calibre | sons qui portent loin | **arme portée visible sur le corps** ; son lointain distinct (queue du tir) | dayz.fandom |
| *Escape from Tarkov* | 1re | 2 armes longues + pistolet | par calibre | visée lente, mains qui bougent | balancement des bras à la 1re personne | escapefromtarkov.fandom |
| *Hunt: Showdown* | 1re | 2 emplacements | par arme | coups de feu entendus à des centaines de mètres | 2 couches de son : tir proche + queue lointaine | huntshowdown.fandom |
| *Lyra* (exemple d'Epic) | 3e | arme en main | par arme | traceur, impacts par matière, douilles | **effets du jeu d'Epic** (Niagara : traceur, douilles, décalques) repris du dossier Narrative ; méthode de tir réseau (le serveur rejoue) | `D:\Hot Point\Assette\Narrative…\Content\Pro\Core\VFX\Lyra` |
| *ROB RUN* | 3e | — | — | — | gendarmes et voleurs arcade : lisibilité avant réalisme | page du jeu |

Avis des joueurs retenus : on aime **entendre et voir** chaque tir (éclair, traceur, impact, douille), **savoir qu'on a touché** (marqueur et son), un **premier tir précis**, un recul **lisible** (vertical) et des armes **visibles sur le dos des autres** (on sait à qui on a affaire). On déteste les tirs « perdus » par le réseau (d'où le crédit de tirs ci-dessous) et les armes « éponge » trop longues à tuer (GD garde le temps voulu pour la poursuite, mais avec une vraie différence entre les classes).

## 2. Méthode technique (vérifiée dans les en-têtes Unreal 5.8)

Chemins depuis `C:\Program Files\Epic Games\UE_5.8\Engine\Source\Runtime\`.

- **Corps à la 3e personne sans toucher au personnage ni à `ABP_Unarmed`** : une instance d'animation **en C++** (`UHotPointAnimCorps`) remplace celle du corps ; elle **copie la pose** d'un corps caché qui garde l'animation d'origine (marche, saut : `ABP_Unarmed`), puis pose **le haut du corps** dans la tenue de l'arme (poses et visée verticale du mannequin d'Epic : `Characters/Mannequins/Anims/Pistol` et `Rifle`), puis joue les montages : créneau `Armes` (tir, rechargement, sortie) et créneau `DefaultSlot` (gestes des blessés de S5, inchangés). Fonctions : `FAnimInstanceProxy::Evaluate` (`Engine/Public/Animation/AnimInstanceProxy.h` l.659), `PreUpdate` (l.612), `RegisterSlotNodeWithAnimInstance` (l.450), `GetSlotWeight` (l.433), `UpdateSlotNodeWeight` (l.442), `SlotEvaluatePose` (l.439) ; `FAnimationRuntime::BlendTwoPosesTogetherPerBone` (`Engine/Public/AnimationRuntime.h` l.335), `AccumulateMeshSpaceRotationAdditiveToLocalPose` (l.564) ; `UAnimSequence::GetAnimationPose` (`Engine/Classes/Animation/AnimSequence.h` l.427) ; `UBlendSpace::GetSamplesFromBlendInput` (`Engine/Classes/Animation/BlendSpace.h` l.561) et `GetAnimationPose` (l.538) ; `FAnimExtractContext` (`Engine/Classes/Animation/AnimationAsset.h` l.303). Pourquoi pas une instance « post-traitement » : sa pose d'entrée n'arrive qu'à un nœud de graphe (`SkeletalMeshComponent.cpp` l.2600, `DefaultLinkedInstanceInputNode` privé, `AnimInstanceProxy.h` l.997-1061) ; et aucun outil MCP ne sait éditer un graphe d'animation (vérifié dans `Engine/Plugins/Experimental/Toolsets`).
- **Bras à la 1re personne** : un second corps (même maillage et mêmes vêtements que le joueur, pièces copiées en « suiveurs »), vu du seul joueur (`bOnlyOwnerSee`), tête et jambes cachées (`HideBoneByName`), rendu « première personne » (`UPrimitiveComponent::SetFirstPersonPrimitiveType`, `Engine/Classes/Components/PrimitiveComponent.h` l.2120 ; `EFirstPersonPrimitiveType::FirstPerson` l.153 ; caméra : `FirstPersonFieldOfView` et `FirstPersonScale`, `Engine/Classes/Camera/CameraComponent.h` l.52 et l.60) : l'arme ne rentre plus dans les murs. Instance d'animation C++ `UHotPointAnimBras` (pose de l'arme + montages). Balancement, pas, recul et passage en visée : déplacement du corps des bras par rapport à la caméra.
- **Arme en main** : maillage du pack attaché au point `HandGrip_R` du squelette du mannequin (présent dans `SK_Mannequin`, lu dans le fichier) ; la poignée de l'arme (os `Grip` du squelette de l'arme, lu dans `SKEL_Pistol`) tombe sur ce point ; réglages fins dans `Data/Armes_Visuels.csv`. La bouche du canon est calculée (os `Barrel` + boîte du maillage), la douille part de l'os `Eject_Casing`.
- **Effets** (Niagara, module déjà dans `HotPoint.Build.cs`) : éclair `NS_MuzzleFlash`, traceur `NS_WeaponFire_Tracer` (paramètres `User.MuzzlePosition`, `User.ImpactPositions`, `User.Trigger`, lus dans le fichier), douilles `NS_WeaponFire_ShellEject` (`User.ShellEjectStaticMesh` = douille du pack InfimaGames), impacts par matière `NS_Impact_Concrete/Metal/Wood/Glass` (`User.Hit Normal`, `User.Hit Direction`), trous `NS_ImpactDecals` (`User.ImpactPositions`, `User.ImpactNormals`, `User.NumberOfHits`). Tableaux : `UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayVector` (`Plugins/FX/Niagara/Source/Niagara/Classes/NiagaraDataInterfaceArrayFunctionLibrary.h`).
- **Sons** : tirs, queues, rechargements, rengainer du dossier Narrative (`Core/Audio/Waves/Foley/Weapon/Pistol` et `Rifle`), impacts (`MetaSounds/Foley/Destruction`), coups de couteau (`Melee`) ; 2 couches (tir proche, queue lointaine), hauteur et volume par arme ; atténuation faite dans le code (`USoundAttenuation`).
- **Où sont pris les sons et effets** : dossier Narrative du créateur (`D:\Hot Point\Assette\Narrative383be31f74eV7`), **seulement le contenu** (249 fichiers, 99 Mo, aucun code ni DLL), dans un plugin « contenu seul » `Plugins/NarrativePro_Contenu` monté au même chemin `/NarrativePro/` que le plugin complet (dépendances calculées par `Saved/Claude/S8/outils/deps_narrative.py`, sans Unreal). Les plugins d'un projet sont actifs par défaut (`Projects/Private/PluginManager.cpp` l.421-435). Hors Git (comme les autres packs). **Si le créateur installe le plugin Narrative complet, supprimer ce dossier** : les chemins restent les mêmes.
- **Tir réseau** (méthode de T05b gardée) : le client envoie l'œil, la visée, l'instant où il voit les autres et le **numéro du tir** ; le serveur rejoue les capsules à cet instant, calcule **lui-même** la dispersion (graine = numéro du tir + sel de la vie, le client prédit la même), trace (le premier mur arrête la balle), applique. Cadence : **crédit de tirs** (seau à jetons, 2 tirs d'avance au plus) au lieu d'un intervalle strict, pour qu'aucun tir honnête ne soit perdu quand les paquets arrivent groupés (50 ms, 1 % de pertes).

## 3. Les éléments et les décisions

### A1 — Catalogue (noms inventés, GD §13)

| Ligne `Armes.csv` | Nom affiché (inventé) | Modèle (InfimaGames) | Calibre | Où on la trouve | Décision, raison, jeu de référence |
|---|---|---|---|---|---|
| COUTEAU | « Canif » | `SM_Knife_Black` (Modular_Police) | — | départ | inchangé (GD §6) ; étui à la ceinture |
| PISTOLET | « Furet 9 » | ModernPistol | LÉGER | départ ; maisons | inchangé (GD §6) |
| PISTOLET_LOURD | « Taureau » | ModernRevolver | LÉGER | maisons (rare), armurerie | **ajouté** : 30 dégâts, 1,25 tir/s, barillet 6 : tue en 4 balles (2,4 s) ; arme de poing « lourde » comme le *Heavy Revolver* de *GTA Online* et le *Bronco* de *Payday 2* ; même stock que le pistolet (Apex : arme de poing = léger) |
| MITRAILLETTE | « Guêpe » | ModernSMG | LÉGER | supérettes, armurerie | inchangé (GD §6) |
| FUSIL_POMPE | « Bélier » | ModernShotgun | LOURD | armurerie, commissariat | **ajouté** : 8 plombs de 7 dégâts, 1,1 tir/s, 6 cartouches, 20 m, baisse de 70 % au-delà de 7 m : 2 tirs à bout portant ; arme d'intérieur (GTA, Payday, Hunt) ; stock lourd (arme d'armurerie) |
| FUSIL_ASSAUT | « Corsaire » | ModernAssaultRifle | LOURD | armurerie (rare), SWAT | **ajouté** : 10 dégâts, 9 tirs/s, 30, 60 m : 10 balles (1 s) ; l'arme « reine » des jeux de braquage (Payday, GTA) |
| MITRAILLEUSE | « Marteau » | ModernLightMachineGun | LOURD | armurerie seulement (très rare) | inchangé (GD §6) |
| FUSIL_PRECISION | « Faucon » | ModernSniper | LOURD | armurerie (très rare), toits du yacht (garde) | **ajouté** : 55 dégâts, 0,7 tir/s, 5, 150 m, lunette ×4,5 : 2 balles ; peu précis sans viser (on ne « tire pas à la hanche » au fusil de précision : CoD, Apex) |
| (lance-roquettes) | — | ModernRocketLauncher | — | — | **écarté** : il détruit une voiture d'un coup et casse la poursuite, cœur du jeu (GD §3) ; dans *GTA Online* c'est l'arme la plus citée par les joueurs comme « gâche-poursuite ». Modèle gardé pour le décor (armurerie, caisse militaire) si une session décor le veut |

Chaleur : on garde les 4 actes de `ChaleurActes.csv` (aucune ligne ajoutée) : pistolet lourd, fusil à pompe et fusil de précision = `TIR_PISTOLET` (+2 par tir) ; fusil d'assaut = `RAFALE_MITRAILLEUSE` (+10 par rafale : arme lourde d'armurerie). **Une rafale** (tirs séparés de moins de `rafale_pause_s` = 1 s, GD §6) **ne compte qu'une fois** : le premier tir porte l'acte, les suivants ne portent que le crime « tir » (douilles de S4, coup de feu entendu). Corrige T05b, qui comptait chaque balle de rafale.

Balles contre les voitures (% de la vie par balle, GD §6 pour les 3 premières) : pistolet 0,5 ; mitraillette 0,3 ; mitrailleuse 0,5 ; pistolet lourd 1,0 ; fusil à pompe 0,25 par plomb (2 % par tir) ; fusil d'assaut 0,5 ; fusil de précision 3,0 (on peut « casser le moteur » d'une voiture en fuite de loin : *GTA*).

### A2 — Deux armes portées (GD §6)

- 2 emplacements, **couteau compris** ; au départ : 1 = couteau, 2 = pistolet. Touches **1** et **2** (et la molette) prennent l'une ou l'autre. Sortir une arme prend `sortie_s` (pistolet 0,35 s… mitrailleuse 0,9 s, CoD) : le serveur refuse le tir avant.
- **Ramasser une 3e arme** (E sur l'arme au sol) : elle **remplace l'arme en main**, qui **tombe au sol** avec son chargeur (CoD DMZ). Si l'arme en main est le couteau et que l'autre emplacement est vide, la nouvelle va dans l'emplacement vide. Une arme du même modèle qu'une arme portée : ses balles vont dans la réserve (rien ne tombe).
- **Arme au sol** (`AHotPointArmeAuSol`) : visible de tous, ramassable par n'importe qui (E, instantané, 2 m) ; un **policier qui la ramasse la saisit** (scellés de S6, raison `ARME_SAISIE`) ; au bout de **5 min** elle part aux scellés (même règle que le sac, GD §7). Une arme trouvée en fouille arrive **avec un chargeur plein et un chargeur de réserve** (GTA : une arme ramassée « vient avec des balles »).
- Réapparition : couteau + pistolet, 36 balles légères, 0 lourde (GD §6).
- **Arrestation confirmée** (S5, GD §8-9 : « il garde 10 % et ses armes équipées ») : au retour au QG, les deux emplacements, leurs chargeurs et les réserves (au moins celles du kit) passent au nouveau personnage (`UHotPointArmesMonde`, abonné à `UHotPointPrison::TransferAuQG`) ; la saisie de 90 % du butin (`SaisirButin`, sac de S6) ne touche pas aux armes, qui ne sont pas dans le sac.

### A3 — Munitions

Deux stocks (GD §6) : **LÉGER** (pistolet, pistolet lourd, mitraillette ; 36 au départ, plafond 90) et **LOURD** (fusil à pompe, fusil d'assaut, mitrailleuse, fusil de précision ; 0 au départ, plafond 200). Chaque arme portée garde **son chargeur**. Rechargement : R, ou tout seul à chargeur vide ; changer d'arme l'annule (GD §6). Police IA : illimitées (GD §6). Boîtes : `ServeurAjouterMunitions(LEGER|LOURD, n)` (fouille, armoire du commissariat).

### A4 — Le tir

- **Modes** : coup par coup (pistolets, fusil à pompe, fusil de précision) ; **automatique en tenant le clic** (mitraillette, fusil d'assaut, mitrailleuse) ; le fusil à pompe et le fusil de précision ont leur temps de réarmement dans la cadence.
- **Dispersion** (degrés, `Armes_Tir.csv`) : hanche, visée, + mouvement (à pleine vitesse), + par tir (ouverture), plafond, retour par seconde. Premier tir précis en visée (CS2, Valorant). Chiffres : tableau du CSV, choisis pour que la mise à terre reste celle de GD §6 à 15 m en visée.
- **Fusil à pompe** : 8 plombs, chacun tracé ; un seul crime par tir.
- **Chute des dégâts** : colonnes de T03 (`degats_baisse_apres_m`, `degats_baisse_pct`).
- **Pas de bonus à la tête** : la tête doublerait la vitesse de mise à terre que GD §6 veut longue ; *The Division* le tient bas aussi. Écarté pour la version 1.
- Pas de tir en voiture ni à terre (GD §6, T05b). Le tir casse les vitres de la casse (déjà branché par `IHotPointCibleBalle`).
- **Règle du créateur du 11/11 (GD §12) « aucune limite » sur la position de tir et le rembobinage — remplacée** (droit donné le 11/11, 17 h 45) : sans aucune borne, un tricheur tire depuis l'autre côté d'un mur en envoyant un « œil » derrière sa cible, ce que l'essai « tricheur » du cycle doit refuser. On garde donc des bornes **qu'un joueur honnête n'atteint jamais** : l'œil est **ramené** (pas refusé) à 3 m au plus de celui du serveur, le rembobinage à 0,5 s au plus (un ping de 1 s aller-retour) ; aucun tir n'est jamais refusé pour ça. Référence : *CS2* et *Valorant* (le serveur valide la position du tireur), Lyra (le serveur vérifie la cible). À reporter dans GD §12 par la session documents.

### A5 — Visée et recul

- **Clic droit maintenu = viser** : champ de vision réduit (pistolets 72°, mitraillette 68°, fusils 62°, précision 22° avec lunette noire autour), mouvement de l'arme vers l'œil en `visee_duree_s` (0,15 à 0,35 s), dispersion de visée. L'état « vise » est envoyé au serveur (il décide de la dispersion) et vu des autres (pose).
- **Recul** : la caméra monte de `recul_vertical_deg` par tir (± `recul_horizontal_deg`), revient en `recul_retour_s` quand on cesse de tirer (Valorant) ; l'arme recule et se relève à l'écran ; plus fort à la hanche qu'en visée (×0,7 en visée).

### A6 — Bras et arme à la 1re personne

Bras du joueur (avec ses manches et sa peau), arme du pack, pose de l'arme (pistolet ou fusil), balancement en marchant, recul, rechargement, sortie. Couteau : tenu bas à droite, coup = geste d'attaque du mannequin (`Unarmed/Attack/MM_Attack_01..03`).

### A7 — Corps vu par les autres

Arme en main dans la main droite (point `HandGrip_R`), haut du corps en tenue de tir (pose et visée verticale qui suit le regard), tir, rechargement et sortie joués ; arme non tenue **visible** : pistolets à la **cuisse droite** (étui rigide `SKM_Holster_Hard_Black` du pack Modular_Police, porté en suiveur), couteau dans son **fourreau** à la ceinture (`SM_Holster_Black`), armes longues **dans le dos**. Rien de tout ça sur un serveur dédié (aucun affichage).

### A8 — Effets

Éclair à la bouche du canon (+ lumière brève), traceur (tous les tirs pour les armes de poing, 1 sur 2 en automatique), impact par matière (béton par défaut ; métal, bois, verre d'après la matière physique ou le nom du maillage), trou (décalque), douille éjectée (maillage de douille de l'arme). Sur un personnage : **pas de sang** (`STYLE.md` §7) : marqueur de touche et son seulement. Les **douilles au sol qui restent** sont celles de S4 (`UHotPointIndices`, un tas par tireur) : la douille éjectée est un effet qui disparaît en 2 s.

### A9 — Sons

Tir proche (portée 120 m) + queue lointaine (jusqu'à la distance de pertinence réseau, 150 m) ; mécanique (rechargement, sortie, rengainer, clic à vide) ; impacts (béton, métal, verre) ; couteau (fendre l'air, toucher). Hauteur par arme : revolver plus grave, mitraillette plus aiguë, fusil à pompe grave et fort. **Demande gardée** : la demande « Sons des armes » de `DEMANDES-ASSETS.txt` reste ouverte pour un vrai son par arme (le dossier Narrative n'a que pistolet et fusil).

### A10 — Écran

Réticule qui s'ouvre avec la dispersion (caché en visée), marqueur de touche (blanc ; rouge si mis à terre) avec son, munitions « chargeur | réserve », nom de l'arme et des 2 emplacements, barre de rechargement, lunette du fusil de précision. Dessiné en Slate par le composant (aucun fichier d'interface d'une autre session touché).

## 4. Chiffres (sourcés)

Voir `Data/Armes.csv` (gameplay), `Data/Armes_Tir.csv` (dispersion, recul, visée, modes), `Data/Armes_Visuels.csv` (modèles, points d'attache, sons, effets), `Data/Armes_Reglages.csv` (règles communes). Les 4 armes de GD §6 gardent leurs chiffres ; les 4 ajoutées suivent le tableau A1.

## 5. Ce qu'on demande aux autres (notes partagées)

- **S6 sacs** : dans la remise du butin (`UHotPointSacs`, `continue` sur ARME et MUNITIONS), appeler `UHotPointArmes::ServeurRecevoirButin(Bandit, Categorie, Objet, Quantite)` (aujourd'hui armes et munitions trouvées en fouille sont perdues).
- **Fouille (Butin.csv)** : lignes à ajouter : MAISON_COFFRE_PISTOLET_LOURD (5 %), ARMURERIE_COFFRE_FUSIL_ASSAUT (12 %), ARMURERIE_RATELIER_FUSIL_POMPE (25 %), ARMURERIE_COFFRE_FUSIL_PRECISION (6 %).
- **S10 police-swat** : `ServeurDonnerArme(Nom)` et `ServeurChoisirArme(Nom)` pour équiper policiers IA (pistolet, puis mitraillette et fusil à pompe aux paliers, SWAT fusil d'assaut, militaires fusil d'assaut et mitrailleuse) ; armoire du commissariat : `ServeurDonnerArme` + `ServeurAjouterMunitions`.
- **S4 scène de crime** : rien à changer (les tirs restent des crimes « tir » ; l'arme en main donne la douille) ; `Indices_Armes.csv` a déjà les 4 armes ajoutées.

## 6. Essais (étape 9)

`Source/HotPoint/Tests/HotPointT05cTest.cpp` : `HotPoint.T05c.Tables`, `Inventaire`, `Tir`, `Visuels`, `Reseau`, `ServeurDedie`, `Tricheur`, `Arrivee`, `Charge14` ; non-régression `T05a`, `T05b`, `T03`. Preuves : `Saved/Claude/S8/essais/`.

## Troisième vague (12/11) : le projet « CMC Mover Shooter Controller » extrait par le créateur

Inventaire par les noms seulement (règle du 11/11, 16 h) : 1 190 fichiers ; sons (`Audio` : armes, impacts, pas, ambiances), personnages et gestes du mannequin UEFN (`Characters/UEFN_Mannequin` : visée, accroupi, se relever), Blueprints d'un contrôleur sur le système de mouvement **Mover** (armes, caméras, inventaire, objets intelligents, IA).

| Élément du CMC | Décision | Raison, jeu de référence |
|---|---|---|
| Sons de tir par famille (`Audio/Weapon/MetaSounds/Presets` : pistolet, fusil, fusil à pompe, en couches proche et queue) | **pris** : son du tir de chaque arme (pistolets → pistolet ; mitraillette, fusil d'assaut, mitrailleuse, précision → fusil, hauteur propre ; fusil à pompe → le sien) | un vrai son par famille au lieu du seul pistolet/fusil de Narrative ; la queue lointaine de Narrative reste par-dessus (*Hunt*, *DayZ* : on entend de loin) |
| Rechargements, clic à vide, culasse (`Audio/Weapon/SoundWaves/Pistol`, `Rifle`, `Shotgun`) | **pris** : chargeur retiré au début, chargeur mis et culasse aux trois quarts du rechargement (`son_recharge_fin`), clic à vide par famille | le rechargement s'entend en deux temps comme dans *CoD*, *Payday* |
| Sifflement des balles qui passent (`MSS_Weapon_WhizBys`) | **pris** : une balle d'un autre qui passe à moins de 3 m de la tête siffle au point le plus proche | se sentir visé est l'une des sensations qui comptent le plus (*Battlefield*, *Hunt*, *Tarkov*) |
| Impacts (`Audio/Impact` : béton, chair, douilles, touche et cible tombée) | **pris** : impact béton, balle dans un corps (son seul, pas de sang), douilles qui tombent 0,4 s après le tir, marqueur de touche et de cible tombée | le retour « j'ai touché / il est tombé » de *Lyra*, *Valorant* |
| Atténuations et mélange du CMC (`Audio/Attenuation`, `Mix`, `Concurrency`) | **copiés** (dépendances des sons) mais nos atténuations restent celles du code | les leurs demandent le plugin de spatialisation ITD, pas activé chez nous (un avertissement au chargement, le son joue) |
| Grenade (explosions) | **écarté** pour l'instant | aucune grenade en V1 ; à proposer à S10 (SWAT) |
| Pas (`Audio/Foley`, 253 sons de baskets sur béton) | **pas pris par S8** | ce n'est pas le tir : signalé à la coordinatrice (pas des joueurs et des civils) |
| Gestes du mannequin UEFN (visée, accroupi, se relever) | **écarté** | squelette UEFN à recibler ; nos poses de pistolet et de fusil (squelette de Manny) suffisent ; l'accroupi armé relève de TA1 / S11 |
| Contrôleur Mover, caméras, inventaire, armes en Blueprint | **écarté** | changer de système de mouvement casserait la prédiction réseau déjà essayée (T08a, S5) ; notre tir est décidé par le serveur en C++ ; vue à la 1re personne (pas de caméra à la 3e) |

Copie : `Content/Audio` (213 fichiers, 44 Mo, **aucun fichier écrasé**, mêmes chemins que dans le CMC, hors Git par un `.gitignore` posé dans le dossier ; dépendances calculées sans Unreal par `Saved/Claude/S8/outils/deps_cmc.py`).

## 3e personne (12/11) : le tir branché sur la caméra de S16

Six questions (`TASKS/_METHODE.md` §2) :
1. Étape 4 de `PROCEDURE.md` (lieux à braquer et leurs systèmes : le tir en fait partie).
2. `GAME_DESIGN.md` §3 et §12 (12/11) : 3e personne par défaut, V, le serveur décide « depuis la caméra puis depuis l'arme » ; consigne du chef : caméra prise des packs par S16, pas chez S8.
3. Existe : notre tir serveur (T05b, T05c) ; caméra et visée 3e personne de CMC et Narrative (S16) ; la vue extérieure de S5 (menotté).
4. Fini quand : le joueur tire en 3e et en 1re personne, la balle va au centre de l'écran, un mur devant la tête l'arrête, vu pareil par 2 joueurs ; lanceur d'essai prêt.
5. Risques : réseau (le serveur part de la tête, la caméra ne donne que la direction), triche (caméra placée derrière un mur : la tête doit voir le point), autres sessions (S16 caméra, S5 touche V et corps, TP1 vêtements, S6 sac).
6. Du créateur : rien avant l'essai (note sur 20 du tir en 3e personne).

| Élément | Décision | Raison, jeu de référence |
|---|---|---|
| Départ du tir chez le client | la caméra montrée au joueur (`PlayerCameraManager`), quelle qu'elle soit ; direction = regard de la souris | la balle va au centre de l'écran, en 3e comme en 1re personne (*GTA V*, *The Division*) |
| Décision au serveur | (1) rayon de la caméra compté **à partir du plan de la tête** (rien entre la caméra et le tireur n'est touché) ; (2) **la tête doit voir le point** : un mur ou quelqu'un d'autre entre la tête et le point arrête la balle (marge 10 cm) ; dégâts selon la distance à la tête | pas de tir à travers un mur ou au coin d'un mur depuis l'épaule (*The Division*, *Gears of War* : la balle part de l'arme) ; un tricheur qui place sa caméra ailleurs ne peut toucher que ce que voit sa tête |
| Tête | haut de la capsule − 15 cm (`tir_tete_sous_sommet_cm`), accroupi compris (la capsule rapetisse au serveur) | calculable au serveur sans animation |
| Tolérance caméra–yeux | `Tir.csv` `oeil_tolerance_cm` 300 → **500** | une caméra à l'épaule est à 2,5-4 m des yeux ; au-delà, le serveur part des yeux |
| Prédiction | le client refait les deux rayons : traceurs et impacts au même endroit que le serveur | effet tout de suite et juste |
| Bras à la 1re personne | montrés seulement si la caméra montrée est à moins de 60 cm de la tête (`EstVueAuxYeux`) ; sinon l'arme portée est montrée au joueur | marche avec n'importe quelle caméra (S16, vue extérieure de S5) |
| Corps, vêtements, sac vus de soi en 3e personne | **à S16** (avec sa caméra) | une seule session décide de la vue ; code `MontrerSoi` proposé dans la note partagée |
| Touche V | **à S16** ; S5 a déplacé son survol sur F7 | — |
| Animations de tir 3e personne du CMC | absentes du paquet extrait (leurs Blueprints visent des poses UEFN manquantes) : on garde nos poses pistolet et fusil sur le corps (`UHotPointAnimArmes`) ; si S16 met une animation de CMC/Narrative sur le corps, l'affichage la reprend comme corps source | — |
| Soin coupé par un tir (demande de S5) | proposé à S5 : écouter le crime « Tir » déjà diffusé (pas de dépendance de compilation) | — |

Une caméra à l'épaule avait été écrite chez S8 dans la nuit (00 h 30), puis **retirée avant compilation** sur consigne du chef.

## Le tir passe sur Narrative Pro Arsenal (12/11 soir, note du créateur, décision du chef)

Créateur : « le système de 3e personne doit être pris des packs que j'ai fournis, avec le système de tir ». Chef : le tir bascule sur Arsenal (S16 mène l'intégration) ; armes, sons, règles serveur et essais de S8 s'y adaptent.

| Élément | Décision | Raison |
|---|---|---|
| Qui décide | Arsenal fait ce qui se voit et se tient (objets d'arme, visuels, animations, visée, caméra, entrées) ; **le serveur garde la décision** par `UHotPointCombatAbility` (`Weapons/HotPointCombatAbility.*`, dérivée de `UNarrativeCombatAbility`, plugin non modifié) | dans Arsenal le client dit ce qu'il touche (`NarrativeCombatAbility.h` l.147 : « TODO need to code a server-validation layer ») ; règle primordiale : le serveur décide |
| Client | `ApplyWeaponSpread` neutre : il n'envoie que sa visée (caméra montrée, direction) ; `FinalizeTargetData` joue les impacts prédits avec la même graine (`UHotPointArmes::PredireTirArsenal`) | effet tout de suite, au bon endroit |
| Serveur | `FinalizeTargetData` ignore les touches du client et rejoue le tir (`UHotPointArmes::ServeurTirerArsenal` : cadence à l'arrivée avec une demi-cadence de marge, dispersion à graine imposée, rembobinage à maintenant − ping, caméra puis tête, mur, chute des dégâts, chaleur et crime) ; les Blueprints du pack reçoivent SES impacts (sans acteur : effets seulement) | pas de triche par le client (touche inventée, sans dispersion, à travers un mur) |
| Dégâts | `GetAttackDamage` = 0 et `DefaultAttackDamage` = 0 : la santé reste `UHotPointSante` (S5) | une seule santé dans le jeu |
| Cadence | « RateOfFire » des Blueprints du pack (secondes entre deux tirs, 0,15 au départ) réglé à 1/cadence d'Armes.csv au lancement de la capacité : 2 capacités (coup par coup, automatique) pour 7 armes | chiffres dans nos CSV |
| Visée | étiquette `Narrative.State.Weapon.Aiming` (`.Local` chez le joueur qui vise) | même source que le pack |
| Armes | `Saved/Claude/S8/outils/creer_armes_arsenal.py` : 7 objets `/Game/Armes/Arsenal/BP_Arme_<LIGNE>` (enfants de `Weapon_DemoPistol` ou `Weapon_DemoRifle`) et 7 visuels `BP_ArmeVisuel_<LIGNE>` (maillages InfimaGames) ; chargeur, nom, munitions (`Ammo_Pistol` léger, `Ammo_Rifle` lourd), dispersion affichée tirés des CSV ; pièces des fusils (canon, garde-main, chargeur, lunette) montées en jeu par `UHotPointArmesMonde::MonterPiecesArsenal` | relançable, rien de dupliqué |
| Notre affichage | pas créé sur un personnage de Narrative (Arsenal montre l'arme) ; reste pour l'ancien personnage (filet) | pas d'arme en double |
| Correction de mire en visée (greffe) | **retirée** : l'essai la mesurait à 4,5 et 7 cm de l'axe sans converger, et l'affichage 1re personne passe à Arsenal (sa mire `ADSSightSocketName`) ; étape d'essai « mire » retirée | règle changée (affichage à S16), écrit ici |
| Sons | volume −40 %, queue lointaine retirée (`Armes_Visuels.csv`), réverbération coupée (code) | note du créateur « trop forts, résonnent trop » |
| Couteau | pas encore dans Arsenal | arme de mêlée : après le tir |

Reste : copies des capacités du pack reparentées sur `UHotPointCombatAbility` (S16) puis branchées par l'outil ; personnage reparenté sur `ANarrativePlayerCharacter` (S16, accord S5) ; essais T05c sur Arsenal ; lanceur du créateur (S16 : `Tools/Essayer_tir_narrative.bat`).

## Réglages ajustés pendant les essais (11/11)

- Mitraillette : dispersion à la hanche 2 → 1,6°, ouverture par tir 0,18 → 0,12°, plafond 3,5 → 2,5°, recul 0,45 → 0,3° ; fusil d'assaut : recul 0,55 → 0,4°, ouverture 0,14 → 0,12°, plafond 3 → 2,5° ; mitrailleuse : recul 0,5 → 0,38°, plafond 4 → 3,5°. Raison : à 10 m, un joueur qui ne compense pas le recul ratait 2 balles sur 3 (essai réseau) ; une mitraillette de jeu de braquage se tient bien de près (*Payday 2*, *GTA Online*). Après : 11 sur 11 et 13 sur 13.
- La cadence est comptée par arme (emplacement) : changer d'arme et revenir ne la contourne pas, et une arme sortie n'hérite pas de la cadence de la précédente.
- Sons d'impact : les sons « destruction » du dossier Narrative dépendent de fichiers absents (`/Game/Audio/...`) : remplacés par ses impacts de mêlée sur pierre et métal, et le verre brisé de `Crash_and_Smash-Designed`.

## Pour l'essai du créateur (étape 10)

Dans la ville (ou n'importe quelle carte), console (touche ²) : `HotPoint.Armes.Essai` pose les 7 armes à feu devant soi avec des munitions pleines ; E pour en prendre une (celle en main tombe), 1 et 2 ou la molette pour changer, clic gauche pour tirer (tenu pour les automatiques), clic droit pour viser, R pour recharger. `HotPoint.Armes.Donner FUSIL_ASSAUT` met une arme en main. Note sur 20 : la sensation du tir (son, recul, visée), la vue des bras, l'arme vue sur les autres.

## Rapport

- **Fait** : 8 armes (7 à feu du pack InfimaGames + couteau de Modular_Police ; lance-roquettes écarté), 2 emplacements couteau compris, ramasser et lâcher, police qui saisit, munitions léger et lourd, tir décidé par le serveur (dispersion calculée par lui, graine imposée, cadence sur l'instant annoncé, plombs, chute des dégâts, rafale comptée une fois), visée, recul, bras à la 1re personne avec la peau et les vêtements du joueur, corps vu des autres (animation C++ par-dessus l'animation d'origine, gestes de S5 gardés), arme à l'étui ou dans le dos, éclair, lumière, traceur, impacts par matière, sons (dossier Narrative, contenu seul), écran (réticule, munitions, marqueur), armes gardées au retour au QG (S5), commandes d'essai.
- **Preuve** : `Saved/Claude/S8/compil.log` (code 0) ; `Saved/Claude/S8/essais_HotPoint_T05c/tests.log` puis `essais_HotPoint_T05c_Tir`, `essais_HotPoint_T05c_Reseau_..._Tir` (8/8 verts) ; non-régression `essais_HotPoint_T03_HotPoint_T05a_...` (T05a 4/4, T08a 23/23 dont BlessesReseau relancé seul, T04c 5/6 : Photos demande un écran) et `essais_HotPoint_T05b_Pistolet_HotPoint_T08a_BlessesReseau`. Charge à 14 mitraillettes : 672 tirs en 5 s, 0,42 ms de tir par image au serveur, 11 Ko/s reçus par un joueur.
- **Reste** : l'essai du créateur ; un son propre par arme (demande d'assets) ; S6 doit appeler `ServeurRecevoirButin` dans sa remise du butin (note partagée) ; lignes d'armes à ajouter à `Butin.csv` (fouille) ; S10 équipe ses policiers avec `ServeurDonnerArme`.
- **Vu en passant, pas à S8** : `HotPoint.T03.Tables/Livrees/Coherence` rouges : `Butin.csv` et `Lieux.csv` ont 40 lignes et une catégorie SOIN que les tables livrées et T03 ne connaissent pas encore (fouille, S13).

### Rapport du 12/11 (22 h 20) : tir décidé par le serveur sur Narrative Pro Arsenal, 3e personne

- **Fait** : `UHotPointCombatAbility` (mère des capacités de tir `GA_PC_*` de S16) : le client n'envoie que sa visée, le serveur rejoue le tir avec nos règles (cadence, dispersion, rembobinage, caméra puis tête, mur, dégâts à `UHotPointSante`), les effets du pack jouent les impacts du serveur ; dégâts d'Arsenal à zéro. 7 armes à feu en objets Arsenal (`Content/Armes/Arsenal/BP_Arme_<LIGNE>` et `BP_ArmeVisuel_<LIGNE>`, outil `Saved/Claude/S8/outils/creer_armes_arsenal.py`). Caméra 3e personne prise des packs (S16), ma caméra d'épaule retirée ; balle comptée depuis la caméra puis vérifiée depuis la tête. Sons : volume × 0,6, sans réverbération ni queue (note du créateur).
- **Preuve** : compilations R1, R9, R14 vertes ; mon essai 3e personne compilé dans la R17 de S16 (22 h 17, verte) ; `Saved/Claude/S8/essais_r17.txt` : T05c 8/8 verts (3e personne : − 30 depuis la caméra à 2,6 m de la tête, 0 avec un mur devant la tête).
- **Décision** : le cube de correction de mire (1re personne) est retiré : il ne convergeait pas (4,5 / − 7,1 cm) et l'affichage passe à Arsenal.
- **Reste** : le couteau en objet Arsenal ; des essais T05c qui tirent avec les armes Arsenal sur le pion du pack (aujourd'hui : notre composant, mêmes règles) ; l'essai du créateur (note sur 20) avec `Tools/Essayer_tir_narrative.bat` de S16. Liste des armes et point d'entrée d'équipement donnés à S14 (salon) : note `s8-armes-tir-pour-s14-salon.md` ; point d'entrée : `HotPointNarrativeKit::ServeurEquiper` (S16).
- **Non vérifié** : la sensation à l'écran (aucun essai avec écran de ma part) ; le tir Arsenal à 2 PC.

## Prendre dans les packs avant leur suppression (13/11, §11 de `SOUS-SESSIONS-ASSETS-1111.md`)

Catalogues lus : `Saved/Claude/Ressources/Exploration_1311/armes_tir.md`, `narrative_neostack.md`, `deplacements_camera.md`. Liste exacte des fichiers gardés, dépendances comprises : `Saved/Claude/S8/garder_packs.txt` (outil `Saved/Claude/S8/outils/garder_packs.py`, sans Unreal) : 557 fichiers, dont 120 du pack TPS/FPS (16 Mo) ; le reste, ce sont les armes Infima déjà utilisées et `_Common`.

| Élément | Décision | Raison (jeu de référence) |
|---|---|---|
| Courbes de recul et dispersion `FC_*`, table `DT_FirearmLibrary` (9 armes TPS) | **Pris en chiffres** → `Data/Armes_Recul.csv` (outil `lire_courbes_tps.py`, dans l'éditeur, après le gel du 12/11 au soir) ; le dossier `FirearmTP` reste jusque-là | Valeurs de ressenti déjà réglées par arme ; le serveur garde la décision (la dispersion reste tirée par lui) |
| Système de tir TPS (`FirearmSystem`) | **Référence seulement** : Arsenal reste la base, le pack TPS ne la remplace pas | Notre couche serveur sur Arsenal est faite et verte (T05c) ; le tir TPS est un balayage décidé chez le tireur, à réauditer en entier pour un gain nul |
| Grenades (frag, à manche, choc, fumée ×2), mines, piège, plaque d'armure, soins : objets 3D | **Pris** (`Demo/Meshes/Equipments`, 24 fichiers) ; logique Blueprint **laissée** (liée à l'inventaire et au personnage du pack, décidée chez le client) | On recode en C++ côté serveur ce qui entre dans le jeu |
| Fumées Niagara `NS_SmokeBomb`, `NS_SmokeGrenade` | **Pris** | Fumigène des voleurs pour décrocher (*Payday 2*, bombe fumigène) ; grenades de fumée du SWAT (S10) |
| Règle proposée (pour `GAME_DESIGN.md`, au chef) | Voleurs : fumigène ; SWAT et militaires IA : frag et choc ; **mines et piège à ours : pas en V1** | Parties de 40 min à 14 : les mines poussent au camping et au harcèlement (*GTA Online*, mines de proximité très critiquées) ; objets gardés pour plus tard |
| Plaque d'armure | **Objet pris** ; règle à S5 (santé) : plaque consommable qui protège avant la santé | *Call of Duty: Warzone*, *The Division* ; le gilet du policier peut s'y appuyer |
| Sons TPS (manipulation, impacts, équipements, ramassage ; 91 fichiers) | **Pris** ; les tirs de démo seulement en attendant le pack d'armes du créateur | Aucune autre source de sons de manipulation (chargeur, verrou, douilles) |
| Impacts par matière, douilles, traceurs, flash de bouche | **Narrative** (Niagara, `Core/VFX` : Impacts, MuzzleFlash) ; douilles = maillages Infima ; effets Cascade du pack TPS **laissés** | Niagara plutôt que Cascade (ancien système) ; Arsenal les joue déjà |
| `Core/VFX/VehicleDamage` de Narrative | **S2** (fumée du moteur cassé, T02h) | Pas une arme |
| Accessoires | **Pris** : `_Common` d'Infima (silencieux, laser, 2 lunettes, 3 poignées, matières de lunette, 4 réticules) et accessoires d'Arsenal (silencieux, point rouge, ACOG ; `WeaponAttachmentItem`) | Système d'accessoires d'Arsenal = le nôtre ; maillages Infima pour nos armes |
| Inventaire et ramassage TPS | **Laissé** (sons de ramassage pris) | Un seul inventaire : celui d'Arsenal, répliqué, plus notre sac (S6) |
| Cible d'entraînement `WeaponRangeDoll` | **Laissée** | Nos essais ont leurs cibles ; les cibles d'armurerie sont à S13 |
| Poses 1re personne, bras simples, bipied (sources Blender) | **Laissés** (copies déjà dans `Saved/Claude/Ressources/Sources_gardees/ArmesInfima`) | La 1re personne vient d'Arsenal (S16) |
| Lunette en interface, réticule | **S14** | Interface |
| Animations de tir, rechargement, visée | **S16** | Personnage |

Sources Blender des armes (`D:\Hot Point\Assette\modern-bundle…`) : **pris** pour S8 (rien de plus que `Content` et les copies mises de côté).

## PAUSE 13/11

- **Fait** : tir de Narrative Pro Arsenal décidé par le serveur (`UHotPointCombatAbility`), 7 armes à feu en objets Arsenal, 3e personne des packs, sons plus doux ; T05c 8/8 verts, enregistré (commit `c06ea709`, branche TM3). Note armes et point d'entrée d'équipement pour S14. Inventaire de ce qu'on prend dans les packs (section ci-dessus, `Saved/Claude/S8/garder_packs.txt`, note partagée `s8-armes-tir-pris.md`).
- **R25** (règle des 2 armes à feu dans l'inventaire d'Arsenal + essai `HotPoint.T05c.Arsenal`, le vrai clic sur le pion du pack) : **fait** : compilée à 01:06 (verte) ; `Saved/Claude/S8/essais_r25.txt` : T05c **9/9 verts**. Essai Arsenal : le serveur équipe l'invité (pistolet, fusil ; la mitraillette, 3e arme, ressort), pistolet en main, touche R, puis un vrai clic par les étiquettes d'entrée du pack (`Narrative.Input.Attack`) : 1 tir rejoué par le serveur, santé de l'hôte 100 → 88, vue 88 chez l'invité. Règle : 2 armes à feu au plus (`UHotPointArmes::ArmesArsenalMax`), une principale et une secondaire comme *Payday 2*, le couteau à part.
- **Reste** : report des courbes et de la table du pack TPS dans `Data/Armes_Recul.csv` (outil prêt : `Saved/Claude/S8/outils/lire_courbes_tps.py`, dans l'éditeur) ; grenades (fumigène des voleurs, frag et choc pour SWAT et militaires, côté serveur) ; plaque d'armure (règle avec S5) ; couteau en objet Arsenal ; essai du créateur (note sur 20).
- **Prochaine étape** : lancer `lire_courbes_tps.py` dans l'éditeur, écrire `Data/Armes_Recul.csv` et dire « FirearmTP pris » dans `s8-armes-tir-pris.md` ; puis grenades côté serveur (fumigène d'abord) ; non vérifié : le tir Arsenal à l'écran et à 2 PC.

## Reprise du 13/11 : recul du pack TPS et grenades du serveur

**Recul (pris du pack TPS/FPS)** : table `DT_FirearmLibrary` et 83 courbes `FC_*` lues dans l'éditeur sans rien modifier (`Saved/Claude/S8/outils/lire_courbes_tps.py` → `Saved/Claude/S8/tps_armes.txt`). Les courbes de montée et de côté sont fonction du temps de tir continu : lues aux instants de nos tirs (`motifs_recul.py`), elles donnent par arme **5 colonnes de `Data/Armes_Tir.csv`** (accord du chef : pas de fichier à part) : `recul_source`, `recul_motif_v`, `recul_motif_h`, `recul_aleatoire_pct` (50), `recul_retour_delai_s`.

| Décision | Raison (jeu de référence) |
|---|---|
| Recul en **motif** : même suite de coups à chaque rafale (monte, droite la 1re seconde, puis gauche), 50 % de hasard restant sur le côté | Un recul qui s'apprend et se compense (*Counter-Strike*, *Rainbow Six Siege*) ; c'est ce que le pack TPS fait aussi |
| Côté du motif en fois la montée (0,42 puis −0,28), pas en fois `recul_horizontal_deg` | Ce rapport vient des courbes du pack ; nos amplitudes de côté étaient faites pour un hasard qui s'annule et dériveraient trop |
| Arme source : PISTOLET ← Pistol, PISTOLET_LOURD ← PistolPower, MITRAILLETTE ← PistolBurst, FUSIL_ASSAUT et MITRAILLEUSE ← AssaultRifle, FUSIL_POMPE ← Shotgun, FUSIL_PRECISION ← SniperRifle | Famille et cadence les plus proches ; le pack n'a pas de mitrailleuse |
| Cadence, chargeur, dispersion du pack : **non repris** | Nos chiffres sont réglés et vérifiés par les essais (serveur) |
| Recul de la caméra ajouté au **pion du pack** (`UHotPointReculCamera`, joueur local seulement) | Arsenal ne fait que secouer l'arme (`RangedWeaponItem.h`, impulsion) ; la visée ne montait pas |

**Grenades décidées par le serveur** (partage tranché par le chef : S8 le système, S16 le geste de lancer) : `Data/Grenades.csv`, `Weapons/HotPointGrenades.*` (composant posé par `UHotPointArmes` au serveur, acteurs `AHotPointGrenade` et `AHotPointFumee`).

| Sorte | Pour qui | Règle | Référence |
|---|---|---|---|
| FUMEE | voleur, 1 au plus | mèche 1,5 s, nuage de 4,5 m pendant 18 s qui coupe la vue (`UHotPointGrenades::FumeeEntre`, pour les policiers IA de S10) | *Payday 2*, *CS2* |
| CHOC | SWAT IA | 7 m, étourdit 3 s au centre (1,5 s au bord) : ni tir, ni rechargement, ni changement d'arme ; marche à 40 % | *Ready or Not* |
| FRAG | militaires IA (44:00) | 6 m, 150 au centre, 20 % au bord, rien derrière un mur | règle de S16 : aucune grenade qui tue pour les joueurs |

Points d'entrée : `UHotPointGrenades::ServeurDonner(Sorte, N)` (salon S14, armoire du SWAT S10), `ServeurLancer(Sorte, Oeil, Direction)` (IA), `Lancer(Sorte)` (geste du joueur, S16). Le serveur vérifie la sorte, le stock, la cadence, l'œil (borne de `Tir.csv`), à terre, menotté ou étourdi.
Non fait : voile blanc à l'écran de l'étourdi (S14, interface), dégâts des grenades aux voitures, chaleur du lancer de fumigène.

**Résultat (13/11, 14 h)** : compilations R52 (11:04), R56 (12:05), R57 (12:33), R58 (12:59) vertes ; tables `DT_ArmesTir` (+5 colonnes) et `DT_Grenades` (nouvelle) régénérées par `Atelier.CreerTablesArmes`. Essais (`Saved/Claude/S8/essais_HotPoint_T05c/tests.log`) : **10 sur 11 verts** dont `HotPoint.T05c.MotifRecul` (fusil d'assaut sur 20 tirs : montée 5,5°, 1,5° à droite puis retour), `HotPoint.T05c.Arsenal` (recul chez l'invité : montée 0,98°, côté 0,41°) et `HotPoint.T05c.Grenades` (frag à 3 m : 100 → 12 vu des deux côtés ; derrière un mur : rien ; choc : étourdi des deux côtés, tir refusé, puis il se reprend ; fumigène lancé par l'invité : nuage chez tous, vue coupée, 2e refusé). `Charge14` rouge (1,38 ms) dans la série d'une heure sur machine chargée ; **relancée seule, machine calme, à 16:40 : verte, 0,55 ms de tir par image au serveur à 14 tireurs (budget 1,0), 12,6 Ko/s reçus par l'invité** (`Saved/Claude/S8/essais_charge14.txt`). **T05c 11/11 verts.**
Leçon : un militaire IA posé avec un état de joueur passe `IsPlayerControlled()` ; un joueur se reconnaît à son `APlayerController`. Une grenade lâchée à 15 m/s rebondit au hasard : les essais la posent à un point fixe (`AHotPointGrenade::PoserPourEssai`).
Non vérifié : les grenades et le recul à l'écran ; le voile de l'étourdi (S14) ; le geste de lancer (S16).

## Après l'essai du créateur (13/11, 19 h) : « je n'entends pas les tirs », « tirer depuis le viseur »

- **Cause du silence** (trouvée avec S16) : le son, le flash et l'impact du pack partent du signal `GameplayCue.Weapon.Fire`, envoyé par `GA_CombatAbilityBase` (Blueprint du pack) dans son `HandleTargetData`. Nos capacités `GA_PC_*` sont rattachées directement à `UHotPointCombatAbility` (C++) : ce maillon sautait, `HandleTargetData` était vide. Et le moteur ne cherchait les récepteurs de signaux (`GC_WeaponBurst`) que dans `/Game` (S16 a déclaré `/NarrativePro/Pro/Core/Abilities/Cues` dans `Config/DefaultGame.ini`).
- **Correctif S8** : `UHotPointCombatAbility::HandleTargetData_Implementation` envoie le signal (un par tir, le premier plomb ; `.NoImpact` si la balle part dans le vide ; l'objet d'arme en `SourceObject`, comme le pack), sans les dégâts d'Arsenal ; ligne de journal « Tir Arsenal : signal … envoyé ». Compilé vert à 19:26 ; `HotPoint.T05c.Arsenal` vert : signal chez le tireur (prédit) et au serveur (pour les autres).
- **Non vérifié** : le son à l'oreille (essais sans écran ni son) : capture et journal du vrai lanceur par S16, jugement du créateur.
- **Visée dans le viseur** : S16 la fait (prise `Socket_ADS` posée en mémoire) ; S8 a relevé la ligne de mire de chaque arme (`Saved/Claude/S8/viseurs.txt`, note `s8-armes-tir-pour-s16-viseurs.md` : Z ≈ 4,6 à 12,9 cm, estimations à ±1 cm ; point rouge sur le fusil d'assaut, lunette sur le sniper).
- **Armes montées dans la main** (demande de S16, capture « visée » : les gants cachaient le pistolet) : la pose des mains du pack est faite pour ses armes (origine dans la poignée) ; les nôtres sont décalées vers le haut, dans le repère de leur maillage, de l'écart de hauteur de mire avec l'arme du pack (pistolets : 10,6 ; armes longues : 15,3) : PISTOLET +6,0, PISTOLET_LOURD +5,4, MITRAILLETTE +8,3, FUSIL_POMPE +8,3, FUSIL_ASSAUT +5,9, MITRAILLEUSE +3,3, FUSIL_PRECISION +2,4 cm (`WieldAttachmentConfigs` des 7 `BP_Arme_*`, mains droite et gauche ; outil `Saved/Claude/S8/outils/decaler_prise_main.py`, relançable). Non vérifié à l'écran : capture de S16.
- **Visée des armes longues** : nos 5 visuels héritent de `BP_WeaponVisual_Rifle`, qui pose les mires du fusil du pack (`IronSights` / `LocalIronSights` = `SM_Rifle_Ironsight`) comme accessoire de l'emplacement `Scope` ; `BP_WeaponVisual_Firearm` vise alors par cet accessoire (`GetSightTransform`), pas par la prise du maillage : d'où l'œil mesuré par S16 au fusil d'assaut (22 ; 0 ; 19). À trancher avec S16 (relevé `Saved/Claude/S8/visuels_composants.txt`).
- **Mires du pack retirées** (partage S8 / S16 du 13/11 au soir) : maillage vidé de `IronSights` et `LocalIronSights` dans nos 5 visuels longs (`Saved/Claude/S8/outils/vider_mires_pack.py`, vérifié par un second éditeur : `visuels_composants.txt`) ; S16 accroche ces composants à la prise `Socket_ADS` qu'elle pose sur nos maillages, pour que la visée tombe sur l'œil quel que soit le chemin du pack.
- **Arrêt des réglages de visuels, de mires et de visée** (consigne §24, 13/11, 21 h 54 : le créateur envoie un pack complet pour le déplacement et les armes) : ce qui marche reste dans `Tools\Jouer.bat`. S8 garde les règles du serveur (dégâts, 2 armes, recul, grenades, charge à 14), les données `Data/Armes*.csv`, `Data/Grenades.csv` et les essais T05c, pour les brancher sur le nouveau pack à son arrivée.
- **`HotPoint.TP1.Donnees.Armes` rouge** : les 4 armes ajoutées le 11/11 (PISTOLET_LOURD, FUSIL_POMPE, FUSIL_ASSAUT, FUSIL_PRECISION) n'ont pas de place dans `Data/Personnages/PointsArme.csv` (fichier des personnages). Correctif donné au chef pour S5 : PISTOLET_LOURD à l'étui du pistolet, les 3 fusils au dos (DOS et DOS_CROISE), puis la table livrée.

## À faire à l'arrivée du pack d'armes du créateur

- **Essai `HotPoint.TP1.Donnees.Armes`** (rouge depuis le 11/11 : 4 armes sans place où se ranger). Correctif de 3 lignes dans `Data/Personnages/PointsArme.csv` (fichier des personnages, avec S5 : `local_2f1dbac7-951c-4686-8c2f-2ca1d20153c8`), à adapter à la liste d'armes du nouveau pack :
  - `ETUI_PISTOLET` : colonne `armes` = `PISTOLET|PISTOLET_LOURD` ;
  - `DOS` : colonne `armes` = `MITRAILLETTE|MITRAILLEUSE|FUSIL_POMPE|FUSIL_ASSAUT|FUSIL_PRECISION` ;
  - `DOS_CROISE` : même colonne, même liste ;
  - puis régénérer la table livrée des points d'arme (essai `HotPoint.TP1.Donnees.Livrees`) et relancer `HotPoint.TP1.Donnees.Armes`.
  Reporté par le chef (13/11 au soir) : le nouveau pack va sans doute changer la liste des armes.
- Brancher les règles du serveur (dégâts, 2 armes à feu, recul en motif, grenades, cadence, charge à 14) et les données `Data/Armes*.csv`, `Data/Grenades.csv` sur les armes du pack ; relancer les essais T05c.

## Pack de sons d'armes du créateur (13/11, 22 h 40) : étude sans Unreal

Étude complète : note partagée `s8-armes-tir-sons-modern-weapons.md`. Résumé : plugin `Modern_Weapons_AIO` (code C++ simple, rien de bloquant en 5.8 ; à surveiller : pointeurs nus des `UPROPERTY`), 33 armes (coup, couche lointaine, rafale en boucle, fin, queue, silencieux), douilles par calibre et par surface, mixage intérieur / extérieur ; **aucun son de rechargement**. Sa voie « multijoueur » est décidée par le client (le serveur renvoie à tous ce qu'un joueur demande) : **non utilisée**.
**Décision** : un déclencheur unique décidé par le serveur, `MulticastSonTir` envoyé quand `ServeurTirer` / `ServeurTirerArsenal` accepte un tir, joué par un composant local `UHotPointSonsArmes` qui appelle les fonctions locales du pack ; indépendant de la base du joueur (Narrative aujourd'hui, autre pack demain), comme dans les jeux réseau où le serveur valide le tir et diffuse l'effet (*Valorant*, *CS2*). Sons proposés par arme dans la note ; le créateur tranche à l'oreille.
- **Contre-ordre du 13/11, 22 h 51** (le créateur : « ne continue pas ce système, un asset a été donné ») : le pack de sons ne se branche PAS sur les tirs de Narrative. Rien n'a été posé ni compilé. Brouillon gardé pour la nouvelle base : `Saved/Claude/S8/plugin_sons/Modern_Weapons_AIO` (plugin prêt, sans Binaries ni Intermediate, `.uplugin` sans version 5.5), `Saved/Claude/S8/brouillon/` (`UHotPointSonsArmes`, colonne `son_pack`, `MulticastSonTir`, essai), outil `couper_son_tir_narrative.py`. **Demain**, après la pose de FPSMultiplayerTemplate6 par S16 (consigne §26) : voir les sons que ce modèle a déjà, puis brancher le pack sur la nouvelle base, son décidé par le serveur.
