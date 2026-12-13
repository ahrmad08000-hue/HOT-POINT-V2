# T02j — La voiture dans la rue : caméra, surfaces, secousse

> Fiche écrite par le QG le 19/10/2026, après la validation du créateur (rapport n°3, §4 écarts 1, 4 et 6). Même cadre que les autres fiches de système : **un objectif, des ressources et des données, pas une méthode**. Cette tâche touche aux fichiers de conduite : elle commence après validation de l'interface de la base actuelle.

| Champ | Valeur |
| --- | --- |
| Statut | à faire, après l'ARRÊT 1B (validée par le créateur le 19/10) |
| Agent | Claude Code d'Ahrmad, session conduite (les fichiers de conduite sont à cette session) |
| Modèle | Opus 5.5 (par défaut) |
| Réseau | La caméra et la secousse sont **à l'écran seulement** (la physique n'est jamais touchée). Le frottement du sol, lui, est de la physique : serveur et client doivent voir la **même matière** sous chaque roue. Banc réseau relancé avec un changement de surface |
| Branche | `agent/claude/T02j-voiture-dans-la-rue` |
| Dépend de | ARRÊT 1B validé (T02g) ; TM1 pour poser les surfaces sur la carte de la ville (la piste d'essai suffit tant que la ville n'est pas prête) |
| Taille | Moyenne (arrêt bloquant au-delà de 4 h) |

## Objectif

Trois choses que le joueur vit au volant (`GAME_DESIGN.md` §6, « Conduite ») :

1. **La caméra ne traverse ni mur ni décor.** Dans une ruelle ou contre un mur, elle se rapproche de la voiture puis revient en douceur ; sur une route dégagée, elle est **exactement** celle validée.
2. **Chaque surface se sent** : asphalte, trottoir, pavés, herbe, terre (flaque si la carte en a). Chacune a son adhérence, son bruit de roulement, sa fumée ou sa poussière, ses traces. **L'asphalte se conduit exactement comme la voiture validée.**
3. **La caméra tremble** à un choc fort et à un atterrissage, en proportion de la force.

## Ce qui existe déjà

- **Caméra** : deux perches (`FrontSpringArm`, `BackSpringArm`) à `bDoCollisionTest = false` (`Source/HotPoint/Vehicles/HotPointVehiclePawn.cpp`, lignes 62 et 76) ; `CalcCamera` (`HotPointVehiclePawn.h`, ligne 240) ne lance aucun rayon. Couches de caméra : `Data/CameraConduite.csv` (6 couches dont 5 actives), `Vehicles/Conduite/HotPointCameraCouches.*` ; colonnes `distance_camera_*`, `camera_*`, `tremblement_*` de `Vehicules.csv`.
- **Frottement du sol** : `HotPointVehicleMovement.cpp` (vers la ligne 850) lit déjà la matière physique sous chaque roue (`SetSurfaceFriction`). Il n'y a **aucune table de surfaces**, ni son, fumée ou traces selon le sol ; les essais roulent sur une piste plate (`L_Piste_Reglage`).
- **Secousse** : seulement selon la vitesse et la glisse (`tremblement_*`), jamais au choc ni à l'atterrissage. Le choc est rendu au jeu par `OnChoc` (impulsion en N·s, vitesse, point, normale).
- **Son et effets** : le roulement, la suspension et les sons par modèle relèvent de TC1 E13 ; les effets de glisse restent raccordés à la base de conduite actuelle. Cette tâche ne recrée pas le système audio.
- **La ville** (TM1) : le pack City Core - Paris contient des routes et trottoirs à spline, une table de flaques décorative (`MPC_WetPuddles`) ; sa copie est **hors Git** : ce qui doit être sauvegardé vit dans `Content/Maps/` et `Content/Carte/` (session carte).

## Données de départ (hypothèses ; les chiffres se règlent à l'essai du créateur)

