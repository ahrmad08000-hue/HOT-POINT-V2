# POINT CHAUD — Technique

> Installation du projet, architecture du code et risques techniques. Les noms de classes Unreal cités ici sont à **vérifier dans les en-têtes du moteur 5.8** avant chaque usage (`AGENTS.md` §7).

## 1. Installation du projet

| Élément | Choix |
| --- | --- |
| Moteur | Unreal Engine **5.9** depuis le 12/12/2026 (avant : 5.8.4 ; `Docs/Migration-5.9/`), dans `C:\Users\Ahramd\Epic Games\UE_5.9`, projet **C++** créé avec le modèle Third Person |
| Dossier | `D:\Hot Point\HotPoint`, module `HotPoint` |
| Dépôt | Git + Git LFS, **GitHub privé** (jamais public : licences des assets). Depuis le 18/10, `.uasset` et `.umap` sont **verrouillables** : on les verrouille avant de les modifier (`AGENTS.md` §6) |
| Ignoré par Git | `.mcp.json` et `.claude/` (réglages propres au PC) ; `Saved/` |
| Bibliothèque d'assets | **Hors du dépôt** : `D:\Hot Point\HotPoint_Assets\`. Chaque tâche importe seulement ce qu'elle utilise (limite de 10 Go de GitHub LFS) ; ce qui n'est plus référencé y retourne. Budgets de taille : `STYLE.md` §10 |
| Agent chef | Claude Code dans l'application Claude desktop (onglet Code), session « Local » sur `D:\Hot Point\HotPoint` |
| Serveur Unreal MCP | Port **18765** (le 8000 est pris par un autre programme), démarrage automatique, « All Toolsets » activé, outils limités à l'éditeur. À l'ouverture, si Unreal demande d'ajouter « GameFeatureData » : répondre Oui |
| Plugins Unreal activés | ChaosVehiclesPlugin (voitures), GameFeatures, StateTree si pertinent pour l'IA, ModelContextProtocol et toolsets MCP (éditeur seulement) |
| Plugins de Claude Code | Unreal Engine Skills for Claude Code (Epic, prioritaire), superpowers, planning-with-files : règles d'usage dans `AGENTS.md` §9 |
| Rendu | **Ray tracing désactivé** (`r.RayTracing=False`). Éclairage et reflets selon la qualité du joueur. Sur la RTX 4080 le 31/12, relevé avant DA7 dans Ville-Neuve en jeu hors écran avec Unreal 5.9, **Épique** (`sg.GlobalIlluminationQuality=3`, `sg.ReflectionQuality=3`, `r.Lumen.FinalGatherMethod=1`, `r.Lumen.Reflections.Allow=1`). En Moyen (1/1), Lumen Lite et reflets écran. En Bas (0/0), sans Lumen. Voir [DA7](TASKS/DA7-graphismes.md). |
| Variantes du modèle | `Variant_Combat`, `Variant_Platforming`, `Variant_SideScrolling` : inutiles, mais **rien n'est supprimé** sans accord |
| Serveur dédié | Cible « Server » Linux, moteur compilé depuis le code source et environnement de production dès le socle multijoueur |

## 2. Principes

