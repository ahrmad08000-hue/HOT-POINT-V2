# DriftVehicleKit dans POINT CHAUD

## D'où vient ce plugin

- **30/10/2026** : première copie, prise dans `D:\ingenering\PACK_CONDUITE\DriftVehicleKit_Host\Plugins\DriftVehicleKit` (fiche `TASKS/T02z-conduite-V2.md`, audit du QG `Docs/Recherche/Audit-ingenering-pack-conduite.md`, droits : `Docs/Licences/LISTE.md`).
- **01/11/2026** : mis à jour avec le PluginPackage du créateur (`D:\ingenering\PACK_CONDUITE\PluginPackage\Projet\DVKGame_Host\Plugins\DriftVehicleKit`, vague « V1 » : `PluginPackage\STATUT.md:44-75`), fiche `TASKS/T02s-plugin-package.md`. Fusion à trois : chaque fichier changé seulement par le paquet est pris tel quel ; les 3 fichiers changés des deux côtés (`DVKVehicleComponent.h/.cpp`, `DVKTypes.h`) sont fusionnés, nos ajouts gardés (liste plus bas). `DVKCarPresetToge.cpp` et `DVKTireModelToge.cpp` sont devenus `DVKCarPresetOriginal.cpp` et `DVKTireModelOriginal.cpp` (même calcul, nouveaux noms ; `ApplyTogePreset` s'appelle `ApplyOriginalPreset`).
- Pris tels quels du paquet : toutes les sources sauf les 3 fusionnées et nos 2 ajouts ci-dessous, `README_FR.md`, `LICENCE.md`, `GUIDE.md`. Identiques des deux côtés (rien à faire) : `DriftVehicleKit.uplugin`, `DriftVehicleKit.Build.cs`, `DriftVehicleKit.cpp`, `DVKTireModel.cpp`, `DVKTuningLibrary.cpp`, `DVKTuningPart.h`.
- Jamais copiés : `Binaries/`, `Intermediate/` (nous compilons le plugin dans HotPoint), aucun média (le plugin n'en a pas).
- `GUIDE.md` renvoie à `..\..\..\..\ERRATA.md` et à `Documentation\` : ces fichiers restent dans le PluginPackage (`D:\ingenering\PACK_CONDUITE\PluginPackage\ERRATA.md`), sans copie.
- Tableaux `DVK_*.csv` (tâche 2 de T02s) : ceux du paquet, avec ses noms de voitures (`car_001`…`car_060`, `Akina_*` devenus `Cotes_*` ; `Thunderbolt_T40`, la voiture du départ, garde son nom). Ils ne sont plus « identiques à l'original » sur un point : dans `DVK_CarPresets.csv`, deux lignes perdues par le paquet sont remises depuis notre version du 30/10 par `Tools/dvk/preglages_pack.py` : `car_012` (vide dans le paquet ; notre ligne `Honda_Civic_VI_Tiger`, nom affiché vide comme dans le paquet) et `car_059`, la voiture de police (absente du paquet alors que `README_FR.md` l'annonce ; notre ligne `Toyota_Crown_Police`, nom affiché « Police », ajoutée à la fin). Leurs 6 colonnes nouvelles (carrossage, pincement, largeur des pneus) restent vides. `DVK_CarGeometry.csv`, `DVK_TuningParts.csv` et `DVK_AIPersonalities.csv` sont ceux du paquet, tels quels (seuls les noms ont changé, aucune valeur). Table des anciens noms vers les nouveaux, contrôlée ligne à ligne contre les deux géométries : `Tools/dvk/noms_voitures.csv` (écrite par `Tools/dvk/noms_voitures.py`).

## Nos changements dans le plugin (à garder à chaque nouvelle version du paquet)

Dans `DVKVehicleComponent.h/.cpp` et `DVKTypes.h` (depuis le 30/10) :

- **`FDVKBodyAccess`** : le pas de la voiture lit le corps, lui applique ses forces et lance le rayon de chaque roue par cette interface. Le tick du composant s'en sert sur la primitive racine (`FDVKPrimitiveBodyAccess`), sans rien changer à son calcul ; `AHotPointVoiture` lui donne la poignée de la physique (`FBodyInstanceAsyncPhysicsTickHandle`) dans `AsyncPhysicsTickActor` : le serveur fait un pas à chaque pas fixe de la physique (60 par seconde).
- **`SimulateStep(Dt, Body, bSuspensionOnly)`** : le pas, appelé par le propriétaire (le tick du composant est alors coupé) ; `bSuspensionOnly` : air, ressorts et poussée en l'air seulement (copies des clients, le serveur décide). Le pas s'arrête avant le moteur (`if (bSuspensionOnly) return;`).
- **`ApplyVehicleDataToBody()`** : ce que faisait `BeginPlay` (masse, centre de gravité, inertie, amortissements, cache des pneus `BuildOriginalCache`), rappelable quand la voiture change.
- **`bGameEsc`** (dans `FDVKAidsSettings`, coupé par défaut) : l'anti-dérapage du jeu d'origine décrit par le pack (`DrivingData\analyses\physique_specs.md` P22b, `docs\VPP_SOLVEUR.md` §6.2) ; `FDVKTelemetry::GameEscActivity`. Il s'enchaîne avec le paquet : embrayage `1 - max(ClutchInput, EscMax)` puis débrayage du frein à main ; freins `max(Brake, EscPressure)` puis frein à main ajouté après l'ABS.

Ajoutés le 01/11 (T02s) :

- **`UDVKVehicleComponent::UnknownMaterialGrip`** (`UPROPERTY`, 0,9 par défaut) : adhérence d'une roue sur un sol sans matériau physique **et** sur un matériau absent de `GripByMaterialName` (dont `DefaultPhysicalMaterial` du moteur), au sec comme au mouillé. Le paquet mettait 0,9 dans le premier cas mais 0,7 / 0,5 écrits en dur dans le second : une perte de 30 % que personne ne voyait. Notre voiture la pose depuis `Data/VoitureDVK.csv` (`adherence_sol_sans_matiere`).
- **`UDVKDriftScoreComponent::LoseChain()`** (publique) : jette la série de dérive en cours sans rien ajouter au total (envoie `OnLost` si une série existait, puis `ResetDrift()`). Le paquet a changé `BreakChain()`, qui encaisse maintenant la série : nos touches R, téléportation, Tab et F7 appellent `LoseChain()` pour qu'un retour au départ ne rapporte pas de points.

Corrigé le 04/11 (première correction de la physique du paquet, avec l'accord du créateur) :

- **Le sens du frein moteur** (`DVKVehicleComponent.cpp`, couple du moteur, `EngineBrakeSign`).
  - **Le défaut :** le paquet retranche toujours le frottement F du moteur (`T = gaz × M × (courbe + F) − F`), alors que le régime vient de la valeur absolue de la vitesse des roues. Avec un rapport avant et la voiture qui recule (ou la marche arrière et la voiture qui avance), ce frein poussait donc dans le sens du recul. Une voiture laissée en prise après une marche arrière repartait seule en arrière et s'emballait : la Thunderbolt_T40 réglée le 03/11 (15 N·m de frottement) passait de −0,7 à −70 km/h en 30 s sur le plat.
  - **La correction :** F est multiplié par s, le signe (adouci par une tangente hyperbolique) de la vitesse des roues motrices × le rapport. Ça donne `T = gaz × (M × (courbe + s F) + nitro) − s F`. En marche normale, s = 1 : rien ne change, et à fond le couple reste celui de la courbe.
  - **Essais :** `HotPoint.T02s.Fusion` (cas « en première en reculant, pédales relâchées », qui échoue sans la correction) et `HotPoint.T02z.Plat` (étape « arrêt »).

## Défauts relevés dans le paquet, non corrigés dans T02s

Ils changeraient la physique du paquet, que le créateur veut essayer telle qu'elle est ; à revoir après son essai.

- `FDVKWheelSetup::WidthCm` vaut 24 cm par défaut (`Public/DVKTypes.h`) : une voiture sans largeur de pneu dans le tableau prend × 1,2 d'adhérence (la spécification P09 dit 0,2 m, soit × 1,0).
- `GripMultiplier` du pneu est compté deux fois pour les modèles de pneus autres qu'`Original` (`DVKVehicleComponent.cpp` et `DVKTireModel.cpp`). Toutes nos voitures sont en `Original` : sans effet chez nous.
- La recharge de la nitro ne teste pas l'accélérateur (`DVKVehicleComponent.cpp`, partie « Nitro »), alors que `PluginPackage\STATUT.md:52` dit « seulement sans accélérateur ».
- `NitroTireGripMultiplier` n'est plus lu (encore écrit par les pièces dans `DVKVehicleDataAsset.cpp`).
- `FDVKPlayerOptions::bESC`, `AutoShift`, `bGamemix`, `bArcade`, `bAutoReverse` : déclarés, lus par personne dans le plugin.
