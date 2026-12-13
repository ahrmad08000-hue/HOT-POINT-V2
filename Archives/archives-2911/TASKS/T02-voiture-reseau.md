# T02 — Voiture en réseau et verdict (partie automatique)

> Statut : **terminée sauf essai à 2 PC et ressenti du créateur** (15/10/2026) : verdict **continuer**, tests verts, version jouable prête (fiche écrite par Claude Code en mode enchaîné ; à relire par le QG avec ses « Hypothèses à valider »). Ordre : T01b → **T02** → **ARRÊT 1** (bloquant) → TS1. La voiture testée est celle réglée en T01b.

## Pour qui

- **Agent** : Claude Code (chef), dans `D:\Hot Point\HotPoint`. Le morceau technique (physique en réseau) est confié à un **sous-agent Opus** ; le chef garde la boucle (branche, preuves, fusion, journal).
- **Modèle** : Opus (sous-agent) pour le réseau et le verdict ; Sonnet pour le reste.
- **3 sessions de travail au maximum** (`PRODUCTION.md` §4). Au-delà : arrêt bloquant et rapport.

## À lire avant de commencer

`AGENTS.md`, `ARCHITECTURE.md` §2, §6, §8, la section « Hypothèses à valider par le QG » de cette fiche, `ARCHITECTURE.md` §2 et §5 (surtout « Réseau : règles de construction et plan B »), `TASKS/_JOURNAL.md` (commandes qui marchent : compilation, tests sans écran, captures, fermeture et relance d'Unreal).

## Situation de départ (fin de T01b)

- 3 voitures (`POLICE`, `CIVILE_SPORT`, `CIVILE_LOURDE`) réglées par `Data/Vehicules.csv` : classe `UHotPointVehicleMovementComponent` (ligne appliquée dans `SetupVehicle`, pareil serveur et clients) et simulation `FHotPointVehicleSimulation` (le frein à main retire de l'adhérence aux roues arrière **dans** la simulation Chaos).
- Tout ce qui change le mouvement est **dans** la simulation Chaos ; aucune force ajoutée depuis le `Tick`. Exception à juger : `AHotPointVehiclePawn::Tick` (reprise d'Epic) appelle `GetMesh()->SetAngularDamping(...)` selon qu'on est en l'air ou non.
- Effets de caméra (champ de vision, recul, flou, tremblement) : à l'écran seulement.
- Aucune réplication de la voiture n'a été réglée : `bAsyncPhysicsTickEnabled` est faux, `PhysicsReplicationMode` vaut `Default`, la prédiction de physique est coupée dans le projet (`bEnablePhysicsPrediction` faux), `bSubsteppingAsync` n'est pas repris du modèle d'Epic.
- Tests : 6 tests verts (`HotPoint.T01`, `HotPoint.T01b.*`).

## But

Deux joueurs conduisent chacun une voiture sur la même rue, en réseau (un hôte, un invité), et la conduite façon NFS de T01b **tient** : réponse sans retard gênant, pas de téléportation visible (y compris en dérapage), collisions identiques sur les deux écrans, 10 minutes sans désynchronisation. À la fin, le créateur a : une partie à **2 joueurs simulés** à lancer d'un double-clic, une **version jouable Windows** à copier sur le PC d'un ami, un mode d'emploi, et un **verdict** appuyé sur des mesures (continuer / simplifier / autre moteur).

## Étapes

**Étape 0 — État des lieux, sans rien modifier**
1. `git status`, branche, `main` = `origin/main` ; les 6 tests verts (`.\Tools\lancer_tests.ps1 -Filtre "HotPoint.T0" -Dossier "Saved\Claude\T02"`).
2. Lire dans les en-têtes 5.8 : `PhysicsSettings.h` (`FPhysicsPredictionSettings`, `FPhysicsReplicationResimulationSettings`, `bTickPhysicsAsync`, `AsyncFixedTimeStepSize`, `bSubsteppingAsync`), `Actor.h` (`PhysicsReplicationMode`, `SetPhysicsReplicationMode`, `AsyncPhysicsTickActor`), `ChaosVehicleMovementComponent.h/.cpp` (`bUsingNetworkPhysicsPrediction`, `UNetworkPhysicsComponent`, entrées réseau), `NetworkPhysicsComponent.h`. Noter dans le rapport les chemins vérifiés.

**Étape 1 — Réglages du projet pour la Resimulation**
1. `Config/DefaultEngine.ini`, section `[/Script/Engine.PhysicsSettings]` : physique asynchrone et prédiction de physique activées (valeurs de départ ci-dessous). Chaque réglage est écrit dans le rapport avec sa raison.
2. **Juger `bSubsteppingAsync`** : le tester activé et désactivé sur le test réseau ; garder ce qui donne le moins de téléportations ; écrire le verdict.
3. **Juger l'avertissement « GameFeatureData »** (`LogGameFeatures: Error: Asset manager settings do not include a rule for assets of type GameFeatureData`) : s'il est sans effet sur le jeu, le laisser et le dire ; s'il gêne (réseau, démarrage), le corriger dans `Config/DefaultGame.ini` (règle d'Asset Manager). Ne pas modifier d'autre réglage de plugin.
4. Redémarrer l'éditeur après chaque changement de `UFUNCTION` ou de configuration de la physique.

**Étape 2 — La voiture en Resimulation**
1. `PhysicsReplicationMode = Resimulation` pour les voitures (dans le constructeur C++ de `AHotPointVehiclePawn`, pas dans un Blueprint) ; entrées de conduite (accélérateur, frein, volant, frein à main, **lacet**) transmises par le mécanisme Chaos prévu (`UNetworkPhysicsComponent`), pas par un RPC maison.
2. Le serveur est l'autorité ; l'invité prédit sa voiture et se corrige par resimulation. Vérifier que `FHotPointVehicleSimulation::ApplyInput` ne dépend que des entrées et de l'état physique du pas (pas d'état caché) : sinon le corriger.
3. Si une règle de T01b est violée par le moteur (force hors simulation, `Set…` à l'exécution) : la signaler et appliquer le plan B de T01b dans l'ordre (B1, B2, C).

**Étape 3 — Banc d'essai à 2 joueurs simulés, avec retard et pertes**
1. Test automatique `HotPoint.T02.*` (dans `Source/HotPoint/Tests/`) : un hôte (serveur d'écoute) et un invité dans la même partie dans l'éditeur, **100 ms de retard** et **1 % de paquets perdus** (émulation réseau d'Unreal), sur la rue de `L_Quartier_Proto` (ou la piste du test T01b). Chaque voiture est pilotée en C++ comme dans les tests de T01b.
2. Mesures écrites dans le journal d'Unreal : réponse de l'invité (délai entre l'entrée et le début du mouvement, vu par l'invité) ; **téléportations par minute** vues par l'invité (voiture de l'invité et voiture de l'hôte) ; écart d'une même voiture entre l'écran de l'hôte et celui de l'invité ; collision entre les 2 voitures (positions 1 s après le choc, des deux côtés) ; dérive après 10 minutes.
3. Scénarios : ligne droite, virage, **dérapage au frein à main** (celui de T01b), choc entre les 2 voitures, 10 minutes de conduite continue (sur la rue, demi-tours automatiques).
4. Captures dans `Saved/Claude/T02/` (au moins : les 2 voitures côte à côte, une collision).

**Étape 4 — Verdict (critères de la section « Hypothèses à valider par le QG » de cette fiche)**
Réussi si, sur les mesures de l'étape 3 : réponse sans retard gênant ; **au plus 1 téléportation visible par minute, y compris en dérapage** ; collisions identiques ; 10 minutes sans désynchronisation. Sinon : **B1** (couper les aides arcade une par une ; garder le dérapage obtenu par les roues et le frein à main) puis nouvel essai ; **B2** (voiture arcade simplifiée : boîte physique + forces dans `AsyncPhysicsTickActor`, même CSV) ; **C** (autre moteur : décision du créateur). Verdict B2 ou C = **arrêt bloquant**. 2 ou 3 sessions de réglage au plus avant B1, B2, C.

**Étape 5 — Version jouable Windows pour 2 PC**
1. Script `Tools/fabriquer_version_jouable.ps1` : cuisson et empaquetage Windows (UAT `BuildCookRun`, configuration Development, `-stage -pak`) dans `Saved/Claude/T02/VersionJouable/`. La première carte est `L_Quartier_Proto` ; pas de `.FBX`.
2. Dans le dossier livré : `Heberger.bat` (lance la partie en serveur d'écoute) et `Rejoindre.bat` (demande l'adresse de l'hôte, par exemple `192.168.1.20`, puis rejoint) ; **aucun** lancement automatique d'une voiture posée.
3. `MODE_D_EMPLOI_AMI.txt` en français simple : copier le dossier (clé USB ou lien), double-cliquer, répondre « Autoriser » au pare-feu, trouver l'adresse IP de l'hôte (`ipconfig`), touches (ZQSD/WASD, Espace = frein à main, Tab = caméra, Retour arrière = remettre la voiture), quoi noter (téléportations, retard, choc).
4. Le dossier et l'archive restent dans `Saved/Claude/T02/` : **jamais dans Git**.

**Étape 6 — Partie à 2 joueurs simulés pour le créateur**
1. Script `Tools/jouer_a_2_simule.ps1` (et un `.bat` à double-cliquer) : lance l'hôte et l'invité sur le PC du créateur avec 100 ms de retard et 1 % de pertes ; fenêtres côte à côte. Mode d'emploi en 5 lignes dans le rapport.
2. Préparer pour l'ARRÊT 1 : les critères de la section « Hypothèses à valider par le QG » de cette fiche sous forme de questions oui/non, avec le chemin du mode d'emploi pour l'ami.

## Chiffres de départ

| Réglage | Valeur de départ | Source |
| --- | --- | --- |
| Retard simulé | 100 ms | la section « Hypothèses à valider par le QG » de cette fiche |
| Paquets perdus | 1 % | la section « Hypothèses à valider par le QG » de cette fiche |
| Seuil d'erreur de position avant resimulation | 10 cm (défaut du moteur) | `PhysicsSettings.h` |
| Seuil d'erreur de rotation avant resimulation | 4 degrés (défaut du moteur) | `PhysicsSettings.h` |
| Seuils de vitesse linéaire et angulaire | coupés (défaut du moteur) | `PhysicsSettings.h` |
| Pas de la physique asynchrone | à lire dans le moteur, noter la valeur choisie | `PhysicsSettings.h` |
| Durée de l'essai continu | 10 minutes | la section « Hypothèses à valider par le QG » de cette fiche |
| Téléportations visibles tolérées | 1 par minute au plus, dérapage compris | la section « Hypothèses à valider par le QG » de cette fiche |

Ces valeurs sont des points de départ : les changer est permis (en réglant, pas en coupant la voiture), en le notant dans le rapport.

## Hypothèses à valider par le QG

- **Téléportation visible** : écart de position d'une voiture entre deux images consécutives supérieur à `déplacement attendu + 50 cm` (le déplacement attendu est la vitesse × le temps de l'image). Le seuil est une constante nommée en tête du test.
- **Réponse sans retard gênant** : délai entre l'entrée de l'invité et le début du mouvement de sa voiture à l'écran **inférieur à 120 ms** (la voiture de l'invité est prédite sur son PC, donc ce délai est celui d'une voiture solo).
- **Même chose sur les 2 écrans après un choc** : positions de chaque voiture, vues par l'hôte et par l'invité, à moins de 100 cm l'une de l'autre 1 s après le choc.
- **Désynchronisation** : écart de plus de 1 m entre l'hôte et l'invité pour la même voiture pendant plus de 2 s.

## Fichiers autorisés

- `Source/HotPoint/Vehicles/` (constructeur du pion, simulation, composant de mouvement)
- `Source/HotPoint/Tests/` (tests `HotPoint.T02.*`)
- `Source/HotPoint/HotPoint.Build.cs` : seulement les modules nécessaires aux tests réseau, à justifier
- `Config/DefaultEngine.ini`, `Config/DefaultGame.ini` : réglages de physique et d'Asset Manager (écrits dans le rapport)
- `Content/VehicleTemplate/Blueprints/` : seulement pour brancher un réglage réseau d'une voiture (pas de logique)
- `Tools/` (scripts d'empaquetage et de lancement)
- `Data/Vehicules.csv` : un réglage de conduite peut changer si le réseau l'exige (noté dans le rapport, `DT_Vehicules` réimportée)
- `TASKS/T02-voiture-reseau.md` (statut et rapport)
- `Saved/Claude/T02/` (preuves, version jouable ; jamais dans Git)

Tout autre fichier : accord du créateur et mention dans le rapport.

## Terminé quand

- [x] État des lieux fait (étape 0), en-têtes 5.8 cités
- [x] Voitures en Resimulation, entrées de conduite (lacet compris) par le mécanisme Chaos
- [x] `bSubsteppingAsync` et avertissement « GameFeatureData » jugés (verdict écrit)
- [x] Test `HotPoint.T02.*` : 2 joueurs, 100 ms, 1 % de pertes, tous les scénarios, mesures écrites
- [x] Verdict écrit (continuer / simplifier B1 / B2 / C) avec les mesures
- [x] `Build.bat` : code de sortie 0 ; tests T01, T01b et T02 verts (ou verdict B2/C expliqué)
- [x] Captures dans `Saved/Claude/T02/`
- [x] Version jouable Windows + `Heberger.bat`, `Rejoindre.bat`, `MODE_D_EMPLOI_AMI.txt`
- [x] `Tools/jouer_a_2_simule.ps1` (+ `.bat`) et mode d'emploi pour le créateur
- [ ] Le créateur répond aux critères de la section « Hypothèses à valider par le QG » de cette fiche et décide — **à l'ARRÊT 1**
- [x] Commits envoyés sur GitHub

## Rapport (10 lignes maximum, à remplir par Claude Code)

- Fait : physique asynchrone à 60 pas/s + prédiction de physique (`Config/DefaultEngine.ini`), voitures en `Resimulation` (constructeur C++ du pion), entrées de conduite (lacet compris) transmises par le `UNetworkPhysicsComponent` de Chaos ; l'amortissement de rotation d'Epic (3, toujours actif car `IsMovingOnGround` est faux) est passé du `Tick` à la simulation (`aide_amortissement_rotation` = 3 dans le CSV) ; remise sur roues demandée au serveur ; voiture visible jusqu'à 1 km (défaut 150 m : la voiture de l'autre disparaissait) ; apparition même si le départ est encombré ; outils de pilotage d'Unreal limités à l'éditeur dans `HotPoint.uproject` (hors liste, pour ne pas livrer un serveur sans mot de passe) ; compteur : étiquette « km/h » corrigée.
- Preuves : `Build.bat` code 0 (`Saved/Claude/T02/build_chef9.log`) ; 8 tests verts (`HotPoint.T01`, `T01b.*`, `T02.Reglages`, `T02.Reseau.Scenarios`) + `T02.Reseau.DixMinutes` (10 min) ; mesures à 100 ms aller-retour et 1 % de pertes : **0 téléportation** (ligne droite, virages, dérapage au frein à main, choc) ; réponse de l'invité : départ arrêté 150 ms (= hôte), en roulant 50 ms (accélérateur) et 67 ms (volant) ; choc : écart entre les 2 écrans 0,9 et 0,4 cm 1 s après ; 10 min continues : 0 téléportation, 0 désynchronisation, écart moyen 10 cm (max 73 cm), 16 et 18 demi-tours ; 4 captures dans `Saved/Claude/T02/captures/` (journaux : `tests_scenarios.log`, `tests_continu_10min.log`).
- Verdict : **continuer** (ni B1, ni B2, ni C) : tous les critères de la section « Hypothèses à valider par le QG » de cette fiche mesurés en simulation sont tenus, dérapage compris. Reste à confirmer sur 2 PC et par le ressenti du créateur à l'ARRÊT 1.
- `bSubsteppingAsync` : déclaré dans `PhysicsSettings.h` mais lu par aucun code du moteur 5.8 (recherche dans `Engine/Source` et `Engine/Plugins`) : sans effet, laissé à `False`. « GameFeatureData » : sans effet sur le jeu ni le réseau, **mais il fait échouer la cuisson** de la version jouable (la cuisson compte ce message comme une erreur : code de sortie 25) : **corrigé** par une règle d'Asset Manager dans `Config/DefaultGame.ini` (le message a disparu des journaux).
- Fait aussi : version jouable Windows (`Saved/Claude/T02/PointChaud_T02/` 1 Go et `.zip` 0,5 Go ; `Heberger.bat`, `Rejoindre.bat`, `MODE_D_EMPLOI_AMI.txt`), essayée sur ce PC (hôte + invité : connexion réussie, 0 erreur, 0 « ensure », outils de pilotage d'Unreal absents) ; `Tools/Jouer_a_2_simule.bat` (hôte + invité avec 50 ms par sens et 1 % de pertes, essayé : connexion réussie, retard bien appliqué). Reste : essai à 2 PC par le créateur (ARRÊT 1).
- Risques : essai à 2 vrais PC non fait (réseau réel, pare-feu) ; les captures avec rendu ralentissent des images et créent de fausses « téléportations » du banc (les mesures sont donc faites sans captures) ; la visibilité à 1 km est un réglage du prototype, à revoir pour la version 1 ; l'amortissement de rotation de 3 est maintenant dans le CSV (candidat à réglage au ressenti).
- Faits vérifiés / estimations / hypothèses : mesures ci-dessus (60 images/s réelles ; l'émulation compte en temps réel). Hypothèses du QG : seuils de la fiche (téléportation = écart > 50 cm au-delà du déplacement attendu ; réponse < 120 ms ; collision à < 100 cm après 1 s ; désynchronisation = > 1 m pendant > 2 s), tous tenus. Retard : 50 ms dans chaque sens chez l'invité (= 100 ms aller-retour, ping affiché 136 ms).
- En-têtes 5.8 vérifiés : `Engine/Source/Runtime/Engine/Classes/PhysicsEngine/PhysicsSettings.h`, `.../GameFramework/Actor.h` (`SetPhysicsReplicationMode`, `NetCullDistanceSquared`), `Engine/Plugins/Experimental/ChaosVehiclesPlugin/Source/ChaosVehicles/Public/ChaosVehicleMovementComponent.h` et `.../Private/ChaosVehicleMovementComponent.cpp` (réseau, entrées), `Engine/Source/Runtime/Engine/Public/Physics/NetworkPhysicsComponent.h`.
- Budget consommé : ≈ 4 h (dont un sous-agent Opus interrompu par la limite d'usage, repris en Sonnet) ; montant exact à lire avec `/cost`, non visible par l'agent.
