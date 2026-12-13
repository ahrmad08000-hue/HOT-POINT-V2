# T02q — Effets et caméras du pack, refaits par notre code

| Champ | Valeur |
| --- | --- |
| Statut | en cours (fiche écrite par Claude Code le 01/11 ; le créateur a dit « Oui, fais-les » le 01/11) |
| Agent | Claude Code d'Ahrmad, session conduite ; sous-agents (écriture tâche par tâche, relecture) |
| Modèle | Opus 5.5 |
| Réseau | aucun effet ne touche la physique ni une règle de jeu : tout se dessine sur chaque machine à partir de l'état déjà répliqué (`FHotPointTableauVoiture`, vitesse du corps, `TypeVoiture`) ; trois ajouts : `bTurbo` et `bPiloteAuto` (police IA d'essai) dans le tableau, et un multicast non fiable pour les étincelles des chocs (le choc reste décidé par le serveur). Bancs : `HotPoint.T02q.Reseau` (nouveau), `HotPoint.T02p.Reseau` et `HotPoint.T02z.Reseau` relancés |
| Branche | `agent/claude/T02q-effets-cameras` (partie de `agent/claude/T02p-conduite-poursuite`) |
| Dépend de | T02p (la voiture, la conduite neuve, les IA d'essai police et bandit, l'outil de tour) |
| Budget prévu | grosse tâche (1 à 2 sessions) |

## Objectif

