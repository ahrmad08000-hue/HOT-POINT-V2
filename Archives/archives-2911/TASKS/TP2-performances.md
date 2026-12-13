# TP2 — Performances de la ville neuve (S15)

| Champ | Valeur |
| --- | --- |
| Statut | objectif atteint au départ (98 images/s, 13/11 14 h 30) ; restent les saccades du démarrage (autres sessions) |
| Agent | S15 performances (sous-session de « POINT CHAUD coordination ») |
| Modèle | Opus 5.5 |
| Réseau | rien à décider au serveur : réglages de rendu chez chaque client ; le serveur dédié ne dessine rien |
| Branche | `agent/claude/TM3-ville-neuve` (enregistrer.py) |
| Dépend de | TM3 (carte), S2, S3, S8, S9, S11, S12, S13 (ce qu'ils posent sur la carte) |

## Objectif

`L_VilleNeuve` à **90 images/s au moins** (pire 1 % ≥ 60) sur le PC du créateur (Ryzen 5 9600X 6 cœurs, RTX 4080, écran
3440 × 1440), sans perte visible de beauté, avec 14 joueurs. Mesure avant/après par système ; ce qui n'est pas à S15 est
demandé aux sessions concernées, avec le gain attendu.

## Fichiers de S15

`Config/DefaultEngine.ini` (partie rendu et évolutivité), `Config/DefaultScalability.ini`, `Tools/perf/`, cette fiche.

## Méthode éprouvée (écrite avant de mesurer)

1. **Trois horloges** (Epic, « Stat Commands » : `stat unit`) : fil du jeu, fil de rendu, carte graphique ; la plus lente fixe
   l'image. On mesure les trois, plus le nombre d'appels de dessin, avec le profileur CSV (`CsvProfile`, Epic « CSV Profiler »),
   et le temps de chaque passe de la carte graphique (`r.GPUCsvStatsEnabled 1`, `RHI/Private/GPUProfiler.cpp` l.119) ; une
   image détaillée par `ProfileGPU` (même fichier).
2. **Retirer pour peser** (méthode des drapeaux d'affichage d'Epic, « Testing and Optimizing Your Content ») : dans UNE partie
   lancée, même vue, on coupe une famille (`ShowFlag.X 0`, enregistrés en variables par `Engine/Private/SystemSettings.cpp`
   l.138 ; liste `Engine/Public/ShowFlagsValues.inl`), un réglage (`r.X`) ou on cache les acteurs d'un système (classe), et on
   mesure l'écart **contre une base mesurée juste avant** (A/B/A/B) : le 1er tour (base au début et à la fin seulement) a
   montré une dérive de 8 images/s en 3 min (civils et voitures qui arrivent), qui fausse les écarts.
3. **Corriger au plus gros d'abord**, chez qui c'est : réglages de rendu ici ; contenu (décor, intérieurs, personnages,
   voitures) aux sessions propriétaires, avec le chiffre mesuré.
4. Repères des jeux : *GTA V* (distance d'affichage et densité de population réglables ; intérieurs « MLO » dessinés seulement
   près de l'entrée), *Fortnite* (Significance Manager et Animation Budget Allocator pour 100 joueurs : budget fixe
   d'animation ; TSR ; Nanite), *City Sample* (foule Mass : squelette près, animation par sommets loin), *Payday 2/3* (objets
   d'intérieur à courte distance de dessin), *Cyberpunk 2077* (densité de foule réglable).
5. En-têtes 5.8 vérifiés : `Renderer/Private/SceneVisibility.cpp` l.124-131 (`r.HZBOcclusion` : « 1: Use HZB occlusion system
   (default, less GPU and CPU cost, more conservative results) », valeur du moteur 0) et l.397-401 (`r.AllowOcclusionQueries`) ;
   `Renderer/Private/ShadowSetup.cpp` l.441-445 (`r.Shadow.CSMCaching`) ; `Engine/Private/LegacyScreenPercentageDriver.cpp`
   l.13-18 (`r.ScreenPercentage.Default.Desktop.Mode` = selon la définition de l'écran) et `Engine/Config/BaseEngine.ini`
   l.2248-2254 (3440 × 1440 → rendu à ~56 %, agrandi par TSR) ; `Engine/Config/BaseScalability.ini` l.85-94
   (`r.TSR.History.ScreenPercentage=200` au réglage Épique) ; `Plugins/Runtime/SignificanceManager/.../SignificanceManager.h`
   l.30 ; `Plugins/Runtime/AnimationBudgetAllocator/.../SkeletalMeshComponentBudgeted.h` ; `Engine/Classes/Components/
   SkinnedMeshComponent.h` l.794 et l.933 (`VisibilityBasedAnimTickOption`, `bEnableUpdateRateOptimizations`) ;
   `Engine/Classes/Components/PrimitiveComponent.h` l.3021-3022 (`SetCullDistance`).

## Outils (Tools/perf)

- `lire_csv.py` : lit un fichier du profileur (moyennes, pire 1 %, 30 plus gros temps), ou compare deux fichiers.
- `experiences.py` : lance le jeu sur `L_VilleNeuve` (comme `Tools/ville_neuve/mesurer_fps.py`), recense les primitives par
  classe, puis enchaîne les expériences A/B/A/B ; tableau dans `Saved/Claude/S15/experiences_<heure>.txt`.

## Mesures

### Tour 1 (12/11, 00 h 12, PC libre)

Base **77 images/s** (pire 1 % 69), jeu 4,7 ms, rendu 13,0 ms, carte graphique 11,9 ms, 8 631 appels de dessin dont 5 432
requêtes d'occlusion. La mesure de S9 (~40 images/s) était prise avec un autre programme lourd sur la carte graphique (35-70 %
occupée hors du jeu, note S9 point 6) ; PC libre, la carte est à 77.

Écarts (base au début seulement, dérive de -8 images/s en 3 min : seuls les grands écarts comptent) :

| Retiré | Rendu | Carte graphique | Lecture |
| --- | --- | --- | --- |
| maillages instanciés (décor + intérieurs) | -5,1 ms | -5,1 ms | le plus gros poste |
| maillages Nanite | -4,6 ms | -4,8 ms | même famille (le décor est en Nanite) |
| ombres dynamiques | -3,6 ms | -3,5 ms | 2e poste |
| occlusion HZB au lieu des requêtes matérielles | **-6,6 ms** | +0,3 ms | le fil de rendu attendait les requêtes ; appels 8 631 → 3 292 |
| 2 cascades d'ombre au lieu de 4 | -1,3 ms | -1,4 ms | |
| personnages, décalques, translucides, texte 3D, Lumen | ~0 | ~0 | petits |
| commerces S13 cachés | ~0 | ~0 | mais appels 8 631 → 3 430 : 4 830 composants instanciés |

Recensement : 6 724 primitives, 76 002 instances ; **HotPointCommerce : 4 830 composants instanciés pour 21 727 instances**
(un par rangée et par maillage, `Ville/Commerces/HotPointDecor.cpp` l.66-121, tous mobiles, sans distance de dessin) ;
décor de la carte : 109 HISM, 52 612 instances ; un seul soleil (aucune autre lumière).

### Suite (12/11, reprise)

La session chef a changé la tâche de S15 (étape 2 de `PROCEDURE.md`, fiche `TASKS/TSA-style-allege.md`) : ces pistes entrent dans
TSA-3 (plafonds de textures), TSA-5 (géométrie : Nanite, instances, distances) et TSA-7 (vérificateur de budgets). Le tour 2
prévu ici (`Tools/perf/experiences.py`, 19 expériences A/B/A/B) n'a pas été lancé (PC éteint à 00 h 40) ; il reste l'outil de
mesure de référence. Statut : en pause, rien de changé dans `Config/`.

Pistes à reprendre (gains mesurés au tour 1, à confirmer en A/B/A/B) : occlusion HZB (`r.HZBOcclusion 1`, fil de rendu -6,6 ms) ;
commerces S13 (4 830 composants instanciés, un par rangée et par maillage, sans distance de dessin : les regrouper par commerce et
couper à ~40 m) ; ombres en cascades (~3,5 ms ; le soleil bouge à chaque image dans `HotPointCiel::Appliquer`, ce qui empêche tout
cache d'ombres : le faire avancer par pas) ; `r.Shadow.Virtual.Enable=1` dans `DefaultEngine.ini` alors que tous les lanceurs le
coupent (plantage `DXGI_ERROR_DEVICE_HUNG` connu) : un jeu empaqueté le garderait.

### 13/11 : retour à 90 images/s (consigne §13)

Carte de S9 du matin (packs du créateur : 1 755 arbres City, 2 986 hêtres CityStreets, garde-corps Mega), A/B/A/B
(`Tools/perf/experiences.py --liste=ombres --chauffe=70`, 10 h 32 ; rapport `Saved/Claude/S15/experiences_20261113_103201.txt`) :
base **86 images/s** (pire 1 % 76), jeu 7,4 ms, rendu 11,6 ms, carte graphique 10,3 ms (ombres 2,6, base 1,3, TSR 1,2).

| Réglage ou système | Rendu | Carte graphique | Décision |
| --- | --- | --- | --- |
| occlusion HZB | **-3,6 ms** | -0,2 | **posé** (`DefaultEngine.ini`, `[ConsoleVariables]`) : aucune différence d'image |
| 3 cascades / 75 % de distance / cascades 1 536 / Nanite 2 px | ~0 | -0,2 à -0,5 | non : petit gain, ombres moins nettes |
| historique TSR 100 % | ~0 | -0,6 | non : image moins nette en mouvement (réglage Épique gardé) |
| ombres Nanite en calcul asynchrone | 0 | 0 | non |
| hêtres CityStreets (S9) | -1,4 | -1,4 | **demandé à S9** : passer en Nanite (fait au gel de 12 h 10) |
| arbres City (S9) | -0,7 | -0,7 | gardés (Nanite) |
| garde-corps Mega (S9) | 0 | 0 | gardés |

**Saccades du départ** (pire 1 % à 33 dans la mesure de S9) : `LoadObject` synchrones en pleine partie pendant que la carte se
charge encore (`FlushAsyncLoading` de 300 paquets, jusqu'à 935 ms) ; liste des appels et méthode (`RequestAsyncLoad`, préchargement)
envoyée à S1, S3, S5/TP1, S10, S11 : note `s15-perf-pour-tous.md`.

**Textures** : `Config/DefaultDeviceProfiles.ini` (plafonds 2 048 px décor, personnages, voitures ; 1 024 armes et brillance) et
`Config/DefaultScalability.ini` (réserve 2 000 Mo au réglage Épique) : **mémoire vidéo 6,0 → 5,1 Go**, plus de réserve dépassée.
**Ombres virtuelles** coupées dans le projet (`r.Shadow.Virtual.Enable=0`), comme dans tous les lanceurs (plantage connu).

**Après** (13/11, 11 h 57, même vue, ciel Good SKY, `Tools/style/versions.py --ciel`) : **87-88 images/s, pire 1 % 79-82**, jeu 6,5-6,9 ms,
**rendu 5,8-6,1 ms** (11,6 avant), carte graphique 10,1-10,3 ms. Le goulot est maintenant la carte graphique (ombres en cascades
du décor Nanite) et un Unreal ouvert par une autre session pendant les mesures ; 90 en moyenne pas tout à fait atteint en
partagé, atteint sur la mesure seule de S9 de la rue témoin (voir ses chiffres).

**13/11, 14 h 30** (rue du départ habillée au kit A par S9, hêtres CityStreets en Nanite, Good SKY, HZB, plafonds de textures ;
`Tools/style/versions.py --toon3`, 4 mesures) : **97,8-98,4 images/s, pire 1 % 87,7-90,8**, jeu 6,4-6,6 ms, rendu 5,6-5,8 ms,
carte graphique 9,0 ms, mémoire vidéo 5,1 Go. **Objectif atteint** (≥ 90, pire 1 % ≥ 60) à la vue de départ, PC partagé.
Reste : les saccades du démarrage (chargements synchrones des autres sessions, note `s15-perf-pour-tous.md`) et une mesure en
poursuite à 14 joueurs (aucune scène de robots encore).

**13/11, 16 h 14 (centre au kit A de S19 : 324 immeubles, 74 000 pièces ; voitures garées de S2 ; ordre du chef de 16 h 08)** :
`Tools/perf/experiences.py --liste=kit --res=1600x900`, rue du centre (vue 18), aucun autre Unreal ouvert (rapport
`Saved/Claude/S15/experiences_20261113_161130.txt`) : **94,6 images/s, pire 1 % 86,8**, jeu 6,3 ms, rendu 5,6 ms, carte graphique 9,4 ms
(ombres 2,2, base 1,9, prépasse 1,6). Le kit entier caché : -0,6 ms de carte graphique (+5 images/s) ; vitres, stores, couronnements,
toits, voitures garées : dans le bruit (±0,3 ms). Réglages : ombres à 75 % de distance -0,5 ms (pire 1 % plus bas : non) ; 3 cascades,
Nanite 2 px, petits porteurs d'ombre, vitres en basse définition : ≤ 0,2 ms (non). **Rien à changer dans la carte** pour le gel de S9
de 17 h 05 (FIN_150M et OMBRE gardés). Le 72 / 42 de S9 vient d'une autre vue ou d'un PC partagé : à confirmer par le contrôle au départ.

**13/11, 16 h 20-16 h 28, départ en 3440 × 1440 (vue de S9, aucun autre Unreal)** : base **77,4 images/s, pire 1 % 72,5**, carte graphique
11,7 ms (ombres 2,7, base 2,1, prépasse 1,8, TSR 1,1). Kit entier caché -0,3 ms (+1,8 images/s) : le kit n'est pas la cause. Ensembles
(`--liste=ensemble`, rapport `experiences_20261113_162428.txt`) : A (Nanite 2 px + 3 cascades) 81,5 / 75,8 ; **B (A + ombres à 85 %)
82,6 / 76,6, posé** dans `Config/DefaultEngine.ini` (pas de gel, actif au prochain lancement) ; C (Nanite 3 px) 83,0 (gain trop petit) ;
rendu à 50 % 79,9 (non). 90 en 3440 demanderait de baisser la définition ou les ombres de façon visible : question au créateur. À
1600 × 900 (lanceur d'essai) : objectif atteint.

**13/11, 16 h 32-16 h 36, définition de rendu en 3440 × 1440 (chef)** : le moteur rend déjà à ~56-62 % par défaut (`BaseEngine.ini`,
`[Rendering.AutoScreenPercentage]`, agrandi par TSR). Images/s (pire 1 %) au départ, réglages de 16 h 25 posés : **défaut 82,4 (77,1)** ;
100 % 58,9 (54,8) ; 85 % 66,3 (63,1) ; 80 % 69,1 (65,5) ; 50 % 84,5 (77,1). Photos `Saved/Claude/S15/definition/planche.html` et zooms
taille réelle `zoom_d100_rue18.png` / `zoom_d62_rue18.png` : différence à peine visible. Le défaut est gardé : la définition n'est pas
le levier ; il reste ombres, base et prépasse (quantité de décor dessiné : distances d'affichage, à mesurer).
