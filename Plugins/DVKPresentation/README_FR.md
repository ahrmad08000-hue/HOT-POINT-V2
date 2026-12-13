# DVK Presentation (plugin Unreal Engine 5.8)

> **À lire d'abord (28/10/2026)** : ce README a été écrit par étapes et plusieurs de ses affirmations ont été corrigées depuis (« Limites connues », « Validation en conduite » : angles de drift mesurés au centre de gravité avec des aides de lacet qui n'existent pas dans le module de reference ; écart du 0-100 en grande partie dû à la courbe de couple linéaire, au rendement de transmission inventé et à la largeur de pneu ignorée ; plus de 72 voitures). Faire foi : `ERRATA.md` et `LISEZMOI_INGENIEUR.md` à la racine de la release (`%BASE_DIR%\PluginPackage`), la liste définitive de ce qui manque `Documentation\conduite\MANQUE_CONDUITE.md` (même contenu : `%WORK_DIR%\VOITURES\conduite\`) et le plan de travail `BACKLOG.csv`.

Caméra de véhicule, retour de force (manette et volant) et sons de véhicule, pilotés par les réglages du conception de référence.

Documentation complète, branchement sur `DriftVehicleKit` et résultats de test : `%WORK_DIR%\PRESENTATION\PRESENTATION.md`.

## Fichiers
| Fichier | Rôle |
|---|---|
| `DVKPresentationTypes.h` | `FDVKPresentationState` (l'état à fournir), `FDVKCameraMounts` (supports de caméra, ligne de Data Table) |
| `DVKCameraRig.h/.cpp` | `UDVKCameraRig`, `UDVKCameraSettings` : 10 vues, suivi de la vitesse, inclinaison, secousses |
| `DVKForceFeedback.h/.cpp` | `UDVKForceFeedbackComponent` : manette (deux moteurs) et force de volant (filtres de reference) |
| `DVKVehicleAudio.h/.cpp` | `UDVKVehicleAudioComponent`, `UDVKVehicleSoundSet` : boucles moteur fondues par régime et charge, dérapages, passages de vitesse, soupape, claquements |

## Mise en route
1. Copier `Plugins/DVKPresentation` dans le projet et l'activer.
2. Sur l'acteur du véhicule : ajouter `DVKCameraRig`, `DVKForceFeedbackComponent`, `DVKVehicleAudioComponent`.
3. Chaque image : remplir un `DVKPresentationState` depuis la simulation et appeler `SetState` des trois composants.
4. Son : créer le module de reference de sons de la voiture avec `ue_scripts/ue_import_car_audio.py` (variable `DVK_BANK`) et l'affecter à `SoundSet`.

## Limites
Pas de sortie de force pour un volant (Unreal n'en a pas : utiliser le SDK du volant avec `OnWheelForce`). Pas d'effet œil de poisson de la GoPro. Non testé avec une vraie manette ni au casque.

## Voiture 3D, affichage (ajout)
| Fichier | Rôle |
|---|---|
| `DVKCarVisual.h/.cpp` | `UDVKCarVisualComponent` : la voiture en 3D (nœuds du squelette, maillages, roues qui touchent le sol, braquent et roulent, portes / capot / coffre), `UDVKCarVisualSet` (une voiture en données), `UDVKCarCatalog` (voiture → modèle + sons), `ADVKCarPreviewActor` (aperçu dans l'éditeur sans conduire) |
| `DVKHud.h/.cpp` | `ADVKHud` : vitesse, rapport, régime, surpression, nitro, score de drift, touches ; dessiné au canevas |

Branchement : remplir `FDVKWheelVisualState` à partir des états de roue de la simulation et appeler `SetWheelStates(États, DeltaSeconds)` ; remplir `FDVKHudInfo` et appeler `SetInfo`. Guide et tests : `Core/INTERFACE/VOITURE_3D_ET_AFFICHAGE.md`.

## Voiture de police : girophares, halos, sirène, drapeaux (ajout)
Fonctions de la Toyota Crown de police de reference (voiture n° 79, `car_059`). Détail, valeurs lues / estimées / non reproduites et résultats de test : `%WORK_DIR%\VOITURES\police\FONCTIONS_POLICE.md`.
| Fichier | Rôle |
|---|---|
| `DVKEmergencyLights.h/.cpp` | `FDVKEmergencyLightConfig` (la configuration : noeuds de girophare, vitesse, couleur, cônes, intensités, halos, sirène, variantes), `UDVKEmergencyLightsComponent` (2 girophares à 540 °/s avec 2 spots rouges chacun, 12 halos clignotants 0,25 s allumé / 2,0 s éteint, sirène de départ 7,77 s puis boucle 15,23 s, drapeau `IsPolice` et éclairage avant des variantes) |
| `DVKPoliceFlash.h/.cpp` | `UDVKPoliceFlashComponent` : flash rouge plein écran **optionnel**, à déclencher à la main (le déclencheur d'origine de reference est inconnu) |
| `DVKCarVisual.h/.cpp` | `UDVKCarVisualSet::EmergencyLights` (vide pour les autres voitures), création automatique du composant par `BuildFromSet` quand la configuration existe, `SetEmergencyLights(bool)`, `SetSiren(bool)`, `IsPoliceCar()`, `GetEmergencyLightsComponent()`, `GetNodeComponent(nom)` ; l'acteur d'aperçu a les cases `bEmergencyLights` et `bSiren` |

Mise en marche (voiture construite avec le module de reference de données `Visual_car_059`) : les girophares et halos sont allumés dès la construction ; la sirène est à la demande. Depuis Python : `vis = pawn.get_editor_property("visual"); vis.set_siren(True)` (ou `vis.set_emergency_lights(False)`). Depuis un Blueprint : les mêmes noeuds sur le composant visuel. Dans l'éditeur : acteur `DVKCarPreviewActor`, `CarName = car_059`, cases `Siren` / `Emergency Lights`. Le composant avance tout seul (son tick) ; `Step(dt)` existe pour les tests. Configuration : `ue_scripts/ue_setup_police_lights.py` ; test : `ue_scripts/ue_test_police.py`.
Non modifiés : `DVKVehiclePawn`, `DVKGameMode` (autre session). Le flash plein écran (`UDVKPoliceFlashComponent`) n'est relié à rien : à appeler soi-même.
Tests (éditeur sans rendu, rien de conduit) : compilation du plugin et de `DVKGame_Host` réussies ; `ue_test_police.py` 79 contrôles sur 79 dans chaque hôte ; `ue_test_police_pie.py` (monde de jeu réel, tick propre du composant) 9 sur 9 ; `ue_test_presentation.py`, `ue_test_pawn_visual.py` et le test des 78 voitures inchangés (0 différence sur les 78 enregistrements). Non vérifié : rendu, écoute du son, tick propre du flash en execution, la police sur le pion (pas de ligne `car_059` dans les tables de préréglages).
