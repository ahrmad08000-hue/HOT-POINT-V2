# T02 — Voiture en réseau et verdict (partie automatique)

> Statut : **terminée sauf essai à 2 PC et ressenti du créateur** (15/10/2026) : verdict **continuer**, tests verts, version jouable prête (fiche écrite par Claude Code en mode enchaîné ; à relire par le QG avec ses « Hypothèses à valider »). Ordre : T01b → **T02** → **ARRÊT 1** (bloquant) → TS1. La voiture testée est celle réglée en T01b.

## Conduite rouverte le 29/11 (vitesse et dérapage) — méthode écrite avant le code

Demande du créateur, relayée par le chef : « la ralentir, elle va trop vite dans la ville ; améliorer le drift ». Le reste de la conduite 20/20 (13/11) ne bouge pas.

**Mesure de départ** (banc `HotPoint.T02p.Plat.60`, `Saved/Claude/T02_2911/avant`) : pointe 236 km/h (DEFAUT 240), 0-100 en 3,44 s ; turbo : pointe +60 % (384 km/h permis). Dérapage, essais du drift étendus de 80 seul à 40, 60, 80 et 100 km/h : lancement au frein à main 20° en 0,42-0,48 s partout ; tenu au gaz volant au milieu 26° et 96-102 % de la vitesse ; contre-braquage : sortie en 0,50-0,57 s ; glisse au plus 38° (aucun tête-à-queue). **Défaut trouvé : volant tourné dans le virage, la voiture freine** (43 % de la vitesse gardée à 60 km/h, 59 % à 80, 70 % à 100) ; sous 30 km/h le drift s'arrête : à 40 et 60 km/h, il est perdu (2 essais rouges).

**Cause, calculée puis vérifiée** : en drift, l'accroche latérale (adhérence × `drift_adherence` 0,5) pousse à angle droit du nez ; à 38° de glisse, sa part contre la trajectoire vaut 1,75 g × sin 38° = 1,08 g, la poussée n'en rend que 0,85 g × cos 38° = 0,67 g : −0,41 g, soit −50 km/h en 3,5 s depuis 68 km/h (mesuré : 68 → 29). À 26° (volant au milieu) les deux s'équilibrent (0,77 contre 0,76 g : 99 % mesuré).