| Surface | Adhérence (asphalte = 1,00) | Ce qu'on perçoit |
| --- | --- | --- |
| Asphalte | 1,00, **inchangé** | la référence |
| Trottoir (béton) | 0,95 | bordure : un choc, pas une glisse |
| Pavés | 0,85 | roulement bruyant, vibrations |
| Herbe | 0,55 | poussière, la voiture ralentit |
| Terre | 0,65 | poussière, traces |
| Flaque (si la carte en a) | 0,70 | éclaboussure |

- **Secousse** : aucune en conduite normale ; un choc fort ou un atterrissage secoue l'image un court instant (de l'ordre de 0,3 à 0,5 s), plus fort si le choc est fort.
- **Un seul moment de la journée** : pas de route mouillée par la météo, pas de nuit (`GAME_DESIGN.md` §6).

## Ressources

- **Dossier de Fable** (`C:\Users\Ahramd\Desktop\Fable_Conduite_OpenWorld`) : `03_Sols.md` et `donnees/sols.csv` sont le **contenu proposé** de `Data/Surfaces.csv` (12 sols, adhérence relative × 5,0 = frottement Unreal ; types de surface 6 à 15 à ajouter dans `DefaultEngine.ini`, 1 à 5 gardés pour le pack ; matériaux `MP_*` dans `Content/Surfaces/` ; roulement ajouté par roue ; effets et son par sol ; essais du §4). Le repli « sans matériau = asphalte » doit rester conforme à la base actuelle DriftVehicleKit (`TASKS/T02z-conduite-V2.md`) et être vérifié dans le code avant toute modification. Caméras : `06_Cameras.md` et `donnees/cameras_carx.csv` (vues capot, pare-chocs, cockpit, touche C, V, bascule en marche arrière, recul anti-tonneau), en gardant la caméra libre 17/20 telle quelle.

- `GAME_DESIGN.md` §6 ; rapport n°3 `Docs/Recherche/Conduite-monde-ouvert-trois-dossiers.md` §2 (environnement), §3 (essais déjà faits), §4 (écarts 1, 4, 6) ; base de conduite actuelle `TASKS/T02z-conduite-V2.md` et ses critères de non-régression.
- Pack City Core - Paris : documentation https://polysphere-studio.gitbook.io/city-core-paris/ ; fiche `TM1` (inventaire des routes, trottoirs et matériaux).
- Sons de roulement, de poussière et d'impacts : intégration audio TC1 E13 et ressources libres à vérifier à l'ouverture ; attribution dans `Docs/Licences/LISTE.md`.

## Liberté de Claude Code

- Tu choisis **comment** : comment la caméra évite les murs (rayon, sphère, perche réglée, couche de plus…), comment les surfaces sont repérées (matière physique, type de surface, table en CSV), comment les effets suivent le sol, comment la secousse se calcule.
- Tu peux comparer plusieurs versions côte à côte et utiliser des panneaux, curseurs ou menus uniquement dans les outils de développement ; ils sont exclus de la version livrée.
- Plan écrit ci-dessous **avant** de coder, sans attendre de validation.

## Règles

- Tout ce qui se règle va dans un **CSV** de `Data/` (nouveau `Data/Surfaces.csv`, nom indicatif) ; façon de coder libre (C++ conseillé pour ce qui tourne dans le pas physique) ; le serveur décide de la physique.
- Les résultats de conduite peuvent varier selon les versions et les fréquences d'images ; aucune interdiction générale ne fixe leur indépendance à la fréquence d'images.
- Les effets de caméra peuvent interagir avec la physique et le mouvement si le comportement recherché le justifie.
- Le reste : appliquer `GAME_DESIGN.md`, `CLAUDE.md` et les garde-fous généraux d'`AGENTS.md` §7 (clavier, manette, réseau, dépenses et suppressions).

## Essai du créateur (ARRÊT RUE, non bloquant)

