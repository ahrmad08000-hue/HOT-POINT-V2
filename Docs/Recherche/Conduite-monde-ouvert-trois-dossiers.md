# Trois dossiers d'outils : la conduite est déjà couverte, la ville ne l'est pas

> **Rapport n°3 du QG sur la conduite (19/10/2026).** Le créateur a réuni trois dossiers (BeamNG, GTA V, Forza Horizon 5) pour « une expérience de conduite intégrée à un monde ouvert : circulation, environnement, collisions, pneus, sirènes et ambiance urbaine ». Ce rapport classe chaque élément : **déjà pris en compte**, **à intégrer**, **en réserve** ou **à écarter**, d'après le jeu au 19/10 (`main`, commit `9159635`). Ce sont des faits et des écarts, **pas une méthode** : Claude Code choisit comment (décision du 18/10, 17 h 03). Les dossiers ne sont pas copiés ici, car ils contiennent des plans de travail ; le rapport garde les outils, les liens et les faits utiles.
> Dossiers lus : `Dossier_BeamNG_vers_Unreal_Engine_5.docx`, `Dossier_GTA5_vers_Unreal_Engine_5_Physique_Camera.docx`, `Dossier_Forza_Horizon_5_Gameplay_Camera_Sons_UE5_MAJ_Packs_Audio.docx`.
> **Suite (19/10, 11 h 30) :** le créateur a validé toutes les propositions du §7 et les écarts 1 à 7 du §4 (l'écart 8, jour / nuit et météo : non au prototype), a ajouté la règle primordiale « une voiture trop abîmée devient inutilisable », puis fixé les équipes (15 joueurs au maximum : 5 bandits et 10 policiers, police complétée par des IA). Tout est écrit dans les documents de règles et dans les fiches `T02h`, `T02i`, `T02j` et `TM2` ; ce rapport garde l'analyse du matin.

**Les trois dossiers sont des listes d'outils, de protocoles de mesure et de priorités. Ils ne donnent aucune valeur de réglage (ni masse, ni adhérence, ni champ de vision, ni distance de caméra, ni volume).** Pour la conduite elle-même, le jeu applique déjà leurs principes (§3). Pour les six thèmes du monde ouvert, ils apportent peu : des surfaces, une caméra qui ne traverse pas les murs, des dégâts, des zones acoustiques. **Circulation, sirènes et ambiance de ville n'y sont presque pas, et ne sont pas non plus dans nos documents de jeu** : c'est à nous de les définir (§7). Deux trous du jeu comptent plus que le reste : **la caméra de poursuite traverse les murs**, et **un choc ne retire aucun point de vie** alors que percuter est un outil de la police.

## 1. Ce que contient chaque dossier

| Dossier | Contenu | Valeurs de jeu |
|---|---|---|
| BeamNG → UE5 | 8 sources (outils JBeam, télémétrie AVCP, mod de pneus Kagoni, Chaos Vehicles, Chaos Modular, KinetiForge, un jeu de données de conduite autonome), 7 essais à enregistrer, priorités P0 à P4 | aucune |
| GTA V → UE5 (physique, caméra) | 14 sources (éditeurs de handling, fichiers `.meta`, lecture de la caméra par script, caméras de tournage, jeux d'images, extraction de modèles), 7 blocs de mesure de la caméra, 8 manœuvres, schéma CSV de 29 colonnes, priorités P0 à P3 | aucune |
| Forza Horizon 5 → UE5 (gameplay, caméra, sons, packs audio) | 12 outils (télémétrie, champ de vision, jeu de données), 4 pages sur le son, 5 essais × 3, 8 familles de sons à prévoir, 7 packs audio avec leurs licences, liste de contrôle avant achat | seulement 12,5 lignes/s (un enregistreur) et le contenu des packs |

Les trois dossiers placent la circulation et le monde ouvert **en dernier** (BeamNG P4, GTA V P3, Forza étape 7), après une conduite validée.

## 2. Les six thèmes du créateur

| Thème | Ce que disent les dossiers | Ce que fait le jeu (19/10) | Verdict |
|---|---|---|---|
| **Circulation** | « Trafic » cité dans chaque dossier, toujours en dernier. Aucune donnée (ni densité, ni vitesses, ni règles). Les jeux de données BeamNG et Matrix sont des trajectoires pour entraîner des IA. | Rien. Ni circulation civile ni piétons dans `GAME_DESIGN.md`. Les voitures civiles sont des voitures garées à voler (T02c). La police IA est à pied : « une IA qui conduit en poursuite est trop difficile à faire » (§3). Le pack de la ville contient carrefours et feux (`TM1`, à confirmer par la session carte). | **À définir par nous** (§7) |
| **Environnement** | Table de surfaces (asphalte, mouillé, gravier, herbe) et essai « changement de surface » ; caméra qui ne traverse pas le décor (GTA V, P2) ; météo seulement comme variante d'essai. | Le frottement du sol est lu sous chaque roue (matière physique du sol), mais il n'y a **aucune table de surfaces**, ni son, fumée ou traces selon le sol ; les essais roulent sur une piste plate de 4 km créée par l'essai. **La caméra de poursuite n'a aucune collision** : les deux perches sont à `bDoCollisionTest = false` et `CalcCamera` ne lance aucun rayon. Ni jour/nuit (« plus tard, à décider », `STYLE.md` §5) ni météo. | **À intégrer** : caméra, surfaces. Météo : plus tard |
| **Collisions et dégâts** | Dégâts selon l'énergie, la direction et la zone du choc, rangés en P3 (très coûteux, à faire après la conduite) ; Chaos Modular pour la destruction ; secousse de caméra et son sur le même événement physique. | Le serveur reçoit chaque choc (`OnChoc` : impulsion, vitesse, point, normale) mais **aucun code du jeu ne l'écoute** : une voiture ne perd jamais de points de vie (`vie_max` de 800 à 2 500 dans le CSV). Pourtant percuter est un outil de la police, les collisions peuvent mettre une voiture hors service (`GAME_DESIGN.md` §3, §6) et le prototype annonce des « points de vie » pour les voitures (`PROTOTYPE.md` §3). Aucune ligne du tableau des tâches (`PROTOTYPE.md` §5) ne dit qui l'écrit. Son des chocs et du frottement : fait (T02f). Secousse de caméra : seulement selon la vitesse et la glisse, jamais au choc ni à l'atterrissage. | **À intégrer** : règles de dégâts, secousse. Déformation fine et pièces détachables : écartées (le design ne les demande pas) |
| **Pneus** | Pic puis glisse, glissement combiné, sensibilité à la charge (les trois dossiers) ; température, pression, usure (Kagoni) ; Pacejka ; KinetiForge. | Fait dans le pas physique de Chaos (`HotPointPneus.h`) : force de côté en arc jusqu'au pic puis descente vers la glisse ; un seul budget pour accélérer, freiner et tourner ; charge de chaque roue venue de sa suspension ; roue bloquée ou qui patine ; appui aérodynamique. Pas de température ni d'usure (GTA V n'en a pas). Crevaison par la herse (−40 % de vitesse, −30 % de tenue, version 1) : pas encore codée. | **Déjà pris en compte** |
| **Sirènes** | Rien (seul un klaxon dans un pack gratuit). | Rien, ni code ni design. `STYLE.md` (§8) range « moteur et sirène de police » dans la liste « Pas encore cherchés ». Gyrophares prévus en version 1 avec MegaLights (`ARCHITECTURE.md`). Le son des voitures est de la synthèse maison (T02f). | **Besoin nouveau** |
| **Ambiance urbaine** | Une ligne dans un tableau (Forza, familles de sons) : vent, passage sous un pont ou un tunnel, réverbération, proximité de murs, zones acoustiques, occlusion. Rien sur la foule, la circulation lointaine, les commerces. | Le son est calculé voiture par voiture (distance, filtre passe-bas). Ni réverbération, ni zones acoustiques, ni occlusion, ni effet Doppler (rien trouvé dans le code), ni fond sonore de ville. Le design veut une ville inspirée des cités françaises : scooters, snack, city stade, musique (`GAME_DESIGN.md` §2). | **À intégrer avec la carte** (`TM1`) |

## 3. Ce que le jeu fait déjà (principes des dossiers, avec preuve)

| Principe des dossiers | Où il est dans le jeu |
|---|---|
| Mesurer puis régler, ne pas cloner un moteur (BeamNG, GTA V) | Télémétrie `HOTPOINT_TELEMETRIE=1` à 60 lignes/s (l'enregistreur Forza cité : 12,5/s) ; `Tools/analyser_labo.py` ; 14 essais `HotPoint.T02e.Conduite.*` et `Labo`, aux cadences 30, 60 et 144 images/s |
| Une seule voiture d'abord, les autres ensuite (les trois) | T02e et T02f, puis T02g après l'ARRÊT 1A |
| Un seul système de base, pas deux mélangés (BeamNG) | Chaos gardé ; nos pneus sont calculés dans son pas physique |
| Essais répétables : accélération, freinage, cercle, dérapage, bosse, collision | `Mesures`, `Poids`, `VirageRapide`, `Glisse`, `GlisseRapide`, `FreinMain`, `Rattrapage`, `Chocs` (mur frotté, trottoir pris de biais). **Manquent** : le changement de surface et la bosse mesurée |
| Changer une variable à la fois, comparer des versions (Forza, GTA V) | Laboratoire de versions (F7 conduite, F8 caméra, `Data/VersionsConduite.csv`) |
| Transfert de masse, roulis et tangage | Charge par roue ; essai `Poids` (roulis visé : 1,2 à 2°/g) |
| Caméra : champ de vision selon la vitesse, distance, décalage, inclinaison, retard de rotation, secousse | `Data/CameraConduite.csv` (6 couches dont 5 actives) et colonnes `champ_vision_*`, `distance_camera_*`, `tremblement_*` de `Vehicules.csv` (sportive de référence : 90° à l'arrêt, 104° à 150 km/h, jusqu'à 110°) |
| Champ de vision horizontal ≠ vertical | Noté dans la fiche T02e (caméra 2 : 44° en vertical à l'arrêt) |
| Caméra séparée de la physique | Commentaire de `HotPointCameraCouches.h` : « À l'écran seulement : la physique de la voiture n'est jamais touchée » |
| Son piloté par régime, charge, glissement, vitesse, suspension, chocs ; indépendant des images/s | T02f : synthèse en C++ calculée à l'échantillon, banc `HotPoint.T02f.Son.*` |
| Provenance de chaque son (licence + fichier de provenance) | `Docs/Licences/LISTE.md`, `AGENTS.md` §7 |
| Aides de conduite réglables ; redémarrage rapide | Règles de la fiche T02e (0 = aucune aide) ; touche Retour arrière (remise sur roues) |

## 4. Ce qui manque dans le jeu (vérifié dans le code et les documents)

Classé par intérêt pour la ville. « Touche à la conduite » = demande de modifier les fichiers de la session conduite (`Source/HotPoint/Vehicles/`), en cours de réglage.

| # | Écart | Dépend de | Touche à la conduite ? |
|---|---|---|---|
| 1 | Caméra de poursuite sans collision : dans les ruelles, la vue traverse les murs | rien | oui (pion de la voiture) ; la physique n'est pas touchée |
| 2 | Règles de dégâts de collision (points de vie, fumée, vitres, hors service, réparation) ; `OnChoc` est prêt | rien | non (écoute un événement existant) |
| 3 | Sirène et klaxon | choix de la ressource (synthèse maison, Sonniss, pack) | non (nouveaux fichiers) ; l'état « sirène allumée » doit se répliquer |
| 4 | Table de surfaces : frottement, son, fumée, traces (trottoir, pavés, herbe, flaque) | matières physiques sur les routes de la carte (`TM1`) | oui (lit le frottement du sol) |
| 5 | Ambiance de ville, zones acoustiques (pont, tunnel, ruelle), Doppler, occlusion | la carte (`TM1`) | non |
| 6 | Secousse de caméra aux chocs et aux atterrissages | rien | oui (caméra) |
| 7 | Circulation civile, piétons | décision du créateur (§7) | à voir : voitures pilotées par l'ordinateur sur le réseau |
| 8 | Jour / nuit, météo, route mouillée | décision, après TS2 ; le pack a une carte de nuit | oui (frottement mouillé) |

## 5. Outils : en réserve ou à écarter

| Outil (dossier) | Ce que c'est | Verdict | Pourquoi |
|---|---|---|---|
| JBeam-Utils, JBeam Forge (BeamNG) | Lisent et créent les fichiers de voitures de BeamNG | Écarter | BeamNG n'est pas la référence (GTA V seul). Une voiture BeamNG est une structure déformable, pas un corps rigide : le dossier dit lui-même que rien ne se convertit un pour un |
| AVCP (BeamNG) | Enregistreur de télémétrie pour BeamNG | Écarter | Notre télémétrie existe déjà |
| Kagoni Tyre Simulation (BeamNG) | Mod de pneus pour BeamNG : adhérence au-delà du pic, température, pression, usure | Écarter | Température, pression et usure n'existent pas dans GTA V ; le pic puis la glisse sont déjà dans nos pneus |
| Chaos Modular Vehicles | Autre système de voiture d'Epic, en pièces, avec destruction | Écarter | Changerait la base au milieu du chantier ; le ticket UE-252144 (voitures modulaires qui se désynchronisent en réseau, 5.5.3, non résolu au 18/10) déconseille ce système en multijoueur ; la déformation n'est pas au design |
| KinetiForge | Modèle de voiture open source pour Unreal | En réserve | `ARCHITECTURE.md` §9 : « réaliste (pas arcade), UE 5.3, réseau faible : pas de socle ». Le dossier cite une discussion de 2026 : sa fiche a pu changer, à revérifier seulement si Chaos échoue (fiche T02e, « Liberté de Claude Code ») |
| Jeu de données BeamNG (conduite autonome), Matrix Dataset (Forza), GTAVDataCollection, GTAGeo | Trajectoires, vidéos et images annotées | En réserve | Faits pour entraîner des IA, ce qui est autorisé (`AGENTS.md` §7). Aucune physique de conduite dedans : utiles seulement si une fiche demande une IA qui conduit (circulation de TM2) |
| [GTAVHandlingInfo](https://github.com/ikt32/GTAVHandlingInfo) (ikt32) | Lexique JSON des paramètres de handling : sens, unités, drapeaux | **À garder en ressource** | Lecture seule, sans lancer le jeu ; aide à décoder les fiches de réglages des rapports 1 et 2. Cité dans `ARCHITECTURE.md` §9 depuis le 19/10 |
| Wiki [handling.meta](https://gta.fandom.com/wiki/Handling.meta_in_GTA_V), [vehicles.meta](https://gta.fandom.com/wiki/Vehicles.meta/GTAV), guide VehicleLayouts | Description des fichiers de réglage, du lien voiture → caméra, des sièges | Déjà couvert / en réserve | handling.meta : déjà exploité (rapport 2, par le wiki GTAMods et les fiches GTACars.net). vehicles.meta : donne le nom de la caméra de chaque voiture (classes de caméra), utile pour T02g si on veut une caméra par famille ; sièges et entrées : animations (TV1) |
| GTAVHandlingEditor, HandlingModifier | Éditeurs qui changent le handling dans le jeu lancé | Plan B | Demandent GTA V installé et un chargeur de scripts ; le jeu n'est pas installé (décision du 18/10) |
| ScriptHookVDotNet (`GameplayCamera`), CamCreator, natives CAM | Lisent la position, l'angle et le champ de vision de la caméra du jeu | Plan B | Idem. **Seule voie repérée pour mesurer la vraie caméra de poursuite de GTA V** : le rapport n°2 n'a trouvé aucune mesure publiée |
| Simple Camera, EscoEditor | Caméras libres pour tourner des films | Écarter | Le dossier dit lui-même qu'elles ne montrent pas la caméra de conduite |
| CodeWalker, Sollumz | Extraient modèles et collisions du jeu | Écarter | nos dimensions viennent de T02g |
| FH5 Telemetry, forza-telemetry (Rust), Forza Data Tools, ForzaGUI, Telemetry Listener, format Horizon_FSD, Austin Baccus | Récepteurs de la télémétrie que Forza Horizon 5 envoie (fichiers CSV) | En réserve | Il faudrait posséder FH5 et enregistrer ; la référence est GTA V ; Forza Horizon 4 est déjà analysé (fiche T02e) ; 12,5 lignes/s contre 60 chez nous |
| FOV Menu, FOV Unlocker, Immersive Camera (mods FH5) | Changent le champ de vision ou la caméra de FH5 | Écarter | Nous réglons nous-mêmes le champ de vision (caméras 1 à 3 du laboratoire) |
| Forza Mods (catalogue), FM Loader, mod Huracán | Remplacent les sons de FH5 | Écarter | Rien de Forza dans notre jeu |
| [Article Forza « Road to Mexico »](https://forza.net/news/forza-horizon-5-road-to-mexico-july-update) (mise à jour de juillet) | Explique comment FH5 enregistre ses moteurs (prises séparées, réponse d'habitacle) | Lu | Notre son est de la synthèse ; la vue en voiture est à la 3e personne (`GAME_DESIGN.md` §3), donc pas d'acoustique d'habitacle à prévoir |

## 6. Packs audio du dossier Forza

Aucun n'est un son de Forza. Le besoin n'est pas le moteur (le créateur l'a jugé bon : son 15/20 au 1er essai, puis « hormis le bruit du moteur et du dérapage » au 3e) mais **klaxon, sirène, ambiance, pneus éclatés**. Prix non indiqués dans le dossier. Tout achat demande un « oui » écrit du créateur.

| Pack | Contenu annoncé | Verdict |
|---|---|---|
| [Free Vehicle Sounds](https://moneywithjjcom.itch.io/free-vehicles-sounds) (gratuit) | 8 effets : clé de contact, porte, crissement, **klaxon**, moteur qui peine, coup de gaz, ambiances ; usage commercial sans attribution | À essayer : nous n'avons ni klaxon ni portière |
| [Vehicle SFX Free](https://heyheythere.itch.io/vehicle-sfx-free) (CC BY 4.0) | 30 sons : passages, glissades, **pneus éclatés**, collisions, portes ; attribution obligatoire | À essayer : « pneus éclatés » sert à la herse ; l'attribution va dans `LISTE.md` |
| Magic Sound Effects Vol. 1 et Vol. 2 (payants) | 294 et 400 effets, 70 et 80 boucles moteur | Plan B pour le moteur, seulement si la note du son reste sous 17/20 ; écouter les aperçus d'abord |
| Realistic Car Audio Pack (payant) | 40 WAV : 18 boucles moteur, collisions, crissements | Plan B, idem |
| CSAF Pit Lane | 110 effets, 5 moteurs de course, pneus, collisions, ambiance de course ; sons synthétisés | À écouter (démo disponible) ; peu utile pour une ville |
| Nash Audio Procedural | Bibliothèque C++ de sons de moteur | Écarter : nous avons déjà notre synthèse |

**Aucun pack du dossier ne contient de sirène ni d'ambiance de ville.** Piste déjà dans nos documents : Sonniss GDC 2026 (7,5 Go, `STYLE.md` : « contenu à vérifier ») et Kenney Impact Sounds (130 chocs). À regarder avant tout achat.

## 7. Ce que nos documents ne décidaient pas : décisions du créateur (19/10)

**Le créateur a validé toutes ces propositions le 19/10** et a ajouté une règle à la ligne « Dégâts de collision ». « Les joueurs aimeront ? » s'appuie sur des jeux existants.

| Question | Proposition | Les joueurs aimeront ? | Risque |
|---|---|---|---|
| **Circulation civile** | Oui, légère : voitures lancées par le serveur près des joueurs, densité réglée selon le nombre de joueurs | Oui : GTA Online et NFS Heat en ont, une poursuite sans circulation paraît vide | Coût sur un serveur à 15 joueurs (voitures pilotées par l'ordinateur) ; une voiture civile qui bloque une fuite gâcherait la poursuite ; le design juge déjà l'IA qui conduit « trop difficile » pour la police |
| **Piétons** | Après la circulation ; très peu, qui s'écartent, non blessables | Oui, ils font vivre la rue (GTA) | Pas de gore (`STYLE.md`) : éviter de pouvoir les renverser |
| **Sirènes** | Sirène que le policier allume et éteint, entendue de loin ; elle prévient les bandits. Distance d'écoute et lien avec la chaleur à régler | Oui : c'est le signal « la police arrive » de GTA V et de Hot Pursuit ; pouvoir l'éteindre crée un vrai choix (approche discrète ou intimidation) | Aucune ressource de sirène trouvée ; l'état « allumée » se réplique à tous |
| **Dégâts de collision** | **Règle primordiale du créateur (19/10) : une voiture trop abîmée devient inutilisable, comme avec un « moteur cassé », dès le prototype.** Points de vie selon l'énergie du choc et les balles, fumée, vitres cassées et son pour montrer l'état, hors service à 0 ; voiture de police réparée au commissariat en 30 s (version 1, `GAME_DESIGN.md` §6), réparation des voitures de bandits à décider (en attendant, l'épave disparaît après 3 minutes et la voiture revient intacte à son point de départ). **Aucun effet sur la conduite avant T10**, pour ne pas fausser le réglage | Oui si l'état se voit (GTA V, Hot Pursuit) ; non si la voiture devient injouable sans signal | Percuter devient un vrai outil de police : à équilibrer avec le bélier blindé de la police (POLICE_RHINO, `T02g`) |
| **Ambiance de ville** | Oui : fond de ville, scooters, musique, voix lointaines, réverbération sous un pont ou dans une ruelle | Oui : c'est la « cité vivante » de `STYLE.md` ; une ville muette sonne comme une carte de test | Dépend de la carte ; ressources à trouver (Sonniss) |
| **Jour / nuit, météo** | Non au prototype : un seul moment (heure dorée de `STYLE.md`) | Oui plus tard (pluie et nuit de NFS Heat) | Chaque météo ajoute un frottement à régler pour 10 voitures |

**Où chaque décision est écrite** : circulation et piétons → `TM2` ; sirène, klaxon et ambiance → `T02i` ; dégâts → `T02h` ; caméra qui ne traverse pas les murs, surfaces et secousse aux chocs (écarts 1, 4 et 6 du §4, validés aussi) → `T02j` ; jour / nuit et météo → `GAME_DESIGN.md` §2 et §16. Règles : `GAME_DESIGN.md` §6 ; ordre et arrêts : `TASKS/_ENCHAINEMENT.md` §2 et §6.

## 8. Risques

- **Trop de choses avant la validation.** La conduite n'est pas validée (4 essais, un tour du laboratoire, le 2e attend le créateur), et T02d a échoué avec trop d'aides. Décision d'ordre (19/10) : ce qui touche aux fichiers de conduite (T02j : écarts 1, 4, 6) attend l'ARRÊT 1B ; ce qui est dans de nouveaux fichiers (T02h, T02i, TM2 : écarts 2, 3, 5, 7) avance sans attendre, de préférence chez Ibrahim, et leur point d'accroche dans la voiture attend l'ARRÊT 1A. **Le prototype gagne 4 tâches** : à surveiller au calendrier ; si le temps manque, la règle des dégâts reste (primordiale), le reste peut passer après T10.
- **Changer de base de voiture** (KinetiForge, Chaos Modular) obligerait à refaire la prédiction réseau, qui a déjà demandé une réparation (journal, 18/10). Pas sans échec prouvé de Chaos.
- **Circulation et réseau** : aucun chiffre sur le coût de voitures pilotées par l'ordinateur à 15 joueurs ; à mesurer avant de décider une densité.
- **Outils GTA V** : tous demandent le jeu installé ; la mesure de la caméra est le seul vrai gain, donc un argument de plus pour l'installer si la note reste sous 17/20.
- **Sons payants** : écouter avant, « oui » écrit du créateur avant tout achat ; les sons CC BY demandent une attribution notée dans `Docs/Licences/LISTE.md`.

## Sources

- Les trois dossiers du créateur (19/10/2026), liens repris tels quels depuis les dossiers.
- Jeu au 19/10 : `GAME_DESIGN.md` (§2, §3, §6, §13), `PROTOTYPE.md` (§5), `STYLE.md` (§8), `ARCHITECTURE.md` (§1, §9), `TASKS/T02e`, `T02f`, `T02g`, `TM1`, `_JOURNAL.md`, `Data/*.csv`, `Source/HotPoint/Vehicles/` (`HotPointVehiclePawn.cpp`, `HotPointVehicleMovement.cpp`, `Conduite/HotPointPneus.h`, `HotPointSonVoiture.cpp`, `HotPointTelemetrie.h`).
- Rapports du QG : `Conduite-GTA5-sources-publiques.md` (ticket UE-252144), `Conduite-GTA5-mesures-communaute.md`.
- Décisions du créateur du 19/10/2026 (message de 11 h 30) ; fiches `TASKS/T02h-degats-voitures.md`, `T02i-sirene-klaxon-ambiance.md`, `T02j-voiture-dans-la-rue.md`, `TM2-circulation-pietons.md`.
