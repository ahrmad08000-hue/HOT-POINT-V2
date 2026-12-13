# TM4 — Circulation civile : des voitures qui font vivre la ville sans gâcher les poursuites

| Champ | Valeur |
| --- | --- |
| Statut | **en cours (11/11)** : étude et méthode écrites (§1), code écrit (`Source/HotPoint/Circulation/`), données (`Data/Circulation*.csv`) ; compilation et essais : §6 |
| Agent | Sous-session **S3 circulation** (vague des assets du 11/11, `TASKS/SOUS-SESSIONS-ASSETS-1111.md`), lancée par la coordinatrice |
| Modèle | Opus 5.5 |
| Réseau | **Le serveur décide de tout** : il fait apparaître, conduit, retire les voitures ; les clients ne font que prédire leur place le long des mêmes voies. Aucune fonction appelable par un client. Essais : `HotPoint.TM4.Reseau`, `.ServeurDedie`, `.Charge` (14 joueurs) |
| Branche | `agent/claude/TM3-ville-neuve`, enregistrée par `python -I -B Tools/ville_neuve/enregistrer.py "…" --seulement=<chemins S3> --pousser` |
| Dépend de | Plan des routes de la carte (`Data/VilleNeuve/Graphe_VilleNeuve.json`, carte-tm3) ; modèles 3D de la circulation : S2 (TC1 E6, `Data/CarrosseriesLegeres.csv`) ; sirène, klaxon et moteur : S1 ; conducteur visible : pnj-civils (TM2) |
| Reprend | La partie « circulation des voitures civiles » de `TASKS/TM2-circulation-pietons.md` (la session pnj-civils garde les piétons) |

## Objectif

Des voitures particulières légères, pilotées par l'IA du serveur, roulent dans toutes les rues de `L_VilleNeuve` : elles s'arrêtent aux feux, cèdent dans les carrefours, se rangent devant la sirène, fuient les coups de feu, contournent un obstacle, klaxonnent, et sont projetées par un choc avec leur vraie masse. Elles ne sont **ni volables ni conduisibles** (`GAME_DESIGN.md` §6), il n'y a ni bus ni camion (V1), et elles coûtent peu au serveur et au réseau à 14 joueurs.

## Six questions (`TASKS/_METHODE.md` §2, 12/11)

1. **Étape** : 7 de `PROCEDURE.md` (circulation) ; consigne du 12/11 : finir, enregistrer, puis **pause** (la carte passe à 2 km², le réseau de routes changera).
2. **Règle** : `GAME_DESIGN.md` §6 (voitures légères, ni volables ni conduisibles, pas de bus ni de camion ; serveur qui décide) ; à 2 km², les chiffres de densité et d'apparition (§2 E4) seront à refaire avec la nouvelle carte.
3. **Existant** : code `Source/HotPoint/Circulation`, réseau construit depuis `Graphe_VilleNeuve.json` (il suivra la nouvelle carte sans retouche), modèles de S2.
4. **Fini quand** : les 7 essais `HotPoint.TM4.*` sont verts, preuves en §6, enregistré.
5. **Risques** : réseau (mesuré, §6), coût serveur (0,5 ms à 14 joueurs), compilation commune (file `FILE-UNREAL.md`, rang R7).
6. **Besoin du créateur** : aucun maintenant ; plus tard, un essai en voiture dans la ville (note sur 20) quand la carte de 2 km² sera faite.

## Tableau de suivi (cycle complet, `TASKS/_CYCLE_COMPLET.md`)

✅ fait (preuve) · ⏳ en cours · 🔗 attend une autre session (nommée) · ❓ question au créateur. Colonnes : 1 se renseigner, 2 fiche, 3 données, 4 serveur, 5 contenu, 6 interface, 7 deux camps et PNJ, 8 liens, 9 essais, 10 essai du créateur, 11 revue, 12 clôture.

| Élément | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| E1 Réseau des voies (depuis le plan) | ✅ §1 | ✅ | ✅ Graphe, Routes.csv | ✅ | — | — | — | ✅ carte-tm3 | ⏳ | ⏳ | ⏳ | ⏳ |
| E2 Conduite (IDM, virages, sols, pluie) | ✅ §1.2 | ✅ | ✅ Reglages, Surfaces | ✅ | — | ✅ feux stop | — | ✅ HotPointCiel | ⏳ | ⏳ | ⏳ | ⏳ |
| E3 Carrefours (feux, réservation, giratoires) | ✅ §1.3 | ✅ | ✅ | ✅ | ✅ feux de la carte | ✅ clignotants | — | — | ⏳ | ⏳ | ⏳ | ⏳ |
| E4 Apparition, retrait, densité 14 joueurs | ✅ §1.5 | ✅ | ✅ | ✅ | — | — | — | — | ⏳ | ⏳ | ⏳ | ⏳ |
| E5 Sirène et joueur bloqué : se ranger | ✅ | ✅ | ✅ | ✅ | — | ✅ clignotant droit | ✅ police | ✅ S1 (sirène `GetSirene`) | ⏳ | ⏳ | ⏳ | ⏳ |
| E6 Coups de feu : panique | ✅ | ✅ | ✅ | ✅ | — | ✅ klaxon | ✅ | ✅ OnCrime | ⏳ | ⏳ | ⏳ | ⏳ |
| E7 Obstacles, contournement, klaxon | ✅ | ✅ | ✅ | ✅ | 🔗 S1 (son) | ✅ | ✅ | — | ⏳ | ⏳ | ⏳ | ⏳ |
| E8 Chocs : physique, détresse, retour, épave | ✅ §1.4 | ✅ | ✅ | ✅ | — | ✅ détresse | ✅ | ✅ voitures joueurs | ⏳ | ⏳ | ⏳ | ⏳ |
| E9 Réseau : prédiction, pertinence, tricheur, arrivée | ✅ §1.6 | ✅ | ✅ | ✅ | — | — | — | — | ⏳ | — | ⏳ | ⏳ |
| E10 Apparence : modèles, teintes du pack, roues, feux | ✅ | ✅ | ✅ Voitures, Couleurs | — | ✅ S2 (12 modèles ; repli : silhouettes) | ✅ contrat CPD | — | — | ⏳ | ⏳ | ⏳ | ⏳ |
| E11 Sons : klaxon, moteur léger | ✅ | ✅ | ✅ `klaxon_son` | ✅ compteur | 🔗 S1 | — | — | — | ⏳ | ⏳ | ⏳ | ⏳ |
| E12 Conducteur visible derrière les vitres | ✅ | ✅ | — | — | 🔗 pnj-civils | — | — | — | — | ⏳ | ⏳ | ⏳ |

