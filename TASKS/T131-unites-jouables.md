# T131 — Unités jouables : Policier → SWAT → Armée

| Champ | Valeur |
| --- | --- |
| Statut | proposée (règle du créateur du 01/01 ; 3 choix à valider, document 23 §13) |
| Agent | Claude Code |
| Modèle | Opus 5.5 |
| Réseau | Serveur seul : compteur, déblocage, changement d'unité. Tests : document 23 §10 |
| Branche | `agent/claude/T131-unites-jouables` |
| Dépend de | partie complète notée ; les 3 choix du §13 |
| Budget prévu | à estimer |

## Objectif
Appliquer `Docs/GDD-COMPLET/23-UNITES-JOUABLES.md`.

## Lots
1. Compteur serveur + données `Data/Unites/UnitesPolice.csv` (tests 10.1 à 10.6).
2. Changement d'unité : armoire, réapparition, coffre (tests 10.7 à 10.9).
3. SWAT : tenue, bouclier, brèche, contres.
4. Armée : tenue, barrage, fumigène, contres (test 10.10).
5. Annonces, prison choisie, remplaçants (tests 10.11 et 11.1 à 11.7).

## Fichiers autorisés
`Source/HotPoint/Police`, `Partie`, `Prison` ; `Data/Unites/` ; `Data/Interface/Annonces.csv`.

## Fichiers interdits
Tout `.uasset` et `.umap` sans `git lfs lock`. La ligne MILITAIRE de `Data/PoliceForces.csv`. Économie et carrière.

## Interfaces
`OnViePerdue` (cause `ArrestationConfirmee`, `Auteurs`), `UHotPointArrestation::Gardiens()`, `UHotPointViesPartie`, point ARMOIRE.

## Critères de fin
Tests des §10 et §11 verts, une partie à 2 PC, note du créateur.

## Rapport
10 lignes maximum.