1. **Le serveur dédié décide dès le départ** : vols, chaleur, statut, arrestations et libérations, progression, montée et descente des voitures, inventaires, butin, physique et règles de partie. Les joueurs envoient des demandes ; l'état validé revient par la réplication d'Unreal. Chaque système est conçu et testé pour fonctionner avec des clients distants et un serveur dédié, pas d'abord comme une partie hébergée par un joueur. Les tests réseau automatisés couvrent les systèmes concernés ; des essais multi-machines et de charge sont intégrés à la production.
2. **Façon de coder libre** (décision du créateur, 21/10 ; remplace « logique en C++, pas en Blueprints ») : C++, Blueprint ou tout autre langage meilleur ou plus adapté, plugins, outils ou packs tout faits, de toutes les façons possibles du moment qu'on arrive au résultat. Les Blueprints sont des fichiers binaires qui ne se fusionnent pas : un seul propriétaire à la fois, verrou LFS avant modification. Depuis le 30/10, les voitures viennent du plugin DriftVehicleKit (`Plugins/DriftVehicleKit/`) ; le pack Drivable Cars Advanced est sorti le 24/10 (base blanche).
3. **Données dans des CSV** (texte, fusionnables), importés en Data Tables.
4. **Modules découplés** : chaque module ne dépend que de **Core** et **Data**, et parle aux autres par des **événements** de Core.
5. **Un dossier = un seul propriétaire** (`AGENTS.md` §6).
6. **Penser à 14 joueurs (et à leurs policiers IA, SWAT et militaires) dès le début** : ne répliquer que l'utile, à la bonne fréquence.
7. **Kits et projets extérieurs** : ils peuvent servir de modèles à lire ou entrer dans le jeu lorsque leur utilité, leur licence et leur intégration sont vérifiées. La base actuelle des véhicules est DriftVehicleKit (§3) ; « le serveur décide » reste la règle. Liste et usages retenus : §9.
   - **Conduite** (base blanche du 24/10, source unique du 30/10) : plugin **DriftVehicleKit** (§3, ligne Vehicles) ; le serveur décide. *Historique, sorti le 24/10 (repère `sauvegarde/avant-base-blanche`) :* les voitures du **pack Drivable Cars Advanced Multiplayer** (Blueprint, moteur Chaos Vehicles, suspension d'origine de Chaos : `p.Vehicle.DisableConstraintSuspension=0`), dont le Blueprint de base `BP_NewBaseVehicle` a pour parent notre classe C++ `AHotPointVoiturePack`. Notre **pilote de poursuite** (`Vehicles/Poursuite/`) remplace la direction du pack et ajoute le turbo, dans le pas physique. **Le serveur décide** : le mécanisme du pack qui laissait le joueur envoyer sa position (`ForceReplicationCorrection`) est coupé ; la physique de Chaos est répliquée par le serveur avec prévision chez le joueur. Cible et règles : `GAME_DESIGN.md` §6.
   - Armes, police, arrestation : écrites par nous en C++ (aucun kit réseau compatible trouvé). Lyra sert de **lecture** pour les tirs vérifiés par le serveur.
   - GAS (Gameplay Ability System) : à utiliser lorsque ses capacités apportent un bénéfice clair ; les systèmes de jeu peuvent également employer des composants et interfaces C++ ou Blueprint adaptés.
8. **Les sensations se jugent à l'essai du créateur** : le créateur conduit (ou tire), donne une note sur 20 ; les réglages de développement se font par CSV, paramètres et outils d'essai séparés. L'interface de réglage du jeu livré est réservée au joueur (sensibilité, touches, son, musique et autres paramètres de ce type).

## 3. Les modules

Le jeu complet est organisé en modules et systèmes distincts dans le projet Unreal ; les dépendances sont définies par interfaces et contrats documentés.

| Module | Dossier | Rôle | Expose aux autres |
| --- | --- | --- | --- |
| **Core** | `Source/HotPoint/Core/` | Types communs, camps, événements | Équipe (Police, Bandit) ; description d'un crime ; événements : crime commis, objet illégal sorti, chaleur changée, statut recherché changé, mis à terre, relevé, monté ou descendu d'une voiture, voiture volée, voiture saisie, voiture touchée (dégâts en % de sa vie), voiture hors service, sirène allumée ou éteinte, arrestation, libération, trahison, zone de recherche (point chaud), signalement, vu par la police, planque, butin porté. État du joueur : chaleur, recherché, jauge de repérage, posture, « correspond à la description », point chaud (au propriétaire) |
| **Data** | `Source/HotPoint/Data/` + `Data/*.csv` | Structures des lignes, chargement | Véhicules, butin, armes (avec `chargeur`, `reserve_depart`, `calibre`), chaleur, lieux (T06a). Version 1 : niveaux, expérience, objets |
| **Player** | `Source/HotPoint/Player/` | Personnage à pied à la première personne (marcher, courir, sauter) ; **interaction** (touche E, maintenue ou non) ; monter et descendre des voitures, sauter d'une voiture en marche | Une **interface C++ commune** pour tout ce qui réagit à la touche E (voiture, porte, point de fouille, bandit à terre…) ; événements « monté », « descendu » |
| **Heat** | `Source/HotPoint/Heat/` | Chaleur par joueur (0 à 100), paliers, « Se faire oublier », posture « à interpeller / armé » ; **la piste** (`Heat/Piste/`, T04b) : signalements, point chaud qui vieillit, délai et précision par palier, description | Ajouter de la chaleur ; lire le palier ; point chaud (centre, rayon) par `OnZoneRecherche` ; signalement par `OnSignalement` (pour les appels radio) ; « palier changé », « chaleur à zéro » |
| **Crime / Loot** | `Source/HotPoint/Crime/` : `Crime/Lieux/` (lieux, points de fouille, objectif commun ; session fouille), `Crime/Sac/` (sac, emplacements, coffre, réserve de planque ; session argent-sac), `Crime/HotPointCrimes.*` (statut recherché ; session piste) | Lieux à voler, sac de butin, statut recherché, alarme d'une voiture volée | Signaler un crime ; « ce joueur est-il recherché ? » ; sac porté, perdu, volé |
| **Weapons** | `Source/HotPoint/Weapons/` | Bras et armes à la première personne, pistolet à la réapparition, une seule classe d'arme réglée par le CSV, munitions, tirs vérifiés par le serveur malgré le retard, santé, dégâts (y compris dans le temps), mise à terre | Équiper ; tirer ou frapper ; « touché », « mis à terre », « relevé » |
| **Police** | `Source/HotPoint/Police/` | Police IA à pied et en véhicule, patrouille, recherche, repérage, poursuite, plaquage, menottes, outils et coordination avec la police humaine ; choix entre C++ et StateTree selon les besoins, testable en serveur dédié | Aucun appel direct : réagit aux événements |
| **Prison** | `Source/HotPoint/Prison/` | Menottes sur place, compte à rebours de 2 min 30 s, libération par un voleur, « succombe » (spectateur ou retour au QG) ; saisie du butin et des armes (`GAME_DESIGN.md` §8 et §9) | Arrêter ; libérer |
| **Vehicles** | `Source/HotPoint/Vehicles/` | **Voitures du plugin DriftVehicleKit** (conduite V2, base blanche du 24/10, source unique du 30/10 ; plugin dans `Plugins/DriftVehicleKit/`) : `Vehicles/Voiture/` (la voiture `HotPointVoitureDVK.*`, la voiture à pied et touche E `HotPointVoiture.*`, caméra libre `HotPointCameraLibre.*`, son calculé `HotPointSonVoiture.*`, prédiction, carrosseries `HotPointCarrosserie.*`), `Vehicles/DVK/` (caméra et présentation), `Vehicles/Effets/` (effets, caméra du paquet, flash de police), `Vehicles/Poursuite/` (pilote IA de T02p : outil d'essai, absent du jeu livré) ; réglages : `Data/VoitureDVK.csv`, `Plugins/DriftVehicleKit/DVK_CarPresets.csv` (une ligne par voiture) ; modèles détaillés des 20 voitures : fiche `TASKS/TC1-voitures-3d.md`. **Points de vie et panne « moteur cassé »** (règle primordiale) : `Vehicles/Degats/` (T02h). **Sirène et klaxon** : `Vehicles/Sirene/` (T02i). Caméra qui ne traverse pas les murs, surfaces, secousse aux chocs : T02j | Voiture choisie par une ligne de `DVK_CarPresets.csv` ; `vie_max` dans `Vehicules.csv` ; place conducteur libre ou occupée ; « voiture saisie », « voiture hors service » |
| **Ville** | `Source/HotPoint/Ville/` | Circulation civile légère lancée par le serveur (`Circulation/`, TM2), civils qui marchent et objets portés volables ; civils braqués, frappés ou tués, et riposte de certains (TM2, 06/11 ; « comme un vrai criminel », `GAME_DESIGN.md` §6 ; personnages classiques et contrôleur IA sur le serveur, pas Mass : `TASKS/TM2-methode-civils.md` ; dossier choisi par la session civils), ambiance sonore de la ville (`Ambiance/`, T02i) | Rien : réagit aux événements (poursuite, sirène, crime vu par un civil) |
| **Commissariat** | `Source/HotPoint/Commissariat/` | Réapparition de la police, armoire, départ des voitures, scellés, fourrière et réparation | Point de réapparition de la police ; se réarmer |
| **Ville : commerces, distributeurs, banque, intérieurs** | `Ville/Commerces/`, `Ville/Distributeurs/`, `Ville/Banque/`, `Ville/Interieurs/` | Commerces et employés IA, horaires ; distributeurs (forcer, carte volée) ; banque jouable ; intérieurs (une session chacun ; `Data/Commerces.csv`, `Distributeurs.csv`, `Banque.csv`, `Data/Interieurs/`) | Ouvert ou fermé ; réaction d'un employé (signalement) |
| **Ville : grands coups, carte vivante** | `Ville/GrandsCoups/`, `Ville/CarteVivante/` | Yacht et autres grands coups ; prendre, porter, cacher et extraire | Grand coup ouvert ou fermé ; objet porté |
| **Personnages** | `Source/HotPoint/Personnages/` | Apparence des personnages joueurs (tenue, peau, corpulence, cheveux, barbe), écran de création, profil sur le PC (TP1 ; session personnages joueurs) | Apparence répliquée |
| **Sons** | `Source/HotPoint/Sons/` | Sons des lieux, des joueurs, des PNJ, de la météo, de la mer et de l'interface (TS3) ; sirène, klaxon et ambiance restent à `Vehicles/Sirene/` et `Ville/Ambiance/` (T02i) | Rien : réagit aux événements |
| **Monde** (V1) | `Source/HotPoint/Monde/` | Sauvegarde du monde : stocks, recharges, heure, météo, scellés (TR1) | État du monde à la reprise |
| **VilleNeuve** | `Source/HotPoint/VilleNeuve/` | Ville neuve (TM3) : heure et météo (`HotPointCiel.*`, le serveur garde l'heure et la suite des météos, réglages `Data/VilleNeuve/Meteo.csv`) ; objets qui cassent sous les voitures (`Casse*`, TM3e, le serveur décide, réglages `Data/VilleNeuve/Cassables.csv`) | L'heure et la météo actuelles ; la casse d'un objet |
| **Net** | `Source/HotPoint/Net/` | Matchmaking, rejoindre, serveurs dédiés, équilibre des camps, reconnexion et synchronisation des parties | Créer / rejoindre ; demander un camp |
| **UI** | `Source/HotPoint/UI/` | Viseur, message de la touche E, chaleur à 4 paliers, butin, arme, munitions, santé, compte à rebours de l'arrêté (2 min 30 s) | **Lit** seulement l'état ; personne ne dépend de UI |
| **Profile** | `Source/HotPoint/Profile/` | Personnage, niveaux, déblocages, enregistrement des actes, profil et sauvegarde sur les services de comptes | Niveau et déblocages ; montrer le profil |
| **Voice** | `Source/HotPoint/Voice/` | Radio d'équipe, proximité, muet, signalement | Canaux ; muet ; signaler |

```
                      Data
                       ^
                      Core  <-- événements partagés
   ^       ^      ^       ^        ^       ^        ^       ^      ^       ^       ^
 Player  Heat  Crime  Weapons  Police  Prison  Vehicles   Net   Voice  Profile  Ville
           (et Commissariat, Personnages, Sons, Monde : même règle)
                         \        |       /
                          UI (lecture seule)
```

**Propriétaire de `Core/`** : le responsable de Core conserve la propriété exclusive ; toute autre session demande l'ajout d'un événement ou d'une interface, quel que soit le jalon de production.

Convention : pas d'appel direct entre deux modules du bas (par exemple Police qui appelle Heat) ; ils passent par Core. Exception admise : **Player** utilise l'interface d'interaction, que les autres modules implémentent.

## 4. Systèmes Unreal utilisés (pas recodés)

| Besoin | Système |
| --- | --- |
| Voitures | **Chaos Vehicles** (pneus, moteur, boîte, suspension) conduit façon GTA V + aides discrètes dans le pas physique. Réseau : réplication de Chaos avec **Resimulation** (testée en T02) ; tests réseau automatiques à chaque tâche voiture |
| Grande carte | World Partition + One File Per Actor (réglage par carte) |
| Personnage à pied | `Character` et son déplacement (modèle Third Person), caméra passée à la première personne (T02c) |
| Policiers IA | IA de patrouille, recherche, repérage et poursuite ; C++ ou StateTree selon le besoin, navigation et validation serveur |
| Commandes | Enhanced Input ; clavier et souris en priorité |
| Données | Data Tables importées depuis CSV |
| Éclairage et matériaux | Selon le niveau choisi (voir §1) ; un seul matériau maître stylisé `M_HP_Stylise` et ses instances (`STYLE.md` §10) ; **Substrate Toon Shading** (5.8, expérimental) seulement en comparaison pendant le test de style. MegaLights (prêt pour la production en 5.8) : phares et gyrophares, version 1 |
| Effets de vitesse | Légers, façon GTA V : caméra qui suit, son du moteur, fumée et traces (Niagara, décalques, MetaSound) — **à l'écran seulement**, jamais sur la physique |
| Jeu entre amis | Online Subsystem Steam (identifiant de test 480) |
| Serveur dédié | Cible « Server », Linux, moteur compilé depuis le code source ; architecture utilisée dès le développement multijoueur |
| Comptes et sauvegarde | Nakama (Heroic Labs, Apache 2.0) : comptes, amis, groupes, stockage du profil et progression, matchmaker ; hébergé par nous (Docker + PostgreSQL), coût à faire approuver avant location |
| Voix | Vivox ou EOS Voice, choix à confirmer par la conception réseau ; ne doit pas exiger un deuxième système de comptes |
| Tests | Automation Test Framework ; test de charge à 14 joueurs (T11) |
| Pilotage par IA | Plugin Unreal MCP (expérimental) |

## 5. État technique de référence (10/11/2026)

### Une base par système (créateur, 14/11)

Aucune session ne branche son travail sur une autre base que celle de ce tableau.

| Système | Base | État |
| --- | --- | --- |
| Conduite du joueur | DriftVehicleKit | Validée 20/20, réglages gelés |
| Joueur à pied : déplacement, armes, tir, inventaire | Pack du créateur `RPG_Engine_Ultimate_Multiplayer_Framework` (`D:\Hot Point\Assette\nouve\`) | Un seul système : le principal est dans le pack, on contrôle et on rectifie son code. Le créateur fournit le pack lui-même. À contrôler en premier : la réplication (29 Blueprints répliqués sur 872 dans la copie 5.5, `TASKS/TS16-systemes-complets.md` §13), la visée dans le viseur, le passage en 5.8.4 |
| Carte | Ville neuve fabriquée par programme (`Data/VilleNeuve`, `Tools/ville_neuve`) | 1,5 km², construite |
| Moteur | Unreal Engine 5.9 (5.8.4 jusqu'au 11/12) | Gelé |

**En réserve** (pièces à prendre au besoin, jamais une base) : `FPSMultiplayerTemplate6`, `multiplayer-fps-kit`, Narrative Pro pour le joueur, `AdvancedShooterSystem`, `DataDrivenVehicleSystem` (on lit sa fiche, pas d'essai en réseau).

- **Véhicules** : la base actuelle est DriftVehicleKit (`Vehicles/Voiture/HotPointVoitureDVK.*`, §3). Les anciennes bases de conduite ne font pas partie du jeu livré.

- **À pied** : `AHotPointPersonnage` à la première personne et interface `IHotPointInteractif` (touche E pour les interactions). La montée, la descente et le vol d'une voiture doivent rester raccordés à la voiture actuelle DriftVehicleKit ; les essais correspondants vérifient les deux sens et la réplication.
- **Fondations (T03)** : événements Core, chargeur de CSV commun `FHotPointTableCsv`, tables `Armes`, `Munitions`, `Butin`, `Chaleur`, `ChaleurActes`, `Oubli`.
- **Chaleur (T04)** : chaleur 0 à 100, paliers, zone de recherche, « Se faire oublier », statut recherché ; `AHotPointEtatJoueur` dans Core.

- **Réseau** : banc à 2 joueurs simulés de T02 (`HotPoint.T02.*`), réparé le 18/10 (cause et réparation dans `TASKS/_JOURNAL.md`).
- **Chocs** : le serveur est prévenu de chaque choc d'une voiture (impulsion, vitesse, point, normale), mais aucun code ne l'écoute encore : une voiture ne perd jamais de points de vie (`vie_max` est dans `Vehicules.csv`). C'est le point de départ de T02h.

- `HotPoint.Build.cs` : ChaosVehicles, ChaosVehiclesCore, PhysicsCore, Chaos, SlateCore, AssetTools (éditeur). `Config/DefaultGame.ini` : tables incluses dans la version jouable, règle « GameFeatureData ».
- Cartes : la carte de jeu est la ville neuve (1,5 km², `GAME_DESIGN.md` §2) ; les bancs et cartes d'essai restent séparés du jeu livré.

## 6. Données (CSV)

- Dossier `Data/` à la racine du projet, un CSV par tableau. Le CSV est la **source de vérité** ; la Data Table est réimportée à partir de lui ; les agents ne modifient jamais la Data Table directement.
- `Vehicules.csv` : `vie_max` de chaque voiture (T03) ; la conduite se règle dans `VoitureDVK.csv` et `Plugins/DriftVehicleKit/DVK_CarPresets.csv` ; caméras : `CamerasVoitures.csv`. `Butin.csv`, `Armes.csv`, `Chaleur.csv`, `ChaleurActes.csv`, `Munitions.csv`, `Oubli.csv` (T03) ; `Joueur.csv` (T02c) ; `Sante.csv` (T05a : relevé, réapparition) ; `Police.csv` (T07a : policiers IA, vision, jauge de repérage) ; `Signalements.csv` et `Piste.csv` (T04b : sources, délai et précision par palier dans `Chaleur.csv`, vieillissement, description). La ville vivante (19/10) ajoute un CSV par système, créé par sa tâche : dégâts des voitures (T02h), sirène et ambiance (T02i), surfaces (T02j), circulation et piétons (TM2) ; `vie_max` reste dans `Vehicules.csv`. `Lieux.csv`, `TypesLieux.csv`, `Butin.csv`, `Fouille.csv` (T06a, session fouille). Sessions de système : existants : `Commerces.csv`, `Nourriture.csv`, `Arrestation.csv` (endurance et plaquage, 3 versions), `Data/Interieurs/` ; à créer : `Sac.csv`, `Dispositifs.csv`, `Distributeurs.csv`, `Banque.csv`, `Commissariat.csv`, `Commissariat_Points.csv`, `Signalements.csv`, `Piste.csv` (propriétaires : `TASKS/_ENCHAINEMENT.md` §4). Données de profil et progression : `Objets.csv`, `Niveaux.csv`, `Experience.csv`, intégrées au service de persistance du jeu complet.

## 7. Serveurs de la version 1 (hypothèses)

- Machine **Linux**, processeur **dédié** à fréquence élevée, en **Europe**.
- Pour 14 joueurs, avec leurs policiers IA, les escouades SWAT, les militaires de fin de partie et la circulation : environ 2 à 4 cœurs et 4 à 8 Go de mémoire (estimation ; T11 donnera le vrai chiffre).
- Pendant le développement : location à l'heure, allumée seulement pendant les tests, avec l'accord du créateur.
- **Cycle d'une partie** (décision du 08/11, hypothèses) : 1) le joueur entre en file dans le jeu (Nakama : camp, groupe d'amis) ; 2) quand la partie est prête, Nakama donne à chacun un **ticket de connexion à usage unique** ; 3) le joueur rejoint le serveur dédié, qui **vérifie le ticket auprès de Nakama** et reçoit l'**équipement validé** du joueur (l'inventaire vit dans Nakama, jamais chez le client) ; 4) pendant la partie, le serveur Unreal décide de tout ; 5) à la fin (40 minutes plus 5 de bonus), le serveur envoie les **résultats** (butin extrait, équipement gardé ou perdu, primes, expérience, actes) à Nakama, qui met le profil à jour en une seule transaction ; 6) le processus **redémarre à neuf** (carte remise à zéro).
- **Où tournent les parties** : au début, quelques processus fixes sur la même machine (un par partie), relancés après chaque partie ; le démarrage automatique à la demande vient seulement si la fréquentation l'exige. Pas de serveurs communautaires (le matchmaking les exclut).
- **Fiabilité** (proposition) : relance automatique d'un serveur qui plante, copie quotidienne de la base PostgreSQL, surveillance simple (processus vivants, mémoire, disque).
- **Nakama** (V1) : un petit serveur à part (Docker + PostgreSQL), environ 10 à 40 € par mois (estimation), ou le même serveur que le jeu au début.

## 8. Risques et règles à ne pas oublier

| Risque | Gravité | Parade |
| --- | --- | --- |
| Conduite et ressenti insuffisamment proches de la cible du créateur | Élevée | Une seule base actuelle (DriftVehicleKit) ; critères de `GAME_DESIGN.md` §6 ; une modification à la fois, mesures reproductibles et essai du créateur noté sur 20 ; le banc réseau T02 reste un test de non-régression |


| Voitures en réseau qui saccadent ou ne répondent pas | Élevée | Resimulation de Chaos (validée en T02) ; aides calculées dans le pas physique à partir des seules entrées et de l'état ; tests réseau automatiques à chaque tâche voiture |
| Systèmes écrits sans penser au réseau, découverts en T09 | Élevée | « Le serveur décide » partout (§2) ; Claude Code le vérifie dans chaque fiche |
| Tir à la première personne en réseau | Élevée | Tirs vérifiés par le serveur avec prise en compte du retard ; une seule classe d'arme |
| Circulation civile et civils qui marchent (lancés par le serveur) trop lourds pour 14 joueurs | Élevée | Densité réglée par le nombre de joueurs ; coût mesuré dans TM2 avec 14 joueurs simulés avant de fixer la densité (civils : au plus 60, plus les policiers IA, les SWAT et les militaires ; le déplacement des personnages devient lourd vers 100 selon les forums) ; une voiture civile ne doit jamais gâcher une poursuite |
| Objets qui cassent, heure et météo en réseau (ville neuve) | Moyenne | Le serveur décide ; essais réseau à 2 joueurs simulés (casse) ; heure et météo calculées par chaque machine depuis l'état du serveur ; essai sur 2 vrais PC à faire |
| Voiture « moteur cassé » : panne injuste (sans signal) ou outil de police trop fort | Moyenne | État visible et audible avant la panne ; seuils dans un CSV, réglés d'après l'essai du créateur ; décidé par le serveur |
| Deux sessions qui modifient les mêmes fichiers de véhicules | Moyenne | Contrat partagé documenté avant modification ; `git pull` ; un dossier, un propriétaire ; intégration et essais réseau après chaque changement partagé |
| 14 joueurs par serveur, avec policiers IA, SWAT, militaires et circulation | Moyenne | Réseau léger dès le début ; test de charge T11 ; sinon moins de policiers IA ou de circulation ; plafond de 6 SWAT et d'une douzaine de militaires |
| File d'attente trop vide au lancement (peu de joueurs) | Élevée | Vrais joueurs seulement (créateur, 02/01) ; recherche de ville vers le camp qui manque ; police totale = voleurs + 2 ; arrivée en cours jusqu'à 15:00 ; lancement avec 4 joueurs après 60 s ; groupes d'amis (`GAME_DESIGN.md` §12) |
| Taille du projet (20 voitures, ville neuve, civils) | Élevée | Construire et mesurer par système ; réutiliser les éléments lorsque cela ne réduit pas la qualité ; une session par sujet (`TASKS/_ENCHAINEMENT.md` §4) ; aucune version livrable volontairement amputée (`PRODUCTION.md`) |
| Moteur compilé depuis le code source (long, lourd) | Moyenne | Créer la cible serveur dédiée avec le socle réseau initial ; utiliser la même version du moteur jusqu'à la sortie |
| Sauvegarde des personnages (triche, perte) | Moyenne | Sur le serveur seulement ; copies de sécurité |
| Plugin MCP expérimental | Moyenne | Travailler surtout par fichiers C++ et compilation ; MCP pour inspecter et tester |
| Déconnexion d'un hôte | Évitée par le serveur dédié : l'hébergement des parties ne dépend pas du PC d'un joueur |

**Règles nées de T01 et T02 :**
- Les fichiers `.FBX` peuvent être importés dans `Content/` si cela convient au pipeline. Vérifier les options d'import et les références avant toute suppression ou réimportation.
- **Aucune prise en main automatique** d'une voiture posée.
- World Partition : le sol et les voitures restent « toujours chargés ».
- La règle « GameFeatureData » de `Config/DefaultGame.ini` est nécessaire : sans elle, la fabrication de la version jouable échoue.
- Visibilité réseau des voitures : réglée et mesurée avec la population cible de 14 joueurs et le serveur dédié.

## 9. Références extérieures et licences

Projets et plugins vérifiés le 16/10/2026. **Fab** : tout ce que le créateur a sur Fab peut être lu et utilisé par Claude Code, quelle que soit la mention « IA » de la fiche. Un achat demande l'accord écrit du créateur. Les dépôts se clonent **hors du dépôt du jeu**, dans `D:\Hot Point\References\`. Tout code repris garde son en-tête de licence et est inscrit dans `Docs/Licences/LISTE.md` (nom, adresse, licence, fichiers repris).

| Référence | Licence | Usage chez nous |
| --- | --- | --- |
| **CarX Street** (CarX Technologies) | Jeu commercial, installé sur le PC du créateur (`D:\ingenering\CarX Street (2024)\`) | **Référence de ressenti et de données** (décision du créateur, 21 et 22/10). Deux sources : (1) le dossier brut `Bureau\DriftLab_Donnees_CarX` (analyse en lecture seule du jeu : physique décodée, 126 voitures, police, caméras, sons ; inventaire pour nous dans `Docs/Recherche/CarX-dossier-DriftLab-inventaire.md`) ; (2) son résumé `Bureau\Fable_Conduite_OpenWorld` (131 voitures, réglages traduits pour Chaos, fiche 10). **Usage** : chiffres, courbes et principes repris librement, source notée dans `Docs/Licences/LISTE.md` ; les modèles 3D de voitures de CarX restent des références (les voitures des joueurs viennent du dossier `MODELES_3D` du créateur depuis le 06/11 : fiche `TASKS/TC1-voitures-3d.md`) ; les sons et textures restent des références (réglages lus, fichiers non copiés) sauf décision contraire du créateur. **Limites** : aucune ligne de code transcrite, aucun nom de classe de CarX dans notre code (noms en français) ; le fichier `global-metadata.dat` du jeu (code C# protégé) n'est **pas** lu : la physique est déjà décodée et ce qui reste se règle à l'essai |
| **GTA V** (Rockstar) | Jeu commercial | **Modèle de ressenti** de la conduite : observation du jeu et descriptions publiques du fichier de réglages des voitures (familles de réglages). Inspiration : principes, tests et mesures publiés par la communauté, utilisés comme repères avec la source notée (`AGENTS.md` §7)  |
| **Visual Sandbox** (Fab, Silas Santos, gratuit) | Fab, usage commercial | **Modèle de conduite et de monter / descendre** : réglages Chaos Vehicles, caméra, sensations. Projet **en Blueprint et solo** : on lit et on recopie les **réglages**, la logique est réécrite en C++ côté serveur. Installé par le créateur (compte Epic) dans un projet séparé `D:\Hot Point\References\VisualSandbox` |
| **raceGPS** (LumenHelixLab) | Apache 2.0 (le README dit MIT) : garder le fichier NOTICE | Modèle : réglages Chaos orientés dérapage, minicarte et boussole, trafic, tracé d'itinéraire. UE 5.7, C++ |
| **KinetiForge Vehicle System** (myoozy) | MIT | Modèle : moteur, boîte, son moteur. Simulation réaliste (pas arcade), UE 5.3, réseau faible : **pas de socle** |
| **Lyra** (Epic) | Contenu réservé aux jeux Unreal | Lecture : tirs vérifiés par le serveur (T05) |
| Claude-Code-Game-Studios, BMAD-METHOD | MIT | Idées d'organisation seulement (non installés) |
| **GTAVHandlingInfo** (ikt32, github.com/ikt32/GTAVHandlingInfo) | Non affichée sur la page | **Lecture seule** : lexique JSON des paramètres de réglage de GTA V (sens, unités, drapeaux), utilisé comme référence documentaire ; rien n'est copié dans le jeu |
| Jeux de données de conduite (BeamNG conduite autonome, Matrix Dataset de Forza, GTAVDataCollection, GTAGeo) | À vérifier à l'ouverture | **En réserve** : trajectoires, vidéos et images annotées faites pour entraîner une IA qui conduit ; aucune physique de conduite dedans. À reprendre seulement si une fiche demande une IA de conduite (circulation de TM2, police IA en voiture) |



| Free City (GTA mechanics) | MIT partiel | **Écarté** : Blueprint, UE 5.3, sans réseau, contenus Epic redistribués, nom « GTA » |
| GT-Caliber | MIT / CC BY | **Écarté** : fait avec Godot, pas Unreal |

| Unreal-Open-World-Starter (GameForgeStudio) | Apache 2.0 | **Non retenu** : UE 5.8.1, mais surtout des plans d'architecture, presque rien de construit (2 étoiles) |
| **OVERDRIVE** (offyotto, github.com/offyotto/overdrive) | MIT | **Plus utile** : modèle de kart arcade, hors du cap GTA V |
| **Advanced Shooter System 1.3.0** (Fab) | Fab | Déjà installé dans le moteur (pas activé dans le projet). Tir multijoueur vérifié par le serveur : **à inventorier au début de T05** avant d'écrire notre code |
| **Gunsmith** (Fab, Kraken Party) | Fab | Candidat **payant** pour T05 : tir avec retour en arrière côté serveur (rollback), serveur dédié, première personne. Prix non affiché : **accord du créateur avant tout achat** |
| **City Core - Paris** (Fab, PolySphere Studio) | Fab ; **facture à fournir par le créateur** (il dit l'avoir achetée, 18/10) ; licence Fab pour un jeu vendu à vérifier (`LISTE.md`) | **N'est plus la base de la carte** (décision du créateur, 30/10 : carte du Drive, TM1a et TM1b ; ville neuve à côté, `GAME_DESIGN.md` §2). Le pack fournissait routes, trottoirs, bâtiments procéduraux et feux. Ce n'est pas un plugin : dossier `Content/CityCore_Paris/`, **hors Git** (on travaille directement dedans, sans copie ; ce qui doit être versionné vit dans `Content/Maps/` et `Content/Carte/`). Ses Blueprints fabriquent la carte dans l'éditeur ; la logique du jeu reste la nôtre, en C++ |
| ChiR24/Unreal_mcp, VibeUE, uemcp | MIT | Secours seulement si le MCP d'Epic tombe en panne |