**Décisions (une seule mise en œuvre)** :
1. **Vitesse de pointe 150 km/h** (au lieu de 240), le départ intact (0-100 en 3,4 s : la poussée ne change pas sous 138 km/h). Raison : la carte fait 1,2 km ; à 240 km/h on la traverse en 18 s, à 150 en 29 s, et les rues se prennent à 60-110 km/h. Repères : Forza Horizon 4 (nos données du 18/10) tourne à 110-170 km/h sur ses routes ; GTA Online laisse ~200 km/h sur une ville 3 à 4 fois plus grande (ordre de grandeur, non mesuré par nous). Coupure de pointe 5 % → **8 %** : la même bande de 12 km/h qu'avant, le limiteur se sent pareil.
2. **Turbo sous le même plafond** : `turbo_pointe_pct` 60 → **0** ; il garde sa poussée (+120 %, 0-100 en 1,6 s) mais ne dépasse plus 150 km/h. Abus fermé : semer la police au turbo en ligne droite.
3. **Toutes les voitures, police comprise, ont la même conduite** (une seule ligne `DEFAUT`, vérifié dans le code) : même plafond, la police n'est jamais plus lente. Le pilote IA garde son plafond (230 km/h) : la physique l'arrête à 150, comme le joueur.
4. **Rapports virtuels 6 → 4** : 37,5 km/h par rapport au lieu de 40 ; le son du moteur (20/20) change de rapport aux mêmes vitesses à 6 % près.
5. **Drift : la vitesse se tient au gaz** (nouvelle colonne `drift_ralentissement_max_g` = **0,10**) : en drift gaz tenu, la part des pneus qui freine le long de la trajectoire est bornée à 0,1 g (la part qui fait tourner la trajectoire ne change pas : l'angle et le rayon restent ceux du 20/20). Volant braqué 3,5 s à 60 km/h : 68 → 56 km/h au lieu de 29. Repères : CarX Street (jeu préféré du créateur) et Forza Horizon gardent l'élan en drift tant que le gaz est tenu. Ancienne ligne : 99 (aucune borne).
6. **Comparer : touche F12 au volant** (F1-F5, F9 et F11 sont pris par Unreal, F6-F8 par le joueur et le ciel) : conduite NOUVELLE ou D'AVANT (ligne `AVANT_2911` de `Data/ConduitePoursuite.csv`, copie exacte du 20/20), décidée par le serveur et copiée chez l'invité ; affichée en haut à gauche.

**Trois questions** : *abus* — le turbo ne donne plus de vitesse de pointe ; le drift qui garde la vitesse n'accélère pas au-delà de ce que donne la poussée et reste sous 150 km/h. *Le perdant* — le policier rattrape sur la même voiture ; le fuyard s'en sort par les virages et le drift, pas par la ligne droite. *Identité* — des poursuites dans des rues serrées, lisibles, où le pilotage compte.

**Cibles du banc** : pointe 150 ± 5 km/h ; 0-100 3,5 ± 0,4 s (inchangé) ; drift à 40, 60, 80, 100 : lancement 20° en 0,4-0,65 s, tenu 18-36° avec ≥ 75 % de la vitesse, braqué ≥ 30° tenu sans fin du drift, glisse ≤ 48° (aucun tête-à-queue), contre-braquage < 10° en ≤ 0,9 s. Les étapes du banc à 150-160 km/h passent à 140 (plus atteignables) ; la bascule F7 à 120.

**Résultat (29/11, 22 h 50)** — mesures `Saved/Claude/T02_2911/apres` et `reseau2`, toutes comme calculé : pointe **149,1 km/h** (145 atteints en 5,8 s), 0-100 **3,44 s** (inchangé), turbo 0-100 1,59 s et plafonné à 150 ; drift volant braqué 3,5 s : **80 / 85 / 89 / 91 %** de la vitesse gardés à 40 / 60 / 80 / 100 km/h (avant : drift perdu / 43 / 59 / 70 %), angle tenu 37,8-38,0° (inchangé), glisse au plus 38,4° ; tenu au gaz 26°, 98-103 % ; contre-braquage 0,50-0,57 s ; virage arcade 140 : rayon 52 m. Essais : `T02p` (Plat 30/60/144, Ville, Poursuite : la police rattrape toujours, Choc, Rues, Logique, Tables), `T02q`, `T02t` : 35 verts ; réseau hôte + invité à 100 ms et 1 % de pertes (`T02p.Reseau`, `T02t.Reseau`) verts, aucune téléportation ; **F12 de l'invité** : décidée par le serveur, copiée chez lui en 0,13 s (240 / 240 km/h), retour en 0,14 s (150 / 150). Capture au volant dans le vrai lanceur (`Saved/Claude/TJ1/voiture_2911`, regardée) : « CONDUITE : NOUVELLE, 150 KM/H (F12) » en haut à gauche. Non vérifié : la sensation (note du créateur) ; les chiffres du catalogue `Data/VoituresJouables.csv` (200 à 325 km/h, non lus par le code) restent à recaler si un garage les affiche un jour.

## Drift au clavier (29/11, après l'essai du créateur : conduite 20/20, drift 15/20) — sources et méthode avant le code

Ses mots : « il manque le maniement, il sort trop vite du drift, il ne répond pas assez aux touches » ; il demande de comprendre comment un drift est construit avant d'agir.

**Ce que disent les sources** (lues le 29/11) :
- Technique réelle : **le gaz règle l'angle, le volant oriente la voiture**. « Plus de gaz, plus d'angle ; moins de gaz, moins d'angle, les pneus arrière reprennent l'adhérence peu à peu » (DirtFish, *How to throttle steer*, dirtfish.com/?p=53146 ; même règle dans le guide Gran Turismo *Beyond the Apex*). Le drift ne s'arrête pas au premier relâché : il se referme progressivement.
- Clavier : touches tout ou rien, donc **on tapote l'accélérateur** pour tenir l'angle, et on ne garde pas le contre-braquage enfoncé (guides clavier de Forza Horizon 6 : differ.blog, gamerblurb.com).
- Code ouvert : *ArcadeCarPhysics* (Sergey Makeev, GitHub) rend l'accroche latérale **en 2,2 s** après le frein à main, jamais d'un coup ; *Basic Arcade Car Controller* (burhanreyhani, GitHub, MIT) ajoute un contre-braquage automatique proportionnel à la glisse^1,5 ; *Disney Speedstorm* (journal des développeurs) : les touches de direction resserrent ou desserrent l'arc ; plus c'est serré, plus on perd de vitesse ; le drift doit être facile à lancer et à tenir.

**Mesure de notre drift, comme un joueur au clavier** (3 essais ajoutés au banc à 60 et 80 km/h, `Saved/Claude/T02_2911/drift_avant`) :
- **gaz lâché 0,3 s au milieu du drift → drift perdu** (glisse 0°, il ne revient pas au gaz) : c'est « il sort trop vite ». Cause : la règle S17 « gaz lâché = drift fini, sortie nette » (le drift exigeait le gaz à chaque instant).
- volant dans le virage : +6° d'angle en **0,37-0,38 s** (gain `drift_tenue_par_s` 3/s, constante de temps 0,33 s) : « il ne répond pas assez ».
- contre-braquage bref 0,25 s : le drift survit déjà (13° au plus bas, angle revenu à 25°).

**Décision (une mise en œuvre)** :
1. **Gaz lâché, le drift continue et son angle baisse** de `drift_leve_deg_s` = **30°/s** ; gaz repris, l'angle revient à `drift_reprise_deg_s` = 60°/s ; le drift finit seulement sous 5° (≈ 1 s de gaz lâché). Un tapotement de 0,3 s retire 9° au plus. Ancienne ligne : 0 (comme avant).
2. **Réponse** : `drift_tenue_par_s` 3 → **4,5** (constante 0,22 s) : +6° en ≈ 0,30 s ; l'à-coup reste borné par `frein_main_lacet_accel_max_rad_s2` (240°/s²).
3. Inchangés : angles (26° volant au milieu, 38° volant dans le virage), vitesse tenue au gaz, contre-braquage qui referme le drift.

**Trois questions** : *abus* — tenir un drift sans gaz ne dure qu'une seconde et ralentit (frein moteur, pas de retenue de vitesse sans gaz) ; *le perdant* — le policier qui suit un fuyard en drift garde la même voiture et la même règle ; *identité* — des poursuites où le pilotage au clavier compte.

**Cibles du banc** : gaz tapoté 0,3 s : drift tenu, glisse jamais sous 15°, angle revenu ≥ 18° ; contre-braquage 0,25 s : drift tenu ; réponse : +6° en 0,35 s au plus ; gaz lâché volant tenu (« dérapage borné ») : sortie progressive en 1,3 s au plus (avant : 0,6 s), drift fini à 2,5 s ; tout le reste du banc inchangé.

**Résultat (29/11, minuit)** — `Saved/Claude/T02_2911/drift_apres`, `drift_cadences`, `drift_reseau` : gaz lâché 0,3 s : **le drift tient** (glisse au plus bas 20,7° à 60 km/h, 21,1° à 80 ; avant : perdu, 0°), angle revenu à 26° ; volant dans le virage : **+6° en 0,30 s** (avant 0,37-0,38) ; contre-braquage 0,25 s : drift tenu (11° au plus bas) ; gaz lâché pour de bon, volant tenu : sortie progressive en 1,18 s, drift fini ; angles inchangés (26° / 38°), contre-braquage franc : drift fini. Plancher de l'entrée en glisse 0,4 → 0,35 s (à 144 images/s l'entrée prenait 0,39 s ; l'à-coup reste sous 240°/s²). Essais : `T02p` (Plat 30/60/144, Ville, Poursuite, Choc, Rues, Logique, Tables), `T02q`, `T02t`, `T02.Reglages` verts ; réseau hôte + invité 100 ms / 1 % verts, F12 compris. Non vérifié : la sensation (note du créateur).

**Essai du créateur (30/11, 17 h 30) : drift 20/20**, « tout est parfait ». Conduite et drift **gelés** à nouveau : ne plus rien changer sans sa demande. Seule remarque : des défauts de texture sur la voiture (confiés à TC1, `TASKS/TC1-voitures.md`).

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


## 03/12 soir — session Développement : rouges T02 et voiture qui diverge chez le conducteur

- **`T02z.Plat` (4) VERTS** : la voiture de départ est la Kestrane Verdict (`car_039`) depuis le 12/11 (`Data/VoitureDVK.csv`), l'essai attendait encore la T40 : 0-100 mesuré 3,18 à 3,21 s aux trois cadences → attendu 2,95 à 3,45 s (même marge de ± 8 %) ; la caisse penche de 0,2° (T40 : plus de 0,5°) → l'essai vérifie que les ressorts agissent (> 0,1°).
- **`T02s.Presentation` (3) VERTS** : notre voiture 3D (`UHotPointVisuel3D`, TC1, 11/11) dérive du composant visuel du plugin et porte ses feux : exclue de la liste des pièces interdites. **`T02s.Noms` VERT** : la colonne `fichier` de `Data/CarrosseriesLegeres.csv` (TC1) garde le nom du fichier d'origine de chaque modèle : exemptée comme `source`. Aucun modèle touché.
- **`T02c.PanneauAPied` VERT** : « Enregistrer » réécrivait la table livrée `DT_Joueur.uasset`, en lecture seule sur le disque (fichier verrouillable LFS) : erreur « read only ». Une table livrée en lecture seule n'est plus réenregistrée (le CSV fait foi, la table en mémoire est à jour) : `Data/HotPointTableCsv.cpp`.
- **`T02c.MonterDescendre` ROUGE, cause non trouvée** : l'étape « conduire 3 s » (gaz 3 s puis frein jusqu'à moins de 2 km/h) dépasse 30 s. Hypothèse essayée puis retirée (le frein tenu devient la marche arrière : frein à main ajouté, toujours rouge). À reprendre : écrire la vitesse à chaque image de cette étape.
- **`T02z.Reseau` instable : cause trouvée, pas corrigée.** Trace `Saved/Claude/T02z/reseau_trace.csv` : à plat, la voiture de l'invité **monte et descend sans cesse** (hauteur de 49 à 97 cm) quand celle du serveur reste à 53,2 cm ; à plat (XY) l'écart à l'arrêt n'est que de 5 cm. La mesure 3D tombe donc entre 22 et 48 cm selon le moment de l'oscillation. Ne pas toucher à la limite de 30 cm : c'est le défaut lui-même. **Même famille que la voiture vue couchée chez le conducteur** (déroulé `degats`, 03/12) : la copie prédite chez le joueur ne garde pas la hauteur et l'assiette du serveur.
- **Méthode pour la suite (une correction, puis mesure)** : (1) essai automatique : hôte + invité, 100 ms et 1 %, l'invité roule puis choc contre un mur à 20-40 km/h ; écrire à chaque pas la hauteur, le roulis et le tangage chez les deux, et chaque recalage de `HotPointPredictionVoiture` (seuil, appliqué ou non, sur quels axes) ; (2) lire si le recalage ne reprend que la place à plat (XY) et laisse la hauteur et l'assiette à la copie, ou si la copie `bSuspensionOnly` / l'état d'après un choc les écrase ; (3) une seule correction (reprendre hauteur et assiette du serveur au recalage), puis banc 30/60/144, `T02z.Reseau`, `T02t.Reseau`, F12 verts. Aucun chiffre de tenue, de puissance ni de direction ne bouge.

