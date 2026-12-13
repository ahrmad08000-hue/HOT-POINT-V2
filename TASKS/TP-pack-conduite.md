# TP — Pack de conduite (`D:\ingenering\PACK_CONDUITE`) : ce que chaque dossier apporte (12/12)

> Demande du créateur (relayée par la session chef, 12/12) : intégrer le pack, chaque voiture avec son réglage et son son, nitro et Blueprints pour améliorer la conduite. Fiche courte : état, preuves, reste à faire.

## Méthode

1. Liste du pack par noms, tailles et types seulement (aucune licence, lien, `.rar` ni recherche de provenance). L'original n'est pas touché.
2. Chaque dossier comparé à ce que le projet contient déjà (`grep` du nom du dossier dans `Data/`, `Source/`, `Plugins/`, `Tools/`, `TASKS/`), puis couverture mesurée par un script (voir Preuves).
3. Rien n'est changé dans le jeu s'il n'y a pas de manque : la conduite DriftVehicleKit est gelée à 20/20 (30/11).

Skills : aucun ouvert (aucun changement dans Unreal, le code ou les réglages pendant cette tâche).

## Constat : le pack est déjà intégré (sessions T02z, T02s, T02q, S1, S2, S17, d'octobre et novembre)

| Dossier du pack | Ce qu'il apporte au jeu | Où c'est dans le projet |
|---|---|---|
| `DriftVehicleKit_Host`, `PluginPackage` (code) | La conduite elle-même (physique, boîte, aides, IA du plugin) | `Plugins/DriftVehicleKit` (version du projet du 13/11, plus récente que le pack) |
| `DVKPresentation_Host` (code) | Caméras, gyrophares, son et visuel de la voiture | `Plugins/DVKPresentation` |
| `CARS` | Un préréglage par voiture (moteur, masse, pneus, géométrie) | `Plugins/DriftVehicleKit/DVK_CarPresets.csv` et `DVK_CarGeometry.csv` (92 voitures) |
| `CORRECTIFS_2026-11-02` | Corrections des préréglages, de l'écran turbo, de la prédiction | Déjà repris (cités dans `HotPointReglagesEffets.h`, `HotPointTurboEcran.h`, `HotPointPredictionVoiture.h`) |
| `vehicle_data` | Nombre de cylindres par voiture (son calculé) | `Data/VoitureDVK_Moteurs.csv` (92/92) |
| `SONS` | Voix enregistrée de chaque voiture jouable | 20 voix, `Data/SonsVoitures*.csv`, banques par `Tools/sons_voitures/` (commit b25fcd198) |
| `CAMERA_ET_SENSATIONS`, `PRESENTATION` | Caméra et sensations par voiture | `Data/CamerasVoitures.csv`, `Data/DVK/cameras_datatable.csv`, `Data/PresentationDVK.csv` |
| `DrivingData`, `docs` | Analyses de la physique (anti-dérapage P22b, solveur) | `Data/VoitureDVK.csv` (anti-dérapage F6, ABS, TCS) |
| `VOITURES`, `PEINTURES`, `TEXTURES` | Carrosseries, peintures, dégâts | `Content/Vehicules/Modeles3D` (64 voitures, fiche TC1), `Data/Peintures.csv`, `Data/DegatsVoitures.csv` |
| `FMOD` | Notes sur le son d'origine | Remplacé par notre mixeur (`HotPointSonVoitureMixeur.h`) |
| `BLUEPRINTS` | Texte des Blueprints | Les 9 « Nitro_Stage » (3 voitures) ne font que monter des pièces et allumer les phares : **aucun chiffre de nitro**. Rien à reprendre. |
| `GAMEPLAY_A` (pièces, réglages min/max, IA) | Pièces et personnalités d'IA | `Plugins/DriftVehicleKit/DVK_TuningParts.csv`, `DVK_AIPersonalities.csv` |
| `GAMEPLAY_B` (histoire, concession, épreuves, vibrations manette) | Surtout la campagne d'un autre jeu : hors de notre identité (gendarmes et voleurs) | Pas pris. Seule piste utile : vibrations de la manette (voir Reste à faire) |
| `UE_SYSTEMS`, `reference_code`, `reference_data`, `outils`, `INTERFACE` | Notes et outils d'analyse | Rien à mettre dans le jeu |
| `DVKGame_Host` (contenu `.uasset`) | Contenu d'un projet d'exemple | Pas pris en plus (voir Décisions) |