Prépare un essai de 10 minutes dans la ville de TM1 (ou la piste si la ville n'est pas prête). Questions :

1. « Sur une route dégagée, la voiture se conduit exactement comme avant ? oui / non » (**indispensable**)
2. « La caméra dans une ruelle ou contre un mur : gênante / bien » ; « elle traverse encore un décor ? oui / non »
3. « Tu sens le changement de sol (route, herbe, pavés) ? oui / non »
4. « La secousse au choc et à l'atterrissage : trop / bien / pas assez »
5. Une **note sur 20** pour « la voiture est dans la rue ».

## Hypothèses à valider par le QG

1. Les adhérences du tableau ; secousse de 0,3 à 0,5 s ; validation à **15/20** et « oui » à la question 1.
2. Surfaces à fournir : asphalte, trottoir, pavés, herbe, terre ; flaque seulement si la carte en a.
3. Les matières physiques sont **à nous** (`Content/Surfaces/`) ; leur pose sur la carte de la ville se fait avec la session carte (liste « matériau ↔ surface »), ou par toi après l'ARRÊT CARTE avec verrou LFS.
4. *(à compléter par Claude Code : règle manquante choisie, continuer)*

## Plan de Claude Code (à remplir avant de coder)

> 10 à 20 lignes : ce que tu gardes de l'existant, ton approche, tes critères mesurables, comment tu prouves que l'asphalte et la route dégagée n'ont pas bougé.

## Fichiers autorisés

- `Source/HotPoint/Vehicles/` (pion, mouvement, `Conduite/` : caméra, effets, son), `Source/HotPoint/Data/`, `Source/HotPoint/Tests/`
- `Data/CameraConduite.csv`, colonnes de secousse de `Data/Vehicules.csv`, `Data/Surfaces.csv` (nouveau), nouveaux CSV de son si besoin
- `Content/Surfaces/` (nouveau : matières physiques ; `.uasset` sur `main`, verrouillés), `Content/Maps/Tests/` (surfaces de la piste d'essai)
- `Tools/`, `Docs/Licences/LISTE.md`, cette fiche, `TASKS/_JOURNAL.md`, `Saved/Claude/T02j/`

## Fichiers interdits

- `Source/HotPoint/Vehicles/Degats/`, `Vehicles/Sirene/`, `Source/HotPoint/Ville/` : T02h, T02i, TM2.
- `Content/Maps/L_Ville` et `Content/Carte/` : session carte, sauf accord noté dans son journal ou après l'ARRÊT CARTE avec verrou LFS. `Content/CityCore_Paris/` : hors Git, on n'y pose rien d'utile à sauvegarder.
- Acheter sans accord écrit. Aucune version pour un 2e PC (T09). Aucune logique en Blueprint.

## Terminé quand

- [ ] `Build.bat` code 0
- [ ] Essais `HotPoint.T02j.*` verts, à 30, 60 et 144 images/s : la caméra ne finit jamais dans un mur (voiture le long d'un mur, en marche arrière contre un mur, dans une ruelle étroite) ; sur route dégagée, ses positions sont celles d'avant à 1 cm près ; chaque surface donne son adhérence (mesure de freinage par surface) ; une secousse au choc et à l'atterrissage, aucune en conduite normale, trajectoire identique avec et sans secousse
- [ ] **Asphalte inchangé** : les tests de non-régression de la conduite actuelle restent verts et les mesures sur asphalte identiques (écart inférieur à 1 %).
- [ ] Banc réseau `HotPoint.T02.*` vert avec un passage asphalte → herbe → asphalte : 0 téléportation, 0 désynchronisation
- [ ] 4 captures dans `Saved/Claude/T02j/` : caméra dans une ruelle, caméra contre un mur, fumée sur l'herbe, secousse après un choc
- [ ] Sons inscrits dans `LISTE.md`
- [ ] **ARRÊT RUE : le créateur a répondu « oui » à la question 1 et noté ≥ 15/20**

## Rapport (10 lignes maximum, à remplir par Claude Code)

- Fait :
- Preuves :
- Reste :
- Risques :
- Temps et modèle :
