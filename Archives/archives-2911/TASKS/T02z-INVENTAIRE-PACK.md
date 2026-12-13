# T02z — Inventaire complet de `D:\ingenering\PACK_CONDUITE` (30/10)

> **Mise à jour** : les ressources du pack peuvent être examinées et utilisées .

> Écrit par Claude Code à la demande du créateur (« une analyse complète des noms des dossiers et des ressources, afin de prendre absolument toutes les ressources »). Lecture seule du dossier. Arbre complet (549 dossiers, nombre de fichiers, taille, types) : `Saved/Claude/T02z/V2/inventaire_arbre_PACK_CONDUITE.txt`.
> Total : 59 977 fichiers, 11,4 Go (37 038 `.uasset`, 9 476 `.json`, 7 712 `.wav`, 1 961 `.txt`, 1 550 `.py`).

## Comment lire ce tableau

- **D'où ça vient** : « le créateur » = écrit pour lui (code des plugins, scripts, analyses, réglages calculés) ; « l'autre jeu » = tiré des fichiers du jeu d'origine (appelé « reference » ou « le projet » dans le dossier ; les documents du dossier disent que ces fichiers ont été décodés de son paquet de données `.dat` et de ses banques de sons FMOD).
- **Pris** : repris dans POINT CHAUD pour la conduite V2. Examinable et utilisable sous réserve des garde-fous généraux d'AGENTS.md §7 : fichiers du jeu d'origine (3D, sons, textures, cartes, Blueprints) ; la règle du jeu dit « aucun son ni fichier d'un autre jeu » (`GAME_DESIGN.md` §6) et je ne les copie pas. **Hors conduite** : utile plus tard pour une autre tâche, ou pas pour ce jeu.

## Dossier par dossier

