# Audit de `D:\ingenering` (QG, 30/10/2026)

> Fait par le QG sur le PC du créateur, en lecture seule. Pour la tâche T02z (conduite V2). Droits : attestation signée d'Ibrahim, `Docs/Licences/Attestation-Ibrahim-pack-conduite.pdf`.

## 1. Ce qu'il y a

**`PACK_CONDUITE`** — le système de conduite :
- **`DriftVehicleKit` + `DVKPresentation`** : plugins Unreal (dans `DVKGame_Host/Plugins/`), avec un projet jouable `DVKGame_Host` (UE 5.4). D'après `STATUT.md` (28/10) : les 3 modules **compilent depuis zéro** (37 étapes, 0 erreur) ; le pion construit **77 voitures sur 79** depuis les tableaux.
- **`CARS/`, `vehicle_data/`, `DrivingData/`** : préréglages (`DVK_CarPresets*.csv`, `DVK_CarGeometry.csv`), géométrie, masses, courbes (`all_curves.json`), modèle de pneus, solveur, aides de direction, IA de conduite (`modele_physique/`), touches (`TOUCHES.md` : vraies commandes dans `TGInputPresetsDataAsset`), caméra et sensations.
- **`DrivingData/analyses/MANQUE_CONDUITE.md`** (26/10) : la liste définitive de ce qui manque — 262 points suivis, ~210 à finir, répartis en 3 vagues dans `BACKLOG.csv` (211 tâches). **Aucun essai de conduite humain n'a jamais été fait.**
- `FMOD/`, `SONS/`, `PEINTURES/`, `GAMEPLAY_A/B` : sons, peintures, données d'événements du module de référence.

**`PACK_MAP`** — la carte (travail d'Ibrahim, TM1) : `MODELES_3D/` (voitures en `.glb` : AE86, Akina, S15, RX-7, Crown police…), `World/` (projet UE), `MONDE/`, `TEXTURES/`, niveau `RaceTrackComplex` (copié et vérifié en octets ; collisions conformes sur 3 éléments d'essai seulement, le reste du script est à appliquer).

## 2. État réel (d'après `STATUT.md` et `MANQUE_CONDUITE.md`)

- Fait et vérifié : compilation, construction des voitures, fonctions de la voiture de police, copie du terrain.
- Fait mais non vérifié : mesures 0-100 (trop lentes de +23 % à cause d'écarts corrigés depuis dans les documents), angles de drift non comparables, 10 voitures jamais essayées, aucun son écouté, aucune image vue.
- Pas fait : les 211 tâches du backlog, les collisions du terrain, le placement sur un départ, le trafic, le retour de force.

## 3. Ce que POINT CHAUD prend (T02z)

- **Le plugin `DriftVehicleKit` comme base du système de conduite**, avec `DVKGame_Host` comme référence de montage.
- **Les données** : préréglages CSV, géométrie, masses, courbes, modèle de pneus, touches, caméra — comme réglages de départ, que l'essai noté du créateur fera évoluer.
- **Les documents** : `MANQUE_CONDUITE.md`, `physique_specs.md`, `modele_physique/*`, le backlog — comme carte de ce qui existe, pas comme plan à exécuter (voir §5).

## 4. Ce que POINT CHAUD ne prend pas

Règles du jeu déjà en vigueur (`GAME_DESIGN.md` §13 et §6, `STYLE.md`) — rien de nouveau ici :
- **Les modèles 3D de voitures** (AE86, S15, RX-7, Crown…) : voitures de marques réelles, style réaliste. POINT CHAUD a des carrosseries **originales, low-poly, sans marque** ; jusqu'à TS2/TV1, carrosserie provisoire. Même règle que pour les armes (noms et formes inventés).
- **Les sons FMOD** : notre son est calculé par notre code (`HotPointSon*`, décision T02f).
- **La carte `RaceTrackComplex` et ses textures** : la carte de POINT CHAUD est la ville française (TM1) ; ce terrain peut servir de **piste d'essai locale** pour régler la conduite, pas de contenu du jeu.
- Peintures, économie, événements de drift : hors brief.

## 5. Risques pour Claude Code (T02z)

1. **Le réseau est LE morceau manquant** : le plugin vient d'un jeu solo. Le brief de POINT CHAUD exige « le serveur décide » dans tout le code. Brancher le plugin en réplication serveur est le vrai travail de T02z — à vérifier au banc réseau (fiche T02) avant tout réglage fin.
2. **Ne pas exécuter le backlog des 211 tâches.** Il vise la fidélité au module de référence (embrayage, volant, retour de force, boîte en H, thermique des pneus…). POINT CHAUD veut une conduite **arcade, très rapide, qui tourne très vite, simple**. Prendre le plugin tel qu'il compile, le brancher, le simplifier ; l'essai noté du créateur juge.
3. **UE 5.4 → 5.8** : le plugin doit être recompilé en 5.8 dans HotPoint ; API à vérifier dans les en-têtes.
4. **Jonctions** : les plugins sont partagés par jonction entre les 3 projets hôtes du pack ; dans HotPoint, en faire une **copie propre** dans `Plugins/` (copie nécessaire, à dire dans le rapport).
5. La caméra 20/20 de POINT CHAUD est **gardée** ; ne pas prendre la caméra du plugin (sa caméra de poursuite est inversée, d'après les analyses).

## 6. Fichiers à lire en premier (Claude Code)

`PACK_CONDUITE/DrivingData/LISEZMOI_CONDUITE.md` → `analyses/MANQUE_CONDUITE.md` → `analyses/BRIEF_CONDUITE.md` → `modele_physique/` → `CARS/DVK_CarPresets_plugin_ready.csv` → `DVKGame_Host/Plugins/DriftVehicleKit/`.