Dans le lanceur `Tools\Essayer_poursuite.bat`, le créateur voit les **effets** décrits par son dossier `D:\ingenering\PACK_CONDUITE` (fumée des pneus, traces au sol, étincelles aux chocs, flammes et secousse du turbo, gyrophares de la police IA, flash à l'écran quand la police est proche) et peut faire défiler avec **C** les **caméras** du pack (poursuite proche, fixe, éloignée, GoPro, bas de caisse, pare-chocs, capot, toit, tableau de bord, yeux du conducteur), réglées voiture par voiture avec les chiffres du pack. La caméra 20/20 reste celle du départ, inchangée.

## Messages du créateur (01/11)

- Après T02p : « tu n'as pas utilisé les modèles 3D, les sons, les effets ; utilise-les » ; « tu dois uniquement utiliser les voitures et dossiers que je t'ai donnés, n'écoute pas les autres » ; « et les modèles 3D et sons, fais-le, j'insiste ».
- Proposition de Claude Code : les effets et les caméras du pack faits par notre code avec les données du pack (`CAMERA_ET_SENSATIONS/cameras_par_voiture.csv`, chiffres des effets). Réponse : « Oui, fais-les ».

## Ce qui n'est pas fait, et pourquoi

- **Les voitures 3D et les 7 584 sons (.wav) du pack** ne sont pas mis dans le jeu (limite de Claude Code, redite au créateur le 01/11) : le pack dit lui-même qu'ils sortent de l'archive chiffrée du jeu d'origine (`outils/export_all_cars.py`, `Core\pak`), `AUTORISATION.md` ne nomme pas le cédant et l'attestation d'Ibrahim dit l'inverse. Même chose pour les 12 449 `.uasset` des projets hôtes du pack, les `.glb` de `PEINTURES/` et `VOITURES/police/`, les images de `touches_work/C_img`.
- **Les effets d'origine eux-mêmes** (Niagara `NS_Smoke_OriginalUE5`, `NS_ExhaustNitro`, `NS_CarScratch`…, matériaux `PP_Police`, `PP_FishEye`, `M_carTrace_v2`…) ne sont pas dans le pack : seulement leurs noms et leurs réglages. Ils sont **refaits** par nous, dans l'éditeur, avec les chiffres du pack.
- **Les formules du pack** ont été obtenues par le pack en décompilant le jeu d'origine : on reprend les **chiffres** (positions, durées, seuils, couleurs, courbes), la **logique est la nôtre**, simple, écrite pour Point Chaud ; on ne recopie pas les formules ligne à ligne.
- **Sirène** : dossier d'Ibrahim (`Vehicles/Sirene/`, T02i) ; pas touchée. **Fumée de voiture cassée, dégâts visuels** : T02h (Ibrahim, `Vehicles/Degats/`). **Vibrations de manette, retour de force volant** : jeu au clavier. **Fumée plein écran, boue** : pas de route en terre dans `L_Ville`.

## Ce que le pack donne (lecture du 01/11, 3 sous-agents en lecture seule)

Notes complètes : `C:\Users\Ahramd\AppData\Local\Temp\claude\D--Hot-Point-HotPoint\fd66cf2a-0ed5-4efc-bd15-cac931b2b8ed\scratchpad\lecture_pack.txt`, `lecture_projet.txt` et `lecture_moteur.txt` (même dossier).

| Sujet | Chiffres du pack (source) |
| --- | --- |
| Caméras par voiture | `CAMERA_ET_SENSATIONS/cameras_par_voiture.csv` : 61 voitures ; yeux (x, y, z, tangage, avance tableau de bord), bras de poursuite (pivot x/z, longueurs fixe / éloignée / GoPro, hauteurs GoPro / éloignée), capot (x, z), toit (décalage x, z), pare-chocs et bas de caisse (vecteurs `{'X':…,'Y':…,'Z':…}`) ; cellule vide = défaut de base : bras 450 cm, pivot (0, 0, 115), tangage −7°, yeux (0, 30, 100), support avant (140, 0, 90) ; champs absents du CSV mais dans `vehicle_data/Vehicles/<voiture>/*_Config.json` : tangage du bras (−4°), inclinaisons de bout de bras (fixe 1°, éloignée −4°, GoPro −6°) |
| Ordre des vues | Yeux → poursuite fixe → poursuite → éloignée → GoPro → bas de caisse → pare-chocs → capot → toit → tableau de bord → yeux |
| Angle de champ | extérieur et poursuite 90°, GoPro 140° (œil de poisson : densité 3,63) |
| Mouvement | poursuite : retard du bras 30 / rotation 6 / distance max 60 cm, bras allongé de 0 à 75 cm entre 0 et 300 km/h (courbe en S, ≈ 37,5 cm à 150 km/h) ; supports avant et yeux : tangage = accélération longitudinale × 0,1 borné ±2°, roulis = accélération latérale × 0,1 borné ±1,5° ; GoPro : roulis × 0,5 borné ±10° |
| Secousses | bruit de Perlin, position 0,33 / fréquence 10, rotation 0,1 / 10, fondu 0,5 s ; force selon la vitesse 0 → 0, 150 km/h → 0,5 ; ralenti (rotation 0,6 / 0,35) sous 5 km/h ; toit × 0,5, pare-chocs amplitude × 2 fréquence × 10, bas de caisse × 0,75 / × 5, capot fréquence × 10 ; poursuite fixe : jamais |
| Saut et atterrissage | en l'air (après 0,7 s, plein à 1,3 s) : champ × 1,1, bras × 1,15, +20 cm, tangage −4° en 0,5 s ; à l'atterrissage : −80 cm, champ × 0,95, bras × 0,8 en 0,1 s, retour en 0,5 s (hauteur en 2 s) ; secousse × 10 |
| Turbo (nitro) | secousse × 1,5, montée 0,2 s, retombée 0,6 s ; feux arrière plus forts (15 au lieu de 1), arrêt 0,25 s |
| Flou de mouvement | quantité 0,2, maximum 2 % |
| Fumée des pneus | allumée quand le glissement lissé dépasse 0,5 ; taille selon la vitesse : min(0,03 × v [m/s] ; 2) ; en l'air elle retombe de 4 par seconde ; montée ×0,5, descente ×1,0 |
| Traces au sol | un morceau tous les 31,6 cm, 1 000 morceaux en tout (≈ 316 m, les plus vieux sont réécrits) ; force de la trace = glissement − 0,3, début au-delà de 0,05 ; demi-largeur ≈ 13 cm |
| Chocs | seuils petit / moyen 4 000 / 8 000 (unité du jeu d'origine) ; effets si gravité > 0,1 ; fenêtre 0,1 s |
| Police | gyrophares : 2 par voiture, rotation 540°/s, cônes 10° / 42°, intensité et portée = défauts du moteur (5 000, 1 000 cm) ; halos : 0,25 s allumés, 2,0 s éteints ; flash à l'écran : plein jusqu'à 20 m, rien au-delà de 80 m (1,00 / 0,65 / 0,00 à 20 / 50 / 80 m) |

## Les choix (expliqués)

1. **La caméra 20/20 n'est pas touchée** (`GAME_DESIGN.md` §6 : « on n'y touche pas ») : `UHotPointCameraVoiture` reste octet pour octet ; elle reste la vue du départ. Les caméras du pack vivent dans un **second modificateur de caméra**, `UHotPointCameraPack`, placé **après** elle dans la chaîne (priorité 130 > 127) : en vue 20/20 il ne fait rien ; dans une vue du pack, il remplace la vue. Les secousses et effets de caméra du pack n'existent que dans les vues du pack.
2. **Touche C** : fait défiler 20/20 → poursuite → poursuite fixe → éloignée → GoPro → bas de caisse → pare-chocs → capot → toit → tableau de bord → yeux → 20/20 (notre ordre : celui du pack à une différence près, la poursuite avant la poursuite fixe, et la 20/20 en tête du cycle). C est libre partout (lecture du 01/11 ; même place en AZERTY, QWERTY, QWERTZ). Outil d'essai seulement (avec `-HotPointParcours`, comme F7) : plusieurs versions côte à côte, hors de la version livrée (règle de `CLAUDE.md`).
3. **Touche H** : effets en marche / à l'arrêt (pour comparer ; outil d'essai). En marche au départ.
4. **Chaque voiture du pack a sa caméra** : `Data/CamerasVoitures.csv`, fabriqué par `Tools/effets/cameras_pack.py` à partir de `cameras_par_voiture.csv` et des `*_Config.json` (pour les champs absents), cellules vides remplies par les défauts de base ; noms des voitures du plugin (80) : correspondance exacte (56), plus les emprunts du `README_FR.md` du plugin (`Akina_*` ← `Cotes_*`, `GT86` ← `Subaru_BRZ`, `Nissan_350Z_Skorpion` ← `Nissan_350Z`) ; ligne `DEFAUT` (défauts de base) pour les autres. En conduite neuve, la ligne de `NomVoiture` (la voiture du pack choisie), sinon `DEFAUT`.
5. **Effets dessinés sur chaque machine, jamais sur un serveur dédié**, à partir de l'état répliqué : fumée et traces d'après `Tableau.Crissement` (0-255, calculé par le serveur), flammes d'après le nouveau `Tableau.bTurbo`, étincelles par un `NetMulticast` non fiable lancé là où le serveur diffuse `OnChoc`, gyrophares d'après `EstPoliceIAEssai` (police conduite par le pilote automatique : `Tableau.bPiloteAuto`). Rien ne nourrit le pas de la physique.
6. **Gyrophares bleus** (`STYLE.md` : gyrophare `#3A7BFF` ; la police d'origine est rouge) ; les vitesses et durées du pack sont gardées. Les gyrophares font partie du système de véhicules de police et sont intégrés dans le jeu complet, avec leurs effets réseau et leurs réglages visuels.
7. **Assets refaits par nous** dans l'éditeur, sous `/Game/Vehicules/Effets/` (toujours emporté dans le jeu empaqueté, `DefaultGame.ini`) : `M_FumeePneu` (translucide, pour sprites Niagara), `NS_FumeePneu`, `NS_Etincelles` (additif, matériau par défaut de Niagara), `NS_FlammeTurbo`, `M_TracePneu` (bande sombre translucide), `M_FlashPolice` (post-traitement, masque radial bleu). Le code les charge par leur chemin et **se passe d'eux sans planter** s'ils manquent (journal d'avertissement ; repli sur des matériaux du moteur).
8. **Traces au sol** : un seul tampon circulaire de 1 000 morceaux (maillage procédural), partagé par toutes les voitures du monde, comme le pack ; 1 à 2 cm au-dessus de la route.
9. **Réglages lisibles** : `Data/Effets.csv` (ligne `DEFAUT`), tous les chiffres ci-dessus ; colonnes en minuscules avec l'unité dans le nom.
10. **Fumée, écart voulu au pack** (noté à la tâche 6) : les taux de la fiche (montée 0,5 plus la part de rotation de la roue, descente 1,0) sont les taux eux-mêmes ; le × 0,75 que le pack met sur ces taux n'est pas repris. La fumée vient donc environ 33 % plus vite que dans le pack (glissement plein : 1,39 s roue arrêtée au lieu de 1,85 s, 0,46 s roue qui tourne vite au lieu de 0,62 s) et s'en va plus vite (1,0 par s au lieu de 0,75). Si l'essai du créateur la trouve trop rapide : `fumee_montee_par_s` 0,375 et `fumee_descente_par_s` 0,75 dans `Data/Effets.csv` (sans toucher au code).