## 04/12 nuit — voiture de l'invité qui monte et descend / en travers : lecture du code, méthode affinée

- **Ce que le code fait déjà** (`Vehicles/Voiture/HotPointPredictionVoiture.cpp`, `Recaler`) : à chaque état du serveur, l'écart avec l'historique au même pas est ajouté **en entier** (place 3D, rotation, vitesse, vitesse de rotation) dès qu'il dépasse 1 cm, 0,1° ou 5 cm/s. La hauteur et l'assiette sont donc déjà reprises : l'hypothèse (3) de la méthode du 03/12 ne tient pas telle quelle.
- **Cause soupçonnée, lue dans le moteur** : l'état du serveur arrive par `FRepMovement` (`UE_5.8/Engine/Source/Runtime/Engine/Private/Engine/ReplicatedState.cpp`, constructeur l. 34-36, `NetSerialize` l. 95-105) avec ses arrondis par défaut : place au cm entier, vitesses au cm/s entier, **rotation sur un octet par angle (360/256 = 1,4°)**. L'assiette reçue est donc fausse de 0 à 0,7° à chaque envoi, toujours au-dessus du seuil de 0,1° : chaque recalage tourne la caisse d'un angle au hasard et la pose sur ses ressorts d'un coup, plusieurs fois par seconde ; les ressorts rebondissent (trace : 46 à 106 cm de hauteur, roues qui quittent le sol toutes les 0,3 s). Après un choc (caisse inclinée, vitesse de rotation), le même bruit vaut davantage : voiture vue en travers.
- **Sources** : le moteur lui-même (lignes ci-dessus ; les niveaux d'arrondi ne voyagent pas : client et serveur lisent ceux du constructeur, il faut donc les régler dans le constructeur de la voiture, des deux côtés). Les jeux de course en réseau (prédiction et recalage, articles de Glenn Fiedler « Networked Physics » et « State Synchronization ») compressent l'orientation finement (« smallest three ») et notent qu'un arrondi trop grossier, réappliqué sans cesse, fait trembler les corps au repos.
- **Mesure avant** : `T02z.Reseau` écrit maintenant à chaque image le roulis et le tangage des deux voitures et le dernier recalage (reçus, appliqués, écart de place et d'angle) ; puis une 2e partie : mur posé à 12 m, l'invité lâche le gaz à 30 km/h, choc, écart de hauteur et d'assiette dans le temps (`Saved/Claude/T02z/reseau_trace.csv`, `reseau_choc.csv`).
- **Une seule correction prévue** : dans le constructeur de `AHotPointVoiture`, arrondis fins pour la voiture seule : rotation sur 2 octets par angle (0,0055°), place et vitesses au 1/100 (`RoundTwoDecimals`). Coût : environ 6 octets de plus par envoi et par voiture. Aucun chiffre de tenue, de puissance ni de direction ne bouge.
- **Réussite** : hauteur de l'invité à plat dans ± 3 cm de celle du serveur à l'arrêt ; `T02z.Reseau` vert sur 3 passages de suite sans toucher la limite de 30 cm ; après le choc, assiette à moins de 3° ; banc 30/60/144, `T02t.Reseau`, `T02t.Prediction` verts ; F12 vert.

### 03/12, 23 h 30 — mesure avant : l'hypothèse de l'arrondi est fausse, vraie cause trouvée

- **Mesure** (`Saved/Claude/T02_rebond_avant`, traces `Saved/Claude/T02z/reseau_trace.csv` et `reseau_choc.csv`) : à l'arrêt, l'écart d'angle de chaque recalage est de **0,003 à 0,05°** (roulis et tangage ~0 des deux côtés) : l'arrondi de la rotation n'y est pour rien. La voiture de l'invité **saute tout droit** (hauteur 45 à 125 cm, serveur 53,2 cm), ~38 recalages par seconde, **presque tous appliqués** (1062 sur 1069) à cause d'un écart de hauteur de 1 à 18 cm. Choc au mur à 39 km/h : à l'arrêt, l'invité voit sa voiture **penchée de 26°** de plus que le serveur (au plus 87° et 82 cm de hauteur après le choc) : c'est la voiture vue en travers.
- **Cause** : le recalage ajoute à la voiture d'aujourd'hui l'écart mesuré 100 ms plus tôt, sans rejouer les pas entre les deux. C'est juste pour ce qui roule librement (avancer, glisser de côté, cap), car un décalage y reste un décalage. C'est faux pour ce que les ressorts tiennent (hauteur, roulis, tangage) : entre-temps, les ressorts ont déjà changé cet écart, et le coup ajouté en retard relance l'oscillation à chaque envoi (une correction en retard sur un ressort entretient le rebond, comme une balançoire qu'on pousse au mauvais moment).
- **Correction (une seule)** : `Recaler` reprend toujours la place à plat, le cap et leurs vitesses ; la hauteur, le roulis, le tangage (et leurs vitesses) ne sont repris que si l'écart est grand : plus de 15 cm ou plus de 3° (voiture vraiment ailleurs, après un choc, un saut, une voiture retournée). Sous ces seuils, les ressorts de l'invité tiennent la caisse sur le même sol que le serveur. Seuils : 3° = la limite d'assiette des essais ; 15 cm = au-dessus de l'écart de ressorts normal entre deux copies (quelques cm), en dessous d'une voiture visiblement décalée. Aucun chiffre de tenue, de puissance ni de direction ne bouge.
- **`T02c.MonterDescendre`, cause trouvée** : le sol de l'essai faisait 100 m ; la Verdict atteint 88 km/h en 3 s (36 m) et freine sur ~27 m : elle tombait du sol. Sol de l'essai porté à 300 m (l'essai seulement).
- **Résultat (04/12, 0 h 05)** — `Saved/Claude/T02_rebond_apres`, `_tout`, `_rejeu1`, `_rejeu2` : à l'arrêt, l'invité voit sa voiture à **0,7 cm** de celle du serveur (avant : 45 cm), même hauteur (53,2 cm des deux côtés, avant 45 à 125 cm), sur 4 passages de suite ; limite de 30 cm inchangée. Choc au mur à 31-32 km/h : à l'arrêt **5,4 à 5,6 cm, cap 0,3°, assiette 0,00 à 0,05°** (avant : 34 cm, 7,8°, 26°) ; après le choc, au plus 0,5 cm de hauteur et 0,3° d'assiette d'écart (avant 82 cm et 87°). `T02t.Prediction` (avec les deux nouveaux cas), `T02t.Reseau`, `T02p.Reseau` (F12 compris), banc `T02p`/`T02z` Plat et Ville 30/60/144, `T02c` (MonterDescendre compris), `L02.*` : **71 verts**. Deux rouges d'un passage, verts au rejeu : `T02q.Reseau` (casque audio du PC changé pendant l'essai) et `T02z.Ville.30` (un outil a interrogé le port MCP de l'éditeur d'essai) ; rien du jeu. Non vérifié : à l'œil chez un vrai joueur, et sur le serveur dédié (déroulé `degats`).

## Réglage de la conduite et du son du 20/12/2026

- **Vérifié en solo** sur la ville existante. Direction progressive à haute vitesse, freinage renforcé, entrée du frein à main en 0,45 s et recharge accélérée en drift. La ligne AVANT_2911 reste disponible.
- Nitro par Maj gauche ou Ctrl gauche avec les gaz. Montée en 90 ms, coupure au freinage et à 99 % de la pointe, reprise sous 95 %. Après épuisement, relâcher la touche avant la prochaine poussée. Le pilote automatique attend 30 % de réserve pour relancer.
- Musique au titre, au salon puis au volant, avec baisse pendant les chocs, la glisse et la nitro. Le réglage de console `HotPoint.Musique` va de 0 à 1. Dix sons dans `Content/HotPoint/Audio/`, dont six réemplois. Budget ElevenLabs de 515 crédits annoncés pour cette passe.
- **Preuves** dans `Saved/Claude/T02p/Sonorisation/` — `ecoute.html` rassemble les extraits réels et les sons isolés. Compilation réussie et 27 tests réussis dans `tests_final.log`. Le parcours de `Saved/Claude/TJ1/conduite_finale/` relève 40, 114, puis 142 km/h. Les touches et la voiture sont celles du jeu.
- Deux corrections de compilation dans le test de carrière T22, chemin du fichier d’outils et comparaison des entiers avec la même tolérance. Test réussi.
- Restent à valider le ressenti en poursuite à deux PC et la version distribuable. Vérifier les droits de diffusion des sons avant publication.