## 1. Étude (étape 1)

### 1.1 Comment les jeux appréciés font leur circulation

| Jeu | Ce qu'on y voit (comportement observé par les joueurs) | Ce qu'on prend |
|---|---|---|
| *GTA V* / *GTA Online* | Voitures sur un réseau de « nœuds de route » à voies ; feux et priorités ; elles se rangent devant une sirène, fuient les coups de feu, klaxonnent ; elles apparaissent hors de la vue et disparaissent loin ; moins de circulation en ligne qu'en solo | Réseau de voies, réactions sirène et tirs, apparition hors de vue, densité plus basse en ligne |
| *GTA IV* | Circulation physique, choc qui projette ; conducteurs qui cèdent aux sirènes | Physique au choc, rangement |
| *Watch Dogs 2* | Feux de la ville, conducteurs qui klaxonnent et fuient le chaos | Feux réels, klaxon |
| *Mafia : Definitive Edition* | Circulation qui respecte feux et vitesse | Feux et vitesse de ville (50 km/h) |
| *Cyberpunk 2077* | Critiqué à sa sortie : voitures qui attendent sans fin derrière un obstacle | **Leçon** : toujours contourner ou dégager (E7) |
| *Need for Speed Heat* | La circulation est un obstacle des poursuites ; légère ; projetée au choc | Densité modérée, physique au choc |
| *Forza Horizon 5* | Voitures sur leurs voies, deviennent physiques au contact ; même circulation pour tous en ligne | Simulation unique au serveur, physique au contact |
| *The Crew Motorfest* | Monde ouvert en ligne avec circulation ; chocs qui écartent les voitures | Coût réseau tenu |
| *Sleeping Dogs* | Les poursuites se jouent dans la circulation (percuter) | Chocs utiles en poursuite |
| *Driver : San Francisco* | Circulation dense, voies d'en face comme défi | Voie d'en face libre pour contourner |
| *Payday 2* | Pas de circulation roulante | Rien : notre ville est un monde ouvert |

### 1.2 Méthode technique retenue (éprouvée) et pourquoi