| Dossier | Ce qu'il contient | D'où ça vient | Pour POINT CHAUD |
| --- | --- | --- | --- |
| `DriftVehicleKit_Host\Plugins\DriftVehicleKit\` (copie identique dans `PluginPackage\Projet\DVKGame_Host\Plugins\`) | **Le système de conduite** : plugin C++ (4 355 lignes) : moteur, boîte, embrayage, différentiels, freins, ABS, antipatinage, pneus « Toge », direction et son aide, suspension, air ; réglages `DVK_CarPresets.csv` (85 voitures), `DVK_CarGeometry.csv`, `DVK_TuningParts.csv` (2 077 pièces), `DVK_AIPersonalities.csv` | code : le créateur (d'après l'analyse de l'autre jeu) ; chiffres : l'autre jeu | **Pris tel quel (30/10 au soir, audit du QG)** : le plugin et ses 4 tableaux, copiés dans `Plugins/DriftVehicleKit` (sans `Binaries`, `Intermediate` ni sauvegardes `.before_*`) ; changements dans la fiche T02z. Ses tableaux sont les plus récents et les seuls complets du dossier (vérifié contre `CARS\`). Avant l'audit : seulement ses formules, reprises dans `HotPointConduiteV2` (plus utilisé par la voiture) |
| `docs\` (6 documents) | Le solveur (`VPP_SOLVEUR.md`), l'aide à la direction, les pneus « Toge », masse et inertie, IA, courses et économie | le créateur (analyses) | **Pris** : règles de la boîte, frein moteur, ABS, aide à la direction, pneus. `IA_CONDUITE.md`, `LOGIQUE_COURSES_ECONOMIE.md` : hors conduite |
| `DrivingData\` (`analyses\`, `modele_physique\`, `donnees_reference\`, `terrain_et_routes\`, `camera_et_sensations\`, `travaux\`) | Touches, ressenti, drift, physique (0-100), écarts du plugin ; tables du jeu (grip, drift, entrées, retour de force) ; grip des sols ; IA | le créateur (analyses) ; tables : l'autre jeu | **Pris** : touches au clavier (filtre 16/s, volant 12/s), mode Arcade, grip de largeur, frein à main par roue, barres × 0,5 × 0,665, ressort avec précharge, poussée en l'air. Grip des sols : `L_Ville` n'a pas de matière de sol (grip 1 partout) |
| `CARS\` (179 fichiers, 154 courbes) | Physique de 72 voitures, géométrie, masses et inertie, toutes les courbes (couple, pneus, caméra, grip Arcade, contrôle en l'air) | l'autre jeu (chiffres), calculs du créateur | **Pris** : courbes `GripVsDriftAngle`, `GripVsBraking`, `AirControl`, couple de la T40 ; masse et inertie (via `DVK_CarGeometry.csv`) |
| `vehicle_data\` (8 530 JSON) | Les fichiers de réglages du jeu décodés (voitures, roues, moteurs, pièces, modes de jeu, interface, ciel, carte) | l'autre jeu | **Pris** : seulement des chiffres de la T40 (courses, largeurs, précharges, rapport arrière, courbe de couple avec ses tangentes) |
| `GAMEPLAY_A\` | Réglages Drift / Grip, min / max des réglages, pièces de tuning, IA, équilibre | l'autre jeu (chiffres) | Hors conduite pour l'instant (préréglages Drift / Grip et pièces « stage » : possibles plus tard, ils changent la voiture) |
| `GAMEPLAY_B\` (40 tables `TG*`) | Concessionnaire, peintures, épreuves (drift, drag, grip), livraisons, HUD, retour de force | l'autre jeu | Hors conduite |
| `CAMERA_ET_SENSATIONS\`, `PRESENTATION\` | Caméras par voiture (distance, hauteur, champ 90°, secousses) | l'autre jeu (chiffres) ; analyse du créateur | **Pas pris** : la règle garde la caméra 20/20 sans y toucher (`GAME_DESIGN.md` §6). Peut être repris si le créateur le décide (ce sont des chiffres et du code) |
| `INTERFACE\`, `UE_SYSTEMS\` | Notes sur la voiture 3D et le HUD ; liste des classes du jeu, paramètres, noms de VehiclePhysicsPro | le créateur (analyses de l'autre jeu) | Lu (repères) |
| `DVKPresentation_Host\Plugins\DVKPresentation\` (2 546 lignes) | Code : caméra (`DVKCameraRig`), voiture 3D (`DVKCarVisual`), son (`DVKVehicleAudio` : mélange de boucles selon le régime), HUD (`DVKHud`), retour de force, girophares de police | le créateur | Hors conduite V2 : caméra (règle 20/20), son (pas de sons à lui donner), HUD et police : possibles plus tard |
| `DVKGame_Host\` et `DVKPresentation_Host\` `Content\` (12 460 + 12 138 `.uasset`, 3 Go chacun) : `Cars` (79 voitures), `Vehicles`, `Audio` (4 126 sons), `Maps` (10 circuits), `World` (38 matières de sol), `Environment`, `AM_UE4_vol4`, `AutomotiveMaterials`, `Brushify`, `PhotoR_Backgrounds`, `Procedural_Ecosystem_Toge`, `ResidentalGarage_Toge`, `fan_spawner` | Voitures en 3D, sons, cartes, matières, décors, prêts pour Unreal 5.8 | l'autre jeu (imports de `JDM_analysis\MODELES_3D\*.glb`, `SONS\*.wav`, `MONDE\*.glb`) ; `DVK\CarCatalog` : le créateur | Examinable et utilisable sous réserve des garde-fous généraux d'AGENTS.md §7. `Source\` (pion et mode de démonstration) : la forme de la boîte de la voiture est reprise (empattement + 160 cm, voie + 10 cm, centre à 55 cm du sol) |
| `VOITURES\` (`fiches\` 79, `conduite\`, `parts\`, `police\`, `sons_apercu\`, `scripts\`) | Fiches des voitures, analyses de conduite, pièces, la Crown de police (`.glb`), aperçus sonores | analyses : le créateur ; `.glb`, `.wav` : l'autre jeu | Analyses, modèles 3D et sons : examinables et utilisables sous réserve des garde-fous généraux d'AGENTS.md §7 |
| `PEINTURES\` | 512 peintures, 3 S15 repeintes (`.glb`), rendus | l'autre jeu | Examinable et utilisable sous réserve des garde-fous généraux d'AGENTS.md §7 |
| `SONS\` (7 584 WAV, 143 banques : moteurs en boucles par régime, chocs, roulement, glisse, nitro, retours de flamme, police) | Tous les sons des voitures | l'autre jeu (banques FMOD) | Examinable et utilisable sous réserve des garde-fous généraux d'AGENTS.md §7 : demandé dans `T02z-MANQUANT.md` |
| `FMOD\` | Liste des 1 164 événements sonores du jeu et leurs paramètres | l'autre jeu | Examinable ; sons et paramètres utilisables s'ils sont nécessaires et conformes aux garde-fous généraux d'AGENTS.md §7 |
| `BLUEPRINTS\` (1 207 textes) | Les Blueprints du jeu remis en texte (voitures, interface, modes de jeu, personnages) | l'autre jeu | Pas pris |
| `PluginPackage\` (`Documentation\`, `Donnees\`, `Outils\`, `Projet\`, `Hotes\`, `BACKLOG`, `ERRATA`, `GUIDE`) | Le paquet complet du créateur : copies des dossiers ci-dessus, résultats d'essais, 211 tâches, errata | le créateur ; contenus : l'autre jeu | Lu (`GUIDE.md`, `ERRATA.md`, résultats d'essais) |
| `outils\`, `scratch_courses\`, `scratch_ia\` | Scripts de décodage, d'export 3D et de rendu ; code décompilé du jeu (`.c`) | le créateur ; `.c` : l'autre jeu | Pas pris (code décompilé : non lu) |

## Ce qui n'est pas dans le dossier

- **Fumée** (dérapage, pneus) : aucun effet ni code de fumée (le dossier le dit lui-même : `DRIFT.md`, « l'absence de code de fumée dans les trois sources »). Les fichiers « Smoke » de `vehicle_data\` sont des feux arrière teintés.
- **Une voiture en 3D ou des sons qui ne viennent pas de l'autre jeu** : aucun (vérifié par deux recherches). Demandés dans `TASKS/T02z-MANQUANT.md`.

## Ce que le dossier peut encore donner, sans fichier de l'autre jeu (au choix du créateur)

| Ressource | Ce que ça ajoute | Pourquoi pas tout de suite |
| --- | --- | --- |
| Caméra du dossier (`DVKCameraRig` + `cameras_par_voiture.csv`) | bras qui s'allonge avec la vitesse (0 à 75 cm), lacet et secousses du jeu | la règle garde la caméra 20/20 (« on n'y touche pas ») |
| Pièces « stage » de la T40 (`DVK_TuningParts.csv`) | voiture encore plus puissante | le brief demande une voiture ; le réglage suit la note du créateur |
| Préréglages Drift / Grip (`setup_presets.csv`) | différentiel bloqué et carrossage pour glisser plus | idem |
| HUD (`DVKHud`) : régime, rapport | voir le régime et le rapport à l'écran pendant la conduite | affichage de télémétrie, distinct d'un panneau de réglage ou de diagnostic |
| Son (`DVKVehicleAudio`) | le mélange des boucles selon le régime | il faut des sons qui ne viennent pas de l'autre jeu (`T02z-MANQUANT.md`) |
| Girophares (`DVKEmergencyLights`, `DVKPoliceFlash`) | lumières de police | tâche police (T02i) |

## Le second dossier : `D:\ingenering\PACK_MAP` (30/10 au soir, demande du créateur « utilise les 2 dossiers »)

Lu par un sous-agent, en lecture seule (rien d'ouvert parmi le code décompilé, les `.dat` ou les modèles 3D). 43,2 Go, 71 711 fichiers. Documents de tête : `MapData\LISEZMOI_MAP.md`, `STATUT_MAP.md`, `INDEX_MAP.md` (28/10).

| Partie | Ce que c'est | Pour POINT CHAUD |
| --- | --- | --- |
| `MapData\01_PROJET_UNREAL\World` (et sa copie `World\`) | Un projet Unreal **5.8** sans code : 13 circuits et routes de montagne (TogeLand, Ebisu, Tsukuba, RaceTrackComplex…), 6,5 Go, paquets non cuits (ils s'ouvrent dans l'éditeur) | La carte n'est pas prise (audit §4 : la carte du jeu est la ville française) |
| `RaceTrackComplex` (24 fichiers ; **identique** dans `PACK_CONDUITE\DVKGame_Host\Content\Maps\`) | Un circuit : 338 paquets et 150 Mo avec ce dont il dépend, collisions refaites le 28/10 (les documents qui parlent de « 3 éléments d'essai » sont périmés), 6 départs (le n° 2 conseillé : ligne droite de 150 m) | **Copié sur ce PC, hors Git, comme piste d'essai locale** (accord du créateur, 30/10 au soir ; `Tools\Essayer_piste.bat`) : sans passer par l'éditeur, le code pose la voiture, un soleil et retourne l'affichage des maillages importés à l'envers. Détail : fiche T02z, « Piste d'essai locale » |
| `MapData\05_COLLISIONS_ET_SURFACES\materiaux_physiques\b_physmat_table.json` | L'adhérence par matière de sol (Tarmac 1,0, Grass 0,925, Gravel 0,93, Dirt 0,85…) | Les **mêmes valeurs** que le plugin (vérifié) : rien à reprendre |
| `MAPS\`, `MONDE\`, `TEXTURES\`, `MODELES_3D\` (79 voitures `.glb`) | Données converties de la carte, décors, textures, voitures | Pas pris (audit §4) ; modèles 3D seulement listés |
| `data\`, `work_project\`, `solver\`… | Analyse du jeu d'origine | Non ouverts |