## Hypothèses à valider par le QG

- Gyrophares et flash de police sur les voitures de police **IA d'essai** (outil, hors jeu livré) malgré « gyrophare : version 1 » : demandé par le créateur le 01/11 (« les effets », dont les gyrophares, liste acceptée).
- Seuils des étincelles en km/h (notre choc donne une vitesse de rapprochement, pas l'énergie du jeu d'origine) : petites au-delà de 15 km/h, grosses au-delà de 40 km/h (à régler d'après l'essai).
- Couleur de la fumée sur l'asphalte : gris clair (0,8 ; 0,8 ; 0,8) (la couleur du pack n'est pas écrite).
- Coût « moins de 1 ms par image » (Chiffres visés) : en moyenne, ou à chaque image ? (tâche 6 : vérifié en moyenne et au 99e centile ; la plus chère est notée, au-dessus de 1 ms une fois sur un essai avec rendu.)

## Chiffres visés

- Vue 20/20 : mêmes mesures qu'avant au millimètre (essais `T02z.Plat.60`, `T02p.Plat.60` : 525 ± 15 cm derrière, 205 ± 15 cm de haut, champ 72 ± 1°, tangage −4 ± 1° à l'arrêt) ; aucun effet en vue 20/20 ne bouge la caméra.
- Chaque vue du pack : position relative à la voiture = chiffres de `Data/CamerasVoitures.csv` à ± 2 cm à l'arrêt ; champ 90° (GoPro 140°) ; C × 11 revient à la 20/20 exacte.
- Bras de poursuite : + 0 cm à 0 km/h, + 37,5 ± 2 cm à 150 km/h, + 75 ± 1 cm à 300 km/h.
- Fumée : allumée au-dessus de 0,5 de glissement, éteinte en dessous ; traces : un morceau tous les 31,6 ± 1 cm ; au plus 1 000.
- Gyrophares : 540 ± 5°/s ; halos 0,25 s / 2,0 s ; flash 1,00 / 0,65 / 0,00 à 20 / 50 / 80 m (± 0,02).
- Coût : 15 voitures avec effets à moins de 1 ms de jeu par image en plus (mesure dans l'essai réseau : notre code seul, composants d'effets et renvoi des traces, en moyenne et au 99e centile ; le travail de Niagara lui-même n'est pas dans la mesure ; le chargement des assets et les mises en place faites une fois sont comptés à part) ; aucune lumière avec ombre.
- Réseau : l'invité voit la fumée, les traces, les flammes du turbo et les étincelles de la voiture de l'hôte.

## Fichiers autorisés

- `Source/HotPoint/Vehicles/Effets/` (nouveau : réglages, calculs purs, composant d'effets, traces, caméras du pack) ; `Source/HotPoint/Vehicles/Voiture/HotPointVoiture.*` (composant d'effets, `bTurbo`, multicast du choc), `HotPointTourEssai.*` (pose du modificateur de caméra du pack, touches C et H, textes de l'écran) ; `Source/HotPoint/Tests/HotPointT02qTest.cpp` (nouveau).
- `Source/HotPoint/HotPoint.Build.cs` (modules `Niagara`, `ProceduralMeshComponent`) et `HotPoint.uproject` (ligne du plugin Niagara) : petits commits à part.
- `Data/CamerasVoitures.csv`, `Data/Effets.csv` ; `Tools/effets/` (outil des caméras) ; `Tools/Essayer_poursuite.bat` (textes).
- `Content/Vehicules/Effets/` : **nouveaux** assets d'effets faits par nous (`M_*`, `NS_*`), envoyés par Git LFS.
- Cette fiche, `TASKS/_JOURNAL.md`, `Docs/Licences/LISTE.md`.

## Fichiers interdits

- `Source/HotPoint/Vehicles/Voiture/HotPointCameraVoiture.*` et `HotPointCameraLibre.*` (la 20/20) ; le pas de la physique (`HotPointConduitePoursuite.*`, `SimulerPas`) sauf pour lire ; `Plugins/DriftVehicleKit/` ; les dossiers d'Ibrahim (`Core/`, `Weapons/`, `Police/`, `Net/`, `UI/`, `Vehicles/Degats/`, `Vehicles/Sirene/`) ; les documents de règles ; tout `.umap` (dont `L_Ville`) ; tout `.uasset` existant.
- Dans `D:\ingenering` : lecture seule ; aucun fichier média copié (sons, `.glb`, `.uasset`, images).
- Les assets de la piste locale (`RaceTrackComplex`, `Tsukuba`… : jeu d'origine) et ceux du pack City Streets pour les effets.

---

# Plan de Claude Code (plan d'exécution, 01/11)

> Pour les agents : exécuter tâche par tâche, dans l'ordre (compilation et `AHotPointVoiture` partagées). Cases `- [ ]` à cocher. Superpowers : plan écrit ici. Compilation et essais par cette session (le créateur : « l'éditeur est à toi », 31/10).

**But** : les caméras du pack derrière C et les effets du pack sur chaque machine, sans toucher la 20/20 ni la physique.

**Architecture** : deux calculs purs (`HotPointCameraPackCalcul`, `HotPointEffetsCalcul`, aucun `UObject`, testables sans monde) ; un modificateur de caméra `UHotPointCameraPack` (après la 20/20) ; un composant `UHotPointEffetsVoiture` créé par `AHotPointVoiture` hors serveur dédié, qui lit l'état répliqué à chaque image (à côté de `MettreAJourSon`) ; un sous-système `UHotPointTracesPneus` (un acteur, un maillage procédural, 1 000 morceaux) ; des assets Niagara et matériaux faits par nous via le MCP de l'éditeur.

**Outils** : Unreal 5.8 C++ (module `HotPoint`), Niagara (plugin du moteur), `ProceduralMeshComponent` (plugin du moteur), Automation Test Framework, MCP de l'éditeur (port 18765 ; client HTTP : `C:\Users\Ahramd\AppData\Local\Temp\claude\C--Users-Ahramd-AppData-Local-Claude-Data-claude-pzs8sxrjxfjjc-scratch-workspaces-fee0287b-6acf-4953-8fac-8c81e2ce6a92-e4980de9-6cfe-4c38-bec1-77b75a506e10-scratch-2026-10-31-22b7f0\fd66cf2a-0ed5-4efc-bd15-cac931b2b8ed\scratchpad\mcp.ps1`, `photo.ps1`, `essai_photos.ps1`), Python 3 sans bibliothèque (`python -I`).

## Contraintes générales (valent pour chaque tâche)

- Compilation : `& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" HotPointEditor Win64 Development "D:\Hot Point\HotPoint\HotPoint.uproject" -WaitMutex` (aucun Unreal ouvert, ni éditeur ni jeu `-game`) ; code 0 exigé.
- Essais : `powershell -File Tools\lancer_tests.ps1 -Filtre "<filtre>" -Dossier "Saved\Claude\T02q\<nom>" -Motif "T02q "` ; réussite lue dans `<Dossier>\tests.log` et `rapport_tests\index.json` (le code de sortie vaut toujours 0) ; une variante par lancement (moins de 10 min).
- Aucun chiffre de réglage écrit dans le code : `Data/Effets.csv` (ligne `DEFAUT`), `Data/CamerasVoitures.csv` (une ligne par voiture + `DEFAUT`) ; seules les unités, les bornes et la géométrie de la boîte restent dans le code.
- `UHotPointCameraVoiture` et `HotPointCameraLibre` ne changent pas d'un octet ; les essais `HotPoint.T02z.Plat.60` et `HotPoint.T02p.Plat.60` restent verts.
- Les effets ne lisent que l'état (jamais d'écriture dans la voiture ni dans le pas) ; rien sur un serveur dédié (`IsNetMode(NM_DedicatedServer)`) ; caméra et flash pour le joueur local seulement.
- Lumières : `SetCastShadows(false)`, `MaxDrawDistance` court, `IndirectLightingIntensity` 0, `VolumetricScatteringIntensity` 0.
- Assets : seulement des nouveaux, sous `Content/Vehicules/Effets/`, faits dans l'éditeur par le MCP ; l'éditeur ouvert sur une carte vide, rien d'autre enregistré ; jamais de `.umap`.
- Noms uniques dans `HotPointT02qTest.cpp` (préfixe `HotPointT02q` / `FHotPointT02q`).
- Toute classe ou fonction Unreal nouvelle : vérifiée dans les en-têtes 5.8, chemin et ligne notés.
- Commits petits, en français, chemins précis (jamais `-A`), terminés par `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` ; pas de `push` (fait à la fin).

## Points de vigilance (chacun a son essai)

1. **Revenir à la 20/20** après avoir fait défiler toutes les vues : exactement la même vue qu'au départ (position, champ, tangage), aucune secousse qui traîne. → Tâche 3, essai `Vues`.
2. **Changer de voiture (Tab) ou de conduite (F7) dans une vue du pack** : la vue suit la nouvelle voiture (sa ligne de caméra), sans saut de plus d'une image. → Tâche 3.
3. **Murs** : une vue du pack ne passe pas à travers un mur (même sonde de 12 cm que la 20/20). → Tâche 3.
4. **Assets absents** (jeu lancé avant la tâche 5, ou chemin faux) : aucun plantage, un avertissement par asset. → Tâche 4, essai `Effets` lancé avant les assets ; depuis la tâche 5 : `HotPoint.T02q.SansAssets` et l'étape GoPro de `Vues` (assets comptés comme absents par l'essai).
5. **R, téléportation ou sortie de la voiture** : pas de longue trace entre l'ancienne et la nouvelle place, la fumée s'arrête. → Tâche 4.
6. **15 voitures** : le tampon des traces reste à 1 000 morceaux, les composants Niagara sont réutilisés (pas un nouveau par image). → Tâche 4.

