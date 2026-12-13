# T02p — Conduite de poursuite (conduite neuve, police contre bandits)

| Champ | Valeur |
| --- | --- |
| Statut | essais du 12/11 : **17/20**, puis « virages vraiment mieux, turbo trop enfantin, un vrai drift » ; S17 2e tour (13/11, Fable 5.2) : virages plus courts, vrai drift tenu au gaz, turbo réaliste faits, mesurés, photographiés ; **EN PAUSE (13/11)** ; à la reprise : 3 points à vérifier sur capture (bloc « PAUSE 13/11 »), puis **essai du créateur** (`Tools\Essayer_poursuite.bat`) |
| Agent | Claude Code d'Ahrmad, session conduite ; sous-agents (lecture, écriture du code tâche par tâche, relecture) |
| Modèle | Opus 5.5 |
| Réseau | le serveur calcule seul la voiture (touches du conducteur envoyées au serveur, comme aujourd'hui) ; le serveur décide des chocs, du « moteur cassé », des IA d'essai. Bancs réseau : `HotPoint.T02p.Reseau` (nouveau) et `HotPoint.T02z.Reseau` (la conduite du pack, toujours là) |
| Branche | `agent/claude/T02p-conduite-poursuite` (partie de `agent/claude/T02z-base-blanche`, qui contient tout `main`) |
| Dépend de | T02z (la voiture `AHotPointVoiture`, le tour d'essai, la caméra 20/20) |
| Budget prévu | grosse tâche (2 sessions) |

## Objectif

Le créateur conduit dans `L_Ville` (City Streets agrandie) une voiture **dont la conduite est neuve, écrite par nous, pensée pour les poursuites** : très rapide, qui tourne très vite, sans glissade non demandée, stable dans les chocs. Une touche appelle des **voitures de police IA** qui le prennent en chasse ; une autre lance un **bandit IA** qui fuit et qu'il poursuit (outil d'essai, jamais dans le jeu livré). Il donne une note sur 20 et une phrase pour la conduite, et une pour la poursuite.

## Messages du créateur (31/10, soir)

- « Dans ce dossier (`Tools`) tu dois construire le jeu qui est dans `D:\ingenering\PACK_CONDUITE`, d'une manière différente, et si possible trouver des améliorations ou des changements. Cette conduite va servir à créer des courses-poursuites entre policier et bandit. »
- Forme choisie : « dans Unreal, via la connexion MCP ; la carte se trouve ici : `D:\Hot Point\City Streets - Modular Pack` » (c'est déjà `L_Ville` : le pack copié dans `Content/CityStreets/` et agrandi le 24/10).
- Poursuivants IA : « Oui, police et bandit ». Plan (façon 1, puis A, B, C, D) : « Oui, vas-y ». Éditeur : « Oui, l'éditeur est à toi » (cette session ouvre, ferme, compile et relance Unreal elle-même ; aucune autre session ne s'en sert pendant ce travail).

## Ce qui n'est pas fait, et pourquoi

Pas de refonte du jeu d'origine du pack, et rien de ses voitures 3D, sons, cartes ou textures (même limite que T02z, choix 9) : `AUTORISATION.md`, complété le 31/10 à 19 h 34, ne nomme toujours pas qui donne l'autorisation, et le pack dit lui-même que ces fichiers ont été tirés de l'archive chiffrée du jeu d'origine. **Aucune formule ni table du pack n'est recopiée** : le code est écrit par nous ; les mesures du pack servent seulement de leçons (ce qui ne marche pas, ci-dessous).

## Ce que le pack nous a appris (lecture du 31/10, 5 sous-agents en lecture seule)

| Défaut de la conduite du pack | Cause | Ce que fait la conduite neuve |
| --- | --- | --- |
| Glissade différente selon les images/s (66° à 30 i/s, 32° à 60 i/s, même essai) | calcul une fois par image | tout au pas fixe de la physique (60 par seconde), aucune dépendance aux images |
| Tête-à-queue à 120 km/h en accélérant en braquant (essai 1 : « glisse trop ») | le patinage tue l'accroche latérale de l'arrière ; une « aide » pousse dans la glissade | l'accroche latérale passe avant la poussée (cercle d'adhérence) : le patinage ne fait jamais partir l'arrière |
| Volant lent (0,37 s pour 90 %) | deux lissages empilés | un seul limiteur : à fond en 0,12 s à basse vitesse |
| Nitro inutile avant la 4e | multiplicateur de couple repris par l'antipatinage | turbo = +30 % de poussée et de vitesse de pointe, à toutes les vitesses |
| À-coups sur les bordures | une roue = un rayon fin, amortisseur calculé par différence | roue = sphère de son rayon, amortisseur sur la vitesse réelle du point |
| Petit bond après la touche R | mémoire de l'amortisseur périmée | remise à zéro complète de l'état à chaque téléportation |
| Pas de vraie IA de poursuite (ses « policiers » sont des pilotes de course sur une ligne) | — | une IA à nous, qui appuie sur les mêmes touches qu'un joueur, avec la même voiture (aucune triche d'adhérence) |
| Le joueur invité sent environ 0,15 s de retard (aujourd'hui dans POINT CHAUD) | mouvement suivi sans prédiction | pas dans cette tâche : la conduite est écrite pour que ce soit possible ensuite (tâche à part) |

## Les choix (expliqués)

1. **Façon 1 (choisie par le créateur)** : notre propre « cerveau de conduite », posé sur le corps physique d'Unreal. Unreal gère les chocs, les sauts, les voitures qui se percutent ; nos règles décident comment elle accélère, tourne, colle et se rattrape. Écartées : une voiture « sur rails » (chocs et sauts faux), les voitures Chaos d'Unreal (déjà essayées et retirées en octobre).
2. **Le cœur : une vitesse de rotation visée.** Le volant donne une vitesse de rotation visée, jamais plus que ce que l'adhérence permet à cette vitesse (`adherence_lat_g` qui monte de 50 à 200 km/h) ; un couple suit cette rotation. L'accroche latérale, appliquée au centre de la voiture, ramène la trajectoire vers le nez, plafonnée par l'adhérence. Résultat : au gaz seul, elle colle et garde sa vitesse ; une glissade n'arrive que si on la demande (frein à main) ; un choc qui la fait tourner est freiné par le même couple (elle garde son cap).
3. **Pas de boîte de vitesses physique** (le créateur, 31/10 : « pas de boîte de vitesses ») : une poussée qui suit la puissance, coupée en douceur à la vitesse de pointe ; rapport et régime sont seulement calculés pour le son et le tableau de bord.
4. **Frein à main** : accroche latérale réduite (×0,35), rotation permise jusqu'à 110°/s, angle de glisse plafonné vers 45° ; lâché, l'accroche revient en 0,25 s et la voiture sort dans l'axe de son nez.
5. **En l'air** : elle se remet à plat d'elle-même ; **sur le toit plus de 2 s** à l'arrêt : remise sur ses roues sur place (règle de la réserve, `GAME_DESIGN.md` §16).
6. **La conduite du pack reste**, derrière une touche, pour comparer (permis : `CLAUDE.md`, « plusieurs versions côte à côte, une touche pour passer de l'une à l'autre ») ; les essais `HotPoint.T02z.*` la choisissent eux-mêmes et restent verts.
7. **Pour les poursuites, dans la voiture** (points d'accroche des tâches d'Ibrahim, sans toucher à ses dossiers) : un choc mesuré par le serveur (vitesse relative, point, autre voiture), un interrupteur « moteur cassé », le type de voiture (ligne de `Data/Vehicules.csv`), une voiture coincée qui ne patine pas au-dessus de 5 km/h.
8. **IA d'essai** : un composant qui écrit les touches de la voiture (`FHotPointEntreesVoiture`, comme le clavier) sur le serveur ; deux comportements, **poursuivre** (suivre, couper la route, percuter) et **fuir** ; une grille des rues de `L_Ville` (où l'on peut rouler) pour trouver son chemin ; actif seulement avec le tour d'essai (`-HotPointParcours`).
9. **Caméra 20/20 inchangée** ; aucun effet ne déplace la caméra.

## Chiffres visés (départ ; réglés ensuite d'après la note du créateur, `Data/ConduitePoursuite.csv`)

| Mesure | Visé |
| --- | --- |
| 0 à 100 km/h | 3,5 s (± 0,4) |
| Vitesse de pointe | 240 km/h (± 10), atteinte en moins de 25 s ; turbo : +30 % |
| Turbo | jauge vide en 5 s, pleine en 10 s (`GAME_DESIGN.md` §16) ; marche dès la 1re |
| Volant | à fond en 0,12 s à basse vitesse ; inversion gauche-droite en 0,14 s |
| Virage à 60 km/h volant à fond | rayon ≤ 25 m |
| 120 km/h, gaz et volant à fond 3 s | glisse ≤ 15°, aucun tête-à-queue, garde ≥ 90 km/h |
| Frein à main à 70 km/h | tourne de 80° ou plus en 1,5 s au plus ; glisse ≤ 50° ; redressée (glisse < 5°) 1,2 s après l'avoir lâché |
| Bordure de 15 cm à 150 km/h | 4 roues reposées en 0,5 s, pas de tonneau |
| Choc de côté à 50 km/h | cap changé de 45° au plus, rotation arrêtée en 1,5 s |
| Mêmes chiffres à 30, 60 et 144 images/s | écarts < 2 % |

## Fichiers autorisés

- `Source/HotPoint/Vehicles/Voiture/` (nouveaux `HotPointConduitePoursuite.*`, `HotPointReglagesPoursuite.h` ; `HotPointVoiture.*`, `HotPointTourEssai.*` modifiés), `Source/HotPoint/Vehicles/Poursuite/` (nouveau : IA d'essai, grille des rues), `Source/HotPoint/Tests/HotPointT02pTest.cpp` (nouveau), `Source/HotPoint/Tests/HotPointT02zTest.cpp` (seulement : choisir la conduite du pack au départ de ses essais).
- `Data/ConduitePoursuite.csv`, `Data/PiloteIA.csv`, la grille des rues de `L_Ville` (fichier généré).
- `Tools/Essayer_poursuite.bat`, `Tools/poursuite/` (outil qui fabrique la grille des rues).
- Cette fiche, `TASKS/_JOURNAL.md`, `Docs/Licences/LISTE.md`.

## Fichiers interdits

- Tout `.uasset` / `.umap` envoyé dans Git ; `L_Ville` n'est **pas** modifiée (tout est posé par le code au lancement) ; les dossiers d'Ibrahim (`Core/`, `Weapons/`, `Police/`, `Net/`, `UI/`, `Vehicles/Degats/`, `Vehicles/Sirene/`) ; `Plugins/DriftVehicleKit/` ; les documents de règles ; dans `D:\ingenering`, rien n'est modifié ni copié.

---

# Plan de Claude Code (plan d'exécution, 31/10)

> Pour les agents : exécuter tâche par tâche, dans l'ordre (elles partagent la compilation et `AHotPointVoiture`). Cases `- [ ]` à cocher. Superpowers : plan écrit ici (règle `AGENTS.md` §9). Compilation et essais par cette session (le créateur : « l'éditeur est à toi », 31/10).

**But** : une conduite neuve pour `AHotPointVoiture`, au pas fixe de la physique sur le serveur, choisie par défaut (la conduite du pack derrière F7), plus des IA d'essai qui poursuivent ou fuient dans `L_Ville`.

**Architecture** : un calcul pur `FHotPointConduitePoursuite` (aucun `UObject`, testable sans monde) reçoit l'état du corps, les touches et 4 sondes de sol, et rend une force et un couple ; `AHotPointVoiture::SimulerPas` l'appelle à la place du pas du plugin quand le mode est « poursuite ». Les IA d'essai sont des calculs purs (`FHotPointPiloteIA`, `FHotPointSuiviChemin`, `FHotPointRuesVille`) menés par un sous-système serveur `UHotPointPoursuiteEssai`, qui écrit les touches des voitures IA (`DefinirEntrees`).

**Outils** : Unreal 5.8 C++ (module `HotPoint`), Chaos (pas asynchrone fixe 60 Hz, `Config/DefaultEngine.ini` : `bTickPhysicsAsync=True`, `AsyncFixedTimeStepSize=0.016667`), Automation Test Framework, Python 3 sans bibliothèque (`python -I`) pour l'outil de `Tools/`.

**Spec** : les sections au-dessus de cette fiche (« Les choix », « Chiffres visés »).

## Contraintes générales (valent pour chaque tâche)

