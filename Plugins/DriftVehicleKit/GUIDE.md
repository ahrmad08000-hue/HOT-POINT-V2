# DriftVehicleKit : physique des voitures

Lis `README_FR.md` **avec** `..\..\..\..\ERRATA.md` (plusieurs affirmations du README sont fausses). Ce qu'il faut changer et comment : `..\..\..\..\Documentation\conduite\PHYSIQUE.md` (grille module de reference / plugin) et **`physique_specs.md`** (40 spécifications rédigées : formule de reference, fichiers, tests chiffrés), `DRIFT.md` (score, frein à main, aides).

## Code
- `UDVKVehicleComponent` (`DVKVehicleComponent.*`) : simulation (pneus, moteur, embrayage, boîte, différentiels, freins, aides, suspension) ; commandes `SetThrottleInput`, `SetBrakeInput`, `SetSteeringInput`, `SetHandbrakeInput`, `SetClutchInput`, `SetNitroInput`, `ShiftUp`, `ShiftDown`, `SetGear` ; `SetWetness` ; lecture `GetTelemetry`, `GetWheelState`, `GetDriftAngleDeg`. Données par voiture : `ApplyCarSetup` + `ApplyOriginalPreset` depuis les CSV.
- Pneus : `DVKTireModel*.cpp` (modèle `Original` de reference) ; score de drift : `DVKDriftScoreComponent` (**pas encore celui de reference** : angle d'essieu arrière, voir `DRIFT.md`) ; pilote automatique en grip : `DVKAIDriver` ; pièces : `DVKTuningLibrary` ; test de conduite : `Private\Tests\DVKDrivingTestSubsystem` (`-DVKTest -DVKCars=... -DVKFps=30|60|120 -DVKOut=...`).

## Règles propres à ce plugin
- Formules : celles de reference (`Documentation\jeu_et_physique\VPF_SOLVEUR.md`) ; cite la section dans un commentaire quand tu en reprends une.
- Les aides de lacet `DriftAssistGain`, `SlipAssistGain`, `AntiSpinGain`, le rendement de transmission 0,9 et la thermique de pneu sont des **inventions** à retirer (`PHY-P03`, `P04`, `P13`, `DRI-AI-08`).
- Après toute modification du couple, de la boîte ou des pneus : test 4 voitures à 30, 60 et 120 Hz (écart ≤ 2 %), puis balayage `-DVKCars=all` ; ce sont des sessions de jeu sans fenêtre (= tests de conduite : autorisation de l'utilisateur).
- `DVK_CarPresets.csv` de ce dossier est celui que le module de reference lit (78 colonnes, dont 23 d'aides) ; la version d'analyse est `Donnees\CARS\DVK_CarPresets.csv` (55 colonnes). Lien voiture → physique lu dans le `Config.json` de chaque voiture (`Donnees\CARS\DVK_CarPresets_FIX.md`).
