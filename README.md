# POINT CHAUD : point d'entrée du dépôt

Jeu multijoueur Unreal Engine (C++ d'abord, Blueprints en complément) : **7 voleurs contre 7 policiers**, parties de 40 min + 5, dans une ville française stylisée de 1,5 km², sur serveur dédié. Le créateur : Ahrmad, qui n'est pas développeur ; son frère Ibrahim travaille sur son propre PC. Ce dépôt (`HOT-POINT-V2`, privé) remplace l'ancien dépôt `ahrmad41-hub/hot-point` depuis le 13/12/2026, dont le quota de gros fichiers était plein.

## À lire, dans cet ordre

| # | Fichier | Pour quoi |
|---|---|---|
| 1 | `ETAT-DU-PROJET.md` | ce qui est fait, ce qui ne l'est pas, les problèmes connus, la suite (état au 15/12/2026) ; pour le QG : `TASKS/QG-POINT-15-12.md` |
| 2 | `CLAUDE.md` | les règles du créateur, toujours en vigueur (agents Claude Code ; valables pour tout agent) |
| 3 | `AGENTS.md` | l'équipe, Git, les garde-fous du créateur (§7), la preuve de « fait » (§8), les outils (§9) |
| 4 | `TASKS/_JOURNAL.md`, puis `TASKS/CONSIGNE.md` | où on en est, au jour le jour ; comment les sessions travaillent |
| 5 | `TASKS/_INDEX.md` | les fiches de travail vivantes |
| 6 | `TASKS/PRODUCTION-AAA/LISEZMOI.md`, puis `90_ORDRE-DE-CONSTRUCTION.md` | le plan complet du jeu, jalons J1 à J5 |
| 7 | `Docs/GDD-COMPLET/00-LISEZMOI.md`, puis `TASKS/GDD-COMPLET-VAGUES.md` | le GDD complet (17 documents, validés le 20/12) et ses tâches T12 à T93 |

Références à lire **par section seulement** : `GAME_DESIGN.md` (les règles du jeu, 147 Ko : `grep -n "^## " GAME_DESIGN.md`, puis la seule section utile), `STYLE.md` (visuel), `ARCHITECTURE.md` (technique), `PROCEDURE.md` (étapes du créateur). En cas de contradiction : `GAME_DESIGN.md`, puis `STYLE.md` et `ARCHITECTURE.md`, puis les fiches.

## Ce que contient le dépôt

| Dossier | Contenu |
|---|---|
| `Source/` | le code C++ du jeu (module `HotPoint`) et ses essais automatiques (`HotPoint.*`) |
| `Content/` | le contenu Unreal fait pour le jeu (cartes, voitures, matériaux, tables, interface), en Git LFS |
| `Data/` | les chiffres de réglage (CSV), lus par le jeu |
| `Config/`, `Plugins/` | réglages du projet ; extensions (dont `DriftVehicleKit`, base de la conduite) |
| `Tools/` | outils : jeu du créateur `Tools\Jouer.bat` (dossier `Jeu\`, refait par `Tools\fabriquer_jeu.ps1`), modèles 3D `Tools\bob`, essais (`lancer_tests.ps1`, `joueur/essai_serveur_dedie.ps1`), enregistrement (`enregistrer.py`), ville, voitures, sons, nettoyage |
| `TASKS/` | journal, consigne, fiches de travail, plan de production |
| `Docs/` | études, sons validés, style, licences, migration 5.9 (`Docs/Migration-5.9/`), passation |
| `Docs/Passation/memoire-claude/` | la mémoire des sessions Claude Code au 13/12 : préférences, verdicts et décisions du créateur, pièges de l'outillage (copie, à lire au besoin) |
| `Archives/` | fiches archivées le 29/11 (`archives-2911/`), lignes retirées du journal, historique des 2 267 enregistrements de l'ancien dépôt (`historique-des-commits.txt`) |
| `.claude/skills/` | les 34 skills Unreal et jeu que les règles rendent obligatoires (`CLAUDE.md`, « Skills obligatoires ») |

## Ce qui n'est pas dans le dépôt (et où le trouver)

- **Les packs d'assets du créateur** (49 Go, dont `Content/RPG_Engine`, base du joueur, et `Plugins/NarrativePro`) : ils sont sur son PC, dans le projet, et exclus par `.gitignore`. Ils ne tiennent pas dans les 10 Go du dépôt. Le jeu ne s'ouvre pas sans eux.
- **Le moteur** : Unreal Engine 5.9, sur le PC du créateur dans `C:\Users\Ahramd\Epic Games\UE_5.9`.
- **L'ancien historique Git** : sur l'ancien dépôt et dans le dossier du PC. Ce dépôt part d'un seul enregistrement, l'état du 13/12.
- **Hors projet, sur le PC** : `D:\Hot Point\HorsProjet\` (file d'Unreal `FILE-UNREAL.md`, quarantaines, copies d'avant réparation), `Saved/Claude/` (preuves, journaux d'essais, captures).