## Preuves (mesure du 12/12, script lancé sur les CSV du projet)

- Réglage propre : 92 préréglages, **20/20 jouables et 30/30 rares** ont leur ligne dans `DVK_CarPresets.csv`.
- Son propre : 20/20 jouables ont leur voix enregistrée (`SonsVoitures.csv`) ; les 30 rares et les 92 voitures du menu Tab ont le son calculé de leur moteur (cylindres de `VoitureDVK_Moteurs.csv`, 92/92 ; régime du préréglage).
- Nitro : celle du plugin, force doublée (`nitro_gain_couple` 0,70 dans `Data/VoitureDVK.csv`), essayée par le créateur le 12/11 (17/20).

## Décisions

1. **Aucun changement de la conduite** : elle est notée 20/20 ; le pack ne donne aucun chiffre de nitro de plus que celui déjà branché.
2. **Pas de nouvelle voix enregistrée pour les 30 rares** ni de nouveaux fichiers 3D ou sons pris dans le pack : je ne fais pas cette partie (les notes du pack disent que ces fichiers viennent d'un jeu du commerce). Les rares gardent le son calculé de leur moteur, déjà distinct par voiture.
3. **Pas d'essai réseau lancé** : rien n'a changé dans le jeu, et la file d'Unreal est tenue par la migration 5.9.

## Reste à faire (proposé, pas fait)

- Vibrations de la manette en voiture (chocs, dérapage, nitro), d'après le principe de `GCForceFeedbackDataAsset` : nouveau code, donc après la migration 5.9 ; ne touche pas aux chiffres de conduite.
- Rejouer en 5.9 les essais voiture (`HotPoint.T02p.Reseau`, `HotPoint.T02q.Reseau`, `HotPoint.SonsVoitures.Reseau`) quand la migration rend la file.

## `C:\Users\Ahramd\Desktop\MODELES_3D` (12/12, demande du créateur : « faire la même chose »)

- Liste : 7 dossiers (Echappements, Peintures, Pieces, Police, SONS_VEHICULE, TEXTURES, Vehicules), 12 809 fichiers, 5,3 Go : 7 584 `.wav`, 3 577 `.glb`, 1 642 `.png`.
- Comparaison par tailles avec le pack : `SONS_VEHICULE` = les 7 584 sons de `PACK_CONDUITE\SONS` (liste des tailles identique) ; `Peintures` = les 3 peintures du pack (à quelques octets près) ; `Pieces` et `Vehicules` portent les noms des voitures du pack.
- Correction : `Vehicules`, `Pieces`, `Police`, `TEXTURES`, `Echappements` ne sont pas des doubles du pack : c'est la source de la chaîne 3D des voitures (fiche TC1, `Tools/voitures_3d/`), déjà utilisée.
- Décision : rien de neuf pour le jeu. Ce qui sert est déjà dans le projet (voir le tableau plus haut) ; le reste est la partie du pack que je ne prends pas (décision 2). Aucun fichier copié, rien changé.

## Place libérée (12/12, accord du créateur « si tu en es sûr »)

- `MODELES_3D\SONS_VEHICULE` (1 Go) mis à la corbeille : double exact de `PACK_CONDUITE\SONS` (mêmes tailles) et de `MODELES_3D\Peintures`.
- Gardés : `PACK_CONDUITE` et le reste de `MODELES_3D`. Ce sont les seules sources pour refaire les banques de sons (`Tools/sons_voitures/`) et les voitures 3D (`Tools/voitures_3d/`), qui restent seulement sur ce PC (quota LFS) ; et il reste 410 Go libres sur C: et 434 Go sur D:.