- Compilation : `& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" HotPointEditor Win64 Development "D:\Hot Point\HotPoint\HotPoint.uproject" -WaitMutex` (Unreal fermé) ; code 0 exigé.
- Essais : `powershell -File Tools\lancer_tests.ps1 -Filtre "<filtre>" -Dossier "Saved\Claude\T02p\<nom>" -Motif "T02p "` (Unreal fermé ; une variante à la fois pour rester sous 10 min, ou en arrière-plan) ; **réussite lue dans le journal** (`Result={Fail}` absent, `rapport_tests/index.json` « failed » = 0), jamais d'après le code de sortie (toujours 0).
- Le serveur décide : tout calcul de conduite, de choc, de « moteur cassé » et d'IA a lieu là où `HasAuthority()` ; les copies des joueurs ne font que les ressorts.
- Aucun chiffre de réglage écrit dans le code : `Data/ConduitePoursuite.csv` (ligne `DEFAUT`) et `Data/PiloteIA.csv` (lignes `POLICE`, `BANDIT`) ; colonnes en minuscules avec l'unité dans le nom ; nombres seulement (pas de texte entre guillemets).
- Les tables ne se lisent jamais dans `AsyncPhysicsTickActor` : copie de la ligne sur le fil du jeu (début de partie, puis relue toutes les 0,5 s dans l'éditeur), le pas utilise la copie.
- Caméra 20/20 intouchée (`UHotPointCameraVoiture`) ; `GetSolSousCentreLocal()` reste (0, 0, −55) et la boîte reste centrée à 55 cm du sol.
- Un essai n'écrit jamais de `.uasset`, de `.umap` ni de CSV de `Data/` ; mesures dans `Saved/Claude/T02p/`.
- Noms uniques dans `HotPointT02pTest.cpp` (préfixe `HotPointT02p` / `FHotPointT02p`) : la compilation « unity » mélange les fichiers d'essai.
- Toute classe ou fonction Unreal nouvelle : vérifiée dans les en-têtes 5.8, chemin et ligne notés dans le rapport.
- Commits petits, en français, chemins précis (`git add <chemins>`, jamais `-A`), terminés par `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Points de vigilance (ce qu'aucun essai ne couvre d'office ; chaque ligne a son essai dans la tâche indiquée)

1. **Changer de conduite en roulant (F7 à 150 km/h)** : la voiture ne doit ni sauter ni partir en tonneau ; l'état de l'autre conduite est remis à zéro, la vitesse est gardée. → Tâche 3, étape « bascule ».
2. **Voiture garée sur une pente, personne au volant** : elle ne descend pas toute seule et ne tremble pas. → Tâche 4, étape « garée en pente ».
3. **Touche R ou téléportation pendant une glissade au frein à main** : aucun bond, glisse remise à 0. → Tâche 4, étape « R en glissade ».
4. **Une IA coincée contre un mur ou dans une voiture** : elle recule et repart, jamais de blocage de plus de 6 s ; jamais de téléportation sous les yeux du joueur. → Tâche 7, essai `Poursuite.Coincee`.
5. **Le joueur invité change de conduite (F7) ou appelle la police** : rien ne se passe chez lui (outil du serveur seulement), et sa voiture suit le mode du serveur. → Tâche 8, étape « mode répliqué ».

---

### Tâche 1 : les réglages (`Data/ConduitePoursuite.csv`, `Data/PiloteIA.csv`)

**Fichiers**
- Créer : `Source/HotPoint/Vehicles/Voiture/HotPointReglagesPoursuite.h` (deux structures de ligne `FTableRowBase`) et `.cpp` (deux accès, modèle `Data/HotPointTableJoueur.*`) ; `Data/ConduitePoursuite.csv` ; `Data/PiloteIA.csv`.
- Essai : `Source/HotPoint/Tests/HotPointT02pTest.cpp` (créé ici).

**Interfaces fournies**
- `USTRUCT() struct FHotPointLigneConduitePoursuite : FTableRowBase` — champs `float` (et `int32` pour `rapports`, `cylindres` ; `bool` pour `mode_pack_au_depart`), valeurs par défaut = la ligne `DEFAUT` :

| Groupe | Colonnes (= champs) et valeur `DEFAUT` |
| --- | --- |
| Corps | `masse_kg` 1300 · `echelle_inertie` 1.0 · `centre_masse_bas_cm` 15 · `demi_longueur_cm` 230 · `demi_largeur_cm` 92 · `demi_hauteur_cm` 30 |
| Roues | `demi_empattement_cm` 135 · `demi_voie_cm` 80 · `rayon_roue_cm` 34 · `rayon_sonde_cm` 18 · `longueur_ressort_cm` 32 · `debattement_cm` 22 · `raideur_n_m` 29000 · `amortissement_n_s_m` 3000 · `anti_roulis_n_m` 12000 (`hauteur_force` 0.85 retirée à la relecture finale du 01/11 : sans effet) |
| Moteur | `vitesse_max_kmh` 240 · `coupure_pointe_part` 0.05 (ajoutée à la relecture finale du 01/11 : la poussée s'éteint sur cette part de la pointe ; était écrite dans le code) · `acceleration_depart_g` 0.95 · `puissance_kw` 270 · `trainee_n_m2_s2` 0.30 · `frein_moteur_g` 0.05 · `frein_g` 1.2 · `adherence_long_g` 1.4 · `marche_arriere_max_kmh` 40 · `marche_arriere_delai_s` 0.15 |
| Virage | `adherence_lat_g_50` 1.30 · `adherence_lat_g_200` 1.60 · `reponse_laterale_par_s` 15 · `braquage_lent_deg` 36 · `braquage_rapide_deg` 7 · `lacet_reactivite_par_s` 12 · `lacet_couple_max_rad_s2` 9 · `roulis_tangage_max_rad_s` 2.5 |
| Volant | `volant_entree_lent_s` 0.12 · `volant_entree_rapide_s` 0.20 · `volant_retour_s` 0.10 · `volant_inversion_s` 0.14 |
| Frein à main | `frein_main_adherence` 0.35 · `frein_main_decel_g` 0.45 · `frein_main_lacet_deg_s` 110 · `glisse_max_deg` 45 · `frein_main_retour_s` 0.25 |
| Turbo | `turbo_bonus_pct` 30 · `turbo_vidage_s` 5 · `turbo_recharge_s` 10 · `turbo_minimum_pct` 10 |
| En l'air | `air_redressement_par_s` 3 · `air_lacet_part` 0.25 (ajoutée à la relecture finale : part du couple de lacet du sol permise en l'air ; était écrite dans le code) · `remise_sur_roues_s` 2 |
| Son, tableau | `rapports` 6 · `regime_ralenti_rpm` 900 · `regime_max_rpm` 7000 · `cylindres` 8 |
| Mode | `mode_pack_au_depart` 0 |

- `USTRUCT() struct FHotPointLignePiloteIA : FTableRowBase` — `anticipation_s` 0.8 · `anticipation_min_m` 10 · `anticipation_max_m` 45 · `marge_adherence` 0.85 · `prediction_cible_s` 1.0 · `distance_directe_m` 35 · `distance_percuter_m` 18 · `replanif_s` 1.0 · `fuite_distance_min_m` 150 · `coince_s` 1.5 · `recul_s` 1.2 · `bloque_teleport_s` 6 · `turbo_au_dela_m` 40 · `vitesse_max_kmh` 230. Lignes `POLICE` et `BANDIT` (BANDIT : `replanif_s` 2.5, `distance_percuter_m` 0, `prediction_cible_s` 0). Ajoutés à la relecture finale (01/11), chiffres jusque-là écrits dans `HotPointPiloteIA.cpp`, mêmes valeurs dans les deux lignes : `decalage_rang_largeurs` 1.5 · `arret_contre_m` 1 · `arret_pedales_m` 1.5 · `freinage_arret_part` 0.5 · `but_atteint_m` 20 · `degage_m` 8.
- `namespace HotPointTableConduitePoursuite { FName NomLigne(); bool Trouver(FHotPointLigneConduitePoursuite&); FString CheminCsv(); }` ; `namespace HotPointTablePiloteIA { bool Trouver(FName Ligne, FHotPointLignePiloteIA&); FString CheminCsv(); }`. Tables `FHotPointTableCsv` aux chemins `/Game/Donnees/DT_ConduitePoursuite` et `/Game/Donnees/DT_PiloteIA` (assets **pas** créés dans cette tâche : l'éditeur lit le CSV ; jeu empaqueté = point à suivre, comme les tables du pack). **Ne pas** les ajouter à `HotPointTablesJeu::Toutes()` (sinon `HotPoint.T03.Livrees` exige l'asset).

- [x] **Étape 1 — essai qui échoue** : `HotPoint.T02p.Tables` (`IMPLEMENT_SIMPLE_AUTOMATION_TEST`, `EditorContext | ProductFilter`) : `TestTrue("DEFAUT existe", HotPointTableConduitePoursuite::Trouver(L))` ; `TestEqual(L.masse_kg, 1300.f)` ; `TestEqual(L.turbo_vidage_s, 5.f)` ; `TestEqual(L.turbo_recharge_s, 10.f)` ; POLICE et BANDIT existent dans `PiloteIA` ; chaque CSV relu par `CreateTableFromCSVString` donne **0 problème** et ses colonnes = les champs de la structure (comparaison d'ensembles par `TFieldIterator<FProperty>`, modèle `HotPointT03Test.cpp:88-101`).
- [x] **Étape 2** : compiler, lancer `HotPoint.T02p.Tables` : rouge (structures absentes).
- [x] **Étape 3** : écrire les deux structures, les deux CSV, les accès.
- [x] **Étape 4** : compiler (code 0), `HotPoint.T02p.Tables` vert.
- [x] **Étape 5** : commit « T02p : réglages de la conduite de poursuite et des IA d'essai (CSV) ».

### Tâche 2 : le calcul de la conduite (`FHotPointConduitePoursuite`)

**Fichiers**
- Créer : `Source/HotPoint/Vehicles/Voiture/HotPointConduitePoursuite.h/.cpp`.
- Essai : `HotPointT02pTest.cpp` (essais `Logique.*`, sans monde).

**Interfaces fournies** (repère Unreal : X avant, Y droite, Z haut ; monde en cm ; calcul interne en mètres, newtons ; conversion à la sortie : force ×100 → kg·cm/s², couple ×10 000 → kg·cm²/s²)
- `struct FHotPointSolRoue { bool bTouche = false; float DistanceCm = 0.f; FVector NormaleMonde = FVector::UpVector; FVector PointMonde = FVector::ZeroVector; };` — distance parcourue par le centre de la sphère de sonde depuis l'attache.
- `struct FHotPointCorpsPoursuite { FTransform Transform; FVector VitesseCmS; FVector VitesseAngulaireRadS; FVector CentreMasseMonde; float MasseKg; FVector InertieLocaleKgCm2; };` + `FVector VitesseAuPoint(const FVector& PointMonde) const`.
- `struct FHotPointCommandePoursuite { FVector Force = FVector::ZeroVector; FVector Couple = FVector::ZeroVector; bool bRemettreSurRoues = false; };` (unités Unreal, au centre de masse).
- `struct FHotPointMesuresPoursuite { float VitesseAvantKmh, VitesseSolKmh, GlisseDeg, BraquageDeg, LacetDegS, AccelLateraleG, Regime, Charge01, Crissement01, Turbo01; int32 RouesAuSol, Rapport; bool bTurbo, bMarcheArriere, bFreinMain; float CompressionCm[4]; };`
- `class FHotPointConduitePoursuite` :
  - `void Configurer(const FHotPointLigneConduitePoursuite& Reglages);`
  - `void Reinitialiser();` — volant, gaz lissé, marche arrière, minuteries, retour du frein à main, mémoire des roues, à zéro ; turbo plein.
  - `FVector AttacheLocale(int32 Roue) const;` (0 AvG, 1 AvD, 2 ArG, 3 ArD : (±demi_empattement, ∓/±demi_voie, 0)) ; `float LongueurSondeCm() const;` (= `longueur_ressort_cm`) ; `float RayonSondeCm() const;`
  - `FHotPointCommandePoursuite Pas(const FHotPointCorpsPoursuite& Corps, const FHotPointEntreesVoiture& Touches, const FHotPointSolRoue (&Sols)[4], float Dt, bool bSuspensionSeule);`
  - `void DefinirMoteurCasse(bool bCasse);` — gaz et turbo forcés à 0, volant et freins gardés.
  - `const FHotPointMesuresPoursuite& Mesures() const;`
- `namespace HotPointPoursuiteCalcul` (fonctions pures, testées seules) :
  - `float VolantSuivant(float Actuel, float Cible, float VitesseKmh, float Dt, const FHotPointLigneConduitePoursuite& R);`
  - `float AdherenceLateraleG(float VitesseKmh, const FHotPointLigneConduitePoursuite& R);` (linéaire entre 50 et 200 km/h, constante au-delà)
  - `float RotationViseeRadS(float Volant, float VitesseAvantMS, bool bFreinMain, const FHotPointLigneConduitePoursuite& R);`
  - `float PousseeN(float VitesseAvantMS, float Gaz01, bool bTurbo, const FHotPointLigneConduitePoursuite& R);`
  - `float TurboSuivant(float Turbo01, bool bActif, float Dt, const FHotPointLigneConduitePoursuite& R);`
  - `void RegimeEtRapport(float VitesseAvantMS, float Gaz01, bool bMarcheArriere, const FHotPointLigneConduitePoursuite& R, float& OutRegime, int32& OutRapport);`

**Le pas (algorithme, serveur ; `bSuspensionSeule` = copies : seulement 1)**

```text
1. Axes avant f, droite r, haut u du corps ; v (m/s) ; vf = v·f ; vl = v·r ; lacet ωz = ω·u ; kmh = |v horizontal|·3.6.
2. Ressorts, pour chaque roue touchée dont la normale·u ≥ 0.6 :
     x = clamp(longueur_ressort − distance, 0, debattement) ; vc = −(VitesseAuPoint(contact)·u)   (vitesse réelle, pas de différence de positions)
     F = max(0, raideur·x + amortissement·vc) (+ butée progressive 4·raideur·(x − 0.9·debattement) au-delà de 90 %)
     anti-roulis par essieu : ±anti_roulis·(x_gauche − x_droite) ; appliquée selon u, au point de contact (relecture finale : le point
     lerp(contact, hauteur du centre de masse, hauteur_force) ne bougeait que le long de u, donc sans effet sur le couple ; colonne retirée)
     ΣN = somme des F ; RouesAuSol++.         → si bSuspensionSeule : rendre la commande ici.
3. Volant lissé = VolantSuivant(volant, Touches.Volant, kmh, Dt) ; gaz lissé : monte à 10/s, descend à 20/s.
4. Au sol (RouesAuSol > 0), prise g = clamp(ΣN / (masse·9.81), 0, 1.2) :
     aLat = AdherenceLateraleG(kmh)·9.81 ; retour frein à main : vers frein_main_adherence en 0.05 s si Espace, vers 1 en frein_main_retour_s sinon
     ROTATION : r* = RotationViseeRadS(volant, vf, Espace) ; si Espace et |glisse| > glisse_max et r* augmente la glisse : r* ×= max(0, 1 − (|glisse| − glisse_max)/10°)
                couple = I_lacet·(r* − ωz)·min(1, lacet_reactivite·Dt)/Dt, plafonné à ±lacet_couple_max·I_lacet·min(g,1), autour de u
     ACCROCHE LATÉRALE au centre de masse : F_lat = clamp(−vl·masse·min(1, reponse_laterale·Dt)/Dt, ±aLat·masse·min(g,1.2)·retour_frein_main)
     LONGITUDINAL : marche arrière (frein tenu sous 1 m/s pendant marche_arriere_delai_s ; gaz la quitte) ; turbo = Maj et réserve > (déjà actif ? 0 : turbo_minimum) et gaz > 0.1 et en avant et moteur vivant
                poussée = PousseeN(|vf|, gaz, turbo) (vers l'avant, ou l'arrière en marche arrière, limitée à marche_arriere_max_kmh) ; 0 si Espace ou moteur cassé
                frein = Touches.Frein·frein_g·masse·9.81 contre vf, sans dépasser |vf|·masse/Dt ; Espace : + frein_main_decel_g·masse·9.81
                résistances = −signe(vf)·frein_moteur_g·masse·9.81·(1 − gaz) − trainee·vf·|vf|
                plafond = adherence_long_g·masse·9.81·min(g,1.2)·max(0.35, √(1 − (|F_lat|/F_lat_max)²))   ← l'accroche latérale passe avant la poussée
                arrêté sans touche (|vf| < 0.5 m/s, ni gaz ni frein) : frein de maintien (immobile en pente)
     ROULIS/TANGAGE : au-delà de roulis_tangage_max, couple qui ramène la part en trop.
5. En l'air (RouesAuSol = 0) : couple de redressement vers le haut du monde (air_redressement·erreur, amorti) ; un peu de lacet au volant (air_lacet_part du couple de lacet permis au sol).
   Sur le toit (u·Z < −0.2) et < 3 m/s pendant remise_sur_roues_s → bRemettreSurRoues = true (la voiture se remet à plat sur place, côté acteur).
6. Turbo = TurboSuivant(…) ; mesures (glisse = atan2(vl, |vf|) au-dessus de 2 m/s, sinon 0 ; crissement = f(|glisse| − 4°, Espace, départ au gaz) ; régime et rapport virtuels).
```

- [x] **Étape 1 — essais qui échouent** (`IMPLEMENT_SIMPLE_AUTOMATION_TEST`, réglages `DEFAUT`) :
  - `HotPoint.T02p.Logique.Volant` : de 0 avec cible 1 à 20 km/h, ≥ 0,99 en ≤ 0,13 s ; de −1 à +1 en ≤ 0,15 s ; retour à 0 en ≤ 0,11 s ; à 200 km/h, 0 → 1 en 0,20 s ± 0,02 ; mêmes temps (± un pas) avec Dt = 1/30, 1/60, 1/144.
  - `HotPoint.T02p.Logique.Turbo` : actif depuis 1, vide (0) après 5,0 s ± 0,05 ; inactif depuis 0, plein après 10,0 s ± 0,05 ; `TurboSuivant` ne dépasse jamais [0, 1].
  - `HotPoint.T02p.Logique.Poussee` : `PousseeN(0, 1, false)` = 0,95·1300·9,81 ± 1 % ; décroissante au-delà du point où la puissance limite ; 0 à 240 km/h et au-delà ; avec turbo : ×1,30 et nulle seulement à 312 km/h.
  - `HotPoint.T02p.Logique.Rotation` : pour tout v de 5 à 80 m/s, `RotationViseeRadS(1, v, false) · v ≤ AdherenceLateraleG(v·3.6)·9.81 + 0.01` ; signe inversé en marche arrière ; avec frein à main ≥ 110°/s dès 10 m/s.
  - `HotPoint.T02p.Logique.Pas` : un corps immobile, 4 sondes touchées à 21 cm (repos), aucune touche → force verticale totale = masse·9,81 ± 5 % et aucune poussée ; mêmes entrées avec `bSuspensionSeule` → aucune force horizontale ; moteur cassé + gaz → aucune poussée.
- [x] **Étape 2** : compiler, lancer `HotPoint.T02p.Logique` : rouge.
- [x] **Étape 3** : écrire `HotPointConduitePoursuite.*`.
- [x] **Étape 4** : compiler (code 0), `HotPoint.T02p.Logique` + `HotPoint.T02p.Tables` verts.
- [x] **Étape 5** : commit « T02p : le calcul de la conduite de poursuite (pas fixe, rotation visée, accroche latérale prioritaire, turbo) ».

### Tâche 3 : la conduite neuve dans la voiture (mode, F7, réseau, lectures)

**Fichiers**
- Modifier : `Source/HotPoint/Vehicles/Voiture/HotPointVoiture.h/.cpp`, `HotPointTourEssai.h/.cpp` (F7, texte, télémétrie), `Source/HotPoint/Tests/HotPointT02zTest.cpp` (forcer le mode pack au début de ses essais, garder ses `FindComponentByClass<UDVKVehicleComponent>()` derrière une garde), `Tools/Essayer_voiture.bat` (ajouter `-HotPointConduitePack` ; touches).

**Interfaces**
- Consomme : tâches 1 et 2.
- Fournit : `UENUM() enum class EHotPointModeConduite : uint8 { Poursuite, Pack };` ; `void DefinirModeConduite(EHotPointModeConduite Mode);` (serveur ; garde la vitesse, remet à zéro l'état de la conduite quittée, pose la boîte et la masse du mode) ; `EHotPointModeConduite GetModeConduite() const;` (`UPROPERTY(ReplicatedUsing = OnRep_ModeConduite)`) ; `static void ForcerModePourEssai(bool bForcer, EHotPointModeConduite Mode = EHotPointModeConduite::Pack);` ; `const FHotPointConduitePoursuite& GetConduitePoursuite() const;` ; `float GetTurbo01() const;` ; `float GetLacetDegS() const;`. Mode au départ : `ForcerModePourEssai` > ligne de commande `-HotPointConduitePack` > `mode_pack_au_depart`.
- Lectures rendues neutres (même sens dans les deux modes) : `GetGlisseDeg`, `GetRouesAuSol`, `GetRegime`, `GetRapport`, `GetEsc` (0 en mode poursuite), `GetInfoVoiture` (nom « Conduite poursuite », cylindres du CSV), `EstVoitureValide`, `Tableau` (rempli par la conduite neuve : `Regime`, `Rapport`, `Charge`, `Crissement`, `Nitro` = turbo %, `Derive*` = 0, `bMoteur`), `TexteTableauBord` (« TURBO %d %% (Maj) » en mode poursuite, « NITRO » en mode pack).
- Sondes : `Pas` reçoit 4 `FHotPointSolRoue` lancées depuis `AttacheLocale(i)` vers −u sur `LongueurSondeCm()`, sphère de `RayonSondeCm()`, canal `Visibility`, la voiture ignorée, par la requête du pas de physique (`FCorpsPhysique`, même accès que le rayon actuel, rayon non nul).
- `Teleporter` remet à zéro les deux conduites ; `bRemettreSurRoues` → sur le fil du jeu, `Teleporter(à plat, même cap, +60 cm, 0)`.
- Son : `Son->DefinirMoteur(cylindres, regime_ralenti_rpm, regime_max_rpm)` en mode poursuite.
- Tour d'essai : **F7** bascule (serveur), texte d'en-tête « F7 : conduite NEUVE / PACK » ; Tab (menu des voitures du pack) seulement en mode pack ; télémétrie : colonnes en plus `modele` (1 neuve, 0 pack), `turbo_pct`, `lacet_deg_s`, et `gaz,frein,volant` écrits en `%.2f`.

- [x] **Étape 1 — essais qui échouent** : `HotPoint.T02p.Plat.60` (nouveau, monde plat 2 km comme `T02z.Plat`, modèle `HotPointT02zTest.cpp:662-727`) avec ses premières étapes : « posée » (mode poursuite, 4 roues au sol, caisse 55 ± 3 cm, personne au volant), « monter » (caméra à 525 ± 15 cm et 205 ± 15 cm, comme T02z), « bascule » (à 150 km/h tout droit, F7 → pack puis → poursuite : aucun saut de plus de 30 cm d'une image à l'autre, roulis < 10°, vitesse gardée à ± 15 km/h).
- [x] **Étape 2** : compiler, lancer : rouge.
- [x] **Étape 3** : écrire le mode, la bascule, les sondes, les lectures, le tableau, F7, la télémétrie ; `T02z` force le mode pack (`ForcerModePourEssai(true)` au début, `false` dans sa commande de fin) ; `Essayer_voiture.bat` passe `-HotPointConduitePack`.
- [x] **Étape 4** : compiler (code 0) ; `HotPoint.T02p.Plat.60` (ces étapes) vert ; **non-régression** : `HotPoint.T02z.Plat.60+HotPoint.T02z.Reseau` verts.
- [x] **Étape 5** : commit « T02p : la conduite neuve dans la voiture, F7 pour comparer avec celle du pack ».

### Tâche 4 : sol plat, chiffres visés et banc des poursuites

**Fichiers** : `HotPointT02pTest.cpp` ; réglage de `Data/ConduitePoursuite.csv` (un changement à la fois, noté dans « Résultats ») ; si un essai montre un défaut du calcul : `HotPointConduitePoursuite.cpp`.

- [x] **Étape 1 — essais** `HotPoint.T02p.Plat.30 / .60 / .144` (variantes par `GetTests`, `TempsFixe(1/fps)`), étapes et seuils (= « Chiffres visés ») :
  - « 0-100 » : 3,5 s ± 0,4 ; « pointe » : 240 ± 10 km/h en ≤ 25 s ; « turbo » : depuis 40 km/h en 2e virtuelle, 3 s de turbo donnent ≥ 8 km/h de plus que sans (turbo actif dès la 1re), jauge 100 → 40 % ± 3 en 3 s ;
  - « virage 60 » : rayon ≤ 25 m volant à fond ; « gaz-volant 120 » : 3 s gaz et volant à fond depuis 120 km/h : |glisse| ≤ 15°, cap qui tourne toujours dans le même sens, vitesse finale ≥ 90 km/h ;
  - « frein à main 70 » : tourne ≥ 80° en ≤ 1,5 s, |glisse| ≤ 50°, puis gaz seul : |glisse| < 5° en ≤ 1,2 s ;
  - « bordure » : marche de 15 cm × 40 m posée en travers (boîte statique de l'essai) prise à 150 km/h : 4 roues au sol de nouveau en ≤ 0,5 s, |roulis| et |tangage| < 25° ;
  - « saut » : lâchée à 2 m, tangage 20° : retombe roues en bas (u·Z > 0,9) en ≤ 1,5 s ;
  - « toit » : posée sur le toit : remise sur ses roues en 2,0 s à 2,6 s ;
  - « choc côté » : une 2e voiture lancée à 50 km/h dans sa portière : cap changé ≤ 45°, lacet < 10°/s en ≤ 1,5 s ;
  - « garée en pente » (point de vigilance 2) : sol incliné de 8°, personne au volant, 10 s : déplacement < 5 cm ;
  - « R en glissade » (point de vigilance 3) : `Teleporter` au milieu d'un frein à main : 1 s après, |glisse| < 1°, plus grand mouvement vertical < 3 cm (rendu vérifiable le 01/11 : gaz et turbo tenus pendant la glissade ; dès la première photo du pas à la nouvelle place, turbo plein et braquage < 1° (ce sont eux qui prouvent la remise à zéro ; la touche de frein à main lâchée est vérifiée comme simple condition) ; puis relancée tout droit à 70 km/h sans touche, par la vitesse du corps seulement : |glisse| < 1° pendant 1 s) ;
  - « mêmes chiffres » : 0-100 et glisse maximale de « gaz-volant 120 » à ± 2 % entre 30, 60 et 144.
- [x] **Étape 2** : lancer `HotPoint.T02p.Plat` ; noter les écarts ; régler le CSV **un changement à la fois** (ou corriger le calcul si une loi est fausse) jusqu'au vert.
- [x] **Étape 3** : `HotPoint.T02p.Logique` toujours vert (les seuils `Logique` suivent le CSV `DEFAUT` ; si un réglage change une valeur citée, l'essai lit le CSV au lieu d'un nombre écrit).
- [x] **Étape 4** : commit « T02p : chiffres visés atteints sur sol plat (30, 60, 144 i/s), banc des poursuites vert ».

### Tâche 5 : la grille des rues de `L_Ville` (outil + calcul de chemin)

**Fichiers**
- Créer : `Tools/poursuite/grille_rues.py` (importe `Tools/paris/choisir_tour.py` : `lire_occupation`, `lire_sols`, `chaussee`, `grille_libre`, `DEGAGEMENT_MIN_M`) ; `Source/HotPoint/Vehicles/Poursuite/HotPointRuesVille.inl` (écrit par l'outil, en-tête « ne pas modifier à la main ») ; `Source/HotPoint/Vehicles/Poursuite/HotPointRuesVille.h/.cpp`.
- Entrée : le relevé historique au mètre `Saved/Claude/T02x/paris/` (24/10, `HotPoint.Atelier.ReleveParis`, réalisé sur `L_Ville.umap` à cette date). Il sert de repère historique uniquement : avant tout réglage actuel, relancer le relevé sur la version présente de `L_Ville` et comparer les écarts.

**Interfaces**
- `.inl` : `namespace HotPointRuesVilleDonnees { constexpr int32 XMinM = -500, YMinM = -500, PasM = 2, NX = 500, NY = 500; const char* const Cases[NX] = { "…", … }; }` — une chaîne par rangée de X (500 caractères ; MSVC refuse les chaînes de plus de 16 Ko) ; un caractère par case : `'0'` interdit (bâti, obstacle, trottoir, hors carte, dégagement < 2 m) ; `'1'`–`'9'` chaussée, dégagement en mètres (plafonné à 9) ; `'a'`–`'i'` sol plat hors chaussée, même dégagement.
- `struct FHotPointRuesVille` (pur, sans `UObject`) : `static const FHotPointRuesVille& Ville();` ; `bool EstRoulable(const FVector2D& PointM) const;` ; `bool Accrocher(const FVector2D& PointM, FVector2D& OutM) const;` (meilleure case roulable à 12 m ou moins, score dégagement − 0,4·distance, comme `accrocher()`) ; `bool Chemin(const FVector2D& DepartM, const FVector2D& ArriveeM, TArray<FVector2D>& OutM) const;` (A* 8 voisins, coût chaussée 1 / sol plat 4, ×(1 + 6/dégagement), lissage par visibilité puis points tous les 5 m) ; `FVector2D CaseAuHasard(int32 Graine) const;` (chaussée, dégagement ≥ 3 m) ; `float DegagementM(const FVector2D&) const;`.

- [x] **Étape 1 — essais qui échouent** (sans monde) : `HotPoint.T02p.Rues` : le départ du tour (18, −298,69) est roulable ; le centre d'un immeuble connu (une case `'0'` tirée de l'`.inl`) ne l'est pas ; un chemin du départ du tour à la grande rue (259, 0) existe, ne passe que par des cases roulables, fait moins de 1,6 fois la distance à vol d'oiseau, et se calcule en < 20 ms ; `Accrocher` d'un point sur un trottoir rend une case de chaussée à ≤ 12 m.
- [x] **Étape 2** : compiler, lancer : rouge.
- [x] **Étape 3** : écrire `grille_rues.py` (`python -I Tools/poursuite/grille_rues.py` : lit le relevé, sous-échantillonne à 2 m (majorité), écrit l'`.inl` en UTF-8, fin de ligne CRLF ; affiche le nombre de cases de chaussée, attendu ≈ 36 800) ; le lancer ; écrire `FHotPointRuesVille`.
- [x] **Étape 4** : compiler (code 0), `HotPoint.T02p.Rues` vert.
- [x] **Étape 5** : commit « T02p : grille des rues de L_Ville pour les IA d'essai (outil Tools/poursuite) ».

### Tâche 6 : suivre un chemin (pilote commun aux essais et aux IA)

**Fichiers** : créer `Source/HotPoint/Vehicles/Poursuite/HotPointSuiviChemin.h/.cpp` ; essais dans `HotPointT02pTest.cpp`.

**Interfaces**
- `struct FHotPointSuiviChemin` : `void DefinirChemin(TArray<FVector2D> PointsM, bool bBoucle);` ; `FHotPointEntreesVoiture Conduire(const AHotPointVoiture& Voiture, const FHotPointLignePiloteIA& Pilote, const FHotPointLigneConduitePoursuite& Conduite, float VitesseMaxKmh);` — poursuite pure : point visé à `clamp(v·anticipation_s, anticipation_min_m, anticipation_max_m)` devant sur le chemin ; rotation voulue = 2·v·sin(α)/distance ; `Volant` = rotation voulue / `RotationViseeRadS(1, v, false)`, borné à ±1 ; vitesse visée = min(`VitesseMaxKmh`, √(`marge_adherence`·aLat/κ)) sur les prochains (v²/2·frein + 10 m) de chemin ; gaz/frein tout ou rien avec 5 km/h d'hystérésis ; `float AvancementM() const;` ; `float EcartM() const;`. Ajouté à la relecture finale (01/11) : `void Reinitialiser();` (pédales remises au gaz ; `DefinirChemin` garde leur état, pour que l'hystérésis tienne quand le chemin est refait à chaque image ; appelé par `FHotPointPiloteIA::Demarrer`, `Reposee` et à chaque nouveau chemin des rues de `Planifier`) et `Conduire(const FVector2D& Ici, const FVector2D& NezPlan, float VitesseMS, …)` (le même calcul sans la voiture, pour l'essai sans monde `HotPoint.T02p.Logique.Pedales`).
- [x] **Étape 1 — essais** `HotPoint.T02p.Ville.30 / .60 / .144` (carte `L_Ville`, `ForcerPourEssai(true)`, modèle `T02z.Ville`) : la voiture du tour, mode poursuite, conduite par `FHotPointSuiviChemin` sur `Def.Fil` (mètres) : tour fini, 4 roues au sol ≥ 90 % des images, écart au tracé ≤ 8 m, retombée du tremplin à < 15° ; touche R : au départ, sur ses roues.
- [x] **Étape 2** : écrire `FHotPointSuiviChemin`, compiler, lancer jusqu'au vert (réglages du pilote dans `PiloteIA.csv`, ligne `POLICE`).
- [x] **Étape 3** : commit « T02p : pilote qui suit un chemin, tour de L_Ville vert à 30, 60 et 144 i/s ».

### Tâche 7 : les IA d'essai (police qui poursuit, bandit qui fuit) et les points d'accroche des poursuites

**Fichiers**
- Créer : `Source/HotPoint/Vehicles/Poursuite/HotPointPiloteIA.h/.cpp` (décision pure), `Source/HotPoint/Vehicles/Poursuite/HotPointPoursuiteEssai.h/.cpp` (sous-système).
- Modifier : `HotPointVoiture.h/.cpp` (choc, moteur cassé, type de voiture, couleur de la boîte).

**Interfaces**
- Voiture (serveur, pour T02h/T02i d'Ibrahim, sans toucher à `Core/`) : `DECLARE_MULTICAST_DELEGATE_FiveParams(FHotPointSurChoc, AHotPointVoiture* /*Voiture*/, AActor* /*Autre*/, float /*VitesseRelativeKmh*/, FVector /*Point*/, FVector /*Normale*/);` `FHotPointSurChoc OnChoc;` (sur `OnComponentHit` du corps ; vitesse relative selon la normale ; au plus un par autre acteur toutes les 0,25 s) ; `void DefinirMoteurCasse(bool)`, `bool EstMoteurCasse() const` (répliqué ; `Tableau.bMoteur` faux) ; `UPROPERTY(EditAnywhere, Replicated) FName TypeVoiture = TEXT("CIVILE_SPORT");` (ligne de `Data/Vehicules.csv`) ; `bool EstPolice() const` (commence par `POLICE`) ; la boîte teintée selon le type (police bleue, bandit rouge, autres gris : matériau des formes de base, paramètre `Color`).
- `struct FHotPointPiloteIA` : `enum class EComportement : uint8 { Poursuivre, Fuir };` `void Demarrer(EComportement, FName LignePilote, int32 Rang);` `FHotPointEntreesVoiture Decider(const AHotPointVoiture& Moi, const FHotPointVueIA& Vue, float Maintenant);` avec `struct FHotPointVueIA { FVector CiblePos, CibleVitesse; bool bCibleVisible; TArray<FVector> PolicesPos; };` — **Poursuivre** : loin (> `distance_directe_m`) ou cible cachée : chemin `FHotPointRuesVille::Chemin` vers la position prévue (pos + vitesse·`prediction_cible_s`), refait toutes les `replanif_s` ; proche et visible : droit sur la position prévue décalée selon le rang (0 derrière, 1 à gauche, 2 à droite) ; sous `distance_percuter_m` : plein gaz vers la portière arrière (percuter) ; turbo au-delà de `turbo_au_dela_m`. **Fuir** : but = case au hasard maximisant (distance à la police la plus proche − 0,5·distance à soi), ≥ `fuite_distance_min_m`, refait toutes les `replanif_s` ou au but ; turbo quand une police est à moins de `turbo_au_dela_m`. **Dégager** (les deux) : sous 3 km/h pendant `coince_s` avec du gaz → marche arrière volant inversé pendant `recul_s`, puis repart ; bloquée plus de `bloque_teleport_s` et aucun joueur à moins de 60 m en vue → reposée sur la case de chaussée la plus proche.
- `UHotPointPoursuiteEssai : UTickableWorldSubsystem` (créé comme le tour : `-HotPointParcours` ou `UHotPointTourEssai::ForcerPourEssai`, carte `L_Ville` seulement, jamais sur une copie de joueur) : touches **F8** (une voiture de police IA de plus, jusqu'à 3, posée sur une case de chaussée à 60–120 m derrière le joueur, hors de sa vue si possible), **B** (un bandit IA, posé à 40 m devant, que le joueur poursuit ; la police IA présente le prend en chasse au lieu du joueur), **Suppr** (retire toutes les IA) ; voitures posées comme celles du tour (`SpawnActorDeferred<AHotPointVoiture>`, `bGaree = false`, boîte libre vérifiée), sans contrôleur ; à chaque image, `Voiture->DefinirEntrees(Pilote.Decider(…))` ; texte en haut à droite (Slate, gras 15, ordre 403, retiré à la fin) : « POURSUITE · police IA : n (la plus proche à d m) · bandit IA à d m · F8 police · B bandit · Suppr retirer » ; état de saisie affiché (règle `GAME_DESIGN.md` §10, **affichage d'essai seulement**, rien dans `Core/`) : « BANDIT ARRÊTÉ » / « TU ES SAISI » quand la voiture poursuivie reste sous 5 km/h avec une police à moins de 6 m de bord à bord pendant 5 s ; `int32 NombrePolice() const;` `float DistancePoliceProcheM() const;` `float DistanceBanditM() const;` pour la télémétrie du tour (colonnes `police_ia`, `dist_police_m`).
- [x] **Étape 1 — essais** (carte `L_Ville`) :
  - `HotPoint.T02p.Poursuite.Rattrape` : la voiture du joueur conduite par `FHotPointSuiviChemin` sur `Def.Fil` à 90 km/h au plus ; 2 polices IA posées 80 m derrière : en ≤ 60 s, une police à moins de 15 m et au moins un `OnChoc` police → voiture du joueur.
  - `HotPoint.T02p.Poursuite.Fuite` : un bandit IA et une police IA : 45 s : jamais plus de 4 s sous 3 km/h, vitesse moyenne ≥ 50 km/h, au plus 5 chocs contre le décor au-dessus de 30 km/h.
  - `HotPoint.T02p.Poursuite.Coincee` (point de vigilance 4) : une police IA posée nez contre un mur à 2 m : en ≤ 6 s, elle s'en est écartée de plus de 8 m ; aucune téléportation tant que le joueur est à moins de 60 m en vue (rendu vérifiable le 01/11 : le joueur la voit au moins 90 % des images ; puis enfermée par 4 murets de l'essai plus de `bloque_teleport_s` sous ses yeux : remises refusées, aucune remise ; le joueur posé à plus de 60 m : une seule remise, en ≤ 3 s, hors de l'enclos).
  - `HotPoint.T02p.Choc` : deux voitures, 50 km/h de face décalée : un seul `OnChoc` par voiture dans les 0,25 s, vitesse relative 45 à 55 km/h ; `DefinirMoteurCasse(true)` + gaz : aucune accélération, le volant tourne encore.
- [x] **Étape 2** : écrire, compiler, lancer jusqu'au vert.
- [x] **Étape 3** : commit « T02p : police IA qui poursuit et bandit IA qui fuit (outil d'essai), chocs et moteur cassé côté voiture ».

### Tâche 8 : le banc réseau de la conduite neuve

**Fichiers** : `HotPointT02pTest.cpp` (`HotPoint.T02p.Reseau`, copie de `HotPoint.T02z.Reseau`, `HotPointT02zTest.cpp:1331-1366`, sans la ligne `ForcerModePourEssai`, donc en mode poursuite).

- [x] **Étape 1 — essai** : hôte et invité dans un seul programme (50 ms, 1 % de pertes) ; l'invité monte et conduit : « mode répliqué » (point de vigilance 5 : l'invité voit `GetModeConduite() == Poursuite`, et F7/F8 chez lui ne changent rien sur le serveur) ; « vitesse » : plein gaz + turbo jusqu'à 180 km/h ou 25 s ; « slalom » : volant alterné toutes les 1 s pendant 6 s à 100 km/h ; « arrêt » : à l'arrêt, sa voiture à < 30 cm et < 3° de celle du serveur ; plus grand saut d'une image chez l'invité < max(300 cm, 2·vitesse·durée de l'image) (seuil proportionnel à la vitesse) ; tableau reçu : turbo identique des deux côtés (± 2 %), régime > 2 000 ; le serveur décide (rendu vérifiable le 01/11) : à chaque image où le serveur calcule un régime > 2 000, la copie de l'invité a fait son pas (roues au sol) sans jamais calculer la conduite (régime 0, charge 0, rapport 1 : leurs valeurs de départ, que `bSuspensionSeule` ne touche pas).
- [x] **Étape 2** : lancer `HotPoint.T02p.Reseau+HotPoint.T02z.Reseau` jusqu'au vert.
- [x] **Étape 3** : commit « T02p : banc réseau de la conduite neuve (vitesse, slalom, mode répliqué) ».

### Tâche 9 : lanceur, essai dans l'éditeur (MCP), rapport

**Fichiers** : créer `Tools/Essayer_poursuite.bat` (ASCII sans accents, CRLF ; titre, bandeau, « Unreal doit etre FERME », touches ZQSD/flèches, Espace, Maj turbo, E, R, F7, F8, B, Suppr, Tab (conduite pack), « UNE NOTE SUR 20 ET UNE PHRASE » pour la conduite et pour la poursuite ; ligne `UnrealEditor.exe … L_Ville?game=/Script/HotPoint.HotPointJeuGameMode -game -windowed -ResX=1600 -ResY=900 -nosplash -HotPointParcours -dpcvars=r.Shadow.Virtual.Enable=0` + `HOTPOINT_TELEMETRIE=1`) ; cette fiche (« Résultats », « Rapport ») ; `TASKS/_JOURNAL.md` ; `Docs/Licences/LISTE.md` (rien de tiers ajouté : le dire).

- [x] **Étape 1** : série complète `HotPoint.T02p` verte, `HotPoint.T02z.Plat.60+HotPoint.T02z.Reseau` verts ; compilation code 0.
- [x] **Étape 2** : ouvrir l'éditeur sur `L_Ville` ; par le MCP (skill `unreal-mcp`, port 18765) : jouer dans l'éditeur, voiture neuve, F8 (2 polices), B ; photos dans `Saved/Claude/T02p/mcp/` (départ, poursuite, bandit arrêté) ; ne rien enregistrer ; fermer l'éditeur.
- [x] **Étape 3** : lancer `Tools\Essayer_poursuite.bat` une fois soi-même (démarrage, pas de plantage) puis le fermer.
- [x] **Étape 4** : résultats et rapport dans cette fiche ; ligne du journal (« Tâche en cours » : T02p, essai du créateur attendu) ; commit ; `git push -u origin agent/claude/T02p-conduite-poursuite`.

## Façon d'exécuter

Tâches 1 → 9 dans l'ordre, chacune par un sous-agent qui écrit, compile et essaie, puis un sous-agent relecteur (conformité à cette fiche et qualité) ; corrections avant la tâche suivante ; relecture finale de toute la branche. Une seule compilation et une seule série d'essais à la fois (même dossier, un seul Unreal).

## Essai du créateur (après la tâche 9)

`Tools\Essayer_poursuite.bat`, 10 minutes : conduire librement et le tour (note sur 20 + une phrase, avec F7 pour comparer avec la conduite du pack) ; F8 puis fuir la police (note sur 20 + une phrase) ; B puis poursuivre le bandit (une phrase). Réglages ensuite dans `Data/ConduitePoursuite.csv`, un changement par essai.

## Points à suivre (hors de cette tâche)

- Retard du joueur invité (≈ 0,15 s) : prédiction de sa propre voiture (tâche à part ; la conduite neuve est un calcul pur et déterministe pour le permettre).
- Jeu empaqueté : `DT_ConduitePoursuite` et `DT_PiloteIA` à créer dans l'éditeur (comme les tables du pack, avant T09a).
- Voitures garées qui « dorment » (coût pour 15 joueurs) : à mesurer.
- `HotPoint.T02p.Poursuite.Rattrape` tient à une trajectoire précise : sans la remise des pédales du suivi à chaque nouveau chemin des rues, les 2 polices roulent collées et ratent le contact (relecture du 01/11). À rendre solide (2e police tenue à son décalage de rang sur le chemin des rues, ou plusieurs départs) avant de régler les IA.
- La saisie (« BANDIT ARRÊTÉ » / « TU ES SAISI ») n'est vérifiée par aucun essai (elle est seulement écrite dans les mesures) : un essai qui coince le bandit 5 s contre une police.

## Résultats

(rempli pendant l'exécution)

- **Tâche 1 (31/10)** : `Data/ConduitePoursuite.csv` (DEFAUT, 53 colonnes) et `Data/PiloteIA.csv` (POLICE, BANDIT, 14 colonnes) = les champs des deux structures, valeurs de la fiche. Rouge d'abord : compilation refusée sans l'en-tête (C1083), puis, structures écrites sans CSV, `Result={Fail}` (« DEFAUT existe », « POLICE / BANDIT existe », CSV illisibles). Vert : compilation code 0, `HotPoint.T02p.Tables` `Result={Success}` (21 s, index.json failed 0) ; `HotPoint.T03.Tables` et `T03.Livrees` toujours verts (tables pas ajoutées à `Toutes()`).
- **Tâche 2 (31/10)** : `FHotPointConduitePoursuite` et `HotPointPoursuiteCalcul` (calcul pur). Rouge d'abord (ébauche vide : les 5 `Logique` en `Result={Fail}`) ; vert : compilation code 0 (aussi sans « adaptive unity »), `HotPoint.T02p.Logique.*` (5) + `T02p.Tables` `Result={Success}` (21 s, index.json failed 0). Mesures (DEFAUT, identiques à 30, 60 et 144 i/s) : volant à fond 0,119 s, inversion 0,139 s, retour 0,099 s, à fond à 200 km/h 0,198 s ; turbo vide en 5,02 s, plein en 10,02 s (60 i/s) ; poussée au départ 12 115 N (turbo 15 750 N), la puissance limite dès 80 km/h, nulle à 240 km/h (turbo : 312) ; rotation visée volant à fond 45°/s à 60 km/h (rayon 21,5 m), jamais plus que l'adhérence ; posée à 21 cm : 12 760 N pour un poids de 12 753 N, boîte à 54 cm, aucune force horizontale. Écarts : attaches des roues à la hauteur du centre de masse (z = −`centre_masse_bas_cm`, pas 0 : une sonde de 32 cm + sphère de 18 cm partie du centre de la boîte, à 55 cm, n'atteint pas le sol) ; poussée éteinte sur les derniers 5 % de la pointe (forme écrite dans le code) ; frein de maintien aussi en travers. Essai plan hors fiche (intégration à 60 Hz, pas gardé) : virage 60 rayon 13,8 m, gaz-volant 120 glisse 1,5°, 0-100 en 3,1 s, 236 km/h après 30 s ; **frein à main 70 : 65° en 1,5 s, glisse 69°** (visé : 80°, ≤ 50°) → tâche 4 (le frein le long du nez pousse la trajectoire hors du virage quand la glisse est grande).
- **Tâche 3 (31/10)** : mode `EHotPointModeConduite` (répliqué, conduite neuve au départ), F7, sondes sphériques de 18 cm, lectures neutres, tableau « TURBO », télémétrie (`modele`, `turbo_pct`, `lacet_deg_s`). Rouge d'abord (ébauche : `Result={Fail}`, caisse 49,6 cm, 1 200 kg, boîte du pack, F7 sans effet) ; vert : compilation code 0, `HotPoint.T02p.Plat.60` `Result={Success}` (25 s, index.json failed 0) : posée à 54,0 cm, 4 roues, 1 300 kg, boîte 230 × 92 × 30 ; caméra 525 / 205 cm ; 150 km/h en 5,6 s ; bascule F7 → pack (1 200 kg, boîte 216 × 74) → neuve : plus grand saut 0,4 cm d'une image à l'autre, roulis 0,00°, tangage 0,05°, vitesse à 0,5 km/h près. Non-régression verte : `T02z.Plat.60` (+ `60-PluginTelQuel`, 0-100 en 6,08 s), `T02z.Reseau` (5,0 cm, 0,00°), `T02z.Ville.60` (tour 125,5 s, R sur ses roues), `T02p.Tables` + `Logique`. Écarts : réglages, mode et remise à zéro passés au pas sous un verrou, la remise après téléportation appliquée au premier pas où la voiture est à sa place (≤ 5 cm, au plus 30 pas) ; la mémoire des ressorts du plugin recalée (pas muet) à chaque bascule et téléportation ; corps sans amortissement en mode neuf ; largeur des roues à l'écran = 2 × (demi_largeur − demi_voie) ; saut mesuré en hauteur.
- **Tâche 4 (31/10)** : `HotPoint.T02p.Plat.30 / .60 / .144`, toutes les étapes de la fiche ; chaque étape ramène la voiture à sa place (`Teleporter`). Rouge d'abord (DEFAUT, 60 i/s) : frein à main 70 à 65° en 1,5 s, glisse 68,9° (et la vitesse du choc mal mesurée par l'essai, corrigé). **Loi corrigée** : le frein à main freine contre le glissement, plus le long du nez (→ 70°, glisse 57,5°). Puis le CSV, un changement à la fois : `frein_main_adherence` 0,35 → 0,65 (80° en 1,27 s, glisse 55,1°) ; `glisse_max_deg` 45 → 35 (1,45 s, 44,7°) ; `frein_main_decel_g` 0,45 → 0,60 (1,38 s, 44,5° : de la marge) ; `acceleration_depart_g` 0,95 → 0,85 (0-100 de 3,13 s, au bord bas, à 3,44 s). Vert : compilation code 0, `HotPoint.T02p` (9 essais) `Result={Success}` (43 s, index.json failed 0) ; `T02z.Plat.60` (+ `PluginTelQuel`) et `T02z.Reseau` verts. Chiffres à 30 / 60 / 144 i/s : 0-100 3,451 / 3,435 / 3,450 s ; pointe 236,2 km/h (230 en 12,8 s) ; turbo +17,8 km/h, jauge 40,7 / 40,3 / 40,0 % ; rayon à 60 km/h 21,4 / 21,3 / 21,6 m ; gaz-volant 120 : glisse 1,56 / 1,57 / 1,57°, 164 km/h à la fin ; frein à main 70 : 80° en 1,40 / 1,38 / 1,38 s, glisse 44,5°, redressée en 0,30 à 0,32 s ; R en glissade : glisse 0,00°, 1,14 cm ; bordure : 4 roues en 0,33 s, tangage 1,4° ; saut 0,67 à 0,70 s ; toit 2,24 à 2,30 s ; choc côté : cap 2,3 à 3,1°, rotation arrêtée en 0,07 à 0,12 s ; garée en pente : 0,02 cm en 10 s ; mêmes chiffres : écarts au plus 0,48 % (0-100) et 0,73 % (glisse). Écarts : choix 4 (« accroche ×0,35 », « glisse vers 45° ») devenu accroche ×0,65 (l'avant garde son accroche ; à 0,35, 80° en 1,5 s sous 50° de glisse est impossible) et glisse qui plafonne à 44,5° avec `glisse_max_deg` 35 ; défauts de `HotPointReglagesPoursuite.h` alignés sur le CSV ; « mêmes chiffres » par fichier (`Saved/Claude/T02p/plat_chiffres_<cadence>.txt`, comparé seulement à même compilation et même CSV) ; bordure = marche de 15 cm sur 50 m de long ; choc dans la portière arrière (60 cm derrière le centre), voiture touchée à l'arrêt ; garée en travers à 45° de la pente.
- **Tâche 5 (31/10)** : `Tools/poursuite/grille_rues.py` (relevé du 24/10 présent, pas relancé) écrit `HotPointRuesVille.inl` (500 × 500 cases de 2 m) et `Saved/Claude/T02p/rues.png` ; `FHotPointRuesVille` (A*, lissage, accroche, cases au hasard). Rouge d'abord (ébauche vide : `Result={Fail}`, 8 vérifications) ; vert : compilation code 0 (aussi sans « adaptive unity »), `HotPoint.T02p.Rues` `Result={Success}` (21 s, index.json failed 0), série `HotPoint.T02p` (10 essais) verte (43 s). Mesures : 22 980 cases de chaussée, 136 632 de sol plat, 90 388 interdites ; 69 zones roulables d'un seul tenant (la plus grande : 139 404 cases dont 20 870 de chaussée ; les autres : places et cours entourées de trottoirs, dont les 4 cours à routes des îlots) ; grille prête en 5 ms ; chemin départ du tour → (259, 0) : 518 m pour 384 m à vol d'oiseau (× 1,35), 106 points (4,96 m au plus entre deux), calculé en 0,7 ms, aucun point hors des cases roulables ; trottoir (29, −298,69) accroché sur la chaussée à 10,5 m (dégagement 7 m) ; immeuble repère (−209,5, −167,5) : case `'0'` à 42 m de toute case roulable. Écarts : 22 980 cases de chaussée et non ≈ 36 800 (les pièces de route du relevé, à tout niveau, font 34 803 cases ; en sont exclues les cours surélevées de 10 à 20 cm, ≈ 7 400 cases, et les 2 m le long des bordures) ; dégagement compté aussi depuis les trottoirs et le bord du relevé ; `EstChaussee` ajoutée (essai) ; l'A* ne coupe jamais le coin d'une case interdite ; `CaseAuHasard` seulement dans la grande zone, et `Chemin` rend faux tout de suite entre deux zones ; `Accrocher` rend le point lui-même s'il est roulable ; un point tous les 5 m au plus, coins du chemin lissé gardés.
- **Tâche 6 (31/10)** : `FHotPointSuiviChemin` (poursuite pure, vitesse visée d'après la courbure, pédales tout ou rien). Rouge d'abord (ébauche, touches lâchées : `Result={Fail}`, tour non fini, voiture arrêtée) ; premier essai : écart 8,62 m à la sortie de l'épingle du carrefour serré (−109 ; −55), la voiture réaccélérait en tournant → vitesse visée aussi bornée par l'arc vers le point visé ; vert : compilation code 0, `HotPoint.T02p.Ville.30 / .60 / .144` `Result={Success}` (90 / 139 / 280 s, index.json failed 0), reste de la série `HotPoint.T02p` vert (43 s). Chiffres à 30 / 60 / 144 i/s : tour en 83,2 / 82,4 / 82,8 s (pilote du pack sur la conduite du pack : 125,5 s), 148 km/h au plus, 4 roues au sol 98,6 / 98,5 / 98,5 % des images, écart au tracé au plus 6,56 / 6,55 / 6,54 m (à l'épingle), tremplin pris à 86 km/h, 0,90 s en l'air, retombée 0,4 / 1,1 / 1,2° ; touche R : au départ (0,00 m), 4 roues. Ligne `POLICE` inchangée. Écarts : volant = la loi `RotationViseeRadS` inversée (dichotomie) au lieu du simple rapport à celle du volant à fond (la loi n'est pas droite : à 150 km/h, 8 % de volant atteignent déjà le plafond de l'adhérence) ; vitesse visée aussi bornée par l'arc vers le point visé ; point visé derrière la voiture : sin α compté ±1 ; courbure du chemin mesurée sur ±10 m ; écart au tracé = distance à la ligne du fil ; « retombée » = roulis et tangage à la première image où une roue retouche le sol après plus de 0,2 s en l'air (au moins un saut exigé) ; étapes d'essai avec une durée maximale propre (« tour » : 310 s).
- **Tâche 7 (01/11)** : voiture : `OnChoc` (serveur, au plus un par autre acteur toutes les 0,25 s), `DefinirMoteurCasse` (répliqué, passé au pas sous le verrou, les deux conduites), `TypeVoiture` (boîte bleue / rouge / grise) ; `FHotPointPiloteIA` (poursuivre, fuir, dégager) ; `UHotPointPoursuiteEssai` (F8, B, Suppr, écran en haut à droite, saisie, colonnes `police_ia`, `dist_police_m` de la télémétrie du tour). Premier passage : `Coincee` rouge (8 m du mur en 6,88 s), `Fuite` au bord (5 chocs contre le décor au-dessus de 30 km/h, dont le bandit à 142 km/h dans le dos du tremplin du tour, et des polices qui percutaient à 98 km/h de plus) → chemins qui évitent le tremplin et le mur du tour, approche de la police bornée avant de percuter, demi-tour volant à fond commencé en marche arrière depuis l'arrêt, volant inversé tant qu'elle recule, freinage prévu à `marge_adherence` × `frein_g`, « droit sur » seulement si la ligne reste sur la chaussée, lissage des chemins à 3 m du bord. Vert : compilation code 0 (aussi sans « adaptive unity »), série `HotPoint.T02p` sauf `Ville` (14 essais) `Result={Success}` (214 s, index.json failed 0), `T02p.Ville.60` (tour 82,4 s, inchangé), `T02z.Plat.60` (+ `PluginTelQuel`) et `T02z.Reseau` verts. Chiffres : `Choc` : un seul `OnChoc` par voiture dans les 0,25 s, 50,2 km/h de vitesse relative (lancée à 50,4 km/h) ; moteur cassé : 0,00 km/h gaz à fond à l'arrêt, braquage 36°, lancée à 39,8 km/h jamais plus vite (35,6 km/h à la fin, cap tourné de 58,6°), réparée 43,2 km/h en 1,5 s ; `Rattrape` : police à moins de 15 m après 19,1 s, premier choc police → joueur à 19,4 s, au plus près 4,7 m ; `Fuite` : 882 à 886 m en 45 s selon le passage (70,6 à 70,9 km/h de moyenne, 189 km/h au plus), plus long arrêt 1,77 s, 2 chocs contre le décor au-dessus de 30 km/h (23 en tout), une police bloquée reposée (joueur à 95 m) ; `Coincee` : à plus de 8 m du mur après 1,53 s (en reculant), 32,6 m à 8 s, joueur à 33,7 m qui la voit 100 % des images, aucune remise. Écarts : `Choc` = une voiture lancée à 50 km/h dans une voiture arrêtée en face, décalée d'une demi-largeur (« de face décalée » lu comme 50 km/h de rapprochement) ; vitesse d'un choc = le plus grand rapprochement parmi les vitesses notées à chaque image depuis 0,15 s (le coup arrive après que la physique a résolu le choc) ; ajouts du pilote ci-dessus et : cible arrêtée (sous 5 km/h) → la police se pose contre sa portière au lieu de la percuter, le bandit fuit aussi le joueur, le but d'avant reste candidat (32 cases tirées), « bloquée » = ne sort pas d'un rond de 8 m alors qu'elle veut rouler ; `HotPointRuesVille.*` modifiés (zones interdites, lissage à 3 m) et `HotPointTourEssai.*` (télémétrie) ; « en vue » = à moins de 60 m, rien entre sa caméra et la voiture ; essais à 60 i/s seulement. Reste : le pilote commun coupe encore les coins à vive allure (une IA peut finir hors des rues, la police va alors droit sur elle).
- **Tâche 8 (01/11)** : `HotPoint.T02p.Reseau` (hôte + invité, 50 ms par sens, 1 % de pertes, conduite neuve). Premier passage rouge pour une seule raison (toutes les vérifications vertes) : 253 `LogPackageName: Error` (le sol d'une carte non enregistrée ne se nomme pas sur le réseau ; l'invité à pied dessus le recevait dans les corrections du serveur) → joueurs posés 150 m en l'air, l'invité monte avant de toucher le sol. Vert : compilation code 0, `HotPoint.T02p.Reseau` + `HotPoint.T02z.Reseau` `Result={Success}` (61 s, index.json failed 0). Chiffres : mode répliqué : neuve des deux côtés ; F7 et F8 enfoncées chez l'invité (lues sur son contrôleur), absentes du contrôleur que lisent les outils du serveur ; conduite et nombre de voitures inchangés des deux côtés, outils d'essai de l'invité présents et inertes ; vitesse : 180 km/h sur le serveur en 6,40 s (gaz + turbo de l'invité) ; slalom : 91 à 104 km/h, lacet −28,4 à +28,9 °/s ; arrêt après 466 m : invité à 0,6 cm et 0,51° du serveur ; plus grand saut d'une image 46 cm (seuil 300 cm), 0 téléportation ; en roulant, 3,25 m d'écart au plus (retard) ; tableau : régime 7 000 reçu, turbo identique (0 % d'écart au retard près, 2 % à la même image ; 0 % au plus bas des deux côtés) ; suit le mode du serveur : pack vu en 0,07 s, neuve en 0,08 s. `T02z.Reseau` : 4,7 cm, 0,00°. Écarts : sol plat de 2 km créé par l'essai au lieu de `L_Quartier_Proto` (466 m roulés et 45 m d'écart de côté au slalom : la rue fait 500 m, 350 m libres devant la place de `T02z.Reseau`) ; outils d'essai forcés dans les deux parties (le tour l'écrit en avertissement hors de `L_Ville`) ; ajouté : bascule pack → neuve par le serveur à la fin (« suit le mode du serveur ») ; slalom volant à fond ; frein lâché à 10 km/h vus par l'invité (tenu plus bas, avec le retard, la marche arrière passerait) ; turbo comparé à la valeur du serveur des 0,25 s passées, et au plus bas.
- **Relecture finale (01/11)** : F6 (anti-dérapage) n'agit plus qu'avec la conduite du pack, comme l'écran l'annonce. Pédales du pilote commun : `DefinirChemin` remettait le gaz à chaque appel, or le « droit sur » des IA (`ConduireVers`) refait son chemin à chaque image : l'hystérésis de 5 km/h y était perdue (gaz et frein alternés image après image) → `FHotPointSuiviChemin::Reinitialiser`, appelé par `Demarrer`, `Reposee` et à chaque nouveau chemin des rues (`Planifier`). Essai `HotPoint.T02p.Logique.Pedales` (sans monde, ligne droite, visée 100 km/h) : rouge avec l'ancien code (chemin refait à chaque image `GLGLGGGLFLLGLGFGG` au lieu de `GLLLLGGLFFFLLLFLG`, 60 changements de pédale en 60 images de va-et-vient 98/102 km/h), vert avec le nouveau (0 changement ; `Reinitialiser` remet le gaz). Écart : la remise au gaz à chaque nouveau chemin des rues est gardée (la relecture demandait de la retirer aussi) : sans elle, `Poursuite.Rattrape` devient rouge, de façon reproductible (police à moins de 15 m après 20,9 s, frôlée à 5,2 m, aucun choc en 60 s : les deux polices, qui roulent collées sur le même chemin, s'accrochent à 17 s et arrivent 1,8 s plus tard, à 130 km/h, quand le joueur sort du virage) ; avec elle, `Rattrape` retrouve exactement ses chiffres (19,1 s, choc à 19,4 s, 4,7 m). Colonne `hauteur_force` retirée (`ConduitePoursuite.csv`, structure, calcul) : la force du ressort est selon le haut de la voiture, remonter son point d'application le long de ce même axe ne changeait pas le couple ; elle s'applique au contact (aucun roulis ajouté, sensation inchangée). Chiffres de réglage encore écrits dans le code passés dans les CSV, mêmes valeurs (comportement inchangé) : `ConduitePoursuite.csv` + `coupure_pointe_part` 0.05 et `air_lacet_part` 0.25 (54 colonnes) ; `PiloteIA.csv` + `decalage_rang_largeurs` 1.5, `arret_contre_m` 1, `arret_pedales_m` 1.5, `freinage_arret_part` 0.5, `but_atteint_m` 20, `degage_m` 8, identiques dans POLICE et BANDIT (20 colonnes). Gardés dans le code (forme, pas réglage) : la place de la portière (un quart de la demi-longueur derrière le centre : géométrie de la voiture), les 32 cases tirées au hasard pour le but d'une fuite (un coût de calcul borné), et les chiffres donnés par la fiche ou les règles (3 km/h coincée, 5 km/h de saisie et d'hystérésis, 0,5 × distance à soi), les bornes et les pas de calcul. Vérification (compilation code 0, tous `Result={Success}`, index.json failed 0) : `T02p.Tables` + `T02p.Logique` (7 essais) ; `T02p.Plat.60` (toutes les mesures à 60 i/s identiques à la tâche 7) ; `T02p.Ville.60` (tour 82,4 s, 98,5 %, écart 6,55 m : inchangé) ; `Poursuite.Rattrape` (inchangé : 15 m après 19,1 s, choc à 19,4 s) ; `Poursuite.Fuite` (897 m en 45 s, 71,8 km/h de moyenne, 2 chocs contre le décor au-dessus de 30 km/h ; avant : 882 m) ; `Poursuite.Coincee` (8 m du mur après 1,52 s, 17,2 m à la fin au lieu de 32,6 : la police qui va « droit sur » le joueur garde maintenant l'hystérésis) ; `T03.Tables` + `T03.Livrees`.
- **Essais rendus vérifiables (01/11)** : trois vérifications toujours vraies remplacées par des mesures qui peuvent échouer. **R en glissade** : R posait la voiture à 0 km/h, où la glisse vaut 0 par définition. Maintenant gaz et turbo tenus pendant la glissade ; au moment de R (57-58 km/h, glisse 26,5-27,9°, braquage 34,5°, turbo 90,3-90,7 %) ; première photo du pas à la nouvelle place 0,028 à 0,067 s après (2 à 4 images) : turbo 100 %, frein à main lâché, braquage 0,00° ; relancée à 70 km/h sans touche (vitesse du corps seulement, sans nouvelle remise à zéro) : glisse 0,00° en 1 s ; mouvement vertical 1,11-1,13 cm (30, 60, 144 i/s). Code relu : `Reinitialiser` remet bien à zéro tout ce que demande le point de vigilance 3 (volant, gaz lissé, turbo, frein à main, minuteries, mesures) : rien à corriger. Cassé exprès (non enregistré, `Poursuite.Reinitialiser()` retiré) : rouge, turbo 90,17 % et braquage 30,00° à la première photo ; la glisse relancée ne monte qu'à 0,71° (sous 1° : ce sont le turbo et le braquage qui attrapent un oubli ; le frein à main de la photo suit la touche du pas). **Poursuite.Coincee** : « le joueur la voit » vérifié (100 % des images, au moins 90 %) ; 2e partie : police enfermée par 4 murets de 70 cm (le joueur la voit par-dessus) : 9 s, au plus 0,93 m du centre, 3 remises refusées, aucune remise ; joueur posé à 90 m : une remise 1,00 s après, hors de l'enclos, une seule (3 s de plus). **Défaut trouvé et corrigé** : `UHotPointPoursuiteEssai::PlaceLibre` prenait le dessus d'un obstacle posé sur la chaussée (ici un muret ; sur L_Ville, le tremplin ou le mur du tour) pour le sol : la police était reposée perchée sur un muret et n'en bougeait plus (0 km/h pendant 3 s). Maintenant le sol sous les 4 coins de la boîte doit être à la hauteur de celui du centre, à une bordure près (`BoiteBasCm`, 40 cm, déjà dans le code). `Rattrape` et `Fuite` inchangés (19,1 s, choc à 19,4 s, 4,7 m ; 897 m, 71,8 km/h, 2 chocs contre le décor, 1 remise). Cassé exprès (refus de remise retiré) : rouge (0 refus, 1 remise sous les yeux du joueur). **Reseau** : `!VI->HasAuthority() && VH->HasAuthority()` (vrai par construction) remplacé : 1 722 images où le serveur calcule plus de 2 000 tr/min (jusqu'à 7 000, rapport 5) : la copie de l'invité a ses roues au sol aux 1 722 et n'a jamais calculé la conduite (régime 0, charge 0, rapport 1), alors qu'elle mesure sa vitesse (183 km/h). Écart : « rapport 0 » demandé, mais la valeur de départ de `FHotPointMesuresPoursuite::Rapport` est 1 (jamais calculée par la copie) : c'est elle qui est vérifiée. Cassé exprès (copie en pas complet) : rouge (la copie calcule la conduite aux 1 717 images, 6 999 tr/min). Vérification : compilation code 0 ; `T02p.Plat.60`, `.30`, `.144`, `Poursuite.Coincee`, `Reseau`, `Poursuite.Rattrape`, `Poursuite.Fuite` `Result={Success}` (index.json failed 0) ; mêmes chiffres : écarts au plus 0,48 % (0-100) et 0,20 % (glisse).

- **Tâche 9 (01/11)** : série complète verte sur le dernier code (17 lancements, `Saved/Claude/T02p/final/`, aucun rouge, aucune relance) : `T02p.Tables`, `Logique` (6), `Plat.30/60/144`, `Rues`, `Ville.30/60/144` (tour en 82,4 s à 60 i/s), `Poursuite.Rattrape/Fuite/Coincee`, `Choc`, `Reseau`, plus `T02z.Plat.60` (2 essais), `T02z.Reseau`, `T03.Tables+Livrees` ; compilation code 0. **Éditeur par le MCP** (port 18765, photos `Saved/Claude/T02p/mcp/`, rien enregistré, éditeur fermé) : partie dans l'éditeur sur `L_Ville`, écrans du tour et de la poursuite affichés (01, 02). Les touches que le MCP envoie sont appuyées et relâchées dans la même image ; la lecture des touches du jeu (`IsInputKeyDown`) ne les voit pas (une vraie touche, tenue, marche : voir plus bas). Les poursuites ont donc été vues en lançant les essais dans l'éditeur ouvert (`AutomationTestToolset`), photos pendant la partie : `Rattrape` 61 s, `Coincee` 62 s, `Fuite` 98 s, tous `Success` (03 à 05 : « police IA : 2 », la plus proche à 75 puis 32 m ; boîte bleue visible à 34 m). **Défaut vu sur les photos et corrigé** : l'écran de la poursuite (en haut à droite) chevauchait celui du tour (centré) dès que les textes s'allongeaient, plus encore en 1600 de large ; il est descendu sous lui (`HautEcranPx` 130). **Lanceur** `Tools\Essayer_poursuite.bat` lancé une fois : fenêtre 1600 × 900, voiture posée en 6 s, pas de plantage ; vraies touches tenues (200 ms) envoyées à sa fenêtre : F8, F8, B → « police IA : 2 (la plus proche à 66 m) · bandit IA à 102 m », boîtes bleues et rouge au bout de la rue, les deux écrans séparés (06 à 08) ; fermé. Pas de photo « bandit arrêté » : la saisie demande 5 s d'arrêt, aucun essai ne la provoque (Points à suivre). À l'écran du lanceur, « NAVMESH NEEDS TO BE REBUILT » vient du maillage de navigation des policiers à pied, pas de T02p. E pour monter demande de regarder la voiture (inchangé, essai T02c).
- **En-têtes 5.8 vérifiés** (depuis `C:\Program Files\Epic Games\UE_5.8\Engine\Source`, nouveautés de la branche) : `Runtime/Engine/Public/Physics/GenericPhysicsInterface.h:120` (`FGenericPhysicsInterface_Internal::SpherecastMulti`, déjà utilisé, rayon non nul pour les roues) ; `Runtime/Experimental/Chaos/Public/PhysicsProxy/SingleParticlePhysicsProxy.h:882` et `:930` (`I()`, `M()` du corps) ; `Runtime/Engine/Classes/Components/PrimitiveComponent.h:1629` (`CreateDynamicMaterialInstance`), `:1840` (`GetPhysicsLinearVelocityAtPoint`), `:1904` (`GetPhysicsAngularVelocityInDegrees`), `:1922`/`:1931` (`GetCenterOfMass`/`SetCenterOfMass`), `:2825`/`:2833` (`SetLinearDamping`/`SetAngularDamping`), `:2857` (`SetMassOverrideInKg`) ; `Runtime/Engine/Classes/PhysicsEngine/BodyInstance.h:653` (`InertiaTensorScale`), `:1315` (`UpdateMassProperties`) ; `Runtime/Engine/Classes/Engine/World.h:2128` (`LineTraceTestByChannel`), `:2875` (`GetDeltaSeconds`) ; `Runtime/Engine/Public/InputKeyEventArgs.h:136` (`FInputKeyEventArgs::CreateSimulated`) ; `Runtime/Engine/Classes/GameFramework/Actor.h:3605` (`GetSimpleCollisionCylinder`) ; `Runtime/Engine/Classes/Camera/PlayerCameraManager.h:705` (`GetCameraLocation`) ; `Runtime/InputCore/Classes/InputCoreTypes.h:381`, `:395`, `:444` (`EKeys::Delete`, `B`, `F7`/`F8`) ; `Runtime/Core/Public/Delegates/DelegateCombinations.h:85` (`DECLARE_MULTICAST_DELEGATE_FiveParams`) ; `Runtime/Core/Public/Delegates/Delegate.h:337` (`AddUniqueDynamic`) ; `Runtime/Core/Public/HAL/CriticalSection.h:53` et `Runtime/Core/Public/Misc/ScopeLock.h:140` (`FCriticalSection`, `FScopeLock`) ; `Runtime/Core/Public/Math/RandomStream.h:19` (`FRandomStream`) ; `Runtime/Core/Public/Algo/BinarySearch.h:138` (`Algo::UpperBound`) ; `Runtime/Core/Public/Containers/Array.h:3907`/`:3984` (`HeapPush`/`HeapPop`) ; `Runtime/CoreUObject/Public/UObject/ObjectMacros.h:1104` (`Transient`). Déjà utilisés avant la branche et revérifiés : `World.h:2385` (`OverlapAnyTestByObjectType`), `World.h:3851` (`SpawnActorDeferred`), `Subsystems/WorldSubsystem.h:80` (`UTickableWorldSubsystem`), `GameViewportClient.h:258` (`AddViewportWidgetContent`), `UObject/Class.h:2481` (`CompareScriptStruct`), `Net/UnrealNetwork.h:259` (`DOREPLIFETIME`). Liste complète (70 entrées) dans le résultat de l'agent de relecture du 01/11.

## S17 conduite arcade (12/11) : virages, dérapage, boost

**Note du créateur (12/11, `Tools\Essayer_poursuite.bat`, mot pour mot)** : « pour l'essai de la voiture on en est à 17/20 ; il manque les virages (la voiture doit tourner dans les rues et doit être très maniable, elle doit pivoter pour prendre les virages vite, ce qui n'est pas encore le cas) ; le dérapage fait trop déraper la voiture ; l'effet de boost doit être vraiment beau, là ce n'est pas le cas. » « Ce que je veux, c'est une conduite très arcade. » Réglages validés (photo `Saved/Claude/Conduite/reglages_valides_1211.webp`) : conduite poursuite, F7 NEUVE, F6 entrée PROGRESSIVE, C caméra 20/20, H effets NON, K caméra DVK à l'arrêt, J écran DVK non. `Tools\dvk\Essayer_pack.bat` refusé (« la voiture glisse toute seule »).

**Les six questions (`TASKS/_METHODE.md`)**
1. Étape : 0 de `PROCEDURE.md` (vider la file d'essais : la conduite passe de 17 à 18/20 et plus).
2. Règle : `GAME_DESIGN.md` §6 (très rapide, tourne très vite, léger, simple, doux) + « très arcade » (12/11) ; style très dessin animé (`STYLE.md` §1) ; le serveur décide.
3. Existant : `FHotPointConduitePoursuite` (calcul pur), `Data/ConduitePoursuite.csv`, essais `HotPoint.T02p.Plat.*` (virage 60, entrées en glisse), effets `UHotPointTurboEcran` (tremblement, lignes de 2 px à 35 %) et `NS_FlammeTurbo` (coupée par H NON : le créateur n'a donc vu que des lignes fines) ; aucun effet de boost dans les packs du projet.
4. Fini quand : rayon volant à fond ≤ 12 / 35 / 85 m à 60 / 100 / 150 km/h, 90° de cap en ≤ 1,6 s à 80 km/h, sans glisse non demandée (≤ 10°) ; dérapage ≤ 30° et sorti en ≤ 0,6 s ; boost visible avec H NON ; essais verts ; nouvel essai du créateur.
5. Risques : IA de poursuite (elles lisent la même adhérence : `HotPointSuiviChemin.cpp:71`, `HotPointPiloteIA.cpp:200`) ; prédiction de l'invité (même calcul : rien à changer) ; essais T02p dont les seuils tiennent à l'ancien dérapage ; caméra 20/20 intouchée (le champ ajouté par le boost passe après elle, priorité 132).
6. Du créateur : un seul essai à la fin (note sur 20) ; demande d'assets pour des effets de boost encore plus beaux (`TASKS/ASSETS-A-FOURNIR.md`), non bloquante.

**Repères arcade regardés avant de décider (10 jeux)**

| Jeu | Ce qu'il fait en virage | Chiffre |
| --- | --- | --- |
| *Rocket League* | rayon fixé par la vitesse (table du jeu), adhérence « infinie » au sol | 6,5 m à 51 km/h (3,1 g), 11,4 m à 83 km/h (4,7 g) — wiki RLBot « Useful Game Values » ; forme linéaire par morceaux : smish.dev « ground control » |
| *GTA Online* | adhérence en virage `fTractionCurveMax` ≈ 2,2 (Phoenix 2,15), angle idéal de glisse 22° | ≈ 2 g (5mods, « Understanding and editing GTAV's Handling ») |
| *Forza Horizon 4* (aides) | presque réel | 1,5 g à 110 km/h (63 m), 1,18 g à 170 (nos relevés du 18/10) |
| *Mario Kart 8 Deluxe* | virage serré à toute vitesse, glisse = bonus, jamais perte | (pas de chiffre public de rayon) |
| *Burnout Paradise*, *NFS Most Wanted* | adhérence très haute ; un coup de frein lance une glisse courte qui se referme seule | qualitatif |
| *Crazy Taxi* | demi-tours sur place, rayon minuscule à basse vitesse | qualitatif |
| *Disney Speedstorm*, *ROB RUN* | voiture qui pivote sur son centre, nez qui « plonge » dans le virage | qualitatif |
| **Nous avant S17** | adhérence 1,3 g (≤ 50 km/h) à 1,6 g (≥ 200) | rayon 21 / 56 / 118 m à 60 / 100 / 150 km/h (calcul : v² / (a × g)) |

**Décision (S17, d'après ces jeux)** : la voiture tourne comme entre *GTA Online* et *Rocket League* : **2,8 g en ville (≤ 50 km/h), 2,2 g à 200 km/h**. Un seul chiffre change pour les virages, `adherence_lat_g_50` 1,3 → 2,8 et `adherence_lat_g_200` 1,6 → 2,2 : la rotation visée (`RotationViseeRadS`) est plafonnée par cette adhérence, l'accroche latérale aussi (au centre de masse : aucun roulis en plus, aucun tonneau) ; la vivacité du volant (0,12 à 0,2 s) et du lacet (`lacet_reactivite_par_s` 12, `lacet_couple_max_rad_s2` 9 ≈ 515 °/s²) restent : la voiture « pivote » parce que la rotation permise double. Moins à grande vitesse qu'en ville (2,2 contre 2,8) : stable au clavier à 200 km/h (*Forza Horizon*, *GTA*). Attendu : rayon 10 / 30 / 74 m à 60 / 100 / 150 km/h ; 90° de cap en environ 1,2 s à 80 km/h (2,5 s avant). Les IA de poursuite prennent la même adhérence (elles lisent la même table) : elles tournent aussi mieux.

**Dérapage (ensuite, un changement à la fois)** : l'adhérence en plus raccourcit déjà la glisse (l'accroche du frein à main, × 0,65, vaut 1,8 g au lieu de 0,85) ; mesure d'abord, puis seulement si besoin `glisse_max_deg` 35 → 25 et `frein_main_retour_s` 0,25 → 0,15 (*NFS Most Wanted*, *Burnout* : glisse courte qui se referme seule ; *GTA* : 22°). L'entrée PROGRESSIVE (F6) reste.

**Mesures** (nouvelles étapes de `HotPoint.T02p.Plat.*` : « virage arcade 60 / 80 / 100 / 150 » et « dérapage borné 80 » ; la sortie de glisse est aussi écrite pour les coups brefs) : avant / après dans « Résultats S17 » plus bas.

**Boost « vraiment beau »** (repères : *Rocket League* et *Mario Kart 8* : coup de départ visible ; *NFS Heat* / *Unbound*, *Burnout Paradise*, *Forza Horizon* : champ de vision qui s'ouvre, image qui se déforme sur les bords ; *Fortnite*, *ROB RUN* : lignes de vitesse en pointes blanches façon manga) : fait par le code, sans nouvel asset (`UHotPointTurboEcran`) : champ de vision +10° (+6° de coup au départ, 0,35 s), anneau blanc qui part du centre au départ, 72 pointes blanches (9 px au bord, 75 %) au lieu de 48 traits de 2 px à 35 %, aberration chromatique, vignette, flou de mouvement et couleurs plus vives au niveau des lignes ; la flamme `NS_FlammeTurbo` se voit même avec H NON (`turbo_flamme_toujours`). Tout se règle dans `Data/Effets.csv` ; tout suit `Tableau.bTurbo` décidé par le serveur.

### Résultats S17

Mesures `HotPoint.T02p.Plat.60` (sans écran, 60 images/s ; traces : `Saved/Claude/S17/<étape>/mesures.txt`), un changement à la fois :

| Mesure | Avant (12/11, essayé par le créateur) | 1. adhérence 2,8 / 2,2 g | 2. contre-braquage auto | 3. accroche en glisse 0,3 | 4. glisse au plus 25° |
| --- | --- | --- | --- | --- | --- |
| Rayon volant à fond, 60 km/h | 21,6 m (1,33 g) | **10,3 m** (2,77 g) | = | = | = |
| Rayon, 80 / 100 / 150 km/h | 37,2 / 56,4 / 118 m | **18,9 / 30,4 / 73,9 m** | = | = | = |
| 90° de cap (coin de rue) | 60 km/h : 2,12 s ; 80 km/h : pas en 2,5 s | **60 : 1,10 s ; 80 : 1,43 s ; 100 : 1,82 s** | = | = | = |
| Vitesse de lacet volant à fond, 60 / 80 km/h | 45 / 34 °/s | **94 / 68 °/s** | = | = | = |
| Glisse sans Espace (virage, gaz-volant 120) | 1,4 à 3,1° ; 1,6° | 2,2 à 6,8° ; 2,9° | = | = | = |
| Dérapage en virage, Espace 1 s puis lâché, volant tenu : glisse au plus | **71°** | 59° | **41°** | 44° | **32°** |
| … vitesse gardée en 2,5 s | 60 % | 32 % | 75 % | 83 % | **97 %** |
| Espace 1,5 s en virage (50 à 160 km/h) : glisse tenue | 39° | 40-41° | = | 42-49° | **32-37°** |
| … vitesse gardée | 92-94 % | 53-84 % | = | 82-95 % | **91-99 %** |
| Frein à main 70 sans gaz (demi-tour) | 80° en 1,40 s | 80° en 0,98 s | = | 80° en 1,15 s | 78° en 1,5 s (→ livraison 5) |

Suite (même méthode, un changement puis une mesure ; `Saved/Claude/S17/apres5` à `apres7`, `serie1` à `serie3`) :

| Changement | Effet mesuré |
| --- | --- |
| 5. contre-braquage seulement après le lâcher d'Espace (code) | sortie de glisse sous 10° en **0,40 à 0,58 s** (avant S17 : 1,1 à 1,5 s sous 5°, volant tenu) |
| 6. `frein_main_decel_g` 0,6 → 0,8 puis 0,9 | demi-tour sans gaz : 80° en 1,47 à 1,48 s aux 3 cadences (marge) |
| 7. `frein_main_entree_s` 0,35 → 0,4 puis 0,45 | 20° de glisse en 0,42 à 0,53 s (seuil 0,40 à 0,65 ; 0,40 pile à 144 images/s avant) |
| 8. `Data/PiloteIA.csv` BANDIT `marge_adherence` 0,85 → 0,7 | le bandit IA, qui tourne lui aussi à 2,8 g, ne fonce plus dans le décor : 2 chocs contre le décor (6 à 0,85 ; à 0,6 la police le coinçait 4,45 s) ; 99 km/h de moyenne (71 avant S17) |

**Réglage livré** (`Data/ConduitePoursuite.csv`) : `adherence_lat_g_50` 2,8, `adherence_lat_g_200` 2,2, `frein_main_adherence` 0,3, `glisse_max_deg` 25, `frein_main_decel_g` 0,9, `frein_main_entree_s` 0,45, `sortie_glisse_par_s` 8, `sortie_glisse_seuil_deg` 8 (nouvelles) ; le reste inchangé. Valeurs par défaut du code alignées (`HotPointReglagesPoursuite.h`).

**Essais** (12/11, 22 h 30, `Saved/Claude/S17/final` et `final_b`) : `T02p.Plat.30/60/144` verts (tous les chiffres visés, virages arcade et dérapage borné compris), `T02p.Logique`, `Tables`, `Ville.30/60/144`, `Rues`, `Reseau`, `Poursuite.Rattrape/Coincee/Fuite`, `T02t` (dont `Turbo.Boost`, `Reseau`, `Prediction`), `T02q` sauf ce qui suit. **Hors de S17** : `T02z.Reseau` (conduite du pack, plus livrée) rouge : à l'arrêt l'invité est à 36,6 cm du serveur (seuil 30 ; 45,8 cm avec la nitro d'origine, donc pas la nitro) — rien de S17 ne touche la conduite du pack ; `T02p.Choc` : toutes ses mesures vertes, rouge par un message d'un autre programme (« LogModelContextProtocol: Call to unknown method server/discover »). **À surveiller** : 2 fois sur une dizaine de séries lancées pendant que d'autres Unreal tournaient, une étape de glisse a montré un à-coup anormal (600 à 1 900 °/s²) ; jamais reproduit seul (6 passages propres).

**Contrôle du lanceur avec rendu (12/11, 23 h ; règle de la session chef : capture du vrai lanceur avant « prêt »)** : nouvelle option du tour `-HotPointParcoursPhotoBoost=<préfixe>` (le joueur monte, gaz puis Maj, 4 photos, le jeu se ferme seul ; avec `-unattended` aucune session ne le prend pour un essai du créateur). Photos `Saved/Claude/S17/photos/essai1` à `essai3`. Corrigé d'après elles : les pointes ne s'affichaient pas (sommets faits main invisibles) → pointes en 4 morceaux de plus en plus épais ; aberration chromatique 2,5 → 1 (elle salissait les fenêtres) ; flou de mouvement 0 et saturation 1,1 (conseil de S15 : pas d'effet photographique dans un style dessin animé). Vu : vue qui s'ouvre, anneau blanc au départ, pointes blanches, bords de l'image légèrement déformés, flamme à l'échappement, voiture entière (`essai2`, `essai3`). Voiture de départ : `car_039` (Kestrane Verdict, `Data/VoitureDVK.csv`), peinture « Rouge Vif » de S2 (caisse rouge à l'écran depuis le réimport de S2, 23:23). Essai en **plein jour** (session chef) : option `-HotPointPleinJour` du tour (le soleil de la carte, `DirectionalLight_Sun_0`, à 55° au-dessus de l'horizon, lumière du ciel recapturée), dans le lanceur. Photos finales : `Saved/Claude/S17/photos/essai6_*` (Verdict rouge entière, plein jour, boost visible).

Lecture : le « trop déraper » du créateur venait surtout de l'**après** : Espace lâché en virage, la voiture continuait de pivoter plus vite que sa trajectoire (71° de glisse, 1,5 s pour revenir). Le contre-braquage automatique (2) l'arrête ; l'accroche en glisse (3) rend l'élan ; la borne (4) ramène l'angle tenu de 39° à 32° (*GTA* 22°, *Forza Horizon 6* 30 à 35°). Livraison 5 : le contre-braquage seulement après le lâcher d'Espace (pendant l'entrée progressive il freinait le demi-tour) ; sortie mesurée jusqu'au retour sous 10° (un virage normal à 2,8 g garde 5 à 7°, volant toujours à fond).

## S17, 2e tour (13/11) : virages encore plus vifs, vrai drift, turbo réaliste

**Note du créateur après son 2e essai (12/11, minuit, mot pour mot)** : « les virages sont vraiment mieux, on peut tourner, mais le turbo je ne valide toujours pas, c'est trop enfantin. Pour les effets et les réglages du turbo, attribuer cette tâche à Fable. Je voudrais que la voiture puisse tourner dans les virages encore mieux que ça, et le dérapage doit être amélioré afin de ressembler à un vrai drift lors des virages. » Session passée sur Fable 5.2. Calage du style du 12/11 au soir : réalisme stylisé comme *ROB RUN* (plus de dessin animé).

**Repères regardés (10 jeux)**

| Jeu | Drift | Turbo / nitro à l'écran |
| --- | --- | --- |
| *CarX Street* (référence du créateur) | frein à main pour lancer, le gaz tient la glisse, le volant règle l'angle, contre-braquer referme ; angle tenu 25 à 45° | flammes bleues à l'échappement, vue qui s'ouvre, flou de vitesse |
| *Need for Speed Heat* | « pour tenir un drift parfait, doser le gaz » (EA, « Under the hood ») ; lancé au frein à main ou au gaz ; sortie en contre-braquant | flamme bleue, vue qui s'ouvre, flou sur les bords, légère vibration, feux arrière qui filent la nuit |
| *Forza Horizon 5 / 6* | 30 à 35° idéal, 40° au plus (guide FH6) ; gaz = angle | pas de nitro : vitesse rendue par la vue qui s'ouvre, le flou de mouvement, la caméra qui recule et vibre |
| *GTA Online* (nitro des Tuners) | glisse courte au frein à main | flammes bleues, flou des bords, vue qui s'ouvre |
| *The Crew Motorfest* | glisse aidée, angle tenu au gaz | flamme bleue, fort flou radial, traînées de lumière |
| *Gran Turismo 7* | « braquer à l'opposé du virage pour tenir l'angle » (guide) | — |
| *Burnout Paradise* | glisse au frein, la glisse remplit le boost | flou + flammes + étincelles |
| *Ridge Racer*, *NFS Hot Pursuit 2010* | la glisse remplit la nitro | traînées des feux |
| *Asphalt 9* | glisse scriptée | anneaux et traits bleus : **le registre « enfantin » à éviter** |
| *ROB RUN* (style) | — | réalisme stylisé : matières propres, lumière nette, pas d'effets plats par-dessus l'image |

**1. Virages (un réglage)** : `adherence_lat_g_50` 2,8 → 3,5 et `adherence_lat_g_200` 2,2 → 2,6 (toujours sous *Rocket League*, 3,1 à 4,7 g). Attendu : rayon 8 m à 60 km/h, 15 m à 80, 25 m à 100 ; 90° à 80 km/h en 1,2 s. Garde-fou mesuré : glisse sans Espace ≤ 10°, cap sans recul ; si la glisse dépasse 8° (seuil du contre-braquage automatique), `reponse_laterale_par_s` 15 → 20.

**2. Vrai drift (loi nouvelle, calcul pur, serveur)** : aujourd'hui Espace lance une glisse qui se referme dès qu'on lâche. Nouveau : **le gaz tient le drift, le volant règle l'angle**.
- *Lancer* : Espace en virage, gaz tenu (inchangé, entrée PROGRESSIVE). Dès 10° de glisse, le drift est « pris ».
- *Tenir* : Espace lâché, tant que le gaz est tenu au-dessus de 30 km/h, le drift continue. Le nez suit la trajectoire à un angle visé : 28° volant au milieu, jusqu'à 45° en braquant dans le virage, vers 0° en contre-braquant (loi : rotation du nez = rotation de la trajectoire − `drift_tenue_par_s` × (angle visé − angle), accélération bornée à 240 °/s² : pas d'à-coup).
- *Trajectoire* : en drift les pneus gardent `drift_adherence` = 0,5 de l'accroche et le moteur pousse le long du nez (cercle d'adhérence élargi : `drift_adherence_long_part` 0,7) : la voiture tourne à environ 1,9 g (rayon 26 m à 80 km/h, 15 m à 60) sans perdre sa vitesse au volant neutre ; plus d'angle = plus de frottement = on ralentit et on serre.
- *Sortir* : lâcher le gaz, ou contre-braquer jusqu'à moins de 5° : le contre-braquage automatique du 12/11 referme en une demi-seconde. Pas d'enchaînement automatique vers l'autre côté (ce serait une glisse non demandée) : un nouveau coup d'Espace relance de l'autre côté.
- Sans gaz, Espace reste le frein à main d'avant (demi-tour).
- Fumée et traces des pneus visibles en drift même avec « H effets NON » (`glisse_effets_toujours`).
- Mesures (`HotPoint.T02p.Plat.*`, nouvelles étapes) : « drift tenu 80 » (Espace 0,5 s puis gaz seul 3 s : angle entre 20 et 36°, vitesse gardée ≥ 80 %, rayon) ; « drift braqué » (angle ≥ 38°) ; « drift contre-braqué » (sous 10° en ≤ 0,8 s) ; « drift gaz lâché » (sous 10° en ≤ 0,6 s) ; à-coup ≤ 300 °/s².

**3. Turbo réaliste** (fini l'anneau et les traits blancs) :
- *Flamme* à chaque échappement : cœur bleu-blanc court, enveloppe plus longue bleue à l'allumage puis orangée, qui vacille ; faite de cônes lumineux (matériaux `M_BoostFlamme`, créés par programme dans `/Game/Vehicules/Effets/`), plus de boule Niagara rose.
- *Chaleur* : l'air se déforme derrière les échappements (`M_BoostChaleur`, réfraction).
- *Traînées des feux arrière* : deux filets rouges discrets derrière les feux, au-dessus de 60 km/h (`M_BoostTrainee`).
- *Écran* : vue qui s'ouvre en douceur (+8° en 0,5 s, plus de coup sec), flou de mouvement du moteur (les bords filent, le centre reste net), vignette et aberration légères, vibration fine (inchangée). Plus aucun dessin par-dessus l'image.
- *Son* : le souffle de nitro de S1 existe déjà (banques) : rien à changer.
- *Réglages* : la poussée (+120 %), la pointe (384 km/h), la jauge (5 s / 10 s, `GAME_DESIGN.md` §16) ne sont pas critiquées : gardées. Ajout : **le drift recharge le turbo** (+12 % par seconde au-delà de 15° d'angle, soit 2,2 fois plus vite ; *Burnout*, *NFS*, *Ridge Racer*) : le drift devient utile en poursuite.

Ordre : virages (CSV), mesure ; drift, mesure ; turbo, captures du vrai lanceur en plein jour (option `-HotPointParcoursPhotoBoost`, étendue au drift).

### Résultats du 2e tour

Mesures `HotPoint.T02p.Plat.60` (sans écran ; traces `Saved/Claude/S17/v2_*`), un changement à la fois :

| Mesure | 12/11 (2e essai du créateur) | 1. adhérence 3,5 / 2,6 g | 2. loi de drift (compilée, 13/11 00 h 08) |
| --- | --- | --- | --- |
| Rayon volant à fond, 60 / 80 / 100 / 150 km/h | 10,3 / 18,9 / 30,4 / 73,9 m | **8,2 / 15,2 / 24,6 / 61,2 m** | = |
| 90° de cap à 60 / 80 / 100 km/h | 1,10 / 1,43 / 1,82 s | **0,92 / 1,20 / 1,50 s** | = |
| Glisse sans Espace (virage à 60, gaz-volant 120) | 6,7° ; 2,9° | 8,1° ; 3,6° | 6,5° ; — (`reponse_laterale_par_s` 15 → 20) |
| Drift tenu (Espace 0,5 s, puis gaz seul 3 s, volant au milieu) | la glisse se refermait en 0,5 s | — | **26,0° tenus**, 105 % de la vitesse gardés, à-coup 236 °/s² |
| Drift braqué (volant gardé dans le virage) | — | — | **37,7° tenus**, 63 % de la vitesse (la voiture ralentit et serre) |
| Drift contre-braqué (volant à l'opposé) | — | — | refermé (sous 10°) en **0,55 s**, ne repart pas de l'autre côté (3,9°) |
| Gaz lâché en drift | — | — | refermé en **0,55 s**, drift fini |
| Le drift recharge le turbo (essai `Logique.Drift`) | 0,100 par s | — | **0,220 par s** en drift |

**Réglage en service** (`Data/ConduitePoursuite.csv`) : `adherence_lat_g_50` 3,5, `adherence_lat_g_200` 2,6, `reponse_laterale_par_s` 20, `frein_main_entree_s` 0,66 ; drift : `drift_maintien` 1, `drift_debut_deg` 10, `drift_fin_deg` 5, `drift_vitesse_min_kmh` 30, `drift_angle_neutre_deg` 26, `drift_angle_max_deg` 38 (*Forza Horizon* : 30 à 35° idéal, 40° au plus ; le créateur trouvait 39° « trop » le 12/11), `drift_tenue_par_s` 3, `drift_lacet_max_deg_s` 200, `drift_adherence` 0,5, `drift_adherence_long_part` 0,7, `drift_retour_s` 0,25, `turbo_recharge_drift_par_s` 0,12, `drift_recharge_angle_deg` 15.

**Cause des à-coups « impossibles » trouvée (13/11, 00 h 20)** : ce n'était pas la conduite. L'écoute des chocs ajoutée à l'essai a pris le coupable : `HotPointVoiture_0 contre HotPointCivil_96 (HotPointCivil) à 35,6 km/h`. La foule (S11) fait marcher des civils dans tout monde de jeu, même sur le sol plat des essais ; un civil percuté arrête la voiture net (77 % de la vitesse perdus, rotation de 3 300 °/s²). C'est aussi ce qui a rendu rouges, une fois sur dix, `Plat`, `Ville.144` et `Poursuite.Fuite` le 12/11. Note à S11 (`s17-conduite-arcade-pour-s11-animations-civils.md`) : en jeu, un passant ne doit pas arrêter une voiture comme un mur. Dans le brouillon : mes essais de conduite coupent la foule (`CouperFoule`).

**Turbo réaliste et drift adouci (compilés le 13/11 à 00 h 50, photos à 00 h 57)** : la prise du drift monte au rythme de l'entrée progressive et `frein_main_entree_s` passe à 0,66 (« entrée en virage » : 20° de glisse en 0,42 à 0,50 s aux trois cadences, à-coup au plus 240 °/s²) ; dans l'essai « R en glissade », R est appuyé 0,7 s après Espace au lieu de 0,5 (l'entrée étant plus douce, la voiture ne glissait pas encore de 10° à 0,5 s : c'est l'instant de l'essai qui change, pas un seuil). **Essais du 13/11 à 01 h 06** : `T02p.Plat.30/60/144`, `T02p.Logique` (7, dont `Drift`), `T02p.Tables` verts (`Saved/Claude/S17/r43fin4`) ; `T02t` (11), `T02q` (7), `T02p.Reseau` verts à 01 h 00 (`r43fin`) ; pas relancés ce soir : `T02p.Ville`, `T02p.Poursuite`, `T02z`. Turbo : plus d'anneau, plus de traits (`turbo_lignes_nombre` 0, `turbo_anneau_opacite` 0), vue qui s'ouvre de 8° en 0,5 s sans coup sec, flou de mouvement 0,9, vignette 0,45, aberration 0,5 ; à chaque échappement une flamme faite de 3 cônes lumineux (cœur bleu-blanc, corps et enveloppe bleus à l'allumage puis orangés en 0,7 s, qui vacillent), une bulle d'air chaud, une traînée rouge derrière chaque feu (`boost_*` dans `Data/Effets.csv`, matériaux `M_Boost*` faits par `Tools/effets/creer_boost.py`). Fumée et traces des pneus gardées avec « H effets NON » (`glisse_effets_toujours`). Mes essais de conduite coupent la foule.

**Captures du vrai lanceur, plein jour** (`Saved/Claude/S17/photos/v2b_*.png`, option `-HotPointParcoursPhotoBoost` : turbo en ligne droite, freinage, puis drift) : `v2b_1_boost_depart` (68 km/h, 0,4 s après Maj) : flammes bleu-blanc plus longues à l'allumage ; `v2b_2_boost` (112 km/h) : deux flammes d'échappement blanches à pointe orangée, bords de l'image qui filent, aucun dessin par-dessus ; `v2b_4_drift` et `v2b_5_drift` (80 km/h, 17 à 18° de glisse, drift pris) : la voiture en travers dans le carrefour, traces noires des pneus au sol.

### PAUSE 13/11 (01 h 15, le créateur éteint le PC)

- **Fait** : virages 3,5 / 2,6 g (rayon 8,2 m à 60 km/h, 90° à 80 km/h en 1,20 s) ; vrai drift (lancé par Espace, tenu par le gaz, réglé au volant : 26° au milieu, 38° en braquant, refermé en une demi-seconde en contre-braquant ou gaz lâché ; il recharge le turbo 2,2 fois plus vite) ; turbo réaliste (flammes, flou de vitesse, vue qui s'ouvre en douceur, plus de dessin) ; cause des à-coups rares trouvée (civil percuté, note à S11) ; tout est dans `Source/`, compilé, enregistré et poussé.
- **Reste** : (1) **l'essai du créateur** (`Tools\Essayer_poursuite.bat` : note sur 20 et une phrase ; regarder un virage à 90° pris vite, Espace en virage puis garder le gaz et jouer du volant, Maj en ligne droite) ; (2) pas vus sur les captures, à vérifier de près à la reprise : les **traînées rouges** des feux (rien de net à 112 km/h ; le jeu préparait encore leurs matériaux neufs pendant les photos : à revoir, puis sens ou place du plan à contrôler), la **bulle d'air chaud** (même raison), et la **fumée des pneus** en drift (les traces se voient, la fumée non) ; (3) le son du turbo est celui de S1, pas réécouté ; (4) en jeu, un passant percuté arrête la voiture comme un mur (S11) ; (5) la glisse à paliers façon Mario Kart (T02u, livraisons 2 à 4) reste en attente de la note.
- **Prochaine étape** : relancer le lanceur avec `-unattended -HotPointParcoursPhotoBoost=<préfixe>`, regarder les 3 points du « reste (2) » sur les photos, corriger par `Data/Effets.csv` (éclat, longueurs) ou `HotPointEffetsVoiture.cpp` (place et sens des traînées), puis dire « prêt » à la session chef pour l'essai du créateur.

### Reprise du 13/11 (matin) : les 3 points, le plein jour, le flou

Remarque de la session chef sur `v2b_5_drift.png` : « l'image est sombre et très floue ». Causes trouvées et corrigées :

- **Sombre** : la lumière du ciel de `L_Ville` était une image figée de crépuscule (`SkyLight_0` : source « image », pas de prise en direct), le soleil rosé (0,96 ; 0,82 ; 0,90), la brume épaisse (0,03). L'option `-HotPointPleinJour` du tour posait seulement le soleil à 55°. Elle fait maintenant un vrai plein jour : soleil blanc chaud à 55°, lumière du ciel prise en direct et portée à 2,2 (elle remplit les ombres des rues), brume ramenée à 0,004. Les valeurs d'avant sont écrites au journal du jeu.
- **Très floue** : en drift la caméra tourne, et le flou de mouvement du moteur (0,5) étalait toute l'image. Au volant, le flou de base est maintenant 0,15 (`conduite_flou`) ; sous turbo 0,4 au lieu de 0,9 (`turbo_flou`) : les bords filent, la voiture et la route restent lisibles.
- **Fumée des pneus** : elle existait mais mettait plus d'une seconde à s'allumer (`fumee_seuil` 0,5, `fumee_montee_par_s` 0,5 : réglages du pack d'origine). Maintenant 0,25 et 2,5 : elle sort dès l'entrée en drift (vue sur `v3b_5_drift.png`, à gauche de la voiture).
- **Traînées rouges** : elles étaient posées (journal : 2 traînées visibles, 118 cm à 75 km/h) mais trop pâles en plein jour ; `boost_trainee_eclat` 5 → 14 (vues en agrandissant `v3b_3_turbo_vite.png` : deux filets orangés sous les feux).
- **Air chaud** : la bulle est posée et visible d'après le journal (1,9 × 0,6 × 0,55 m derrière chaque échappement) ; sa déformation ne se lit pas sur une image fixe : `boost_chaleur_indice` 1,05 → 1,10. À juger en mouvement par le créateur.
- **Rampe de police** sur la voiture rouge : retirée par S2 (plus de rampe sur les captures `v3b`, `v3c`).
- **Civil percuté** (demande de la session chef, après la correction de S11 de 01 h 08) : nouvelle étape « civil percuté » de `HotPoint.T02p.Plat.*` (un civil posé 30 m devant, voiture tout droit à 60 km/h).

Photo automatique : `-HotPointParcoursPhotoBoost=<préfixe>` prend maintenant 7 photos (départ, 3 du turbo, 3 du drift) ; avec `-HotPointParcoursPhotoVirage`, le drift est remplacé par le même virage sans Espace.

**Les 4 captures du vrai lanceur** (plein jour, voiture rouge entière, sans rampe ; dossier `Saved/Claude/S17/photos/`), regardées par S17 :

| Moment | Fichier | Ce qu'on y voit |
|---|---|---|
| Départ | `v4a_0_depart.png` | plein jour, rue claire, ombres douces, voiture nette |
| Turbo | `v4a_2_turbo.png` | 120 km/h : deux flammes d'échappement blanc-orangé, filets rouges sous les feux, bords qui filent, voiture et route lisibles |
| Virage | `v4b_4_virage.png` | 82 km/h, sans Espace : la voiture tourne court, image lisible |
| Drift | `v4a_5_drift.png` | 75 km/h : voiture en travers, deux traces de pneus, fumée aux roues arrière |

**Civil percuté, mesure refaite** (3 cadences, après la correction de S11) : sur 2 séries, la voiture garde 97 à 100 % de sa vitesse, lacet au plus 3 °/s, écart de côté au plus 17 cm. **L'à-coup a disparu** (avant : 77 % de vitesse perdue et 3 300 °/s²). Remarque pour S11 : dans cet essai sans écran, le civil reste debout après le passage de la voiture (elle le traverse).

**Deux règles d'essai changées, dites ici** (les essais `T02q` comparaient encore aux chiffres du pack d'origine) :

- fumée : seuil 0,25 et montée 2,5 par seconde (le pack : 0,5 et 0,5) ; raison : avec les chiffres du pack la fumée arrivait après la fin d'un drift de virage ; repère : *CarX Street*, *Forza Horizon* (fumée dès que l'arrière décroche) ;
- flou : un flou de conduite posé dans toutes les vues, à `conduite_flou` (0,15) ; l'essai des vues distingue maintenant le flou du pack (quantité et plafond) du flou de conduite (quantité seule), et vérifie que ce dernier vaut le chiffre du CSV. La place, le tangage et le champ de la caméra 20/20 ne changent pas (essai `T02q.Vues`).

**Essais** (13/11, 10 h, sans écran) : 26 verts sur 26 (`HotPoint.T02q` : Tables, Logique, Vues, Effets, Reseau, SansAssets ; `HotPoint.T02t` ; `HotPoint.T02p.Plat.30 / .60 / .144`, `Logique`, `Tables`). Non relancés ce matin : `T02p.Ville`, `T02p.Poursuite`, `T02p.Reseau`.

**Terminé quand (reprise du 13/11)** :

- [x] plein jour au lanceur, vu sur capture ;
- [x] flou de vitesse lisible, vu sur capture ;
- [x] fumée des pneus en drift, vue sur capture ;
- [x] traînées rouges sous turbo, vues sur capture ;
- [ ] air chaud derrière les échappements : posé (journal du jeu), à juger en mouvement par le créateur ;
- [x] civil percuté : mesure refaite, à-coup disparu ;
- [x] 4 captures envoyées à la session chef ;
- [ ] essai du créateur (note sur 20 et une phrase) : conduite, drift, turbo.

### Essai du créateur du 13/11 au soir : conduite 20 sur 20

Ses mots : « conduite 20 sur 20 sauf l'effet dégradé au niveau du phare qu'il faut supprimer ». **Les réglages validés sont gelés** (`Data/ConduitePoursuite.csv`, `Data/Effets.csv`, ligne DEFAUT) : plus aucun changement de conduite, de drift ni de turbo sans une demande du créateur.

**Confirmé par le créateur** (13/11, 20 h 04) : « Les phares oui c'est la traînée rouge ». La retouche du commit `e6ac240` est la bonne.

**La retouche** : l'effet dégradé était la traînée rouge posée derrière chaque feu arrière sous turbo (un plan lumineux qui s'efface en dégradé, `M_BoostTrainee`). Retirée par un seul réglage : `boost_trainee_longueur_cm` 280 → 0 (aucune traînée créée). Rien d'autre ne change : flammes, air chaud, flou, fumée, traces. Captures du vrai lanceur, même instant du turbo (145 km/h) : avant `Saved/Claude/S17/photos/v5avant_3_turbo_vite.png` (deux filets rouges en dégradé sous les feux), après `v5apres_3_turbo_vite.png` (feux nets, flammes seules).

**Le portage dans la ville et dans `Tools\Jouer.bat`** (consigne §18 ; note pour S16 et S2 : `s17-conduite-pour-s16-jouer-et-s2.md` dans les notes partagées) :

- la conduite validée est déjà celle de toute `AHotPointVoiture`, sur toute carte, sans option ;
- le jeu part maintenant dans l'état validé sans option de lancement : les « effets du pack » (touche H de l'outil d'essai) sont à l'arrêt hors de l'outil du tour ;
- la caméra 20/20 et l'écran du turbo sont posés pour tout joueur au volant, quel que soit son contrôleur (avant : seulement le nôtre) ;
- condition pour `Jouer.bat` (S16) : le pion du joueur doit être un `AHotPointPersonnage` (il dérive déjà du personnage de Narrative) ; le lanceur du tir actuel (`BP_NarrativeGameMode`) donne un pion du pack, qui ne peut pas monter en voiture ;
- outil de contrôle : `-HotPointParcours -HotPointParcoursLieu=x,y,z,lacet` pose la voiture d'essai en un lieu libre de n'importe quelle carte ; avec `-HotPointParcoursPhotoBoost`, 7 photos automatiques.

**Preuve dans la ville neuve** (13/11, 19 h 38 ; `L_VilleNeuve`, mode de jeu du jeu, avenue Est, voiture d'essai rouge posée par l'outil du lieu libre) : mêmes chiffres que sur l'ancienne carte d'essai (80, 120 et 146 km/h aux trois photos du turbo ; drift à 79 km/h, 18° de glisse). Captures dans `Saved/Claude/S17/photos/` : `vn1_0_depart.png` (caméra 20/20, compteur), `vn1_3_turbo_vite.png` (146 km/h, deux flammes, feux nets sans traînée, bords qui filent), `vn1_5_drift.png` (voiture en travers, traces de pneus). Journal du jeu : « effets du pack à l'arrêt : l'état validé ».

**Terminé quand (portage)** :

- [x] conduite notée 20/20 par le créateur (13/11) ;
- [x] effet dégradé des feux retiré, vu sur capture avant / après ;
- [x] essais sans écran après la retouche : 25 verts sur 26 (`T02q`, `T02t`, `T02p.Plat` aux 3 cadences, `Logique`, `Tables`) ; le rouge, `T02q.Tables`, ne vient pas de la retouche : le plugin construit 87 voitures, l'essai en attend 80 (voitures ajoutées dans la journée) ; chiffre mis à jour le 13/11 à 20 h 37 (87), `T02q.Tables` vert ;
- [x] conduite vue sur capture dans `L_VilleNeuve` (départ, turbo, drift) ;
- [x] conduite vue sur capture avec les options de `Tools\Jouer.bat` (13/11, 21 h 55).

**Preuve avec le lanceur unique** (13/11, 21 h 55 ; nouvelle ville de S9, avenue de l'Arc ; options exactes de `Tools\Jouer.bat` de S16 : notre mode de jeu, `?PionDuPack?KitTir`, plus l'outil du lieu libre pour rouler seul) : le joueur est le pion du pack (`BP_NarrativePlayer_GASP`, un `AHotPointPersonnage`), il monte, la caméra 20/20 est la même, le compteur est là. Mêmes chiffres qu'à l'essai du créateur : 78, 120 et 146 km/h aux trois photos du turbo ; drift à 80 km/h, 18° de glisse. Captures dans `Saved/Claude/S17/photos/` : `jb1_0_depart.png`, `jb1_3_turbo_vite.png` (145 km/h, deux flammes, feux nets sans traînée), `jb1_5_drift.png` (voiture en travers, fumée et traces de pneus). Aucune différence de caméra vue après la bascule de S16 (contrôleur hérité de celui du pack).

Limite de cette preuve : la voiture est posée et conduite par l'outil d'essai (`-HotPointParcours`, son bandeau est à l'écran) ; la montée à pied avec la touche E dans `Jouer.bat` est prouvée par la capture de S16 (`Saved/Claude/S16/photos/12_descendu.png`). Remarque passée à S16 : l'affichage de l'arme (« Furet 9 », munitions) reste à l'écran au volant.

**Lieu d'essai dans la nouvelle ville** (le réseau a changé le 13/11 au soir) : avenue de l'Arc, 418 m tout droit ; `-HotPointParcoursLieu=-30600,26200,30,90`. L'ancien lieu (avenue Est) n'existe plus. Outils de S17 (hors Git) : `Saved/Claude/S17/photos_jouer.sh <préfixe> <lieu>`.

## Rapport de l'agent (10 lignes maximum)

- **S17 (12/11)** — Fait : virages arcade (adhérence 2,8 / 2,2 g : rayon 10 m à 60 km/h, coin de rue à 80 km/h en 1,43 s) ; dérapage borné (32° au lieu de 39 à 71°) qui se referme seul en 0,4 à 0,6 s (contre-braquage automatique, code) en gardant 87 à 99 % de la vitesse ; boost « dessin animé » à l'écran (champ, anneau, pointes, image déformée) et flamme visible avec H NON ; conduite validée par défaut (lanceur avec effets du pack NON), lanceur du pack retiré.
- Preuve : `HotPoint.T02p` (Plat.30/60/144, Ville.30/60/144, Poursuite.*, Reseau, Logique, Tables, Rues), `T02t` (dont Turbo.Boost), `T02q` verts (relance seule pour Plat.60 et Ville.144 ; Choc rouge par un message d'un autre programme) ; 4 compilations vertes ; mesures avant/après plus haut.
- Reste : l'essai du créateur ; le boost n'a pas été regardé à l'écran par Claude (essais sans rendu : niveaux, champ, lignes comptées) ; `T02z.Reseau` (pack) rouge hors S17 ; à-coup anormal intermittent sous forte charge de la machine (à surveiller).
- Risques : les IA de poursuite tournent aussi à 2,8 g (police plus efficace, bandit IA à marge 0,7) ; la glisse à paliers façon Mario Kart (T02u, livraisons 2 à 4) reste à faire après la note.

- (01/11) Fait : une conduite neuve à nous pour les poursuites (calcul pur au pas fixe de la physique, sur le serveur ; réglages dans `Data/ConduitePoursuite.csv`), F7 pour comparer avec celle du pack ; des IA d'essai police (poursuit, coupe, percute) et bandit (fuit) sur une grille des rues de `L_Ville` (`Data/PiloteIA.csv`) ; chocs, moteur cassé et type de voiture côté voiture ; lanceur `Tools\Essayer_poursuite.bat`. Rien de `PACK_CONDUITE` n'est copié (ni formule, ni table, ni voiture, ni son, ni carte).
- Preuve : 17 lancements d'essais verts (T02p complet + T02z + T03), relecture finale de 3 relecteurs puis 2 relecteurs des corrections ; essais de poursuite verts dans l'éditeur ouvert (MCP) ; lanceur démarré, F8 / B vus à l'écran ; photos dans `Saved/Claude/T02p/mcp/`.
- Reste : l'essai du créateur (conduite /20, poursuite /20, bandit en une phrase), puis réglage du CSV un changement à la fois ; les 2 points de Points à suivre ajoutés le 01/11 (Rattrape fragile, saisie sans essai).
- Risques : les IA coupent encore les virages à grande vitesse et peuvent sortir de la grille des rues (elles roulent alors droit vers le but) ; la conduite neuve n'est pas encore prédite chez le joueur invité (≈ 0,15 s de retard, Points à suivre).
- Budget consommé : 2 constructions par sous-agents (19 puis 6 agents, ≈ 6,8 millions de jetons, ≈ 6 h 45 de machine) et la vérification dans l'éditeur ; 2 sessions prévues, tenues.