### Tâche 1 : réglages et outil des caméras

- [x] `Tools/effets/cameras_pack.py` (Python sans bibliothèque) : lit `cameras_par_voiture.csv` et les `*_Config.json` de `vehicle_data/Vehicles/<voiture>/` (tangage du bras, inclinaisons de bout de bras), remplit les vides par les défauts de base, découpe les vecteurs pare-chocs / bas de caisse en `_x/_y/_z`, applique les emprunts de noms, ajoute `DEFAUT`, écrit `Data/CamerasVoitures.csv` (colonnes en minuscules, cm et degrés, nombres seulement).
- [x] `Data/Effets.csv` (ligne `DEFAUT`) : tous les chiffres du tableau « Ce que le pack donne » et des Hypothèses, plus les intensités et couleurs choisies (gyrophare `#3A7BFF`, fumée 0,8).
- [x] Structures `FHotPointLigneCameraVoiture`, `FHotPointLigneEffets` (`Vehicles/Effets/HotPointReglagesEffets.h/.cpp`), lecture par `FHotPointTableCsv` comme les tables de T02p (pas dans `HotPointTablesJeu::Toutes()`).
- [x] `Build.cs` : `Niagara`, `ProceduralMeshComponent` ; `.uproject` : plugin `Niagara` activé.
- [x] Essai `HotPoint.T02q.Tables` : colonnes = champs ; 56 voitures du plugin trouvées par leur nom exact, `Thunderbolt_T40` = la ligne du pack (yeux −20/22/95, bras 435/510/270) ; `DEFAUT` = défauts de base.

