# DVKPresentation : caméra, retour de force, sons, voiture 3D, affichage, police

Lis `README_FR.md` avec `..\..\..\..\ERRATA.md`. Écarts avec le module de reference et corrections : `..\..\..\..\Documentation\conduite\RESSENTI.md` (88 points, lots A / B / C) ; police : `Documentation\voitures\police\FONCTIONS_POLICE.md`.

## Code
- `UDVKCameraRig` (10 vues) ; **la poursuite est inversée par rapport a la reference** (`RESSENTI.md`).
- `UDVKForceFeedbackComponent` : manette et force de volant **calculée mais jamais envoyée** au volant (`OnWheelForce` n'est branché à rien) ; les filtres de reference diffèrent (notch).
- `UDVKVehicleAudioComponent` + `UDVKVehicleSoundSet` : 6 paramètres sur les 19 que le module de reference pilote ; vitesse en m/s.
- `UDVKCarVisualComponent` : voiture 3D depuis `UDVKCarVisualSet` ; `BuildFromSet`, `SetWheelStates`, `SetPanelOpen` (portes ±65°, capot +50°, coffre −50° : convention, le module de reference n'a pas d'angle), `GetNodeComponent`, crochets de test `Get*World`. **Pas de changement de peinture ni de pièces** (`INVENTAIRE_OBJECTIF.md` §2). `UDVKCarCatalog` : voiture → jeu visuel + sons ; `ADVKCarPreviewActor` : aperçu dans l'éditeur (`Rebuild`, `Step`).
- `ADVKHud` : canevas, sans asset d'interface.
- Police : `UDVKEmergencyLightsComponent` (girophares 540 °/s, 12 halos 0,25 s / 2 s, sirène départ puis boucle), créé par `BuildFromSet` quand `UDVKCarVisualSet::EmergencyLights` n'est pas vide ; `SetEmergencyLights`, `SetSiren`, `IsPoliceCar` ; `UDVKPoliceFlashComponent` : flash rouge plein écran ; **branché dans le pion** (`ADVKVehiclePawn::UpdatePoliceFlash`, composant `PoliceFlash`, interrupteur `bEnablePoliceFlash`, test `Outils\ue_scripts\ue_test_police_flash_trigger.py`). Déclencheur de reference, lu dans le code (`Documentation\voitures\police\PP_POLICE_DECLENCHEUR.md`) : à chaque image, sur le pion du joueur, si au moins une voiture `IsPolice` existe, `Blend = 1 − clamp((d² − 4e6) / 6e7, 0, 1)` avec d (cm) la distance à la police la plus proche (plein à 20 m, nul à 80 m) ; appeler `SetFlash(Blend)`, pas `Trigger`.

## Règles
- Le maillage de chaque voiture vient de `/Game/Cars/<voiture>` ; un projet visuel se reconstruit avec la chaîne corrigée (`Outils\voitures_scripts`), **jamais** avec `ue_build_car_visual.py` d'origine sur toutes les voitures.
- Tests : `Outils\ue_scripts\ue_test_presentation.py`, `ue_test_car_visual.py`, `ue_test_police.py` (79 contrôles), `ue_test_police_pie.py` (avec `ue_py.ps1 -Tick`).
