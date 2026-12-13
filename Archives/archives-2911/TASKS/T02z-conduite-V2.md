# T02z — Conduite V2 (source unique : `D:\ingenering\PACK_CONDUITE`)

| Champ | Valeur |
| --- | --- |
| Statut | **à essayer par le créateur : essai 2 (30/10, nuit), avec les fonctions du pack ajoutées le 31/10 (nitro, score de dérive, tableau de bord, son calculé)**, arrêt non bloquant |
| Agent | Claude Code d'Ahrmad, session conduite (fiche écrite par Claude Code, `_ENCHAINEMENT.md` §2 et §3) |
| Modèle | Opus 5.5, une session ; sous-agents en lecture seule (inventaire ; puis, le 30/10 au soir, `PACK_MAP`, choix des tableaux, relecture du code) |
| Réseau | le serveur calcule seul la voiture : le conducteur envoie ses touches au serveur 30 fois par seconde, les autres voient le mouvement répliqué. **Banc réseau `HotPoint.T02z.Reseau` lancé et vert** (l'audit du QG du 30/10 demande de vérifier le réseau avant tout réglage fin). |
| Branche | `agent/claude/T02z-base-blanche` (`main` du 30/10 fusionnée, audit du QG compris) |
| Dépend de | rien |
| Budget prévu | une session (taille M) ; deuxième session le 30/10 au soir (audit du QG) |

## Objectif

Le créateur conduit dans `L_Ville` une voiture dont la conduite vient **uniquement** du dossier `D:\ingenering\PACK_CONDUITE` : très rapide, qui tourne très vite, rendu dynamique, clavier, caméra 20/20 inchangée. Il donne une note sur 20 et une phrase.

## Règles qui s'appliquent

- `GAME_DESIGN.md` et `PRODUCTION.md` : les ressources fournies et autres ressources autorisées peuvent être examinées et utilisées sous réserve des garde-fous généraux d'`AGENTS.md` §7 ; les modèles de véhicules peuvent partager une base technique ou avoir des comportements distincts ; caméra, clavier, souris et manette sont autorisés. Les panneaux de réglage et outils de diagnostic sont réservés au développement et aux bancs d'essai, jamais au jeu livré ; le serveur décide selon l'architecture.
- **Audit du QG du 30/10 au soir** (`Docs/Recherche/Audit-ingenering-pack-conduite.md`, plus récent que la première version de cette fiche, qui est donc mise d'accord avec lui) : **base = le plugin `DriftVehicleKit` du pack**, avec `DVKGame_Host` comme modèle de montage ; ses données comme réglages de départ ; ne pas exécuter le backlog de 211 tâches ; copie propre du plugin dans `Plugins/` ; recompilé en 5.8 ; le réseau est le vrai travail (banc réseau avant tout réglage fin) ; caméra du plugin pas prise ; voitures 3D de marques réelles, sons FMOD, carte et textures pas pris (§13 et §6) ; `RaceTrackComplex` peut servir de piste d'essai locale.
- Messages du créateur : « construis la conduite dans L_Ville à partir de lui, uniquement lui. C'est toi qui décides comment » ; « la voiture glisse trop » (essai 1, 13/20) ; le 30/10 au soir : « Base : le plugin DriftVehicleKit du pack. Fais-le rouler dans L_Ville, en 5.8, serveur décide », puis « déploie des sous-agents, fais du travail de qualité, utilise les 2 dossiers de `D:\ingenering` ».
- **Consigne du créateur du 31/10** (plus récente que l'audit ; elle remplace les autres consignes pour ce travail) : « à partir de maintenant tu ne prends plus aucune autre consigne que celle-ci ; dans le dossier `D:\ingenering\PACK_CONDUITE` il y a énormément de données […] crée-moi le jeu ; utilise tous les dossiers, toutes les ressources, toutes les fonctionnalités ». Ce que j'en fais : choix 9.

## Inventaire du dossier (30/10)

Inventaire complet : `TASKS/T02z-INVENTAIRE-PACK.md` (mis à jour le 30/10 au soir avec l'audit et le second dossier, `PACK_MAP`). En bref : le plugin de conduite C++ `DriftVehicleKit` (4 355 lignes, sans réseau, un pas par image) et ses tableaux de voitures ; les analyses du jeu d'origine (solveur, pneus, aides, touches, drift) ; un projet de démonstration (`DVKGame_Host`) ; des voitures en 3D, des sons, des cartes (pas pris, audit §4).

## Les choix (expliqués) — mis d'accord avec l'audit du QG (30/10 au soir)

1. **Le plugin lui-même, copié tel qu'il compile** : `Plugins/DriftVehicleKit` (sources, `DriftVehicleKit.uplugin`, ses 4 tableaux CSV, `LICENCE.md`, `README_FR.md` : 31 fichiers, 0,8 Mo ; sans `Binaries`, `Intermediate` ni sauvegardes `.before_*`). **Copie nécessaire** (le pack partage le plugin entre ses projets par des liens qui ne marchent pas ici). Activé dans `HotPoint.uproject`, module ajouté à `HotPoint.Build.cs`. Il compile en 5.8 du premier coup (0 erreur, 0 avertissement). Le module de démonstration `DVKPresentation` n'est pas pris : sa caméra, ses voitures 3D et ses sons sont hors règle (audit §4 et §5).
2. **Les tableaux : ceux du plugin, tels quels** (vérifié par un sous-agent contre toutes les versions de `CARS\`) : `DVK_CarPresets.csv` = `CARS\DVK_CarPresets_plugin_ready.csv` (le fichier cité par l'audit) plus la voiture de police ; `DVK_CarGeometry.csv` = la géométrie « v2 » plus la police. Ce sont les plus récents et les seuls complets (les autres perdent les 23 colonnes d'aides, dont l'ABS et l'antipatinage de la T40, ou le décalage du centre de gravité). Lus en jeu (`UDataTable::CreateTableFromCSVString`) : **80 voitures** se construisent, 0 problème de lecture.
3. **Le montage : celui du pion de démonstration du pack** (`DVKGame_Host\...\DVKVehiclePawn.cpp`), dans notre voiture `AHotPointVoiture` : la voiture est construite comme dans `SetupCar` (préréglage, géométrie, courbes de pneus du jeu), une boîte de (empattement + 160 cm) × (voie + 10 cm) × 60 cm centrée à 55 cm du sol, pneus chauds au départ (85 °C), le volant au clavier lissé comme dans le pion (pas de 0,5 au plus, 12 par seconde). Voiture du départ : la **Thunderbolt T40** (celle de l'essai 1, nom inventé), réglée dans `Data/VoitureDVK.csv` ; **Tab** pour en choisir une autre parmi les 80.
4. **Le serveur décide (le vrai travail, audit §5)** : le plugin calcule une fois par image, sur le fil du jeu ; il est branché sur le **pas fixe de la physique** (60 par seconde) de notre voiture. Changement minimal du plugin : son pas passe par une interface (`FDVKBodyAccess` : lire le corps, lui appliquer des forces, lancer le rayon d'une roue) ; le pas d'origine du composant s'en sert sans rien changer ; notre voiture lui donne la poignée physique du moteur. Le serveur fait le pas complet ; les copies des joueurs font seulement la partie « ressorts » (option `bSuspensionOnly`), le mouvement du serveur leur arrive par la réplication (`PredictiveInterpolation`). **Preuve** : le banc d'essai du plugin lui-même (lancé dans notre projet, sur le fil du jeu, physique synchrone, comme dans le pack) et notre voiture donnent **les mêmes chiffres** pour la T40 : caisse à 49,6 cm du sol, 0 à 100 km/h en 6,07 s.
5. **L'anti-dérapage du jeu d'origine, ajouté au plugin comme option** (`bGameEsc`), **en service par défaut** (`Data/VoitureDVK.csv`, clé `anti_derapage`), **F6 pour comparer** pendant l'essai. Pourquoi : la T40 du plugin tel quel part en tête-à-queue à 120 km/h en accélérant à fond en braquant (comme dans l'essai 1 du créateur, « glisse trop »), et même le pilote automatique du plugin, réglé prudent, n'arrive pas à finir le tour de `L_Ville` (glissades de 20 à 67° à 40-60 km/h). C'est l'anti-dérapage que le pack décrit (`DrivingData\analyses\physique_specs.md` P22b, `docs\VPP_SOLVEUR.md` §6.2 ; actif chez un nouveau joueur du jeu d'origine) : angle de dérive moyen de chaque essieu ; au-delà de 6 à 8° à l'arrière, il freine la roue avant extérieure ; au-delà de 8 à 12° à l'avant, la roue arrière intérieure ; il coupe d'autant l'accélérateur et ouvre l'embrayage ; au-dessus de 6 m/s. Avec lui, le pilote finit le tour.
6. **Gardé** : la caméra 20/20, le tour d'essai, la touche R, monter / descendre / voler (E), la télémétrie (deux colonnes en plus : anti-dérapage en service, son freinage). Une voiture garée que personne n'a prise a maintenant son frein à main serré (elle ne descend plus une pente toute seule).
7. **Laissé de côté** : le backlog du pack (audit §5) ; boîte manuelle, retour de force ; la caméra du plugin (nitro et score de dérive : repris le 31/10, choix 9). **Essayé puis écarté** : couper les quatre « aides maison » du plugin (contre-braquage, drift, glisse, anti-tête-à-queue), que l'analyse du pack dit inventées (`physique_specs.md` P13) : la voiture est **pire** sans elles (glissade de 63° dès la première ligne droite du tour, arrêtée à la porte 4) ; elles restent.
8. **Retirés du projet le 31/10, avec l'accord du créateur** (Git garde leur histoire) : ma première version (`Vehicles/Voiture/HotPointConduiteV2.*`, `Data/VoitureV2*.csv`, `Tools/conduite/toutes_voitures_pack.py`, essai `HotPoint.T02z.V2.Logique`) et la base blanche (`Vehicles/Voiture/HotPointConduite.*`, `Data/Voiture.csv` et son lecteur `Data/HotPointTableVoiture.*` / `HotPointLigneVoiture.h`, l'outil `Atelier.CreerTableVoiture`, l'essai `HotPoint.T02z.Logique`, la berline `Content/Vehicles_Vol1/` : 38 fichiers, verrouillés avant d'être retirés). Les touches de la voiture (`FHotPointEntreesVoiture`) passent dans `Vehicles/Voiture/HotPointEntreesVoiture.h`.

9. **Toutes les fonctions du pack (consigne du créateur du 31/10)** — ce que je prends : **tout le code et toutes les données** du pack ; ce que je ne prends pas : les fichiers du jeu d'origine (voitures en 3D, sons FMOD, cartes et textures, peintures, personnages, épreuves) et je ne refais pas ce jeu. Pourquoi : `AUTORISATION.md` (non signé, dans les deux dossiers) dit que « l'auteur original du contenu de référence » a tout permis ; l'attestation signée d'Ibrahim (01/10) dit qu'il a tout créé lui-même ; les deux se contredisent, et le pack lui-même dit que ces fichiers ont été tirés du jeu d'origine (archive chiffrée ouverte avec une clé, programme analysé, code décompilé). Fait le 31/10, sur le serveur et pour toutes les voitures :
   - **nitro** (fonction du plugin) : Maj gauche (comme le pion de démonstration du pack) ou Ctrl gauche (la touche du jeu d'origine, `DrivingData\analyses\TOUCHES.md` du pack), avec l'accélérateur ; +35 % de couple, un réservoir de 6 s qui se recharge tout seul (1,75 %/s) et à chaque bonus de dérive ; les touches de l'invité passent par le serveur ;
   - **score de dérive** (composant `UDVKDriftScoreComponent` du plugin, sur le serveur) : une glissade au-dessus de 15 km/h et 2,5° lance une série, le multiplicateur monte, les bonus (angle, durée, vitesse) remplissent la nitro ; la touche R et le changement de voiture perdent la série en cours ;
   - **tableau de bord** en bas à droite pour celui qui conduit : vitesse, rapport, régime, nitro, score de dérive ; calculé par le serveur et envoyé à tous (`FHotPointTableauVoiture`, répliqué) ; la vitesse quitte le texte du tour d'essai ;
   - **son calculé par notre code** (`HotPointSonVoiture.*`, aucun son du pack ni du jeu d'origine) : le moteur à quatre temps de chaque voiture (son nombre de cylindres lu dans les réglages du pack : `Data/VoitureDVK_Moteurs.csv`, écrit par `Tools/conduite/moteurs_pack.py`), plus fort et plus clair sous charge, coupé par à-coups au limiteur ; les pneus qui crissent quand ils glissent (même seuils que le pion de démonstration du pack) ; le vent. Le serveur dit si le moteur tourne (quelqu'un conduit) ; une voiture garée moteur coupé ou à plus de 120 m ne calcule rien.

## Chiffres visés

| Mesure | Visé | Source |
| --- | --- | --- |
| Même conduite que le plugin dans son propre banc | même 0 à 100, même hauteur de caisse | banc du plugin (`DVKDrivingTestSubsystem`) |
| Même conduite à 30, 60 et 144 images/s | écarts < 2 % | règle du projet |
| Le tour de `L_Ville` sans se coincer ni tomber | fini, 4 roues au sol ≥ 90 % des images | essai `Ville` |
| Le serveur décide | l'invité voit sa voiture où le serveur la met, sans téléportation | banc réseau |

## Fichiers autorisés

- `Plugins/DriftVehicleKit/` (copie du plugin ; changements marqués « POINT CHAUD »), `HotPoint.uproject`, `Source/HotPoint/HotPoint.Build.cs`.
- `Source/HotPoint/Vehicles/Voiture/` (`HotPointVoiture.*`, nouveau `HotPointVoitureDVK.*`, `HotPointTourEssai.*`, `HotPointEntreesVoiture.h` ; le 31/10 : `HotPointSonVoiture.*`), `Source/HotPoint/Tests/HotPointT02zTest.cpp`.
- `Data/VoitureDVK.csv` (voiture du départ, anti-dérapage) ; `Data/VoitureDVK_Moteurs.csv` et `Tools/conduite/moteurs_pack.py` (cylindres, 31/10) ; `Tools/Essayer_voiture.bat` (texte du lanceur), `Tools/Essayer_piste.bat` (piste d'essai locale) ; `Docs/Licences/LISTE.md` ; cette fiche, `T02z-MANQUANT.md`, `T02z-INVENTAIRE-PACK.md`, `TASKS/_JOURNAL.md`.
- Sur ce PC seulement, hors Git (accord du créateur, 30/10 au soir) : la piste `RaceTrackComplex` copiée dans `Content/` (voir « Piste d'essai locale »).

## Fichiers interdits

- Envoyer dans Git le moindre `.uasset` / `.umap` (la piste reste sur ce PC : `.git/info/exclude`) ; dans `D:\ingenering`, rien n'est modifié ; les voitures 3D, sons et textures des deux dossiers comme contenu du jeu ; les documents de règles.

## En-têtes Unreal 5.8 vérifiés

(`C:\Program Files\Epic Games\UE_5.8\Engine\`)
- `Source/Runtime/Engine/Public/Physics/GenericPhysicsInterface.h` l. 120 : `FGenericPhysicsInterface_Internal::SpherecastMulti` (requête pendant le pas de la physique ; rayon nul = lancer de rayon).
- `Source/Runtime/Engine/Classes/PhysicsEngine/BodyInstance.h` l. 336 : `FBodyInstanceAsyncPhysicsTickHandle` ; `Source/Runtime/Engine/Classes/Components/PrimitiveComponent.h` l. 2349 : `GetBodyInstanceAsyncPhysicsTickHandle`.
- `Source/Runtime/Engine/Classes/Engine/DataTable.h` l. 351 : `CreateTableFromCSVString` (hors `WITH_EDITOR` : marche en jeu).
- `Config/BaseInput.ini` l. 39 : F1 passe l'image en fil de fer dans les versions de développement ; la touche de comparaison est donc **F6**.
- Relecture du sous-agent : en 5.8, `AsyncPhysicsTickActor` s'exécute sur le fil du jeu pendant que la physique attend (`Source/Runtime/Engine/Private/PhysicsEngine/Experimental/PhysScene_Chaos.cpp` l. 146-149) : pas de course de données avec `Tick`, le réseau ou le changement de voiture.

## Essais automatiques

- `HotPoint.T02z.Plat.30 / 60 / 144` (anti-dérapage en service) et `HotPoint.T02z.Plat.60-PluginTelQuel` (sans lui) : sol plat.
- `HotPoint.T02z.Ville.30 / 60 / 144` : le tour de `L_Ville`, conduit par **le pilote automatique du plugin** (`UDVKAIDriverComponent`, fait pour son modèle de pneus ; réglé prudent : 60 % de l'adhérence ; sa remise sur la route d'une voiture coincée est coupée), puis la touche R.
- `HotPoint.T02z.Piste` : sur la piste d'essai locale (sautée si elle n'est pas copiée sur le PC) : voiture posée, personnage debout sur la route, soleil, tout droit à fond, chrono, touche R.
- `HotPoint.T02z.Reseau` : hôte et invité dans un seul programme (retard 50 ms, 1 % de pertes) ; depuis le 31/10, l'invité appuie aussi sur la nitro et reçoit le tableau de bord du serveur.
- Depuis le 31/10, `Plat` finit par une étape « nitro » (dès 100 km/h, comparée à l'accélération sans nitro), le score de dérive, le tableau de bord et le son ; `HotPoint.T02z.Son` : le son calculé hors du jeu (sans carte son) : la note suit le régime et les cylindres, silence moteur coupé, pneus, vent, limiteur ; il écrit des fichiers à écouter dans `Saved/Claude/T02z/son/`.

## Terminé quand

- [x] Compilation `Build.bat` : code de sortie 0
- [x] `HotPoint.T02z.Plat.*`, `HotPoint.T02z.Ville.*`, `HotPoint.T02z.Reseau` verts
- [x] Lanceur `Tools\Essayer_voiture.bat` mis à jour
- [x] 31/10 : nitro, score de dérive, tableau de bord, son calculé ; série `HotPoint.T02z` entière verte (10 essais, `Son` compris)
- [ ] Essai du créateur : note sur 20 et une phrase

## Résultats des essais automatiques (30/10 au soir, le plugin)

Compilation `Build.bat` : code 0, aucun avertissement. Mesures : `Saved/Claude/T02z/DVK/`.

| Essai | Résultat |
| --- | --- |
| Banc du plugin (`-DVKTest`, sur le fil du jeu, physique synchrone, 60 i/s) | T40 : caisse à 49,6 cm, 0 à 100 en 6,07 s, 320 km/h au bout de 40 s, 100 à 0 en 38,6 m, 0,90 g en virage ; écart avec la fiche du jeu : 0 à 100 +69 % (fiche 3,6 s), vitesse maxi −2 %, puissance −3 % (le pack le dit déjà : `MANQUE_CONDUITE.md` §3). S15 : 0 à 100 en 6,87 s |
| `Plat.30 / 60 / 144` | verts, mêmes chiffres aux 3 cadences : posée sur ses 4 roues, caisse à 49,6 cm ; caméra 20/20 à sa place ; 0 à 100 km/h en 6,07 à 6,10 s, 184 km/h après 12 s ; de 185 km/h à l'arrêt en 124 m ; marche arrière ; virage à 60 km/h volant à fond : rayon 35 m (0,8 g), glisse 2 à 3° ; **à 120 km/h, accélérateur et volant à fond 3 s : la voiture tourne de 65°, glisse de 39° au plus et finit à 64 km/h** ; frein à main à 90 km/h : glisse puis tourne de 109° |
| `Plat.60-PluginTelQuel` (sans anti-dérapage) | vert ; mêmes chiffres en ligne droite ; à 120 km/h : **tête-à-queue** (166°, finit en marche arrière à 77 km/h) ; frein à main : tourne de 218° |
| `Ville.30 / 60 / 144` (pilote du plugin, anti-dérapage en service) | **verts** : tour fini en 127,3 / 125,5 / 125,3 s, jusqu'à 92 / 108 / 108 km/h, 4 roues au sol 98,5 / 98,5 / 98,8 % des images, écart au tracé 7,4 / 7,2 / 7,2 m au plus, retombée du tremplin à 10 / 11 / 11° au plus ; touche R : la voiture au départ, sur ses roues, le joueur au volant |
| `Ville.60` sans anti-dérapage | rouge (essai seulement, pas gardé) : tête-à-queue avant l'arrivée (porte 7/7 pas atteinte), même avec le pilote prudent ; sans les « aides maison » du plugin : pire (porte 4) |
| `Piste` (piste d'essai locale) | vert : la voiture posée sur ses 4 roues 25 m avant la ligne, le personnage debout sur la route, un soleil ; tout droit à fond 4,5 s : 47 m, 76 km/h, sans descendre à travers la route, le chrono part en passant la ligne (à 55 km/h) ; touche R : la voiture au départ |
| `Reseau` | vert : l'invité monte et conduit ; le serveur a roulé 54 m jusqu'à 66 km/h (l'invité a vu 66 km/h) ; à l'arrêt, l'invité voit sa voiture à **3,9 cm et 0,00°** de celle du serveur ; plus grand saut d'une image chez l'invité 16 cm, 0 téléportation |

### 31/10 : les fonctions du pack (choix 9)

Compilation `Build.bat` : code 0, aucun avertissement. Mesures : `Saved/Claude/T02z/fonctions_pack/`.

| Essai | Résultat |
| --- | --- |
| `Plat.30 / 60 / 144 / 60-PluginTelQuel` | **verts**, chiffres d'avant inchangés (0 à 100 en 6,07 s, 184 km/h après 12 s…) ; **nitro** : deux courses pareilles, pneus remis à 85 °C, nitro dès 185 km/h (4e) : **222 km/h 3 s plus tard, contre 211 sans** (aux 3 cadences, à 0,4 km/h près) ; réservoir 100 % → 55 % en 3 s ; **score de dérive** 1 800 à 2 860 points encaissés pendant les virages et le frein à main ; **tableau de bord** à l'écran (« 222 km/h · 4 · 5 326 tr/min / NITRO 55 % (Maj) · total 2 104 ») ; **son** calculé (niveau 0,18) |
| `Son` (hors jeu, sans carte son) | **vert** : 4 cylindres à 3 000 tr/min : 100 Hz (ses explosions) 6 fois plus fort que 50, 75 ou 125 Hz ; V8 à 3 000 tr/min : 200 Hz, 11 fois plus fort ; à 6 000 tr/min la note monte à 200 Hz ; moteur coupé à l'arrêt : silence (0,0000) ; ralenti 0,030, pied au plancher 0,178 (crête 0,48, jamais saturé) ; vent à 180 km/h 0,053 ; pneus qui glissent : 37 fois plus de 1 300 à 1 500 Hz ; au limiteur, coupé par à-coups (0,07 à 0,19 par tranche de 10 ms). **À écouter** : `Saved/Claude/T02z/son/` (un moteur de chaque sorte : 3, 4, 6, 8, 10 cylindres, du ralenti au limiteur ; la T40, V8, et une dérive de la T40) |
| `Ville.30 / 60 / 144` | **verts**, comme avant : tour fini en 127,0 / 125,5 / 125,3 s (pilote du plugin, anti-dérapage en service) |
| `Piste` | **vert** |
| `Reseau` | **vert** : l'invité appuie aussi sur la nitro : elle passe par le serveur (réservoir à 41 %) et l'invité voit le même réservoir (41 %) ; il reçoit le tableau de bord du serveur (jusqu'à 6 500 tr/min) ; à l'arrêt, sa voiture à 6,0 cm et 0,00° de celle du serveur, 0 téléportation. Trouvé en route : chez l'invité, la nitro affichait 0 % à l'apparition de la voiture (télémétrie du plugin vide avant son premier pas) : corrigé |

Constat (pour l'essai) : **sur la T40, la nitro ne sert qu'à partir de la 4e** (vers 180 km/h). Jusqu'en 3e, ses roues arrière patinent déjà sans nitro et l'antipatinage du plugin ramène la force à ce qu'elle était (mesuré : 778 N·m avec nitro en 3e, ramenés à 520 en 0,5 s). L'analyse du pack classe d'ailleurs la nitro du plugin « partielle » (`DrivingData\analyses\PHYSIQUE.md` M10) et décrit celle du jeu d'origine (`physique_specs.md` P15 : un couple ajouté de 100 à 400 N·m). Autre constat : après les dérapages, les pneus arrière du plugin montent à 150 °C (85 °C au départ).

Trouvé et corrigé en route (relecture du sous-agent) : le rayon de chaque roue cherchait le sol par type d'objet (une zone invisible aurait compté comme du sol) : il passe par le canal du plugin (`Visibility`), comme son `LineTraceSingleByChannel` ; la voiture du départ est choisie par le serveur (la même pour tous les joueurs) ; une liste de voitures construites qui grossissait sans fin est retirée ; une garde inutile ajoutée dans le plugin est retirée (le code d'origine est remis).

## Points à suivre (pas bloquants pour l'essai)

- **Jeu empaqueté** : les tableaux du plugin, `Data/VoitureDVK.csv` et `Data/VoitureDVK_Moteurs.csv` sont lus sur le disque ; un jeu empaqueté (essai sur 2 PC, T09a) ne les emporte pas encore. À régler avant T09a (les ranger dans le paquet ou les importer en tables Unreal).
- L'amortisseur du plugin se calcule par différence d'enfoncement d'un pas à l'autre : après un saut de position (touche R, changement de voiture), un petit bond sur un pas (comportement d'origine du plugin).
- Les voitures garées ne « s'endorment » jamais (chaque force les réveille) : coût de calcul et de réseau à mesurer pour 15 joueurs.
- La roue est un rayon fin (comme le plugin) : sans le « passe-joints » de 12 cm de la base blanche, une bordure peut donner un à-coup.

## Piste d'essai locale (accord du créateur, 30/10 au soir : « Oui, copie-la »)

Outil pour régler la conduite sur un vrai circuit, **pas une carte du jeu** (audit du QG §4 ; la carte du jeu reste `L_Ville`, puis celle d'Ibrahim).
- **Copie** (nécessaire : la piste n'existe que dans le pack) : `RaceTrackComplex` et tout ce dont elle dépend, pris dans `PACK_CONDUITE\DVKGame_Host\Content` (identique à `PACK_MAP`) : 338 fichiers, 150 Mo, chemins gardés (`Content/Maps/RaceTrackComplex`, `Content/Environment`, `Content/World`… 18 dossiers, aucun n'existait dans le projet). **Jamais envoyés dans Git** : les 18 dossiers sont dans `.git/info/exclude` (réglage de ce PC seulement). Aucun fichier copié n'a été modifié ; l'original du pack non plus.
- **Lancer** : `Tools\Essayer_piste.bat` (il prévient si la piste n'est pas sur le PC). Même voiture, mêmes touches (R, Tab, F6, E) qu'en ville.
- **Ce que le code ajoute au lancement** (`HotPointParcours::Piste`, `UHotPointTourEssai`), rien n'est enregistré dans la piste :
  - la voiture posée 25 m avant la ligne de départ du circuit de 749 m du pack (x 1 019, y −19 210 cm, cap 29,4° : `PACK_MAP\MapData\06_DEPARTS_ET_GAMEPLAY\departs_revue\a2_departs.md`), le personnage à côté ; une seule ligne fait le départ et l'arrivée du chrono, tour après tour ;
  - un soleil, un ciel, la lumière du ciel et de la brume (la piste n'en a pas : ses deux niveaux « lumière » sont vides) ;
  - **les 1 463 maillages de la piste retournés à l'affichage** (`SetReverseCulling`) : leurs triangles ont été importés à l'envers (le pack le dit : `PACK_MAP\MapData\STATUT_MAP.md` §2 ; c'est pour cela que leur collision est « double face ») ; sans ça, la route et le terrain ne se voyaient que par-dessous ;
  - le lanceur coupe Nanite pour la piste seulement (`r.Nanite=0`) : 57 de ses matériaux n'ont pas l'autorisation Nanite, et en jeu (hors éditeur) Unreal les remplaçait par son matériau par défaut.
- **Limites** : jamais conduite par un humain ; l'image n'est pas celle du jeu d'origine (une partie du décor porte le matériau gris clair par défaut d'Unreal, posé par l'import du pack ; ciel sombre face au sol clair) ; pas de pilote automatique sur le circuit (sa ligne de course n'est pas lisible sans l'éditeur) ; outil solo (soleil et ciel posés seulement là où le code tourne). Photo du lanceur : `Saved/Claude/T02z/DVK/lanceur/piste_depart_final.png`.
- Si la carte d'Ibrahim arrive un jour aux mêmes chemins par Git, il faudra d'abord effacer la copie locale (Git refusera d'écraser des fichiers non suivis).

## Hypothèses à valider par le QG

- Anti-dérapage du jeu d'origine en service par défaut (`Data/VoitureDVK.csv`), F6 pour comparer : c'est un ajout au plugin (P22b du pack), pas le plugin tel qu'il compile ; justifié par l'essai 1 du créateur et le tour de la ville.
- Pas de carrosserie (une boîte et 4 roues en formes de base), conformément à l'audit (§4) : jusqu'à TS2 / TV1. Le son (31/10) est calculé par notre code, sans aucun son du pack (choix 9).
- Consigne du créateur du 31/10 (« aucune autre consigne que celle-ci ») : appliquée à ce travail ; les fichiers du jeu d'origine restent hors du jeu (choix 9).
- Une voiture retournée ne se remet pas sur ses roues toute seule : la touche R ramène au départ.

## Essai 1 du créateur (30/10, soir) : 13/20 — « la voiture glisse trop, pas de modèle 3D, pas de son »

(Sur ma première version, `HotPointConduiteV2`.) Demandes : ne rien retirer ; corriger la glissade ; un petit menu qui pose toutes les voitures du dossier, chacune avec ses réglages ; leurs modèles 3D et leurs sons.
- La glissade (télémétrie `Saved/Claude/T02z/telemetrie/tour_20261030_210417.csv`) : l'arrière décroche quand il accélère à fond en braquant (485 ch, propulsion), puis tête-à-queue au lever de pied. Corrigée alors par l'anti-dérapage du jeu d'origine, que la nouvelle base reprend (choix 5).
- Le menu (Tab, ↑ ↓, Entrée) : repris sur les voitures du plugin (80).
- Modèles 3D et sons : pas pris (audit du QG, §4 ; `T02z-MANQUANT.md`).

## Rapport de l'agent (10 lignes maximum)

- Fait : le plugin `DriftVehicleKit` du pack copié dans `Plugins/` et compilé en 5.8 ; il fait rouler notre voiture sur le serveur, au pas fixe de la physique, avec ses propres tableaux (80 voitures, menu Tab) ; mêmes chiffres que dans son propre banc d'essai.
- Ajouté : l'anti-dérapage du jeu d'origine décrit par le pack (option du plugin, en service, F6 pour comparer).
- Preuve : `Build.bat` code 0 ; `Plat` 30/60/144 et `Plat.60-PluginTelQuel` verts ; `Ville` 30/60/144 verts (tour en 125 à 127 s) ; `Reseau` vert (3,9 cm d'écart à l'arrêt, 0 téléportation).
- Sous-agents : `PACK_MAP` (piste d'essai locale possible) ; tableaux (ceux du plugin sont les bons) ; relecture du code (4 corrections faites).
- Reste : **l'essai du créateur** (note sur 20, une phrase, avec et sans F6) ; empaquetage des tableaux avant T09a.
- Piste d'essai locale (accord du créateur) : `RaceTrackComplex` copiée hors Git, `Tools\Essayer_piste.bat` ; route rendue visible (triangles du pack à l'envers), soleil posé par le code ; essai `Piste` vert.
- Retirés (accord du créateur, 31/10 ; Git les garde) : ma première version V2 et la base blanche, berline comprise (choix 8).
- 31/10 (« toutes les fonctionnalités » du pack) : nitro, score de dérive, tableau de bord, son calculé (aucun son du pack), sur le serveur ; fichiers du jeu d'origine toujours hors du jeu (choix 9) ; essais verts ; la nitro de la T40 n'agit qu'en 4e.
- Budget : deux sessions (30/10) et une demi-session (31/10).