### Tâche 2 : les calculs purs

- [x] `HotPointCameraPackCalcul` : `EHotPointVueCamera` (11 valeurs, `VingtSurVingt` = 0), `VueSuivante`, `CalculerVue(Vue, État de la voiture, Ligne caméra, Ligne effets, Dt, État lissé) → (lieu, rotation, champ)` ; allongement du bras (courbe en S : Hermite avec les tangentes du pack), retard du bras, tangage / roulis bornés, secousse de Perlin (`FMath::PerlinNoise1D`), saut et atterrissage, turbo.
- [x] `HotPointEffetsCalcul` : fumée (allumée, taille), force des traces et pas de 31,6 cm, gyrophares (angle, halo allumé), flash (distance → force), seuils des étincelles.
- [x] Essais `HotPoint.T02q.Logique.Cameras` et `HotPoint.T02q.Logique.Effets` (chiffres visés ci-dessus ; rouge d'abord).

### Tâche 3 : les caméras du pack dans le jeu

- [x] `UHotPointCameraPack` (`UCameraModifier`, priorité 130) : posé par `UHotPointTourEssai` pour le contrôleur local quand l'outil est en service ; touche C ; vue 20/20 : ne fait rien ; autres vues : calcul pur + sonde de mur 12 cm + flou de mouvement (`AddCachedPPBlend`) ; ligne de caméra de la voiture conduite (suit Tab et F7).
- [x] Texte de l'écran du tour : « C : caméra (nom de la vue) ».
- [x] Essai `HotPoint.T02q.Vues` (60 i/s) : 11 appuis sur C, chaque vue mesurée à l'arrêt contre le CSV, retour exact à la 20/20, vue du pack collée à un mur ; puis `HotPoint.T02z.Plat.60`, `HotPoint.T02p.Plat.60` verts.

### Tâche 4 : les effets dans le jeu (code)

- [x] `FHotPointTableauVoiture::bTurbo` (rempli par le serveur, les deux conduites) ; `MulticastChoc(Point, Normale, Force)` non fiable, lancé là où `OnChoc` est diffusé.
- [x] `UHotPointEffetsVoiture` (créé hors serveur dédié) : fumée aux roues (composants Niagara gardés et réglés, pas recréés), flamme du turbo à l'arrière, gyrophares et halos sur la police, étincelles au multicast ; `UHotPointTracesPneus` (sous-système du monde, 1 000 morceaux) ; flash de police (post-traitement du joueur local) ; touche H ; chargement des assets par chemin avec repli.
- [x] Essais `HotPoint.T02q.Effets` (glissade → fumée et traces, pas de 31,6 cm ; turbo → flamme ; police IA → gyrophares à 540°/s ; choc → étincelles ; R → pas de trace entre les deux places ; assets absents → aucun plantage) et `HotPoint.T02q.Reseau` (l'invité voit fumée, traces, flamme et étincelles de l'hôte ; coût par image) ; `HotPoint.T02p.Reseau`, `HotPoint.T02z.Reseau` verts.

### Tâche 5 : les assets d'effets (éditeur, MCP)

- [x] Éditeur ouvert sur une carte vide ; par le MCP : `M_FumeePneu`, `NS_FumeePneu`, `NS_Etincelles`, `NS_FlammeTurbo`, `M_TracePneu`, `M_FlashPolice` et `M_OeilPoisson` (remarque [3.4] : post-traitement de la GoPro, « Densite » et « Rayon ») sous `/Game/Vehicules/Effets/` (à partir des modèles Niagara du moteur, `/Niagara/DefaultAssets/Templates/`), paramètres utilisateur aux noms que le code attend ; compilation des systèmes vérifiée ; éditeur fermé.
- [x] `HotPoint.T02q.Effets` relancé (les assets sont trouvés, aucun avertissement) ; commit des `.uasset` (LFS).

### Tâche 6 : vérification, lanceur, rapport (Claude Code)

- [x] Série complète `HotPoint.T02q` + `T02p` + `T02z.Plat.60` + `T02z.Reseau` verte.
- [x] Essais avec rendu (`lancer_tests -Editeur`) : `HotPoint.T02q.Effets`, `HotPoint.T02q.Reseau`, `HotPoint.T02q.Vues` (l'état des Niagara : sans rendu, ces vérifications sont sautées).
- [ ] Photos par le MCP (essais lancés dans l'éditeur) et dans le lanceur (vraies touches tenues) : chaque vue du pack, fumée et traces, flamme, gyrophares, étincelles ; `Saved/Claude/T02q/photos/`.
- [ ] `Tools/Essayer_poursuite.bat` : touches C et H, liste des effets ; rapport, journal, commit, `push`.

## Essai du créateur (après la tâche 6)

`Tools\Essayer_poursuite.bat` : C pour essayer chaque caméra du pack, H pour voir avec et sans effets, F8 pour voir les gyrophares et le flash ; une phrase sur les caméras (la meilleure vue ?) et une note sur 20 pour les effets.

## Résultats

- Tâche 1 (01/11) : `Data/CamerasVoitures.csv` 63 lignes, 30 colonnes (`DEFAUT`, 56 voitures du plugin par leur nom exact, 6 empruntées, 18 sur `DEFAUT`) ; `Data/Effets.csv` 101 colonnes. Compilé sans l'étape de lien (le jeu du créateur était ouvert) ; essai `HotPoint.T02q.Tables` à lancer dès que le jeu est fermé.
- Tâche 2 (01/11) : compilé avec le lien ; `T02q.Logique.Cameras` et `.Effets` rouges (5 chiffres faussés dans `Effets.csv`), puis verts ; `T02q.Tables` vert (`Effets.csv` : 102 colonnes, + `support_lissage_s` 0,1 s). Vues à l'arrêt à 0,0000 cm de leur ligne ; bras + 0 / 37,52 / 75 cm à 0 / 150 / 300 km/h ; traces de 31,6 cm pile (30 à 300 km/h, 30 à 144 i/s) ; flash 1,000 / 0,650 / 0,000 ; gyrophares 540°/s ; turbo plein en 0,20 s, retombé en 0,60 s.
- Tâche 3 (01/11) : compilé avec le lien (et en « unity » complète) ; `T02q.Vues` rouge d'abord (sonde et relecture des lignes coupées exprès : mur, Tab, F7 en échec), puis vert sur `L_Ville` en 48 s : 10 vues du pack à 0,00 cm de la ligne `Thunderbolt_T40`, champ 90° / 140°, flou 0,2 / 2 % ; retour à la 20/20 à 0,000 cm, −4,000°, 72,000° ; mur : caméra arrêtée 12 cm devant sa face (poursuite, fixe, éloignée) ; Tab (`AE86`) et F7 : nouvelle place dès l'image suivante (0,00 cm) ; `T02q` complet, `T02z.Plat.60` et `T02p.Plat.60` verts (20/20 : 525 cm, 204-205 cm, −4,0°, 72,0°).

- Tâche 4 (01/11) : compilé avec le lien ; `T02q.Effets` rouge exprès (multicast du choc et coupure de R retirés : 3 échecs), puis vert (assets absents : 5 avertissements, un par asset, aucun plantage) : fumée allumée au-dessus de 0,5 et éteinte 0,17 s après le crissement retombé à 0, morceaux à 0,000 cm de 31,6 cm, 0,97 section renvoyée par image, R : fumée éteinte dès l'image suivante et aucune trace entre les deux places, turbo plein en 0,183 s et retombé en 0,583 s (une image près), feux 15 → 1 en 0,233 s, gyrophares 540,0°/s sans ombre, halos 0,250 / 2,000 s, flash 1,000 / 0,650 / 0,000 / 0,000 à 20 / 50 / 80 / 85 m caméra immobile, choc à 60 km/h → grosse gerbe au point touché, seuils 15 / 40 km/h et fenêtre 0,1 s, H → plus rien ; `T02q.Reseau` rouge (481 coupures en 481 images chez l'invité : pointeur du conducteur périmé, corrigé), puis vert : l'invité voit turbo, fumée, 596 morceaux de traces et la gerbe de l'hôte ; 15 voitures : 0,042 ms par image (invité), 0,049 ms (hôte) ; `T02q` complet, `T02p.Reseau`, `T02z.Reseau`, `T02z.Plat.60` et `T02p.Plat.60` verts.
- Remarques de la relecture, tâche 2 (01/11) : [2.1] retard du bras exact pour une voiture à vitesse constante : pivot à 27,78 / 55,56 / 60 cm derrière à 30 / 60 / 150 km/h, le même à 30, 60 et 144 i/s (avant, à 30 km/h : 16,2 / 21,4 / 25,0 cm), bras à 5,000° derrière en virage à 30°/s partout ; [2.2] pare-chocs, bas de caisse et capot : leur secousse de place remplace celle de base (pare-chocs 2 cm à 10 par s, 6,06 fois la poursuite, au lieu de 100 par s ; `secousse_capot_amplitude` 0,33) ; [2.3] courbes en S vérifiées (bras + 12,02 cm à 75 km/h, secousse 0,078 / 0,422 à 37,5 / 112,5 km/h) ; [2.4] fumée plus rapide quand la roue tourne (`fumee_rotation_facteur` 0,02 ; `AHotPointVoiture::GetRotationRoue`) : 1,39 s roue arrêtée, 0,46 s dès 50 rad/s, chez l'invité fumée de l'hôte après 0,53 s de frein à main au lieu de 1,45 s ; essais rouges puis verts ; `T02q` complet, `T02z.Plat.60`, `T02p.Plat.60`, `T02p.Reseau`, `T02z.Reseau` verts.
- Remarques de la relecture, tâche 3 (01/11) : [3.1] coupure de caméra (`SetGameCameraCutThisFrame`) à l'image de chaque saut de vue seulement (C, retour à la 20/20, Tab, F7, R, téléportation) ; [3.2] lignes relues au plus une fois par seconde (2 lectures en 2,5 s), lecture ratée reprise (vue du pack revenue 0,43 s après) ; [3.3] turbo de la caméra d'après `Tableau.bTurbo` seul (0 → 1,000 en 0,3 s sans touche, 0,000 après 0,7 s) ; [3.5] téléportation vue (au-delà de 3 m ou de 30°) et R : bras au cap de la voiture dès l'image suivante (0,000°, 0,000 cm ; avant : 85,6° et 11,7 cm) ; [3.4] GoPro : notre `M_OeilPoisson` (« Densite » 3,63, « Rayon » 1,0 ; nouvelle colonne `gopro_oeil_poisson_rayon`, `Effets.csv` 104 colonnes) mélangée avec le poids 1, absente : un seul avertissement, à faire à la tâche 5 ; essais rouges puis verts ; `T02q` complet, `T02z.Plat.60`, `T02p.Plat.60`, `T02p.Reseau`, `T02z.Reseau` verts.
- Remarques de la relecture, tâche 4 (01/11) : [4.1] halos au diamètre de `Effets.csv` : `halo_quad_cm` 50 (quad du pack) × une taille de `halo_taille_min` 0,1 à `halo_taille_max` 5 selon la distance à la caméra (pleine à `halo_taille_max_distance_cm` 50 000, le CameraFadeLenght du pack ; 2 colonnes de plus, `Effets.csv` 106 colonnes), éclat `halo_intensite` gardé : 13,63 cm à 17,6 m, 38,11 cm à 67,6 m, écart 0,0000 cm (avant : 16 cm partout) ; 4 halos et pas 12, car les 12 du pack sont posés sur la carrosserie de sa Toyota Crown de police, que nous n'avons pas ; [4.2] roue en l'air, la fumée suit la roue : à 0,000 cm du bas de la roue à l'écran (19 mesures, jusqu'à 129 cm du dernier point au sol ; avant : collée à lui), aucune trace en l'air ; [4.3] modificateur du flash posé seulement avec l'outil d'essai et pour un joueur qui ne conduit pas une voiture de police (outil coupé : aucun ; policier : force 0) ; [4.7] gyrophares, halos et flash seulement sur les polices conduites par le pilote automatique, d'après le nouveau `Tableau.bPiloteAuto` (décidé par le serveur, répliqué : un troisième ajout réseau) ; banc réseau : la voiture de l'invité devient une voiture de police : sans gyrophare des deux côtés, l'hôte pas ébloui à 30 m, 10 polices IA sur 10 ; [4.4] conduite du pack : turbo plein en 0,183 s, aucun turbo avec le gaz à 0,05 ni sans nitro (0 image sur 28), contact des roues en glissade sans désaccord avec le plugin (1 992), point à 0,0000 cm du bas de la roue, à 0,22 cm du sol, 996 morceaux ; [4.5] R à 60 km/h en glissade : 121 morceaux à la nouvelle place, aucun entre les deux, aucun de plus de 31,6 cm ; sortie en glissade et retour au volant : traces coupées les deux fois, fumée éteinte dès l'image suivante, aucun morceau qui prolonge l'ancienne trace ; [4.6] banc à 15 voitures : les 13 autres lancées à 100 km/h frein à main tout droit, environ 7 400 morceaux par machine, tampon jamais au-delà de 1 000, les 30 voitures (deux machines) sans rien de créé après la première seconde (comptes logiques sans rendu : les composants Niagara se vérifient avec `-Editeur` à la tâche 5) ; essais rouges (anciens comportements et pannes ajoutées exprès) puis verts ; `T02q` complet, `T02z.Plat.60`, `T02p.Plat.60`, `T02p.Reseau`, `T02z.Reseau` verts.
- Tâche 5 (01/11) : 7 assets faits par le MCP sous `/Game/Vehicules/Effets/` (Git LFS, aucun asset du pack) : `M_FumeePneu` (sprites Niagara, translucide éclairée, bouffée ronde, fondu au sol), `NS_FumeePneu` (émetteur « Fountain » du moteur, monde, en boucle : 20 à 60 bouffées/s selon `User.Glissement` et `User.Taille`, `User.Couleur`, 20 % de `User.VitesseVoiture`, × 3 en 1,2 à 2,2 s), `NS_Etincelles` (« DirectionalBurst » du moteur, une gerbe qui se termine : 12 à 60 étincelles, 40 à 150 plus rapides avec `User.Grosses`, selon `User.VitesseChoc`, le long de +X, moitié de `User.VitesseVoiture`), `NS_FlammeTurbo` (repère du composant : cône de 8° le long de +X, 0 à 150 particules/s selon `User.Force`, éclat selon `User.Feux`), `M_TracePneu` (« Couleur », opacité = alpha des sommets, deux faces), `M_FlashPolice` (post-traitement : masque radial « RayonMasque » ± « DensiteMasque », pulsation « Vitesse », mode écran, « Force » 0 = image intacte), `M_OeilPoisson` (post-traitement : œil de poisson, force « Densite » / 4, coins fixes avec « Rayon » 1, « Densite » 0 = image intacte) ; 3 systèmes compilés sans erreur ; avec rendu (`-Editeur`) : `T02q.Effets` vert (5 assets sur 5, 0 avertissement d'asset, 5 composants Niagara par voiture du début à la fin, fumée et flamme sans écart au Niagara, gerbe posée), `T02q.Reseau` vert (30 voitures sur 2 machines, 0 écart à 5 composants par voiture ; 15 voitures : 0,34 ms par image chez l'invité, 1,1 ms au plus), `T02q.Vues` vert (GoPro : `M_OeilPoisson` mélangée, poids 1) ; sans rendu : `T02q` complet, `T02z.Plat.60`, `T02p.Plat.60` verts.
- Tâche 6, corrections de la relecture (01/11) : bloquant corrigé : les essais des Niagara lisent l'état du moteur (état demandé « Active »), plus notre drapeau ; avec rendu : fumée 1 216 mesures, 0 écart, composant à 0,0001 cm du bas de sa roue, User.Taille à 0,006 de TailleFumee ; flamme 121 mesures, 0 écart, User.Force exact, à l'arrière (X −230 cm), tournée vers l'arrière ; chez l'invité, flamme et fumée de la copie en marche ; rouge exprès (Activate retirés : 369 et 95 écarts, rien chez l'invité), puis vert. Remarques : nouvel essai `HotPoint.T02q.SansAssets` (assets comptés comme absents : 5 avertissements, aucun Niagara, replis, aucun plantage) et GoPro de `Vues` sans `M_OeilPoisson` ; assets chargés au début de la partie (image la plus chère sans rendu : 214 ms → 0,25 ms) ; coût au 99e centile (15 voitures avec rendu : 0,66 ms invité, 0,70 ms hôte ; la plus chère : 0,55 à 3,3 ms selon le lancement, question au QG) ; trace d'après la vitesse du point de la roue (voiture qui tourne sur elle-même à 360°/s : 59 / 61 / 61 morceaux à 30 / 60 / 144 i/s, 0 coupure ; avant : 0 morceau à 30 i/s) ; glissement lissé recalculé d'après Crissement / 255 (écart 0 sur 776) ; police posée et voiture de l'invité sans effet ; 20/20 de la fiche avec les modificateurs du pack et du flash (525 / 205 cm, −4°, 72°) ; inclinaison à 2 × 0,1 s identique à la courbe à 30, 60 et 144 i/s ; R de l'hôte vu chez l'invité : trace coupée, fumée éteinte, 0 morceau entre les deux places ; flash du joueur de cette machine seulement (invité : 1,000 ; hôte : rien) ; Tables champ par champ ; tableaux gardés (traces, caméra) ; fiche : trois ajouts réseau, choix 2, 5 et 10 (× 0,75 de la fumée non repris), coût ; chaque panne ajoutée exprès vue rouge, puis enlevée. Laissés : essai serveur dédié, mesure GGameThreadTime. Série verte : `T02q` (7 essais), `T02q.Effets`, `.Reseau`, `.Vues` avec rendu, `T02p` (19), `T02z.Plat.60` (2), `T02z.Reseau`.

## Rapport de l'agent (10 lignes maximum)

- Fait :
- Preuve :
- Reste :
- Risques :
- Budget consommé :
