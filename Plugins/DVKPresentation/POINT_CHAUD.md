# DVKPresentation dans POINT CHAUD

## D'où vient ce plugin

- **01/11/2026** (copie faite le 02/11), fiche `TASKS/T02s-plugin-package.md` : copié depuis le PluginPackage du créateur, `D:\ingenering\PACK_CONDUITE\PluginPackage\Projet\DVKGame_Host\Plugins\DVKPresentation`, fichier par fichier : `DVKPresentation.uplugin`, `Source/DVKPresentation/` (`DVKPresentation.Build.cs`, 8 en-têtes dans `Public/`, 8 `.cpp` dans `Private/`), `README_FR.md`, `GUIDE.md`, `LICENCE.md`. 21 fichiers, identiques octet pour octet à ceux du paquet, sauf la ligne ajoutée plus bas. Fins de ligne gardées telles quelles.
- Jamais copiés : `Binaries/`, `Intermediate/` (nous compilons le plugin dans HotPoint). Le plugin n'a pas de dossier `Content` : aucun média.
- Le plugin ne dépend que du moteur (`Core`, `CoreUObject`, `Engine`, `InputCore` : `DVKPresentation.Build.cs`) ; il n'a rien de réseau. Il est branché dans `HotPoint.uproject` et dans `Source/HotPoint/HotPoint.Build.cs`.
- `GUIDE.md` renvoie à `ERRATA.md` et à `Documentation\conduite\RESSENTI.md` : ces fichiers restent dans le PluginPackage, sans copie.
- Droits : `Docs/Licences/LISTE.md` (ligne du 01/11/2026, T02s). Le paquet indique la licence MIT (`PluginPackage\LICENSE`, texte plus bas).

## Notre changement dans le plugin (une ligne, à garder à chaque nouvelle version du paquet)

- `Source/DVKPresentation/Private/DVKForceFeedback.cpp`, `ApplyPad` : **`Info.CallbackTarget = this;`** (commentaire « POINT CHAUD »). Sans propriétaire, l'action latente de `APlayerController::PlayDynamicForceFeedback` est jetée par le moteur avant d'avoir démarré : le passage global des actions latentes (`LevelTick.cpp:1797`, `ProcessLatentActions(nullptr)`) prend une action sans objet pour celle d'un objet détruit et l'efface (`LatentActionManager.cpp:240-275`) sans appeler `UpdateOperation`, seul endroit qui donne l'effet à la manette (`PlayerController.cpp:4335`) : la manette ne vibrait jamais. Avec le composant comme propriétaire, l'effet est mis à jour à chaque image (même numéro `'DVK1'`) au lieu d'être recréé.

## Ce que le jeu utilise (fiche T02s, décision 6)

Tout tourne seulement sur la machine du joueur qui conduit, à partir de l'état déjà répliqué de la voiture (tableau de bord calculé par le serveur, nom de la voiture, vitesse du corps) et des touches de cette machine : rien ne donne la main à un invité, rien n'est créé sur un serveur dédié.

- **`FDVKPresentationState`** : rempli à chaque image par `UHotPointPresentationDVK` (`Source/HotPoint/Vehicles/DVK/HotPointPresentationDVK.*`), qui ne décide rien.
- **`UDVKForceFeedbackComponent`** (vibrations de la manette) : créé au premier besoin, seulement sur la voiture que conduit le joueur de cette machine ; son tick est coupé et notre composant appelle `Step` ; `bWheelForce` faux (Unreal n'a aucune sortie pour un volant) ; force et marche/arrêt dans `Data/PresentationDVK.csv`.
- **`UDVKCameraRig`** (10 vues, touche **K** de l'outil d'essai) : créé au premier appui sur K, jamais actif (`bAutoActivate` faux et tick coupé avant `RegisterComponent`, jamais `Activate`) : il ne devient jamais la caméra de la voiture (`AActor::CalcCamera` ne prend qu'une caméra active). Sa pose est lue par notre modificateur de caméra `UHotPointCameraRigDVK` (priorité 131, après la 20/20 et les vues du pack ; il rend toujours `false`). Supports de caméra de chaque voiture : `Data/DVK/cameras_datatable.csv` (copie du paquet).
- **`ADVKHud`** (écran de conduite du pack, touche **J** de l'outil d'essai) : posé comme écran du joueur, `bShowKeys` faux (la liste de touches du paquet est en QWERTY), rempli par `UHotPointPresentationDVK` ; notre tableau de bord est caché pendant ce temps, et l'écran d'avant revient quand on appuie de nouveau sur J ou qu'on quitte la voiture.

## Ce qui n'est pas utilisé (compilé avec le plugin, jamais créé par le jeu)

- `UDVKVehicleAudioComponent`, `UDVKVehicleSoundSet` : non utilisés. Mise à jour du 11/11 (S1 sons-voitures, fiche `TASKS/TS-sons-voitures.md`) : la mention « sons interdits » est **périmée** — décision du créateur du 06/11 : les sons de `PACK_CONDUITE\SONS` sont permis pour les 20 voitures jouables, et ils sont intégrés. Mais pas par ce composant : il crée un composant audio Unreal par boucle et les garde tous en vie à volume nul (des centaines de voix pour 14 voitures) et rejoue le choc à chaque image (`DVKVehicleAudio.cpp`). Le jeu les lit avec son propre mélangeur, une voix par voiture (`Source/HotPoint/Vehicles/Voiture/HotPointSonVoiture*`, banques faites par `Tools/sons_voitures/construire_banques.py`) ; le son calculé reste en repli.
- `UDVKCarVisualComponent`, `UDVKCarVisualSet`, `UDVKCarCatalog`, `ADVKCarPreviewActor` : leur seul rôle est d'afficher les maillages d'origine (`/Game/DVK/CarCatalog`, `DVKCarVisual.cpp:243`).
- `UDVKEmergencyLightsComponent` : il lui faut les points de la carrosserie d'origine et la sirène d'origine ; nos gyrophares (`UHotPointEffetsVoiture`) font la même chose avec les mêmes chiffres, et la sirène est à Ibrahim (T02i).
- `UDVKPoliceFlashComponent` : même loi que notre flash (`HotPointEffetsCalcul.cpp`), mais sans masque ; le nôtre a sa matière et ne vise que le joueur de la machine.
- La force du volant (`OnWheelForce`), la boîte manuelle, la conduite à la manette, le pion et le mode de jeu du projet hôte, la `Config` du projet hôte.

## Limites connues du paquet (non corrigées : sans effet chez nous ou outil de comparaison)

- Rig de caméra : la poursuite suit la vitesse « à l'inverse de la référence » (`GUIDE.md` du paquet) ; pas de sonde contre les murs, pas de retard du bras. C'est une vue de comparaison derrière K.
- Vibrations : une seule intensité pour les deux moteurs (la plus forte des deux) ; elles sont calculées même au clavier, mais rien ne vibre sans manette. ABS et type de sol ne sont pas répliqués chez nous : ils restent à faux / asphalte (pas de vibration d'ABS ni de sol).
- `UDVKVehicleAudioComponent` rejoue le son de choc à chaque image tant que `ImpactEnergy` reste positif (pas utilisé).

## Licence indiquée dans le paquet (`PluginPackage\LICENSE`)

```
MIT License

Copyright (c) 2026 The DVK Authors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