1. **Réseau de voies construit depuis notre plan** (`Graphe_VilleNeuve.json`, écrit par `Tools/ville_neuve/plan.py`) : voies décalées à droite (conduite à droite), coupées à la ligne d'arrêt, reliées par des « raccords » (courbes de Bézier) ; giratoires tournés à gauche. C'est le principe des « path nodes » de *GTA* et des voies de ZoneGraph (*City Sample*), mais **rien n'est à poser à la main dans la carte** : la carte de carte-tm3 reste intacte, et le réseau suit toute modification du plan.
2. **Vitesse : modèle IDM** (« Intelligent Driver Model », Treiber, Hennecke, Helbing 2000 ; paramètres de [traffic-simulation.de](https://traffic-simulation.de/info/info_IDM.html) : temps de suivi 1,5 s, écart à l'arrêt 2 m, accélération réaliste 0,8 à 2,5 m/s², freinage confortable ~2 m/s², exposant 4 ; pour la ville « on adapte la vitesse désirée »). Modèle de référence des simulateurs (SUMO) : pas de collision par construction, files naturelles aux feux.
3. **Virages et sols : l'analyse IA du pack** (PACK_CONDUITE `docs/IA_CONDUITE.md` §8, pile « P » du trafic) : vitesse de virage `sqrt(0,4 × adhérence × g × R)` (PawnMaxAccelerationScale 0,4), vitesse de chaque conducteur `vitesse ± 10 km/h` (ADVKAISpawner), le trafic freine toujours derrière une voiture ; adhérence = **les 38 sols du pack** (`c_grip_ref.json` : sec, mouillé), mélangés par la pluie de `AHotPointCiel` (formule du pack `lerp(sec, mouillé, w)`). La carte a déjà les matières `PhysicalMaterial_Tarmac`, `_Curb`, `_Grass` du pack : la voiture lit le sol touché par son rayon vers le sol.
4. **Carrefours : réservation** (« intersection manager » premier arrivé, premier servi, Dresner et Stone 2008) : on n'entre dans un raccord que si aucun raccord en conflit (qui le coupe ou finit sur la même voie) n'est pris, et s'il y a de la place à la sortie (jamais de carrefour bloqué). Feux : seulement où la carte a des feux (`Mobilier_VilleNeuve.csv`, type FEU) ; approches opposées ensemble ; vert 25 s, jaune 3 s (agglomération, instruction interministérielle, 6e partie), rouge de dégagement 2 s ; cycle calculé par chaque machine depuis l'heure du serveur (rien à envoyer).
5. **Apparition : « population ambiante »** de *GTA* : autour de chaque joueur, entre 90 et 230 m, jamais dans son champ de vue à moins de 170 m ; retrait au-delà de 320 m, ou à 240 m hors de la vue ; densité par joueur et plafond du serveur.
6. **Physique seulement au contact** (*Forza Horizon*, *NFS*) : une voiture de la circulation est « cinématique » (posée par la simulation) ; si une voiture de joueur va la toucher dans moins de 0,35 s (rectangles des caisses projetés), elle passe en physique **avant** le contact, avec sa vraie masse (masse courante de sa catégorie, `Data/CirculationVoitures.csv`) : le choc est un vrai choc de deux voitures, sans mur infini. Chez l'invité, sa propre voiture prédite fait le même calcul et passe la voiture de la circulation en physique chez lui aussi (pas de mur infini en réseau) ; un choc imprévu (voiture qui recule, angle mort) est rattrapé par `OnComponentHit`. Ses pneus sont refaits par des forces (comme le trafic du pack, qui tient ses voitures « par des forces et un couple sur le corps physique ») ; elle s'arrête, feux de détresse, klaxon, puis revient sur sa voie quand plus personne n'est près, ou elle est retirée hors de la vue (retournée, hors route).
7. **Réseau : « estime à l'aveugle »** (dead reckoning, standard DIS IEEE 1278) : le serveur n'envoie (voie, voie suivante, abscisse, vitesse, accélération, décalage, instant) **que** si la prédiction du client dériverait de plus de 30 cm ; le client recalcule la place à chaque image le long des mêmes voies (même fichier, même ordre) et lisse les écarts en 0,2 s. Il la calcule **au présent** : l'heure du serveur vue par un client est en retard d'un aller (`Engine/Private/GameStateBase.cpp` l.164, `OnRep_ReplicatedWorldTimeSecondsDouble`, aucune compensation) ; le demi-ping du moteur ne suffit pas (il retire le temps d'image du serveur : `Engine/Private/NetConnection.cpp` l.3096, et la réception passe avant l'avance du temps de l'image : `LevelTick.cpp` l.1574 puis l.1610). Mesuré : 35,6 ms de retard, 49 cm à 50 km/h. Donc **chaque invité mesure l'heure du serveur par un aller-retour** (algorithme de Cristian, 1989 ; filtre de NTP : la mesure de l'aller-retour le plus court sur les 8 dernières) : `AHotPointCirculationHorloge`, un acteur par joueur distant que lui seul reçoit ; 10 mesures la première seconde, puis une par seconde. Résultat : horloge juste à 7 ms près, écart moyen 17 cm. Pertinence d'Unreal : rien au-delà de 340 m.

**Corrections après le premier essai (11/11, 16 h 20)** — l'essai sur la vraie carte a montré des chevauchements, des voitures bloquées et 12 % de voies inatteignables ; analyse des voies exportées (`Saved/Claude/TM4/voies.csv`) puis portage Python du constructeur pour vérifier sans Unreal :
- **ligne d'arrêt selon l'angle** : pour une route en biais (bretelle, Y), la ligne d'arrêt recule jusqu'à ce que les chaussées se séparent : `(demi-chaussée de l'une + de l'autre) / sin(angle)` (80 m au plus) ; route qui croise : la demi-chaussée de l'autre ;
- **grappes de carrefours** : deux carrefours reliés par une arête trop courte pour s'y arrêter (moins de 12 m une fois les lignes reculées) n'en font qu'un (35 grappes sur la carte) — fini les voitures arrêtées au milieu d'un carrefour ;
- **la suite d'un même tronçon est « tout droit »** même si elle tourne (anneau du giratoire, rue en boucle : avant, la voie intérieure tournait sans fin et l'extérieure ne pouvait que sortir) ; dans un giratoire, on sort depuis chaque voie ;
- **chaque voie de sortie a une entrée** (voies du milieu des avenues qui commencent sur un carrefour sans « tout droit ») ;
- **réservations** : libérer une réservation ne lâche plus le raccord où l'on roule ; place à la sortie comptée pour toutes les voitures déjà engagées ;
- **virages** : freinage pour arriver à la vitesse du virage (contrainte cinématique), en plus de la vitesse visée.
Résultat du portage : 3 992 voies, aucune sans suite, aucune de moins de 5 m, aucune qui en touche une autre ; 98 % des voies reliées dans les deux sens (les 2 % restants : deux petits quartiers reliés au reste par des ruelles seulement, et 2 voies de la voie rapide).

**Corrections après la revue indépendante (11/11, soir, 25 points)** :
- **réseau** : la physique au choc se prédit aussi chez l'invité (sa voiture prédite contre la voiture de la circulation) ; choc imprévu rattrapé par `OnComponentHit` ; horloge du serveur lissée une seule fois par machine (sous-système) ; empreinte du réseau de voies envoyée avec l'apparence : si un client a un autre plan, la voiture suit les places du serveur au lieu de prédire ; le son moteur n'est plus répliqué (chaque machine crée le sien) ;
- **simulation** : une voiture sortie de sa voie (contournement, rangement pour la sirène, physique) est un obstacle pour les autres ; une voiture lente qui n'a pas passé la ligne avant le rouge s'arrête ; toute la file devant un joueur bloqué se pousse (40 m) ; le contournement est abandonné si quelqu'un arrive en face ; apparition refusée près d'un obstacle ; retour sur la voie refusé si un obstacle est à moins de 8 m ;
- **chiffres** : toutes les constantes sont dans `Data/CirculationReglages.csv` avec leur source ou leur raison ; masses refaites par catégorie (une berline de 4,65 m ne pèse pas 890 kg, ni un break 2 500 kg) ;
- **essais** : seuils d'origine remis (écart moyen 40 cm, pire 2,5 m ; feux : rouge de dégagement de 2 s) ; nouveaux contrôles : choc conduit par l'invité au volant, même réseau de voies chez l'invité, coût de la conduite avec 100 piétons.

**Corrections du tour 31 (11/11, 20 h)** — essais lancés, relevés détaillés, causes trouvées dans le code :
- **heure du serveur chez l'invité** : mesurée par aller-retour (point 7) ; l'écart réseau passe de 48 à 17 cm en moyenne ;
- **obstacle projeté sur le chemin** : l'ancien calcul gardait le segment le plus proche par l'écart perpendiculaire seul ; sur une voie droite, un obstacle 70 m devant était ramené sur le premier segment, et la voiture s'arrêtait 70 m trop tôt (devant une voiture de joueur arrêtée, une épave, un ruban). Maintenant : la vraie distance au segment, et la distance restante au-delà du bout du chemin. L'essai de suivi exige désormais l'arrêt entre 1 et 8 m de l'obstacle (il acceptait « plus de 1 m ») ;
- **raccords qui partent de la même voie** : leurs débuts se recouvrent, et une voiture ne voyait pas celle qui venait de prendre le raccord voisin (toutes les paires de chevauchements de l'essai). Une voiture engagée dans un carrefour est maintenant un obstacle pour les autres, à sa vraie place (comme le « fantôme » de SUMO pendant une manœuvre) ; une voiture de la circulation est suivie, jamais contournée ;
- **dépassement par la voie d'en face** : seulement depuis la voie la plus à gauche (avant : aussi depuis la voie de droite, qui se décalait sur la voisine occupée) ;
- **essai réseau** : le pion de l'invité est déplacé chez lui aussi (le serveur seul ne déplace pas un pion piloté par l'invité ; la pertinence suit la vue de l'invité).

**Écartés** : *MassTraffic* n'est pas dans le moteur (greffon du projet *City Sample*) ; `MassGameplay` et `ZoneGraph` sont **expérimentaux** en 5.8 (`Engine/Plugins/Runtime/MassGameplay/MassGameplay.uplugin` l.16, `ZoneGraph/ZoneGraph.uplugin` l.16 : `"IsExperimentalVersion": true`), ZoneGraph exige des acteurs `AZoneShape` posés dans la carte et une donnée `AZoneGraphData` construite dans l'éditeur (`ZoneGraph/Source/ZoneGraph/Public/ZoneGraphData.h` l.14), sans génération à l'exécution, et Mass n'a pas de lien direct avec la physique (forum Epic, *Your First 60 Minutes with Mass*) ; pour ≤ 100 voitures, la simplicité d'un acteur par voiture et d'une simulation groupée est plus sûre. Les voitures du pilote DriftVehicleKit pour chaque voiture : trop chères (réplication et physique complètes), contraires à TM2 (« ne pas reprendre toute la simulation des voitures des joueurs »).

### 1.3 Ce que le pack apporte, et où (tout est utilisé)

| Élément du pack | Usage |
|---|---|
| 12 listes de voitures de trafic (`GAMEPLAY_A/traffic_summary.json`, `vehicle_data/.../TrafficCars_*`) | Gardées : les 9 voitures particulières (Core ×8 : citadines, mini, compacte, berline, break, monospace, petit tout-terrain ; Local ×1 : monospace). Écartées par la règle V1 : bus, camions, camion-snack, mini-camions et mini-camping-cars (Kei), conteneurs, remorques ; scooter décoratif seulement. Leurs masses et essieux : `Data/CirculationVoitures.csv` |
| Peintures de trafic (`Traffic_CarPaint`, 42 couleurs dont 18 « communes ») | `Data/CirculationCouleurs.csv` (`Tools/circulation/couleurs_du_pack.py`) : teinte de la voiture (Custom Primitive Data 0-2) quand le modèle en a une |
| Analyse de l'IA (`docs/IA_CONDUITE.md` §8, `reference_code/notes_A_perso_BT.md`) | Vitesse ± 10 km/h, virages à 0,4 de l'adhérence, freinage derrière une voiture, « débloquer » (retrait hors de la vue d'une voiture arrêtée 90 s), apparition à 5 par seconde (0,2 s entre deux), 40 voitures en portée pour un joueur (repère de densité) ; défauts à ne pas reproduire (§13 : état global partagé) : chaque voiture a son état |
| 38 sols (`DrivingData/terrain_et_routes/.../c_grip_ref.json`) | `Data/CirculationSurfaces.csv` (`Tools/circulation/surfaces_du_pack.py`) : adhérence sèche et mouillée de chaque sol ; rebond de la caisse = matière « Car » (0,3) ; sol inconnu : 0,9 (pack, C04) ; revêtement des types de route (asphalte = Tarmac, pavés = Curb, terre = Dirt) |
| Pion de trafic `GC_Traffic_Pawn_Base` | Feux de détresse, klaxon, phares selon l'heure, teinte et saleté par Custom Primitive Data : repris (contrat §5) |

### 1.4 Fonctions d'Unreal 5.8 utilisées (vérifiées dans `C:\Program Files\Epic Games\UE_5.8\Engine\`)

| Fonction | En-tête (ligne) |
|---|---|
| `UTickableWorldSubsystem`, `OnWorldBeginPlay`, `DoesSupportWorldType` | `Source/Runtime/Engine/Public/Subsystems/WorldSubsystem.h` l.80, 43, 66 |
| `AActor::SetReplicatingMovement`, `SetNetUpdateFrequency`, `SetMinNetUpdateFrequency`, `SetNetCullDistanceSquared`, `ForceNetUpdate`, `SetActorLocationAndRotation`, `FinishSpawning` | `Source/Runtime/Engine/Classes/GameFramework/Actor.h` l.4557, 4624, 4636, 4648, 3723, 1701, 3117 |
| `UPrimitiveComponent::SetSimulatePhysics`, `AddForce`, `AddTorqueInRadians`, `SetPhysicsLinearVelocity`, `GetPhysicsLinearVelocity`, `SetPhysicsAngularVelocityInRadians`, `GetPhysicsAngularVelocityInRadians`, `SetCenterOfMass`, `SetMassOverrideInKg`, `SetPhysMaterialOverride`, `SetCustomPrimitiveDataFloat`, `SetCustomPrimitiveDataVector4` | `Source/Runtime/Engine/Classes/Components/PrimitiveComponent.h` l.1661, 1759, 1802, 1825, 1832, 1860, 1914, 1931, 2857, 3008, 1185, 1203 |
| `UPhysicalMaterial::Friction`, `StaticFriction`, `FrictionCombineMode`, `Restitution` | `Source/Runtime/PhysicsCore/Public/PhysicalMaterials/PhysicalMaterial.h` l.115, 119, 123, 131 |
| `ETeleportType` | `Source/Runtime/Engine/Classes/Engine/EngineTypes.h` l.2635 |
| `UWorld::LineTraceSingleByObjectType`, `SpawnActorDeferred` | `Source/Runtime/Engine/Classes/Engine/World.h` l.2185, 3851 |
| `FHitResult::PhysMaterial`, `FCollisionQueryParams::bReturnPhysicalMaterial` | `Engine/Classes/Engine/HitResult.h` l.123 ; `Engine/Public/CollisionQueryParams.h` l.60 |
| `AGameStateBase::GetServerWorldTimeSeconds` | `Engine/Classes/GameFramework/GameStateBase.h` l.72 |
| `DOREPLIFETIME`, `DOREPLIFETIME_CONDITION` (`COND_InitialOnly`) | `Engine/Public/Net/UnrealNetwork.h` l.259, 277 |
| `FVector_NetQuantize10` | `Engine/Classes/Engine/NetSerialization.h` l.454 |
| `UNetConnection::OutBytesPerSecond` (mesure de charge) | `Engine/Classes/Engine/NetConnection.h` l.581 |
| `UPrimitiveComponent::OnComponentHit` (choc imprévu) | `Engine/Classes/Components/PrimitiveComponent.h` l.1457 |
| `AController::GetPlayerViewPoint` (vue de chaque joueur pour l'apparition) | `Engine/Classes/GameFramework/Controller.h` l.337 |
| `FCrc::MemCrc32` (empreinte du réseau de voies) | `Source/Runtime/Core/Public/Misc/Crc.h` l.29 |
| `FJsonSerializer::Deserialize` (objet), `TJsonReaderFactory`, `FJsonObject::GetArrayField` | `Source/Runtime/Json/Public/Serialization/JsonSerializer.h` l.337 ; `JsonReader.h` l.1078 ; `Dom/JsonObject.h` l.491 |
| `UGameplayStatics::SpawnSoundAtLocation` | `Engine/Classes/Kismet/GameplayStatics.h` l.754 |
| Débit maximal d'un client : `MaxClientRate=100000` | `Engine/Config/BaseEngine.ini` l.1860 |
| `AInfo` (horloge), `AActor::bOnlyRelevantToOwner`, `AActor::SetReplicates`, `UFUNCTION(Server, Unreliable)` / `(Client, Unreliable)` | `Engine/Classes/GameFramework/Info.h` l.25 ; `GameFramework/Actor.h` l.329, 759 |
| `UWorld::Tick` : réception (`BroadcastTickDispatch`) puis avance du temps (`TimeSeconds += DeltaSeconds`) | `Engine/Private/LevelTick.cpp` l.1574, 1610 |
| Ping du moteur sans le temps d'image du serveur (`RTTExclFrame`) | `Engine/Private/NetConnection.cpp` l.3096 |
| `UWorld::GetPlayerControllerIterator`, `APlayerController::IsLocalController` | `Engine/Classes/Engine/World.h` l.2764 ; `GameFramework/Controller.h` |

## 2. Les éléments (étape 2)

Chiffres : `Data/CirculationReglages.csv` (chaque ligne porte sa source). Pour chaque élément : bandit, police, PNJ, ce que voit et entend chaque joueur, si ça rate, place sur la carte.

- **E1 Réseau des voies** — Toutes les routes du plan sauf **ruelles** (fuites des voleurs, *ROB RUN*) et **piste en terre** (`Data/CirculationRoutes.csv`). *Si ça rate* (plan illisible) : pas de circulation, le jeu marche comme avant (journal). *Carte* : suit `Graphe_VilleNeuve.json` à chaque partie.
- **E2 Conduite** — Vitesse de la route (50 km/h en ville, 80 sur route, 110 sur la voie rapide, 30 dans les giratoires ; Code de la route R413-2 et R413-3) ± 10 km/h par conducteur ; virages et freinage selon le sol et la pluie. *Joueurs* : voient feux stop et clignotants (contrat §5). *Si ça rate* (sol inconnu) : adhérence 0,9 (pack, C04) ; (virage trop serré) : freinage avant le virage, essai `Simulation.Reactions`. *Carte* : vitesse par type de route (`Data/CirculationRoutes.csv`).
- **E3 Carrefours** — Feux aux carrefours qui en ont sur la carte ; ailleurs, réservation (aucun accident entre voitures de la circulation, aucun carrefour bloqué). *Si ça rate* (réservation jamais libre) : elle expire en 8 s ; une voiture arrêtée 90 s hors de la vue est retirée. *Carte* : les feux FEU de `Mobilier_VilleNeuve.csv` (cache sur la lampe éteinte, orange pendant le jaune) ; les giratoires du plan.
- **E4 Apparition et densité** — 12 voitures par joueur, 96 au plus sur le serveur (mesuré : §6) ; jamais sous les yeux. *Bandit et police* : la même ville pleine partout où ils sont. *Si ça rate* (serveur trop chargé) : baisser `voitures_par_joueur` ou `plafond_serveur` dans le CSV ; `actif` = 0 coupe tout. *Carte* : apparitions pondérées par type de route (`poids_apparition`), jamais dans les ruelles ni sur la piste.
- **E5 Sirène, joueur bloqué** — *Police* : sirène allumée (état de S1, ou police IA aux gyrophares) à moins de 70 m derrière ou en face : les voitures se rangent à droite (ou prennent la voie de droite) et roulent à 10 km/h au plus (*GTA*, Code de la route R415-12). *Bandit* : une voiture arrêtée devant lui depuis 2 s (feu, file) se pousse, avec toute la file sur 40 m, et passe le carrefour s'il est libre : une poursuite n'est jamais bloquée (`GAME_DESIGN.md` §6, TM2 « 3 s »). *Si ça rate* : il pousse la voiture (physique, E8). *Carte* : toutes les rues de la circulation ; sur une rue à une voie, elle mord l'accotement.
- **E6 Coups de feu** — Tir (événement `OnCrime`, type Tir) à moins de 80 m : panique 12 s, 1,4 × la vitesse, colle aux autres, passe au rouge si le carrefour est libre, un coup de klaxon (*GTA V*). *Police* : la circulation affolée signale la zone (aucun signalement automatique : la piste T04b garde ses témoins). *Si ça rate* (tir non signalé) : la circulation roule normalement. *Carte* : rayon de 80 m autour du tireur.
- **E7 Obstacles** — Voiture de joueur, personnage, épave, ruban de scène de crime (S4) sur la voie : arrêt derrière (écart 2 m) ; après 4 s, change de voie, ou passe par la voie d'en face si personne n'y vient sur 40 m (leçon *Cyberpunk 2077*), 8 s au plus ; klaxon si un joueur la bloque 2 s ou lui coupe la route (au plus toutes les 4 s). Une rue barrée par S4 est évitée dans les itinéraires. *Si ça rate* (aucun passage) : elle attend ; arrêtée 90 s, elle est retirée hors de la vue. *Carte* : toutes les voies.
- **E8 Chocs** — Physique avant le contact (vraie masse), pneus par forces, arrêt, détresse et klaxon 4 s ; retour sur la voie après 2 s sans joueur à moins de 20 m ; retournée 3 s ou 12 s sans retour : accidentée, retirée hors de la vue (ou après 25 s). 20 voitures en physique au plus. *Sans points de vie* (TM2) ; le choc abîme la voiture du joueur selon T02h. *Délit* : percuter une voiture de la circulation n'est pas un crime en soi ; le serveur diffuse `OnChocCirculation` pour que la chaleur (T04) en fasse un délit de la route si elle le décide. *Si ça rate* (plus de 20 en physique) : les plus loin des joueurs reviennent sur leur voie ou sont retirées hors de la vue. *Carte* : partout.
- **E9 Réseau** — §1.2 point 7. *Tricheur* : la voiture n'a aucune fonction appelable par un client ; une copie déplacée chez un client est remise à la place du serveur à l'image suivante. *Arrivée en cours* : une voiture qui devient pertinente arrive avec son apparence (envoyée une fois) et sa place. *Si ça rate* (plan différent chez un client) : l'empreinte du réseau diffère, la voiture suit les places envoyées par le serveur (lissées) au lieu de prédire. *Carte* : pertinence à 340 m autour de chaque joueur.
- **E10 Apparence** — Les 12 voitures légères de S2 (TC1 E6, `Data/CarrosseriesLegeres.csv` recopié dans `Data/CirculationVoitures.csv`) : caisse et roue séparées (roue avant gauche, retournée pour la droite), teintes communes du pack (Custom Primitive Data 0-2), saleté (3), feux (4-7). Marques et logos : fictifs (S2). Aucun maillage sur le serveur dédié. *Si ça rate* (modèle absent) : silhouette de la voiture garée du même type (`SM_VN_Voiture_*`, roues comprises), message dans le journal d'Unreal. *Carte* : —.
- **E11 Sons** — Le serveur compte les coups de klaxon ; chaque machine joue le son de `klaxon_son` (S1). Moteur léger : banques `CIRC_*` de S1 (`UHotPointSonVoiture`, une par voiture, non répliqué). *Si ça rate* (`klaxon_son` vide) : pas de son, le compteur reste (essai). *Carte* : —.
- **E12 Conducteur** — Visible derrière les vitres translucides de S2 : un civil assis (pnj-civils, TM2). *Si ça rate* : vitres sans conducteur (acceptable en V1). *Carte* : —.

## 3. Données (étape 3)

- `Data/CirculationReglages.csv` — tous les chiffres, avec leur source.
- `Data/CirculationRoutes.csv` — par type de route : circulation, vitesse, poids d'apparition, sol.
- `Data/CirculationVoitures.csv` — modèle, caisse, masse, essieux, teintes, roues.
- `Data/CirculationCouleurs.csv` — 42 teintes du pack (`Tools/circulation/couleurs_du_pack.py`).
- `Data/CirculationSurfaces.csv` — 38 sols du pack (`Tools/circulation/surfaces_du_pack.py`).

## 4. Le code (étape 4)

| Fichier | Rôle |
|---|---|
| `Circulation/HotPointCirculationDonnees.*` | Lecture des CSV (C++ pur) |
| `Circulation/HotPointCirculationReseau.*` | Réseau des voies depuis le plan, feux, projection (C++ pur, le même sur toutes les machines) |
| `Circulation/HotPointCirculationSimulation.*` | Conduite de toutes les voitures (C++ pur, serveur) |
| `Circulation/HotPointVoitureCirculation.*` | La voiture répliquée (prédiction, lissage, physique, apparence, klaxon) |
| `Circulation/HotPointCirculationSousSysteme.*` | Apparition, obstacles, chocs, envoi, mesures (serveur) ; construit le réseau partout ; pose les horloges |
| `Circulation/HotPointCirculationHorloge.*` | L'heure du serveur mesurée par chaque invité (aller-retour de Cristian) ; seul appel d'un client au serveur, sans effet sur le jeu des autres (il ne fait que renvoyer des heures, 8 demandes par image au plus) |
| `Circulation/Tests/*` | Essais §6 |

## 5. Contrats avec les autres sessions

- **TC1 E6 (S2, livré le 11/11)** : matières des voitures de circulation lisant les Custom Primitive Data : 0-2 teinte (couleur linéaire), 3 saleté (0-1), 4 feux stop, 5 clignotant gauche, 6 clignotant droit, 7 phares (nuit) ; avant du modèle vers +X ; roues séparées (`roue_modele`).
- **S1 sirène** (décision de la coordinatrice) : un seul état, `Voiture->GetSon()->GetSirene() != EHotPointSirene::Eteinte` (`HotPointSonVoiture.h`) ; police IA aux gyrophares : `EstPolice()` et pilote automatique.
- **Chaleur (T04)** : événement serveur `UHotPointCirculationSousSysteme::OnChocCirculation` à chaque passage en physique par un choc (délit de la route possible).
- **S1 sons** : chemin d'un Sound Cue de klaxon dans `klaxon_son` ; moteur léger et passage des voitures de circulation.
- **pnj-civils** : un conducteur assis par voiture (E12).

## 6. Essais (étape 9) et preuves

| Essai | Ce qu'il vérifie | Résultat |
|---|---|---|
| `HotPoint.TM4.Voies.Ville` | Voies de la vraie carte, feux, giratoires à gauche, aucune voie sans suite, tout relié ; `Saved/Claude/TM4/reseau.svg` | ✅ 13/11 R51g (`Saved/Claude/TM4/t42_sim.log`) |
| `HotPoint.TM4.Simulation.Ville` | 150 voitures et 100 piétons sur les trottoirs, 10 min : aucun chevauchement, aucun feu grillé, aucun conflit, personne bloqué ; conduite sous 1 ms par pas | ❌ 13/11 R51g (`t43_sim.log`) : chevauchements 11 → **0**, feux grillés 2 → **0**, conflits 0 ; **bloquées 9** (> 60 s) : carrefour 6 (4 approches vertes ensemble, virages qui se coupent : correctif des phases dans le brouillon, non compilé) et carrefour 3 (blocage mutuel dans un virage de 139° : corrigé en R51h, compilé, **pas encore essayé**) |
| `HotPoint.TM4.Simulation.Reactions` | Suivi (arrêt entre 1 et 8 m de l'obstacle), feu rouge, virages, urgence, panique, contournements, joueur bloqué | ✅ 13/11 R51 à R51g (`t42_sim.log`) |
| `HotPoint.TM4.Ville` | L_VilleNeuve, 14 joueurs fictifs : densité, voitures posées sur la route, temps serveur | ✅ tour 31 : 96 voitures (visé 96), 79 feux sur 81 rattachés, modèles de S2 chargés sans repli, 0,38 ms par image (`t31_ville.log`) |
| `HotPoint.TM4.Reseau` | Hôte + invité (50 ms, 1 %) : mêmes places (moyenne 40 cm, 95 % sous 1 m, pire 2,5 m), même réseau, choc d'une voiture pilotée, choc de l'invité au volant, arrivée d'une voiture lointaine | ✅ 13/11 R51f (`t42_reseau.log`) : moyenne 8,1 cm, 95 % sous 25,1 cm, pire 44,4 cm (463 cm avant la borne de prédiction à 3 s) ; choc et arrivée verts |
| `HotPoint.TM4.ServeurDedie` | Serveur dédié : aucun maillage au serveur, voitures chez l'invité | ✅ 13/11 R51f (`t42_reseau.log`) |
| `HotPoint.TM4.Charge` | 14 joueurs : Ko/s par joueur dus à la circulation, temps serveur | ✅ tour 31 : 296 o/s par joueur (budget 10 000), 0,50 ms en moyenne, 1,35 ms au pire (`t31_charge.log`) |

Corrections du 13/11 (R51 à R51h, une à la fois, chacune d'après un relevé de l'essai) : vitesse de départ qui permet de s'arrêter avant la ligne (feux grillés au départ) ; priorité à la voiture arrêtée à la ligne depuis plus de 4 s (premier arrivé, premier servi, Dresner et Stone) ; réservation rendue quand elle n'est plus sur la route ; ligne d'arrêt reculée quand un raccord d'un autre noeud de la grappe passe dessus (carrefour 12) ; borne de prédiction de l'invité à 3 s, au-delà du battement de 2 s du serveur (pire écart réseau 463 → 44 cm) ; écart en ligne droite au meneur dans un virage serré ; une voiture dont la route passe par ma voie n'est pas un obstacle pour moi (R51h, non essayé). **Brouillon** `Saved/Claude/S3/brouillon/Circulation/HotPointCirculationReseau.*` : une phase de feux par axe de route (à 30° près, 4 au plus), cycle gardé à 60 s, pour les grands carrefours à 5 ou 6 branches (carrefour 6). Ville et Charge pas relancées le 13/11 (dernier vert : tour 31). Le chef a demandé de ne lancer aucun Unreal avant 19 h 30 (essai du créateur).

## 7. Décisions (prises par la sous-session, `CLAUDE.md` « décider soi-même »)

| Décision | Raison | Repère |
|---|---|---|
| Pas de circulation dans les ruelles ni sur la piste | Les ruelles sont les fuites des voleurs ; la piste n'est pas pour des voitures de tourisme | *ROB RUN*, `GAME_DESIGN.md` §17 |
| 12 voitures par joueur, 96 au plus | Moins que le pack pour un joueur (40) et que *GTA* solo : en ligne, la circulation est plus légère ; chiffre confirmé par la mesure de charge (§6) | *GTA Online*, pack |
| Feux seulement où la carte en a ; vert court (25 s) | Feux visibles = feux réels ; files courtes pour ne pas bloquer les poursuites | *Watch Dogs 2*, *Mafia* |
| Une voiture arrêtée devant un joueur bloqué depuis 2 s se pousse et passe | Une poursuite ne doit jamais être gâchée par la circulation | `GAME_DESIGN.md` §6, TM2 |
| Physique seulement au contact | Coût faible, chocs justes (vraie masse), pas de mur infini | *Forza Horizon*, *NFS* |
| Aucune voiture de circulation volable ni conduisible ; aucun point de vie | Décision du créateur (`GAME_DESIGN.md` §6) ; TM2 | — |
| Feux à 2 phases (axes opposés ensemble), cycle de 60 s | Plus de phases = files plus longues, poursuites bloquées ; les tourne-à-gauche cèdent par la réservation | *GTA V*, *Watch Dogs 2* |
| Percuter une voiture de la circulation n'est pas un crime en soi ; un événement serveur le signale | La chaleur (T04) décide des délits de la route ; la circulation n'en invente pas | *GTA V* (la police réagit à ce qu'elle voit), *NFS Heat* |
| Les 12 voitures légères de S2, silhouettes en repli | Qualité visuelle 18/20 ; le jeu marche même si un modèle manque | *Forza Horizon* (circulation de vrais modèles) |
| Masses par catégorie, pas celles du pack quand elles ne vont pas à la caisse | Un choc doit rendre le bon poids : une berline de 4,7 m ≈ 1 350 kg | fiches des constructeurs (ordres de grandeur) |
| L'heure du serveur mesurée par chaque invité (aller-retour), au lieu du demi-ping du moteur | Le demi-ping laissait 36 ms de retard (49 cm à 50 km/h) : la voiture du joueur prédite touchait une circulation qui n'était pas là | algorithme de Cristian (1989), NTP ; horloge de partie des jeux en ligne (*Overwatch*, GDC 2017) |
| Une voiture de la circulation est suivie, jamais contournée ; dépassement par la voie d'en face seulement depuis la voie de gauche | Dépasser par la gauche une voiture de la circulation arrêtée (feu, file) serait absurde ; seuls les vrais obstacles (joueur, épave, ruban) se contournent | code de la route ; *GTA V* (la circulation patiente en file, contourne une voiture abandonnée) |
| 13/11 : feux à une phase par axe de route (à 30° près, 4 au plus), cycle de 60 s gardé | À 2 phases, un carrefour à 5 ou 6 branches mettait au vert ensemble des approches dont les virages se coupent : une voiture à la fois, 80 s d'attente (carrefour 6) | carrefours en étoile à feux (phases par axe) ; *GTA V* (cycles courts) |
| 13/11 : la voiture arrêtée à la ligne depuis plus de 4 s passe avant les nouvelles venues en conflit | Sinon le flot continu d'en face réserve sans fin (attente de 200 s mesurée) | Dresner et Stone 2008 (premier arrivé, premier servi) ; SUMO (priorité aux files qui attendent) |
| 13/11 : on **garde notre circulation** ; du pack PoliceAI on ne reprend que **le maillage et les matières des feux** (`Meshes/SM_TrafficLight`, `Materials/TrafficLightMaterials/MI_Red/Yellow/GreenTrafficLight`) pour habiller nos feux ; Narrative (Mass) écarté | Comparaison sur les fichiers, sans essai (demande du chef). **PoliceAI** : chaque voiture est un véhicule Chaos complet en Blueprint (1,2 Mo l'un), qui suit une spline (`BP_StreetLane`) par traits de visée (`BoxTraceSingle`, « Stop Zone And Traffic Trace Front ») ; feux = séquences minutées (`Delay`) qui posent des zones d'arrêt ; aucun graphe de voies ni choix de route, aucun réseau (solo). **Narrative** : Mass sur ZoneGraph, régulateur PID, 2 500 lignes, rien de répliqué (seul l'affichage regarde le mode réseau). **Le nôtre** : serveur seul juge, envoi par estime vérifié à 14 joueurs (296 o/s par joueur), 96 voitures pour 0,38 ms, IDM, réservation des carrefours, 79 feux sur 81. Reprendre l'un ou l'autre = tout refaire côté serveur pour un résultat moins bon. | *GTA V* (circulation légère hors physique, physique au choc), *Watch Dogs 2* |

## PAUSE 13/11 (01 h 20, consigne du chef §12)

- **Fait** : circulation complète enregistrée (`ffa8d12b`, tour 31) : `Voies.Ville`, `Ville` (96 voitures, 0,38 ms), `Charge` (296 o/s par joueur), `ServeurDedie` (17,5 cm) verts ; horloge de Cristian. Comparaison avec le pack PoliceAI et Narrative faite (§7) : on garde la nôtre.
- **Reste** : les corrections de la simulation (projection des obstacles, voitures de raccord vues comme meneurs, dépassement par la gauche seulement, essais durcis, invité vraiment déplacé dans `Reseau`) sont dans `Saved/Claude/S3/brouillon/Circulation/` (3 fichiers : `HotPointCirculationSimulation.cpp`, `Tests/HotPointTM4SimulationTest.cpp`, `Tests/HotPointTM4JeuTest.cpp`) : **non compilées** (la file n'est pas arrivée à R7 avant 01 h 20). `Source/` est resté au code vert. Rouges connus : `Simulation.Reactions`, `Simulation.Ville` (2 feux grillés, 23 bloquées), choc et arrivée de l'invité dans `Reseau`.
- **Prochaine étape** : à la reprise, copier le brouillon dans `Source/HotPoint/Circulation/`, compiler (`-DisableAdaptiveUnity`), lancer les 7 essais `HotPoint.TM4.*`, corriger d'après les relevés sans assouplir de seuil ; puis habiller nos feux avec `PoliceAI/Meshes/SM_TrafficLight` et ses 3 matières ; enfin adapter au réseau routier de la carte à 2 km² (S9 prévient).

## Rapport de l'agent (10 lignes maximum)

- Fait : étude, méthode, données du pack (voitures, teintes, 38 sols, IA), code serveur et réseau, horloge mesurée par aller-retour, modèles de S2, essais.
- Preuve : §6 (tour 31 : Voies, Ville, Charge, ServeurDedie VERTS ; Reseau : mêmes places VERT ; commit ffa8d12b).
- Reste : tour 37 (simulation : projection, raccords voisins, contournement ; essai réseau corrigé), son de klaxon S1, conducteurs pnj-civils, essai du créateur.
- Risques : densité à confirmer à l'essai du créateur.
